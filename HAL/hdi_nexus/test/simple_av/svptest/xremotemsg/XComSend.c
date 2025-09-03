/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: XComSend.c $
 * $brcm_Revision: M3_NDS_HDI4/3 $
 * $brcm_Date: 6/16/09 9:11a $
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
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/xremotemsg/XComSend.c $
 * 
 * M3_NDS_HDI4/3   6/16/09 9:11a agadre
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
#define FILE_NAME	   		"$Workfile: XComSend.c $"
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
static XULONG		XComSendHandle;
static XULONG		OneSec;
static XUCHAR		XComSendMsgQueue[XCOM_MSG_QUEUE_SIZE][XCOM_MAX_MSG_SIZE];
static XULONG		XComSendPushIdx;
static XULONG		XComSendPullIdx;
static XBOOL		XComSendOverload;
static XULONG		XComSendMaxMsgSize;
static XBOOL   		XComSendInitialized;

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
static XSTATUS XComSendTask		( void );

static XSTATUS XComSendPushMsg	( XUCHAR *msg );

static XSTATUS XComSendPullMsg	( XUCHAR *msg );


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XCOM_SEND_Init(XULONG msgSize)
{
	int prtStat;

    XCOMDBG(("XCOM_SEND_Init(msgSize=%d).", msgSize));
	if (XComSendInitialized)
	{
        XCOMDBG(("HARM_SEND_Init: Already initialized!!!\n\r"));
		return X_ERROR;
	}

	OneSec = X_NDS_OS_Time_Tick_Per_Sec();
    XCOMDBG(("HARM_SEND_Init: Creating \"XComSend\" Process."));

	XComSendMaxMsgSize 	= msgSize;

	/* Create the send process */
	prtStat = X_NDS_OS_CreateProcess("XComSend",
                                    (X_NDS_OS_MAIN_FUNCTION*)XComSendTask,
									 eTaskPriorityBand_Normal/*XTVHARMONIZER_PRIORITY_1*/,
									XCOM_TASK_STACK_SIZE,
									XCOM_TASK_QUEUE_SIZE,
									sizeof(unsigned long),
									&XComSendHandle);
	if(prtStat != X_NDS_OS_STATUS_OK)
	{
        XCOMDBG(("HARM_SEND_Init: Creation of ""XComSend"" Process failed!!!\n\r"));
		return X_ERROR;
	}

	XComSendInitialized = XTRUE;

	return X_OK;
}

/*===========================================================================*/
XSTATUS XCOM_SEND_Message( XUCHAR *msg )
{
	XSTATUS 	status;
    XULONG      internalMsg = 0;
	int 		prtStat;

	/* First thing is to push the message to the send queue */

	status = XComSendPushMsg( msg );
	if(status != X_OK)
	{
        XCOMDBG(("HARM_SEND_Message: XComSendPushMsg failed!  status[%d]", status));
		return X_ERROR;
	}

	/* no we notify the send module we have a message to be sent */

	prtStat = X_NDS_OS_Send_Message (XComSendHandle, internalMsg);

	if(prtStat != X_NDS_OS_STATUS_OK)
	{
        XCOMDBG(("HARM_SEND_Message: X_NDS_OS_Send_Message failed!!!\n\r"));
		return X_ERROR;
	}

	return X_OK;
}

/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
static XSTATUS XComSendTask(void)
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
	XUCHAR		comMsg[XCOM_MAX_MSG_SIZE];

	XCOM_WaitFireUp();
    XCOMDBG(("XComSendTask() - Fired Up."));

	while(1)
	{
		/* Each receive iteration starts from receivng an internal message saying we have data to be sent */

		prtStat = X_NDS_OS_Get_Message( XComSendHandle, &internalMsg );
		if(prtStat != X_NDS_OS_STATUS_OK)
		{
            XCOMDBG(("XComSendTask: X_NDS_OS_Get_Message failed!  status[%d]", prtStat));
			continue;
		}

		/* so, we pull a message from the send queue */

		status = XComSendPullMsg( comMsg );

		if(status != X_OK)
		{
            XCOMDBG(("XComSendTask: XComSendPullMsg failed!  status[%d]", status));
			return X_ERROR;
		}

		/* and send it */

		status = NDSCOM_SendMsg( comMsg );

		if(status != X_OK)
		{
            XCOMDBG(("XComSendTask: NDSCOM_SendMsg failed!  status[%d]", status));
			return X_ERROR;
		}
	}
}

/*---------------------------------------------------------------------------*/
static XSTATUS XComSendPushMsg( XUCHAR *msg )
/*!<
  \Description: Push a message in the communication SEND module queue
  \Parameters:
		msg - pointer to the message to push.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{

	while((XComSendPushIdx == XComSendPullIdx) && XComSendOverload)
	{
		X_NDS_OS_Time_Delay (3 * OneSec);
	}


	memcpy( (void*)&XComSendMsgQueue[XComSendPushIdx], (void*)msg, (int)XComSendMaxMsgSize );
	XComSendPushIdx++;
	XComSendPushIdx 	= XComSendPushIdx & (XCOM_MSG_QUEUE_SIZE - 1);
	XComSendOverload	= XTRUE;

	return X_OK;
}


/*---------------------------------------------------------------------------*/
static XSTATUS XComSendPullMsg( XUCHAR *msg )
/*!<
  \Description: Pull a message from the communication SEND module queue
  \Parameters:
		msg - pointer to the message pulled.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{

	while((XComSendPushIdx == XComSendPullIdx) && (!XComSendOverload))
	{
		X_NDS_OS_Time_Delay (3 * OneSec);
	}

	memcpy( (void*)msg, (void*)&XComSendMsgQueue[XComSendPullIdx], (int)XComSendMaxMsgSize );
	XComSendPullIdx++;
	XComSendPullIdx = XComSendPullIdx & (XCOM_MSG_QUEUE_SIZE - 1);
	XComSendOverload = XFALSE;

	return X_OK;
}

/*===========================================================================*/
void XCOM_SEND_PrintVer()
{
    XCOMDBG(("%s", HelloString));
}

