

#include "type.h"
#include "ucos.h"
#include "apitype.h"

OS_EVENT *task_sync_sem;
OS_EVENT *OFS_EV_QUEUE;
OS_STATUS OSSemPost(OS_EVENT *pevent)
{
    int sem_status = 0;
    return((OS_STATUS)sem_status);
}

UBYTE OSGetTaskID (void)
{
    int i = 0;
    return ((UBYTE)i);
}
void SetExtendedError(UBYTE area, UBYTE fault)
{

}

void OSExitCritical(void)
{
}

void IpClearLastError(void)
{
    return;
}
OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev)
{
    return 0;
}
OS_STATUS OSQEasyPostDlyLoop(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT delay, USHORT attempts)
{
	return 0;
}
void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    int sem_status = 0;
    *err = (UBYTE)sem_status;
}

OS_EVENT * OSSemCreate(USHORT cnt)
{
	OS_EVENT *retval = NULL;
	//printf("Inside the function %s\n", __FUNCTION__);
	retval = (OS_EVENT *)malloc(sizeof(OS_EVENT));
	return retval;
}

void OSFreeMsgBuffer (OSMsg *msg)
{
}

void *OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    void * msg = NULL;
    return(msg);
}

void OSEnterCritical(void)
{
}



void *APIPseudoMalloc(int size)
{
    return(malloc(size));
}
void APIPseudoFree(void *ptr)
{
    free(ptr);
}

void *PseudoMalloc (int size)
{
    return(malloc(size));
}

void PseudoFree(void *ptr)
{
    free(ptr);
}
STATUS TimerSetTimer( UBYTE *timer_id, ULONG delay, OS_EVENT *pevent,
                      UBYTE dest_id, UBYTE source_id, ULONG msg_ev )
{
    STATUS status = OK;
   *timer_id = 0;
    return (status);
}
typedef unsigned long TIME_STAMP;
/*
TIME_STAMP ConvertNdsTimeToTimeStamp(const NDS_TIME *p_ndsTime)
{
    return (OK);
}
*/

STATUS GetUtcNdsCurrentTime(NDS_TIME *nds_time)
{
    return (OK);
}
STATUS NDS_Authenticate(UBYTE nonce[35],UBYTE username[35],UBYTE response[35])
{
	return OK;
}

OS_STATUS OSSyncResponse(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                         UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                         USHORT mb_count)
{
    return 0;
}
