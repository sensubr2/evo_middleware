/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: component common definitions

  ===========================================================================
  VSS file:    $Workfile: DeviceMan_common.h $    $Revision: 3 $
  VSS last change:    $Author: Dkharito $    $Date: 1/07/04 9:57p $    $Modtime: 1/07/04 8:28p $
  
\*****************************************************************************/

#ifndef _DEVICEMAN_COMMON_H_
#define _DEVICEMAN_COMMON_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug.h"
#include "xdebug_api.h"
#include "xtvser_common.h"
#include "mil_debug_api.h"
#include "x37_xdevman.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PKGFUNC XSTATUS DEVICEMAN_ReceiveMessage( _in_ XMSG* msg);

PUBFUNC XSTATUS NotifyClientsForDiskSuspend(XDEVMAN_ACTIVITY_TYPE	activityType);

PUBFUNC XSTATUS DEVICEMAN_DiskSuspendIncrementClientNotified(void);

PUBFUNC XSTATUS DEVICEMAN_DiskSuspendDecrementClientNotified(void);

PUBFUNC XSTATUS XDEVMAN_WaitForClientsToSuspendDeviceAccess ( 
											XDEVMAN_LOGICAL_DEVICE_HANDLE ldHandle,
											XDEVMAN_ACTIVITY_TYPE	activityType);
#endif /* _DEVICEMAN_COMMON_H_ */
