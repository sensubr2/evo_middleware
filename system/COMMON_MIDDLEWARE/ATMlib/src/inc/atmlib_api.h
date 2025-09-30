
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
 \Purpose: For interaction between ATMLIB and componets above it (e.g. ATM)
\*****************************************************************************/

#ifndef _ATMLIB_API_H_
#define _ATMLIB_API_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"
#include "memman_api.h"

/* project include files */
#include "atm_common.h"
#include "atm_internal.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/**  @brief Run level request for ATMLIB
  *
  *  @param[in] run_level_request 		run level request
  *  @param[in] AtmCompletionCallback	 Callback function to be called when run level completed
  *  @param[in] comp_handle			Handle of this component
  *  
  *  @return #STATUS_OK if completed successfully, 
  *  @see	CARMAN_Unregister
*/
SYSTEM_STATUS ATMLIB_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE run_level_request, 
									 ATM_COMPLETION_CALLBACK		completion_callback, 
									 uint8_t comp_handle);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief End of termination - release resources
  *
  *  @return #STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS ATMLIB_CompleteTermination(void);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Returns handle for ATMLIB memory pool
  *  @return #STATUS_OK if completed successfully, 
*/
MEMMAN_API_MemoryPoolHandle *ATMLIB_GetMemPool(void);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Initialize ATMLIB api
  *
  *  @return #STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS ATMLIB_API_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/**  @brief Terminate ATMLIB api
  *
  *  @return #STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS ATMLIB_API_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/**	@brief Send Viewing Report to UAM (and prevent impression for viewing less than 1 second of SA)
	@param[in] asset_type				Either Main or SA
	@param[in] ad_info					The identifier of the SA
	@param[in] viewing_event_type		the event type (start play, stop play, speed change)
	@param[in] report_session_type		live or playback
	@param[in] playback_info			Always sent(should never be NULL), 
										contains reported event time (seconds and milliseconds)
										and speed and position in milliseconds within SA (for playback only)

	@retval  #ATM_STATUS_OK				ATM API has successfully been terminated
	@retval  #ATM_STATUS_NOT_SUPPORTED	ATM API is not supported for this project\configuration
	@retval  #ATM_STATUS_ERROR       	ATM cannot terminate, general error
*/
SYSTEM_STATUS ATMLIB_API_ViewingReport(ATM_COMMON_ASSET_TYPE				asset_type,
										const ATM_COMMON_AD_INFO			*ad_info,
										ATM_COMMON_VIEWING_EVENT_TYPE		viewing_event_type,
										ATM_COMMON_REPORT_SESSION_TYPE		report_session_type,
										const ATM_COMMON_AD_PLAYBACK_INFO	*playback_info);
/*===========================================================================*/

/*===========================================================================*/
/**	@brief Send Session Start/Stop Reports to UAM 
 * @param[in] sessionEventType	Session's Event Type (Start/Stop)
 * @param[in] sessionType	Session's Type (Live/Playback)
 * @param[in] sessionHandle ASM session handle 
 
	@retval  #ATM_STATUS_OK				ATM API has successfully been terminated
	@retval  #ATM_STATUS_NOT_SUPPORTED	ATM API is not supported for this project\configuration
	@retval  #ATM_STATUS_ERROR       	ATM cannot terminate, general error
 */

SYSTEM_STATUS ATMLIB_API_SessionReport( ATM_COMMON_REPORT_SESSION_EVENT_TYPE	sessionEventType,
										ATM_COMMON_REPORT_SESSION_TYPE			sessionType,
										ATM_COMMON_SESSION_HANDLE				sessionHandle);

/*===========================================================================*/

/*===========================================================================*/
/** @brief Create a new context.
    @param[out] context_handle 			The new context handle
    @param[in] context_info 			The context info 

    @retval	#ATM_STATUS_OK				context Created successfully
    @retval	#ATM_STATUS_ERROR       	ATM cannot create context, general error
*/
SYSTEM_STATUS ATMLIB_API_CreateContext(ATM_COMMON_HANDLE		*context_handle,
									   const ATM_COMMON_CONTEXT_INFO	*context_info);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Destroy an active context.
    @param[in] context_handle 			The context handle
     
    @retval #ATM_STATUS_OK				context Created successfully
    @retval	#ATM_STATUS_ERROR       	ATM cannot create context, general error
