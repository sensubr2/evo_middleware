/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Common internal interfaces in the Campaign Manager component
\*****************************************************************************/

#ifndef _CAMPMAN_COMMON_H_
#define _CAMPMAN_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"

/* project include files */
#include "campman.h"
#include "atmlib_os_wl.h"
#include "atmlib_mpl_cat.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define E_CAMPMAN_MSG_CLASS_INVALID						0U
#define	E_CAMPMAN_MSG_CLASS_RUN_LEVEL					1U
#define	E_CAMPMAN_MSG_CLASS_SYNC_BOOT					2U 

#define	E_CAMPMAN_MSG_CLASS_IN_USE_UPDATE				5U	/* TBD - move into the manager */
#define	E_CAMPMAN_MSG_CLASS_ASSET_ACQUISITION_NOTIFY	6U	/* TBD - move into the manager */

#define	E_CAMPMAN_MSG_CLASS_MANAGER						7U
#define	E_CAMPMAN_MSG_CLASS_PLAYBACK_REPORT 			8U
#define E_CAMPMAN_MSG_CLASS_DISK_STATE					9U
#define	E_CAMPMAN_MSG_CLASS_TERMINATION					10U
#define	E_CAMPMAN_MSG_CLASS_IMPRESSION_UPDATE		    11U

#define CAMPMAN_CAMPAIGNS_APP_ID (0x01U)
#define CAMPMAN_CAMPAIGNS_EXT_CLASS_ID_1 (0x01U)
#define CAMPMAN_CAMPAIGNS_EXT_CLASS_ID_2 (0x02U)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief   
    @brief [in] 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_SendMessage(const ATMLIB_MSG *msg);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_RequestCurrentManifest(void);
/*===========================================================================*/

#endif /*_CAMPMAN_COMMON_H_*/

