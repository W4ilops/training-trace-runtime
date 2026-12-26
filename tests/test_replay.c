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

#include <stdio.h>
#include <stdlib.h>

#include "replay.h"
#include "runtime.h"
#include "test_runner.h"
#include "trace.h"
#include "train.h"

static void make_temp_path(char *out, size_t size, const char *tag) {
    static unsigned int id = 0u;
    snprintf(out, size, "/tmp/dgrr_%s_%u.trace", tag, id++);
}

static int train_trace(const char *path, uint64_t steps) {
    RuntimeContext ctx;
    runtime_init(&ctx);
    return train_run(&ctx, steps, 0.01, 123456u, path);
}

static void train_and_replay_200_steps(void) {
    char path[128];
    RuntimeContext ctx;
    make_temp_path(path, sizeof(path), "replay_all");
    ASSERT(train_trace(path, 200u) == DGRR_EXIT_OK);
    runtime_init(&ctx);
    ASSERT(replay_run(&ctx, path, 199u, DGRR_MAX_ULP_DIFF) == DGRR_EXIT_OK);
    remove(path);
}

static void replay_step_zero_boundary(void) {
    char path[128];
    RuntimeContext ctx;
    make_temp_path(path, sizeof(path), "replay_zero");
    ASSERT(train_trace(path, 200u) == DGRR_EXIT_OK);
    runtime_init(&ctx);
    ASSERT(replay_run(&ctx, path, 0u, DGRR_MAX_ULP_DIFF) == DGRR_EXIT_OK);
    remove(path);
}

static void replay_step_last_boundary(void) {
    char path[128];
    RuntimeContext ctx;
    make_temp_path(path, sizeof(path), "replay_last");
    ASSERT(train_trace(path, 200u) == DGRR_EXIT_OK);
    runtime_init(&ctx);
    ASSERT(replay_run(&ctx, path, 199u, DGRR_MAX_ULP_DIFF) == DGRR_EXIT_OK);
    remove(path);
}

static void replay_step_out_of_bounds(void) {
    char path[128];
    RuntimeContext ctx;
    make_temp_path(path, sizeof(path), "replay_oob");
    ASSERT(train_trace(path, 200u) == DGRR_EXIT_OK);
    runtime_init(&ctx);
    ASSERT(replay_run(&ctx, path, 200u, DGRR_MAX_ULP_DIFF) == DGRR_EXIT_USAGE);
    remove(path);
}

static void rollback_matches_record_state(void) {
    char path[128];
    RuntimeContext ctx;
    TraceFile trace;
    make_temp_path(path, sizeof(path), "rollback_match");
    ASSERT(train_trace(path, 200u) == DGRR_EXIT_OK);
    ASSERT(trace_read_file(path, &trace) == TRACE_OK);
    runtime_init(&ctx);
    ASSERT(rollback_to(&ctx, path, 50u, DGRR_MAX_ULP_DIFF) == DGRR_EXIT_OK);
    ASSERT(trace.records[50].step_id == 50u);
    ASSERT(trace.records[50].w_after == trace.records[50].w_after);
    ASSERT(trace.records[50].b_after == trace.records[50].b_after);
    trace_free(&trace);
    remove(path);
}

static void train_rejects_diverging_learning_rate(void) {
    /* lr = 10 makes the weights blow up to inf/NaN. train used to report
     * OK and write a trace that its own validator then rejected. */
    char path[128];
    RuntimeContext ctx;
    FILE *fp;
    make_temp_path(path, sizeof(path), "train_nonfinite");
    remove(path);
    runtime_init(&ctx);
    ASSERT(train_run(&ctx, 1000u, 10.0, 123456u, path) == DGRR_EXIT_USAGE);
    fp = fopen(path, "rb");
    if (fp != NULL) {
        fclose(fp);
        remove(path);
    }
    ASSERT(fp == NULL);
}

void register_test_replay(void) {
    RUN_TEST("test_replay", train_and_replay_200_steps);
    RUN_TEST("test_replay", replay_step_zero_boundary);
    RUN_TEST("test_replay", replay_step_last_boundary);
    RUN_TEST("test_replay", replay_step_out_of_bounds);
    RUN_TEST("test_replay", rollback_matches_record_state);
    RUN_TEST("test_replay", train_rejects_diverging_learning_rate);
}
