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

#include "trace.h"

#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const uint32_t CRC32_TABLE[256] = {
    0x00000000u, 0x77073096u, 0xee0e612cu, 0x990951bau,
    0x076dc419u, 0x706af48fu, 0xe963a535u, 0x9e6495a3u,
    0x0edb8832u, 0x79dcb8a4u, 0xe0d5e91eu, 0x97d2d988u,
    0x09b64c2bu, 0x7eb17cbdu, 0xe7b82d07u, 0x90bf1d91u,
    0x1db71064u, 0x6ab020f2u, 0xf3b97148u, 0x84be41deu,
    0x1adad47du, 0x6ddde4ebu, 0xf4d4b551u, 0x83d385c7u,
    0x136c9856u, 0x646ba8c0u, 0xfd62f97au, 0x8a65c9ecu,
    0x14015c4fu, 0x63066cd9u, 0xfa0f3d63u, 0x8d080df5u,
    0x3b6e20c8u, 0x4c69105eu, 0xd56041e4u, 0xa2677172u,
    0x3c03e4d1u, 0x4b04d447u, 0xd20d85fdu, 0xa50ab56bu,
    0x35b5a8fau, 0x42b2986cu, 0xdbbbc9d6u, 0xacbcf940u,
    0x32d86ce3u, 0x45df5c75u, 0xdcd60dcfu, 0xabd13d59u,
    0x26d930acu, 0x51de003au, 0xc8d75180u, 0xbfd06116u,
    0x21b4f4b5u, 0x56b3c423u, 0xcfba9599u, 0xb8bda50fu,
    0x2802b89eu, 0x5f058808u, 0xc60cd9b2u, 0xb10be924u,
    0x2f6f7c87u, 0x58684c11u, 0xc1611dabu, 0xb6662d3du,
    0x76dc4190u, 0x01db7106u, 0x98d220bcu, 0xefd5102au,
    0x71b18589u, 0x06b6b51fu, 0x9fbfe4a5u, 0xe8b8d433u,
    0x7807c9a2u, 0x0f00f934u, 0x9609a88eu, 0xe10e9818u,
    0x7f6a0dbbu, 0x086d3d2du, 0x91646c97u, 0xe6635c01u,
    0x6b6b51f4u, 0x1c6c6162u, 0x856530d8u, 0xf262004eu,
    0x6c0695edu, 0x1b01a57bu, 0x8208f4c1u, 0xf50fc457u,
    0x65b0d9c6u, 0x12b7e950u, 0x8bbeb8eau, 0xfcb9887cu,
    0x62dd1ddfu, 0x15da2d49u, 0x8cd37cf3u, 0xfbd44c65u,
    0x4db26158u, 0x3ab551ceu, 0xa3bc0074u, 0xd4bb30e2u,
    0x4adfa541u, 0x3dd895d7u, 0xa4d1c46du, 0xd3d6f4fbu,
    0x4369e96au, 0x346ed9fcu, 0xad678846u, 0xda60b8d0u,
    0x44042d73u, 0x33031de5u, 0xaa0a4c5fu, 0xdd0d7cc9u,
    0x5005713cu, 0x270241aau, 0xbe0b1010u, 0xc90c2086u,
    0x5768b525u, 0x206f85b3u, 0xb966d409u, 0xce61e49fu,
    0x5edef90eu, 0x29d9c998u, 0xb0d09822u, 0xc7d7a8b4u,
    0x59b33d17u, 0x2eb40d81u, 0xb7bd5c3bu, 0xc0ba6cadu,
    0xedb88320u, 0x9abfb3b6u, 0x03b6e20cu, 0x74b1d29au,
    0xead54739u, 0x9dd277afu, 0x04db2615u, 0x73dc1683u,
    0xe3630b12u, 0x94643b84u, 0x0d6d6a3eu, 0x7a6a5aa8u,
    0xe40ecf0bu, 0x9309ff9du, 0x0a00ae27u, 0x7d079eb1u,
    0xf00f9344u, 0x8708a3d2u, 0x1e01f268u, 0x6906c2feu,
    0xf762575du, 0x806567cbu, 0x196c3671u, 0x6e6b06e7u,
    0xfed41b76u, 0x89d32be0u, 0x10da7a5au, 0x67dd4accu,
    0xf9b9df6fu, 0x8ebeeff9u, 0x17b7be43u, 0x60b08ed5u,
    0xd6d6a3e8u, 0xa1d1937eu, 0x38d8c2c4u, 0x4fdff252u,
    0xd1bb67f1u, 0xa6bc5767u, 0x3fb506ddu, 0x48b2364bu,
    0xd80d2bdau, 0xaf0a1b4cu, 0x36034af6u, 0x41047a60u,
    0xdf60efc3u, 0xa867df55u, 0x316e8eefu, 0x4669be79u,
    0xcb61b38cu, 0xbc66831au, 0x256fd2a0u, 0x5268e236u,
    0xcc0c7795u, 0xbb0b4703u, 0x220216b9u, 0x5505262fu,
    0xc5ba3bbeu, 0xb2bd0b28u, 0x2bb45a92u, 0x5cb36a04u,
    0xc2d7ffa7u, 0xb5d0cf31u, 0x2cd99e8bu, 0x5bdeae1du,
    0x9b64c2b0u, 0xec63f226u, 0x756aa39cu, 0x026d930au,
    0x9c0906a9u, 0xeb0e363fu, 0x72076785u, 0x05005713u,
    0x95bf4a82u, 0xe2b87a14u, 0x7bb12baeu, 0x0cb61b38u,
    0x92d28e9bu, 0xe5d5be0du, 0x7cdcefb7u, 0x0bdbdf21u,
    0x86d3d2d4u, 0xf1d4e242u, 0x68ddb3f8u, 0x1fda836eu,
    0x81be16cdu, 0xf6b9265bu, 0x6fb077e1u, 0x18b74777u,
    0x88085ae6u, 0xff0f6a70u, 0x66063bcau, 0x11010b5cu,
    0x8f659effu, 0xf862ae69u, 0x616bffd3u, 0x166ccf45u,
    0xa00ae278u, 0xd70dd2eeu, 0x4e048354u, 0x3903b3c2u,
    0xa7672661u, 0xd06016f7u, 0x4969474du, 0x3e6e77dbu,
    0xaed16a4au, 0xd9d65adcu, 0x40df0b66u, 0x37d83bf0u,
    0xa9bcae53u, 0xdebb9ec5u, 0x47b2cf7fu, 0x30b5ffe9u,
    0xbdbdf21cu, 0xcabac28au, 0x53b39330u, 0x24b4a3a6u,
    0xbad03605u, 0xcdd70693u, 0x54de5729u, 0x23d967bfu,
    0xb3667a2eu, 0xc4614ab8u, 0x5d681b02u, 0x2a6f2b94u,
    0xb40bbe37u, 0xc30c8ea1u, 0x5a05df1bu, 0x2d02ef8du
};

