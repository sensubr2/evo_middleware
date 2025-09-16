/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Xtvfs Task Implementation   

   Project:		XTV
   Module:		XTVFS
   File:		XtvfsTask.c

  ===========================================================================
  VSS file:    $Workfile: XtvfsTask.c $    $Revision: 22 $
  VSS last change:    $Author: Szak $    $Date: 8/05/04 11:02 $    $Modtime: 7/29/04 14:02 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/kernel.h>
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvfs.h"
#include "xtvdisk.h"
#include "freespace.h"
#include "xtvfstask.h"
#include "xtvporting.h"
#include "xtvfsdeltask.h"
#include "xtvfs_xdebug.h"
#include "XtvfsMessageMultiContainer.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfstask.c",XFS)


/* Sizes of data structures*/
#define STACK_SIZE			4096 
#define QUEUE_SIZE			204 
#define QUEUE_ITEM_SIZE		sizeof(XTVFS_TASK_MESSAGE)

/* timeout for waiting to task to terminate/suspend */
#define TIME_OUT 10


typedef enum _XTVFS_TASK_STATE {
	XTVFS_TASK_STATE_UNDEF = 0,
	XTVFS_TASK_STATE_UNINITIALIZED,
	XTVFS_TASK_STATE_ACTIVE,
	XTVFS_TASK_STATE_INACTIVE,
	XTVFS_TASK_STATE_LAST
} XTVFS_TASK_STATE;

typedef enum _XTVFS_TASK_EVENT {
	XTVFS_TASK_EVENT_UNDEF = 0,
	XTVFS_TASK_EVENT_INIT,
	XTVFS_TASK_EVENT_TERM,
	XTVFS_TASK_EVENT_SUSPEND,
	XTVFS_TASK_EVENT_LAST
} XTVFS_TASK_EVENT;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const char *xtvfs_task_ver_version_str;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XTVFS_TASK_STATE s_xtvfs_task_current_state = XTVFS_TASK_STATE_UNINITIALIZED; 
static unsigned long s_task_handle; 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
void XtvfsTaskMain (void *v);
typedef void XTVFS_MAIN_FUNCTION (void *);       /* typedef for declaration of task entry point */

static XSTATUS XtvfsTask_ChangeState(XTVFS_TASK_EVENT xtvfs_task_current_event); 
static XSTATUS XtvfsTask_InternalCallMe(XTVFS_TASK_CALLBACK_FUNC callbackFunc, void *data, 
												unsigned long data_size,int containerID); 
#ifdef __KERNEL__
static void XtvfsTask_HandleTerminateMessage(void* data); 
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

void XTVFS_TASK_Init(XmmcTimeoutFunction xmmcTimeoutFunction)
{
	XSTATUS stat = X_ERROR ; 
	XTVFSSTATUS status = XTVFS_ERROR;

	XDEBUG_DEFINE_FUNC(XtvfsTaskInit);
	XDEBUG_LOW_REPORT_0(0u, "Enter:"); 

	XDEBUG_ASSERT(TRUE == XTVFS_TASK_isDataSizeInBytesValid(sizeof(XTVFS_TASK_EVENT))); 

	status = XtvfsMessageMultiContainerInit(xmmcTimeoutFunction);
	XERR_GO_P(XTVFS_SUCCEED,status); 
	
	stat = XtvfsTask_ChangeState(XTVFS_TASK_EVENT_INIT); 
	XERR_GO_P(X_OK,stat); 

	stat = X_OK ; 
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u, "Exit: 0x%x", stat); 
}

