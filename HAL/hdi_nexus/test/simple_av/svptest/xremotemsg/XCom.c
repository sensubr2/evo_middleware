/***************************************************************************
 *     Copyright (c) 2005-2009, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: XCom.c $
 * $brcm_Revision: M3_NDS_HDI4/2 $
 * $brcm_Date: 6/16/09 9:07a $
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
 * $brcm_Log: /HDI/Hdi_4/test/simple_av/svptest/xremotemsg/XCom.c $
 * 
 * M3_NDS_HDI4/2   6/16/09 9:07a agadre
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

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: XCom.c $"
#define FILE_REVISION  		"$Revision: 2 $"
#define FILE_DATE			"$Date: 9/09/04 9:45a $"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;

static const char *XComVerString	= "@(#)XCOM Module: "XCOM_REVISION" "FILE_DATE;
*/
/*****************************************************************************\
  \Global Variables
\*****************************************************************************/
static XULONG	OneSec;
static void	   	*XComFireUpSem;
static XBOOL	XComInitialized;


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
#ifdef SOCKET_GLUE_CLIENT
XSTATUS XCOM_Init(XULONG msgSize, char* server_ip)
#else
XSTATUS XCOM_Init(XULONG msgSize)
#endif
{
	XSTATUS status;

    XCOMDBG(("XCOM_Init(msgSize=%d).", msgSize));
	OneSec = X_NDS_OS_Time_Tick_Per_Sec();

	if (XComInitialized)
	{
        XCOMDBG(("XCOM_Init: Already initialized!!!\n\r"));
		return X_ERROR;
	}
    XCOMDBG(("%s", HelloString));
	XCOM_RVC_PrintVer();
	XCOM_SEND_PrintVer();

	if (msgSize > XCOM_MAX_MSG_SIZE)
	{
        XCOMDBG(("XCOM_Init: msgSize[%d] is to big. XCOM_MAX_MSG_SIZE=%d!!!\n\r", XCOM_MAX_MSG_SIZE));
		return X_ERROR;
	}

	X_NDS_OS_CreateSemaphore (&XComFireUpSem, 0);
    
#ifdef SOCKET_GLUE_CLIENT
	status = NDSCOM_Init(server_ip);
#else
	status = NDSCOM_Init();
#endif	
	if(status != X_OK)
	{
        XCOMDBG(("XCOM_Init: NDSCOM_Init failed!!!\n\r"));
		return X_ERROR;
	}

	status = XCOM_SEND_Init(msgSize);
	if(status != X_OK)
	{
        XCOMDBG(("XCOM_Init: XCOM_SEND_Init failed!!!\n\r"));
		return X_ERROR;
	}

	status = XCOM_RCV_Init(msgSize);
	if(status != X_OK)
	{
        XCOMDBG(("XCOM_Init: XCOM_RCV_Init failed!!!\n\r"));
		return X_ERROR;
	}

	X_NDS_OS_Time_Delay (2 * OneSec);
	XComInitialized = XTRUE;
	X_NDS_OS_ReleaseSemaphore(XComFireUpSem);

	return X_OK;
}

/*===========================================================================*/
XSTATUS XCOM_Run(void)
{
    XCOMDBG(("XCOM_Run()."));

	return X_OK;
}

/*===========================================================================*/
XSTATUS XCOM_Send(XUCHAR *msg)
{
	XSTATUS status;

	status = XCOM_SEND_Message( msg );
	if(status != X_OK)
	{
        XCOMDBG(("XCOM_Send: XCOM_SEND_Message failed!!!\n\r"));
		return X_ERROR;
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS XCOM_Receive(XUCHAR *msg)
{
	XSTATUS status;

	status = XCOM_RCV_Message( msg );
	if(status != X_OK)
	{
        XCOMDBG(("XCOM_Receive: XCOM_RCV_Message failed!!!\n\r"));
		return X_ERROR;
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS XCOM_WaitFireUp()
{
    if(X_NDS_OS_RequestSemaphore(XComFireUpSem) != NDS_OS_STATUS_OK)
	{
        XCOMDBG(("XCOM_WaitFireUp: NDS_OS_RequestSemaphore failed!!!\n\r"));
		return X_ERROR;
	}
    if(X_NDS_OS_ReleaseSemaphore(XComFireUpSem) != NDS_OS_STATUS_OK)
	{
        XCOMDBG(("XCOM_WaitFireUp: NDS_OS_ReleaseSemaphore failed!!!\n\r"));
		return X_ERROR;
	}
    return X_OK;
}
