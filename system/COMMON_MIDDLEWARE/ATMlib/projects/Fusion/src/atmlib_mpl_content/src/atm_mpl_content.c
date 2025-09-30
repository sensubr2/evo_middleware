/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: This component is an implementation for campaign
	data base so it will be called in shourt CDB (insted of ATM_MPL_CAT)

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "string.h"
#include "atm_debug.h"
#include "atm_common.h"

/* project include files */
#include "atmlib_mpl_content.h"
#include "systemconfig.h"
#include "content_pcat.h"
#include "sbm_job.h"
#include "sbm_userbooking.h"
#include "sbm_job_asset_acquisition.h"
#include "pcat_cat.h"
#include "pcat_cat_ext.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/** @brief Defines needed for initialiazing an asset acquisition session in SBM  */
#define CONTENT_CONFIG_FILE_SECTION_NAME	 	  "ATM_MPL_CONTENT_CONFIGURATION"

/*default values in case we cannot retrieve them from the config file*/
#define GCRID_DEFAULT_VALUE									  	  0x10003U
#define ASSET_ACQUISITION_BOOKING_POLLING_INTERVAL_DEFAULT        900U	    /*in seconds = 15m*/
#define ASSET_ACQUISITION_BOOKING_POLLING_LOOKAHEAD_DEFAULT	  	  3600U 	/*in seconds =  1h*/
#define DEFAULT_MAX_ASSET_ACQUISITION							  1500U

/** @brief State of asset acquisition */
typedef enum ASSET_ACQUISITION_ENABLED_STATE_
{
	E_ASSET_ACQUISITION_ENABLED_STATE_DISABLED = 0U,		/* Asset acquisition disabled */
	E_ASSET_ACQUISITION_ENABLED_STATE_REQUEST_DISABLED,		/* Request disabled */
	E_ASSET_ACQUISITION_ENABLED_STATE_REQUEST_ENABLED,		/* Request enabled */
	E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED,				/* Asset acquisition enabled */
	E_ASSET_ACQUISITION_ENABLED_STATE_LAST
}ASSET_ACQUISITION_ENABLED_STATE;

typedef struct ASSET_ACQUISITION_SESSION_
{
    ATMLIB_MPL_CONTENT_SESSION_HANDLE  session_handle;
    ATMLIB_ASSET_ACQUISITION_TYPE      asset_acquisition_type;
    uint32_t                           *instance_id_array;
    uint32_t                           num_of_assets; /*num of assets in array*/
}ASSET_ACQUISITION_SESSION;

/*Only one request session and one cancel session can be opened at a time*/
ASSET_ACQUISITION_SESSION AssetAcquisitionArray[NUM_ASSET_ACQUISITION_TYPES];

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/** @brief Callback to be called when the SBM is at PVR state */
static ATM_MPL_CONTENT_NOTIFY_READY ReadyNotifyCB = NULL;

/** @brief Callback to be called when Asset acquisition is allowed */
static ATMLIB_MPL_CONTENT_NOTIFY_ASSET_ACQUISITION_ENABLED AssetAcquisitionEnabledCB = NULL;

/** @brief Callback to be called when Asset is available (i.e. recorded) */
static ATMLIB_MPL_CONTENT_NOTIFY_ASSET_STATE AssetStateNotifyCB = NULL;

/** @brief Uses to notify atm_mpl_content is ready only ones */
static bool IsAssetAcquistionInited = false;

/** @brief Indicates that asset acquisition functionality State:
		enabled, enabled requesd, disabled, disabled requesd. */
/** @note: TBD set asset acquisition enabled state is an async action.
			Atm mpl content does not have its own thred, thus there can be bugs in rapid state changes.
			The solution is another thread or  ??? thread (see atmlib_mpl_ca_data)*/
static ASSET_ACQUISITION_ENABLED_STATE AssetAcquisitionEnabledState = E_ASSET_ACQUISITION_ENABLED_STATE_DISABLED;

/** @brief SBM JOB client_handle */
static SBM_JOB_ClientHandle SBMJobClientHandle = SBM_JOB_CLIENT_HANDLE_ILLEGAL;

/** @brief SBM userbooking client_handle */
static SBM_USERBOOKING_CLIENT SBMUserbookingClientHandle = SBM_USERBOOKING_CLIENT_ILLEGAL;

/** @brief SBM userbooking PVR-ready listener */
static SBM_USERBOOKING_LISTENER SBMUserbookingListenerHandle = SBM_USERBOOKING_LISTENER_ILLEGAL;

/** @brief SBM session ID (currently, we support one session only) */
static SBM_JOB_ASSET_ACQUISITION_SESSION_ID SBMAssetAcquisitionSessionID = SBM_JOB_ASSET_ACQUISITION_SESSION_ID_ILLEGAL;

static 	uint32_t	maxAssetsPerSession = 0U;

