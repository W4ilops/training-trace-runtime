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

#include "train.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "model.h"
#include "trace.h"

static uint64_t xorshift64(uint64_t *state) {
    uint64_t x = *state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    *state = x;
    return x;
}

static double uniform_signed(uint64_t *state) {
    const double scale = 1.0 / 9007199254740992.0;
    uint64_t bits = xorshift64(state);
    double u = (double)(bits >> 11) * scale;
    return (u * 2.0) - 1.0;
}

static int map_trace_error(TraceError err) {
    if (err == TRACE_ERR_IO) {
        return DGRR_EXIT_IO;
    }
    return DGRR_EXIT_TRACE_INVALID;
}

static void fill_header(TraceHeader *header, uint64_t steps, double lr,
                        uint64_t seed) {
    header->seed = seed;
    header->step_count = steps;
    header->learning_rate = lr;
    header->file_crc32 = 0u;
    header->header_crc32 = 0u;
    header->created_at = (int64_t)time(NULL);
}

int train_run(RuntimeContext *ctx, uint64_t steps, double lr, uint64_t seed,
              const char *out_path) {
    LinearModel model = {0.0, 0.0};
    TraceHeader header;
    TraceRecord *records = NULL;
    uint64_t i;
    uint64_t state = seed;
    double loss_sum = 0.0;
    double loss_compensation = 0.0;
    TraceError write_err;
    if (!isfinite(lr) || lr <= 0.0 || trace_size_overflow(steps)) {
        return DGRR_EXIT_USAGE;
    }
    runtime_set_state(ctx, RUNTIME_STATE_TRAINING);
    if (steps > 0) {
        records = calloc((size_t)steps, sizeof(*records));
        if (records == NULL) {
            runtime_set_state(ctx, RUNTIME_STATE_ERROR);
            return DGRR_EXIT_IO;
        }
    }
    for (i = 0; i < steps; ++i) {
        double x = uniform_signed(&state);
        double y = 2.0 * x + 1.0;
        Gradient grad = model_gradient(&model, x, y);
        double y_hat = model_forward(&model, x);
        double loss = model_loss(y_hat, y);
        records[i].step_id = i;
        records[i].w_before = model.w;
        records[i].b_before = model.b;
        records[i].grad_w = grad.grad_w;
        records[i].grad_b = grad.grad_b;
        records[i].loss = loss;
        model_apply_gradient(&model, &grad, lr);
        records[i].w_after = model.w;
        records[i].b_after = model.b;
        if (!isfinite(model.w) || !isfinite(model.b) || !isfinite(loss) ||
            !isfinite(grad.grad_w) || !isfinite(grad.grad_b)) {
            fprintf(stderr, "train: non-finite value at step %llu (lr too large?)\n",
                    (unsigned long long)i);
            free(records);
            runtime_set_state(ctx, RUNTIME_STATE_ERROR);
            return DGRR_EXIT_USAGE;
        }
        kahan_add(loss, &loss_sum, &loss_compensation);
    }
    fill_header(&header, steps, lr, seed);
    write_err = trace_write_file(out_path, &header, records);
    free(records);
    if (write_err != TRACE_OK) {
        runtime_set_state(ctx, RUNTIME_STATE_ERROR);
        return map_trace_error(write_err);
    }
    runtime_set_state(ctx, RUNTIME_STATE_IDLE);
    printf("train: OK\n");
    printf("  steps      : %llu\n", (unsigned long long)steps);
    printf("  lr         : %.12f\n", lr);
    printf("  seed       : %llu\n", (unsigned long long)seed);
    printf("  final_w    : %.12f\n", model.w);
    printf("  final_b    : %.12f\n", model.b);
    printf("  loss_sum   : %.12f\n", loss_sum);
    printf("  trace_path : %s\n", out_path);
    return DGRR_EXIT_OK;
}
