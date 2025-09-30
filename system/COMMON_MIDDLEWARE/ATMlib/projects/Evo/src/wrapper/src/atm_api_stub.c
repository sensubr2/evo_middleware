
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
 \Purpose: If either(Dynaminc) or (TMS && PROFILE_BASED_ADDRESSING) profiles 
  are not defined then take ATM API stub only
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
	return ATM_STATUS_NOT_SUPPORTED;														 
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_Term(void)
{
	return ATM_STATUS_NOT_SUPPORTED;														 
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_ViewingReport( ATM_COMMON_ASSET_TYPE			asset_type,
									 const ATM_COMMON_AD_INFO		*ad_info,
									 ATM_COMMON_VIEWING_EVENT_TYPE	viewing_event_type,
									 ATM_COMMON_REPORT_SESSION_TYPE		report_session_type,
									 const ATM_COMMON_AD_PLAYBACK_INFO	*playback_info)
{
	return ATM_STATUS_NOT_SUPPORTED;														 
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_SessionReport( ATM_COMMON_REPORT_SESSION_EVENT_TYPE	sessionEventType,
									 ATM_COMMON_REPORT_SESSION_TYPE			sessionType,
									 ATM_COMMON_SESSION_HANDLE				sessionHandle)
{
	return ATM_STATUS_NOT_SUPPORTED;														 
}


/*===========================================================================*/
SYSTEM_STATUS ATM_API_CreateContext(ATM_COMMON_HANDLE		*context_handle,
									const ATM_COMMON_CONTEXT_INFO	*context_info)
{
	return ATM_STATUS_NOT_SUPPORTED;														 
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_DestroyContext(ATM_COMMON_HANDLE	context_handle)
{
	return ATM_STATUS_NOT_SUPPORTED;														 
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_ChangeContextType(ATM_COMMON_HANDLE		context_handle,
										ATM_COMMON_CONTEXT_TYPE	new_type)
{
	return ATM_STATUS_NOT_SUPPORTED;														 
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_CreateEvaluationCursor(ATM_COMMON_HANDLE	*cursor_handle,
											 ATM_COMMON_HANDLE	context_handle)
{
	return ATM_STATUS_NOT_SUPPORTED;														 
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_DestroyEvaluationCursor(ATM_COMMON_HANDLE	cursor_handle)
{
	return ATM_STATUS_NOT_SUPPORTED;														 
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
	return ATM_STATUS_NOT_SUPPORTED;														 
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_AbortRulesDataEvaluation(ATM_COMMON_HANDLE playlist_handle,
											   bool * is_abort)
{
	return ATM_STATUS_NOT_SUPPORTED;														 
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_ReleaseInstance(uint32_t ad_instance_id)
{
	return ATM_STATUS_NOT_SUPPORTED;														 
}


/*===========================================================================*/
SYSTEM_STATUS ATM_API_RegisterProfileUpdateCallback( ATM_PROFILE_EXPRESSION_UPDATE_MODE	expression_update_mode,		
													 bool								update_invalid_bit_offset,
													 ATM_PROFILE_UPDATE_CALLBACK		callback,
													 ATM_PROFILE_UPDATE_HANDLE			*pHandle,
													 void								*pCookie )
{
	return ATM_STATUS_NOT_SUPPORTED;														 
}

/*===========================================================================*/
SYSTEM_STATUS ATM_API_UnregisterProfileUpdateCallback(ATM_PROFILE_UPDATE_HANDLE		handle)
{
	return ATM_STATUS_NOT_SUPPORTED;
}