const char *runtime_state_name(RuntimeState state) {
    switch (state) {
    case RUNTIME_STATE_IDLE:
        return "IDLE";
    case RUNTIME_STATE_TRAINING:
        return "TRAINING";
    case RUNTIME_STATE_TRACE_LOADED:
        return "TRACE_LOADED";
    case RUNTIME_STATE_REPLAYING:
        return "REPLAYING";
    case RUNTIME_STATE_INSPECTING:
        return "INSPECTING";
    case RUNTIME_STATE_COMPARING:
        return "COMPARING";
    case RUNTIME_STATE_ERROR:
        return "ERROR";
    default:
        return "UNKNOWN";
    }
}

void runtime_init(RuntimeContext *ctx) {
    ctx->state = RUNTIME_STATE_IDLE;
}

void runtime_set_state(RuntimeContext *ctx, RuntimeState next_state) {
#ifdef DGRR_DEBUG
    fprintf(stderr, "[dgrr] state %s -> %s\n", runtime_state_name(ctx->state),
            runtime_state_name(next_state));
#endif
    ctx->state = next_state;
}

bool runtime_is_little_endian(void) {
    const uint16_t value = 1u;
    return *((const uint8_t *)&value) == 1u;
}

static uint32_t crc32_update(uint32_t crc, const uint8_t *data, size_t size) {
    size_t i;
    for (i = 0; i < size; ++i) {
        crc = CRC32_TABLE[(crc ^ data[i]) & 0xffu] ^ (crc >> 8);
    }
    return crc;
}