static MEMMAN_API_MemoryPoolHandle  *pThreadMemPool = NULL;

static uint32_t atmMplContentInitCounter = 0U;
int   AssetRequestDynamicDebugCounter     = 0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS AssetAcquisitionInit(void);

static SYSTEM_STATUS CreateHandle(ATMLIB_MPL_CONTENT_SESSION_HANDLE * session_handle, ATMLIB_ASSET_ACQUISITION_TYPE acquisition_type);

static void FreeSession(ASSET_ACQUISITION_SESSION * asset_acquisition_session);

static SYSTEM_STATUS AddInstanceToAssetSessionArray(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle,
                                                                       uint32_t instance_id,
                                                                       ATMLIB_ASSET_ACQUISITION_TYPE type_request);

static void GetContentBookingValuesFromConfigFile(uint32_t * gcrid,
												  uint32_t *booking_polling_lookahead,
										          uint32_t *booking_polling_interval);

/* Callbacks */

static void PVRReadyStateListener(uint32_t user_data, SBM_USERBOOKING_READY_STATE ready_state);

static void AssetAcquisitionEventCallback(SBM_JOB_ASSET_ACQUISITION_EVENT event,
                                          SBM_JOB_ASSET_ACQUISITION_EVENT_DATA *event_data,
                                          uint32_t userTag);


