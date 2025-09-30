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
 \Purpose: 
\*****************************************************************************/

#ifndef _DPG_CONTEXT_H_
#define _DPG_CONTEXT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"
#include "systemlocator.h"

/* project include files */
#include "atm_common.h"
#include "dpg_api.h"
#include "campman.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef enum _DPG_CONTEXT_CAMPAIGN_LIMITATION_CHECK
{
    DPG_CAMPAIGN_LIMITATION_NONE = 0,
    DPG_CAMPAIGN_LIMITATION_MAX_HOUSEHOLD_IMPRESSIONS,
    DPG_CAMPAIGN_LIMITATION_MAX_DAILY_IMPRESSIONS,
    DPG_CAMPAIGN_LIMITATION_SPACING
} DPG_CONTEXT_CAMPAIGN_LIMITATION_CHECK;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief .
    @return none.
*/
void DPG_CONTEXT_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @return none.
*/
void DPG_CONTEXT_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] context_handle		
    @param[in] context_info		
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CONTEXT_Create(ATM_COMMON_HANDLE			*context_handle,
								 const ATM_COMMON_CONTEXT_INFO	*context_info);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] context_handle		
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CONTEXT_Destroy(ATM_COMMON_HANDLE	context_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] context_handle		
    @param[in] new_type		
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CONTEXT_ChangeType(ATM_COMMON_HANDLE			context_handle,
									 ATM_COMMON_CONTEXT_TYPE	new_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] context_handle		
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CONTEXT_BeginTransaction(ATM_COMMON_HANDLE	context_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] context_handle		
    @param[in] to_commit		
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CONTEXT_EndTransaction(ATM_COMMON_HANDLE	context_handle,
										bool				to_commit); 
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] context_handle		
    @param[in] campaign_id		
    @param[in] limitations		
    @param[out] is_allowed		
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CONTEXT_CheckLimitations(ATM_COMMON_HANDLE			context_handle,
										   uint32_t						campaign_id,
										   const CAMPMAN_CAMPAIGN_LIMITATIONS *limitations,
 										DPG_CONTEXT_CAMPAIGN_LIMITATION_CHECK	*limitation_check,
 										bool                         *is_live_session);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] context_handle		
    @param[in] campaign_id		
    @param[in] limitations		
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CONTEXT_AddLimitations(ATM_COMMON_HANDLE				context_handle,
										   uint32_t						campaign_id,
										   const CAMPMAN_CAMPAIGN_LIMITATIONS *limitations);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in]  context_handle		
    @param[out] context object
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
    SYSTEM_STATUS DPG_CONTEXT_GetContextType(ATM_COMMON_HANDLE              context_handle,
                                             ATM_COMMON_CONTEXT_TYPE        *context_type);
/*===========================================================================*/


#endif /* _DPG_CONTEXT_H_ */

