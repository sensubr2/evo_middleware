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

#ifndef _DPG_CLASH_GROUPS_H_
#define _DPG_CLASH_GROUPS_H_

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

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief .
    @return none.
*/
void DPG_CLASH_GROUPS_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @return none.
*/
void DPG_CLASH_GROUPS_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[out] clash_groups_handle		
    @param[in] context_handle			The context that the groups related to		
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CLASH_GROUPS_CreateGroups(ATM_COMMON_HANDLE	*clash_groups_handle,
											ATM_COMMON_HANDLE	context_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] clash_groups_handle		
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CLASH_GROUPS_DestroyGroups(ATM_COMMON_HANDLE	clash_groups_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] clash_groups_handle		
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CLASH_GROUPS_BeginTransaction(ATM_COMMON_HANDLE	clash_groups_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] clash_groups_handle		
    @param[in] to_commit		
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CLASH_GROUPS_EndTransaction(ATM_COMMON_HANDLE	clash_groups_handle,
											  bool				to_commit); 
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] clash_groups_handle		
    @param[in] break_id		
    @param[in] descriptor_length		
    @param[in] clash_descriptor		
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CLASH_GROUPS_AddClashDescriptor(ATM_COMMON_HANDLE	clash_groups_handle,
												  uint16_t			break_id,
												  uint16_t			descriptor_length,
												  const uint8_t			*clash_descriptor);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] clash_groups_handle		
    @param[in] break_id		
    @param[in] descriptor_length		
    @param[in] clash_descriptor		
    @param[out] is_clashed		
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CLASH_GROUPS_TestClashDescriptor(ATM_COMMON_HANDLE	clash_groups_handle,
												   uint16_t				break_id,
												   uint16_t				descriptor_length,
												   const uint8_t				*clash_descriptor,
												   bool					*is_clashed);
/*===========================================================================*/

#endif /* _DPG_CLASH_GROUPS_H_ */