static void HandleAssetAcquisitionEventInitSession(const SBM_JOB_ASSET_ACQUISITION_EVENT_DATA *event_data);
static void HandleAssetAcquisitionEventTermSession(const SBM_JOB_ASSET_ACQUISITION_EVENT_DATA *event_data);
static void HandleAssetAcquisitionEventBooked(const SBM_JOB_ASSET_ACQUISITION_EVENT_DATA *event_data);
static void HandleAssetAcquisitionEventDownloaded(const SBM_JOB_ASSET_ACQUISITION_EVENT_DATA *event_data);
static void HandleAssetAcquisitionEventCancelled(const SBM_JOB_ASSET_ACQUISITION_EVENT_DATA *event_data);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_Init(MEMMAN_API_MemoryPoolHandle *pMemPool)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_Init)
	SYSTEM_STATUS		status = ATMLIB_MPL_CONTENT_STATUS_OK;
	SYSTEM_STATUS		temp_status;
	uint32_t			i;
	SYSTEMCONFIG_HANDLE	file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	ATM_LOG_LOW_REPORT_0("Start");

	ATM_XERR_CHECK_RAISE_S((atmMplContentInitCounter == 0U), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

	atmMplContentInitCounter++;
	pThreadMemPool = pMemPool;

	/* Open System config file To Read max Assets configuration*/
	status = SYSTEMCONFIG_OpenFile(SYSTEMCOMMON_CONFIG_FILE, &file_handle);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          "MAX_BOOKING",
										  "MAX_BOOKINGS_IN_NDS_DYNAMIC_QUOTA",
										  &maxAssetsPerSession);

	ATM_LOG_LOW_REPORT_1("Config Max Assets Per Session: %d", maxAssetsPerSession);
	if ((!SYSTEM_STATUS_IS_OK(status)) || (maxAssetsPerSession == 0) || (maxAssetsPerSession > DEFAULT_MAX_ASSET_ACQUISITION) )
	{
		ATM_LOG_LOW_REPORT_0("Defaulting Max Assets Per Session");
		maxAssetsPerSession = DEFAULT_MAX_ASSET_ACQUISITION;
	}
	
	ATM_LOG_LOW_REPORT_1("Actual Max Assets Per Session: %d", maxAssetsPerSession);
	
	for(i=0U; i < NUM_ASSET_ACQUISITION_TYPES; i++)
	{
		AssetAcquisitionArray[i].instance_id_array = NULL;
		AssetAcquisitionArray[i].instance_id_array = MEMMAN_API_CallocStaticP(
														pMemPool,
														maxAssetsPerSession,
														sizeof(uint32_t));
		ATM_XERR_CHECK_RAISE( AssetAcquisitionArray[i].instance_id_array != NULL, status, ATMLIB_MPL_CONTENT_STATUS_OUT_OF_RESOURCES);

		FreeSession(&AssetAcquisitionArray[i]);
	}

	/* Initialize global variables */
	ReadyNotifyCB			  = NULL;
	AssetAcquisitionEnabledCB = NULL;
	AssetStateNotifyCB		  = NULL;

	IsAssetAcquistionInited		 = false;
	AssetAcquisitionEnabledState = E_ASSET_ACQUISITION_ENABLED_STATE_DISABLED;

	SBMJobClientHandle			 = SBM_JOB_CLIENT_HANDLE_ILLEGAL;
	SBMUserbookingClientHandle	 = SBM_USERBOOKING_CLIENT_ILLEGAL;
	SBMUserbookingListenerHandle = SBM_USERBOOKING_LISTENER_ILLEGAL;
	SBMAssetAcquisitionSessionID = SBM_JOB_ASSET_ACQUISITION_SESSION_ID_ILLEGAL;


	status = ATMLIB_MPL_CONTENT_PCAT_Init();
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	/*call all external components Init API's*/
	status = SBM_USERBOOKING_Init();
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	status = SBM_JOB_Init();
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	ATM_EXIT_POINT

	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		temp_status = SYSTEMCONFIG_CloseFile(file_handle);
		status = (SYSTEM_STATUS_IS_OK(status)) ? temp_status : status;
	}

	status = (SYSTEM_STATUS_IS_OK(status)) ? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_Term)
	SYSTEM_STATUS	status = ATMLIB_MPL_CONTENT_STATUS_OK;
	uint32_t		i;

	ATM_LOG_LOW_REPORT_0("Start");

	ATM_XERR_CHECK_RAISE_S((atmMplContentInitCounter == 1U), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
	atmMplContentInitCounter--;

	/*SBM is initialized after ATM, and terminated before ATM.
	   Therefore, we do not need to fully terminate or unregister
	   Do not call:
	   (1) SBM_USERBOOKING_UnRegisterReadyStateListener(SBMUserbookingListenerHandle);
	   (2) SBM_JOB_AssetAcquisition_TermSession(SBMJobClientHandle, SBMAssetAcquisitionSessionID);
	   These are done by SBM, in SHUTDOWN.
	   Need to:
	   (1) delete clients,  but ignore return status
	   (2) term API's, but ignore return status
	   (3) clean internal variables */

	/*SBM Userbooking*/
	SBMUserbookingListenerHandle = SBM_USERBOOKING_LISTENER_ILLEGAL;

	(void)SBM_USERBOOKING_DeleteClient(SBMUserbookingClientHandle);
	SBMUserbookingClientHandle = SBM_USERBOOKING_CLIENT_ILLEGAL;

	(void)SBM_USERBOOKING_Term();

	/*SBM Job*/
	SBMAssetAcquisitionSessionID = SBM_JOB_ASSET_ACQUISITION_SESSION_ID_ILLEGAL;

	(void)SBM_JOB_DestroyClient(SBMJobClientHandle);
	SBMJobClientHandle = SBM_JOB_CLIENT_HANDLE_ILLEGAL;

	(void)SBM_JOB_Term();

	AssetAcquisitionEnabledCB = NULL;
	AssetStateNotifyCB = NULL;
	IsAssetAcquistionInited = false;
	AssetAcquisitionEnabledState = E_ASSET_ACQUISITION_ENABLED_STATE_DISABLED;

	for(i = 0U; i < NUM_ASSET_ACQUISITION_TYPES; i++)
	{
		if (AssetAcquisitionArray[i].instance_id_array != NULL)
		{
			status = MEMMAN_API_FreeStaticP(pThreadMemPool, AssetAcquisitionArray[i].instance_id_array);
			ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
		}
	}

	/*TBD - should this be here???? term API with PCAT*/
	status = ATMLIB_MPL_CONTENT_PCAT_Term();
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_PvrState(ATM_MPL_CONTENT_NOTIFY_READY notify_func)
{	/* TBD - maybe change fanction name */
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_PvrState)
	SBM_USERBOOKING_READY_STATE sbm_ready_state;
	SYSTEM_STATUS	status = ATMLIB_MPL_CONTENT_STATUS_OK;

	ATM_LOG_LOW_REPORT_0("Start");
	ATM_XERR_CHECK_RAISE(notify_func != NULL, status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(SBMUserbookingClientHandle, SBM_USERBOOKING_CLIENT_ILLEGAL, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
	ATM_XERR_CHECK_RAISE_P(SBMUserbookingListenerHandle, SBM_USERBOOKING_LISTENER_ILLEGAL, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

	ReadyNotifyCB = notify_func;

	status = SBM_USERBOOKING_CreateClient(SBM_USERBOOKING_CLIENT_ORIGIN_UNDEF, &SBMUserbookingClientHandle);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	status = SBM_USERBOOKING_RegisterReadyStateListener(0U, PVRReadyStateListener, &SBMUserbookingListenerHandle);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	/*poll once after registering, in order to avoid race conditions*/
	status = SBM_USERBOOKING_GetCurrentReadyState(&sbm_ready_state);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	PVRReadyStateListener(0U, sbm_ready_state);

	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_EnableAssetAcquisition(ATMLIB_MPL_CONTENT_NOTIFY_ASSET_ACQUISITION_ENABLED notify_func_enabled,
														ATMLIB_MPL_CONTENT_NOTIFY_ASSET_STATE				notify_func_asset_state)
{	/* TBD - error handling */
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_EnableAssetAcquisition)
	SYSTEM_STATUS	status = ATMLIB_MPL_CONTENT_STATUS_OK;

	ATM_LOG_LOW_REPORT_0("Start");
	ATM_XERR_CHECK_RAISE(notify_func_enabled != NULL, status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(notify_func_asset_state != NULL, status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(AssetStateNotifyCB == NULL, status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);

	ATM_XDEBUG_CHECK_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_DISABLED);

	AssetAcquisitionEnabledCB = notify_func_enabled;
	AssetStateNotifyCB = notify_func_asset_state;

	AssetAcquisitionEnabledState = E_ASSET_ACQUISITION_ENABLED_STATE_REQUEST_ENABLED;
	status = AssetAcquisitionInit();
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_DisableAssetAcquisition(void)
{	/* TBD - error handling */
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_DisableAssetAcquisition)
	SYSTEM_STATUS	status;

	ATM_LOG_LOW_REPORT_0("Start");
	ATM_XDEBUG_CHECK_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED);
	AssetAcquisitionEnabledCB = NULL;
	AssetStateNotifyCB = NULL;

	AssetAcquisitionEnabledState = E_ASSET_ACQUISITION_ENABLED_STATE_REQUEST_DISABLED;
	ATM_LOG_LOW_REPORT_0("Terminate session");
	status = SBM_JOB_AssetAcquisition_TermSession(SBMJobClientHandle, SBMAssetAcquisitionSessionID);
	ATM_XERR_CHECK_RAISE_P(status, SBM_JOB_STATUS_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
	SBMAssetAcquisitionSessionID = SBM_JOB_ASSET_ACQUISITION_SESSION_ID_ILLEGAL;

	status = SBM_JOB_DestroyClient (SBMJobClientHandle);
	ATM_XERR_CHECK_RAISE_P(status, SBM_JOB_STATUS_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
	SBMJobClientHandle = SBM_JOB_CLIENT_HANDLE_ILLEGAL;

	status = ATMLIB_MPL_CONTENT_STATUS_OK;

	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_StartSession(ATMLIB_MPL_CONTENT_SESSION_HANDLE * session_handle, ATMLIB_ASSET_ACQUISITION_TYPE acquisition_type)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_StartSession)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

	ATM_XERR_CHECK_RAISE_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED, status, ATMLIB_MPL_CONTENT_STATUS_NOT_READY);
	ATM_XERR_CHECK_RAISE(session_handle!=NULL, status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);

	status = CreateHandle(session_handle, acquisition_type);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);
	ATM_LOG_LOW_REPORT_1("Session started. session_handle [%d]", *session_handle);

	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_EndSession(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_EndSession)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
	uint32_t i=0u;
	bool isValidState = false;

	ATM_XERR_GO(session_handle<NUM_ASSET_ACQUISITION_TYPES);
	ATM_XERR_CHECK_RAISE_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED, status, ATMLIB_MPL_CONTENT_STATUS_NOT_READY);
	ATM_XERR_CHECK_RAISE_P(session_handle, AssetAcquisitionArray[session_handle].session_handle,
					       status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);

	isValidState = true;

	switch (AssetAcquisitionArray[session_handle].asset_acquisition_type)
	{
	case ASSET_ACQUISITION_TYPE_REQUEST:
		if(AssetAcquisitionArray[session_handle].num_of_assets > 0U)
		{
			ATM_LOG_LOW_REPORT_2("Going to call SBM_JOB_AssetAcquisition_Request with [%d] assets, session_handle [%d]",
								  AssetAcquisitionArray[session_handle].num_of_assets, session_handle);

			AssetRequestDynamicDebugCounter++;
			for(i=0u; i<AssetAcquisitionArray[session_handle].num_of_assets; i++)
			{
				ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_REQUESTED( AssetRequestDynamicDebugCounter,AssetAcquisitionArray[session_handle].instance_id_array[i]);
			}
			ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_TOT_REQUESTED( AssetRequestDynamicDebugCounter, AssetAcquisitionArray[session_handle].num_of_assets );
			status = SBM_JOB_AssetAcquisition_Request(SBMJobClientHandle,
													  SBMAssetAcquisitionSessionID,
													  AssetAcquisitionArray[session_handle].instance_id_array,
													  AssetAcquisitionArray[session_handle].num_of_assets);
			ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));


		}
		else
		{
			ATM_LOG_LOW_REPORT_1("No assets have been requested for session [%d]",
								 session_handle);
		}
		break;

    case ASSET_ACQUISITION_TYPE_CANCEL:
        ATM_LOG_LOW_REPORT_2("Going to call SBM_JOB_AssetAcquisition_Cancel with [%d] assets, session_handle [%d]",
                              AssetAcquisitionArray[session_handle].num_of_assets, session_handle);

        status = SBM_JOB_AssetAcquisition_Cancel(SBMJobClientHandle,
                                                 SBMAssetAcquisitionSessionID,
                                                 AssetAcquisitionArray[session_handle].instance_id_array,
                                                 AssetAcquisitionArray[session_handle].num_of_assets);
        ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
        break;

	default:
		ATM_LOG_ERROR_0("No such asset_acquisition type");
		break;
	}

	ATM_EXIT_POINT

	if (isValidState)
	{
		/*after calling SBM - free session*/
		FreeSession(&AssetAcquisitionArray[session_handle]);
	}

	status = (SYSTEM_STATUS_IS_OK(status)) ? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_CancelSession(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_CancelSession)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

	ATM_XERR_GO(session_handle<NUM_ASSET_ACQUISITION_TYPES);
	ATM_XERR_CHECK_RAISE_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED, status, ATMLIB_MPL_CONTENT_STATUS_NOT_READY);
	ATM_XERR_CHECK_RAISE_P(session_handle, AssetAcquisitionArray[session_handle].session_handle,
					       status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);

	ATM_LOG_LOW_REPORT_2("Cancel Asset_Acquisition or Asset_Cancellation. Type:[%d], session:[%d]",
						  AssetAcquisitionArray[session_handle].asset_acquisition_type, session_handle);

	FreeSession(&AssetAcquisitionArray[session_handle]);

	ATM_EXIT_POINT

	return status;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_AssetRequest(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle,
											  uint32_t instance_id)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_AssetRequest)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

	ATM_XERR_CHECK_RAISE_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED, status, ATMLIB_MPL_CONTENT_STATUS_NOT_READY);
	ATM_LOG_LOW_REPORT_2("Adding instance_id [%d], session_handle [%d]", instance_id, session_handle);
	status = AddInstanceToAssetSessionArray(session_handle, instance_id, ASSET_ACQUISITION_TYPE_REQUEST);

	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_CancelAssetRequest(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle,
													uint32_t instance_id)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_CancelAssetRequest)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

	ATM_XERR_CHECK_RAISE_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED, status, ATMLIB_MPL_CONTENT_STATUS_NOT_READY);
	ATM_LOG_LOW_REPORT_2("Canceling instance_id [%d], session_handle [%d]", instance_id, session_handle);
	status = AddInstanceToAssetSessionArray(session_handle, instance_id, ASSET_ACQUISITION_TYPE_CANCEL);

	ATM_EXIT_POINT
	return status;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_IsSessionFull(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle, uint32_t *pOutMaxAssetsAllowed, bool *pIsFull)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_IsSessionFull)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

	ATM_XERR_CHECK_RAISE(pIsFull != NULL, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(pOutMaxAssetsAllowed != NULL, status, ATM_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED, status, ATMLIB_MPL_CONTENT_STATUS_NOT_READY);
	ATM_XERR_CHECK_RAISE_P(session_handle, AssetAcquisitionArray[session_handle].session_handle,
					       status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);

	*pOutMaxAssetsAllowed = maxAssetsPerSession;
	if (AssetAcquisitionArray[session_handle].num_of_assets >= maxAssetsPerSession)
	{
		*pIsFull = true;
		ATM_LOG_LOW_REPORT_1("Asset acquisition array for session_handle [%d] is full", session_handle);
	}

	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_GetMaxAssetsAllowed(uint32_t *pOutMaxAssetsAllowed)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_GetMaxAssetsAllowed)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS;
	ATM_XERR_GO(pOutMaxAssetsAllowed != NULL);
	*pOutMaxAssetsAllowed = maxAssetsPerSession;
	status = ATMLIB_MPL_CONTENT_STATUS_OK;
	ATM_EXIT_POINT
	return status;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AssetAcquisitionInit(void)
{	/* TBD - error handling */
	ATM_DEBUG_DEFINE_FUNC(AssetAcquisitionInit)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
	SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE param_bag = SBM_JOB_ASSET_ACQUISITION_PARAMS_HANDLE_ILLEGAL;
	SYSTEMSTRING_Handle disk_quota_string = SYSTEMSTRING_NULL_HANDLE;
	uint32_t gcrid;
	uint32_t booking_polling_lookahead;
	uint32_t booking_polling_interval;
	uint32_t dummy = 0U;

	status = SBM_JOB_CreateClient (&SBMJobClientHandle);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = SBM_JOB_AssetAcquisition_CreateParams(&param_bag);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	/*get values - if not in config, use default value*/
	GetContentBookingValuesFromConfigFile(&gcrid, &booking_polling_lookahead, &booking_polling_interval);

	status = SBM_JOB_AssetAcquisition_SetIntegerParam(param_bag,
                                                      SBM_JOB_ASSET_ACQUISITION_PARAM_ID_GCRID,
													  gcrid);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = SBM_JOB_AssetAcquisition_SetIntegerParam(param_bag,
                                                      SBM_JOB_ASSET_ACQUISITION_PARAM_ID_BOOKING_SOURCE,
													  (uint32_t)PCAT_CAT_BOOKING_SOURCE_DYNAMIC);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = SBM_JOB_AssetAcquisition_SetIntegerParam(param_bag,
                                                      SBM_JOB_ASSET_ACQUISITION_PARAM_ID_TRANSPORT_TYPE,
													  (uint32_t)SBM_JOB_ASSET_ACQUISITION_TRANSPORT_TYPE_BDL);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = SBM_JOB_AssetAcquisition_SetIntegerParam(param_bag,
                                                      SBM_JOB_ASSET_ACQUISITION_PARAM_ID_BOOKING_POLLING_INTERVAL,
													  booking_polling_interval);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = SBM_JOB_AssetAcquisition_SetIntegerParam(param_bag,
                                                      SBM_JOB_ASSET_ACQUISITION_PARAM_ID_BOOKING_POLLING_LOOKAHEAD,
													  booking_polling_lookahead);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = SBM_JOB_AssetAcquisition_SetBooleanParam(param_bag,
                                                      SBM_JOB_ASSET_ACQUISITION_PARAM_ID_KEEP_STATUS,
                                                      true);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = SYSTEMSTRING_Create((const uint8_t *)"NDS_Dynamic",
							     (uint8_t)(strlen("NDS_Dynamic")),
							     SYSTEMSTRING_ENCODING_ISO_8859_1,
								 SYSTEMLANG_ISO639_any,
							     true,
							     &disk_quota_string);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = SBM_JOB_AssetAcquisition_SetStringParam(param_bag,
                                                     SBM_JOB_ASSET_ACQUISITION_PARAM_ID_DISK_QUOTA_NAME,
                                                     disk_quota_string);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = SBM_JOB_AssetAcquisition_SetIntegerParam(param_bag,
                                                      SBM_JOB_ASSET_ACQUISITION_PARAM_ID_PARTIAL_CHUNK_POLICY,
													  (uint32_t)PCAT_CAT_PARTIAL_CHUNK_POLICY_FULL);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = SBM_JOB_AssetAcquisition_SetIntegerParam(param_bag,
                                                      SBM_JOB_ASSET_ACQUISITION_PARAM_ID_RECORD_LED_POLICY,
													  (uint32_t)PCAT_CAT_RECORD_LED_POLICY_OFF);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = SBM_JOB_AssetAcquisition_InitSession(param_bag, SBMJobClientHandle, AssetAcquisitionEventCallback, dummy);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = SBM_JOB_AssetAcquisition_DestroyParams(param_bag);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CreateHandle(ATMLIB_MPL_CONTENT_SESSION_HANDLE * session_handle, ATMLIB_ASSET_ACQUISITION_TYPE acquisition_type)
{
    SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
    uint32_t i = 0U;

    while((i < (uint32_t)NUM_ASSET_ACQUISITION_TYPES) &&
          (AssetAcquisitionArray[i].session_handle != ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID))
    {
        i++;
    }
    if (i < (uint32_t)NUM_ASSET_ACQUISITION_TYPES)
    {
        AssetAcquisitionArray[i].session_handle = i;
        AssetAcquisitionArray[i].asset_acquisition_type = acquisition_type;
        *session_handle = AssetAcquisitionArray[i].session_handle;
    }
    else
    {
        status = ATMLIB_MPL_CONTENT_STATUS_OUT_OF_RESOURCES;
    }
    return status;
}

/*---------------------------------------------------------------------------*/
static void FreeSession(ASSET_ACQUISITION_SESSION * asset_acquisition_session)
{
	asset_acquisition_session->session_handle = ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID;
	asset_acquisition_session->num_of_assets = 0U;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS AddInstanceToAssetSessionArray(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle,
                                                                       uint32_t instance_id,
                                                                       ATMLIB_ASSET_ACQUISITION_TYPE type_request)
{
	ATM_DEBUG_DEFINE_FUNC(AddInstanceToAssetSessionArray)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
	uint32_t indx = 0U;

	ATM_XERR_CHECK_RAISE(session_handle < NUM_ASSET_ACQUISITION_TYPES,
						   status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);
                           
	ATM_XERR_CHECK_RAISE(type_request < NUM_ASSET_ACQUISITION_TYPES,
						   status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE_P(session_handle, AssetAcquisitionArray[session_handle].session_handle,
					       status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);

	AssetAcquisitionArray[session_handle].asset_acquisition_type = type_request;

	if (AssetAcquisitionArray[session_handle].num_of_assets < maxAssetsPerSession)
	{
		indx = AssetAcquisitionArray[session_handle].num_of_assets;
		AssetAcquisitionArray[session_handle].instance_id_array[indx] = instance_id;
		(AssetAcquisitionArray[session_handle].num_of_assets)++;
	}
	else
	{
		ATM_LOG_ERROR_1("Cannot request more instances - exceeded max:[%d]", maxAssetsPerSession);
		status = ATMLIB_MPL_CONTENT_STATUS_OUT_OF_RESOURCES;
	}

	ATM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static void GetContentBookingValuesFromConfigFile(uint32_t *gcrid,
												  uint32_t *booking_polling_lookahead,
												  uint32_t *booking_polling_interval)
{
	ATM_DEBUG_DEFINE_FUNC(GetContentBookingValuesFromConfigFile)
	SYSTEM_STATUS		status;
	SYSTEMCONFIG_HANDLE	file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	/* Open config file */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	if (SYSTEM_STATUS_IS_OK(status))
	{
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              CONTENT_CONFIG_FILE_SECTION_NAME,
											  "GCRID",
											  gcrid);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_WARNING_2("Unable to read section: %s, GCRID, status:[0x%x]. Using Default",
							  CONTENT_CONFIG_FILE_SECTION_NAME,  status);
			*gcrid = GCRID_DEFAULT_VALUE;
		}

		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              CONTENT_CONFIG_FILE_SECTION_NAME,
											  "BOOKING_POLLING_LOOKAHEAD",
											  booking_polling_lookahead);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_WARNING_2("Unable to read section: %s, BOOKING_POLLING_LOOKAHEAD, status:[0x%x]. Using Default",
							  CONTENT_CONFIG_FILE_SECTION_NAME,  status);
			*booking_polling_lookahead = ASSET_ACQUISITION_BOOKING_POLLING_LOOKAHEAD_DEFAULT;
		}

		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              CONTENT_CONFIG_FILE_SECTION_NAME,
											  "BOOKING_POLLING_INTERVAL",
											  booking_polling_interval);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_WARNING_2("Unable to read section:[%s], BOOKING_POLLING_INTERVAL, status:[0x%x]. Using Default",
							  CONTENT_CONFIG_FILE_SECTION_NAME,  status);
			*booking_polling_interval = ASSET_ACQUISITION_BOOKING_POLLING_INTERVAL_DEFAULT;
		}

		/* Close config file */
		status = SYSTEMCONFIG_CloseFile(file_handle);
		ATM_XDEBUG_CHECK_P(status, SYSTEMCONFIG_STATUS_OK);
	}
	else
	{
		ATM_LOG_WARNING_2("Unable to open atm config file:[%s], status:[0x%x]. Using Default", ATMLIB_CONFIG_FILE_NAME, status);
		*gcrid = GCRID_DEFAULT_VALUE;
		*booking_polling_lookahead = ASSET_ACQUISITION_BOOKING_POLLING_LOOKAHEAD_DEFAULT;
		*booking_polling_interval = ASSET_ACQUISITION_BOOKING_POLLING_INTERVAL_DEFAULT;
	}
}

