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

#include <limits.h>
#include <math.h>

#include "model.h"
#include "test_runner.h"

static void gradient_known_values(void) {
    LinearModel model = {0.5, 0.1};
    Gradient grad = model_gradient(&model, 2.0, 3.0);
    ASSERT_EQ_DOUBLE_ULP(grad.grad_w, -7.6, 2);
    ASSERT_EQ_DOUBLE_ULP(grad.grad_b, -3.8, 2);
}

static void update_reduces_loss(void) {
    LinearModel model = {0.0, 0.0};
    double x = 1.0;
    double y = 2.0;
    double before = model_loss(model_forward(&model, x), y);
    Gradient grad = model_gradient(&model, x, y);
    model_apply_gradient(&model, &grad, 0.1);
    ASSERT(model_loss(model_forward(&model, x), y) < before);
}

static void kahan_stability_gap(void) {
    int i;
    double naive_small = 0.0;
    double kahan_small = 0.0;
    double comp_small = 0.0;
    double naive_large = 1.0;
    double kahan_large = 1.0;
    double comp_large = 0.0;
    for (i = 1; i <= 1000; ++i) {
        naive_small += 1e-6;
        kahan_add(1e-6, &kahan_small, &comp_small);
    }
    for (i = 0; i < 1000000; ++i) {
        naive_large += 1e-16;
        kahan_add(1e-16, &kahan_large, &comp_large);
    }
    ASSERT(fabs(naive_small - kahan_small) < 1e-15);
    ASSERT(fabs(naive_large - kahan_large) > 0.0);
}

static void ulp_distance_opposite_signs(void) {
    /* Values of opposite sign with magnitude >= 2.0 used to overflow the
     * signed subtraction in ulp_distance_double (caught by UBSan). */
    ASSERT(ulp_distance_double(3.0, -3.0) == INT_MAX);
    ASSERT(ulp_distance_double(-3.0, 3.0) == INT_MAX);
    ASSERT(ulp_distance_double(1e300, -1e300) == INT_MAX);
    ASSERT(ulp_distance_double(0.0, -0.0) == 0);
}

void register_test_model(void) {
    RUN_TEST("test_model", gradient_known_values);
    RUN_TEST("test_model", update_reduces_loss);
    RUN_TEST("test_model", kahan_stability_gap);
    RUN_TEST("test_model", ulp_distance_opposite_signs);
}