static XSTATUS XtvfsTask_ChangeState(XTVFS_TASK_EVENT xtvfs_task_current_event) {
	XSTATUS stat = X_ERROR; 
	XDEBUG_DEFINE_FUNC(XTVFS_Task_ChangeState);
	OS_CLAIM_FSCRITICAL()
	switch (s_xtvfs_task_current_state) {
		case XTVFS_TASK_STATE_UNINITIALIZED:
			switch (xtvfs_task_current_event) {
				case XTVFS_TASK_EVENT_INIT:
					OS_RELEASE_FSCRITICAL()
					stat = X_NDS_OS_CreateProcess("XTVFS", XtvfsTaskMain, DelTaskGetPriority(),
						STACK_SIZE, 0, 0, &s_task_handle);
					OS_CLAIM_FSCRITICAL()
					XERR_GO_P(X_OK,stat); 
					s_xtvfs_task_current_state = XTVFS_TASK_STATE_ACTIVE; 
					break ; 
				case XTVFS_TASK_EVENT_TERM:
					XDEBUG_ASSERT_ZERO("Illegal state transition") ; 
					break;
				case XTVFS_TASK_EVENT_SUSPEND:
					XDEBUG_ASSERT_ZERO("Illegal state transition") ; 
					break;
				default:
					XDEBUG_ASSERT_ZERO("Illegal state transition") ; 
					break ; 
			}
			break;
		case XTVFS_TASK_STATE_ACTIVE:
			switch (xtvfs_task_current_event) {
				case XTVFS_TASK_EVENT_INIT:
					XDEBUG_ASSERT_ZERO("Illegal state transition") ; 
					break ; 
				case XTVFS_TASK_EVENT_TERM:
					s_xtvfs_task_current_state = XTVFS_TASK_STATE_UNINITIALIZED; 
					break;
				case XTVFS_TASK_EVENT_SUSPEND:
					s_xtvfs_task_current_state = XTVFS_TASK_STATE_INACTIVE; 
					break;
				default:
					XDEBUG_ASSERT_ZERO("Illegal state transition") ; 
					break ; 
			}
			break;
		case XTVFS_TASK_STATE_INACTIVE:
			switch (xtvfs_task_current_event) {
				case XTVFS_TASK_EVENT_INIT:
					s_xtvfs_task_current_state = XTVFS_TASK_STATE_ACTIVE; 
					break ; 
				case XTVFS_TASK_EVENT_TERM:
					s_xtvfs_task_current_state = XTVFS_TASK_STATE_UNINITIALIZED; 
					break;
				case XTVFS_TASK_EVENT_SUSPEND:
					XDEBUG_ASSERT_ZERO("Illegal state transition") ; 
					break;
				default:
					XDEBUG_ASSERT_ZERO("Illegal state transition") ; 
					break ; 
			}
			break; 
		default:
			XDEBUG_ASSERT_ZERO("Illegal state") ; 
			break ; 
	}
	stat = X_OK; 
XDEBUG_EXIT_POINT
	OS_RELEASE_FSCRITICAL()
	return stat ; 
}

/*===========================================================================*/
void XtvfsTaskMain (void *v)
/*!<
  \Description: Deletion task main function.
\Parameters:  
\- v			in , main task function information. Currently has no use.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS 			status = XTVFS_ERROR;
	XTVFS_TASK_MESSAGE		message;
	int						containerID = 0;
	static unsigned long	s_LastDelRefTime = 0, passedTime = 0;
	int						num_of_handled_msgs = 1;	/*   This is used for the "wait" of the container. 
														First it's 1 and then it's the number of messages  
														that been handled from the last "wait" */

	XDEBUG_DEFINE_FUNC(XtvfsTaskMain); 

	ARGSUSED_PVOID((PFVOID)v);
	XDEBUG_LOW_REPORT_0(0u,"Xtvfs Task running"); 
	/* Wait until a the message queue is ready */
	while (XTVFS_TASK_STATE_ACTIVE != s_xtvfs_task_current_state) {
		XDEBUG_CAUTION_0(0u, "task is running but CreateProcess did not return");
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
	}

	/* Queue is working. Now wait until a message will be received, and than go to process it */
		/* Get a message from the queues. If there isn't a message in the queues, the task will
		   be suspended until a message will received */
	while (XTVFS_TASK_STATE_UNINITIALIZED != s_xtvfs_task_current_state) {
		/* wait for message in the container .
		num_of_handled_msgs is the number of requests semaphore that needed 
		for get stuck untill new message will arrived: It's the number of handled messages
		in the previous loop, minus 1 semaphore request that been done in previous wait, plus 1 
		semaphore request for getting stuck */
		status = XtvfsMessageWait(num_of_handled_msgs);	
		XERR_GO_P(status,XTVFS_SUCCEED); 
		num_of_handled_msgs = 0;
		/* Get a reference time */
		s_LastDelRefTime = XtvCurrentTime();
		for ( containerID = 0; containerID < MAX_NUM_DISKS; containerID++){
			status = XtvfsMessageGet(containerID,&message, sizeof(XTVFS_TASK_MESSAGE));
			if(XTVFS_SUCCEED ==  status){
				XDEBUG_LOW_REPORT_1(0u,"Message received. containerID = %d", containerID);
				num_of_handled_msgs++;
				message.callBackFunc( (void*) message.data); 
				if (XTVFS_TASK_STATE_INACTIVE == s_xtvfs_task_current_state) {
					XDEBUG_CAUTION_0(0u, "A message was recieved when XTVFS task is not in an active state");
				}
			}
		}		
#ifdef __KERNEL__
		XtvfsTimeConditionedFlush();
#endif
		/* Check if enough time been past from last iteration */	
		if ( (s_LastDelRefTime != 0) &&	!timePassed (s_LastDelRefTime, DelTaskGetSleepTimeBetweenDel(),&passedTime) ) {
			/* No, so wait before start processing the message (in the next iteration).
			    Please note that we handle maximum 1 chain in 1 calback (or less then chain if it's a long chain).
			    If we handled the chain fast, less then defined "deletion task working time", we won't handle another chain untill 
			    the next loop (It's a rare case, when the chain is realy small or is the small leftover chain from previous deletion */
			X_NDS_OS_Time_Delay((((DelTaskGetSleepTimeBetweenDel()-passedTime)*X_NDS_OS_Time_Tick_Per_Sec())/1000)+1);
		}
	}
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_0(0u, "Xtvfs Task is terminating"); 
}

