/*
    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef MFS_REBOOT_H_
#define MFS_REBOOT_H_


#include "xtvtypes.h"
#include "mfs_common.h"



/** @addtogroup MFS_REBOOT_INTERFACE
  * The following typedefs and definitions belong to group MFS_REBOOT
  *  @{
  */


/*===========================================================================*/
/**  @brief MFS function for recovery after reboot.
 *
 *   @return MSM_MFS_STATUS_OK if the recovery succeeded
            MSM_MFS_STATUS_ERROR otherwise
 *
 */
/*===========================================================================*/
SYSTEM_STATUS MFS_RebootRecovery (void);

/* @} */

#endif


