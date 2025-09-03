/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: XComRcv.c $
 * $brcm_Revision: M3_NDS_HDI4/3 $
 * $brcm_Date: 6/16/09 9:09a $
 *
 * Module Description: This file was obtained from NDS.
 * 
 * Copyright (C) 2003  : NDS Ltd.
 *
 * P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 * The copyright of this document is vested in NDS Ltd. without whose prior
 * written permission its contents must not be published,adapted
 * or reproduced in any form or disclosed or issued to any third party.
 *
 * ===========================================================================
 * 	This file is the communication module implementation.
 *
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/xremotemsg/XComRcv.c $
 * 
 * M3_NDS_HDI4/3   6/16/09 9:09a agadre
 * CSP237016: Update the NDS server side components to the latest version
 * M.
 *
 *
 ***************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "XtvTypes.h"
#include "xporting.h"
#include "XCom.h"
#include "XComSend.h"
#include "XComRcv.h"
#include "NDSComGlue.h"
#include "Priorities.h"
#include <time.h>

#include "bcmtaskpriority.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: XComRcv.c $"
#define FILE_REVISION  		"$Revision: 3 $"
#define FILE_DATE			"$Date: 9/20/04 12:02p $"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;
*/

/*****************************************************************************\
  \Global Variables
\*****************************************************************************/
static XULONG		XComReceiveHandle;
static XULONG		OneSec;
static XUCHAR		XComReceiveMsgQueue[XCOM_MSG_QUEUE_SIZE][XCOM_MAX_MSG_SIZE];
static XULONG		XComReceivePushIdx;
static XULONG		XComReceivePullIdx;
static XBOOL		XComReceiveOverload;
static XULONG		XComReceiveMaxMsgSize;
static XBOOL   		XComReceiveInitialized;


/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
static XSTATUS XComReceiveTask		( void );

static XSTATUS XComReceivePushMsg	( XUCHAR *msg );

static XSTATUS XComReceivePullMsg	( XUCHAR *msg );


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XCOM_RCV_Init(XULONG msgSize)
{
	int prtStat;

    XCOMDBG(("XCOM_RCV_Init(msgSize=%d).", msgSize));
	if (XComReceiveInitialized)
	{
        XCOMDBG(("HARM_RCV_Init: Already initialized!!!\n\r"));
		return X_ERROR;
	}

	OneSec = X_NDS_OS_Time_Tick_Per_Sec();
    XCOMDBG(("HARM_RCV_Init: Creating \"XComReceive\" Process."));

	XComReceiveMaxMsgSize 	= msgSize;

	/* Create the receive process */
	prtStat = X_NDS_OS_CreateProcess("XComReceive",
                                    (X_NDS_OS_MAIN_FUNCTION*)XComReceiveTask,
									 eTaskPriorityBand_Normal/*XTVHARMONIZER_PRIORITY_0*/,
									XCOM_TASK_STACK_SIZE,
									XCOM_TASK_QUEUE_SIZE,
									sizeof(unsigned long),
									&XComReceiveHandle);
	if(prtStat != X_NDS_OS_STATUS_OK)
	{
        XCOMDBG(("HARM_RCV_Init: Creation of ""XComReceive"" Process failed!!!\n\r"));
		return X_ERROR;
	}

	XComReceiveInitialized = XTRUE;

	return X_OK;
}

/*===========================================================================*/
XSTATUS XCOM_RCV_Message( XUCHAR *msg )
{
	int	  		prtStat;
	XSTATUS 	status;
	XULONG		internalMsg;

	/* We wait for a message from the receive task saying a message is availible */

	prtStat = X_NDS_OS_Get_Message( XComReceiveHandle, &internalMsg );

	if(prtStat != X_NDS_OS_STATUS_OK)
	{
        XCOMDBG(("HARM_RCV_Message: X_NDS_OS_Get_Message failed!  status[%d]", prtStat));
		return X_ERROR;
	}

	/* Once we know a message is availible we pull it from the receive queue */

	status = XComReceivePullMsg( msg );

	if(status != X_OK)
	{
        XCOMDBG(("HARM_RCV_Message: XComReceivePullMsg failed!  status[%d]", status));
		return X_ERROR;
	}

	return X_OK;
}

/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
static XSTATUS XComReceiveTask(void)
/*!<
  \Description: main communication RCV module task
  \Parameters:
		None.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	int	  		prtStat;
	XULONG		internalMsg = 0;
	XSTATUS 	status;
	XUCHAR		comMsg[XCOM_MAX_MSG_SIZE];

	XCOM_WaitFireUp();
    XCOMDBG(("XComReceiveTask() - Fired Up."));

	while(1)
	{
		/* Each receive iteration starts from receivng a com message */

		status = NDSCOM_ReceiveMsg( comMsg );
		if(status != X_OK)
		{
            XCOMDBG(("XComReceiveTask: NDSCOM_ReceiveMsg failed!  status[%d]", status));
			return X_ERROR;
		}

		/* push it to the receive queue */
		status = XComReceivePushMsg( comMsg );
		if(status != X_OK)
		{
            XCOMDBG(("XComReceiveTask: XComReceivePushMsg failed!  status[%d]", status));
			return X_ERROR;
		}

		/* and notify the receive module a message is availible in the queue */
        prtStat = X_NDS_OS_Send_Message( XComReceiveHandle, internalMsg );
		if(prtStat != X_NDS_OS_STATUS_OK)
		{
            XCOMDBG(("XComReceiveTask: X_NDS_OS_Send_Message failed!  status[%d]", prtStat));
			continue;
		}
	}
}

/*---------------------------------------------------------------------------*/
static XSTATUS XComReceivePushMsg( XUCHAR *msg )
/*!<
  \Description: Push a message in the communication RCV module queue
  \Parameters:
		msg - pointer to the message to push.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	while((XComReceivePushIdx == XComReceivePullIdx) && XComReceiveOverload)
	{
		X_NDS_OS_Time_Delay (3 * OneSec);
	}

	memcpy( (void*)&XComReceiveMsgQueue[XComReceivePushIdx], (void*)msg, (int)XComReceiveMaxMsgSize );
	XComReceivePushIdx++;
	XComReceivePushIdx 	= XComReceivePushIdx & (XCOM_MSG_QUEUE_SIZE - 1);
	XComReceiveOverload	= XTRUE;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS XComReceivePullMsg( XUCHAR *msg )
/*!<
  \Description: Pull a message from the communication RCV module queue
  \Parameters:
		msg - pointer to the message pulled.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	while((XComReceivePushIdx == XComReceivePullIdx) && (!XComReceiveOverload))
	{
		X_NDS_OS_Time_Delay (3 * OneSec);
	}


	memcpy( (void*)msg, (void*)&XComReceiveMsgQueue[XComReceivePullIdx], (int)XComReceiveMaxMsgSize );
	XComReceivePullIdx++;
	XComReceivePullIdx = XComReceivePullIdx & (XCOM_MSG_QUEUE_SIZE - 1);
	XComReceiveOverload = XFALSE;

	return X_OK;
}


/*===========================================================================*/
void XCOM_RVC_PrintVer()
{
    XCOMDBG(("%s", HelloString));
}
