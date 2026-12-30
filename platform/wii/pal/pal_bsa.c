/* Indexed Bethesda BSA v104 reader authored by Codex, 2026-12-30. */
#include "pal_bsa.h"
#include "../compat/endian_wii.h"
#include "../../../third_party/zlib-1.2.1/zlib.h"
#include <string.h>

typedef struct { uint32_t count, offset; char name[256]; } Folder;
typedef struct { uint32_t size, offset, folder, name; } Member;
struct PalBsaIndex {
    PalFile* file;
    int64_t file_size;
    uint32_t flags, folders_count, members_count;
    Folder* folders;
    Member* members;
    char* names;
    uint32_t* lookup;
    uint32_t lookup_capacity;
};

static int read_at(PalFile* f, int64_t pos, void* out, size_t n) {
    return pal_fs_seek(f, pos, PAL_SEEK_SET) || pal_fs_read(f, out, n) != n ? -1 : 0;
}
static int equal_path(const char* a, const char* b) {
    while (*a && *b) {
        unsigned char x = (unsigned char)*a++, y = (unsigned char)*b++;
        if (x == '/') x = '\\';
        if (y == '/') y = '\\';
        if (x >= 'A' && x <= 'Z') x += 'a' - 'A';
        if (y >= 'A' && y <= 'Z') y += 'a' - 'A';
        if (x != y) return 0;
    }
    return *a == *b;
}

static uint32_t hash_byte(uint32_t hash, unsigned char c) {
    if (c == '/') c = '\\';
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return (hash ^ c) * 16777619u;
}

static uint32_t hash_path(const char* folder, const char* file) {
    uint32_t hash = 2166136261u;
    while (*folder) hash = hash_byte(hash, (unsigned char)*folder++);
    hash = hash_byte(hash, '\\');
    while (*file) hash = hash_byte(hash, (unsigned char)*file++);
    return hash;
}

void pal_bsa_close(PalBsaIndex* index) {
    if (!index) return;
    pal_free(index->names);
    pal_free(index->lookup);
    pal_free(index->members);
    pal_free(index->folders);
    pal_free(index);
}

PalBsaIndex* pal_bsa_open(PalFile* f) {
    if (!f) return NULL;
    uint8_t h[36], record[16];
    int64_t file_size = pal_fs_size(f);
    if (file_size < 36 || read_at(f, 0, h, sizeof(h)) || memcmp(h, "BSA\0", 4) ||
        fnv_read_le32(h + 4) != 104) return NULL;
    uint32_t start = fnv_read_le32(h + 8), flags = fnv_read_le32(h + 12);
    uint32_t nf = fnv_read_le32(h + 16), nm = fnv_read_le32(h + 20);
    uint32_t names_size = fnv_read_le32(h + 28);
    if ((flags & 3) != 3 || !nf || nf > 65536 || !nm || nm > 1048576 ||
        !names_size || names_size > (16u << 20) || start < 36 ||
        (uint64_t)start + (uint64_t)nf * 16 > (uint64_t)file_size) return NULL;
    PalBsaIndex* index = pal_alloc(sizeof(*index), 32, PAL_ARENA_AUTO);
    if (!index) return NULL;
    memset(index, 0, sizeof(*index));
    index->file = f; index->file_size = file_size; index->flags = flags;
    index->folders_count = nf; index->members_count = nm;
    index->folders = pal_alloc(nf * sizeof(Folder), 32, PAL_ARENA_AUTO);
    index->members = pal_alloc(nm * sizeof(Member), 32, PAL_ARENA_AUTO);
    index->names = pal_alloc(names_size, 32, PAL_ARENA_AUTO);
    if (!index->folders || !index->members || !index->names ||
        pal_fs_seek(f, start, PAL_SEEK_SET)) goto fail;
    for (uint32_t i = 0; i < nf; ++i) {
        if (pal_fs_read(f, record, 16) != 16) goto fail;
        Folder* folder = &index->folders[i];
        folder->count = fnv_read_le32(record + 8);
        uint32_t raw = fnv_read_le32(record + 12);
        if (raw < names_size || folder->count > nm) goto fail;
        folder->offset = raw - names_size;
    }
    uint32_t used = 0;
    int64_t names_offset = 0;
    for (uint32_t i = 0; i < nf; ++i) {
        Folder* folder = &index->folders[i];
        uint8_t length;
        if (pal_fs_seek(f, folder->offset, PAL_SEEK_SET) || pal_fs_read(f, &length, 1) != 1 ||
            !length || pal_fs_read(f, folder->name, length) != length ||
            folder->name[length - 1] || folder->count > nm - used) goto fail;
        for (uint32_t j = 0; j < folder->count; ++j) {
            if (pal_fs_read(f, record, 16) != 16) goto fail;
            Member* member = &index->members[used++];
            member->size = fnv_read_le32(record + 8);
            member->offset = fnv_read_le32(record + 12);
            member->folder = i;
        }
        int64_t end = (int64_t)folder->offset + 1 + length + (int64_t)folder->count * 16;
        if (end > names_offset) names_offset = end;
    }
    if (used != nm || read_at(f, names_offset, index->names, names_size)) goto fail;
    size_t cursor = 0;
    for (uint32_t i = 0; i < nm; ++i) {
        if (cursor >= names_size) goto fail;
        char* end = memchr(index->names + cursor, 0, names_size - cursor);
        if (!end) goto fail;
        index->members[i].name = (uint32_t)cursor;
        cursor = (size_t)(end - index->names) + 1;
    }
    uint32_t lookup_capacity = 1;
    while (lookup_capacity < nm * 2u) lookup_capacity <<= 1;
    index->lookup = pal_alloc((size_t)lookup_capacity * sizeof(*index->lookup),
                              32, PAL_ARENA_AUTO);
    if (!index->lookup) goto fail;
    index->lookup_capacity = lookup_capacity;
    memset(index->lookup, 0, (size_t)lookup_capacity * sizeof(*index->lookup));
    for (uint32_t i = 0; i < nm; ++i) {
        Member* member = &index->members[i];
        uint32_t slot = hash_path(index->folders[member->folder].name,
                                  index->names + member->name) & (lookup_capacity - 1);
        while (index->lookup[slot]) slot = (slot + 1) & (lookup_capacity - 1);
        index->lookup[slot] = i + 1;
    }
    return index;
fail:
    pal_bsa_close(index);
    return NULL;
}

