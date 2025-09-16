#include "xporting.h"
#include "XtvfsMessageMultiContainer.h"
#include "xtvfs_xdebug.h"
#include "xtvdisk.h"

#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/kernel.h>
#include <linux/string.h>
#include <linux/version.h>
#endif /*__KERNEL__*/

XDEBUG_DEFINE_FILE("XtvfsMessageMultiContainer.c", XFS)

#ifndef	TASK_MESSAGE_SIZE
#define TASK_MESSAGE_SIZE sizeof(XTVFS_TASK_MESSAGE)
#endif

typedef struct _STACK_ITEM {
	int size; 
	char message[TASK_MESSAGE_SIZE];
} STACK_ITEM;
	
#ifndef	STACK_ITEM_SIZE
#define STACK_ITEM_SIZE sizeof(STACK_ITEM)
#endif


static XmmcTimeoutFunction s_XmmcTimeoutFunction;

static STACK_ITEM s_stack[MAX_NUM_DISKS][XTVFS_CONTAINER_SIZE ];
static int   s_stack_current[MAX_NUM_DISKS];
static void* s_stacks_sem = NULL;	/*Semaphore for all the stacks together */
static int 	 s_bStackOverflowIsError = 1;



/**************************************************
 *    XtvfsMessageMultiContainerInit
 **************************************************
 * 
 * Initialize the all the stacks
 *
 **************************************************
 	\Parameters:
 	xmmcTimeoutFunction - in - callback function to be called on semaphore wait timeout.
 							0 means no timeout
 *  Return values:
 *  XTVFS_SUCCEED    -  if ok, 
 *  XTVFS_ERROR  - otherwise.

 */

XTVFSSTATUS XtvfsMessageMultiContainerInit (XmmcTimeoutFunction xmmcTimeoutFunction)
{
	int i;
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XtvfsMessageMultiContainerInit)		
	XDEBUG_API_0(0u,":started ");
	s_XmmcTimeoutFunction = xmmcTimeoutFunction;
	if (!s_stacks_sem) {
		/* We want to create the semaphore and reset the stacks only if XTVFS task does not run yet */
		XERR_GO(X_NDS_OS_CreateSemaphore(&s_stacks_sem, 0) == NDS_OS_STATUS_OK);
		/* create stack*/
		for(i = 0 ; i < MAX_NUM_DISKS; i++){
			s_stack_current[i] = XTVFS_CONTAINER_SIZE ;
		}
	}
	XDEBUG_API_0(0u,"Ended " );
	status = XTVFS_SUCCEED;
		
XDEBUG_EXIT_POINT 
			return status;
}




/**************************************************
 *   XtvfsMessageSend
 **************************************************
 * Sends message with Identifier
 **************************************************
 * Parameters containerId :in	-the message id. internal disc-0 , external disc-1
 *            	message :in       - message to send
 *		 	messageSize :in -	size of message
 **************************************************
 *  Return values:
 *  XTVFS_SUCCEED    - if message was successfully sent
 *  XTVFS_ERROR  - if message was not send for any reason.
 */
XTVFSSTATUS XtvfsMessageSend(int containerId, void* message, int messageSize)
{
	XTVFSSTATUS status = XTVFS_ERROR;
	int my_stack_current;
	int b_in_critical_section = 0;
	XDEBUG_DEFINE_FUNC(XtvfsMessageSend)
		
	XDEBUG_API_0(0u,"enter: ");
	XERR_GO(messageSize <= TASK_MESSAGE_SIZE);
	XERR_GO((containerId < MAX_NUM_DISKS) && (containerId >= 0));

	X_NDS_OS_Enter_Critical();
	b_in_critical_section = 1;
			/*check if the stack is full*/
	if(s_bStackOverflowIsError){		
		XERR_GO(s_stack_current[containerId] > 0);
	} else {
		XJMP_GO(s_stack_current[containerId] > 0);
	}
	s_stack_current[containerId] -= 1;
	my_stack_current = s_stack_current[containerId];
	memcpy(&(s_stack[containerId][my_stack_current].message), message,  messageSize);
	s_stack[containerId][my_stack_current].size=messageSize;
	/* use counting semaphore to enable wait for message */
	X_NDS_OS_ReleaseSemaphore(s_stacks_sem);

	status =  XTVFS_SUCCEED;

XDEBUG_EXIT_POINT 
	if(	b_in_critical_section){
		X_NDS_OS_Exit_Critical();	
	}
	XDEBUG_API_1(0u," ended, status = %d ",status);
	return status;
}


