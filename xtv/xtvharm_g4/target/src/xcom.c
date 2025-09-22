/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  	This file is the communication module implementation.

 	Created by Shlomi Rosenberg Oct 2003
  ===========================================================================
  VSS file:    $Workfile: xcom.c $    $Revision: 1 $
  VSS last change:    $Author: Ysabban $    $Date: 6/21/05 10:06a $    $Modtime: 6/14/05 10:39a $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "xtvtypes.h"
#include "xporting.h"
#include "xcom.h"
#include "xcomsend.h"
#include "xcomrcv.h"
#include "ndscomglue.h"
#include "xhdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: xcom.c $"
#define FILE_REVISION  		"$Revision: 1 $"
#define FILE_DATE			"$Date: 6/21/05 10:06a $"

#define	_GROUP_ID_           XDEBUG_G_HARM
#define	_FILE_NAME_          "xcom.c"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;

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
XSTATUS XCOM_Init(XULONG msgSize)
{
	XSTATUS status;


    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XCOM_Init(msgSize=%d).", msgSize);
	OneSec = X_NDS_OS_Time_Tick_Per_Sec();

	if (XComInitialized)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XCOM_Init: Already initialized!!!");
		return X_ERROR;
	}

     XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"%s", HelloString); 
	 XCOM_RVC_PrintVer();  
	 XCOM_SEND_PrintVer(); 

	if (msgSize > XCOM_MAX_MSG_SIZE)
	{
        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XCOM_Init: msgSize[%d] is to big. XCOM_MAX_MSG_SIZE=%d!!!", XCOM_MAX_MSG_SIZE);
		return X_ERROR;
	}

	X_NDS_OS_CreateSemaphore (&XComFireUpSem, 0);

	status = NDSCOM_Init();
	/*status = X_OK;*/
	if(status != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XCOM_Init: NDSCOM_Init failed!!!");
		return X_ERROR;
	}

	status = XCOM_SEND_Init(msgSize);
	if(status != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XCOM_Init: XCOM_SEND_Init failed!!!");
		return X_ERROR;
	}

	status = XCOM_RCV_Init(msgSize);
	if(status != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XCOM_Init: XCOM_RCV_Init failed!!!");
		return X_ERROR;
	}

/* This delay is not fully understood, and should be revisited.
*  What is for sure, is that it can't be called for uCos systems.
*/
#ifndef UCOS
    X_NDS_OS_Time_Delay (2 * OneSec);
#endif

	XComInitialized = XTRUE;
	X_NDS_OS_ReleaseSemaphore(XComFireUpSem);

	return X_OK;
}

/*===========================================================================*/
XSTATUS XCOM_Run(void)
{
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XCOM_Run().");

	return X_OK;
}

/*===========================================================================*/
XSTATUS XCOM_Send(XUCHAR *msg)
{
	XSTATUS status;

	status = XCOM_SEND_Message( msg );
	if(status != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XCOM_Send: XCOM_SEND_Message failed!!!");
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
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XCOM_Receive: XCOM_RCV_Message failed!!!");
		return X_ERROR;
	}

	return X_OK;
}

/*===========================================================================*/
XSTATUS XCOM_WaitFireUp()
{
    if(X_NDS_OS_RequestSemaphore(XComFireUpSem) != NDS_OS_STATUS_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XCOM_WaitFireUp: NDS_OS_RequestSemaphore failed!!!");
		return X_ERROR;
	}
    if(X_NDS_OS_ReleaseSemaphore(XComFireUpSem) != NDS_OS_STATUS_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_COMM, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"XCOM_WaitFireUp: NDS_OS_ReleaseSemaphore failed!!!");
		return X_ERROR;
	}
    return X_OK;
}
