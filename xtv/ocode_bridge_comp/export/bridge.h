/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose:

  ===========================================================================
  VSS file:    $Workfile: bridge.h $    $Revision: 13 $
  VSS last change:    $Author: Dkharito $    $Date: 3/08/04 5:52p $    $Modtime: 3/08/04 4:25p $

\*****************************************************************************/


#ifndef _BRIDGE_H_
#define _BRIDGE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include "deviceman.h"


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define X37_MSG_CLASS       XTVSER_MSG_CLASS /* class of bridge messages to EPG */

typedef enum _e_app_type {
	E_APP_TYPE_UNKNOWN,
	E_APP_TYPE_EPG,
	E_APP_TYPE_INT_APP,
	E_APP_TYPE_POPUP,
	E_APP_TYPE_VOL_POPUP_EPG // Volume pop-up over the EPG
} E_APP_TYPE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_Init (void) ;
/*!<
  \Description: Initialize the bridge
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_Term (void);
/*!<
  \Description: Terminate the bridge
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/



#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/*===========================================================================*/
PUBFUNC XSTATUS BRIDGE_ReceiveMessage(_in_ XMSG *msg);
/*!<
  \Description: Receive Messages
  \Parameters:
      \- msg :
  \Returns:
\*===========================================================================*/
#endif

#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/* exported */
/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_AppInit (_in_ secure_attb *app_attrib,
								_in_ XBOOL isPopup);
/*!<
  \Description: Handles application initialization
  \Parameters:
      \- *app_attrib
	  \- MI_id
	  \- isPopup
  \Returns:
\*===========================================================================*/
#endif

#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/* exported */
/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_AppExit (_in_ secure_attb *app_attrib,
								_in_ XBOOL isPopup);
/*!<
  \Description: Handles application exit
  \Parameters:
      \- *app_attrib
	  \- MI_id
	  \- isPopup
  \Returns:
\*===========================================================================*/
#endif

#ifndef XTVSER_CONFIG_MW_MI_SLAVE
/*===========================================================================*/
PUBFUNC XSTATUS BRIDGE_XclientOpen(_in_ XCLIENT_ID client_id,
								   _in_ XCLIENT_NOTIFY_TYPE notify_type,
								   _in_ XCLIENT_notifyFUNC func);
/*!<
  \Description: Open a client session on behalf of applications that use the bridge.
  \Parameters:
      \- client_id	: IN  client id
      \- notify_type	: IN   The type of event notifications to the client.
      \- func		: IN   The client notify function, if notify_type is E_XCLIENT_NOTIFY_TYPE_FUNCTION.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
#endif

/*===========================================================================*/
PUBFUNC XSTATUS BRIDGE_DeviceManClientRegistered(_in_ DEVICEMAN_CLIENT_HANDLE device_man_client_handle);
/*!<
  \Description: Notifies the bridge about the device manager client that was registered.
  \Parameters:
      \- device_man_client_handle	: IN  device manager client handle that was registered.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS BRIDGE_DeviceManClientUnregistered(_in_ DEVICEMAN_CLIENT_HANDLE device_man_client_handle);
/*!<
  \Description: Notifies the bridge about the device manager client that was unregistered.
  \Parameters:
      \- device_man_client_handle	: IN  device manager client handle that was unregistered.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_CatalogLocked(_in_ XCATHANDLE cat_handle) ;
/*!<
  \Description: Handle EPG locking a catalog
  \Parameters:
      \- cat_handle :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_CatalogUnLocked(_in_ XCATHANDLE cat_handle);
/*!<
  \Description: Handle EPG unlocking a catalog
  \Parameters:
      \- cat_handle :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_ClientLocked(void) ;
/*!<
  \Description: Handle EPG locking the client DB
  \Parameters:
      \- none
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_ClientUnLocked(void);
/*!<
  \Description: Handle EPG unlocking the client DB
  \Parameters:
      \- none
  \Returns:
\*===========================================================================*/

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS BRIDGE_isEPGRunning (XBOOL *isEPG);
/*!<
  \Description: Check if EPG is running in the current context.
  \Parameters:
      \- isEPG : XTRUE if the EPG is currently running.
  \Returns:
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS BRIDGE_GetCurrentAppType (E_APP_TYPE *app_type);
/*!<
  \Description: Get type of currently running app.
   !!! NOTE- this function always called from the right context.
  \Parameters:
      \- app_type : Type of currently running application.
  \Returns:
\*---------------------------------------------------------------------------*/

#ifdef XTVSER_CONFIG_PLATFORM_DUAL_DECODE1
#ifdef XTVSER_CONFIG_MW_MI_SLAVE
PKGFUNC XSTATUS BRIDGE_SendMsgSlave(_in_ XMSG *msg);
#else /* XTVSER_CONFIG_MW_MI_SLAVE is not defined */
PKGFUNC XSTATUS BRIDGE_SendMsg(_in_ XMSG *msg);
#endif
#else /* if XTVSER_CONFIG_PLATFORM_DUAL_DECODE1 undefined then both are declared*/
PKGFUNC XSTATUS BRIDGE_SendMsg(_in_ XMSG *msg);
PKGFUNC XSTATUS BRIDGE_SendMsgSlave(_in_ XMSG *msg);
#endif

PKGFUNC XSTATUS BRIDGE_CheckEPGVersion(_in_ char *EPG_Bridge_Version);
/*!<
\Description: to be called by epg. will throw assert if EPG version is not compatible with xtv bridge version
\Parameters:
\- EPG_Bridge_Version: the bridge version of the calling component(EPG) 
\Returns:
\*---------------------------------------------------------------------------*/
#endif /* _BRIDGE_H_ */
