/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: IMPEXP MONITOR definitions

  ===========================================================================
 
\*****************************************************************************/

#ifndef _IMPEXP_MONITOR_H_
#define _IMPEXP_MONITOR_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "impexp.h"
#include "x1061_monitor.h"
#include "ctm_listener.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* error codes */
#ifndef IMPEXP_MODULE
#define IMPEXP_MODULE (100)
#endif

#define IMPEXP_MONITOR_MODULE (IMPEXP_MODULE)

#define INDEX_CONVERTER_ERROR_RANGE_START (0x50)
/*IMPEXP Monitor Error codes*/
#define IMPEXP_MONITOR_ERR_INVALID_HANDLE	/*0xE450*/X_ERR_CREATE(IMPEXP_MONITOR_MODULE,0+INDEX_CONVERTER_ERROR_RANGE_START,"") /*- If the handle is not found in the monitor table. */
#define IMPEXP_MONITOR_ERR_OUT_OF_HANDLES	/*0xE451*/X_ERR_CREATE(IMPEXP_MONITOR_MODULE,1+INDEX_CONVERTER_ERROR_RANGE_START,"") /* If the monitor table is full.*/
#define IMPEXP_MONITOR_ERR_INVALID_DATA 	/*0xE452*/X_ERR_CREATE(IMPEXP_MONITOR_MODULE,2+INDEX_CONVERTER_ERROR_RANGE_START,"") /* if invalid received in monitor request */
#define IMPEXP_MONITOR_ERR_NO_PROGRESS_HANDLE /*0xE453*/X_ERR_CREATE(IMPEXP_MONITOR_MODULE+,3+INDEX_CONVERTER_ERROR_RANGE_START,"") /* if there's no monitor on this filename or no CTM handle */

#define IMPEXP_MONITOR_MAX 32 /* Corresponds to maximum number of simultaneous playback*/
#define IMPEXP_MONITOR_ILLEGAL_ENTRY  IMPEXP_MONITOR_MAX
#define IMPEXP_MONITOR_ILLEGAL_BYTE_THRESHOLD (0xFFFFFFFF)
#define IMPEXP_MONITOR_REGISTRATION_CALLBACK_ILLEGAL ((X1061_MonitorNotification_cb)0)

/*message info*/
#define IMPEXP_MSG_MONITOR_INDEX info.s[0]

/*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PUBFUNC XSTATUS IMPEXPMONITOR_Init(void);
/*
Description:
	The Init of the IMPORT MONITOR module data.

Parameters:
	
Returns:
	X_OK - If all went well.
	Other #XSTATUS value if an error occurred.
*/

PUBFUNC XSTATUS IMPEXPMONITOR_ReceiveMessage(_in_ XMSG *msg);
/*
Description:
	Receives messages from the control task dispatcher

Parameters:
	msg - The message.

Returns:
	X_OK - If all went well.
	Other #XSTATUS value if an error occurred.	
*/
PUBFUNC void IMPEXPMONITOR_DownloadStop(_in_ IMPEXP_HANDLE handle);
/*
Description:
	this function wil handle download suspend case like due to netwrok errors or manual stop.
Parameters:
	handle - impexp handle for downloading event.
Returns:	
*/

PUBFUNC XSTATUS IMPEXPMONITOR_DownloadStarted(_in_ IMPEXP_HANDLE handle);
/*
Description:
	this function will post download start message to impexp receiver function.	
Parameters:
	handle - impexp handle of downloading event.	
Returns:	
\*---------------------------------------------------------------------------*/

/*****************************************************************************/
#endif /* _IMPEXP_MONITOR_H_ */
