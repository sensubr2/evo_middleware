/*****************************************************************************
*  Copyright (c) 2005  : NDS - News Digital Systems
*  
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*  
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*  
*  Project Name        : Dynamic 
*  Task/Module Name    : 
*  File Name           : dpe_api.h
*  Author              : Aharon mazor
*  Originated          : 2/06/2009 
*  
*  Description         : 
*  
******************************************************************************
\*****************************************************************************/
#ifndef _DPE_API_H_
#define _DPE_API_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "nds/xstd.h"
#include "system_common.h"

/* project include files */
#include "atm_common.h"
#include "atmlib_common.h"
#include "memman_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define DPE_STATUS_OK							SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPE, SEVERITY_NONE, 0)	
#define DPE_STATUS_ASYNC						SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPE, SEVERITY_NONE, 1) 
#define DPE_STATUS_TARGET_PROFILE_NOT_FOUND		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPE, SEVERITY_NONE, 2)		/**< The target profile is not in the DB (TPT) */
#define DPE_STATUS_PROFILE_NOT_AVAILABLE		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPE, SEVERITY_NONE, 3)		/**< The profile is not available */
#define DPE_STATUS_ERROR						SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPE, SEVERITY_SEVERE, 5) 
#define DPE_STATUS_PARAM_ERROR					SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPE, SEVERITY_SEVERE, 6)	/**< The parameter is not legal */

#define DPE_MAX_RULE_SIZE			256 

typedef enum _DPE_NOTIFY_EVENT_TYPE
{
	E_DPE_NOTIFY_EVENT_TYPE_PROFILE_AVAILABLE,
	E_DPE_NOTIFY_EVENT_TYPE_NEW_PROFILE,
    E_DPE_NOTIFY_EVENT_TYPE_LAST,
} DPE_NOTIFY_EVENT_TYPE;

typedef void (*DPE_NOTIFER_FUNC)(DPE_NOTIFY_EVENT_TYPE event_type);


typedef struct QUOTA_MANAGEMENT_TABLE_
{
	bool	 extendedQuotaFlag;
    uint8_t  quotaId;
    uint16_t maxAssets;
    uint16_t maxCampaigns;
    uint16_t campaignCnt;
    uint16_t assetCnt;
}QUOTA_MANAGEMENT_TABLE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Initialize and termenite the DPE module.
    @param[in] new_state		The new requested state 
    @param[in] handle			request handle
    @return DPE_STATUS_OK - for synchronous successes
		    DPE_STATUS_ASYNC - for asynchronous successes

	@note: E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN is allways synchronous
*/
SYSTEM_STATUS DPE_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE new_state, uint8_t handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Evaluate a rule that stored in a target profile and decide if the rule fulfilled or not. 
    @param[in] target_profile_id	The length of the rule statement 
    @param[out] is_fulfilled		true if the rule fulfilled
    @return DPE_STATUS_OK if ok, DPE_STATUS_ERROR otherwise
*/
SYSTEM_STATUS DPE_EvaluateTargetProfileExpression(uint16_t	target_profile_id, bool *is_fulfilled);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Register a Notify function that gets notifications from the dpe
    @param[in] notify_func	The callback function. 
							Or NULL to unregister
    @return DPE_STATUS_OK if ok, DPE_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS DPE_RegisterNotifyFunc(DPE_NOTIFER_FUNC notify_func);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Change the DPE Enable/Disable state.
    @param[in] is_enabled  True to set the DPE to enable, and false for disable
    @return DPE_STATUS_OK if OK, DPE_STATUS_ERROR otherwise
*/
SYSTEM_STATUS DPE_ChangeEnableState(bool is_enabled);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Returns whether PAM processing is enabled (set in the config file)
    @return None
*/
bool DPE_GetPamProcessEnabledState(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Returns whether CA processing is enabled (set in the config file)
    @return None
*/
bool DPE_GetCaProcessEnabledState(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Returns whether Bit Offset Field in Target Profile is supported (set in the config file)
    @return None
*/
bool DPE_GetProfileBitoffsetEnabledState(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Returns DPE memory pool handle 
    @return memory pool handle or NULL
*/
MEMMAN_API_MemoryPoolHandle *DPE_GetMemPool(void);
/*===========================================================================*/

/*===========================================================================*/
/**	@brief Register for DPE profile bit offset updates notification service 
	@param[in] expression_update_mode 		Expression value update mode enum
	@param[in] update_invalid_bit_offset 	Should invalid bit offsets (Default 0xFF) be updated
	@param[in] callback 					Callback function
	@param[in] pHandle 						ATM profile-updating client handle pointer (output)
	@param[in] pCookie 						Optional pointer to client cookie data

	@retval  #ATM_STATUS_OK					Registration is successful
*/
SYSTEM_STATUS DPE_RegisterProfileUpdateCallback( ATM_PROFILE_EXPRESSION_UPDATE_MODE	expression_update_mode,		
												 bool								update_invalid_bit_offset,
												 ATM_PROFILE_UPDATE_CALLBACK		callback,
												 ATM_PROFILE_UPDATE_HANDLE			*pHandle,
												 void								*pCookie );
/*===========================================================================*/

/*===========================================================================*/
/**	@brief Unregister from DPE profile bit offset updates notification service
	@param[in] handle 		ATM profile-updating client handle to be unregistered

	@retval  #ATM_STATUS_OK					Unregistration is successful
*/
SYSTEM_STATUS DPE_UnregisterProfileUpdateCallback(ATM_PROFILE_UPDATE_HANDLE		handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief      Get the Quota Management Table, which is delivered in the TPM.
    @param[out] ptr                  - Table pointer.
    @param[out] numQuotaTableEntries - Number of table entries.
    @return     void
*/
void DPE_GetQuotaManagementTable(QUOTA_MANAGEMENT_TABLE **ptr, uint8_t *numQuotaTableEntries);
/*===========================================================================*/


#ifdef __cplusplus
}
#endif
#endif /* _DPE_API_H_ */

