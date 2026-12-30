/* Static NIF scene traversal authored by Codex, 2026-12-30. */
#pragma once
#include "nif_mesh.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    PalNifMesh mesh;
    PalGxMtx world __attribute__((aligned(32)));
    char diffuse[260];
    PalGxTexture texture;
    void* texture_data;
} PalNifInstance;

typedef struct {
    PalNifInstance* instances;
    size_t count, capacity;
} PalNifScene;

/* Loads static NiNode/BSFadeNode trees containing unskinned NiTriShape objects. */
int pal_nif_scene_read(PalFile* file, const PalNifIndex* index, PalNifScene* scene);
int pal_nif_scene_draw(const PalNifScene* scene, PalGxMtx view);
void pal_nif_scene_free(PalNifScene* scene);
void pal_nif_scene_transform(PalNifScene* scene, const PalGxMtx transform);
/* Move all instances from source into destination. */
int pal_nif_scene_append(PalNifScene* destination, PalNifScene* source);

#ifdef __cplusplus
}
#endif
