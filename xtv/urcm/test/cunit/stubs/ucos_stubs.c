/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifdef _MSC_VER
#include <windows.h>
#endif

#ifdef URCM_CUNIT_POSIX_OS
#include <pthread.h>
#include <semaphore.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* project include files */
#include "ucos.h"
#include "xdebug_ng.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("ucos_stubs", URCM_CUNIT)


typedef struct msgq {
    void        	**OSQStart;             /* Pointer to start of queue data                              */
    void        	**OSQEnd;               /* Pointer to end   of queue data                              */
    void       		**OSQIn;                /* Pointer to where next message will be inserted  in   the Q  */
    void        	**OSQOut;               /* Pointer to where next message will be extracted from the Q  */
    UBYTE         	OSQSize;              /* Size of queue (maximum number of entries)                   */
    UBYTE         	OSQEntries;           /* Current number of entries in the queue                      */
	void* 			sem;					/*MSGQ semaphore*/
} MSG_Q;


 
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static	OS_EVENT osevent;
static  MSG_Q msgq;

#ifdef URCM_CUNIT_POSIX_OS
static sem_t sems[200];
static int sem_index = 0;
#endif
 /*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************\
  \Constants
\*****************************************************************************/



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
#ifdef URCM_CUNIT_POSIX_OS

OS_STATUS OSAddTask(void (*task)(void *pd), UBYTE priority, ULONG *stack_start, USHORT stack_size)
{
	XDEBUG_DEFINE_FUNC("OSAddTask")

	OS_STATUS stat = OS_NO_ERR;
	int i;
	pthread_t	task_hndl;

	stat = pthread_create(&task_hndl,0,task, (void*)&i );
	
	XDEBUG_HIGH_REPORT_1( 0u, "CreateThread return task_handle = 0x%08X",task_hndl);

	return stat;
};

void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
	XDEBUG_DEFINE_FUNC("OSSemPend")

	if( 0 == sem_wait( (sem_t*)pevent ) )
	{
		*err = OS_NO_ERR;
	}
	else
	{		 
		*err = OS_SEM_ERR;
	}

	XDEBUG_HIGH_REPORT_2( 0u, "Ended for sem_handle = 0x%08X with error: %d", pevent,*err );
	
}

OS_EVENT* OSSemCreate(USHORT value)
{
	XDEBUG_DEFINE_FUNC("OSSemCreate")

	if(sem_index > 199)
	{
		XDEBUG_LOW_REPORT_0( 0u, "CreateSemaphore failed");
		return 1/0;
	}

	sem_t*	psem = &sems[sem_index++];
	
	if( 0 == sem_init(psem, 0, value) )
	{
		XDEBUG_HIGH_REPORT_1( 0u, "CreateSemaphore return sem_handle = 0x%08X", psem );
	}
	else
	{		 
		XDEBUG_HIGH_REPORT_0( 0u, "CreateSemaphore failed");
	}

	return (OS_EVENT*)psem;
}

OS_STATUS OSSemPost(OS_EVENT *pevent)
{
	XDEBUG_DEFINE_FUNC("OSSemPost")

	int stat = OS_NO_ERR;

	stat = sem_post((sem_t*)pevent);

	
	XDEBUG_HIGH_REPORT_2( 0u, "Ended for sem_handle = 0x%08X with error: %d", pevent,stat);

	return stat;
}

void OSTimeDly(USHORT ticks)
{
   unsigned long r;
   struct timespec delay1, delay2;
   
	delay1.tv_sec = 0;
	delay1.tv_nsec = 0;
	delay2.tv_sec = 0;
	delay2.tv_nsec = 0;
	delay1.tv_sec = ticks / 100;
	r = ticks - (delay1.tv_sec * 100);
    delay1.tv_nsec = r * (1000000000 / 100);
	
	while(1) {
		if(nanosleep(&delay1, &delay2) != 0) {
			delay1 = delay2;
			delay2.tv_sec = 0;
			delay2.tv_nsec = 0;
		} else {
			break;
		}
	}

}

#else
OS_STATUS OSAddTask(void (*task)(void *pd), UBYTE priority, ULONG *stack_start, USHORT stack_size)
{
	XDEBUG_DEFINE_FUNC("OSAddTask")

	HANDLE					proc;
	DWORD					proc_id;

	proc = CreateThread((LPSECURITY_ATTRIBUTES) NULL,
									(DWORD)stack_size,
									(LPTHREAD_START_ROUTINE)task,
									(LPVOID)NULL,
									(DWORD) CREATE_SUSPENDED,
									&proc_id );
	
	XDEBUG_HIGH_REPORT_2( 0u, "CreateThread return task_handle = 0x%08X, taskID = 0x%08X",proc,proc_id );

	SetThreadPriority (proc,priority);
	
	ResumeThread(proc);

	return 0;
};

void OSSemPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
	XDEBUG_DEFINE_FUNC("OSSemPend")

	switch( WaitForSingleObject((HANDLE)pevent, INFINITE) )
	{
	case WAIT_OBJECT_0:
		*err = OS_NO_ERR;
		break;
	default:
		*err = OS_SEM_ERR;
		break;
	}
	XDEBUG_HIGH_REPORT_2( 0u, "Ended for sem_handle = 0x%08X with error: %d", pevent,*err );
	
}

