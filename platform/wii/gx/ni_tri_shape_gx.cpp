// Gamebryo geometry bridge authored by Codex, 2026-12-30.
#include "compat/msvc_compat.h"
#include "ni_tri_shape_gx.h"
#include "NiTriShapeData.h"
#include "NiPoint3.h"

static uint8_t color_byte(float value) {
    if (!(value > 0.0f)) return 0;
    if (value >= 1.0f) return 255;
    return static_cast<uint8_t>(value * 255.0f + 0.5f);
}

static int draw_ni_arrays(const NiPoint3* positions, size_t vertex_count,
                          const NiColorA* colors, const NiPoint2* uv,
                          const uint16_t* triangles, size_t n,
                          PalGxMtx model_view, const PalGxTexture* texture) {
    if (!model_view || !positions || !triangles || !vertex_count || !n || n % 3) return -1;
    for (size_t i = 0; i < n; ++i)
        if (triangles[i] >= vertex_count) return -1;

    enum { BATCH = 96 };
    PalGxVertex vertices[BATCH];
    uint16_t indices[BATCH];
    for (size_t offset = 0; offset < n; offset += BATCH) {
        size_t count = n - offset < BATCH ? n - offset : static_cast<size_t>(BATCH);
        for (size_t i = 0; i < count; ++i) {
            unsigned source = triangles[offset + i];
            const NiPoint3& p = positions[source];
            PalGxVertex& v = vertices[i];
            v.x = p.x; v.y = p.y; v.z = p.z;
            v.r = v.g = v.b = v.a = 255;
            if (colors) {
                const NiColorA& c = colors[source];
                v.r = color_byte(c.r); v.g = color_byte(c.g);
                v.b = color_byte(c.b); v.a = color_byte(c.a);
            }
            v.u = uv ? uv[source].x : 0.0f;
            v.v = uv ? uv[source].y : 0.0f;
            indices[i] = static_cast<uint16_t>(i);
        }
        if (pal_gx_draw(vertices, count, indices, count, model_view, texture)) return -1;
    }
    return 0;
}

int pal_gx_draw_nitri(const NiTriShapeData* data, PalGxMtx model_view,
                      const PalGxTexture* texture) {
    if (!data) return -1;
    return draw_ni_arrays(data->m_pkVertex, data->m_usVertices, data->m_pkColor,
                          data->m_pkTexture, data->m_pusTriList, data->m_uiTriListLength,
                          model_view, texture);
}

int pal_gx_draw_ni_fixture(PalGxMtx model_view) {
    NiPoint3 points[3];
    points[0].x = -0.8f; points[0].y = -0.6f; points[0].z = 0;
    points[1].x =  0.8f; points[1].y = -0.6f; points[1].z = 0;
    points[2].x =  0.0f; points[2].y =  0.8f; points[2].z = 0;
    const uint16_t triangles[] = {0, 1, 2};
    return draw_ni_arrays(points, 3, nullptr, nullptr, triangles, 3, model_view, nullptr);
}
