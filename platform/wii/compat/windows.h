/* platform/wii/compat/windows.h
 *
 * M1: Minimal Win32 compatibility header for the Gamebryo/Bethesda sources.
 * Adapted for devkitPPC/libogc by Codex, 2026-12-30.
 *
 * This is NOT a Windows emulation layer: it provides the scalar types,
 * calling-convention macros, critical sections and a handful of time/thread
 * helpers needed to compile the decompiled PC sources on PowerPC EABI. The
 * Gamebryo engine only gets linked after the remaining platform services are
 * wired to PAL_OS/PAL_FS (M2+).
 */
#pragma once
#ifndef FNV_WII_WINDOWS_H
#define FNV_WII_WINDOWS_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <errno.h>
#include "msvc_crt_compat.h"

/* The Wii is a 32-bit big-endian target; keep Win32 scalar widths intact. */
typedef int                 BOOL;
typedef char                CHAR;
typedef signed char         INT8, *PINT8;
typedef unsigned char       UCHAR;
typedef unsigned char       BYTE, *PBYTE, *LPBYTE;
typedef short               SHORT;
typedef unsigned short      USHORT, *PUSHORT;
typedef unsigned short      WORD, *PWORD, *LPWORD;
typedef int                 INT, *PINT;
typedef unsigned int        UINT, *PUINT;
typedef long                LONG, *PLONG, *LPLONG;
typedef unsigned long       ULONG, *PULONG;
typedef int32_t             INT32;
typedef uint32_t            UINT32;
typedef int64_t             INT64, LONGLONG;
typedef uint64_t            UINT64, ULONGLONG;
typedef int32_t             HRESULT;
typedef uint32_t            DWORD, *PDWORD, *LPDWORD;
typedef uint32_t            LCID, *PLCID;
typedef uint16_t            LANGID;
typedef uint16_t            ATOM;
typedef float               FLOAT;
typedef double              DOUBLE;
typedef void                VOID, *PVOID, *LPVOID;
typedef const void*         LPCVOID;
typedef void*               HANDLE, *PHANDLE, *LPHANDLE;
typedef void*               HMODULE, *HINSTANCE;
typedef void*               HWND;
typedef void*               HDC;
typedef void*               HKEY;
typedef void*               HCRITICALSECTION;

typedef intptr_t            INT_PTR, *PINT_PTR;
typedef uintptr_t           UINT_PTR, *PUINT_PTR;
typedef intptr_t            LONG_PTR, *PLONG_PTR;
typedef uintptr_t           ULONG_PTR, *PULONG_PTR;
typedef uintptr_t           DWORD_PTR, *PDWORD_PTR;
typedef uintptr_t           SIZE_T;
typedef intptr_t            SSIZE_T;
typedef intptr_t            LRESULT, *PLRESULT;
typedef uintptr_t           WPARAM;
typedef intptr_t            LPARAM;
typedef intptr_t (*FARPROC)(void);

typedef char*               LPSTR, *PSTR, *LPTSTR;
typedef const char*         LPCSTR, *PCSTR, *LPCTSTR;
typedef uint16_t            WCHAR, *PWCHAR, *LPWSTR, *PWSTR;
typedef const uint16_t*     LPCWSTR, *PCWSTR;

#ifndef TCHAR
#define TCHAR char
#endif
#ifndef _TEXT
#define _TEXT(x) x
#endif
#ifndef TEXT
#define TEXT(x) x
#endif
#ifndef CHAR_BIT
#define CHAR_BIT 8
#endif

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#ifndef WINAPI
#define WINAPI
#endif
#ifndef APIENTRY
#define APIENTRY
#endif
#ifndef CALLBACK
#define CALLBACK
#endif
#ifndef PASCAL
#define PASCAL
#endif
#ifndef CONST
#define CONST const
#endif
#ifndef IN
#define IN
#endif
#ifndef OUT
#define OUT
#endif
#ifndef OPTIONAL
#define OPTIONAL
#endif

