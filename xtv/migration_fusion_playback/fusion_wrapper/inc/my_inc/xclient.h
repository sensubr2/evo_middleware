/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

    CODE STANDARDS - for developer to do:
    1. Add "purpose" above
    2. Fill in function headers

  ===========================================================================
  VSS file:    $Workfile: xclient.h $    $Revision: 14 $
  VSS last change:    $Author: Dtoubian $    $Date: 4/29/04 4:09p $    $Modtime: 4/28/04 5:38p $

\*****************************************************************************/

#ifndef _XCLIENT_H_
#define _XCLIENT_H_



#ifdef __cplusplus
extern "C" {
#endif



/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XCLIENT_MAX_CLIENT_NUM    30
#define XCLIENT_NUM_FLAGS  3
#define XCLIENT_MIN_PRIORITY		0



#define XCLIENT_ERR_NOT_IN_DB X_ERR_CREATE(_XCLIENT_MODULE,XSTATUS_NO_MATCH,"")
#define XCLIENT_ERR_NO_DB_ENTRY X_ERR_CREATE(_XCLIENT_MODULE,XSTATUS_NO_SUCH_PROG,"")

#define XCLIENT_DB_FILE_NAME "xclient.dbf"


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Init (void);
/*!<
  \Description: Initialize client structures
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Term(void);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_StopDeviceActivity(
	_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
	_in_	XSTOP_DEVICE_REASON				reason,
	_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
	_in_	XULONG							compTag);
/*!<
  \Description: Stop activity on a specific device
  \Parameters:
      \- hDevice : The stopped device
	  \- reason	 : The reason for stopping the device
      \- cb      : A callback function to call at completetion, in case this StopDeviceActivity function is asynchronous.
	  \- tag	 : Should be sent as a parameter to the above cb. For the caller-use.
  \Returns:
      - XSTATUS_OK              Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_EnterMode(
	_in_	XSYSTEM_MODE_BITMASK	mode,
	_in_	XSYSTEM_MODE_ACTION 	action,
	_in_	XINIT_CHANGE_MODE_CALLBACK cb, 
	_in_	XULONG tag);
/*!<
  \Description: Start specific mode in XClient
  \Parameters:
      \- mode    : The required mode to start
	  \- action	 : The required action
      \- cb      : A callback function to call at completetion, in case this EnterMode function is asynchronous.
	  \- tag	 : Should be sent as a parameter to the above cb. For the caller-use.
  \Returns:
      - XSTATUS_OK              Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_NotifyEvent(
            _in_ XUSHORT event,
            _in_ XULONG  id,
            _in_ XULONG  msg_param,
            _in_ XULONG  clientId);
/*!<
  \Description: Dispatch notification to all the clients that requested it.
  \Parameters:
      \- event    :
      \- id       :
      \- msg_param:
      \- clientId :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Display(void);
/*!<
  \Description: Display client information
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_SetDefaultEventNotifyFunction(_in_ XCLIENT_NOTIFY_TYPE notify_type,
													  _in_ XCLIENT_notifyFUNC func);
/*!<
  \Description: Set the default event notify function for a notification type.
  This function will be called for clients with this notify type if the client did not set
  a different callback function for itself.
  \Parameters:
      \- notify_type	: IN   The type of event notifications
      \- func			: IN   The default notify function, for this notify_type
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_GetDefaultEventNotifyFunction(_in_ XCLIENT_NOTIFY_TYPE notify_type,
													  _out_ XCLIENT_notifyFUNC* pFunc);
/*!<
  \Description: Get the default event notify function for a notification type.
  \Parameters:
      \- notify_type	: IN   The type of event notifications
      \- pFunc			: OUT   The default notify function, for this notify_type
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

#ifdef __cplusplus
}
#endif


#endif /* #ifndef _XCLIENT_H_ */
