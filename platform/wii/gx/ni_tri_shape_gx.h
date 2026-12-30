// Gamebryo geometry bridge authored by Codex, 2026-12-30.
#pragma once
#include "pal_gx.h"

class NiTriShapeData;
/* Draws static, unskinned triangle data using the first UV set. */
int pal_gx_draw_nitri(const NiTriShapeData* data, PalGxMtx model_view,
                      const PalGxTexture* texture);
/* Synthetic NiPoint3 fixture for the bootstrap smoke test. */
int pal_gx_draw_ni_fixture(PalGxMtx model_view);
