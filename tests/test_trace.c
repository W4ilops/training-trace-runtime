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
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "runtime.h"
#include "test_runner.h"
#include "trace.h"

static void make_temp_path(char *out, size_t size, const char *tag) {
    static unsigned int id = 0u;
    snprintf(out, size, "/tmp/dgrr_%s_%u.trace", tag, id++);
}

static void init_header(TraceHeader *header, uint64_t steps) {
    memset(header, 0, sizeof(*header));
    header->seed = 1234u;
    header->step_count = steps;
    header->learning_rate = 0.01;
    header->created_at = 1700000000;
}

static int write_sample_trace(const char *path, uint64_t steps) {
    TraceHeader header;
    TraceRecord *records = NULL;
    uint64_t i;
    init_header(&header, steps);
    if (steps > 0) {
        records = calloc((size_t)steps, sizeof(*records));
        if (records == NULL) {
            return -1;
        }
    }
    for (i = 0; i < steps; ++i) {
        records[i].step_id = i;
        records[i].w_before = 0.1 * (double)i;
        records[i].b_before = 0.01 * (double)i;
        records[i].grad_w = 0.001 * (double)i;
        records[i].grad_b = 0.0001 * (double)i;
        records[i].w_after = records[i].w_before - header.learning_rate * records[i].grad_w;
        records[i].b_after = records[i].b_before - header.learning_rate * records[i].grad_b;
        records[i].loss = 0.5 * (double)i;
    }
    if (trace_write_file(path, &header, records) != TRACE_OK) {
        free(records);
        return -1;
    }
    free(records);
    return 0;
}

static int copy_n_bytes(const char *src, const char *dst, long max_bytes) {
    FILE *in = fopen(src, "rb");
    FILE *out = fopen(dst, "wb");
    char buf[4096];
    long remaining = max_bytes;
    if (in == NULL || out == NULL) {
        if (in != NULL) {
            fclose(in);
        }
        if (out != NULL) {
            fclose(out);
        }
        return -1;
    }
    while (remaining > 0) {
        size_t chunk = (remaining > (long)sizeof(buf)) ? sizeof(buf) : (size_t)remaining;
        size_t got = fread(buf, 1u, chunk, in);
        if (got == 0u) {
            break;
        }
        if (fwrite(buf, 1u, got, out) != got) {
            fclose(in);
            fclose(out);
            return -1;
        }
        remaining -= (long)got;
    }
    fclose(in);
    fclose(out);
    return 0;
}

static long file_size_of(const char *path) {
    FILE *fp = fopen(path, "rb");
    long size;
    if (fp == NULL) {
        return -1;
    }
    if (fseek(fp, 0L, SEEK_END) != 0) {
        fclose(fp);
        return -1;
    }
    size = ftell(fp);
    fclose(fp);
    return size;
}

static int xor_byte(const char *path, long offset) {
    FILE *fp = fopen(path, "r+b");
    int c;
    if (fp == NULL) {
        return -1;
    }
    if (fseek(fp, offset, SEEK_SET) != 0) {
        fclose(fp);
        return -1;
    }
    c = fgetc(fp);
    if (c == EOF || fseek(fp, offset, SEEK_SET) != 0) {
        fclose(fp);
        return -1;
    }
    if (fputc(c ^ 0xff, fp) == EOF) {
        fclose(fp);
        return -1;
    }
    fclose(fp);
    return 0;
}

static void write_read_roundtrip_100_records(void) {
    char path[128];
    TraceFile loaded;
    TraceError err;
    uint64_t i;
    make_temp_path(path, sizeof(path), "trace_roundtrip");
    ASSERT(write_sample_trace(path, 100) == 0);
    err = trace_read_file(path, &loaded);
    ASSERT(err == TRACE_OK);
    ASSERT(loaded.header.step_count == 100u);
    for (i = 0; i < 100u; ++i) {
        ASSERT(loaded.records[i].step_id == i);
        ASSERT_EQ_DOUBLE_ULP(loaded.records[i].w_before, 0.1 * (double)i, 2);
        ASSERT_EQ_DOUBLE_ULP(loaded.records[i].loss, 0.5 * (double)i, 2);
    }
    trace_free(&loaded);
    remove(path);
}

static void truncated_file_rejected(void) {
    char good[128];
    char bad[128];
    long size;
    TraceValidationResult res;
    make_temp_path(good, sizeof(good), "trace_good");
    make_temp_path(bad, sizeof(bad), "trace_trunc");
    ASSERT(write_sample_trace(good, 100) == 0);
    size = file_size_of(good);
    ASSERT(size > 4);
    ASSERT(copy_n_bytes(good, bad, size - 4) == 0);
    res = trace_validate_path(bad);
    ASSERT(res.error == TRACE_ERR_MALFORMED);
    remove(good);
    remove(bad);
}

