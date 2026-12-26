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

#include "model.h"

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

double model_forward(const LinearModel *model, double x) {
    return model->w * x + model->b;
}

double model_loss(double y_hat, double y) {
    double e = y_hat - y;
    return e * e;
}

Gradient model_gradient(const LinearModel *model, double x, double y) {
    Gradient grad;
    double y_hat = model_forward(model, x);
    double e = y_hat - y;
    grad.grad_w = 2.0 * e * x;
    grad.grad_b = 2.0 * e;
    return grad;
}

void model_apply_gradient(LinearModel *model, const Gradient *grad, double lr) {
    model->w = model->w - lr * grad->grad_w;
    model->b = model->b - lr * grad->grad_b;
}

double kahan_add(double value, double *sum, double *compensation) {
    double y = value - *compensation;
    double t = *sum + y;
    *compensation = (t - *sum) - y;
    *sum = t;
    return *sum;
}

static int64_t double_to_ordered_i64(double value) {
    int64_t bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    if (bits < 0) {
        bits = INT64_MIN - bits;
    }
    return bits;
}

int ulp_distance_double(double a, double b) {
    int64_t ai;
    int64_t bi;
    uint64_t diff;
    if (isnan(a) || isnan(b)) {
        return INT_MAX;
    }
    ai = double_to_ordered_i64(a);
    bi = double_to_ordered_i64(b);
    diff = (ai >= bi) ? (uint64_t)ai - (uint64_t)bi : (uint64_t)bi - (uint64_t)ai;
    if (diff > (uint64_t)INT_MAX) {
        return INT_MAX;
    }
    return (int)diff;
}

int ulp_equal(double a, double b, int max_ulp) {
    if (max_ulp < 0) {
        return 0;
    }
    if (isinf(a) || isinf(b)) {
        return a == b;
    }
    return ulp_distance_double(a, b) <= max_ulp;
}
