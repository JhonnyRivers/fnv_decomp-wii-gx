/* Streaming Bethesda record reader authored by Codex, 2026-12-30. */
#pragma once
#include "pal_fs.h"

#ifdef __cplusplus
extern "C" {
#endif

enum { PAL_RECORD_MAX_DEPTH = 32 };
typedef struct {
    char type[4];
    uint32_t size, flags, form_id, cell_id;
    int64_t payload_offset;
    unsigned depth;
} PalRecord;

typedef struct {
    PalFile* file;
    int64_t size, next, ends[PAL_RECORD_MAX_DEPTH];
    uint32_t cells[PAL_RECORD_MAX_DEPTH];
    unsigned depth;
    int failed;
} PalRecordReader;

/* The caller owns the file. next returns 1 for a record, 0 at EOF, -1 on error. */
int pal_records_init(PalRecordReader* reader, PalFile* file);
int pal_records_next(PalRecordReader* reader, PalRecord* record);
size_t pal_records_read(PalRecordReader* reader, const PalRecord* record,
                        uint32_t offset, void* dst, size_t bytes);
/* Read a complete record payload, inflating compressed records when needed.
 * The returned buffer belongs to the caller and is released with pal_free. */
int pal_records_payload(PalRecordReader* reader, const PalRecord* record,
                        size_t limit, void** data, size_t* size);

#ifdef __cplusplus
}
#endif
