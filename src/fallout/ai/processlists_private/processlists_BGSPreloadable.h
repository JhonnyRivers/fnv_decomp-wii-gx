// fallout/ai/processlists_private/processlists_BGSPreloadable.h: declares BGSPreloadable
#ifndef PROCESSLISTS_PRIVATE_BGSPRELOADABLE_H
#define PROCESSLISTS_PRIVATE_BGSPRELOADABLE_H
#include "processlists_BaseFormComponent.h"
#include "../../../../include/IO_TASK_PRIORITY.h"
class QueuedFile;
// Codex: keep legacy enumerator spellings as aliases to the shared enum.
static const IO_TASK_PRIORITY IO_TASK_PRIORITY_CRITICAL = IO_TASK_PRIORITY_IO_TASK_PRIORITY_CRITICAL;
static const IO_TASK_PRIORITY IO_TASK_PRIORITY_VERY_HIGH = IO_TASK_PRIORITY_IO_TASK_PRIORITY_VERY_HIGH;
static const IO_TASK_PRIORITY IO_TASK_PRIORITY_HIGH = IO_TASK_PRIORITY_IO_TASK_PRIORITY_HIGH;
static const IO_TASK_PRIORITY IO_TASK_PRIORITY_MID = IO_TASK_PRIORITY_IO_TASK_PRIORITY_MID;
static const IO_TASK_PRIORITY IO_TASK_PRIORITY_LOW = IO_TASK_PRIORITY_IO_TASK_PRIORITY_LOW;
static const IO_TASK_PRIORITY IO_TASK_PRIORITY_VERY_LOW = IO_TASK_PRIORITY_IO_TASK_PRIORITY_VERY_LOW;
static const IO_TASK_PRIORITY IO_TASK_PRIORITY_COUNT = IO_TASK_PRIORITY_IO_TASK_PRIORITY_COUNT;
static const IO_TASK_PRIORITY IO_TASK_PRIORITY_INVALID = IO_TASK_PRIORITY_IO_TASK_PRIORITY_INVALID;
class BGSPreloadable : public BaseFormComponent
{
  public:
    BGSPreloadable();
    ~BGSPreloadable();
    virtual void Preload(IO_TASK_PRIORITY priority, QueuedFile* file);
};
FNV_STATIC_ASSERT(sizeof(BGSPreloadable) == 4);
#endif
