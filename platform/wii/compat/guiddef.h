/* M1: minimal <guiddef.h> shim (no COM runtime). */
#pragma once
#include <stdint.h>
#ifndef GUID_DEFINED
#define GUID_DEFINED
typedef struct _GUID {
    uint32_t Data1;
    uint16_t Data2;
    uint16_t Data3;
    uint8_t Data4[8];
} GUID;
typedef GUID IID;
typedef GUID CLSID;
#endif
#ifndef REFGUID
#define REFGUID const GUID&
#endif
#ifndef DEFINE_GUID
#define DEFINE_GUID(name, l, w1, w2, b1, b2, b3, b4, b5, b6, b7, b8) \
    const GUID name = { (uint32_t)(l), (uint16_t)(w1), (uint16_t)(w2), \
                        { (b1), (b2), (b3), (b4), (b5), (b6), (b7), (b8) } }
#endif
