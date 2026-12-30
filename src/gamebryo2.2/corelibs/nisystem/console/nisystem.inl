#include "nisystem_decls.h"
#if defined(GEKKO)
#include <stdarg.h>
#include <stdio.h>
#endif

// @fnv 0x00a305b0
// pdb: NiSprintf | NiD3DGPUProgramCache.obj | retail, upstream name already matches, high
// pdb params: pcDest, stDestSize, pcFormat, iRet
// pdb locals: kArgs
int __cdecl NiSprintf(char* buffer, unsigned int size, const char* format, ...)
{
    if (!size)
        return 1;
#if defined(GEKKO)
    // Codex: use the PowerPC EABI va_list instead of the original x86 stack pointer.
    va_list args;
    va_start(args, format);
    int result = vsnprintf(buffer, size, format, args);
    va_end(args);
#else
    char* args = (char*)(&format + 1);
    int result = vsprintf_s(buffer, size, format, args);
#endif
    buffer[size - 1] = 0;
    return result;
}
