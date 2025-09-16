/*
 * XtvfsMessageMultiContainer.h
 *
 *  Created on: Sep 10, 2012
 *      Author: szak
 */

#ifndef _XTVFS_MESSAGE_MULTI_CONTAINER_H_
#define _XTVFS_MESSAGE_MULTI_CONTAINER_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvfs_config.h"
#include "xtvfsconf.h"
/* 
	callback function to be called on semaphore wait timeout. 
	Does its work, if it is necessary and returns time to next call
*/
typedef unsigned long (*XmmcTimeoutFunction)(void);	
#include "xtvfstask.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifndef XTVFS_CONTAINER_SIZE
#define XTVFS_CONTAINER_SIZE 204 
#endif
	

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XTVFSSTATUS XtvfsMessageMultiContainerInit(XmmcTimeoutFunction xmmcTimeoutFunction);
/*!<
  \Description: Initialize the multi container
   \Parameters:
   xmmcTimeoutFunction - in - callback function to be called on semaphore wait timeout.
						   0 means no timeout
   \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
XTVFSSTATUS XtvfsMessageSend(int containerId, void* message, int messageSize);
/*!<
  \Description: Send Message to container
  \Parameters:
    \- containerId : in : the message container id
    \- message  : in : message to send
    \- messageSize : in : size of message
   \Returns: XTVFS_SUCCEED if ok, other if error
    **** NOTE :
   \ counting semaphore is being used.
\*===========================================================================*/

XTVFSSTATUS XtvfsMessageGet(int containerId, void* message, int messageSize);
/*!<
  \Description: get Message from container with given id without wait.
  \Parameters:
	\containerId : in : the id of container, where we want to get message, . 						
    \- message  : out : buffer for message
    \- messageSize : in : size of buffer
   \Returns: 
	XTVFS_SUCCEED if got message, 
	XTVFS_W_NO_OP if ther is no message with the requested id
	other if error
   **** NOTE :
   \ counting semaphore is being used.
   
\*===========================================================================*/

/*===========================================================================*/
XTVFSSTATUS XtvfsMessageWait(int count);
/*!<
  \Description: Wait for "count" messages.
  \Returns: XTVFS_SUCCEED if there is a message to get, other if error
     **** NOTE :
   \ 1. counting semaphore is being used.
   \ 2. XtvfsMessageWait is not depend on XtvfsMessageGet call. You can wait on count of messages which was sent by XtvfsMessageSend,
   	independently on count of messages which was read by XtvfsMessageGet.
	XtvfsMessageGet behavior DOES depend on  XtvfsMessageWait call history. 
	After waiting for count messages with XtvfsMessageWait you can be sure that you can get count messages using  XtvfsMessageGet
\*===========================================================================*/


void SetMessageQueueOverflowIsError(int stackOverflowIsError);
int GetMessageQueueOverflowIsError(void);


#endif // _XTVFS_MESSAGE_MULTI_CONTAINER_H_

