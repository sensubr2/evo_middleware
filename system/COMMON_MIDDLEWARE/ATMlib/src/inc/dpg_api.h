/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Contains API to Play List Generator component.

  ===========================================================================

\*****************************************************************************/

#ifndef _DPG_API_H_
#define _DPG_API_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "stdint.h"
#include "system_common.h"
#include "atmlib_common.h"
#include "atm_internal.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define DPG_STATUS_OK				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPG, SEVERITY_NONE, 0)	
#define DPG_STATUS_ASYNC			SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPG, SEVERITY_NONE, 1) 
#define DPG_STATUS_NOT_FOUND		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPG, SEVERITY_NONE, 2) 
#define DPG_STATUS_ABORTED			SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPG, SEVERITY_NONE, 3) 
#define DPG_STATUS_ERROR			SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPG, SEVERITY_SEVERE, 5) 
#define DPG_STATUS_NOT_READY		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPG, SEVERITY_SEVERE, 6) 
#define DPG_STATUS_NOT_SUPPORTED	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPG, SEVERITY_SEVERE, 7) 
#define DPG_STATUS_INVALID_PARAMS	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_DPG, SEVERITY_SEVERE, 8) 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Initialize and terminate the DPG module.
    @param[in] new_state		The new requested state 
    @param[in] handle			request handle
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
	@note	DPG_RunLevelRequest is always synchronous
*/
SYSTEM_STATUS DPG_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE new_state, uint8_t handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Create a new context.
    @param[out] context_handle 			The new context handle
    @param[in] context_info 			The context info 
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_CreateContext(ATM_COMMON_HANDLE		*context_handle,
								const ATM_COMMON_CONTEXT_INFO	*context_info);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Create a new context.
    @param[in] context_handle 			The new context handle
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
*/
SYSTEM_STATUS DPG_DestroyContext(ATM_COMMON_HANDLE	context_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Change an active context type
    @param[in] context_handle 			handle of the context
	@param[in] new_type 				The new context type

	@return #ATM_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS DPG_ChangeContextType(ATM_COMMON_HANDLE		context_handle,
									ATM_COMMON_CONTEXT_TYPE	new_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Create a new evaluation cursor.
    @param[out] cursor_handle 			The new evaluation cursor handle
    @param[in] context_handle			The context handle 

    @retval	#ATM_STATUS_OK				Evaluation cursor created successfully
    @retval	#ATM_STATUS_ERROR       	ATM cannot create evaluation cursor, general error
*/
SYSTEM_STATUS DPG_CreateEvaluationCursor(ATM_COMMON_HANDLE	*cursor_handle,
									     ATM_COMMON_HANDLE	context_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Destroy an active evaluation cursor. 
    @param[in] cursor_handle 			The evaluation cursor handle
     
    @retval #ATM_STATUS_OK				Evaluation cursor created successfully
    @retval	#ATM_STATUS_ERROR       	ATM cannot create evaluation cursor, general error
*/
SYSTEM_STATUS DPG_DestroyEvaluationCursor(ATM_COMMON_HANDLE	cursor_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Evaluates rules data, by parsing the payload and retrieving information from databases
    @param[in] context_handle		handle of context
    @param[in] playlist_handle		handle of playlist, identifies this request, needed for checking if request has been aborted by client
    @param[in] rules_payload		payload
    @param[in] payload_length		length of payload
    @param[out] ad_array			array to be populates by DPG
    @param[in] SourceLocator		Source locator of the Adsmart service
    @param[in,out] array_size		maximum size of array, and return the actual size of array 
	
    @return DPG_STATUS_OK on success, DPG_STATUS_ERROR other wise.
    @note	DPG_EvaluateRulesData is always synchronous
*/
SYSTEM_STATUS DPG_EvaluateRulesData(ATM_COMMON_HANDLE			context_handle,
									ATM_COMMON_HANDLE			cursor_handle,
									ATM_COMMON_HANDLE			playlist_handle,
									uint8_t						*rules_payload,
									uint32_t					payload_length,
									ATM_COMMON_AD_ENTRY_DATA	*ad_array,
									SYSTEMLOCATOR_Handle  SourceLocator,
									uint16_t					*array_size);	

/*===========================================================================*/									

/*===========================================================================*/
/** @brief Called via a callback whenever the CA Region bits data has change on
           the smart card. 
    @param[in] - None.
     
    @retval    - None.
*/

void DPG_InactivityCappingUpdateCaData(void);

/*===========================================================================*/

/*===========================================================================*/
/** @brief Used to know whether we are in the inactivity period state 
    @param[in] - None.
     
    @retval    - True if in inactivity period state.
*/

bool DPG_IsInactivityPeriodState(void);

/*===========================================================================*/


#ifdef __cplusplus
}
#endif

#endif  /* _DPG_API_H_ */
