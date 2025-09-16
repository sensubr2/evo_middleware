/********************************************************************
 *	(C) NDS Technologies Israel, Ltd., 2000
   P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: XTVFS Task header. The XTVFS Task is a module that represents a task,
			in which the user of the module can call functions with given parameters.

 *	All rights reserved
 *
 *	Project:		XTV
 *	Module:			XTVFS
 *
 * (C)Copyright 2000 NDS Ltd - All Rights Reserved.
 *
   Last changed by $Author: Edinur $
  $Modtime: 24/7/08 $
  $Revision: 1 $
 *******************************************************************/

#ifndef _XTVFSTASK_H_
#define _XTVFSTASK_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvtypes.h"
#include "XtvfsMessageMultiContainer.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef void (*XTVFS_TASK_CALLBACK_FUNC)(void* callBackData); 
#ifdef ENABLE_LP64_SUPPORT
#define XTVFS_TASK_MESSAGE_DATA_SIZE 48
#else
#define XTVFS_TASK_MESSAGE_DATA_SIZE 24
#endif /* ENABLE_LP64_SUPPORT */


typedef struct _XTVFS_TASK_MESSAGE {
	XTVFS_TASK_CALLBACK_FUNC callBackFunc; 
	unsigned char data[XTVFS_TASK_MESSAGE_DATA_SIZE];
} XTVFS_TASK_MESSAGE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/**
	@brief Initializes the XTVFS Task. Makes XTVFS Task active and allows calling XTVFS_TASK_CallMe
	
	\Parameters:
	xmmcTimeoutFunction - in - callback function to be called on semaphore wait timeout.
							0 means no timeout
*/
void XTVFS_TASK_Init(XmmcTimeoutFunction xmmcTimeoutFunction);

/**
	@brief checks if the data size of the data to be given to the call back Function
			is smaller or equal to the size of the XTVFS Task data buffer. 

			IN ORDER TO USE THIS MODULE PROPERLY - every component that sends a message must use the function
			XTVFS_TASK_isDataSizeInBytesValid to verify that its size is valid in its initialization method.
			This is in order to find the error in case that the data size is too big as early as possible.

	@param[in] data_size_in_bytes the size in bytes of the data to be sent in the message.

	@return TRUE if and only if the size in bytes is valid.
*/
int XTVFS_TASK_isDataSizeInBytesValid(unsigned long data_size_in_bytes);

/**
		@brief causes the given callback function to be called with data in the context of the task.
				The function will fail is the XTVFS Task is not active or if the data size is too big.
 
			IN ORDER TO USE THIS MODULE PROPERLY - every component that sends a message must use the function
			XTVFS_TASK_isDataSizeInBytesValid to verify that its size is valid in its initialization method.
			This is in order to find the error in case that the data size is too big as early as possible.

	@param[in] callbackFunc the function to call back from the task.
	@param[in] data the data that will be passed to the call back function. 
	@param[in] data_size_in_bytes the size in bytes of the data.  
	@param[in] containerID the container ID of the container that should hold this message.  

	@return X_OK if and only is successful
*/
XSTATUS XTVFS_TASK_CallMe(XTVFS_TASK_CALLBACK_FUNC callbackFunc, void *data, unsigned long data_size_in_bytes, int containerID); 

/**
	@brief Terminates the XTVFS task. Makes XTVFS Task inactive. 
			Until further initialization it will not be possible to call CallMe. 

	@return X_OK if and only is successful
*/
XSTATUS XTVFS_TASK_Term(void); 


/**
	@brief Accelerate deletion task to run untill it finish, without stopping. 
*/
XTVFSSTATUS XTVFS_TASK_AccelerateDeletionTask(void);


#endif	/* _XTVFSTASK_H_ */