/*****************************************************************************/
/***********************	Callbacks functions	  	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief  Callback function called when SBM is in PVR-ready state
    @return none
*/
static void PVRReadyStateListener(uint32_t user_data, SBM_USERBOOKING_READY_STATE ready_state)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(PVRReadyStateListener)

	/*if we've already called this function - jump*/
	ATM_XJMP_GO_P(IsAssetAcquistionInited, false);

	if  ((ready_state & SBM_USERBOOKING_READY_STATE_PVR) != 0U)
	{	/*  Notify when SBM is in PVRReadyState*/
		ReadyNotifyCB();
		IsAssetAcquistionInited = true;
	}

	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static void AssetAcquisitionEventCallback(SBM_JOB_ASSET_ACQUISITION_EVENT	    event,
                                          SBM_JOB_ASSET_ACQUISITION_EVENT_DATA *event_data,
                                          uint32_t							    userTag)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(AssetAcquisitionEventCallback)


	switch (event)
	{
	case SBM_JOB_ASSET_ACQUISITION_EVENT_INIT_SESSION:
		HandleAssetAcquisitionEventInitSession(event_data);
		break;

	case SBM_JOB_ASSET_ACQUISITION_EVENT_TERM_SESSION:
		HandleAssetAcquisitionEventTermSession(event_data);
		break;

	case SBM_JOB_ASSET_ACQUISITION_EVENT_BOOKED:
		ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_BOOKED(event_data->booked.upid);
		HandleAssetAcquisitionEventBooked(event_data);
		break;

	case SBM_JOB_ASSET_ACQUISITION_EVENT_DOWNLOADED:
		ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_COMPLETED1(event_data->booked.upid, 0U);
		HandleAssetAcquisitionEventDownloaded(event_data);
		break;


	case SBM_JOB_ASSET_ACQUISITION_EVENT_CANCELLED:
		HandleAssetAcquisitionEventCancelled(event_data);
		break;

	default:
		break;
		/*do nothing*/
	}

	/*print*/
	return;
} /*lint !e818 cannot be 'const' because prototype is not const*/


