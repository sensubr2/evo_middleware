#include "stubs.h"
#include "mocks.h"
#include <pthread.h>

OS_EVENT sem;
long *mem;

#define FAILED 255
#define OK 0

void OSSemPend(void * pevent, USHORT timeout, UBYTE * err)
{
    *err = 0;
}

OS_STATUS OSSemPost(OS_EVENT * pevent)
{
    return OK;  
}

#if 0
OS_EVENT * OSSemCreate(USHORT cnt)
{
    return &sem;
}
#endif
OS_STATUS OSTaskCreate (void (*task)(void *pd),
                        pthread_t *ThreadId, 
                        UBYTE priority,
                        void *arg,
                        ULONG *stack_start,
                        ULONG stack_size)
{
	static int controlFlagTaskCreate = 0;
	if(f_controlOSTaskCreate == 0)
	{
		return FAILED;
	}
	else if(f_controlOSTaskCreate == 1)
	{
		return OK;
	}
	else if(f_controlOSTaskCreate == 2)
	{
		if(controlFlagTaskCreate == 0)
		{
			controlFlagTaskCreate++;
			return OK;
		}
		else if (controlFlagTaskCreate == 1)
		{
			return FAILED;
		}
	}
	else
	{
		return FAILED;
	}
}

#if 1
OS_EVENT *OSQCreate(void **start, UBYTE size)
{
	static int controlFlagQCreate = 0;

	if (f_controlOSQCreate == 0)
	{
		return NULL;
	}
	else if (f_controlOSQCreate == 1)
	{
		return (OS_EVENT *)malloc(sizeof(OS_EVENT));
	}
	else if (f_controlOSQCreate == 2)
	{
		if(controlFlagQCreate == 0)
		{
			controlFlagQCreate++;
			return (OS_EVENT *)malloc(sizeof(OS_EVENT));
		}
		else if(controlFlagQCreate == 1)
		{
			return NULL;
		}
	}
	else
	{
		return NULL;
	}
}
#endif

OS_STATUS OSThreadExit( pthread_t thread_id,void*  value_ptr)
{
	return OK;
}

OS_STATUS OSQPendPayload(OS_EVENT *pevent, ULONG *event, OS_PAYLOAD *payload, USHORT *payload_size, USHORT timeout)
{
/*
	static int controlFlagOSQPendPayload = 0;

	if(f_controlOSQPendPayload == 0)
	{
		return FAILED;
	}
	else if(f_controlOSQPendPayload == 1)
	{
		return OK;
	}
	else if(f_controlOSQPendPayload == 2)
	{
		if(controlFlagOSQPendPayload == 0)
		{
			controlFlagOSQPendPayload++;
			return OK;
		}
		else if (controlFlagOSQPendPayload == 1)
		{
			return FAILED;
		}
	}
	else
	{
		return FAILED;
	}
*/
	return OK;
}

void OSThreadSetAffinity(int cpus_to_use)
{
}

OS_STATUS OSQPostPayload(OS_EVENT *pevent, ULONG event, void *payload,
                                USHORT payload_size)
{
	static int controlFlagOSQPostPayload = 0;
	if(f_controlOSQPostPayload == 0)
	{
		return FAILED;
	}
	else if(f_controlOSQPostPayload == 1)
	{
		return OK;
	}
	else if(f_controlOSQPostPayload == 2)
	{
		if(controlFlagOSQPostPayload == 0)
		{
			controlFlagOSQPostPayload++;
			return OK;
		}
		else if (controlFlagOSQPostPayload == 1)
		{
			return FAILED;
		}
	}
	else
	{
		return FAILED;
	}
}

void *daVinciHEAP_allocate(int size, int user)
{
	static int controlHeapAllocate = 0;

	if (f_controlHeapAllocate == 0)
	{
		return NULL;
	}
	else if (f_controlHeapAllocate == 1)
	{
		return malloc(size);
	}
	else if (f_controlHeapAllocate == 2)
	{
		if(controlHeapAllocate == 0)
		{
			controlHeapAllocate++;
			return malloc(size);
		}
		else if(controlHeapAllocate == 1)
		{
			return NULL;
		}
	}
	else
	{
		return NULL;
	}
}

void daVinciHEAP_free(void *p)
{
	free(p);
}
