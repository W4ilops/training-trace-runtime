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

#include "runtime.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "inspect.h"
#include "replay.h"
#include "train.h"

typedef struct {
    uint64_t steps;
    double lr;
    uint64_t seed;
    const char *out_path;
} TrainArgs;

typedef struct {
    uint64_t step;
    const char *trace_path;
} StepArgs;

typedef struct {
    const char *path_a;
    const char *path_b;
    int ulp_tol;
} CompareArgs;

static int parse_u64(const char *value, uint64_t *out) {
    char *end = NULL;
    unsigned long long parsed;
    /* strtoull accepts a leading '-' and silently wraps it ("-1" becomes
     * 18446744073709551615), so require the value to start with a digit. */
    if (value[0] < '0' || value[0] > '9') {
        return -1;
    }
    errno = 0;
    parsed = strtoull(value, &end, 10);
    if (errno != 0 || end == value || *end != '\0') {
        return -1;
    }
    *out = (uint64_t)parsed;
    return 0;
}

static int parse_int(const char *value, int *out) {
    char *end = NULL;
    long parsed;
    errno = 0;
    parsed = strtol(value, &end, 10);
    if (errno != 0 || end == value || *end != '\0' || parsed < 0 ||
        parsed > INT_MAX) {
        return -1;
    }
    *out = (int)parsed;
    return 0;
}

static int parse_double(const char *value, double *out) {
    char *end = NULL;
    errno = 0;
    *out = strtod(value, &end);
    if (errno != 0 || end == value || *end != '\0') {
        return -1;
    }
    return 0;
}

static void print_usage(void) {
    fprintf(stderr, "usage:\n");
    fprintf(stderr, "  dgrr train [--steps N] [--lr FLOAT] [--seed UINT64] [--out PATH]\n");
    fprintf(stderr, "  dgrr replay --step S [--trace PATH]\n");
    fprintf(stderr, "  dgrr inspect --step S [--trace PATH]\n");
    fprintf(stderr, "  dgrr rollback --step S [--trace PATH]\n");
    fprintf(stderr, "  dgrr compare --a PATH_A --b PATH_B [--ulp-tol N]\n");
}

static int parse_train_args(int argc, char **argv, TrainArgs *args) {
    int i;
    args->steps = DGRR_DEFAULT_STEPS;
    args->lr = DGRR_DEFAULT_LR;
    args->seed = DGRR_DEFAULT_SEED;
    args->out_path = DGRR_DEFAULT_TRACE_PATH;
    for (i = 2; i < argc; i += 2) {
        if (i + 1 >= argc) {
            return -1;
        }
        if (strcmp(argv[i], "--steps") == 0) {
            if (parse_u64(argv[i + 1], &args->steps) != 0) {
                return -1;
            }
        } else if (strcmp(argv[i], "--lr") == 0) {
            if (parse_double(argv[i + 1], &args->lr) != 0) {
                return -1;
            }
        } else if (strcmp(argv[i], "--seed") == 0) {
            if (parse_u64(argv[i + 1], &args->seed) != 0) {
                return -1;
            }
        } else if (strcmp(argv[i], "--out") == 0) {
            args->out_path = argv[i + 1];
        } else {
            return -1;
        }
    }
    return 0;
}

static int parse_step_args(int argc, char **argv, StepArgs *args) {
    int i;
    int has_step = 0;
    args->trace_path = DGRR_DEFAULT_TRACE_PATH;
    args->step = 0u;
    for (i = 2; i < argc; i += 2) {
        if (i + 1 >= argc) {
            return -1;
        }
        if (strcmp(argv[i], "--step") == 0) {
            has_step = 1;
            if (parse_u64(argv[i + 1], &args->step) != 0) {
                return -1;
            }
        } else if (strcmp(argv[i], "--trace") == 0) {
            args->trace_path = argv[i + 1];
        } else {
            return -1;
        }
    }
    return has_step ? 0 : -1;
}

static int parse_compare_args(int argc, char **argv, CompareArgs *args) {
    int i;
    int has_a = 0;
    int has_b = 0;
    args->path_a = NULL;
    args->path_b = NULL;
    args->ulp_tol = DGRR_MAX_ULP_DIFF;
    for (i = 2; i < argc; i += 2) {
        if (i + 1 >= argc) {
            return -1;
        }
        if (strcmp(argv[i], "--a") == 0) {
            has_a = 1;
            args->path_a = argv[i + 1];
        } else if (strcmp(argv[i], "--b") == 0) {
            has_b = 1;
            args->path_b = argv[i + 1];
        } else if (strcmp(argv[i], "--ulp-tol") == 0) {
            if (parse_int(argv[i + 1], &args->ulp_tol) != 0) {
                return -1;
            }
        } else {
            return -1;
        }
    }
    return (has_a && has_b) ? 0 : -1;
}

static int run_train(RuntimeContext *ctx, int argc, char **argv) {
    TrainArgs args;
    if (parse_train_args(argc, argv, &args) != 0) {
        return DGRR_EXIT_USAGE;
    }
    return train_run(ctx, args.steps, args.lr, args.seed, args.out_path);
}

static int run_replay(RuntimeContext *ctx, int argc, char **argv) {
    StepArgs args;
    if (parse_step_args(argc, argv, &args) != 0) {
        return DGRR_EXIT_USAGE;
    }
    return replay_run(ctx, args.trace_path, args.step, DGRR_MAX_ULP_DIFF);
}

static int run_inspect(RuntimeContext *ctx, int argc, char **argv) {
    StepArgs args;
    if (parse_step_args(argc, argv, &args) != 0) {
        return DGRR_EXIT_USAGE;
    }
    return inspect_step(ctx, args.trace_path, args.step);
}

static int run_rollback(RuntimeContext *ctx, int argc, char **argv) {
    StepArgs args;
    if (parse_step_args(argc, argv, &args) != 0) {
        return DGRR_EXIT_USAGE;
    }
    return rollback_to(ctx, args.trace_path, args.step, DGRR_MAX_ULP_DIFF);
}

static int run_compare(RuntimeContext *ctx, int argc, char **argv) {
    CompareArgs args;
    DivergenceReport report;
    if (parse_compare_args(argc, argv, &args) != 0) {
        return DGRR_EXIT_USAGE;
    }
    return compare_traces(ctx, args.path_a, args.path_b, args.ulp_tol, &report);
}

/* test binary links runtime helpers from this file without CLI entrypoint */
#ifndef DGRR_TEST_BUILD
int main(int argc, char **argv) {
    RuntimeContext ctx;
    int rc;
    if (!runtime_is_little_endian()) {
        fprintf(stderr, "dgrr requires little-endian host\n");
        return DGRR_EXIT_TRACE_INVALID;
    }
    runtime_init(&ctx);
    if (argc < 2) {
        print_usage();
        return DGRR_EXIT_USAGE;
    }
    if (strcmp(argv[1], "train") == 0) {
        rc = run_train(&ctx, argc, argv);
    } else if (strcmp(argv[1], "replay") == 0) {
        rc = run_replay(&ctx, argc, argv);
    } else if (strcmp(argv[1], "inspect") == 0) {
        rc = run_inspect(&ctx, argc, argv);
    } else if (strcmp(argv[1], "rollback") == 0) {
        rc = run_rollback(&ctx, argc, argv);
    } else if (strcmp(argv[1], "compare") == 0) {
        rc = run_compare(&ctx, argc, argv);
    } else {
        print_usage();
        rc = DGRR_EXIT_USAGE;
    }
    return rc;
}
#endif
