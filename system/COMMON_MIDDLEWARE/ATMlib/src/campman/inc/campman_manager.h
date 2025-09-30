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

#ifndef _LOADER_MANAGER_H_
#define _LOADER_MANAGER_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"

/* project include files */
#include "carman.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define	E_CAMPMAN_MSG_TYPE_MANAGER_INVALID			    0U
#define	E_CAMPMAN_MSG_TYPE_MANAGER_NEW_PROFILE		    1U
#define	E_CAMPMAN_MSG_TYPE_MANAGER_NEW_MANIFEST		    2U
#define	E_CAMPMAN_MSG_TYPE_MANAGER_NEXT_CAMPAIGN	    3U
#define	E_CAMPMAN_MSG_TYPE_MANAGER_RESTARTED		    4U
#define	E_CAMPMAN_MSG_TYPE_MANAGER_END_OF_MANIFEST 	    5U
#define	E_CAMPMAN_MSG_TYPE_MANAGER_COMPLETE			    6U
#define	E_CAMPMAN_MSG_TYPE_MANAGER_MANIFEST_ERROR	    7U
#define	E_CAMPMAN_MSG_TYPE_MANAGER_RESET_DAILY_CAP	    8U
#define E_CAMPMAN_MSG_TYPE_MANAGER_DAILY_CAP_TIMEOUT    9U
#define E_CAMPMAN_MSG_TYPE_MANAGER_NEW_PROMO_MODULE     10U
#define	E_CAMPMAN_MSG_TYPE_MANAGER_END_OF_CMP_MODULE    11U
#define	E_CAMPMAN_MSG_TYPE_MANAGER_ABORT_CURRENT_MANIFEST_PROCESSING    12U



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief 
    @return None
*/
void CAMPMAN_MANAGER_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @return None
*/
void CAMPMAN_MANAGER_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Change the campman manager Enable/Disable state.
    @param[in] is_enabled		Ture to set the campman manager to enable, and false for disable
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_MANAGER_ChangeEnableState(bool is_enabled);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Send Message to the MANAGER with out data (only type).
    @param[in] msg_type		The Message type 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
	@note If data is necessary use CAMPMAN_SendMessage
*/
SYSTEM_STATUS CAMPMAN_MANAGER_SendMessage(uint16_t msg_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Receive Message.
    @param[in] msg		The new Message 
    @return None
*/
void CAMPMAN_MANAGER_ReceiveMessage(const ATMLIB_MSG *msg);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Whether CAMPMAN module is in the middle of processing a campaign manifest
    @return 
*/
bool CAMPMAN_MANAGER_IsProcessingCampaign(void);
/*===========================================================================*/

#endif /*_LOADER_MANAGER_H_*/

