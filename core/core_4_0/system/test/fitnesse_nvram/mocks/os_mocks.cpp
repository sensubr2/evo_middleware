#include "stdafx.h"
#include "type.h"
#include "ucos.h"

OS_EVENT *g_nvram_sem;

OS_EVENT *OSSemCreate(USHORT value)
{
    MOCK(1,(IN(value)));    
    return (OS_EVENT *)1;
}

OS_STATUS OSSemPost(OS_EVENT *pevent)
{
    MOCK(1,(IN_PTR(pevent)));
    return OK;
}

void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    MOCK_VOID(3,(IN_PTR(pevent),IN(timeout),OUT(err)));

}

void OSTimeDly(USHORT ticks)
{
    return;
}