static void corrupt_record_crc_rejected(void) {
    char path[128];
    long offset;
    TraceValidationResult res;
    make_temp_path(path, sizeof(path), "trace_crc");
    ASSERT(write_sample_trace(path, 100) == 0);
    offset = (long)sizeof(TraceHeader) + 50L * (long)sizeof(TraceRecord) + 64L;
    ASSERT(xor_byte(path, offset) == 0);
    res = trace_validate_path(path);
    ASSERT(res.error == TRACE_ERR_RECORD_CORRUPT);
    ASSERT(res.bad_step == 50u);
    remove(path);
}

static void corrupt_record_data_rejected(void) {
    char path[128];
    long offset;
    TraceValidationResult res;
    make_temp_path(path, sizeof(path), "trace_data");
    ASSERT(write_sample_trace(path, 100) == 0);
    offset = (long)sizeof(TraceHeader) + 50L * (long)sizeof(TraceRecord) + 8L;
    ASSERT(xor_byte(path, offset) == 0);
    res = trace_validate_path(path);
    ASSERT(res.error == TRACE_ERR_RECORD_CORRUPT);
    ASSERT(res.bad_step == 50u);
    remove(path);
}

static void corrupt_reserved_header_rejected(void) {
    /* Bytes 36..63 of the header (created_at, _reserved) are outside the
     * header CRC and are only covered by file_crc32. */
    char path[128];
    TraceValidationResult res;
    make_temp_path(path, sizeof(path), "trace_reserved");
    ASSERT(write_sample_trace(path, 10) == 0);
    ASSERT(trace_validate_path(path).error == TRACE_OK);
    ASSERT(xor_byte(path, (long)offsetof(TraceHeader, _reserved) + 3L) == 0);
    res = trace_validate_path(path);
    ASSERT(res.error == TRACE_ERR_HEADER_CORRUPT);
    remove(path);
}

static void corrupt_created_at_rejected(void) {
    char path[128];
    TraceValidationResult res;
    make_temp_path(path, sizeof(path), "trace_created");
    ASSERT(write_sample_trace(path, 10) == 0);
    ASSERT(xor_byte(path, (long)offsetof(TraceHeader, created_at)) == 0);
    res = trace_validate_path(path);
    ASSERT(res.error == TRACE_ERR_HEADER_CORRUPT);
    remove(path);
}

static void corrupt_magic_rejected(void) {
    char path[128];
    TraceValidationResult res;
    make_temp_path(path, sizeof(path), "trace_magic");
    ASSERT(write_sample_trace(path, 100) == 0);
    ASSERT(xor_byte(path, 0L) == 0);
    res = trace_validate_path(path);
    ASSERT(res.error == TRACE_ERR_MALFORMED);
    remove(path);
}

static void step_id_out_of_order_rejected(void) {
    char src[128];
    char bad[128];
    TraceFile loaded;
    TraceValidationResult res;
    make_temp_path(src, sizeof(src), "trace_order_src");
    make_temp_path(bad, sizeof(bad), "trace_order_bad");
    ASSERT(write_sample_trace(src, 100) == 0);
    ASSERT(trace_read_file(src, &loaded) == TRACE_OK);
    loaded.records[10].step_id = 9u;
    ASSERT(trace_write_file(bad, &loaded.header, loaded.records) == TRACE_OK);
    trace_free(&loaded);
    res = trace_validate_path(bad);
    ASSERT(res.error == TRACE_ERR_SEMANTIC);
    ASSERT(res.bad_step == 10u);
    remove(src);
    remove(bad);
}

static void nan_loss_rejected(void) {
    char src[128];
    char bad[128];
    TraceFile loaded;
    TraceValidationResult res;
    make_temp_path(src, sizeof(src), "trace_nan_src");
    make_temp_path(bad, sizeof(bad), "trace_nan_bad");
    ASSERT(write_sample_trace(src, 100) == 0);
    ASSERT(trace_read_file(src, &loaded) == TRACE_OK);
    loaded.records[20].loss = NAN;
    ASSERT(trace_write_file(bad, &loaded.header, loaded.records) == TRACE_OK);
    trace_free(&loaded);
    res = trace_validate_path(bad);
    ASSERT(res.error == TRACE_ERR_SEMANTIC);
    ASSERT(res.bad_step == 20u);
    remove(src);
    remove(bad);
}