#ifndef MAX_PATH
#define MAX_PATH 260
#endif
#ifndef INFINITE
#define INFINITE 0xFFFFFFFFu
#endif
#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#endif
#ifndef INVALID_FILE_ATTRIBUTES
#define INVALID_FILE_ATTRIBUTES ((DWORD)0xFFFFFFFFu)
#endif

#ifndef S_OK
#define S_OK ((HRESULT)0)
#endif
#ifndef S_FALSE
#define S_FALSE ((HRESULT)1)
#endif
#ifndef E_FAIL
#define E_FAIL ((HRESULT)0x80004005u)
#endif
#ifndef E_OUTOFMEMORY
#define E_OUTOFMEMORY ((HRESULT)0x8007000Eu)
#endif
#ifndef E_INVALIDARG
#define E_INVALIDARG ((HRESULT)0x80070057u)
#endif
#ifndef E_NOTIMPL
#define E_NOTIMPL ((HRESULT)0x80004001u)
#endif

/* Windef helper macros. */
#ifndef LOWORD
#define LOWORD(l) ((WORD)(((uintptr_t)(l)) & 0xffffu))
#endif
#ifndef HIWORD
#define HIWORD(l) ((WORD)((((uintptr_t)(l)) >> 16) & 0xffffu))
#endif
#ifndef MAKEWORD
#define MAKEWORD(a, b) ((WORD)(((BYTE)((uintptr_t)(a) & 0xffu)) | ((WORD)((BYTE)((uintptr_t)(b) & 0xffu))) << 8))
#endif
#ifndef MAKELONG
#define MAKELONG(a, b) ((LONG)(((WORD)((uintptr_t)(a) & 0xffffu)) | ((DWORD)((WORD)((uintptr_t)(b) & 0xffffu))) << 16))
#endif
#ifndef RGB
#define RGB(r, g, b) ((DWORD)(((BYTE)(r) | ((WORD)((BYTE)(g)) << 8)) | (((DWORD)(BYTE)(b)) << 16)))
#endif

/* SEH is not available on PowerPC EABI. Keep the __try/__except syntax valid
 * and let the guarded handler compile but never run. This is sufficient for
 * M1 (compile) and the engine's exception-free error paths. */
#ifndef __try
#define __try
#endif
#ifndef __except
#define __except(filter) if (0 && (filter))
#endif
#ifndef __finally
#define __finally if (0)
#endif
#ifndef __leave
#define __leave
#endif
#ifndef GetExceptionCode
#define GetExceptionCode() 0
#endif
#ifndef GetExceptionInformation
#define GetExceptionInformation() ((void*)0)
#endif
#ifndef EXCEPTION_EXECUTE_HANDLER
#define EXCEPTION_EXECUTE_HANDLER 1
#endif
#ifndef EXCEPTION_CONTINUE_SEARCH
#define EXCEPTION_CONTINUE_SEARCH 0
#endif
#ifndef EXCEPTION_CONTINUE_EXECUTION
#define EXCEPTION_CONTINUE_EXECUTION (-1)
#endif

typedef union _LARGE_INTEGER {
    struct {
        DWORD LowPart;
        LONG HighPart;
    } u;
    int64_t QuadPart;
} LARGE_INTEGER, *PLARGE_INTEGER;

typedef struct _FILETIME {
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
} FILETIME, *PFILETIME, *LPFILETIME;

typedef struct _SYSTEMTIME {
    WORD wYear, wMonth, wDayOfWeek, wDay;
    WORD wHour, wMinute, wSecond, wMilliseconds;
} SYSTEMTIME, *PSYSTEMTIME, *LPSYSTEMTIME;

/* Keep the x86 layout of RTL_CRITICAL_SECTION (24 bytes on 32-bit) so class
 * layouts computed from the decompiled sources stay intact. LockCount is used
 * as the spin flag, OwningThread/RecursionCount implement recursion. */
