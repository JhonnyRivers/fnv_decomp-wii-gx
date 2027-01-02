#pragma once

#include <stdint.h>
#include <stddef.h>
#include "pal/pal_memory.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * PAL_FS: USB 2.0 / IOS58 file access via libfat + POSIX semantics.
 *
 * Paths are relative to the mounted FAT root (or `root_override` given
 * to pal_fs_init). All paths use '/' as separator; case sensitivity is
 * platform-dependent (FAT32 is case-insensitive).
 */

typedef struct PalFile PalFile;

typedef enum {
    PAL_SEEK_SET = 0,
    PAL_SEEK_CUR = 1,
    PAL_SEEK_END = 2
} PalSeekOrigin;

typedef enum {
    PAL_HDR_UNKNOWN = 0,
    PAL_HDR_TES4    = 1,
    PAL_HDR_BSA     = 2
} PalBethesdaHeaderType;

typedef struct {
    PalBethesdaHeaderType type;
    uint32_t version;
    uint32_t count;
    uint32_t flags;
} PalBethesdaHeaderInfo;

int pal_fs_init(const char* root_override);
/* Optional Dolphin development mount. The normal device remains USB. */
int pal_fs_mount_dev_sd(void);
void pal_fs_shutdown(void);
int pal_fs_is_mounted(void);
const char* pal_fs_get_root(void);
/* Returns "usb", "sd", "override", or "none" to separate real USB from SD fixtures. */
const char* pal_fs_get_backend_name(void);
void pal_fs_set_case_insensitive_hint(int enabled);

PalFile* pal_fs_open(const char* rel_path, const char* mode);
/* Read-only borrowed memory. The caller keeps the buffer alive until close. */
PalFile* pal_fs_open_memory(const void* data, size_t size);
void pal_fs_close(PalFile* f);
size_t pal_fs_read(PalFile* f, void* dst, size_t bytes);
int pal_fs_seek(PalFile* f, int64_t offset, PalSeekOrigin origin);
int64_t pal_fs_tell(PalFile* f);
int64_t pal_fs_size(PalFile* f);
int pal_fs_exists(const char* rel_path);

int pal_fs_read_file_aligned(const char* rel_path, PalArena arena,
                             void** out_ptr, size_t* out_size);
/* Reads up to max_bytes in chunk_bytes blocks, computing a CRC32 for streaming verification. */
int pal_fs_stream_crc32_probe(const char* rel_path, size_t chunk_bytes, size_t max_bytes,
                              uint64_t* out_bytes, uint32_t* out_crc32);

int pal_fs_probe_bethesda_header(const void* buf, size_t len,
                                 PalBethesdaHeaderInfo* out_info);
int pal_fs_probe_file(const char* relative, PalBethesdaHeaderInfo* out_info);

#ifdef __cplusplus
}
#endif
