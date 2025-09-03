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
  VSS file:    $Workfile: XCom.c $    $Revision: 2 $
  VSS last change:    $Author: Pyastreb $    $Date: 9/09/04 9:45a $    $Modtime: 9/09/04 9:44a $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "XtvTypes.h"
#include "porting.h"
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
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;
static const char *XComVerString	= "@(#)XCOM Module: "XCOM_REVISION" "FILE_DATE;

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
  
  XCOMDBG(("XCOM_Init(msgSize=%d).", msgSize));
  OneSec = NDS_OS_Time_Tick_Per_Sec();
  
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
  
  NDS_OS_CreateSemaphore (&XComFireUpSem, 0);
  
  status = NDSCOM_Init();
  if(status != X_OK)
  {
    XCOMDBG(("XCOM_Init: NDSCOM_Init failed %d %d!!!\n\r",status,X_OK));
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

  NDS_OS_Time_Delay (2 * OneSec);
  XComInitialized = XTRUE;
  NDS_OS_ReleaseSemaphore(XComFireUpSem);
  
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
    if(NDS_OS_RequestSemaphore(XComFireUpSem) != NDS_OS_STATUS_OK)
	{
        XCOMDBG(("XCOM_WaitFireUp: NDS_OS_RequestSemaphore failed!!!\n\r"));
		return X_ERROR;
	}
    if(NDS_OS_ReleaseSemaphore(XComFireUpSem) != NDS_OS_STATUS_OK)
	{
        XCOMDBG(("XCOM_WaitFireUp: NDS_OS_ReleaseSemaphore failed!!!\n\r"));
		return X_ERROR;
	}
    return X_OK;
}
