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

#include "test_runner.h"

#include <stdio.h>
#include <string.h>

#include "model.h"

#define MAX_TESTS 256
#define REASON_SIZE 256

typedef struct {
    const char *suite;
    const char *name;
    void (*fn)(void);
} TestCase;

static TestCase g_tests[MAX_TESTS];
static size_t g_test_count = 0u;
static int g_current_failed = 0;
static char g_failure_reason[REASON_SIZE];

void test_register(const char *suite, const char *name, void (*fn)(void)) {
    if (g_test_count < MAX_TESTS) {
        g_tests[g_test_count].suite = suite;
        g_tests[g_test_count].name = name;
        g_tests[g_test_count].fn = fn;
        ++g_test_count;
    }
}

static void set_failure(const char *message, const char *file, int line) {
    g_current_failed = 1;
    snprintf(g_failure_reason, sizeof(g_failure_reason), "%s:%d: %s", file, line,
             message);
}

void test_fail_impl(const char *expr, const char *file, int line) {
    set_failure(expr, file, line);
}

void test_fail_msg_impl(const char *message, const char *file, int line) {
    set_failure(message, file, line);
}

void test_assert_double_ulp_impl(double a, double b, int ulp, const char *file,
                                 int line) {
    if (!ulp_equal(a, b, ulp)) {
        char msg[128];
        snprintf(msg, sizeof(msg), "ULP mismatch: dist=%d tol=%d",
                 ulp_distance_double(a, b), ulp);
        set_failure(msg, file, line);
    }
}

extern void register_test_model(void);
extern void register_test_trace(void);
extern void register_test_replay(void);
extern void register_test_divergence(void);

static void register_all_tests(void) {
    register_test_model();
    register_test_trace();
    register_test_replay();
    register_test_divergence();
}

int main(void) {
    size_t i;
    int passed = 0;
    int failed = 0;
    register_all_tests();
    for (i = 0; i < g_test_count; ++i) {
        g_current_failed = 0;
        g_failure_reason[0] = '\0';
        g_tests[i].fn();
        if (g_current_failed) {
            ++failed;
            printf("[FAIL] %s: %s\n", g_tests[i].suite, g_tests[i].name);
            printf("       %s\n", g_failure_reason);
        } else {
            ++passed;
            printf("[PASS] %s: %s\n", g_tests[i].suite, g_tests[i].name);
        }
    }
    printf("result: %s. %d passed; %d failed.\n", failed == 0 ? "ok" : "FAILED", passed,
           failed);
    return failed == 0 ? 0 : 1;
}
