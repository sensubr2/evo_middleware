/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Internal XTVFS power control functions.

  ===========================================================================
  VSS file:    $Workfile: XtvfsPower.h $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 3/27/03 3:09p $    $Modtime: 3/11/03 6:35p $
  
\*****************************************************************************/


#ifndef _XTVFS_POWER_H_
#define _XTVFS_POWER_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
XTVFSSTATUS XtvfsPowerInit(int diskno);
/*!<
  \Description: set the callback for power change notifications.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
/*===========================================================================*/
int XtvfsPowerIsOn(int diskno);
/*!<
  \Description: 
  \Parameters:  
    \- diskno   : in: Disk number.
  \Returns: 1 if power is ON, 0 if sleep
\*===========================================================================*/

/*===========================================================================*/
/*===========================================================================*/
XTVFSSTATUS XtvfsPowerChangeFlush(int diskno);
/*!<
  \Description: Flushes all XTVFS buffers to disk (before power state change)
  \Parameters:  
    \- diskno   : in: Disk number.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*===========================================================================*/
/*===========================================================================*/
XTVFSSTATUS InitDiskPowerState(int diskno);
/*!<
  \Description: Set power state of given disk to E_XTV_POWER_STATE_ON.
                Wait predefined time to validate the status is on.
  \Parameters:  
    \- diskno   : in: Disk number.
   Returns:  XTVFS_SUCCEED if the power state iset to E_XTV_POWER_STATE_ON succeesfully,XTVFS_E_POWER otherwise.
\*===========================================================================*/
/*===========================================================================*/
XTVFSSTATUS Init_disk_power_state(int diskno);
/*!<
  \Description: Initialize disk power
  \Parameters:  
    \- diskno   : in: Disk number.
   Returns:  XTVFS_SUCCEED or the relevant error otherwise.
\*===========================================================================*/

void init_disk_power_manager_data(int diskno);

#endif  /* _XTVFS_POWER_H_ */
