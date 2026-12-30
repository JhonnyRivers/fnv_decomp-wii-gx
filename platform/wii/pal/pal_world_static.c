/* Static world reference discovery authored by Codex, 2026-12-30. */
#include "pal_world_static.h"
#include "../compat/endian_wii.h"
#include <stdlib.h>
#include <string.h>

typedef struct { uint32_t id; char model[260]; } StaticBase;
typedef struct { const uint8_t* p; size_t left; uint32_t extended; } SubReader;

static int sub_next(SubReader* r, char type[4], const uint8_t** data, uint32_t* size) {
    while (r->left) {
        if (r->left < 6) return -1;
        memcpy(type, r->p, 4);
        uint32_t n = fnv_read_le16(r->p + 4);
        r->p += 6; r->left -= 6;
        if (r->extended) { n = r->extended; r->extended = 0; }
        if (n > r->left) return -1;
        *data = r->p; *size = n; r->p += n; r->left -= n;
        if (!memcmp(type, "XXXX", 4)) {
            if (n != 4) return -1;
            r->extended = fnv_read_le32(*data);
            if (!r->extended) return -1;
        } else return 1;
    }
    return r->extended ? -1 : 0;
}

static int compare_base(const void* a, const void* b) {
    uint32_t x = ((const StaticBase*)a)->id, y = ((const StaticBase*)b)->id;
    return (x > y) - (x < y);
}

static int world_read_cell(PalFile* plugin, uint32_t target_cell, PalStaticReference* out,
                           size_t capacity, size_t* found) {
    if (!plugin || !out || !capacity || !found) return -1;
    *found = 0;
    uint32_t cell = 0;
    PalRecordReader reader;
    PalRecord rec;
    StaticBase* bases = NULL;
    size_t count = 0, base_capacity = 0;
    int result = -1, next;
    if (pal_records_init(&reader, plugin)) return -1;
    while ((next = pal_records_next(&reader, &rec)) > 0) {
        if (memcmp(rec.type, "STAT", 4) || (rec.flags & 0x20) || !rec.size) continue;
        void* payload; size_t bytes;
        if (pal_records_payload(&reader, &rec, 8u << 20, &payload, &bytes)) goto done;
        SubReader sub = {(const uint8_t*)payload, bytes, 0};
        char type[4], model[260] = {0};
        const uint8_t* data; uint32_t n;
        int s;
        while ((s = sub_next(&sub, type, &data, &n)) > 0) {
            if (!memcmp(type, "MODL", 4) && n > 1 && n <= sizeof(model) &&
                memchr(data, 0, n)) memcpy(model, data, n);
        }
        pal_free(payload);
        if (s < 0) goto done;
        if (!model[0]) continue;
        if (count == base_capacity) {
            if (base_capacity == 65536) goto done;
            size_t new_capacity = base_capacity ? base_capacity * 2 : 256;
            StaticBase* p = pal_realloc(bases, new_capacity * sizeof(*p), 32, PAL_ARENA_AUTO);
            if (!p) goto done;
            bases = p; base_capacity = new_capacity;
        }
        bases[count].id = rec.form_id;
        memcpy(bases[count++].model, model, sizeof(model));
    }
    if (next < 0 || !count) goto done;
    qsort(bases, count, sizeof(*bases), compare_base);
    if (pal_records_init(&reader, plugin)) goto done;
    while ((next = pal_records_next(&reader, &rec)) > 0) {
        if (target_cell && rec.cell_id != target_cell) continue;
        if (!target_cell && *found && rec.cell_id != cell) break;
        if (memcmp(rec.type, "REFR", 4) || (rec.flags & 0x20) || !rec.size) continue;
        void* payload; size_t bytes;
        if (pal_records_payload(&reader, &rec, 8u << 20, &payload, &bytes)) goto done;
        SubReader sub = {(const uint8_t*)payload, bytes, 0};
        char type[4]; const uint8_t* data; uint32_t n, id = 0;
        float transform[6] = {0}, scale = 1.0f; int have_transform = 0, s;
        while ((s = sub_next(&sub, type, &data, &n)) > 0) {
            if (!memcmp(type, "NAME", 4) && n == 4) id = fnv_read_le32(data);
            if (!memcmp(type, "DATA", 4) && n == 24) {
                for (unsigned i = 0; i < 6; ++i) transform[i] = fnv_read_le_f32(data + i * 4);
                have_transform = 1;
            }
            if (!memcmp(type, "XSCL", 4) && n == 4) scale = fnv_read_le_f32(data);
        }
        pal_free(payload);
        if (s < 0) goto done;
        StaticBase key = {0}; key.id = id;
        StaticBase* base = id ? bsearch(&key, bases, count, sizeof(*bases), compare_base) : NULL;
        if (base && have_transform) {
            if (!*found) cell = target_cell ? target_cell : rec.cell_id;
            PalStaticReference* ref = &out[(*found)++];
            ref->reference_id = rec.form_id; ref->base_id = id; ref->cell_id = cell;
            ref->scale = scale;
            memcpy(ref->model, base->model, sizeof(ref->model));
            memcpy(ref->position, transform, sizeof(ref->position));
            memcpy(ref->rotation, transform + 3, sizeof(ref->rotation));
            result = 0;
            if (*found == capacity) goto done;
        }
    }
    if (next == 0 && !*found) result = 1;
    if (next < 0) result = -1;
done:
    pal_free(bases);
    return result;
}

int pal_world_read_cell(PalFile* plugin, PalStaticReference* out, size_t capacity, size_t* found) {
    return world_read_cell(plugin, 0, out, capacity, found);
}

int pal_world_read_cell_id(PalFile* plugin, uint32_t cell_id, PalStaticReference* out,
                           size_t capacity, size_t* found) {
    if (!cell_id) return -1;
    return world_read_cell(plugin, cell_id, out, capacity, found);
}

int pal_world_find_static(PalFile* plugin, PalStaticReference* out) {
    size_t count;
    return pal_world_read_cell(plugin, out, 1, &count);
}