static void zero_step_count_valid(void) {
    char path[128];
    TraceHeader header;
    TraceValidationResult res;
    make_temp_path(path, sizeof(path), "trace_empty");
    init_header(&header, 0);
    ASSERT(trace_write_file(path, &header, NULL) == TRACE_OK);
    res = trace_validate_path(path);
    ASSERT(res.error == TRACE_OK);
    remove(path);
}

static void step_count_max_rejected(void) {
    char path[128];
    TraceHeader header;
    FILE *fp;
    TraceValidationResult res;
    make_temp_path(path, sizeof(path), "trace_max");
    memset(&header, 0, sizeof(header));
    header.magic[0] = DGRR_MAGIC_0;
    header.magic[1] = DGRR_MAGIC_1;
    header.magic[2] = DGRR_MAGIC_2;
    header.magic[3] = DGRR_MAGIC_3;
    header.version = DGRR_TRACE_VERSION;
    header.step_count = UINT64_MAX;
    header.learning_rate = 0.01;
    fp = fopen(path, "wb");
    ASSERT(fp != NULL);
    ASSERT(fwrite(&header, sizeof(header), 1u, fp) == 1u);
    ASSERT(fclose(fp) == 0);
    res = trace_validate_path(path);
    ASSERT(res.error == TRACE_ERR_MALFORMED);
    remove(path);
}

static void file_smaller_than_header_rejected(void) {
    char path[128];
    uint8_t tiny[32];
    TraceValidationResult res;
    make_temp_path(path, sizeof(path), "trace_tiny");
    memset(tiny, 0, sizeof(tiny));
    {
        FILE *fp = fopen(path, "wb");
        ASSERT(fp != NULL);
        ASSERT(fwrite(tiny, sizeof(tiny), 1u, fp) == 1u);
        ASSERT(fclose(fp) == 0);
    }
    res = trace_validate_path(path);
    ASSERT(res.error == TRACE_ERR_MALFORMED);
    remove(path);
}

static void step_count_overflow_rejected(void) {
    char path[128];
    TraceHeader header;
    TraceValidationResult res;
    uint64_t too_many = (uint64_t)(SIZE_MAX / sizeof(TraceRecord)) + 1u;
    make_temp_path(path, sizeof(path), "trace_ovf");
    memset(&header, 0, sizeof(header));
    header.magic[0] = DGRR_MAGIC_0;
    header.magic[1] = DGRR_MAGIC_1;
    header.magic[2] = DGRR_MAGIC_2;
    header.magic[3] = DGRR_MAGIC_3;
    header.version = DGRR_TRACE_VERSION;
    header.step_count = too_many;
    header.learning_rate = 0.01;
    {
        FILE *fp = fopen(path, "wb");
        ASSERT(fp != NULL);
        ASSERT(fwrite(&header, sizeof(header), 1u, fp) == 1u);
        ASSERT(fclose(fp) == 0);
    }
    res = trace_validate_path(path);
    ASSERT(res.error == TRACE_ERR_MALFORMED);
    remove(path);
}

static void all_zero_file_rejected(void) {
    char path[128];
    uint8_t zeros[64];
    TraceValidationResult res;
    make_temp_path(path, sizeof(path), "trace_zero");
    memset(zeros, 0, sizeof(zeros));
    {
        FILE *fp = fopen(path, "wb");
        ASSERT(fp != NULL);
        ASSERT(fwrite(zeros, sizeof(zeros), 1u, fp) == 1u);
        ASSERT(fclose(fp) == 0);
    }
    res = trace_validate_path(path);
    ASSERT(res.error == TRACE_ERR_MALFORMED);
    remove(path);
}

void register_test_trace(void) {
    RUN_TEST("test_trace", write_read_roundtrip_100_records);
    RUN_TEST("test_trace", truncated_file_rejected);
    RUN_TEST("test_trace", corrupt_record_crc_rejected);
    RUN_TEST("test_trace", corrupt_record_data_rejected);
    RUN_TEST("test_trace", corrupt_reserved_header_rejected);
    RUN_TEST("test_trace", corrupt_created_at_rejected);
    RUN_TEST("test_trace", corrupt_magic_rejected);
    RUN_TEST("test_trace", step_id_out_of_order_rejected);
    RUN_TEST("test_trace", nan_loss_rejected);
    RUN_TEST("test_trace", zero_step_count_valid);
    RUN_TEST("test_security", step_count_max_rejected);
    RUN_TEST("test_security", file_smaller_than_header_rejected);
    RUN_TEST("test_security", step_count_overflow_rejected);
    RUN_TEST("test_security", all_zero_file_rejected);
}
