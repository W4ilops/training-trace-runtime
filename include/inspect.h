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

#ifndef DGRR_INSPECT_H
#define DGRR_INSPECT_H

#include <stdbool.h>
#include <stdint.h>

#include "runtime.h"

typedef struct {
    bool diverged;
    uint64_t first_divergence_step;
    double expected_w;
    double actual_w;
    double expected_b;
    double actual_b;
    double expected_loss;
    double actual_loss;
    int ulp_distance_w;
    int ulp_distance_b;
} DivergenceReport;

int inspect_step(RuntimeContext *ctx, const char *trace_path, uint64_t step);
int compare_traces(RuntimeContext *ctx, const char *path_a, const char *path_b,
                   int ulp_tol, DivergenceReport *report);

#endif /* DGRR_INSPECT_H */
