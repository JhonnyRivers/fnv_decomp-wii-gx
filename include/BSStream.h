#pragma once
#include "NiPointer.h"

#include "NiStream.h"

class NiNode;
class NiObjectNET;
class BSNodeReferences;
template <class T> class NiTStringMap;

// pdb: class BSStream, size 0x5cc, bases: NiStream, 2 members
class BSStream : public NiStream
{
public:
    union
    {
        int unk5c4;
        NiTStringMap<NiObjectNET*>* m_pObjectNameMap;
        unsigned int streamState;
        int m_5c4;
    };
    /* Codex Wii GCC adaptation: this occupies the original +0x5c8 word.
     * Keep the owning pointer as a direct member so its lifetime is standard
     * C++; the former anonymous aggregate was rejected by GCC. */
    NiPointer<BSNodeReferences> m_spNodeReferences;
    static_assert(sizeof(NiPointer<BSNodeReferences>) == sizeof(int),
                  "BSStream +0x5c8 pointer word layout changed");

    BSStream();
    virtual ~BSStream();

    using NiStream::BSStream_Load;
    virtual bool BSStream_Load(const char* apFileName);

    unsigned int NiStream_GetObjectCount();
    NiNode* NiStream_GetObjectAt(unsigned int i);
    void DestroyObject();
    void* FUN_0043d150(unsigned int flags);
};
