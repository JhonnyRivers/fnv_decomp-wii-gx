// Wii portability adaptations authored by Codex, 2026-12-30.
#if defined(GEKKO)
#include "fnv_interlocked_compat.h"
#endif
// gamebryo2.2/corelibs/nimain/nifixedstring_decls.h: declares NiFixedString, NiGlobalStringTable
#ifndef FNV_NIFIXEDSTRING_DECLS_H
#define FNV_NIFIXEDSTRING_DECLS_H
#include "../../../../include/NiFixedString.h"
extern NiFixedString EmptyFS;
#if !defined(GEKKO)
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);
#endif
#endif
