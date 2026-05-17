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

#include "inspect.h"

#include <stdio.h>
#include <string.h>

#include "model.h"
#include "trace.h"

static int map_trace_error(TraceError err) {
    if (err == TRACE_ERR_IO) {
        return DGRR_EXIT_IO;
    }
    return DGRR_EXIT_TRACE_INVALID;
}

static int load_trace(const char *path, TraceFile *trace) {
    TraceError err = trace_read_file(path, trace);
    if (err != TRACE_OK) {
        fprintf(stderr, "trace load failed: %s\n", trace_error_name(err));
        return map_trace_error(err);
    }
    return DGRR_EXIT_OK;
}

int inspect_step(RuntimeContext *ctx, const char *trace_path, uint64_t step) {
    TraceFile trace;
    int rc;
    runtime_set_state(ctx, RUNTIME_STATE_TRACE_LOADED);
    rc = load_trace(trace_path, &trace);
    if (rc != DGRR_EXIT_OK) {
        runtime_set_state(ctx, RUNTIME_STATE_ERROR);
        return rc;
    }
    if (step >= trace.header.step_count) {
        trace_free(&trace);
        fprintf(stderr, "inspect: step out of bounds\n");
        return DGRR_EXIT_USAGE;
    }
    runtime_set_state(ctx, RUNTIME_STATE_INSPECTING);
    printf("inspect:\n");
    printf("  step_id  : %llu\n", (unsigned long long)trace.records[step].step_id);
    printf("  w_before : %.12f\n", trace.records[step].w_before);
    printf("  b_before : %.12f\n", trace.records[step].b_before);
    printf("  grad_w   : %.12f\n", trace.records[step].grad_w);
    printf("  grad_b   : %.12f\n", trace.records[step].grad_b);
    printf("  w_after  : %.12f\n", trace.records[step].w_after);
    printf("  b_after  : %.12f\n", trace.records[step].b_after);
    printf("  loss     : %.12f\n", trace.records[step].loss);
    trace_free(&trace);
    runtime_set_state(ctx, RUNTIME_STATE_IDLE);
    return DGRR_EXIT_OK;
}

static void clear_report(DivergenceReport *report) {
    memset(report, 0, sizeof(*report));
    report->diverged = false;
}

static void fill_divergence(DivergenceReport *report, uint64_t step,
                            const TraceRecord *a, const TraceRecord *b) {
    report->diverged = true;
    report->first_divergence_step = step;
    report->expected_w = a->w_after;
    report->actual_w = b->w_after;
    report->expected_b = a->b_after;
    report->actual_b = b->b_after;
    report->expected_loss = a->loss;
    report->actual_loss = b->loss;
    report->ulp_distance_w = ulp_distance_double(a->w_after, b->w_after);
    report->ulp_distance_b = ulp_distance_double(a->b_after, b->b_after);
}

int compare_traces(RuntimeContext *ctx, const char *path_a, const char *path_b,
                   int ulp_tol, DivergenceReport *report) {
    TraceFile a;
    TraceFile b;
    uint64_t i;
    uint64_t min_steps;
    int rc;
    clear_report(report);
    runtime_set_state(ctx, RUNTIME_STATE_TRACE_LOADED);
    rc = load_trace(path_a, &a);
    if (rc != DGRR_EXIT_OK) {
        runtime_set_state(ctx, RUNTIME_STATE_ERROR);
        return rc;
    }
    rc = load_trace(path_b, &b);
    if (rc != DGRR_EXIT_OK) {
        trace_free(&a);
        runtime_set_state(ctx, RUNTIME_STATE_ERROR);
        return rc;
    }
    runtime_set_state(ctx, RUNTIME_STATE_COMPARING);
    min_steps = (a.header.step_count < b.header.step_count) ? a.header.step_count
                                                             : b.header.step_count;
    for (i = 0; i < min_steps; ++i) {
        int same_w = ulp_equal(a.records[i].w_after, b.records[i].w_after, ulp_tol);
        int same_b = ulp_equal(a.records[i].b_after, b.records[i].b_after, ulp_tol);
        int same_l = ulp_equal(a.records[i].loss, b.records[i].loss, ulp_tol);
        if (!(same_w && same_b && same_l)) {
            fill_divergence(report, i, &a.records[i], &b.records[i]);
            break;
        }
    }
    if (!report->diverged && a.header.step_count != b.header.step_count) {
        uint64_t step = min_steps;
        TraceRecord zero = {0};
        const TraceRecord *ra = &zero;
        const TraceRecord *rb = &zero;
        if (a.header.step_count > min_steps) {
            ra = &a.records[step];
        }
        if (b.header.step_count > min_steps) {
            rb = &b.records[step];
        }
        fill_divergence(report, step, ra, rb);
    }
    if (!report->diverged) {
        printf("compare: PASS (no divergence detected across %llu steps)\n",
               (unsigned long long)min_steps);
        trace_free(&a);
        trace_free(&b);
        runtime_set_state(ctx, RUNTIME_STATE_IDLE);
        return DGRR_EXIT_OK;
    }
    printf("compare: DIVERGENCE DETECTED\n");
    printf("  step         : %llu\n",
           (unsigned long long)report->first_divergence_step);
    printf("  w_expected   : %.9f\n", report->expected_w);
    printf("  w_actual     : %.9f\n", report->actual_w);
    printf("  w_ulp_dist   : %d\n", report->ulp_distance_w);
    printf("  b_expected   : %.9f\n", report->expected_b);
    printf("  b_actual     : %.9f\n", report->actual_b);
    printf("  loss_expected: %.9f\n", report->expected_loss);
    printf("  loss_actual  : %.9f\n", report->actual_loss);
    trace_free(&a);
    trace_free(&b);
    runtime_set_state(ctx, RUNTIME_STATE_IDLE);
    return DGRR_EXIT_DIVERGENCE;
}
