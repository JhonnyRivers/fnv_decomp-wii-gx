/* Streaming Bethesda record reader authored by Codex, 2026-12-30. */
#include "pal_records.h"
#include "../compat/endian_wii.h"
#include <string.h>
#include "../../../third_party/zlib-1.2.1/zlib.h"

int pal_records_init(PalRecordReader* r, PalFile* file) {
    if (!r || !file) return -1;
    memset(r, 0, sizeof(*r));
    r->file = file;
    r->size = pal_fs_size(file);
    if (r->size < 24) { r->failed = 1; return -1; }
    return 0;
}

int pal_records_next(PalRecordReader* r, PalRecord* out) {
    if (!r || !out || !r->file || r->failed) return -1;
    for (;;) {
        while (r->depth && r->next == r->ends[r->depth - 1]) --r->depth;
        int64_t end = r->depth ? r->ends[r->depth - 1] : r->size;
        if (r->next == end) return 0;
        unsigned char h[24];
        if (r->next > end || end - r->next < 24 ||
            pal_fs_seek(r->file, r->next, PAL_SEEK_SET) ||
            pal_fs_read(r->file, h, sizeof(h)) != sizeof(h)) break;
        uint32_t size = fnv_read_le32(h + 4);
        if (!memcmp(h, "GRUP", 4)) {
            if (size < 24 || size > (uint64_t)(end - r->next) ||
                r->depth == PAL_RECORD_MAX_DEPTH) break;
            uint32_t group_type = fnv_read_le32(h + 12);
            uint32_t cell = r->depth ? r->cells[r->depth - 1] : 0;
            if (group_type == 6 || group_type == 8 || group_type == 9 || group_type == 10)
                cell = fnv_read_le32(h + 8);
            r->cells[r->depth] = cell;
            r->ends[r->depth++] = r->next + size;
            r->next += 24;
            continue;
        }
        if (size > (uint64_t)(end - r->next - 24)) break;
        memcpy(out->type, h, 4);
        out->size = size;
        out->flags = fnv_read_le32(h + 8);
        out->form_id = fnv_read_le32(h + 12);
        out->cell_id = r->depth ? r->cells[r->depth - 1] : 0;
        out->payload_offset = r->next + 24;
        out->depth = r->depth;
        r->next += 24 + (int64_t)size;
        return 1;
    }
    r->failed = 1;
    return -1;
}

size_t pal_records_read(PalRecordReader* r, const PalRecord* record,
                        uint32_t offset, void* dst, size_t bytes) {
    if (!r || !r->file || !record || !dst || offset > record->size ||
        bytes > record->size - offset || record->payload_offset < 0 ||
        record->payload_offset > r->size ||
        record->size > (uint64_t)(r->size - record->payload_offset) ||
        pal_fs_seek(r->file, record->payload_offset + offset, PAL_SEEK_SET)) return 0;
    return pal_fs_read(r->file, dst, bytes);
}

int pal_records_payload(PalRecordReader* r, const PalRecord* record,
                        size_t limit, void** data, size_t* size) {
    if (!data || !size) return -1;
    *data = NULL; *size = 0;
    if (!r || !record || !record->size || record->size > limit) return -1;
    unsigned char* input = pal_alloc(record->size, 32, PAL_ARENA_AUTO);
    if (!input) return -1;
    if (pal_records_read(r, record, 0, input, record->size) != record->size) {
        pal_free(input); return -1;
    }
    if (!(record->flags & 0x40000)) {
        *data = input; *size = record->size; return 0;
    }
    if (record->size < 5) { pal_free(input); return -1; }
    uint32_t length = fnv_read_le32(input);
    if (!length || length > limit) { pal_free(input); return -1; }
    void* output = pal_alloc(length, 32, PAL_ARENA_AUTO);
    if (!output) { pal_free(input); return -1; }
    uLongf actual = length;
    int result = uncompress(output, &actual, input + 4, record->size - 4);
    pal_free(input);
    if (result != Z_OK || actual != length) { pal_free(output); return -1; }
    *data = output; *size = length;
    return 0;
}
