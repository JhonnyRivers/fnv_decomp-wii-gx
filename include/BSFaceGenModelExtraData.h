#pragma once
#include "NiPointer.h"

#include "NiExtraData.h"

class BSFaceGenModel;

class __declspec(novtable) BSFaceGenModelExtraData : public NiExtraData
{
public:
    BSFaceGenModelExtraData(int apModel);
    virtual ~BSFaceGenModelExtraData();

    virtual void vf37();
    virtual void vf38();

    void IncRefCount();
    unsigned int DecRefCount();
    BSFaceGenModel* GetModelFilePath();
    void FUN_0065bf20();
    void* FUN_0065bef0(unsigned int flags);


    // Codex Wii adaptation: keep the sole used 4-byte runtime view as a direct
    // member; the integer alias had no call sites and made GCC reject the union.
    NiPointer<BSFaceGenModel> m_spModel;
};

