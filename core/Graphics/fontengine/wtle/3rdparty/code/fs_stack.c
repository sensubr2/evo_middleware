#include "fs_stack.h"

void FS_Stack_Init(FsStack* stack)
{
    if (NULL != stack)
    {
        stack->m_Head = 0;
    }
}

void FS_Stack_Push(FsStack* fsStack, FS_LONG value)
{
    if (NULL != fsStack)
    {
        if (fsStack->m_Head < FS_MAX_STACK_ELEMENTS)
        {
            fsStack->m_Elements[fsStack->m_Head] = value;
            fsStack->m_Head++;
        }
    }
}

FS_LONG FS_Stack_Pop(FsStack* fsStack)
{
    FS_LONG value = -1;

    if (NULL != fsStack)
    {
        if (!FS_Stack_IsEmpty(fsStack))
        {
            fsStack->m_Head--;
            value = fsStack->m_Elements[fsStack->m_Head];
        }
    }
    return value;
}

FS_BOOLEAN FS_Stack_IsEmpty(FsStack* fsStack)
{
    FS_BOOLEAN isEmpty = 1;

    if (NULL != fsStack)
    {
        isEmpty = (fsStack->m_Head == 0);
    }
    return isEmpty;
}