int pal_bsa_read(PalBsaIndex* index, const char* path, size_t limit, void** data, size_t* size) {
    if (!data || !size) return -1;
    *data = NULL; *size = 0;
    if (!index || !path || !*path || !limit) return -1;
    const char* slash = strrchr(path, '/');
    const char* back = strrchr(path, '\\');
    if (!slash || (back && back > slash)) slash = back;
    if (!slash || slash == path || !slash[1] || (size_t)(slash - path) >= 256) return -1;
    char folder_name[256];
    memcpy(folder_name, path, slash - path); folder_name[slash - path] = 0;
    Member* entry = NULL;
    if (!index->lookup || !index->lookup_capacity) return -1;
    uint32_t slot = hash_path(folder_name, slash + 1) & (index->lookup_capacity - 1);
    for (uint32_t probes = 0; probes < index->lookup_capacity; ++probes) {
        uint32_t value = index->lookup[slot];
        if (!value) break;
        Member* candidate = &index->members[value - 1];
        if (equal_path(index->folders[candidate->folder].name, folder_name) &&
            equal_path(index->names + candidate->name, slash + 1)) {
            entry = candidate;
            break;
        }
        slot = (slot + 1) & (index->lookup_capacity - 1);
    }
    if (!entry) return -2;
    uint32_t bytes = entry->size & 0x3fffffffu;
    int compressed = !!(index->flags & 4) ^ !!(entry->size & 0x40000000u);
    int64_t pos = entry->offset;
    if ((uint64_t)pos + bytes > (uint64_t)index->file_size ||
        (uint64_t)bytes > (uint64_t)limit + (1u << 20)) return -1;
    if (index->flags & 0x100) {
        uint8_t length;
        if (!bytes || read_at(index->file, pos++, &length, 1) || (uint32_t)length + 1 > bytes) return -1;
        pos += length; bytes -= (uint32_t)length + 1;
    }
    void* output = NULL;
    if (compressed) {
        uint8_t length[4];
        if (bytes < 4 || read_at(index->file, pos, length, 4)) return -1;
        uint32_t unpacked = fnv_read_le32(length);
        pos += 4; bytes -= 4;
        if (!unpacked || unpacked > limit || !bytes) return -1;
        uint8_t* packed = pal_alloc(bytes, 32, PAL_ARENA_AUTO);
        output = pal_alloc(unpacked, 32, PAL_ARENA_AUTO);
        if (!packed || !output || read_at(index->file, pos, packed, bytes)) {
            pal_free(packed); pal_free(output); return -1;
        }
        uLongf actual = unpacked;
        int result = uncompress(output, &actual, packed, bytes);
        pal_free(packed);
        if (result != Z_OK || actual != unpacked) { pal_free(output); return -1; }
        *size = unpacked;
    } else {
        if (!bytes || bytes > limit) return -1;
        output = pal_alloc(bytes, 32, PAL_ARENA_AUTO);
        if (!output || read_at(index->file, pos, output, bytes)) { pal_free(output); return -1; }
        *size = bytes;
    }
    *data = output;
    return 0;
}

int pal_bsa_load(PalFile* file, const char* path, size_t limit, void** data, size_t* size) {
    if (data) *data = NULL;
    if (size) *size = 0;
    PalBsaIndex* index = pal_bsa_open(file);
    if (!index) return -1;
    int result = pal_bsa_read(index, path, limit, data, size);
    pal_bsa_close(index);
    return result;
}
