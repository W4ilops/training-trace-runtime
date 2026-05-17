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

#ifndef DGRR_MODEL_H
#define DGRR_MODEL_H

typedef struct {
    double w;
    double b;
} LinearModel;

typedef struct {
    double grad_w;
    double grad_b;
} Gradient;

double model_forward(const LinearModel *model, double x);
double model_loss(double y_hat, double y);
Gradient model_gradient(const LinearModel *model, double x, double y);
void model_apply_gradient(LinearModel *model, const Gradient *grad, double lr);

double kahan_add(double value, double *sum, double *compensation);
int ulp_distance_double(double a, double b);
int ulp_equal(double a, double b, int max_ulp);

#endif /* DGRR_MODEL_H */
