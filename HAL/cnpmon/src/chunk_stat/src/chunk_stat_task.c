/*
    Copyright (c) NDS Limited 2010
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xdebug_ng.h"
#include "xporting.h"
#include "post_process_internal.h"
#include "chunk_stat_task.h"

XDEBUG_DEFINE_FILE(__FILE__, CHUNK_STAT)

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define CHUNKSTAT_COMPONENT_NAME          "CHUNKSTAT"
#define CHUNKSTAT_TASK_PRIORITY			   X_NDS_OS_PRIORITY_85 
#define CHUNKSTAT_TASK_MSG_SIZE			   sizeof(CHUNKSTAT_MSG)
#define CHUNKSTAT_TASK_STACK_SIZE          4096 
#define CHUNKSTAT_TASK_MAX_MSGS_IN_QUEUE   10
#define CHUNKSTAT_TASK_ILLEGAL_HANDLE      (XULONG)-1


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Local Variables
\*****************************************************************************/

unsigned long taskHandle = CHUNKSTAT_TASK_ILLEGAL_HANDLE;

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/

PRVFUNC void chunkstatTaskMainFunc(void* data);
PRVFUNC char *msgTypeToChar(CHUNKSTAT_MSG_TYPE msgType);
PRVFUNC void processMsg(CHUNKSTAT_MSG msg);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

CHUNKSTAT_STATUS CHUNKSTAT_TASK_Init()
{
	XDEBUG_DEFINE_FUNC(CHUNK_STAT_TASK_Init)

	int     taskState;
    
	taskState = X_NDS_OS_CreateProcess(CHUNKSTAT_COMPONENT_NAME,
                                        chunkstatTaskMainFunc,
                                        CHUNKSTAT_TASK_PRIORITY,
                                        CHUNKSTAT_TASK_STACK_SIZE,
                                        CHUNKSTAT_TASK_MAX_MSGS_IN_QUEUE,
                                        CHUNKSTAT_TASK_MSG_SIZE,
                                        &taskHandle);

    if(taskState != X_NDS_OS_STATUS_OK)
    {
		XDEBUG_ASSERT_ZERO("Failed to create CHUNK_STAT Task!!!");
        return CHUNKSTAT_STATUS_ERROR;
    }

	XDEBUG_LOW_REPORT_1(0u ,"CHUNKSTAT task created! task_handle=0x%X ",taskHandle);
        
	return CHUNKSTAT_STATUS_OK;
}

/*===========================================================================*/
CHUNKSTAT_STATUS CHUNKSTAT_TASK_SendMesg(CHUNKSTAT_MSG msg)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_TASK_SendMesg)

	int osState = X_NDS_OS_STATUS_OK;

	if (taskHandle != CHUNKSTAT_TASK_ILLEGAL_HANDLE)
    {
        X_NDS_OS_Send_MessageEx(taskHandle, &msg, sizeof(CHUNKSTAT_MSG));

        if(osState != X_NDS_OS_STATUS_OK)
        {
            XDEBUG_ERROR_2(0u ,"X_NDS_OS_Send_MessageEx failed! task handle=0x%X ,status=%d",taskHandle,osState);
            return CHUNKSTAT_STATUS_ERROR;
        }
    }
    else
    {
        XDEBUG_ERROR_0(0u ,"Msg has not been sent.task is not initialized!");
        return CHUNKSTAT_STATUS_ERROR;
    }

    return CHUNKSTAT_STATUS_OK;

}
/*===========================================================================*/

/*****************************************************************************\
  \Local Functions bodies
\*****************************************************************************/

/******************************************************************************
 *
 * chunkstatTaskMainFunc -- task main function

 ******************************************************************************/
PRVFUNC void chunkstatTaskMainFunc(void* data)
{
    XDEBUG_DEFINE_FUNC(CHUNKSTAT_TaskMainFunc)

	int osState = X_NDS_OS_STATUS_OK;
	CHUNKSTAT_MSG msg;
    
	XDEBUG_ASSERT(taskHandle != CHUNKSTAT_TASK_ILLEGAL_HANDLE);

	XDEBUG_LOW_REPORT_1(0u ,"CHUNKSTAT task is runnning.task handle=0x%X ",taskHandle);

    while ( XTRUE )
	{
        /* Get a message from the queue */
        osState = X_NDS_OS_Get_MessageEx(taskHandle, (void *)&msg, sizeof(CHUNKSTAT_MSG));
        if(osState == X_NDS_OS_STATUS_OK)
        {
            processMsg(msg);    
        }
        else
        {
            XDEBUG_ERROR_2(0u ,"X_NDS_OS_Get_MessageEx failed! task handle=0x%X ,status=%d",taskHandle, osState);
        }
    }
        
}

/******************************************************************************
 *
 * processMsg -- process the given msg according to its type.

 ******************************************************************************/
PRVFUNC void processMsg(CHUNKSTAT_MSG msg)
{
	XDEBUG_DEFINE_FUNC(CHUNKSTAT_TaskMainFunc)

	XDEBUG_LOW_REPORT_1(0u ,"got new msg. msg type = %s",msgTypeToChar(msg.type));

	switch (msg.type)
    {
	case CHUNKSTAT_MSG_TYPE_MERGE:
		 POST_PROCESS_MergeAssets_Internal(msg.params.mergeParams.postProcessHandle,
										   msg.params.mergeParams.assetA,
										   msg.params.mergeParams.assetB);
	    break;
	case CHUNKSTAT_MSG_TYPE_PAD:
		 POST_PROCESS_PadAsset_Internal(msg.params.padParams.postProcessHandle,
										msg.params.padParams.fileNameToPad);
														   
	    break;
	default:
		XDEBUG_ASSERT_ZERO("Unsupported Msg type");
		break;
	}

}

/******************************************************************************
 *
 * msgTypeToChar -- return the string representation of the msg type

 ******************************************************************************/
PRVFUNC char *msgTypeToChar(CHUNKSTAT_MSG_TYPE msgType)
{
	switch (msgType)
    {
	case CHUNKSTAT_MSG_TYPE_MERGE:
		return "CHUNKSTAT_MSG_TYPE_MERGE";
	    
	case CHUNKSTAT_MSG_TYPE_PAD:
		return "CHUNKSTAT_MSG_TYPE_PAD";
	    
	case CHUNKSTAT_MSG_TYPE_UNDEFINED:
		return "CHUNKSTAT_MSG_TYPE_UNDEFINED";

	case CHUNKSTAT_MSG_TYPE_LAST:
		return "CHUNKSTAT_MSG_TYPE_LAST";

	default:
		return "UNKNOWN_MSG_TYPE";

	}
}

/* EOF */