OS_EVENT* OSSemCreate(USHORT value)
{
	XDEBUG_DEFINE_FUNC("OSSemCreate")

	OS_EVENT* sem;
	
	sem = (OS_EVENT*)CreateSemaphore ( NULL, value, 999999, NULL );
	
	XDEBUG_HIGH_REPORT_1( 0u, "CreateSemaphore return sem_handle = 0x%08X", sem );

	return sem;
}

OS_STATUS OSSemPost(OS_EVENT *pevent)
{
	XDEBUG_DEFINE_FUNC("OSSemPost")

	OS_STATUS stat;

	if ( ReleaseSemaphore ( (HANDLE) pevent, 1, NULL ) )
	{
		stat = OS_NO_ERR;
	}
	else
	{
		stat = OS_SEM_ERR;
	}
	
	XDEBUG_HIGH_REPORT_2( 0u, "Ended for sem_handle = 0x%08X with error: %d", pevent,stat);

	return stat;
}

void OSTimeDly(USHORT ticks)
{
	Sleep(ticks);
}

#endif

OS_EVENT *OSQCreate(void **start, UBYTE size)
{
	msgq.OSQStart		   = start; 							
	msgq.OSQEnd			   = &start[size];
	msgq.OSQIn			   = start;
	msgq.OSQOut			   = start;
	msgq.OSQSize 		   = size;
	msgq.OSQEntries		   = 0;

	msgq.sem = (void*)OSSemCreate(0);
	
	osevent.OSEventPtr = (void*)&msgq;
		
	return (&osevent);
}

void* OSQPend(OS_EVENT *pevent, USHORT timeout, UBYTE *err)
{
	void			*msg	 = NULL;
	MSG_Q			*pq 	 = NULL;

	pq = (MSG_Q*)pevent->OSEventPtr;			

	OSSemPend(pq->sem, 0,err);

	msg = *pq->OSQOut++;
	pq->OSQEntries--;
	if (pq->OSQOut == pq->OSQEnd)
	{
		pq->OSQOut = pq->OSQStart;
	}

	*err = OS_NO_ERR;

	return msg;
}

USHORT OSQPost(OS_EVENT *pevent, void *msg, UBYTE source_id, UBYTE dest_id, ULONG message_id)
{
	XDEBUG_DEFINE_FUNC("OSQPost")

	MSG_Q		*pq 	= NULL;
	USHORT		retVal	= OS_NO_ERR;

	((OSMsg *)msg)->source_id = source_id;		 /* Add info to message buffer */
	((OSMsg *)msg)->dest_id   = dest_id;
	((OSMsg *)msg)->msg_ev	  = message_id;

	pq = (MSG_Q*)pevent->OSEventPtr;						 /* Point to queue control block					   */

	if (pq->OSQEntries >= pq->OSQSize)			 /* Make sure queue is not full 					   */
	{
		retVal = OS_Q_FULL;
	}
	else
	{

		*pq->OSQIn++ = msg; 					 /* Insert message into queue						   */
		pq->OSQEntries++;						 /* Update the number of entries in the queue		   */
		if (pq->OSQIn == pq->OSQEnd)
		{
			/* Wrap IN pointer if we are at the end of the queue  */
			pq->OSQIn = pq->OSQStart;
		}
	    OSSemPost (pq->sem);

	}
	
	XDEBUG_HIGH_REPORT_1( 0u, "Ended with error: %d",retVal);
	
	return retVal;
}

OS_STATUS OSQEasyPostSyncTimeout(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, ULONG *ret_ev, void *ret_pl, UBYTE ret_pl_sz, USHORT timeout)
{
	OSMsg* msg;
	UBYTE err;

	msg = OSGetMsgBuffer(payload_size,&err);

	memcpy(msg->msg_pl,payload,payload_size);

	msg->mailbox = OSSemCreate(0);

	OSQPost(pevent,(void*)msg,source_id,dest_id,msg_ev);

	OSSemPend(msg->mailbox, 0,&err);

	return OS_NO_ERR;
}

OS_STATUS OSSyncResponse(void *payload, UBYTE payload_size, OS_EVENT *pevent, UBYTE source_id, UBYTE dest_id, ULONG msg_ev, USHORT mb_count)
{
	return OSSemPost(pevent);
}	

OSMsg* OSGetMsgBuffer (USHORT length, UBYTE *err)
{
	XDEBUG_DEFINE_FUNC("OSGetMsgBuffer")

	OSMsg* msg;
	
	msg = (OSMsg*)malloc(sizeof(OSMsg));
	
	msg->msg_pl = malloc(length);

	*err = OS_NO_ERR;
	
	XDEBUG_HIGH_REPORT_2( 0u, "Ended with OSMsg = 0x%08X and Msgpl = 0x%08X", msg,msg->msg_pl);
	
	return msg;
}

void OSFreeMsgBuffer (OSMsg *msg)
{
	free(msg->msg_pl);

	free(msg);
};
	


