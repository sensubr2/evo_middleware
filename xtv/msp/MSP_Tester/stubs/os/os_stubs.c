#include <string.h>

#include "type.h"
#include "ndstypes.h"
#include "ucos.h"
#include "xtvtypes.h"

#define X_NDS_OS_STATUS_OK            0
#define X_NDS_OS_STATUS_FAIL          1
#define X_NDS_OS_STATUS_TIMEOUT       2
typedef void X_NDS_OS_MAIN_FUNCTION (void *);       /* typedef for declaration of task entry point */

#define MSP_QUEUE_SIZE				25
#define MSP_STACK_SIZE				12000

OS_EVENT *msp_queue;
static void *queue_buffer[MSP_QUEUE_SIZE];
static ULONG MspStack[MSP_STACK_SIZE / 4];
unsigned char msp_task_id ;

#define X_NDS_OS_FREE		 0
#define X_NDS_OS_IN_USE		 1
#define X_NDS_OS_CONST_EVENT 0
void* myalloc (unsigned int bytes);
void myfree (void *ptr);

int X_NDS_OS_CreateSemaphore (void **sem_handle,
                              int  init_val)
{
	int result;

	*sem_handle = (OS_EVENT *)OSSemCreate((unsigned short)init_val);

	if (*sem_handle == (OS_EVENT *)0)
		result = X_ERROR;
	else
		result = X_OK;

	return ( result );
}

int X_NDS_OS_RequestSemaphore (void *sem_handle)
{
	unsigned char	err;
	int				stat;
	unsigned short timeout = 0;

	OSSemPend((OS_EVENT *)sem_handle, timeout, &err);
	switch( err )
	{
	case OS_NO_ERR: 
		stat = X_NDS_OS_STATUS_OK;
		break;
	case OS_TIMEOUT:
		stat = X_NDS_OS_STATUS_TIMEOUT;
		break;
	default:
		stat = X_NDS_OS_STATUS_FAIL;
		break;
	}

	return ( stat );
}

int X_NDS_OS_ReleaseSemaphore (void *sem_handle)
{
	return (OSSemPost ((OS_EVENT *)sem_handle));
}

int X_NDS_OS_CreateProcess (char                  *process_abbreviation,
							X_NDS_OS_MAIN_FUNCTION  *task_main_function,
							int                   priority_index,
							unsigned long         stack_size,
							unsigned long         queue_size,
							int                   queue_item_size,
							unsigned long         *process_handle)
{
	msp_queue = OSQCreate (queue_buffer, queue_size);

	OSAddTask(task_main_function, priority_index, MspStack, stack_size);
	msp_task_id = priority_index;

	*process_handle = 0;

	return 0;
}

int X_NDS_OS_Send_MessageEx (unsigned long process_handle, void *item, int item_size)
{
	int    sig_stat;
	XUCHAR msg_stat;
	OSMsg *msg_p;

	msg_p = (OSMsg *) OSGetMsgBuffer(item_size, &msg_stat);

	if (msg_stat == OS_NO_ERR)
	{
		XUCHAR task_id;
		task_id = OSGetTaskID();

		memcpy(msg_p->msg_pl,item,item_size);
		msg_p->msg_len=item_size;

		sig_stat = OSQPost(msp_queue, msg_p,
		                   task_id, msp_task_id,
		                   X_NDS_OS_CONST_EVENT);

		if (sig_stat != OS_NO_ERR)
		{
			OSFreeMsgBuffer(msg_p);
			return X_ERROR;
		}
	}

	return X_OK;
}

unsigned long X_NDS_OS_Get_Task_Handle (void)
{
	unsigned long UL_TaskHandle = 0;
	unsigned char UC_TaskHandle = 0;

	UC_TaskHandle = OSGetTaskID();
	UL_TaskHandle = (unsigned long)UC_TaskHandle;

	return UL_TaskHandle;
}

int X_NDS_OS_Get_MessageEx(unsigned long process_handle, void *item, int max_len)
{
	unsigned char sig_stat;
	OSMsg *msg_p ;

	msg_p = (OSMsg *)OSQPend (msp_queue, 0, &sig_stat);
	if (sig_stat == OS_NO_ERR )
	{
		if (msg_p->msg_len > max_len)
			{
				return X_ERROR;
			}

		memcpy(item,msg_p->msg_pl,msg_p->msg_len);

		OSFreeMsgBuffer(msg_p);

		return X_OK;
	}

	return X_ERROR;
}

unsigned int sleep(unsigned int interval)
{
	return 0;
}

unsigned int usleep(unsigned int interval)
{
	return 0;
}

static int cnt = 0;

void* myalloc (unsigned int bytes)
{
	
	void *ptr = malloc (bytes);
	cnt++;
	return ptr;
}

void myfree (void *ptr)
{
	free (ptr);
	cnt--;

}
