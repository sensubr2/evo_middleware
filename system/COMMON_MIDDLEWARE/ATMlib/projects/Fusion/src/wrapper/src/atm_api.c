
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

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "atm_api.h"
#include "atm_common.h"
#include "atmlib_api.h"
#include "atm_debug.h"

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATM_API_Init(void)
{
	SYSTEM_STATUS status;
	status = ATMLIB_API_Init();
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_Term(void)
{
    SYSTEM_STATUS status;
	status = ATMLIB_API_Term();
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_ViewingReport( ATM_COMMON_ASSET_TYPE			asset_type,
									 const ATM_COMMON_AD_INFO		*ad_info,
									 ATM_COMMON_VIEWING_EVENT_TYPE	viewing_event_type,
									 ATM_COMMON_REPORT_SESSION_TYPE		report_session_type,
									 const ATM_COMMON_AD_PLAYBACK_INFO	*playback_info)
{
	ATM_DEBUG_DEFINE_FUNC(ATM_API_ViewingReport)
    SYSTEM_STATUS status;

	/* ad_info is relevant for SA only */
	if (asset_type == ATM_COMMON_ASSET_TYPE_SA)
	{
		ATM_XERR_CHECK_RAISE(ad_info != NULL, status, ATM_STATUS_INVALID_PARAMS);
	}
	ATM_XERR_CHECK_RAISE(playback_info != NULL, status, ATM_STATUS_INVALID_PARAMS);
	status = ATMLIB_API_ViewingReport(asset_type, ad_info, viewing_event_type, report_session_type ,playback_info);

	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_SessionReport( ATM_COMMON_REPORT_SESSION_EVENT_TYPE	sessionEventType,
									 ATM_COMMON_REPORT_SESSION_TYPE			sessionType,
									 ATM_COMMON_SESSION_HANDLE				sessionHandle)
{
    SYSTEM_STATUS status;
	status = ATMLIB_API_SessionReport(sessionEventType, sessionType, sessionHandle);
	return status;
}


/*===========================================================================*/
SYSTEM_STATUS ATM_API_CreateContext(ATM_COMMON_HANDLE		*context_handle,
									const ATM_COMMON_CONTEXT_INFO	*context_info)
{
    SYSTEM_STATUS status;
	status = ATMLIB_API_CreateContext(context_handle, context_info);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_DestroyContext(ATM_COMMON_HANDLE	context_handle)
{
    SYSTEM_STATUS status;
	status = ATMLIB_API_DestroyContext(context_handle);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_ChangeContextType(ATM_COMMON_HANDLE		context_handle,
										ATM_COMMON_CONTEXT_TYPE	new_type)
{
    SYSTEM_STATUS status;
	status = ATMLIB_API_ChangeContextType(context_handle, new_type);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_CreateEvaluationCursor(ATM_COMMON_HANDLE	*cursor_handle,
											 ATM_COMMON_HANDLE	context_handle)
{
	SYSTEM_STATUS status;
	status = ATMLIB_API_CreateEvaluationCursor(cursor_handle, context_handle);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_DestroyEvaluationCursor(ATM_COMMON_HANDLE	cursor_handle)
{
	SYSTEM_STATUS status;
	status = ATMLIB_API_DestroyEvaluationCursor(cursor_handle);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_EvaluateRulesData(ATM_COMMON_HANDLE				context_handle,		
										ATM_COMMON_HANDLE				cursor_handle,
										uint8_t							*rules_payload,
										uint32_t						payload_length,
										ATM_COMMON_AD_ENTRY_DATA		*ad_array,
										uint16_t						max_array_size,
										ATM_COMMON_EVAL_RULES_CALLBACK	callback,
										ATM_COMMON_HANDLE				*playlist_handle,
										SYSTEMLOCATOR_Handle m_hSourceLocator)
{
	ATM_DEBUG_DEFINE_FUNC(ATM_API_EvaluateRulesData)
    SYSTEM_STATUS status = ATM_STATUS_OK;
	
	ATM_XERR_CHECK_RAISE(context_handle != ATM_COMMON_HANDLE_INVALID, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(cursor_handle != ATM_COMMON_HANDLE_INVALID, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(rules_payload != NULL, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(ad_array != NULL, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(callback != NULL, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(playlist_handle != NULL, status, ATM_STATUS_INVALID_PARAMS);
		
    status = ATMLIB_API_EvaluateRulesData(context_handle, cursor_handle, rules_payload, payload_length, ad_array, max_array_size, callback, playlist_handle,m_hSourceLocator);
	
	ATM_EXIT_POINT
	
	status = (SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : status;
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_AbortRulesDataEvaluation(ATM_COMMON_HANDLE playlist_handle,
											   bool * is_abort)
{
	ATM_DEBUG_DEFINE_FUNC(ATM_API_AbortRulesDataEvaluation)
	SYSTEM_STATUS status = ATM_STATUS_OK;
	
	ATM_XERR_CHECK_RAISE(is_abort != NULL, status, ATM_STATUS_INVALID_PARAMS);

	status = ATMLIB_API_AbortRulesDataEvaluation(playlist_handle, is_abort);

	ATM_EXIT_POINT

	status = (SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : status;
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_ReleaseInstance(uint32_t ad_instance_id)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;
	
	status = ATMLIB_API_ReleaseInstance(ad_instance_id);

	status = (SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : status;
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_RegisterProfileUpdateCallback( ATM_PROFILE_EXPRESSION_UPDATE_MODE	expression_update_mode,		
													 bool								update_invalid_bit_offset,
													 ATM_PROFILE_UPDATE_CALLBACK		callback,
													 ATM_PROFILE_UPDATE_HANDLE			*pHandle,
													 void								*pCookie )
{
	ATM_DEBUG_DEFINE_FUNC(ATM_API_RegisterProfileUpdateCallback)
    SYSTEM_STATUS status = ATM_STATUS_OK;
	
	ATM_XERR_CHECK_RAISE( ((expression_update_mode > ATM_PROFILE_EXPRESSION_UPDATE_MODE_NONE)&&(expression_update_mode < ATM_PROFILE_EXPRESSION_UPDATE_MODE_LAST)), status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(callback != NULL, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(pHandle != NULL, status, ATM_STATUS_INVALID_PARAMS);
		
    status = ATMLIB_API_RegisterProfileUpdateCallback(expression_update_mode, update_invalid_bit_offset, callback, pHandle, pCookie);
	
	ATM_EXIT_POINT

	return status;
														 
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_UnregisterProfileUpdateCallback(ATM_PROFILE_UPDATE_HANDLE		handle)
{
	ATM_DEBUG_DEFINE_FUNC(ATM_API_UnregisterProfileUpdateCallback)
    SYSTEM_STATUS status = ATM_STATUS_OK;
	
	ATM_XERR_CHECK_RAISE( handle != ATM_COMMON_HANDLE_INVALID, status, ATM_STATUS_INVALID_PARAMS);
		
    status = ATMLIB_API_UnregisterProfileUpdateCallback(handle);
	
	ATM_EXIT_POINT

	return status;
														 
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_GetPromoData( uint32_t    campaign_id,                                   
                                    uint8_t     *promo_data,
                                    uint32_t    *promo_data_length)
{
	ATM_DEBUG_DEFINE_FUNC(ATM_API_GetPromoData)
    SYSTEM_STATUS status = ATM_STATUS_OK;

    ATM_XERR_CHECK_RAISE( campaign_id != 0, status, ATM_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE( promo_data != NULL, status, ATM_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE( promo_data_length != NULL, status, ATM_STATUS_INVALID_PARAMS);

    status = ATMLIB_API_GetPromoData(campaign_id, promo_data,promo_data_length);

    ATM_EXIT_POINT

    return status;
    
}


