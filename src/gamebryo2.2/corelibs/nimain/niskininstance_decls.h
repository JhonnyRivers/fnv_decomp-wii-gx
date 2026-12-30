// Wii portability adaptations authored by Codex, 2026-12-30.
#if defined(GEKKO)
#include "fnv_interlocked_compat.h"
#endif
// gamebryo2.2/corelibs/nimain/niskininstance_decls.h: local pointer assignment body and allocator declaration
#pragma once

#if !defined(GEKKO)
extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(volatile long*);
#endif
#if !defined(GEKKO)
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);
#endif
#include "../../../../include/NiObject.h"
#include "../../../../include/NiStream.h"

template <class T> __forceinline NiPointer<T>& NiPointer<T>::operator=(T* value)
{
    if (m_pObject != value)
    {
        T* old = m_pObject;
        if (old && InterlockedDecrement((volatile long*)&old->m_uiRefCount) == 0)
            old->DeleteThis();
        m_pObject = value;
        if (value)
            InterlockedIncrement((volatile long*)&value->m_uiRefCount);
    }
    return *this;
}
void* _NiMalloc(unsigned int);
