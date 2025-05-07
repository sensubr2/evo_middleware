#ifndef FS_STACK_H
#define FS_STACK_H

#include "fs_port.h"
#include "fs_object.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FS_MAX_STACK_ELEMENTS 32

typedef struct FsStack
{
    FS_LONG  m_Head;
    FS_LONG  m_Elements[FS_MAX_STACK_ELEMENTS];

} FsStack;

void          FS_Stack_Init       (FsStack* fsStack);
void          FS_Stack_Push       (FsStack* fsStack, FS_LONG value);
FS_LONG       FS_Stack_Pop        (FsStack* fsStack);
FS_BOOLEAN    FS_Stack_IsEmpty    (FsStack* fsStack);


#ifdef __cplusplus
}
#endif

#endif