static uint32_t record_crc(const TraceRecord *rec) {
    return trace_crc32(rec, 64u);
}

static uint32_t normalized_file_crc(const TraceHeader *header,
                                    const TraceRecord *records);

static TraceValidationResult validation_result(TraceError err, uint64_t step,
                                               const char *message) {
    TraceValidationResult result;
    result.error = err;
    result.bad_step = step;
    result.message = message;
    return result;
}

static TraceValidationResult validate_stage1(const TraceHeader *header,
                                             size_t file_size) {
    uint64_t records_size_u64;
    size_t expected_size;
    if (file_size < sizeof(TraceHeader)) {
        return validation_result(TRACE_ERR_MALFORMED, 0, "file too small");
    }
    if (header->magic[0] != DGRR_MAGIC_0 || header->magic[1] != DGRR_MAGIC_1 ||
        header->magic[2] != DGRR_MAGIC_2 || header->magic[3] != DGRR_MAGIC_3) {
        return validation_result(TRACE_ERR_MALFORMED, 0, "bad magic");
    }
    if (header->version != DGRR_TRACE_VERSION) {
        return validation_result(TRACE_ERR_MALFORMED, 0, "unsupported version");
    }
    if (trace_size_overflow(header->step_count)) {
        return validation_result(TRACE_ERR_MALFORMED, 0, "step_count overflow");
    }
    records_size_u64 = header->step_count * (uint64_t)sizeof(TraceRecord);
    expected_size = sizeof(TraceHeader) + (size_t)records_size_u64;
    if (file_size != expected_size) {
        return validation_result(TRACE_ERR_MALFORMED, 0, "size mismatch");
    }
    return validation_result(TRACE_OK, 0, "ok");
}

static TraceValidationResult validate_stage2(const TraceHeader *header) {
    uint32_t expected = trace_crc32(header, 36u);
    if (expected != header->header_crc32) {
        return validation_result(TRACE_ERR_HEADER_CORRUPT, 0,
                                 "header crc mismatch");
    }
    return validation_result(TRACE_OK, 0, "ok");
}

static TraceValidationResult validate_stage3(const TraceHeader *header,
                                             const TraceRecord *records) {
    uint64_t i;
    for (i = 0; i < header->step_count; ++i) {
        if (record_crc(&records[i]) != records[i].record_crc32) {
            return validation_result(TRACE_ERR_RECORD_CORRUPT, i,
                                     "record crc mismatch");
        }
    }
    return validation_result(TRACE_OK, 0, "ok");
}

static int finite_record(const TraceRecord *record) {
    return isfinite(record->w_before) && isfinite(record->b_before) &&
           isfinite(record->grad_w) && isfinite(record->grad_b) &&
           isfinite(record->w_after) && isfinite(record->b_after) &&
           isfinite(record->loss);
}

static TraceValidationResult validate_stage4(const TraceHeader *header,
                                             const TraceRecord *records) {
    uint64_t i;
    if (!isfinite(header->learning_rate) || header->learning_rate <= 0.0) {
        return validation_result(TRACE_ERR_SEMANTIC, 0, "bad learning rate");
    }
    for (i = 0; i < header->step_count; ++i) {
        if (records[i].step_id != i) {
            return validation_result(TRACE_ERR_SEMANTIC, i, "step_id out of order");
        }
        if (!finite_record(&records[i])) {
            return validation_result(TRACE_ERR_SEMANTIC, i, "non-finite value");
        }
    }
    return validation_result(TRACE_OK, 0, "ok");
}