XSTATUS XTVFS_TASK_CallMe(XTVFS_TASK_CALLBACK_FUNC callbackFunc, void *data, unsigned long data_size, int containerID)
{
	int is_valid_state_and_size; 
	XSTATUS stat = X_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_TASK_CallMe);
	XDEBUG_LOW_REPORT_4(0u,"Enter: callBackFunc=0x%p, data=0x%p, data_size=%lu, containerID=%d", callbackFunc, data, data_size, containerID);

	OS_CLAIM_FSCRITICAL()
	is_valid_state_and_size = (XTVFS_TASK_STATE_ACTIVE == s_xtvfs_task_current_state) && (data_size <= XTVFS_TASK_MESSAGE_DATA_SIZE); 
	OS_RELEASE_FSCRITICAL()
	XERR_CHECK_RAISE(is_valid_state_and_size, stat, X_ERROR); 
	
	stat = XtvfsTask_InternalCallMe(callbackFunc,data,data_size, containerID); 
	if(GetMessageQueueOverflowIsError()){			/* to avoid noise in tests log */
		XERR_GO(X_OK == stat); 
	} else {
		XJMP_GO(X_OK == stat);
	}

	stat = X_OK; 
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u, "Exit: stat=0x%x", stat); 
	return stat ; 
}

static XSTATUS XtvfsTask_InternalCallMe(XTVFS_TASK_CALLBACK_FUNC callbackFunc, void *data, unsigned long data_size, int containerID)
{
	XSTATUS stat = X_ERROR;
	XTVFSSTATUS status = XTVFS_ERROR;
	XTVFS_TASK_MESSAGE msg ; 
	XDEBUG_DEFINE_FUNC(XtvfsTask_InternalCallMe);

	/* Prepare a message to be sent to the task, and send it */
	msg.callBackFunc = callbackFunc; 
	memcpy((void *)(msg.data), data, (size_t)data_size); 
	status = XtvfsMessageSend(containerID, &msg, sizeof(XTVFS_TASK_MESSAGE));
	if(GetMessageQueueOverflowIsError()){			/* to avoid noise in tests log */
		XERR_GO_P(status, XTVFS_SUCCEED); 
	} else {
		XJMP_GO_P(status, XTVFS_SUCCEED);
	}
	
	stat = X_OK; 
XDEBUG_EXIT_POINT
	return stat ; 

}

int XTVFS_TASK_isDataSizeInBytesValid(unsigned long data_size_in_bytes) 
{
	return (data_size_in_bytes <= XTVFS_TASK_MESSAGE_DATA_SIZE)? TRUE : FALSE; 
}


