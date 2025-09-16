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


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* XDEBUG group id - for filtering of debug output for this component */
XDEBUG_DEFINE_GROUP_INFO(XDEBUG_G_XDEV, "DeviceMan");

/* XDEBUG file ids - for filtering of debug output for specific source files */
typedef enum DEVICEMAN_FILE_ID_ {
	E_XDEBUG_DEVICEMAN_DEVICEMAN_FILE_ID = 1,
    E_XDEBUG_DEVICEMAN_TASK_FILE_ID = 2,
	E_XDEBUG_XDEV_MANAGER_FILE_ID = 3,
	E_XDEBUG_XDEVMAN_TASK_FILE_ID = 4,
	E_XDEBUG_XDEV_DISCOVERY_FILE_ID = 5,
	E_XDEBUG_XDEV_FACTORY_FILE_ID = 6,
	E_XDEBUG_XDEV_PHYSICAL_DEVICE_FILE_ID = 7,
	E_XDEBUG_XDEV_LOGICAL_DEVICE_FILE_ID = 8,
	E_XDEBUG_XDEV_PD_HARD_DISK_FILE_ID = 9,
	E_XDEBUG_XDEV_LD_EXPANSION_DISK_FILE_ID = 10,

	E_XDEBUG_FILE_ID_LAST
} DEVICEMAN_FILE_ID;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PKGFUNC XSTATUS DEVICEMAN_ReceiveMessage( _in_ XMSG* msg);

#endif /* _DEVICEMAN_COMMON_H_ */
