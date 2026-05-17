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

#ifndef DGRR_RUNTIME_H
#define DGRR_RUNTIME_H

#include <stdbool.h>
#include <stdint.h>

#define DGRR_TRACE_VERSION 1u
#define DGRR_MAGIC_0 'D'
#define DGRR_MAGIC_1 'G'
#define DGRR_MAGIC_2 'R'
#define DGRR_MAGIC_3 'R'
#define DGRR_DEFAULT_TRACE_PATH "./dgrr.trace"
#define DGRR_DEFAULT_STEPS 1000u
#define DGRR_DEFAULT_LR 0.01
#define DGRR_DEFAULT_SEED 0x4d595df4d0f33173ULL
#define DGRR_MAX_ULP_DIFF 4

/*
 * Floating-point determinism assumptions:
 * 1) IEEE-754 binary64 (double) semantics.
 * 2) Little-endian host for direct binary struct serialization.
 * 3) Arithmetic evaluation order is fixed in source and must not be reordered.
 */
typedef enum {
    RUNTIME_STATE_IDLE = 0,
    RUNTIME_STATE_TRAINING,
    RUNTIME_STATE_TRACE_LOADED,
    RUNTIME_STATE_REPLAYING,
    RUNTIME_STATE_INSPECTING,
    RUNTIME_STATE_COMPARING,
    RUNTIME_STATE_ERROR
} RuntimeState;

typedef enum {
    DGRR_EXIT_OK = 0,
    DGRR_EXIT_USAGE = 1,
    DGRR_EXIT_IO = 2,
    DGRR_EXIT_TRACE_INVALID = 3,
    DGRR_EXIT_DIVERGENCE = 4,
    DGRR_EXIT_REPLAY_INTEGRITY = 5
} DgrrExitCode;

typedef struct {
    RuntimeState state;
} RuntimeContext;

const char *runtime_state_name(RuntimeState state);
void runtime_init(RuntimeContext *ctx);
void runtime_set_state(RuntimeContext *ctx, RuntimeState next_state);
bool runtime_is_little_endian(void);

#endif /* DGRR_RUNTIME_H */
