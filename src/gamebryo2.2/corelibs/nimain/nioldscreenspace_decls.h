// Wii portability adaptations authored by Codex, 2026-12-30.
#if defined(GEKKO)
#include "fnv_interlocked_compat.h"
#endif
// gamebryo2.2/corelibs/nimain/nioldscreenspace_decls.h: declares ScreenReference, ScreenPointer
#ifndef NIOLD_SCREENSPACE_DECLS_H
#define NIOLD_SCREENSPACE_DECLS_H

#if !defined(GEKKO)
extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(volatile long*);
#endif
#if !defined(GEKKO)
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);
#endif
class ScreenReference
{
  public:
    virtual void vfn_00();
    virtual void DeleteThis();
    volatile long references;
    void DecRef()
    {
        if (!InterlockedDecrement(&references))
            DeleteThis();
    }
    void AcquireReference()
    {
        InterlockedIncrement(&references);
    }
};
class ScreenPointer
{
  public:
    ScreenReference* pointer;
    ScreenPointer() throw() : pointer(0)
    {}
    ~ScreenPointer() throw()
    {
        if (pointer)
            pointer->DecRef();
    }
    ScreenPointer& operator=(const ScreenPointer& other) throw()
    {
        if (pointer == other.pointer)
            return *this;
        ScreenReference* old = pointer;
        if (old != 0)
            old->DecRef();
        pointer = other.pointer;
        if (pointer)
            pointer->AcquireReference();
        return *this;
    }
};
#endif
