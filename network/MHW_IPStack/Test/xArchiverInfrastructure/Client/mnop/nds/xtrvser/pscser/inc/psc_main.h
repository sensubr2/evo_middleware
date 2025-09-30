/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: PSC_MAIN -	psc message manager
						the general psc file - actually calls catalog

  ===========================================================================
  VSS file:    $Workfile: PSC_MAIN.h $    $Revision: 19 $
  VSS last change:    $Author: Dtoubian $    $Date: 4/29/04 4:05p $    $Modtime: 4/29/04 3:40p $

\*****************************************************************************/

#ifndef PSCMAIN_MAIN_H
#define PSCMAIN_MAIN_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define _PSCMAIN_MODULE 11
#define E_PSC_SEND_MSG_FAILED		X_ERR_CREATE(_PSCMAIN_MODULE,XSTATUS_SENT_MSG_FAILED,"PSC Send message failed")

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PSCMAIN_Init (void);
/*!<
  \Description: Initilize PSC
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCMAIN_Term (void);
/*!<
  \Description: Terminate PSC
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCMAIN_Run (void);
/*!<
  \Description: Run PSC
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCMAIN_ReceiveMessage (XMSG *msg,XBOOL *b_used);
/*!<
  \Description: Receive Messages
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCMAIN_TimeArrived (void);
/*!<
  \Description: Time Arrived-system can use time

  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCMAIN_TuneInfoArrived (void);
/*!<
  \Description: Tuning info arrived-system can record,use SEMS
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCMAIN_RecordingAvailable (void);
/*!<
  \Description: recording can be started
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCMAIN_SendMessage (XMSG *msg);
/*!<
  \Description: Send PSC Internal Messages
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCMAIN_GetClient(XCLIENT_ID *client_id);   /* MULTI CLIENT */
/*!<
  \Description: Get PSC client handle.
  \Parameters:
		  IN:
		  OUT:
			\- client_id : PSC client id.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCTYPE_XtimeToTimeString (XTIME time,XSTRING str);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PSCMAIN_Display (XCATHANDLE cat_handle,
										 XBOOL is_full);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/
#endif