*/
SYSTEM_STATUS ATMLIB_API_DestroyContext(ATM_COMMON_HANDLE	context_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Change an active context type
    @param[in] context_handle 			handle of the context
	@param[in] new_type 				The new context type

	@return #ATM_STATUS_OK if completed successfully, 
*/
SYSTEM_STATUS ATMLIB_API_ChangeContextType(ATM_COMMON_HANDLE		context_handle,
										   ATM_COMMON_CONTEXT_TYPE	new_type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Create a new evaluation cursor.
    @param[out] cursor_handle 			The new evaluation cursor handle
    @param[in] context_handle			The context handle 

    @retval	#ATM_STATUS_OK				Evaluation cursor created successfully
    @retval	#ATM_STATUS_ERROR       	ATM cannot create evaluation cursor, general error
*/
SYSTEM_STATUS ATMLIB_API_CreateEvaluationCursor(ATM_COMMON_HANDLE	*cursor_handle,
											    ATM_COMMON_HANDLE	context_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Destroy an active evaluation cursor. 
    @param[in] cursor_handle 			The evaluation cursor handle
     
    @retval #ATM_STATUS_OK				Evaluation cursor created successfully
    @retval	#ATM_STATUS_ERROR       	ATM cannot create evaluation cursor, general error
*/
SYSTEM_STATUS ATMLIB_API_DestroyEvaluationCursor(ATM_COMMON_HANDLE	cursor_handle);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief Evaluates rules data 
 * 	      The array (pAdArray) should be allocated by the client calling this function
 *
 * @param[in] context_handle			handle of the context
 * @param[in] rules_payload				pointer to payload
 * @param[in] payload_length 			length of payload
 * @param[in, out] ad_array 			pointer to array (should be allocated by client calling this API)
 * @param[in] max_array_size 			maximum length of array
 * @param[in] callback 					pointer to callback, to be called by ATM upon completion of creating playlist
 * @param[out] playlist_handle 			handle of playlist
 * @param[in] m_hSourceLocator 		source locator of the Adsmart serice
 *
 * @retval  #ATM_STATUS_OK				The function has successfully returned
 * @retval  #ATM_STATUS_NOT_SUPPORTED	ATM API is not supported for this project\configuration
 * @retval  #ATM_STATUS_INVALID_PARAMS	One or more of the function's paameters are invalid or out of range
 * @retval  #ATM_STATUS_NOT_READY		ATM API has not been initialized yet
 * @retval  #ATM_STATUS_ERROR       	general error
 *
 */
SYSTEM_STATUS ATMLIB_API_EvaluateRulesData(ATM_COMMON_HANDLE				context_handle,	
										   ATM_COMMON_HANDLE				cursor_handle,
										   uint8_t							*rules_payload,
										   uint32_t							payload_length,
										   ATM_COMMON_AD_ENTRY_DATA			*ad_array,
										   uint16_t							max_array_size,
										   ATM_COMMON_EVAL_RULES_CALLBACK	callback,
										   ATM_COMMON_HANDLE				*playlist_handle,
										   SYSTEMLOCATOR_Handle m_hSourceLocator);											 
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief  Abort evaluation of rules data. 
 *            If processing of the rules data has not begun yet, the return value is_abort = true, and the client's callback will NOT be called 
 *           (in this case, the client should release the array without waiting for the callback)
 *           If the processing has already begun, the client's callback function associated with this handle, will be called by ATM with request_state = ATM_STATUS_OPERATION_ABORTED
 *            to indicate the the operation has been aborted
 * 
 * @param[in] phPlaylist 						handle of playlist
 * @param[out] is_abort 						whether the rules data evaluation has been aborted (immediately, before processing has begun)
 *
 * @retval  #ATM_STATUS_OK					ATM API has successfully been terminated
 * @retval  #ATM_STATUS_NOT_SUPPORTED			ATM API is not supported for this project\configuration
 * @retval  #ATM_STATUS_ERROR       				ATM cannot terminate, general error
 *
*/
SYSTEM_STATUS ATMLIB_API_AbortRulesDataEvaluation(ATM_COMMON_HANDLE playlist_handle, bool * is_abort);
/*===========================================================================*/

/*===========================================================================*/
/**
 * @brief Notifies ATM that ad instance is no longer in a playlist. (ATM will decrement in_use counter of the instance)
 * 
 * @param[in] ad_instance_id 						handle of playlist
 *
 * @retval  #ATM_STATUS_OK					ATM API has successfully been terminated
 * @retval  #ATM_STATUS_NOT_SUPPORTED			ATM API is not supported for this project\configuration
 * @retval  #ATM_STATUS_ERROR       				ATM cannot terminate, general error
 *
*/
SYSTEM_STATUS ATMLIB_API_ReleaseInstance(uint32_t ad_instance_id);
/*===========================================================================*/

/*===========================================================================*/
/**	@brief Register for ATM profile updates notification service 
	@param[in] expression_update_mode 		Expression value update mode enum
	@param[in] update_invalid_bit_offset 	Should invalid bit offsets (Default 0xFF) be updated
	@param[in] callback 					Callback function
	@param[in] pHandle 						ATM profile-updating client handle pointer (output)
	@param[in] pCookie 						Optional pointer to client cookie data

	@retval  #ATM_STATUS_OK					Registration is successful
*/
SYSTEM_STATUS ATMLIB_API_RegisterProfileUpdateCallback( ATM_PROFILE_EXPRESSION_UPDATE_MODE	expression_update_mode,		
													 bool								update_invalid_bit_offset,
													 ATM_PROFILE_UPDATE_CALLBACK		callback,
													 ATM_PROFILE_UPDATE_HANDLE			*pHandle,
													 void								*pCookie );
/*===========================================================================*/

/*===========================================================================*/
/**	@brief Unregister from ATM profile updates notification service
	@param[in] handle 		ATM profile-updating client handle to be unregistered

	@retval  #ATM_STATUS_OK					Unregistration is successful
*/
SYSTEM_STATUS ATMLIB_API_UnregisterProfileUpdateCallback(ATM_PROFILE_UPDATE_HANDLE		handle);
/*===========================================================================*/

/*===========================================================================*/
/**	@brief  Get the promo data associated with a campaign
            If there isn't any promo associated with this campaign then 0 is written
            in promo_data_length.
    @param[in]      campaign_id             Campaign id for which to retrieve the promo data	
	@param[in, out] promo_data 	            Buffer allocated by the client
	@param[in, out] promo_data_length 		In: Length of buffer allocated by clien,out length written into the buffer
	@retval  #ATM_STATUS_OK					The function has successfully returned
	@retval  #ATM_STATUS_BUFFER_TOO_SMALL	Buffer allocated by the client is too small for promo data
	@retval  #ATM_STATUS_NOT_FOUND	        No promo found		
	@retval  #ATM_STATUS_ERROR       		general error
*/
SYSTEM_STATUS ATMLIB_API_GetPromoData(uint32_t    campaign_id,
                                      uint8_t    *promo_data,
                                      uint32_t   *promo_data_length);
/*===========================================================================*/

#ifdef __cplusplus
}
#endif
#endif      /* _ATMLIB_API_H_ */

