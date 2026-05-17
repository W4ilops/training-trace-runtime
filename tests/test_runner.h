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

#ifndef DGRR_TEST_RUNNER_H
#define DGRR_TEST_RUNNER_H

#include <stddef.h>

void test_register(const char *suite, const char *name, void (*fn)(void));
void test_fail_impl(const char *expr, const char *file, int line);
void test_fail_msg_impl(const char *message, const char *file, int line);
void test_assert_double_ulp_impl(double a, double b, int ulp,
                                 const char *file, int line);

#define ASSERT(expr)                                                            \
    do {                                                                        \
        if (!(expr)) {                                                          \
            test_fail_impl(#expr, __FILE__, __LINE__);                         \
            return;                                                             \
        }                                                                       \
    } while (0)

#define ASSERT_FAIL(expr)                                                       \
    do {                                                                        \
        if (expr) {                                                             \
            test_fail_msg_impl("ASSERT_FAIL(" #expr ") expected false",         \
                               __FILE__, __LINE__);                             \
            return;                                                             \
        }                                                                       \
    } while (0)

#define ASSERT_EQ_DOUBLE_ULP(a, b, ulp)                                         \
    do {                                                                        \
        test_assert_double_ulp_impl((a), (b), (ulp), __FILE__, __LINE__);      \
    } while (0)

#define RUN_TEST(suite, fn) test_register((suite), #fn, (fn))

#endif /* DGRR_TEST_RUNNER_H */