XSTATUS XTVFS_TASK_Term(void) 
{
	int i ;
	XSTATUS stat = X_ERROR ;
#ifdef __KERNEL__
	XTVFS_TASK_EVENT terminate_event;   
	unsigned long delay;
#endif
	XDEBUG_DEFINE_FUNC(XTVFS_TASK_Term); 
	XDEBUG_LOW_REPORT_0(0u,"Enter:"); 

#ifndef __KERNEL__
    /* In kernel do not change the state, since the state will be changed in the XtvfsTask_HandleTerminateMessage callback  
       to XTVFS_TASK_EVENT_TERM, and changing the state twice - to XTVFS_TASK_EVENT_SUSPEND and then to XTVFS_TASK_EVENT_TERM -
       is forbidden.
    */
	stat = XtvfsTask_ChangeState(XTVFS_TASK_EVENT_SUSPEND); 
	XERR_GO_P(X_OK,stat); 
#else	
	/* Send a message to the task, and delete the task if in kernel state
		
		The reason there is a difference between kernel behavior and non-kernel behavior,
		is that in kernel space we want to terminate the XTVFS task, and in non kernel we only want
		to suspend its activation. 

		We kill the task by 2 methods (to be sure): sending TERM message and deleting the process.
		Deleting process could hang on some platforms (STB SAMSUNG 7401, SKIT, MSCQ1078117) 
		so we wait 3 secs before calling XtvfsDeleteProcess to give the task time to finish on TERM.
	*/
	terminate_event = XTVFS_TASK_EVENT_TERM; 
	stat = XtvfsTask_InternalCallMe(XtvfsTask_HandleTerminateMessage, (void*)&terminate_event, sizeof(XTVFS_TASK_EVENT), 0);
	XERR_GO_P(X_OK,stat); 
	delay = 3 * X_NDS_OS_Time_Tick_Per_Sec();
	X_NDS_OS_Time_Delay(delay);
	XtvfsDeleteProcess(s_task_handle); 
#endif

	/* Wait for task to terminate, limit the amount of time to wait. */
	for ( i = 0 ; (i < TIME_OUT) && (XTVFS_TASK_STATE_ACTIVE == s_xtvfs_task_current_state ) ; i++ ) {
		X_NDS_OS_Time_Delay( X_NDS_OS_Time_Tick_Per_Sec() );	/* give task time to receive termination message */
	}
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u,"Exit: stat=0x%x",stat); 
	return stat; 
}


#ifdef __KERNEL__
static void XtvfsTask_HandleTerminateMessage(void* data) 
{
	XTVFS_TASK_EVENT terminate_event; 
	memcpy(&terminate_event, data, sizeof(XTVFS_TASK_EVENT));
	XtvfsTask_ChangeState(terminate_event); 
}
#endif

/*
	Change deletion task parameters to run without stopping and wait for finish.
	The waiting is limited.
*/
XTVFSSTATUS XTVFS_TASK_AccelerateDeletionTask(void)
{
	XULONG saved_del_task_cl_number, saved_del_task_work_time, saved_del_task_sleep_time;
	int	   i;
	XTVFSSTATUS stat;
	
	XDEBUG_DEFINE_FUNC(XTVFS_TASK_AccelerateDeletionTask); 

	/* save deletion task parameters */
	saved_del_task_sleep_time = DelTaskGetSleepTimeBetweenDel();
	saved_del_task_work_time = DelTaskGetWorkTime();
	saved_del_task_cl_number = DelTaskGetMinClusters();
	
	/*	change paramters to mimic foreground deletion */
	DelTaskSetSleepTimeBetweenDel(0); /* do not sleep! */
    /* do it not too big to avoid warnings in the log */
	DelTaskSetWorkTime(X_NDS_OS_Time_Tick_Per_Sec() / 10 );
	DelTaskSetMinClusters(1000);
	
	/* Wait till the Deletion task will finish processing all the delete messages.
	   In any case, we have upper limitation on the waiting loop */
	i = 0;
	while ( BackgroundFreeChainIsBuisy() && ( i< TIME_OUT )) {
		X_NDS_OS_Time_Delay( X_NDS_OS_Time_Tick_Per_Sec() );
		i++;
	}
	if(BackgroundFreeChainIsBuisy()){
		XDEBUG_WARNING_1(0u,"Timeout expired (=%d Sec), but Deletion task didn't finish!!!",TIME_OUT);
		stat = XTVFS_ERROR;
	} else {
		stat = XTVFS_SUCCEED;
	}

	/* restore deletion task params */
	DelTaskSetSleepTimeBetweenDel(saved_del_task_sleep_time);
	DelTaskSetWorkTime(saved_del_task_work_time);
	DelTaskSetMinClusters(saved_del_task_cl_number);

	return stat;
}

