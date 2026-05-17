/*
 * MIT License
 *
 * Copyright (c) 2026 dgrr contributors
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */

#include "replay.h"

#include <stdio.h>

#include "model.h"
#include "trace.h"

static int map_trace_error(TraceError err) {
    if (err == TRACE_ERR_IO) {
        return DGRR_EXIT_IO;
    }
    return DGRR_EXIT_TRACE_INVALID;
}

static int load_trace_or_return(const char *path, TraceFile *trace) {
    TraceError err = trace_read_file(path, trace);
    if (err != TRACE_OK) {
        fprintf(stderr, "trace load failed: %s\n", trace_error_name(err));
        return map_trace_error(err);
    }
    return DGRR_EXIT_OK;
}

static int verify_step(const TraceHeader *header, const TraceRecord *record,
                       int ulp_tol) {
    double w_recomputed = record->w_before - header->learning_rate * record->grad_w;
    double b_recomputed = record->b_before - header->learning_rate * record->grad_b;
    return ulp_equal(w_recomputed, record->w_after, ulp_tol) &&
           ulp_equal(b_recomputed, record->b_after, ulp_tol);
}

int replay_run(RuntimeContext *ctx, const char *trace_path, uint64_t step,
               int ulp_tol) {
    TraceFile trace;
    uint64_t i;
    int rc;
    runtime_set_state(ctx, RUNTIME_STATE_TRACE_LOADED);
    rc = load_trace_or_return(trace_path, &trace);
    if (rc != DGRR_EXIT_OK) {
        runtime_set_state(ctx, RUNTIME_STATE_ERROR);
        return rc;
    }
    if (step >= trace.header.step_count) {
        trace_free(&trace);
        fprintf(stderr, "replay: step out of bounds\n");
        return DGRR_EXIT_USAGE;
    }
    runtime_set_state(ctx, RUNTIME_STATE_REPLAYING);
    for (i = 0; i <= step; ++i) {
        if (!verify_step(&trace.header, &trace.records[i], ulp_tol)) {
            fprintf(stderr, "replay integrity failure at step %llu\n",
                    (unsigned long long)i);
            trace_free(&trace);
            runtime_set_state(ctx, RUNTIME_STATE_ERROR);
            return DGRR_EXIT_REPLAY_INTEGRITY;
        }
    }
    printf("replay: OK\n");
    printf("  step : %llu\n", (unsigned long long)step);
    printf("  w    : %.12f\n", trace.records[step].w_after);
    printf("  b    : %.12f\n", trace.records[step].b_after);
    trace_free(&trace);
    runtime_set_state(ctx, RUNTIME_STATE_IDLE);
    return DGRR_EXIT_OK;
}

int rollback_to(RuntimeContext *ctx, const char *trace_path, uint64_t step,
                int ulp_tol) {
    TraceFile trace;
    int rc;
    (void)ulp_tol;
    runtime_set_state(ctx, RUNTIME_STATE_TRACE_LOADED);
    rc = load_trace_or_return(trace_path, &trace);
    if (rc != DGRR_EXIT_OK) {
        runtime_set_state(ctx, RUNTIME_STATE_ERROR);
        return rc;
    }
    if (step >= trace.header.step_count) {
        trace_free(&trace);
        fprintf(stderr, "rollback: step out of bounds\n");
        return DGRR_EXIT_USAGE;
    }
    runtime_set_state(ctx, RUNTIME_STATE_INSPECTING);
    printf("rollback:\n");
    printf("  step : %llu\n", (unsigned long long)step);
    printf("  w    : %.12f\n", trace.records[step].w_after);
    printf("  b    : %.12f\n", trace.records[step].b_after);
    trace_free(&trace);
    runtime_set_state(ctx, RUNTIME_STATE_IDLE);
    return DGRR_EXIT_OK;
}
