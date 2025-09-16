/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: xpush sequncer

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/




#ifndef XPUSHSEQ_H
#define XPUSHSEQ_H

#define _XPUSHSEQ_MODULE	101
#define E_XPUSHSEQ_SEND_MSG_FAILED		X_ERR_CREATE(_XPUSHSEQ_MODULE,XSTATUS_SENT_MSG_FAILED,"SEQ Send message failed")
#define E_XPUSHSEQ_NO_SUCH_INDEX			X_ERR_CREATE(_XPUSHSEQ_MODULE,XSTATUS_NO_SUCH_INDEX,"SEQ no such index")
#define E_XPUSHSEQ_LIST_FULL				X_ERR_CREATE(_XPUSHSEQ_MODULE,XSTATUS_LIST_FULL,"SEQ list is full")


#define XPUSHSEQ_MSG_HANDLE info.l[0]
#define XPUSHSEQ_MSG_OTHER	info.l[1]

#define XPUSHSEQ_MSG_TYPE_INIT				E_XNOTIFY_TYPE_EXTERNAL_LAST /*init message for seq handlers*/
#define XPUSHSEQ_MSG_TYPE_TIME_ARRIVED		12 /*init message for seq handlers*/

typedef XSTATUS (*XPUSHSEQ_PVR_NOTIFY_FUNC) (XMSG *notify);

/*===========================================================================*/
PUBFUNC XSTATUS XPUSHSEQ_Init (void);
/*!<
\Description: initialize sequencer resources
  \Parameters: 
  \Returns: X_OK if function is ok, other 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XPUSHSEQ_Term (void);
/*!<
  \Description: send notifications to sequencer
  \Parameters: 
	\notify-the message notifications
  \Returns: X_OK if function is ok, other 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XPUSHSEQ_StartTask (void);
/*!<
\Description: start sequencer
  \Parameters: 
\Returns: X_OK if function is ok, other 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XPUSHSEQ_TimeArrived (void);
/*!<
\Description: notify sequencer when time exists in the system
  \Parameters: 
\Returns: X_OK if function is ok, other 
\*===========================================================================*/


/*===========================================================================*/
PKGFUNC XSTATUS XPUSHSEQ_Notify (XMSG *notify);
/*!<
\Description: send notifications to sequencer
\Parameters: 
\Returns: X_OK if function is ok, other 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XPUSHSEQ_ReceiveMsg (XMSG *msg);
/*!<
\Description: process sequencer notifications
\Parameters: 
\Returns: X_OK if function is ok, other 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPUSHSEQ_EnterMode (XSYSTEM_MODE_BITMASK mode, XSYSTEM_MODE_ACTION action, XINIT_CHANGE_MODE_CALLBACK cb_func, XULONG compTag);
/*!<
\Description: initiate or terminate push based on change in mode
\Parameters: 
\Returns: X_OK if function is ok, other 
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPUSHSEQ_StopDeviceActivity (XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, XSTOP_DEVICE_REASON reason, XINIT_STOP_DEVICE_CALLBACK cb_func, XULONG compTag);
/*!<
\Description: stop device activity
\Parameters: 
\Returns: X_OK if function is ok, other 
\*===========================================================================*/

#endif
