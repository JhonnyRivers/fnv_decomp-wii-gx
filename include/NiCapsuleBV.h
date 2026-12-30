#pragma once

#include "NiBoundingVolume.h"
#include "NiPoint3.h"

class NiTransform;

// pdb: class NiCapsuleBV, size 0x3c, bases: NiBoundingVolume, 4 members
class NiCapsuleBV : public NiBoundingVolume
{
public:
    virtual NiBoundingVolume* Clone();

    void UpdateSegment();
    void TransformToWorld(const NiCapsuleBV& kModel, const NiTransform& kWorld);
    void Copy(const NiBoundingVolume& kABV);
    int IsEqual(const NiBoundingVolume& kABV) const;
    NiCapsuleBV* CopyConstruct(const NiCapsuleBV& source);

    NiPoint3 m_kCenter;
    NiPoint3 m_kAxis; // src: XBOX_RETAIL_PDB +0x10 (old: m_kAxisDirection)
    float m_fExtent; // src: XBOX_RETAIL_PDB +0x1c (old: m_fHalfLength)
#if defined(GEKKO)
    // Codex: preserve the raw segment overlay as bytes to avoid a non-trivial union.
    char _pad[0x18];
#else
    union
    {
        char _pad[0x18];
        struct
        {
            NiPoint3 m_kSegOrigin;
            NiPoint3 m_kSegDir;
        };
    };
#endif
    float m_fBoundRadius;
};
