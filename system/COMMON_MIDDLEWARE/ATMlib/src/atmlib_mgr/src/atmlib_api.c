/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
#define DISABLE_SYSINIT_DEPENDENCIES 


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "systemutil_handle.h"
#include "systemutil_thread.h"
#include "systemconfig.h"

/* project include files */
#ifndef DISABLE_SYSINIT_DEPENDENCIES
#include "atm.h"
#endif /* #ifndef DISABLE_SYSINIT_DEPENDENCIES */

#include "atm_common.h"
#include "atm_debug.h"
#include "atmlib_api.h"
#include "atmlib_common.h"
#include "atmlib_mgr.h"
#include "atmlib_os_wl.h"
#include "atmlib_mpl_report.h"
#include "dpg_api.h"
#include "dpe_api.h"
#include "campman.h"
#include "atmlib_mpl_blacklist_message.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @brief structure for storing parameters received in  ATM_API_EvaluateRulesData()*/
typedef struct ATMLIB_EVAL_RULES_DATA_INFO_
{
	ATM_COMMON_HANDLE				playlist_handle;			/*handle of request*/
	ATM_COMMON_HANDLE				context_handle;				/* handle of the context */
	ATM_COMMON_HANDLE				cursor_handle;				/* handle of the cursor */
	uint8_t							*rules_payload;				/* rules payload*/
	uint32_t						payload_length;				/* payload length*/
	ATM_COMMON_AD_ENTRY_DATA		*ad_array;					/* array to be filled with ads by ATM*/
	uint16_t						ad_array_size;				/* allocated size of array */
	ATM_COMMON_EVAL_RULES_CALLBACK	callback;					/* callback supplied by client*/
	ATM_COMMON_REQUEST_STATE		request_state;				/* request state (ok, aborted or error)*/
	bool							is_request_in_process;		/* whether processing has begun*/
	SYSTEMLOCATOR_Handle  SourceLocator;
}ATMLIB_EVAL_RULES_DATA_INFO;

/** @brief Default maximum amount of rules data that the ATM can store in it's queue */
#define DEFUALT_MAX_PROCESS_RULES_DATA	30U


/*For creating handles. All handles consist of
    8 LSB:  position in the array (0-255)
    24 MSB: sequential number */
#define INDEX_SIZE		 (8U)
#define INDEX_MASK		 (0x000000FFU)	/*255 = 11111111*/
#define MAX_SEQ_NUM     ~((uint32_t)INDEX_MASK)

/*Lock & unlock (mutex)*/
#define	LOCK_ATMLIB_API(status, is_lock)		        	\
	do{ if ((is_lock) == false)					    		\
	  {														\
		(status) = ATMLIB_API_Lock();			        	\
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));			\
		(is_lock) = true;									\
	  }														\
	}while(0)

#define	UNLOCK_ATMLIB_API(status, is_lock)	             	\
	do{ if ((is_lock) == true)							 	\
	  {													 	\
		(status) = ATMLIB_API_Unlock();			         	\
		ATM_ASSERT(SYSTEM_STATUS_IS_OK(status));		 	\
		if (SYSTEM_STATUS_IS_OK(status)) 					\
		{													\
			(is_lock) = false;								\
		}													\
	  }													 	\
	}while(0)

/*check that API has been initialised, set status to not_ready if not active, and return immediately*/
#define CHECK_ATMLIB_API_INITED 				 		\
	do{													\
	if(ATMlibApiInitCounter == 0U){						\
		ATM_LOG_ERROR_0("ATMLIB API is not inited");			\
		return ATM_STATUS_NOT_READY;												\
		}																			\
	}while(0)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static uint32_t ATMlibApiInitCounter = 0U;

static bool isMutexInitialised = false;				 /*indicates whether mutex has been created*/

static SYSTEMUTIL_CTX_Context 		AtmlibContext;   /*context need for mutex creation*/
static SYSTEMUTIL_THR_Mutex_t  		AtmlibMutex;	 /*mutex needed for locking critical sections */

static ATMLIB_EVAL_RULES_DATA_INFO  *EvalRulesArray;	/*array for storing eval-rule requests*/

static bool isEnabled = false;

/** @brief Maximum amount of rules data that the ATM can store in it's queue */
static uint32_t	MaxProcessRulesData = 0U;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS ATMLIB_API_Lock(void);

static SYSTEM_STATUS ATMLIB_API_Unlock(void);

