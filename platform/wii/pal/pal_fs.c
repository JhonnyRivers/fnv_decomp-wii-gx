/* Wii filesystem backend authored by Codex, 2026-12-30. */
#include "pal_fs.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#ifndef PAL_FS_HOST_TEST
#include <fat.h>
#include <ogc/usbstorage.h>
#include <sdcard/wiisd_io.h>
#include "../../../third_party/zlib-1.2.1/zlib.h"
#endif

enum { PAL_PATH_CAPACITY = 1024 };
struct PalFile { FILE* stream; const unsigned char* memory; size_t size, position; };
static char root[PAL_PATH_CAPACITY];
static int mounted;
static int owns_mount;
static int case_hint;

/* Paths are relative to the selected root. Reject parent traversal. */
static int make_path(const char* relative, char* out, size_t capacity) {
    if (!mounted || !relative || !*relative || !out ||
        relative[0] == '/' || relative[0] == '\\') return -1;
    const char* p = relative;
    while (*p) {
        const char* start = p;
        while (*p && *p != '/' && *p != '\\') {
            if (*p == ':') return -1;
            ++p;
        }
        if (p - start == 2 && start[0] == '.' && start[1] == '.') return -1;
        if (*p) ++p;
    }
    size_t n = strlen(root), m = strlen(relative);
    int slash = n && root[n - 1] != '/';
    if (n + slash + m + 1 > capacity) return -1;
    memcpy(out, root, n);
    if (slash) out[n++] = '/';
    for (size_t i = 0; i < m; ++i) out[n + i] = relative[i] == '\\' ? '/' : relative[i];
    out[n + m] = 0;
    return 0;
}

int pal_fs_init(const char* override) {
    if (mounted) return 0;
    if (override) {
        size_t n = strlen(override);
        if (!n || n >= sizeof(root)) return -1;
        memcpy(root, override, n + 1);
    } else {
#ifdef PAL_FS_HOST_TEST
        return -1;
#else
        if (!fatMountSimple("usb", &__io_usbstorage)) return -1;
        owns_mount = 1;
        strcpy(root, "usb:/");
#endif
    }
    mounted = 1;
    return 0;
}

int pal_fs_mount_dev_sd(void) {
#ifdef PAL_FS_HOST_TEST
    return -1;
#else
    if (mounted) return -1;
    if (!fatMountSimple("sd", &__io_wiisd)) return -1;
    strcpy(root, "sd:/");
    owns_mount = 2;
    mounted = 1;
    return 0;
#endif
}

void pal_fs_shutdown(void) {
#ifndef PAL_FS_HOST_TEST
    if (owns_mount == 1) fatUnmount("usb");
    if (owns_mount == 2) fatUnmount("sd");
#endif
    mounted = owns_mount = 0;
    root[0] = 0;
}

int pal_fs_is_mounted(void) { return mounted; }
const char* pal_fs_get_root(void) { return mounted ? root : NULL; }
/* Backend identifier added by @codex, 2027-01-02. */
const char* pal_fs_get_backend_name(void) {
    if (!mounted) return "none";
    if (owns_mount == 1) return "usb";
    if (owns_mount == 2) return "sd";
    return "override";
}
/* FAT performs case folding itself. Other roots follow their filesystem. */
void pal_fs_set_case_insensitive_hint(int enabled) { case_hint = !!enabled; (void)case_hint; }

PalFile* pal_fs_open(const char* relative, const char* mode) {
    char path[PAL_PATH_CAPACITY];
    if (!mode || (strcmp(mode, "r") && strcmp(mode, "rb")) ||
        make_path(relative, path, sizeof(path))) return NULL;
    FILE* stream = fopen(path, "rb");
    if (!stream) return NULL;
    PalFile* file = (PalFile*)malloc(sizeof(*file));
    if (!file) { fclose(stream); return NULL; }
    file->stream = stream;
    file->memory = NULL;
    file->size = file->position = 0;
    return file;
}

PalFile* pal_fs_open_memory(const void* data, size_t size) {
    if (!data || size > LONG_MAX) return NULL;
    PalFile* file = (PalFile*)malloc(sizeof(*file));
    if (!file) return NULL;
    file->stream = NULL;
    file->memory = (const unsigned char*)data;
    file->size = size;
    file->position = 0;
    return file;
}

void pal_fs_close(PalFile* file) {
    if (!file) return;
    if (file->stream) fclose(file->stream);
    free(file);
}

size_t pal_fs_read(PalFile* file, void* dst, size_t bytes) {
    if (!file || !dst || !bytes) return 0;
    if (file->memory) {
        size_t remaining = file->size - file->position;
        if (bytes > remaining) bytes = remaining;
        memcpy(dst, file->memory + file->position, bytes);
        file->position += bytes;
        return bytes;
    }
    return fread(dst, 1, bytes, file->stream);
}