typedef struct _FNV_RTL_CRITICAL_SECTION {
    void* DebugInfo;
    volatile int32_t LockCount;
    volatile int32_t RecursionCount;
    volatile uintptr_t OwningThread;
    volatile uintptr_t LockSemaphore;
    volatile uintptr_t SpinCount;
} CRITICAL_SECTION, *PCRITICAL_SECTION, *LPCRITICAL_SECTION;

typedef struct _RTL_CRITICAL_SECTION_DEBUG* PRTL_CRITICAL_SECTION_DEBUG;

/* Thread identifiers come from PAL_OS (M2). */
#ifdef __cplusplus
extern "C" {
#endif
uintptr_t pal_thread_self_id(void);
void pal_thread_sleep_ms(uint32_t ms);
uint64_t pal_time_ms(void);
uint64_t pal_time_ticks(void);

typedef DWORD (WINAPI *LPTHREAD_START_ROUTINE)(LPVOID param);
HANDLE CreateThread(void* attributes, SIZE_T stack_size, LPTHREAD_START_ROUTINE start,
                    LPVOID param, DWORD create_flags, LPDWORD thread_id);
DWORD WaitForSingleObject(HANDLE handle, DWORD milliseconds);
BOOL CloseHandle(HANDLE handle);
HANDLE CreateEventA(void* attributes, BOOL manual_reset, BOOL initial_state, LPCSTR name);
BOOL SetEvent(HANDLE handle);
BOOL ResetEvent(HANDLE handle);
DWORD GetCurrentThreadId(void);
DWORD GetCurrentProcessId(void);
DWORD GetTickCount(void);
BOOL QueryPerformanceCounter(LARGE_INTEGER* counter);
BOOL QueryPerformanceFrequency(LARGE_INTEGER* frequency);
DWORD GetLastError(void);
void SetLastError(DWORD error);
void Sleep(DWORD milliseconds);
void DebugBreak(void);
void OutputDebugStringA(LPCSTR text);
DWORD TlsAlloc(void);
LPVOID TlsGetValue(DWORD index);
BOOL TlsSetValue(DWORD index, LPVOID value);
BOOL TlsFree(DWORD index);
LPVOID VirtualAlloc(LPVOID address, SIZE_T size, DWORD allocation_type, DWORD protect);
BOOL VirtualFree(LPVOID address, SIZE_T size, DWORD free_type);
HANDLE GetProcessHeap(void);
LPVOID HeapAlloc(HANDLE heap, DWORD flags, SIZE_T bytes);
BOOL HeapFree(HANDLE heap, DWORD flags, LPVOID memory);
HMODULE LoadLibraryA(LPCSTR name);
FARPROC GetProcAddress(HMODULE module, LPCSTR name);
BOOL FreeLibrary(HMODULE module);
BOOL DeleteFileA(LPCSTR path);
BOOL CreateDirectoryA(LPCSTR path, LPVOID security_attributes);
BOOL FindClose(HANDLE find_handle);
BOOL FileTimeToSystemTime(const FILETIME* file_time, SYSTEMTIME* system_time);
BOOL SystemTimeToTzSpecificLocalTime(const void* tz, const SYSTEMTIME* utc, SYSTEMTIME* local);
#ifdef __cplusplus
}
#endif

#ifndef MAX_PATH
#define MAX_PATH 260
#endif

typedef struct _WIN32_FIND_DATAA {
    DWORD dwFileAttributes;
    FILETIME ftCreationTime;
    FILETIME ftLastAccessTime;
    FILETIME ftLastWriteTime;
    DWORD nFileSizeHigh;
    DWORD nFileSizeLow;
    DWORD dwReserved0;
    DWORD dwReserved1;
    CHAR cFileName[MAX_PATH];
    CHAR cAlternateFileName[14];
} WIN32_FIND_DATAA, *PWIN32_FIND_DATAA, *LPWIN32_FIND_DATAA;