static int load_bytes(FILE *fp, void *ptr, size_t size) {
    return fread(ptr, 1u, size, fp) == size ? 0 : -1;
}

static int trace_file_size(FILE *fp, size_t *size_out) {
    long file_size;
    if (fseek(fp, 0L, SEEK_END) != 0) {
        return -1;
    }
    file_size = ftell(fp);
    if (file_size < 0) {
        return -1;
    }
    if (fseek(fp, 0L, SEEK_SET) != 0) {
        return -1;
    }
    *size_out = (size_t)file_size;
    return 0;
}

static TraceValidationResult load_raw_trace(const char *path, TraceHeader *header,
                                            TraceRecord **records,
                                            size_t *file_size) {
    FILE *fp = fopen(path, "rb");
    TraceRecord *tmp_records = NULL;
    size_t record_count_size = 0;
    size_t expected_size = sizeof(TraceHeader);
    if (fp == NULL) {
        return validation_result(TRACE_ERR_IO, 0, strerror(errno));
    }
    if (trace_file_size(fp, file_size) != 0 ||
        *file_size < sizeof(TraceHeader) ||
        load_bytes(fp, header, sizeof(TraceHeader)) != 0) {
        fclose(fp);
        return validation_result(TRACE_ERR_MALFORMED, 0, "cannot read header");
    }
    if (!trace_size_overflow(header->step_count)) {
        record_count_size = (size_t)header->step_count;
        expected_size = sizeof(TraceHeader) + record_count_size * sizeof(TraceRecord);
    }
    if (*file_size != expected_size) {
        fclose(fp);
        return validation_result(TRACE_ERR_MALFORMED, 0, "size mismatch");
    }
    if (record_count_size > 0) {
        tmp_records = calloc(record_count_size, sizeof(TraceRecord));
        if (tmp_records == NULL) {
            fclose(fp);
            return validation_result(TRACE_ERR_IO, 0, "allocation failure");
        }
        if (load_bytes(fp, tmp_records, record_count_size * sizeof(TraceRecord)) != 0) {
            free(tmp_records);
            fclose(fp);
            return validation_result(TRACE_ERR_MALFORMED, 0, "cannot read records");
        }
    }
    fclose(fp);
    *records = tmp_records;
    return validation_result(TRACE_OK, 0, "ok");
}

const char *trace_error_name(TraceError err) {
    switch (err) {
    case TRACE_OK:
        return "TRACE_OK";
    case TRACE_ERR_IO:
        return "TRACE_ERR_IO";
    case TRACE_ERR_MALFORMED:
        return "TRACE_ERR_MALFORMED";
    case TRACE_ERR_HEADER_CORRUPT:
        return "TRACE_ERR_HEADER_CORRUPT";
    case TRACE_ERR_RECORD_CORRUPT:
        return "TRACE_ERR_RECORD_CORRUPT";
    case TRACE_ERR_SEMANTIC:
        return "TRACE_ERR_SEMANTIC";
    default:
        return "TRACE_ERR_UNKNOWN";
    }
}

uint32_t trace_crc32(const void *data, size_t size) {
    uint32_t crc = 0xffffffffu;
    crc = crc32_update(crc, (const uint8_t *)data, size);
    return crc ^ 0xffffffffu;
}

TraceValidationResult trace_validate(const TraceHeader *header,
                                     const TraceRecord *records,
                                     size_t file_size) {
    TraceValidationResult stage1 = validate_stage1(header, file_size);
    TraceValidationResult stage2;
    TraceValidationResult stage3;
    TraceValidationResult stage4;
    if (stage1.error != TRACE_OK) {
        return stage1;
    }
    stage2 = validate_stage2(header);
    if (stage2.error != TRACE_OK) {
        return stage2;
    }
    stage3 = validate_stage3(header, records);
    if (stage3.error != TRACE_OK) {
        return stage3;
    }
    stage4 = validate_stage4(header, records);
    if (stage4.error != TRACE_OK) {
        return stage4;
    }
    {
        TraceHeader normalized = *header;
        normalized.file_crc32 = 0u;
        normalized.header_crc32 = 0u;
        if (normalized_file_crc(&normalized, records) != header->file_crc32) {
            return validation_result(TRACE_ERR_HEADER_CORRUPT, 0,
                                     "file crc mismatch");
        }
    }
    return validation_result(TRACE_OK, 0, "ok");
}