int pal_fs_seek(PalFile* file, int64_t offset, PalSeekOrigin origin) {
    if (!file || offset < LONG_MIN || offset > LONG_MAX) return -1;
    if (file->memory) {
        int64_t base;
        switch (origin) {
            case PAL_SEEK_SET: base = 0; break;
            case PAL_SEEK_CUR: base = file->position; break;
            case PAL_SEEK_END: base = file->size; break;
            default: return -1;
        }
        if (offset < -base || offset > (int64_t)file->size - base) return -1;
        file->position = (size_t)(base + offset);
        return 0;
    }
    int whence;
    switch (origin) {
        case PAL_SEEK_SET: whence = SEEK_SET; break;
        case PAL_SEEK_CUR: whence = SEEK_CUR; break;
        case PAL_SEEK_END: whence = SEEK_END; break;
        default: return -1;
    }
    return fseek(file->stream, (long)offset, whence);
}

int64_t pal_fs_tell(PalFile* file) {
    if (file && file->memory) return (int64_t)file->position;
    return file ? (int64_t)ftell(file->stream) : -1;
}

int64_t pal_fs_size(PalFile* file) {
    if (!file) return -1;
    if (file->memory) return (int64_t)file->size;
    long pos = ftell(file->stream);
    if (pos < 0 || fseek(file->stream, 0, SEEK_END)) return -1;
    long size = ftell(file->stream);
    if (fseek(file->stream, pos, SEEK_SET)) return -1;
    return size;
}

int pal_fs_exists(const char* relative) {
    PalFile* file = pal_fs_open(relative, "rb");
    if (!file) return 0;
    pal_fs_close(file);
    return 1;
}

int pal_fs_probe_file(const char* relative, PalBethesdaHeaderInfo* out) {
    if (!out) return -1;
    memset(out, 0, sizeof(*out));
    PalFile* file = pal_fs_open(relative, "rb");
    if (!file) return -1;
    unsigned char header[36];
    size_t count = pal_fs_read(file, header, sizeof(header));
    pal_fs_close(file);
    return pal_fs_probe_bethesda_header(header, count, out);
}

int pal_fs_read_file_aligned(const char* relative, PalArena arena,
                             void** out_ptr, size_t* out_size) {
    if (!out_ptr || !out_size) return -1;
    *out_ptr = NULL;
    *out_size = 0;
    PalFile* file = pal_fs_open(relative, "rb");
    if (!file) return -1;
    int64_t length = pal_fs_size(file);
    if (length <= 0 || (uint64_t)length > SIZE_MAX) { pal_fs_close(file); return -1; }
    void* data = pal_alloc((size_t)length, 32, arena);
    if (!data) { pal_fs_close(file); return -1; }
    size_t read = pal_fs_read(file, data, (size_t)length);
    pal_fs_close(file);
    if (read != (size_t)length) { pal_free(data); return -1; }
    *out_ptr = data;
    *out_size = read;
    return 0;
}

/* Streaming CRC32 probe for real-Wii USB throughput/integrity checks. @codex, 2027-01-02. */
int pal_fs_stream_crc32_probe(const char* rel_path, size_t chunk_bytes, size_t max_bytes,
                              uint64_t* out_bytes, uint32_t* out_crc32) {
    if (!out_bytes || !out_crc32 || chunk_bytes == 0 || chunk_bytes > (1u << 20)) return -1;
    *out_bytes = 0;
    *out_crc32 = 0;
    PalFile* file = pal_fs_open(rel_path, "rb");
    if (!file) return -1;
    unsigned char* buf = (unsigned char*)pal_alloc(chunk_bytes, 32, PAL_ARENA_MEM2);
    if (!buf) { pal_fs_close(file); return -1; }
    uint64_t total = 0;
    uint32_t checksum = 0;
#ifndef PAL_FS_HOST_TEST
    checksum = crc32(0L, Z_NULL, 0);
#endif
    while (max_bytes == 0 || total < (uint64_t)max_bytes) {
        size_t want = chunk_bytes;
        if (max_bytes > 0 && (uint64_t)want > (uint64_t)max_bytes - total)
            want = (size_t)((uint64_t)max_bytes - total);
        size_t got = pal_fs_read(file, buf, want);
        if (got == 0) break;
#ifndef PAL_FS_HOST_TEST
        checksum = crc32(checksum, buf, (uInt)got);
#else
        for (size_t i = 0; i < got; ++i) checksum = (checksum * 33u) ^ buf[i];
#endif
        total += (uint64_t)got;
        if (got < want) break;
    }
    pal_free(buf);
    pal_fs_close(file);
    *out_bytes = total;
    *out_crc32 = checksum;
    return total > 0 ? 0 : -1;
}
