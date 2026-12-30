// Wii portability adaptations authored by Codex, 2026-12-30.
// bssystem/bsfile_decls.h: the shared BSFile/NiFile/MemoryManager plus the externals bsfile.cpp calls
#ifndef FNV_BSFILE_PRIVATE_DECLS_H
#define FNV_BSFILE_PRIVATE_DECLS_H

#include "../../include/BSFile.h"
#if defined(GEKKO)
#include "../../platform/wii/compat/crt_file_compat.h"
#endif
#include "../../include/MemoryManager.h"

extern MemoryManager g_memoryManager;
int __cdecl FUN_00ecbf05(const char* path, int mode);

#endif
