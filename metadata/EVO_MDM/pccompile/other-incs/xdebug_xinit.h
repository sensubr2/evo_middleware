/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XDEBUG - DVR Lite APIs

  ===========================================================================

\*****************************************************************************/

#ifndef _XDEBUG_DVRLITE_H_
#define _XDEBUG_DVRLITE_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#include "xdevman_xtv.h"
#include "xtvser_common.h"

#ifdef __cplusplus
extern "C" {
#endif


/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice, XSTOP_DEVICE_REASON reason, XINIT_STOP_DEVICE_CALLBACK cb_func, XULONG compTag);
/*!<
  \Description: Disable use of the given handle. If no devices remain, switch to D2S
  \Parameters:
  \Returns: XSTATUS_OK always
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XDEBUG_EnterMode(XSYSTEM_MODE_BITMASK mode, XSYSTEM_MODE_ACTION	action, XINIT_CHANGE_MODE_CALLBACK cb_func, XULONG compTag);
/*!<
  \Description: Switch modes. Currently ignored, as mode switching is done automatically based on the callbacks from XDEVMAN
  \Parameters:
  \Returns: XSTATUS_OK always
\*===========================================================================*/



#ifdef __cplusplus
}
#endif

#endif /*_XDEBUG_DVRLITE_H_ */