/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static void HandleAssetAcquisitionEventInitSession(const SBM_JOB_ASSET_ACQUISITION_EVENT_DATA *event_data)
/*---------------------------------------------------------------------------*/
{	/* TBD - error handling */
	ATM_DEBUG_DEFINE_FUNC(HandleAssetAcquisitionEventInitSession)

	ATM_LOG_LOW_REPORT_2("Asset acquisition session is inited. SessionID:[%d], status[0x%x]",
						  event_data->init.sessionId, event_data->init.status);
	ATM_XDEBUG_CHECK_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_REQUEST_ENABLED);
	ATM_XERR_GO(event_data->init.sessionId != SBM_JOB_ASSET_ACQUISITION_SESSION_ID_ILLEGAL);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(event_data->init.status));

	/*Now that we have asset_acquisition_ sessionID -> asset_acquisition is enabled*/
	SBMAssetAcquisitionSessionID = event_data->init.sessionId;
	AssetAcquisitionEnabledState = E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED;

	/*call AssetAcquisitionEnabledCB(), because now asset_acquisition is enabled, since we have the sessionID*/
	if (AssetAcquisitionEnabledCB != NULL)
	{
		AssetAcquisitionEnabledCB();
	}
	else
	{
		ATM_LOG_ERROR_0("AssetAcquisitionEnabledCB has not been registered");
	}

	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static void HandleAssetAcquisitionEventTermSession(const SBM_JOB_ASSET_ACQUISITION_EVENT_DATA *event_data)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleAssetAcquisitionEventTermSession)

	ATM_LOG_LOW_REPORT_0("Asset acquisition session is terminate.");
	ATM_XDEBUG_CHECK_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_REQUEST_DISABLED);
	AssetAcquisitionEnabledState = E_ASSET_ACQUISITION_ENABLED_STATE_DISABLED;
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static void HandleAssetAcquisitionEventBooked(const SBM_JOB_ASSET_ACQUISITION_EVENT_DATA *event_data)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleAssetAcquisitionEventBooked)
	/*check that session_id is same as the one we stored in Init*/
	ATM_XERR_GO_P(SBMAssetAcquisitionSessionID, event_data->booked.sessionId);
	ATM_LOG_LOW_REPORT_2("Notified that instance:[%d] has been booked. pcat_view_object_id:[%d].Nothing to be done",
						  event_data->booked.upid,
						  event_data->booked.bookingJobId);
	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static void HandleAssetAcquisitionEventDownloaded(const SBM_JOB_ASSET_ACQUISITION_EVENT_DATA *event_data)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleAssetAcquisitionEventDownloaded)
	/*check that session_id is same as the one we stored in Init*/
	ATM_XERR_GO_P(SBMAssetAcquisitionSessionID, event_data->booked.sessionId);
	/*currently - nothing to do with pcat_view_object_id*/
	ATM_LOG_LOW_REPORT_2("Notified that instance:[%d] has been downloaded. pcat_view_object_id:[%d]",
						  event_data->booked.upid,
						  event_data->booked.bookingJobId);

	if (AssetStateNotifyCB != NULL)
	{
		AssetStateNotifyCB(event_data->booked.upid, E_CONTENT_ASSET_ACQUISITION_STATE_AVAILABLE);
	}
	else
	{
		ATM_LOG_ERROR_0("AssetStateNotifyCB has not been registered");
	}

	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static void HandleAssetAcquisitionEventCancelled(const SBM_JOB_ASSET_ACQUISITION_EVENT_DATA *event_data)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleAssetAcquisitionEventCancelled)
	/*check that session_id is same as the one we stored in Init*/
	ATM_XERR_GO_P(SBMAssetAcquisitionSessionID, event_data->cancelled.sessionId);

	switch (event_data->cancelled.status)
	{
		case SBM_JOB_ASSET_ACQUISITION_CANCEL_STATUS_CANCELLED:
			/*nothing to do*/
			ATM_LOG_LOW_REPORT_1("Notified that instance:[%d] has been successfully cancelled",
								  event_data->cancelled.upid);
			break;

		case SBM_JOB_ASSET_ACQUISITION_CANCEL_STATUS_NOT_FOUND:
			/*nothing to do - print error*/
			ATM_LOG_ERROR_1("Notified that instance:[%d] was not found. Why did this happen???",
							event_data->cancelled.upid);
			break;

		case SBM_JOB_ASSET_ACQUISITION_CANCEL_STATUS_FAILURE:
			if (AssetStateNotifyCB != NULL)
			{
				AssetStateNotifyCB(event_data->cancelled.upid, E_CONTENT_ASSET_ACQUISITION_STATE_TO_BE_DEL);
			}
			else
			{
				ATM_LOG_ERROR_0("AssetStateNotifyCB has not been registered");
			}
			break;

		default:
			/*error*/
			break;
	}

	ATM_EXIT_POINT
	return;
}