/**************************************************
 *   XtvfsMessageGet
 **************************************************
 * get Message from container with given id without wait.
 * 
 **************************************************
 * Parameters:	containerId : in 	- the id of message, we want to get. 
 *            		message :out    - pointer to memory to receive message
 *				messageSize :in	-  size of buffer
 **************************************************
 *  Return values:
 *  XTVFS_SUCCEED    - if message was received
 *  XTVFS_W_NO_OP if ther is no message with the requested id
 *  XTVFS_ERROR  -otherwise.
 */
XTVFSSTATUS XtvfsMessageGet(int containerId, void* message, int messageSize)
{
	XTVFSSTATUS status = XTVFS_ERROR;
	int my_stack_current,real_message_size;
	int b_in_critical_section=0;
	
	XDEBUG_DEFINE_FUNC(XtvfsMessageGet)
	XDEBUG_API_0(0u," Enter : ");
	if(messageSize > TASK_MESSAGE_SIZE){
	 	messageSize = TASK_MESSAGE_SIZE;
	}
	XERR_GO((containerId < MAX_NUM_DISKS) && (containerId >= 0));

	X_NDS_OS_Enter_Critical();
	b_in_critical_section = 1;
	my_stack_current = s_stack_current[containerId];
	/*read from the stack if it dosen't empty*/
	if( s_stack_current[containerId] < XTVFS_CONTAINER_SIZE ){
		/*check if the buffer large enough for the message*/
		real_message_size = s_stack[containerId][my_stack_current].size;
		XERR_GO(messageSize >= real_message_size);
		memcpy( message, &s_stack[containerId][my_stack_current].message, real_message_size);			
		s_stack_current[containerId] += 1;
		status= XTVFS_SUCCEED;		
	} else {
		status = XTVFS_W_NO_OP;
	}
		
XDEBUG_EXIT_POINT 
	if(	b_in_critical_section){
    	X_NDS_OS_Exit_Critical();
		
	}
	XDEBUG_API_1(0u," ended, status = %d ",status);
	return status;
	
}

/* 
We want deletion task periodically to call XTVFS_Flush(-1).
So we need wait on semaphore with timeout.
We don't do it in 2 cases:
1. Kernel version < 2.6.27, because there is no semaphore with timeout
2. Format - no need and no semaphore with timeout in porting layer.
*/
#ifdef __KERNEL__
#define DO_TIMEOUT (LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,27))	/* previous versions have no down_timeout */
#endif

/**************************************************
 *   XtvfsMessageWait
 **************************************************
 * Wait for a message
 * 
 **************************************************
 * Parameters:	count :in - count of messages that wait
 **************************************************
 *  Return values:
 *  XTVFS_SUCCEED    - if there are messages to get.
 *  XTVFS_ERROR  - otherwise.
 */
 
XTVFSSTATUS XtvfsMessageWait(int count)
{
	XTVFSSTATUS status = XTVFS_ERROR;
    int ret,i;
	XDEBUG_DEFINE_FUNC(XtvfsMessageWait)
	XDEBUG_API_1(0u," Enter : count=%d",count);
	for( i = 0 ; i < count ; i++){
		XDEBUG_LOW_REPORT_0(0u," wait semaphore ");
		/* use counting semaphore to enable wait for message */
#if DO_TIMEOUT
		if(s_XmmcTimeoutFunction != 0){
			unsigned long timeout;
			do{
				/* s_XmmcTimeoutFunction does its work, if it is necessary, 
				and returns time in msec to next call */
				timeout = s_XmmcTimeoutFunction() * X_NDS_OS_Time_Tick_Per_Sec() /1000;
				ret = X_NDS_OS_RequestSemaphoreWithTimeout (s_stacks_sem, timeout);
			} while (X_NDS_OS_STATUS_TIMEOUT == ret);
		} else 
#endif		
		{
				ret = X_NDS_OS_RequestSemaphore(s_stacks_sem);
		}
		XERR_GO(ret == NDS_OS_STATUS_OK);
		XDEBUG_LOW_REPORT_0(0u," got semaphore ");
	}	
	status= XTVFS_SUCCEED;
	
XDEBUG_EXIT_POINT 
	XDEBUG_API_1(0u," ended, status = %d ",status);
	return status;
}

void SetMessageQueueOverflowIsError(int stackOverflowIsError)
{
	s_bStackOverflowIsError = stackOverflowIsError;
}

int GetMessageQueueOverflowIsError(void)
{
	return s_bStackOverflowIsError;
}


