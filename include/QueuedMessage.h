// Wii portability adaptations authored by Codex, 2026-12-30.
#pragma once

#include "NiAVObject.h"

class WaitableObject;
class PathingSolution;
#include "PATHING_MESSAGE_TYPE.h"

class QueuedMessage
{
public:
    int m_eMessageType;
    NiPointer<WaitableObject> m_pPathingSolution;

    QueuedMessage(PATHING_MESSAGE_TYPE type, const NiPointer<PathingSolution>& solution);
    ~QueuedMessage();
    QueuedMessage& operator=(const QueuedMessage&);
};
