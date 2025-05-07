#include "type.h"
#include "ucos.h"
/*this is frustating we need to have a good mechanism for file includes*/
#include "parambagtypes.h"
#include "parambagapi.h"
#include "navitypes.h"
#include "naviapi.h"
#include "navigator_internal.h"

OS_EVENT *task_sync_sem;

UBYTE OSGetTaskID (void)
{
	return 0;
}

void *OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    void * msg = NULL;
    return(msg);
}


OS_STATUS OSQEasyPost (void *payload, UBYTE payload_size, OS_EVENT *pevent,
                    UBYTE source_id, UBYTE dest_id, ULONG msg_ev)
{
	NAV_INT_PAYLOAD *pPayload;
	int handle;
	switch(msg_ev)
	{
		 case NAV_EV_NEW_WORK:
            pPayload = (NAV_INT_PAYLOAD *) payload;
            pPayload->handler(pPayload->type, pPayload->pHandler_param,&(handle));
            break;
	}
    return 0;
}
typedef struct ret_response
{
   NAV_ULONG return_status;
}nav_pl_sync_response;


OS_STATUS OSQEasyPostSyncTimeout(void *payload, UBYTE payload_size, OS_EVENT *pevent, 
	UBYTE source_id, UBYTE dest_id, ULONG msg_ev, ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout)
{
	NAV_INT_PAYLOAD *pPayload;
	nav_pl_sync_response *ret_response = (nav_pl_sync_response*)ret_pl;
	int handle;
	switch(msg_ev)
	{
		 case NAV_EV_NEW_WORK:
            pPayload = (NAV_INT_PAYLOAD *) payload;
            pPayload->handler(pPayload->type, pPayload->pHandler_param,&(handle));
            break;
	}
    return 0;
}

void OSFreeMsgBuffer (OSMsg *msg)
{
}

OS_STATUS OSSemPost(OS_EVENT *pevent)
{
    int sem_status = 0;
    return((OS_STATUS)sem_status);
}


void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
    int sem_status = 0;
    *err = (UBYTE)sem_status;
}

OS_STATUS OSSyncResponse(void *payload, UBYTE payload_size, OS_EVENT *pevent,
                         UBYTE source_id, UBYTE dest_id, ULONG msg_ev,
                         USHORT mb_count)
{
    return 0;
}

OS_EVENT * OSSemCreate(USHORT cnt)
{
	OS_EVENT *retval = NULL;
	//printf("Inside the function %s\n", __FUNCTION__);
	retval = (OS_EVENT *)malloc(sizeof(OS_EVENT));
	return retval;
}

OS_EVENT *OSQCreate(void **start, UBYTE size)
{
	OS_EVENT *retval = NULL;
	//printf("Inside the function %s\n", __FUNCTION__);
	retval = (OS_EVENT *)malloc(sizeof(OS_EVENT));
	return retval;
}

ULONG OSTimeGet(void)
{
	return 12345;
}