static SYSTEM_STATUS HandleEvalRulesData(ATM_COMMON_HANDLE playlist_handle);
static SYSTEM_STATUS HandleDestroyContext(ATM_COMMON_HANDLE context_handle);
static SYSTEM_STATUS HandleChangeContextType(ATM_COMMON_HANDLE			context_handle,
											 ATM_COMMON_CONTEXT_TYPE	new_type);
static SYSTEM_STATUS HandleDestroyEvaluationCursor(ATM_COMMON_HANDLE cursor_handle);

static void ResetEvalRulesDataArray(void);

static void ResetEvalRulesInfo(uint32_t indx);

static void CreateHandle(uint32_t indx);

static SYSTEM_STATUS AllocateEvalRulesDataEntry(uint32_t * indx);

static SYSTEM_STATUS FindIndexByHandle(ATM_COMMON_HANDLE playlist_handle,
									  uint32_t *indx);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_API_Init)
	SYSTEM_STATUS status = ATM_STATUS_OK;
	SYSTEM_STATUS lock_status = ATM_STATUS_OK;
	bool is_lock = false;
	SYSTEMCONFIG_HANDLE  file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	if (isMutexInitialised == false)
	{
		/*Get context in order to create mutex*/
		status = ATMLIB_OS_WL_GetContext(E_ATMLIB_COMP_ID_ATMLIB, &AtmlibContext);
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

		status = SYSTEMUTIL_THR_MutexInit (&AtmlibMutex, NULL, AtmlibContext);
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

		isMutexInitialised = true;

		ATM_LOG_LOW_REPORT_0("Creating ATMLIB api mutex");
	}

	LOCK_ATMLIB_API(lock_status, is_lock);

	if (ATMlibApiInitCounter == 0U)
	{
		status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
		ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);

		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  ATMLIB_CONFIG_FILE_SECTION_NAME,
											  "MAX_PROCESS_RULES_DATA",
											  &MaxProcessRulesData);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_ERROR_0("failed to read MAX_PROCESS_RULES_DATA from config, using default ");
			MaxProcessRulesData = DEFUALT_MAX_PROCESS_RULES_DATA;
		}

		/* allocate the evaluation rules array */
		EvalRulesArray = (ATMLIB_EVAL_RULES_DATA_INFO *)MEMMAN_API_CallocStaticP(ATMLIB_GetMemPool(),
																MaxProcessRulesData,
																sizeof(ATMLIB_EVAL_RULES_DATA_INFO));
		ATM_XERR_GO(EvalRulesArray != NULL);
		ResetEvalRulesDataArray();
	}

	ATMlibApiInitCounter++;

	UNLOCK_ATMLIB_API(lock_status, is_lock);

	ATM_EXIT_POINT
	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		status = SYSTEMCONFIG_CloseFile(file_handle);
	}
	return ((SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_API_Term)
	SYSTEM_STATUS status = ATM_STATUS_OK;
	SYSTEM_STATUS lock_status = ATM_STATUS_OK;
	bool is_lock = false;

	if (ATMlibApiInitCounter > 0U)
	{
		LOCK_ATMLIB_API(lock_status, is_lock);
		ATMlibApiInitCounter--;
		UNLOCK_ATMLIB_API(lock_status, is_lock);

		if (ATMlibApiInitCounter == 0U)
		{
			status = SYSTEMUTIL_THR_MutexDestroy (&AtmlibMutex);
			ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

			isMutexInitialised = false;

			ATM_LOG_LOW_REPORT_0("Destroying ATMLIB api mutex");

			status = MEMMAN_API_FreeStaticP(ATMLIB_GetMemPool(), EvalRulesArray);
		    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
            EvalRulesArray = NULL;
            MaxProcessRulesData = 0U;
		}
	}

	ATM_EXIT_POINT
	return ((SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*===========================================================================*/
void ATMLIB_API_HandleAsyncApiMessage(const ATMLIB_MSG *msg)
{
	ATM_DEBUG_DEFINE_FUNC(HandleAsyncApiMessage)
	SYSTEM_STATUS status = ATM_STATUS_OK;

	if(ATMlibApiInitCounter == 0U)
	{
		ATM_LOG_ERROR_0("ATMLIB API is not inited");
		return;
	}

	ATM_XERR_AB(msg != NULL);
	ATM_XERR_GO_STR((msg->msg_class ==E_ATMLIB_MSG_CLASS_ASYNC_API), "Incorrect message class", msg->msg_class);

	ATM_LOG_LOW_REPORT_2("Start, msg: class[%d], type[%d]", msg->msg_class, msg->type);

    switch(msg->type)
    {
		case E_ATMLIB_MSG_TYPE_ASYNC_API_EVAL_RULES_DATA:
			status = HandleEvalRulesData(msg->info.l[0]);
			ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;

		case E_ATMLIB_MSG_TYPE_ASYNC_API_DESTROY_CONTEXT:
			status = HandleDestroyContext(msg->info.l[0]);
			ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;

		case E_ATMLIB_MSG_TYPE_ASYNC_API_CHANGE_CONTEXT_TYPE:
			status = HandleChangeContextType(msg->info.l[0],(ATM_COMMON_CONTEXT_TYPE)msg->info.l[1]);
			ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;

		case E_ATMLIB_MSG_TYPE_ASYNC_API_DESTROY_EVALUATION_CURSOR:
			status = HandleDestroyEvaluationCursor(msg->info.l[0]);
			ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;

		case E_ATMLIB_MSG_TYPE_ASYNC_API_NEW_BLACKLIST:
			status = ATMLIB_MPL_Blacklist_UpdateTable();
			ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			status = ATM_STATUS_OK;
			break;

		default:
			ATM_LOG_WARNING_1("Unknown message type: %d", msg->type);
			break;
    }

	ATM_EXIT_POINT
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
}

/*===========================================================================*/
void ATMLIB_API_setEnabled(bool enabled)
{
	isEnabled = enabled;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_ViewingReport(ATM_COMMON_ASSET_TYPE				asset_type,
										const ATM_COMMON_AD_INFO			*ad_info,
										ATM_COMMON_VIEWING_EVENT_TYPE		viewing_event_type,
										ATM_COMMON_REPORT_SESSION_TYPE		report_session_type,
										const ATM_COMMON_AD_PLAYBACK_INFO	*playback_info)
{
	SYSTEM_STATUS status;
	status = CAMPMAN_ViewingReport(asset_type, ad_info, viewing_event_type, report_session_type, playback_info);
	return ((SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_SessionReport( ATM_COMMON_REPORT_SESSION_EVENT_TYPE	sessionEventType,
										ATM_COMMON_REPORT_SESSION_TYPE			sessionType,
										ATM_COMMON_SESSION_HANDLE				sessionHandle)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_API_SessionReport)

	SYSTEM_STATUS status;
	ATMLIB_MPL_REPORT_SESSION_EVENT_INFO sessionReport;

	if((sessionEventType == E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP) && (sessionType == ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK))
	{
		ATM_LOG_LOW_REPORT_0("Entering only for playback stop");
		CAMPMAN_Free_avail_cache();
	}

	sessionReport.sessionEventType = sessionEventType;
	sessionReport.sessionType = sessionType;
	sessionReport.sessionHandle = sessionHandle;

	/* Report to AMS(UAM) Session Start/Stop Event Types */
	status = ATMLIB_MPL_REPORT_SessionEvent(&sessionReport);

	return ((SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_CreateContext(ATM_COMMON_HANDLE		*context_handle,
									   const ATM_COMMON_CONTEXT_INFO	*context_info)
{
	SYSTEM_STATUS status;
	status = DPG_CreateContext(context_handle, context_info);
	return ((SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_DestroyContext(ATM_COMMON_HANDLE	context_handle)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_API_DestroyContext)
	SYSTEM_STATUS	status;
	ATMLIB_MSG		msg;

	CHECK_ATMLIB_API_INITED;
	msg.msg_class = E_ATMLIB_MSG_CLASS_ASYNC_API;
	msg.type      = E_ATMLIB_MSG_TYPE_ASYNC_API_DESTROY_CONTEXT;
	msg.info.l[0] = context_handle;

	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
	ATM_XERR_AB_P(status, ATM_STATUS_OK);
	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_ChangeContextType(ATM_COMMON_HANDLE		context_handle,
										   ATM_COMMON_CONTEXT_TYPE	new_type)
{
	ATM_DEBUG_DEFINE_FUNC(ATM_API_ChangeContextType)
	SYSTEM_STATUS	status;
	ATMLIB_MSG		msg;

	CHECK_ATMLIB_API_INITED;

	/* Send msg */
	msg.msg_class = E_ATMLIB_MSG_CLASS_ASYNC_API;
	msg.type      = E_ATMLIB_MSG_TYPE_ASYNC_API_CHANGE_CONTEXT_TYPE;
	msg.info.l[0] = context_handle;
	msg.info.l[1] = new_type;

	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
	ATM_XERR_AB_P(status, ATM_STATUS_OK);

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_CreateEvaluationCursor(ATM_COMMON_HANDLE	*cursor_handle,
											    ATM_COMMON_HANDLE	context_handle)
{
	SYSTEM_STATUS status;
	status = DPG_CreateEvaluationCursor(cursor_handle, context_handle);
	return ((SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_DestroyEvaluationCursor(ATM_COMMON_HANDLE	cursor_handle)

{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_API_DestroyEvaluationCursor)
	SYSTEM_STATUS	status;
	ATMLIB_MSG		msg;

	CHECK_ATMLIB_API_INITED;
	msg.msg_class = E_ATMLIB_MSG_CLASS_ASYNC_API;
	msg.type      = E_ATMLIB_MSG_TYPE_ASYNC_API_DESTROY_EVALUATION_CURSOR;
	msg.info.l[0] = cursor_handle;

	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
	ATM_XERR_AB_P(status, ATM_STATUS_OK);
	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_EvaluateRulesData(ATM_COMMON_HANDLE				context_handle,
										   ATM_COMMON_HANDLE				cursor_handle,
										   uint8_t							*rules_payload,
										   uint32_t							payload_length,
										   ATM_COMMON_AD_ENTRY_DATA			*ad_array,
										   uint16_t							max_array_size,
										   ATM_COMMON_EVAL_RULES_CALLBACK	callback,
										   ATM_COMMON_HANDLE				*playlist_handle,
										   SYSTEMLOCATOR_Handle m_hSourceLocator)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_API_EvaluateRulesData)
	SYSTEM_STATUS	status = ATM_STATUS_OK;
	ATMLIB_MSG		msg;
	uint32_t		i = 0U,service_key=0U;

	CHECK_ATMLIB_API_INITED;

	ATM_XERR_CHECK_RAISE(isEnabled == true, status, ATM_STATUS_DISABLED);
	ATM_XERR_CHECK_RAISE(rules_payload != NULL, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(ad_array != NULL, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(callback != NULL, status, ATM_STATUS_INVALID_PARAMS);

	ATM_LOG_LOW_REPORT_2("Rules Data Evaluation Request.payload_length:[%d],max_array_size:[%d]",
						payload_length,	max_array_size);

	*playlist_handle = ATM_COMMON_HANDLE_INVALID;

	status = AllocateEvalRulesDataEntry(&i);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	/*create a unique handle*/
	CreateHandle(i);

	*playlist_handle = EvalRulesArray[i].playlist_handle;
	ATM_LOG_MIL_DYNAMIC_START_RULE_EVAL(*playlist_handle);

	if(SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetIntegerProperty(m_hSourceLocator, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, &service_key)))
	{
		ATM_LOG_LOW_REPORT_1("ASM Entry:service Locator from system locator handle= 0x%d",service_key);
		ATM_LOG_LOW_REPORT_1("ASM Entry:system locator handle= 0x%d",m_hSourceLocator);
	}
	else
	{
		ATM_LOG_ERROR_1("ASM Entry:Failed to retrieve the value: %d",m_hSourceLocator);
	}

	/*store all information because we want to use these parameters in our own context*/
	EvalRulesArray[i].context_handle 	= context_handle;
	EvalRulesArray[i].cursor_handle 	= cursor_handle;
	EvalRulesArray[i].rules_payload 	= rules_payload;
	EvalRulesArray[i].payload_length 	= payload_length;
	EvalRulesArray[i].ad_array			= ad_array;
	EvalRulesArray[i].ad_array_size		= max_array_size;
	EvalRulesArray[i].callback			= callback;
	EvalRulesArray[i].request_state		= E_ATM_COMMON_REQUEST_STATE_SUCCESS;
	EvalRulesArray[i].SourceLocator=  m_hSourceLocator;

	/* Send msg */
	msg.msg_class = E_ATMLIB_MSG_CLASS_ASYNC_API;
	msg.type      = E_ATMLIB_MSG_TYPE_ASYNC_API_EVAL_RULES_DATA;
	msg.info.l[0] = EvalRulesArray[i].playlist_handle;

	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_ATMLIB, &msg);
	ATM_XERR_AB_P(status, ATM_STATUS_OK);

	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_AbortRulesDataEvaluation(ATM_COMMON_HANDLE playlist_handle, bool * is_abort)
{
	ATM_DEBUG_DEFINE_FUNC(AbortRulesDataEvaluation)
	SYSTEM_STATUS status = ATM_STATUS_OK;
	SYSTEM_STATUS lock_status = ATM_STATUS_OK;
	bool is_lock = false;
	uint32_t i = 0U;

	ATM_XERR_CHECK_RAISE(isEnabled == true, status, ATM_STATUS_DISABLED);
	ATM_XERR_CHECK_RAISE(is_abort != NULL, status, ATM_STATUS_INVALID_PARAMS);

	ATM_LOG_LOW_REPORT_1("Abort Rules Data Evaluation Request.playlist_handle:[%d]", playlist_handle);

	*is_abort = false;

	CHECK_ATMLIB_API_INITED;

	LOCK_ATMLIB_API(lock_status, is_lock);

	status = FindIndexByHandle(playlist_handle, &i);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	/*check whether request has begun processing.
		If no, is_abort = true, this will indicate to the client that the request has been aborted and that there is no need to wait for the callback to be called
		If yes - will need to abort by calling the client's callback*/
	if (EvalRulesArray[i].is_request_in_process == false)
	{
		*is_abort = true;
		/*reset the cell in the array*/
		ResetEvalRulesInfo(i);
	}
	else
	{
		EvalRulesArray[i].request_state = E_ATM_COMMON_REQUEST_STATE_ABORTED;

		ATM_LOG_LOW_REPORT_1("Aborting rules data evaluation for playlist_handle:[%d]", playlist_handle);
	}

	ATM_EXIT_POINT

	UNLOCK_ATMLIB_API(lock_status, is_lock);

	return status;
}

/*===========================================================================*/
bool ATMLIB_API_IsRulesDataEvaluationAborted(ATM_COMMON_HANDLE playlist_handle)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_API_IsRulesDataEvaluationAborted)
	SYSTEM_STATUS status = ATM_STATUS_OK;
	SYSTEM_STATUS lock_status = ATM_STATUS_OK;
	uint32_t i = 0U;
	bool is_aborted = false;
	bool is_lock = false;

	LOCK_ATMLIB_API(lock_status, is_lock);

	status = FindIndexByHandle(playlist_handle, &i);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	if (EvalRulesArray[i].request_state == E_ATM_COMMON_REQUEST_STATE_ABORTED)
	{
		is_aborted = true;
		ATM_LOG_LOW_REPORT_1("Request for playlist_handle:[%d] has been aborted", playlist_handle);
	}

	ATM_EXIT_POINT

	UNLOCK_ATMLIB_API(lock_status, is_lock);

	return is_aborted;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_NotifyEvalRulesDataCompletion(ATM_COMMON_HANDLE playlist_handle,
												       ATM_COMMON_REQUEST_STATE request_state)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_API_NotifyEvalRulesDataCompletion)
	SYSTEM_STATUS status = ATM_STATUS_OK;
	SYSTEM_STATUS lock_status = ATM_STATUS_OK;
	uint32_t i = 0U;
	bool is_lock = false;
	ATMLIB_EVAL_RULES_DATA_INFO eval_rules_info_tmp;
	int32_t mil_upid=(-1);
	int32_t mil_campid = (-1);
	int32_t mil_duration_msec = (-1);
	uint16_t i_ind = 0;
    bool is_inactive_capped_state = false;

	CHECK_ATMLIB_API_INITED;

	LOCK_ATMLIB_API(lock_status, is_lock);

	status = FindIndexByHandle(playlist_handle, &i);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	/*if request_state is aborted, check that request_state of handle has been set to aborted */
	if ((request_state == E_ATM_COMMON_REQUEST_STATE_ABORTED) &&
		(EvalRulesArray[i].request_state != E_ATM_COMMON_REQUEST_STATE_ABORTED))
		{
			ATM_LOG_ERROR_1("in-param is aborted but request_state is:[%d]", EvalRulesArray[i].request_state);
			request_state = E_ATM_COMMON_REQUEST_STATE_ERROR;
		}

	if ((request_state != E_ATM_COMMON_REQUEST_STATE_ABORTED) &&
		(EvalRulesArray[i].request_state == E_ATM_COMMON_REQUEST_STATE_ABORTED))
		{
			ATM_LOG_ERROR_1("in-param is:[%d] but request_state is aborted:", request_state);
			/*change  request_state to aborted*/
			request_state = E_ATM_COMMON_REQUEST_STATE_ABORTED;
		}

	EvalRulesArray[i].request_state = request_state;

	/*store the the callback's params in a local variable because we want to eliminate the entry before calling the callback (which can cause context switch)*/
	eval_rules_info_tmp.playlist_handle = EvalRulesArray[i].playlist_handle;
	eval_rules_info_tmp.ad_array 		= EvalRulesArray[i].ad_array;
	eval_rules_info_tmp.ad_array_size 	= EvalRulesArray[i].ad_array_size;
	eval_rules_info_tmp.request_state 	= EvalRulesArray[i].request_state;
	eval_rules_info_tmp.callback 		= EvalRulesArray[i].callback;

	/*after copying all the essential info - reset the cell in the array*/
	ResetEvalRulesInfo(i);

	ATM_LOG_LOW_REPORT_2("Calling client's callback playlist_handle:[%d], status:[%d]", playlist_handle, request_state);

    /* Check whether we are in the inactive capped state */
    is_inactive_capped_state = DPG_IsInactivityPeriodState();
    if (is_inactive_capped_state == true)
    {
        /* We are in capped state so we set the array size to 0 -> no ads */
        eval_rules_info_tmp.ad_array_size = 0;
    }

	if(eval_rules_info_tmp.callback != NULL)
	{
        eval_rules_info_tmp.callback(eval_rules_info_tmp.playlist_handle,
			                        eval_rules_info_tmp.ad_array,
									eval_rules_info_tmp.ad_array_size,
							        eval_rules_info_tmp.request_state);

	}
	/* for dynamic milestone only */
	if ((eval_rules_info_tmp.ad_array_size>0u) && (eval_rules_info_tmp.request_state==E_ATM_COMMON_REQUEST_STATE_SUCCESS))
	{
		for (i_ind = 0; i_ind < eval_rules_info_tmp.ad_array_size; i_ind++)
		{
			if (eval_rules_info_tmp.ad_array[i_ind].ad_type == E_CAMPMAN_CAMPAIGN_TYPE_LIVE)
			{
				/* Live Campaign */
				mil_upid = 0;
				mil_duration_msec = 0;
			}
			else
			{
				mil_upid = (int)eval_rules_info_tmp.ad_array[i_ind].ad_instance_id;
				mil_duration_msec = (int)eval_rules_info_tmp.ad_array[i_ind].duration;
			}

			mil_campid = (int)eval_rules_info_tmp.ad_array[i_ind].campaign_id;
            ATM_LOG_MIL_DYNAMIC_RESULT_RULE_EVAL(playlist_handle,mil_upid, mil_campid, mil_duration_msec, (int)(i_ind+1));

		}
		/* TODO: to ask: default value for mil_upid is -1, while milestone expects unsigned int. Maybe change to 0xffff? */
	}

	ATM_EXIT_POINT

	UNLOCK_ATMLIB_API(lock_status, is_lock);

	ATM_LOG_MIL_DYNAMIC_END_RULE_EVAL_1(playlist_handle,mil_upid, mil_campid);

	return status;
}


/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_ReleaseInstance(uint32_t ad_instance_id)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_API_ReleaseInstance)
	SYSTEM_STATUS status = ATM_STATUS_OK;

	CHECK_ATMLIB_API_INITED;
	ATM_XERR_CHECK_RAISE(isEnabled == true, status, ATM_STATUS_DISABLED);

	status = CAMPMAN_NotifyAdInstanceNotInUse(ad_instance_id);

	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_RegisterProfileUpdateCallback( ATM_PROFILE_EXPRESSION_UPDATE_MODE	expression_update_mode,
													 bool								update_invalid_bit_offset,
													 ATM_PROFILE_UPDATE_CALLBACK		callback,
													 ATM_PROFILE_UPDATE_HANDLE			*pHandle,
													 void								*pCookie )
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_API_RegisterProfileUpdateCallback)
    SYSTEM_STATUS status = ATM_STATUS_OK;

	status = DPE_RegisterProfileUpdateCallback(expression_update_mode, update_invalid_bit_offset, callback, pHandle, pCookie);
	ATM_XERR_GO_P(status, DPE_STATUS_OK);

	ATM_EXIT_POINT

	status = (SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : status;
	return status;

}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_UnregisterProfileUpdateCallback(ATM_PROFILE_UPDATE_HANDLE		handle)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_API_UnregisterProfileUpdateCallback)
    SYSTEM_STATUS status = ATM_STATUS_OK;

    status = DPE_UnregisterProfileUpdateCallback(handle);
	ATM_XERR_GO_P(status, DPE_STATUS_OK);

	ATM_EXIT_POINT

	status = (SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : status;
	return status;

}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_API_GetPromoData(uint32_t    campaign_id,
                                      uint8_t    *promo_data,
                                      uint32_t   *promo_data_length)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_API_GetPromoData)
    SYSTEM_STATUS status = ATM_STATUS_OK;

    status = CAMPMAN_GetPromoData(campaign_id, promo_data,promo_data_length);
    if (status == CAMPMAN_STATUS_NOT_FOUND)
    {
        status = ATM_STATUS_NOT_FOUND;
    }
    else if (status == CAMPMAN_STATUS_INVALID_PARAMS)
    {
        status = ATM_STATUS_INVALID_PARAMS;
    }
    else
    {
        status = (SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : status;
    }

    return status;

}
/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ATMLIB_API_Lock(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;

	status = SYSTEMUTIL_THR_MutexLock(&AtmlibMutex);

	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ATMLIB_API_Unlock(void)
{
	SYSTEM_STATUS status = ATM_STATUS_OK;

	status = SYSTEMUTIL_THR_MutexUnlock(&AtmlibMutex);

	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS HandleEvalRulesData(ATM_COMMON_HANDLE playlist_handle)
{
	ATM_DEBUG_DEFINE_FUNC(HandleEvalRulesData)
	SYSTEM_STATUS	status = ATM_STATUS_OK;
	SYSTEM_STATUS	lock_status = ATM_STATUS_OK;
	bool			is_lock = false;
	bool			is_cb_called = false;
	uint32_t		i = 0U;

	ATM_LOG_LOW_REPORT_1("Start, playlist_handle:0x%x", playlist_handle);
  	status = FindIndexByHandle(playlist_handle, &i);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	/*check whether request has not been aborted before calling DPG*/
	if(ATMLIB_API_IsRulesDataEvaluationAborted(playlist_handle) == false)
	{
		LOCK_ATMLIB_API(lock_status, is_lock);
		/*from this point - request is undergoing processing and needs to be aborted via the cleint's callback*/
		EvalRulesArray[i].is_request_in_process = true;
		UNLOCK_ATMLIB_API(lock_status, is_lock);

		status = DPG_EvaluateRulesData(EvalRulesArray[i].context_handle,
									   EvalRulesArray[i].cursor_handle,
									   EvalRulesArray[i].playlist_handle,
									   EvalRulesArray[i].rules_payload,
									   EvalRulesArray[i].payload_length,
									   EvalRulesArray[i].ad_array,
									   EvalRulesArray[i].SourceLocator,
									   &(EvalRulesArray[i].ad_array_size));
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

		if (status == DPG_STATUS_ABORTED)
		{	/* API has been aborted - call callback */
			ATM_LOG_LOW_REPORT_0("API has been aborted");
			status = ATMLIB_API_NotifyEvalRulesDataCompletion(playlist_handle, E_ATM_COMMON_REQUEST_STATE_ABORTED);
			is_cb_called = true;
		}
	}
	else
	{	/* API has been aborted - call callback */
		ATM_LOG_LOW_REPORT_0("API has been aborted");
		status = ATMLIB_API_NotifyEvalRulesDataCompletion(playlist_handle, E_ATM_COMMON_REQUEST_STATE_ABORTED);
		is_cb_called = true;
	}

	ATM_EXIT_POINT

	/*call callback if cb has not been called, cb should be called if error has occured*/
	if ((is_cb_called == false) && (status != ATM_STATUS_HANDLE_NOT_EXIST))
	{
		if (SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_HIGH_REPORT_1("going to call cb, after dpg succefully completed. playlist_handle:[%d]", playlist_handle);
			status = ATMLIB_API_NotifyEvalRulesDataCompletion(playlist_handle, E_ATM_COMMON_REQUEST_STATE_SUCCESS);
		}
		/*TBD - define specific error messages*/
		else
		{
			ATM_LOG_HIGH_REPORT_1("going to call cb, error in dpg. playlist_handle:[%d]", playlist_handle);
			status = ATMLIB_API_NotifyEvalRulesDataCompletion(playlist_handle, E_ATM_COMMON_REQUEST_STATE_ERROR);
		}
	}

	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS HandleDestroyContext(ATM_COMMON_HANDLE context_handle)
{
	SYSTEM_STATUS status;
	status = DPG_DestroyContext(context_handle);
	return ((SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS HandleChangeContextType(ATM_COMMON_HANDLE			context_handle,
											 ATM_COMMON_CONTEXT_TYPE	new_type)
{
	SYSTEM_STATUS status;
	status = DPG_ChangeContextType(context_handle, new_type);
	return ((SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS HandleDestroyEvaluationCursor(ATM_COMMON_HANDLE cursor_handle)
{
	SYSTEM_STATUS status;
	status = DPG_DestroyEvaluationCursor(cursor_handle);
	return ((SYSTEM_STATUS_IS_OK(status)) ? ATM_STATUS_OK : ATM_STATUS_ERROR);
}

/*---------------------------------------------------------------------------*/
static void ResetEvalRulesDataArray(void)
{
	uint32_t i=0U;

	for (i=0U; i<MaxProcessRulesData; i++)
	{
		ResetEvalRulesInfo(i);
	}
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AllocateEvalRulesDataEntry(uint32_t * indx)
{
	ATM_DEBUG_DEFINE_FUNC(AllocateEvalRulesDataEntry)
    SYSTEM_STATUS status = ATM_STATUS_OK;
	SYSTEM_STATUS lock_status = ATM_STATUS_OK;
    bool is_lock = false;
    uint32_t i=0U;

	LOCK_ATMLIB_API(lock_status, is_lock);

    /*find first empty position in array*/
    while(( i < MaxProcessRulesData) && (EvalRulesArray[i].playlist_handle != ATM_COMMON_HANDLE_INVALID))
    {
        i++;
    }

    if (i < MaxProcessRulesData)
	{
        *indx = i;
    }
    else
	{
		ATM_LOG_ERROR_0("Out of resources, cannot allocate entry");
		status = ATM_STATUS_OUT_OF_RESOURCES;
        ATM_XERR_GO_ZERO("");
	}

    ATM_EXIT_POINT

	UNLOCK_ATMLIB_API(lock_status, is_lock);

    return status;
}

/*---------------------------------------------------------------------------*/
static void CreateHandle(uint32_t indx)
{
	ATM_DEBUG_DEFINE_FUNC(CreateHandle)
	static uint32_t handle_seq_num = 1U;

	ATM_XERR_AB(indx <= INDEX_MASK);

	 /*if we've reached the max seq num, reset the seq_nem*/
	 if(handle_seq_num == MAX_SEQ_NUM)
	 {
		handle_seq_num = 1U;
	 }

     EvalRulesArray[indx].playlist_handle = (handle_seq_num << INDEX_SIZE) + indx;

     handle_seq_num++;

	 ATM_EXIT_POINT
	 return;
}

/*---------------------------------------------------------------------------*/
static void ResetEvalRulesInfo(uint32_t indx)
{
	EvalRulesArray[indx].context_handle 		= ATM_COMMON_HANDLE_INVALID;
	EvalRulesArray[indx].cursor_handle	 		= ATM_COMMON_HANDLE_INVALID;
	EvalRulesArray[indx].playlist_handle 		= ATM_COMMON_HANDLE_INVALID;
	EvalRulesArray[indx].rules_payload 			= NULL;
	EvalRulesArray[indx].payload_length 		= 0U;
	EvalRulesArray[indx].ad_array				= NULL;
	EvalRulesArray[indx].ad_array_size			= 0U;
	EvalRulesArray[indx].callback 				= NULL;
	EvalRulesArray[indx].request_state 			= E_ATM_COMMON_REQUEST_STATE_UNDEF;
	EvalRulesArray[indx].is_request_in_process	= false;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS FindIndexByHandle(ATM_COMMON_HANDLE playlist_handle,
									  uint32_t *indx)
{
	ATM_DEBUG_DEFINE_FUNC(FindIndexByHandle)

    SYSTEM_STATUS status = ATM_STATUS_OK;
    uint32_t i;

   	i = (playlist_handle & INDEX_MASK);

    ATM_XERR_CHECK_RAISE ((i < MaxProcessRulesData), status, ATM_STATUS_HANDLE_NOT_EXIST);
    ATM_XERR_CHECK_RAISE ((EvalRulesArray[i].playlist_handle == playlist_handle), status, ATM_STATUS_HANDLE_NOT_EXIST);
	*indx = i;

    ATM_EXIT_POINT
    return status;
}