#ifdef __cplusplus
extern "C" HANDLE FindFirstFileA(LPCSTR file_name, LPWIN32_FIND_DATAA find_data);
#else
HANDLE FindFirstFileA(LPCSTR file_name, LPWIN32_FIND_DATAA find_data);
#endif

#ifndef __cplusplus
void InitializeCriticalSection(CRITICAL_SECTION* section);
BOOL InitializeCriticalSectionAndSpinCount(CRITICAL_SECTION* section, DWORD spin_count);
void DeleteCriticalSection(CRITICAL_SECTION* section);
void EnterCriticalSection(CRITICAL_SECTION* section);
void LeaveCriticalSection(CRITICAL_SECTION* section);
BOOL TryEnterCriticalSection(CRITICAL_SECTION* section);
#endif

/* Inline critical-section bodies: C++ only (the decompiled engine is C++). */
#ifdef __cplusplus

static inline void fnv_wii_cs_init(CRITICAL_SECTION* section)
{
    if (!section)
        return;
    section->DebugInfo = 0;
    section->LockCount = 0;
    section->RecursionCount = 0;
    section->OwningThread = 0;
    section->LockSemaphore = 0;
    section->SpinCount = 0;
}

inline void InitializeCriticalSection(CRITICAL_SECTION* section)
{
    fnv_wii_cs_init(section);
}

inline BOOL InitializeCriticalSectionAndSpinCount(CRITICAL_SECTION* section, DWORD spin_count)
{
    fnv_wii_cs_init(section);
    if (section)
        section->SpinCount = spin_count;
    return TRUE;
}

inline void DeleteCriticalSection(CRITICAL_SECTION* section)
{
    (void)section;
}

inline void EnterCriticalSection(CRITICAL_SECTION* section)
{
    uintptr_t self;
    if (!section)
        return;
    self = pal_thread_self_id();
    if (section->OwningThread == self) {
        ++section->RecursionCount;
        return;
    }
    while (__sync_lock_test_and_set(&section->LockCount, 1)) {
        /* Single-core Wii: yield to the other thread until it releases. */
        pal_thread_sleep_ms(0);
    }
    section->OwningThread = self;
    section->RecursionCount = 1;
}

inline void LeaveCriticalSection(CRITICAL_SECTION* section)
{
    if (!section)
        return;
    if (section->RecursionCount > 1) {
        --section->RecursionCount;
        return;
    }
    section->RecursionCount = 0;
    section->OwningThread = 0;
    __sync_lock_release(&section->LockCount);
}

inline BOOL TryEnterCriticalSection(CRITICAL_SECTION* section)
{
    uintptr_t self;
    if (!section)
        return FALSE;
    self = pal_thread_self_id();
    if (section->OwningThread == self) {
        ++section->RecursionCount;
        return TRUE;
    }
    if (__sync_lock_test_and_set(&section->LockCount, 1))
        return FALSE;
    section->OwningThread = self;
    section->RecursionCount = 1;
    return TRUE;
}

/* Time/thread helpers backed by PAL_OS. */
inline DWORD GetCurrentThreadId(void) { return (DWORD)pal_thread_self_id(); }
inline DWORD GetCurrentProcessId(void) { return 1; }
inline DWORD GetTickCount(void) { return (DWORD)pal_time_ms(); }
inline void Sleep(DWORD milliseconds) { pal_thread_sleep_ms(milliseconds); }

inline BOOL QueryPerformanceCounter(LARGE_INTEGER* counter)
{
    if (!counter)
        return FALSE;
    counter->QuadPart = (int64_t)pal_time_ticks();
    return TRUE;
}

inline BOOL QueryPerformanceFrequency(LARGE_INTEGER* frequency)
{
    if (!frequency)
        return FALSE;
    /* libogc time base runs at 40.5 MHz (TB_CLOCK on Broadway). */
    frequency->QuadPart = 40500000LL;
    return TRUE;
}

inline void DebugBreak(void) { __builtin_trap(); }

#endif /* __cplusplus */

#endif /* FNV_WII_WINDOWS_H */