TraceValidationResult trace_validate_path(const char *path) {
    TraceHeader header;
    TraceRecord *records = NULL;
    size_t file_size = 0;
    TraceValidationResult loaded = load_raw_trace(path, &header, &records, &file_size);
    TraceValidationResult validated;
    if (loaded.error != TRACE_OK) {
        return loaded;
    }
    validated = trace_validate(&header, records, file_size);
    free(records);
    return validated;
}

bool trace_size_overflow(uint64_t step_count) {
    const size_t max_records = (SIZE_MAX - sizeof(TraceHeader)) / sizeof(TraceRecord);
    return step_count > (uint64_t)max_records;
}

static TraceRecord normalize_record(const TraceRecord *input) {
    TraceRecord out = *input;
    out.record_crc32 = record_crc(&out);
    out._pad0 = 0u;
    return out;
}

static uint32_t normalized_file_crc(const TraceHeader *header,
                                    const TraceRecord *records) {
    uint32_t crc = 0xffffffffu;
    uint64_t i;
    crc = crc32_update(crc, (const uint8_t *)header, sizeof(TraceHeader));
    for (i = 0; i < header->step_count; ++i) {
        TraceRecord rec = normalize_record(&records[i]);
        crc = crc32_update(crc, (const uint8_t *)&rec, sizeof(TraceRecord));
    }
    return crc ^ 0xffffffffu;
}

TraceError trace_write_file(const char *path, const TraceHeader *header,
                            const TraceRecord *records) {
    FILE *fp;
    uint64_t i;
    TraceHeader out_header = *header;
    if (trace_size_overflow(header->step_count)) {
        return TRACE_ERR_MALFORMED;
    }
    memset(out_header._pad0, 0, sizeof(out_header._pad0));
    memset(out_header._reserved, 0, sizeof(out_header._reserved));
    out_header.magic[0] = DGRR_MAGIC_0;
    out_header.magic[1] = DGRR_MAGIC_1;
    out_header.magic[2] = DGRR_MAGIC_2;
    out_header.magic[3] = DGRR_MAGIC_3;
    out_header.version = DGRR_TRACE_VERSION;
    out_header.file_crc32 = 0u;
    out_header.header_crc32 = 0u;
    out_header.file_crc32 = normalized_file_crc(&out_header, records);
    out_header.header_crc32 = trace_crc32(&out_header, 36u);
    fp = fopen(path, "wb");
    if (fp == NULL) {
        return TRACE_ERR_IO;
    }
    if (fwrite(&out_header, sizeof(TraceHeader), 1u, fp) != 1u) {
        fclose(fp);
        return TRACE_ERR_IO;
    }
    for (i = 0; i < out_header.step_count; ++i) {
        TraceRecord rec = normalize_record(&records[i]);
        if (fwrite(&rec, sizeof(TraceRecord), 1u, fp) != 1u) {
            fclose(fp);
            return TRACE_ERR_IO;
        }
    }
    if (fclose(fp) != 0) {
        return TRACE_ERR_IO;
    }
    return TRACE_OK;
}

TraceError trace_read_file(const char *path, TraceFile *out_trace) {
    TraceHeader header;
    TraceRecord *records = NULL;
    size_t file_size = 0;
    TraceValidationResult loaded = load_raw_trace(path, &header, &records, &file_size);
    TraceValidationResult validated;
    if (loaded.error != TRACE_OK) {
        return loaded.error;
    }
    validated = trace_validate(&header, records, file_size);
    if (validated.error != TRACE_OK) {
        free(records);
        return validated.error;
    }
    out_trace->header = header;
    out_trace->records = records;
    return TRACE_OK;
}

void trace_free(TraceFile *trace) {
    if (trace != NULL) {
        free(trace->records);
        trace->records = NULL;
    }
}
