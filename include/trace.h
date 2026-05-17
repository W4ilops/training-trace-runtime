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

#ifndef DGRR_TRACE_H
#define DGRR_TRACE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "runtime.h"

typedef enum {
    TRACE_OK = 0,
    TRACE_ERR_IO,
    TRACE_ERR_MALFORMED,
    TRACE_ERR_HEADER_CORRUPT,
    TRACE_ERR_RECORD_CORRUPT,
    TRACE_ERR_SEMANTIC
} TraceError;

typedef struct {
    uint8_t magic[4];
    uint16_t version;
    uint8_t _pad0[2];
    uint64_t seed;
    uint64_t step_count;
    double learning_rate;
    uint32_t file_crc32;
    uint32_t header_crc32;
    int64_t created_at;
    uint8_t _reserved[16];
} TraceHeader;

typedef struct {
    uint64_t step_id;
    double w_before;
    double b_before;
    double grad_w;
    double grad_b;
    double w_after;
    double b_after;
    double loss;
    uint32_t record_crc32;
    uint32_t _pad0;
} TraceRecord;

typedef struct {
    TraceError error;
    uint64_t bad_step;
    const char *message;
} TraceValidationResult;

typedef struct {
    TraceHeader header;
    TraceRecord *records;
} TraceFile;

_Static_assert(sizeof(TraceHeader) == 64, "TraceHeader must be 64 bytes");
_Static_assert(sizeof(TraceRecord) == 72, "TraceRecord must be 72 bytes");

const char *trace_error_name(TraceError err);
uint32_t trace_crc32(const void *data, size_t size);

TraceError trace_write_file(const char *path, const TraceHeader *header,
                            const TraceRecord *records);
TraceError trace_read_file(const char *path, TraceFile *out_trace);
void trace_free(TraceFile *trace);

TraceValidationResult trace_validate(const TraceHeader *header,
                                     const TraceRecord *records,
                                     size_t file_size);
TraceValidationResult trace_validate_path(const char *path);

bool trace_size_overflow(uint64_t step_count);

#endif /* DGRR_TRACE_H */
