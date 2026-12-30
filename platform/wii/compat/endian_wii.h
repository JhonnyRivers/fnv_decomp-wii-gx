#pragma once
#ifndef FNV_ENDIAN_WII_H
#define FNV_ENDIAN_WII_H

#include <stdint.h>
#include <string.h>

#ifndef FNV_IS_BIG_ENDIAN
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && \
    (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
#define FNV_IS_BIG_ENDIAN 1
#else
#define FNV_IS_BIG_ENDIAN 0
#endif
#endif

#ifdef __cplusplus
extern "C" {
#endif

static inline uint16_t fnv_bswap16(uint16_t v)
{
    return (uint16_t)__builtin_bswap16(v);
}

static inline uint32_t fnv_bswap32(uint32_t v)
{
    return (uint32_t)__builtin_bswap32(v);
}

static inline uint64_t fnv_bswap64(uint64_t v)
{
    return (uint64_t)__builtin_bswap64(v);
}

static inline uint16_t fnv_read_le16(const void *src)
{
    uint16_t v;
    if (!src) return 0;
    memcpy(&v, src, sizeof(v));
#if FNV_IS_BIG_ENDIAN
    return fnv_bswap16(v);
#else
    return v;
#endif
}

static inline uint32_t fnv_read_le32(const void *src)
{
    uint32_t v;
    if (!src) return 0;
    memcpy(&v, src, sizeof(v));
#if FNV_IS_BIG_ENDIAN
    return fnv_bswap32(v);
#else
    return v;
#endif
}

static inline uint64_t fnv_read_le64(const void *src)
{
    uint64_t v;
    if (!src) return 0;
    memcpy(&v, src, sizeof(v));
#if FNV_IS_BIG_ENDIAN
    return fnv_bswap64(v);
#else
    return v;
#endif
}

static inline float fnv_read_le_f32(const void *src)
{
    uint32_t bits;
    float v;
    if (!src) return 0.0f;
    bits = fnv_read_le32(src);
    memcpy(&v, &bits, sizeof(v));
    return v;
}

static inline double fnv_read_le_f64(const void *src)
{
    uint64_t bits;
    double v;
    if (!src) return 0.0;
    bits = fnv_read_le64(src);
    memcpy(&v, &bits, sizeof(v));
    return v;
}

static inline void fnv_write_le16(void *dst, uint16_t v)
{
    if (!dst) return;
#if FNV_IS_BIG_ENDIAN
    v = fnv_bswap16(v);
#endif
    memcpy(dst, &v, sizeof(v));
}

static inline void fnv_write_le32(void *dst, uint32_t v)
{
    if (!dst) return;
#if FNV_IS_BIG_ENDIAN
    v = fnv_bswap32(v);
#endif
    memcpy(dst, &v, sizeof(v));
}

static inline void fnv_write_le64(void *dst, uint64_t v)
{
    if (!dst) return;
#if FNV_IS_BIG_ENDIAN
    v = fnv_bswap64(v);
#endif
    memcpy(dst, &v, sizeof(v));
}

static inline void fnv_write_le_f32(void *dst, float v)
{
    uint32_t bits;
    if (!dst) return;
    memcpy(&bits, &v, sizeof(bits));
    fnv_write_le32(dst, bits);
}

static inline void fnv_write_le_f64(void *dst, double v)
{
    uint64_t bits;
    if (!dst) return;
    memcpy(&bits, &v, sizeof(bits));
    fnv_write_le64(dst, bits);
}

static inline uint16_t fnv_read_be16(const void *src)
{
    uint16_t v;
    if (!src) return 0;
    memcpy(&v, src, sizeof(v));
#if FNV_IS_BIG_ENDIAN
    return v;
#else
    return fnv_bswap16(v);
#endif
}

static inline uint32_t fnv_read_be32(const void *src)
{
    uint32_t v;
    if (!src) return 0;
    memcpy(&v, src, sizeof(v));
#if FNV_IS_BIG_ENDIAN
    return v;
#else
    return fnv_bswap32(v);
#endif
}

static inline uint64_t fnv_read_be64(const void *src)
{
    uint64_t v;
    if (!src) return 0;
    memcpy(&v, src, sizeof(v));
#if FNV_IS_BIG_ENDIAN
    return v;
#else
    return fnv_bswap64(v);
#endif
}

static inline void fnv_swap_inplace_u16(void *p)
{
    uint16_t v;
    if (!p) return;
    memcpy(&v, p, sizeof(v));
    v = fnv_bswap16(v);
    memcpy(p, &v, sizeof(v));
}

static inline void fnv_swap_inplace_u32(void *p)
{
    uint32_t v;
    if (!p) return;
    memcpy(&v, p, sizeof(v));
    v = fnv_bswap32(v);
    memcpy(p, &v, sizeof(v));
}

static inline void fnv_swap_inplace_f32(void *p)
{
    uint32_t v;
    if (!p) return;
    memcpy(&v, p, sizeof(v));
    v = fnv_bswap32(v);
    memcpy(p, &v, sizeof(v));
}

#ifdef __cplusplus
}
#endif

#endif /* FNV_ENDIAN_WII_H */
