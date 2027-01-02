/* In-memory filesystem fixture authored by Codex, 2026-12-30. */
#include "pal_fs.h"
#include "pal_records.h"
#include <sys/iosupport.h>
#include <sys/stat.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

static const unsigned char fixture[76] = {
    'T', 'E', 'S', '4', 0, 0, 0, 0, 0x12,
    [24] = 'G', [25] = 'R', [26] = 'U', [27] = 'P', [28] = 52,
    [48] = 'S', [49] = 'T', [50] = 'A', [51] = 'T', [52] = 4,
    [60] = 7, [72] = 0x11, [73] = 0x22, [74] = 0x33, [75] = 0x44
};
typedef struct { off_t position; } FixtureFile;

static int fixture_open(struct _reent* r, void* fd, const char* path, int flags, int mode) {
    (void)flags; (void)mode;
    if (!strstr(path, "fixture.bin")) { r->_errno = ENOENT; return -1; }
    ((FixtureFile*)fd)->position = 0;
    return 0;
}
static int fixture_close(struct _reent* r, void* fd) { (void)r; (void)fd; return 0; }
static ssize_t fixture_read(struct _reent* r, void* fd, char* dst, size_t n) {
    (void)r;
    FixtureFile* f = (FixtureFile*)fd;
    size_t available = sizeof(fixture) - (size_t)f->position;
    if (n > available) n = available;
    memcpy(dst, fixture + f->position, n);
    f->position += n;
    return (ssize_t)n;
}
static off_t fixture_seek(struct _reent* r, void* fd, off_t offset, int whence) {
    FixtureFile* f = (FixtureFile*)fd;
    off_t base = whence == SEEK_SET ? 0 : whence == SEEK_CUR ? f->position :
                 whence == SEEK_END ? (off_t)sizeof(fixture) : -1;
    if (base < 0 || offset < -base || offset > (off_t)sizeof(fixture) - base) {
        r->_errno = EINVAL; return -1;
    }
    return f->position = base + offset;
}
static int fixture_stat(struct _reent* r, void* fd, struct stat* st) {
    (void)r; (void)fd;
    memset(st, 0, sizeof(*st));
    st->st_mode = S_IFREG | 0444;
    st->st_size = sizeof(fixture);
    return 0;
}
static const devoptab_t device = {
    .name = "paltest", .structSize = sizeof(FixtureFile),
    .open_r = fixture_open, .close_r = fixture_close, .read_r = fixture_read,
    .seek_r = fixture_seek, .fstat_r = fixture_stat
};

int pal_fs_selftest(void) {
    if (AddDevice(&device) < 0) return 1;
    int failures = 0;
    if (pal_fs_init("paltest:/")) { RemoveDevice("paltest"); return 2; }
    PalFile* f = pal_fs_open("fixture.bin", "rb");
    if (!f) ++failures;
    else {
        char magic[4];
        if (pal_fs_size(f) != sizeof(fixture) || pal_fs_tell(f) != 0 ||
            pal_fs_read(f, magic, sizeof(magic)) != sizeof(magic) ||
            memcmp(magic, "TES4", 4) || pal_fs_seek(f, -2, PAL_SEEK_CUR) ||
            pal_fs_tell(f) != 2) ++failures;
        PalRecordReader reader;
        PalRecord record;
        unsigned char payload[4];
        if (pal_records_init(&reader, f) ||
            pal_records_next(&reader, &record) != 1 || memcmp(record.type, "TES4", 4) ||
            pal_records_next(&reader, &record) != 1 || memcmp(record.type, "STAT", 4) ||
            record.depth != 1 || record.form_id != 7 ||
            pal_records_read(&reader, &record, 0, payload, 4) != 4 ||
            payload[0] != 0x11 || pal_records_next(&reader, &record) != 0) ++failures;
        pal_fs_close(f);
    }
    if (pal_fs_exists("../fixture.bin") || pal_fs_exists("/fixture.bin") ||
        pal_fs_exists("missing.bin")) ++failures;
    void* data = NULL;
    size_t size = 0;
    PalBethesdaHeaderInfo info;
    if (pal_fs_probe_file("fixture.bin", &info) || info.type != PAL_HDR_TES4) ++failures;
    if (pal_fs_read_file_aligned("fixture.bin", PAL_ARENA_MEM2, &data, &size) ||
        size != sizeof(fixture) || ((uintptr_t)data & 31) ||
        pal_fs_probe_bethesda_header(data, size, &info) || info.type != PAL_HDR_TES4)
        ++failures;
    pal_free(data);
    /* Verify backend tag and streaming CRC32 probe. @codex, 2027-01-02. */
    if (strcmp(pal_fs_get_backend_name(), "override") != 0) ++failures;
    uint64_t streamed_bytes = 0;
    uint32_t streamed_crc = 0;
    if (pal_fs_stream_crc32_probe("fixture.bin", 16, 0, &streamed_bytes, &streamed_crc) != 0 ||
        streamed_bytes != sizeof(fixture) || streamed_crc == 0)
        ++failures;
    pal_fs_shutdown();
    if (strcmp(pal_fs_get_backend_name(), "none") != 0) ++failures;
    RemoveDevice("paltest");
    return failures;
}
