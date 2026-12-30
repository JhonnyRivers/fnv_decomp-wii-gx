/* M1: minimal <mmsystem.h> shim for PowerPC. */
#pragma once
#include <stdint.h>
typedef uint32_t MMRESULT;
typedef uint32_t FOURCC;
typedef uint32_t MCIERROR;
typedef uint32_t UINT;
typedef uint16_t WORD;
typedef uint32_t DWORD;
#ifndef MMVERSION
#define MMVERSION 0x0100
#endif
typedef struct mmtime_tag {
    UINT wType;
    union {
        DWORD ms;
        DWORD sample;
        DWORD cb;
        DWORD ticks;
        struct { uint8_t hour, min, sec, frame, fps, dummy, pad[2]; } smpte;
        struct { DWORD songptrpos; } midi;
    } u;
} MMTIME, *PMMTIME, *LPMMTIME;
typedef struct tMIXERCONTROLDETAILS {
    DWORD cbStruct;
    DWORD dwControlID;
    DWORD cChannels;
    union { void* hwndOwner; DWORD cMultipleItems; } DUMMYUNIONNAME;
    DWORD cbDetails;
    void* paDetails;
} MIXERCONTROLDETAILS, *PMIXERCONTROLDETAILS, *LPMIXERCONTROLDETAILS;
typedef struct wavehdr_tag {
    void* lpData;
    DWORD dwBufferLength;
    DWORD dwBytesRecorded;
    uintptr_t dwUser;
    DWORD dwFlags;
    DWORD dwLoops;
    struct wavehdr_tag* lpNext;
    uintptr_t reserved;
} WAVEHDR, *PWAVEHDR, *LPWAVEHDR;
typedef struct joyinfo_tag {
    UINT wXpos, wYpos, wZpos;
    DWORD dwButtons;
    DWORD dwButtonNumber;
    DWORD dwPOV;
    DWORD dwReserved1, dwReserved2;
} JOYINFO, *PJOYINFO, *LPJOYINFO;
typedef struct joyinfoex_tag {
    DWORD dwSize, dwFlags;
    DWORD dwXpos, dwYpos, dwZpos, dwRpos, dwUpos, dwVpos;
    DWORD dwButtons, dwButtonNumber, dwPOV;
    DWORD dwReserved1, dwReserved2;
} JOYINFOEX, *PJOYINFOEX, *LPJOYINFOEX;
typedef struct midihdr_tag {
    void* lpData;
    DWORD dwBufferLength, dwBytesRecorded;
    uintptr_t dwUser;
    DWORD dwFlags;
    struct midihdr_tag* lpNext;
    uintptr_t reserved;
    DWORD dwOffset;
    uintptr_t dwReserved[8];
} MIDIHDR, *PMIDIHDR, *LPMIDIHDR;
typedef struct midiproptempo_tag { DWORD cbStruct; DWORD dwTempo; } MIDIPROPTEMPO;
typedef struct timecaps_tag {
    UINT wPeriodMin, wPeriodMax;
    UINT wTimeGetCaps;
    UINT wTimeQuery;
    UINT wTicksPerSecond;
} TIMECAPS, *PTIMECAPS, *LPTIMECAPS;
