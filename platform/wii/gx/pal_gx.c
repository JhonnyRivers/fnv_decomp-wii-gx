/* Wii GX renderer authored by Codex, 2026-12-30. */
#include "pal_gx.h"
#include <gccore.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>

static void* fifo;
static void* xfb;
static void* original_xfb;
static void* alternate_xfb;
static GXRModeObj* video;
enum { FIFO_BYTES = 256 * 1024 };

_Static_assert(sizeof(GXTexObj) <= sizeof(((PalGxTexture*)0)->storage), "texture storage");

int pal_gx_init(void* video_mode, void* framebuffer) {
    GXRModeObj* mode = (GXRModeObj*)video_mode;
    if (video || !mode || !framebuffer) return -1;
    if (!fifo) fifo = memalign(32, FIFO_BYTES);
    if (!fifo) return -1;
    alternate_xfb = SYS_AllocateFramebuffer(mode);
    if (!alternate_xfb) return -1;
    memset(fifo, 0, FIFO_BYTES);
    GX_Init(fifo, FIFO_BYTES);
    video = mode;
    original_xfb = framebuffer;
    alternate_xfb = MEM_K0_TO_K1(alternate_xfb);
    xfb = alternate_xfb;
    GX_SetViewport(0, 0, mode->fbWidth, mode->efbHeight, 0, 1);
    GX_SetScissor(0, 0, mode->fbWidth, mode->efbHeight);
    float scale = GX_GetYScaleFactor(mode->efbHeight, mode->xfbHeight);
    u16 copy_height = GX_SetDispCopyYScale(scale);
    GX_SetDispCopySrc(0, 0, mode->fbWidth, mode->efbHeight);
    GX_SetDispCopyDst(mode->fbWidth, copy_height);
    GX_SetCopyFilter(mode->aa, mode->sample_pattern, GX_TRUE, mode->vfilter);
    GX_SetFieldMode(mode->field_rendering, mode->viHeight == 2 * mode->xfbHeight);
    GX_SetPixelFmt(GX_PF_RGB8_Z24, GX_ZC_LINEAR);
    GX_SetCopyClear((GXColor){18, 24, 32, 255}, 0x00ffffff);
    GX_SetCullMode(GX_CULL_NONE);
    GX_SetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);
    GX_SetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    GX_SetNumChans(1);
    GX_SetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    GX_ClearVtxDesc();
    GX_SetVtxDesc(GX_VA_POS, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GX_SetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GX_SetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GX_SetNumIndStages(0);
    GX_SetNumTevStages(1);
    GX_SetFog(GX_FOG_NONE, 0, 1, 1, 2, (GXColor){0, 0, 0, 255});
    return 0;
}

void pal_gx_begin(float fov, float aspect, float near_z, float far_z) {
    if (!video) return;
    Mtx44 projection;
    guPerspective(projection, fov, aspect, near_z, far_z);
    GX_LoadProjectionMtx(projection, GX_PERSPECTIVE);
}

void pal_gx_set_fog(int enabled, float start, float end, float near_z, float far_z,
                    uint8_t r, uint8_t g, uint8_t b) {
    if (video) GX_SetFog(enabled ? GX_FOG_LIN : GX_FOG_NONE, start, end, near_z, far_z,
                         (GXColor){r, g, b, 255});
}

int pal_gx_texture_init(PalGxTexture* texture, void* data, unsigned w, unsigned h, unsigned fmt) {
    if (!texture) return -1;
    texture->valid = 0;
    if (!data || ((uintptr_t)data & 31) || !w || !h || w > 1024 || h > 1024 ||
        (fmt != GX_TF_RGB565 && fmt != GX_TF_RGB5A3 && fmt != GX_TF_CMPR)) return -1;
    GXTexObj object;
    DCFlushRange(data, GX_GetTexBufferSize(w, h, fmt, GX_FALSE, 0));
    if (video) GX_InvalidateTexAll();
    GX_InitTexObj(&object, data, w, h, fmt, GX_CLAMP, GX_CLAMP, GX_FALSE);
    GX_InitTexObjFilterMode(&object, GX_LINEAR, GX_LINEAR);
    memcpy(texture->storage, &object, sizeof(object));
    texture->valid = 1;
    return 0;
}

int pal_gx_draw(const PalGxVertex* vertices, size_t count, const uint16_t* indices,
                size_t n, PalGxMtx model_view, const PalGxTexture* texture) {
    if (!video || !vertices || !indices || !model_view || !n || n % 3 || n > 65535) return -1;
    for (size_t i = 0; i < n; ++i) if (indices[i] >= count) return -1;
    GX_LoadPosMtxImm(model_view, GX_PNMTX0);
    GX_SetCurrentMtx(GX_PNMTX0);
    if (texture && texture->valid) {
        GX_SetNumTexGens(1);
        GX_SetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY);
        GXTexObj object;
        memcpy(&object, texture->storage, sizeof(object));
        GX_LoadTexObj(&object, GX_TEXMAP0);
        GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GX_SetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    } else {
        GX_SetNumTexGens(0);
        GX_SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORDNULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        GX_SetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    }
    GX_Begin(GX_TRIANGLES, GX_VTXFMT0, n);
    for (size_t i = 0; i < n; ++i) {
        const PalGxVertex* v = &vertices[indices[i]];
        GX_Position3f32(v->x, v->y, v->z);
        GX_Color4u8(v->r, v->g, v->b, v->a);
        GX_TexCoord2f32(v->u, v->v);
    }
    GX_End();
    return 0;
}

void pal_gx_present(void) {
    if (!video) return;
    GX_DrawDone();
    GX_CopyDisp(xfb, GX_TRUE);
    GX_Flush();
    VIDEO_SetNextFramebuffer(xfb);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    xfb = xfb == original_xfb ? alternate_xfb : original_xfb;
}

int pal_gx_read_pixel(unsigned x, unsigned y, uint8_t rgba[4]) {
    if (!video || !rgba || x >= video->fbWidth || y >= video->efbHeight) return -1;
    /* Copy one 4x4 RGBA8 tile so this also works without emulator EFB peeks. */
    static uint8_t tile[64] __attribute__((aligned(32)));
    unsigned left = x & ~3u, top = y & ~3u;
    if (left + 4 > video->fbWidth || top + 4 > video->efbHeight) return -1;
    GX_DrawDone();
    DCInvalidateRange(tile, sizeof(tile));
    GX_SetTexCopySrc(left, top, 4, 4);
    GX_SetTexCopyDst(4, 4, GX_TF_RGBA8, GX_FALSE);
    GX_CopyTex(tile, GX_FALSE);
    GX_PixModeSync();
    GX_DrawDone();
    DCInvalidateRange(tile, sizeof(tile));
    unsigned i = ((y & 3u) * 4 + (x & 3u)) * 2;
    rgba[3] = tile[i]; rgba[0] = tile[i + 1];
    rgba[1] = tile[32 + i]; rgba[2] = tile[33 + i];
    return 0;
}

void pal_gx_shutdown(void) {
    if (!video) return;
    GX_DrawDone();
    VIDEO_SetNextFramebuffer(original_xfb);
    VIDEO_Flush();
    VIDEO_WaitVSync();
    free(MEM_K1_TO_K0(alternate_xfb));
    /* GX retains the FIFO address until the application exits. */
    video = NULL;
    xfb = NULL;
    alternate_xfb = original_xfb = NULL;
}
