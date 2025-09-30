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


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define X37_MSG_CLASS       256 /* class of bridge messages to EPG */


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

/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_ReleaseLock(void);
/*!<
  \Description: release EPG locks in case it exited without unlock
  \Parameters: 
      \- void : 
  \Returns: 
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS BRIDGE_WaitOnDelete(XPROGRAM_ID del_prog_id);
/*!<
  \Description: 
  \Parameters: 
      \- del_prog_id : 
  \Returns: 
\*===========================================================================*/

#endif /* _BRIDGE_H_ */
