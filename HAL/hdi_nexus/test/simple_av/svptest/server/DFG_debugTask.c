/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: DFG_debugTask.c $
 * $brcm_Revision: M3_NDS_HDI4/3 $
 * $brcm_Date: 6/16/09 7:43a $
 *
 * Module Description: This file was obtained from NDS.
 *
 * Revision History:
 *
 * $brcm_Log: 
 ***************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "XtvTypes.h"
#include "xporting.h"
/*
#include "XCom.h"
#include "XComSend.h"
#include "XComRcv.h"
#include "NDSComGlue.h"
*/
#include "XDFG_Debug.h"
#include "bcmtaskpriority.h"


/*****************************************************************************
  \Definitions
\*****************************************************************************
#define FILE_NAME	   		"$Workfile: XComSend.c $"
#define FILE_REVISION  		"$Revision: 3 $"
#define FILE_DATE			"$Date: 9/20/04 12:02p $"

*****************************************************************************\
  \Constants
\*****************************************************************************
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;

*****************************************************************************\
  \Global Variables
\*****************************************************************************/
static XULONG		DFGdebugHandle;
static XULONG		OneSec;
static XUCHAR		DFGdebugMsgQueue[DFG_TASK_QUEUE_SIZE][MAX_DEBUG_LINE_SIZE];
static XULONG		DFGdebugPushIdx;
static XULONG		DFGdebugPullIdx;
static XBOOL		DFGdebugOverload;
static XULONG		DFGdebugMaxMsgSize;
static XBOOL   		DFGdebugInitialized;

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
static XSTATUS DFG_debugTask		( void );

static XSTATUS DFG_PushMsg	( XCHAR *msg );

static XSTATUS DFG_PullMsg	( XCHAR *msg );


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS DFG_debug_Init(XULONG msgSize)
{
	int prtStat;

/*    XCOMDBG(("XCOM_SEND_Init(msgSize=%d).", msgSize)); */
	if (DFGdebugInitialized)
	{
        DFGDBG(("DFG_debugTask_Init: Already initialized!!!\n\r"));
		return X_ERROR;
	}

	OneSec = X_NDS_OS_Time_Tick_Per_Sec();
    DFGDBG(("DFG_debugTask_Init: Creating \"DFG_debugTask\" Process."));

	DFGdebugMaxMsgSize 	= msgSize;

	/* Create the send process */
	prtStat = X_NDS_OS_CreateProcess("DFG_debugTask",
                                    (X_NDS_OS_MAIN_FUNCTION*)DFG_debugTask,
									eTaskPriorityBand_Normal,
									DFG_TASK_STACK_SIZE,
									DFG_TASK_QUEUE_SIZE,
									sizeof(unsigned long),
									&DFGdebugHandle);
	if(prtStat != X_NDS_OS_STATUS_OK)
	{
        DFGDBG(("DFG_debugTask_Init: Creation of ""DFG_debugTask"" Process failed!!!\n\r"));
		return X_ERROR;
	}

	DFGdebugInitialized = XTRUE;

	return X_OK;
}

/*===========================================================================*/
XSTATUS DFG_SendMessage( XCHAR *msg )
{
	XSTATUS 	status;
    XULONG      internalMsg = 0;
	int 		prtStat;

	/* First thing is to push the message to the send queue */
	if(!msg)
		return X_ERROR;

	status = DFG_PushMsg( msg );
	if(status != X_OK)
	{
        DFGDBG(("DFG_print_Message: DFG_PushMsg failed!  status[%d]", status));
		return X_ERROR;
	}

	/* now we notify the send module we have a message to be sent */

	prtStat = X_NDS_OS_Send_Message (DFGdebugHandle, internalMsg);

	if(prtStat != X_NDS_OS_STATUS_OK)
	{
        DFGDBG(("DFG_print_Message: X_NDS_OS_Send_Message failed!!!\n\r"));
		return X_ERROR;
	}

	return X_OK;
}

/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
static XSTATUS DFG_debugTask(void)
/*!<
  \Description: main communication SEND module task
  \Parameters:
		None.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	int	  		prtStat;
	XULONG		internalMsg;
	XSTATUS 	status;
	static XCHAR		dfgMsg[MAX_DEBUG_LINE_SIZE];

	status = DFG_WaitFireUp();
	if(status != X_OK)
	{
        DFGDBG(("DFG_debugTask: DFG_WaitFireUp failed!  status[%d]", status));
		return X_ERROR;
	}

    DFGDBG(("DFG_debugTask() - Fired Up."));

	while(1)
	{
		/* Each receive iteration starts from receivng an internal message saying we have data to be sent */

		prtStat = X_NDS_OS_Get_Message( DFGdebugHandle, &internalMsg );
		if(prtStat != X_NDS_OS_STATUS_OK)
		{
            DFGDBG(("DFG_debugTask: X_NDS_OS_Get_Message failed!  status[%d]", prtStat));
			continue;
		}

		/* so, we pull a message from the send queue */

		status = DFG_PullMsg( dfgMsg );
		if(status != X_OK)
		{
            DFGDBG(("DFG_debugTask: DFG_PullMsg failed!  status[%d]", status));
			return X_ERROR;
		}

		/* and send it */

		DFGCaDebugPrintLine(dfgMsg);

	}
}

/*---------------------------------------------------------------------------*/
static XSTATUS DFG_PushMsg( XCHAR *msg )
/*!<
  \Description: Push a message in the communication SEND module queue
  \Parameters:
		msg - pointer to the message to push.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{

	while((DFGdebugPushIdx == DFGdebugPullIdx) && DFGdebugOverload)
	{
		X_NDS_OS_Time_Delay (3 * OneSec);
	}


	memcpy( (void*)&DFGdebugMsgQueue[DFGdebugPushIdx], (void*)msg, (int)DFGdebugMaxMsgSize );
	DFGdebugPushIdx++;
	DFGdebugPushIdx 	= DFGdebugPushIdx & (DFG_TASK_QUEUE_SIZE - 1);
	DFGdebugOverload	= XTRUE;

	return X_OK;
}


/*---------------------------------------------------------------------------*/
static XSTATUS DFG_PullMsg( XCHAR *msg )
/*!<
  \Description: Pull a message from the communication SEND module queue
  \Parameters:
		msg - pointer to the message pulled.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{

	while((DFGdebugPushIdx == DFGdebugPullIdx) && (!DFGdebugOverload))
	{
		X_NDS_OS_Time_Delay (3 * OneSec);
	}

	memcpy( (void*)msg, (void*)&DFGdebugMsgQueue[DFGdebugPullIdx], (int)DFGdebugMaxMsgSize );
	DFGdebugPullIdx++;
	DFGdebugPullIdx = DFGdebugPullIdx & (DFG_TASK_QUEUE_SIZE - 1);
	DFGdebugOverload = XFALSE;

	return X_OK;
}


