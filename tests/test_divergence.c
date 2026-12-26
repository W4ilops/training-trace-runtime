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

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "inspect.h"
#include "model.h"
#include "runtime.h"
#include "test_runner.h"
#include "trace.h"
#include "train.h"

static void make_temp_path(char *out, size_t size, const char *tag) {
    static unsigned int id = 0u;
    snprintf(out, size, "dgrr_test_%s_%u.trace", tag, id++);
}

static int train_trace(const char *path, uint64_t steps, uint64_t seed) {
    RuntimeContext ctx;
    runtime_init(&ctx);
    return train_run(&ctx, steps, 0.01, seed, path);
}

static void compare_trace_with_itself(void) {
    char path[128];
    RuntimeContext ctx;
    DivergenceReport report;
    make_temp_path(path, sizeof(path), "cmp_self");
    ASSERT(train_trace(path, 200u, 999u) == DGRR_EXIT_OK);
    runtime_init(&ctx);
    ASSERT(compare_traces(&ctx, path, path, DGRR_MAX_ULP_DIFF, &report) == DGRR_EXIT_OK);
    ASSERT(!report.diverged);
    remove(path);
}

static void compare_detects_divergence_at_100(void) {
    char a[128];
    char b[128];
    RuntimeContext ctx;
    TraceFile tf;
    DivergenceReport report;
    uint64_t bits;
    make_temp_path(a, sizeof(a), "cmp_a");
    make_temp_path(b, sizeof(b), "cmp_b");
    ASSERT(train_trace(a, 200u, 123u) == DGRR_EXIT_OK);
    ASSERT(trace_read_file(a, &tf) == TRACE_OK);
    memcpy(&bits, &tf.records[100].w_after, sizeof(bits));
    bits ^= (1ULL << 20);
    memcpy(&tf.records[100].w_after, &bits, sizeof(bits));
    ASSERT(trace_write_file(b, &tf.header, tf.records) == TRACE_OK);
    trace_free(&tf);
    runtime_init(&ctx);
    ASSERT(compare_traces(&ctx, a, b, DGRR_MAX_ULP_DIFF, &report) ==
           DGRR_EXIT_DIVERGENCE);
    ASSERT(report.diverged);
    ASSERT(report.first_divergence_step == 100u);
    remove(a);
    remove(b);
}

static void ulp_distance_adjacent_double(void) {
    double a = 1.0;
    double b = nextafter(a, 2.0);
    ASSERT(ulp_distance_double(a, b) == 1);
}

static void identical_seed_no_divergence(void) {
    char a[128];
    char b[128];
    RuntimeContext ctx;
    DivergenceReport report;
    make_temp_path(a, sizeof(a), "cmp_seed_a");
    make_temp_path(b, sizeof(b), "cmp_seed_b");
    ASSERT(train_trace(a, 250u, 777u) == DGRR_EXIT_OK);
    ASSERT(train_trace(b, 250u, 777u) == DGRR_EXIT_OK);
    runtime_init(&ctx);
    ASSERT(compare_traces(&ctx, a, b, DGRR_MAX_ULP_DIFF, &report) == DGRR_EXIT_OK);
    ASSERT(!report.diverged);
    remove(a);
    remove(b);
}

void register_test_divergence(void) {
    RUN_TEST("test_divergence", compare_trace_with_itself);
    RUN_TEST("test_divergence", compare_detects_divergence_at_100);
    RUN_TEST("test_divergence", ulp_distance_adjacent_double);
    RUN_TEST("test_divergence", identical_seed_no_divergence);
}
