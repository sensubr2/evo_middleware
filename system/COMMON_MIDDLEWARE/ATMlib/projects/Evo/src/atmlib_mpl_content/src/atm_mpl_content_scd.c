/*****************************************************************************
*  Copyright (c) 2001  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DAI
*  Task/Module Name    :  ATM: API
*  File Name           :  atm_mpl_content_scd.c
*  Author              :  Abiyuth
*  Originated          :  22/01/21
*
*  Description         :  API function to trigger the asset booking & cancel and handle the dowloaded notifications
*
******************************************************************************/

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* system include files */
#include "atm_debug.h"
#include "atm_common.h"

/* project include files */
#include "atmlib_mpl_content.h"
#include "content_pcat.h"
#ifdef ENABLE_DIAG_BDL_PROBE
#include "diag_bdl_probe.h"
#endif /*ENABLE_DIAG_BDL_PROBE*/

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_asset_state_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#include "dai-acm-api.h"
#include "dai-daidb-api.h"
#include "dai-config.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @brief Defines needed for initialiazing an asset acquisition session in SBM  */
#define CONTENT_CONFIG_FILE_SECTION_NAME                        "ATM_MPL_CONTENT_CONFIGURATION"

/*default values in case we cannot retrieve them from the config file*/
#define DEFAULT_MAX_ASSET_ACQUISITION                             1500U
#define NUMBER_OF_PROPERTY_TO_BE_LISTEN                           1
/* Clientname used for xclient notifications  add */
#define ATM_CLIENT_NAME "ATM_CLIENT"

#define ATM_CONTENT_MEM_API_MemoryPoolHandle MEMMAN_API_MemoryPoolHandle
#define ATM_CONTENT_MEM_API_FreeStaticP MEMMAN_API_FreeStaticP
#define ATM_CONTENT_MEM_API_AllocStaticP MEMMAN_API_AllocStaticP
#define ATM_CONTENT_MEM_API_CallocStaticP MEMMAN_API_CallocStaticP

#define ATM_CONTENT_CONFIG_OpenFile SYSTEMCONFIG_OpenFile
#define ATM_CONTENT_CONFIG_GetIntegerValue SYSTEMCONFIG_GetIntegerValue
#define ATM_CONTENT_CONFIG_CloseFile SYSTEMCONFIG_CloseFile

/** @brief State of asset acquisition */
typedef enum ASSET_ACQUISITION_ENABLED_STATE_
{
    E_ASSET_ACQUISITION_ENABLED_STATE_DISABLED = 0U,        /* Asset acquisition disabled */
    E_ASSET_ACQUISITION_ENABLED_STATE_REQUEST_DISABLED,     /* Request disabled */
    E_ASSET_ACQUISITION_ENABLED_STATE_REQUEST_ENABLED,      /* Request enabled */
    E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED,              /* Asset acquisition enabled */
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

static uint32_t maxAssetsPerSession = 0U;

static ATM_CONTENT_MEM_API_MemoryPoolHandle  *pThreadMemPool = NULL;

static uint32_t atmMplContentInitCounter = 0U;
int   AssetRequestDynamicDebugCounter     = 0;

static DAIDB_API_CLIENT_HANDLE f_daidb_client_handle_atm = DAIDB_API_INVALID_HANDLE;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static DAI_SYSTEM_STATUS AssetAcquisitionInit(void);
static void FreeSession(ASSET_ACQUISITION_SESSION * asset_acquisition_session);
static void HandleAssetAcquisitionEventDownloaded(uint32_t upid);
static void HandleAssetAcquisitionEventInitSession(void);
static void HandleAssetAcquisitionEventCancelled(uint32_t  upid , DAI_SYSTEM_STATUS status);
static void HandleAssetAcquisitionEventBooked(uint32_t  upid,DAI_SYSTEM_STATUS status);
static DAI_SYSTEM_STATUS CreateHandle(ATMLIB_MPL_CONTENT_SESSION_HANDLE * session_handle, ATMLIB_ASSET_ACQUISITION_TYPE acquisition_type);
static void PVRReadyStateListener(uint32_t user_data);
static DAI_SYSTEM_STATUS AddInstanceToAssetSessionArray(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle,
                                                                       uint32_t instance_id,
                                                                       ATMLIB_ASSET_ACQUISITION_TYPE type_request);
static void HandleAssetAcquisitionEventDeleteAndRebook(uint32_t upid);
static DAI_DAIDB_STATUS AssetEventNotificationCallbackFromDB(DAIDB_API_NOTIFICATION_PAYLOAD *payload);
static void AssetEventNotificationCallbackFromACM(uint32_t  instance_id, E_ACM_ATM_NOTIFY_TYPE notify_type,DAI_SYSTEM_STATUS asset_state);
static char* GetDownloadStatusStr(_in_ E_ACM_CONTENT_STATUS download_Status);

ATM_DEFINE_LOGGING_ID
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************    API functions   ***********************/
/*****************************************************************************/

/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_Init(ATM_CONTENT_MEM_API_MemoryPoolHandle *pMemPool)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_Init)

    DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
    DAI_SYSTEM_STATUS temp_status;
    DAIDB_PROPERTY_NAMES *update_prop_list = NULL;
    DAI_CONFIG_HANDLE file_handle = DAI_CONFIG_HANDLE_INVALID;
    DAI_SYSTEM_STATUS stat = DAI_ACM_STATUS_FAILURE;
    uint32_t i;

    ATM_LOG_LOW_REPORT_0("Start");

    ATM_XERR_CHECK_RAISE_S((atmMplContentInitCounter == 0U), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    atmMplContentInitCounter++;
    pThreadMemPool = pMemPool;

    /* Open System config file To Read max Assets configuration*/
    status = ATM_CONTENT_CONFIG_OpenFile(SYSTEMCOMMON_CONFIG_FILE, &file_handle);
    ATM_XERR_GO_STR(DAI_SYSTEM_STATUS_IS_OK(status), "status", status);

    status = ATM_CONTENT_CONFIG_GetIntegerValue(file_handle,
            "MAX_BOOKING",
            "MAX_BOOKINGS_IN_NDS_DYNAMIC_QUOTA",
            &maxAssetsPerSession);

    ATM_LOG_LOW_REPORT_1("Config Max Assets Per Session: %d", maxAssetsPerSession);
    if ((!DAI_SYSTEM_STATUS_IS_OK(status)) || (maxAssetsPerSession == 0) || (maxAssetsPerSession > DEFAULT_MAX_ASSET_ACQUISITION) )
    {
        ATM_LOG_LOW_REPORT_0("Defaulting Max Assets Per Session");
        maxAssetsPerSession = DEFAULT_MAX_ASSET_ACQUISITION;
    }

    ATM_LOG_LOW_REPORT_1("Actual Max Assets Per Session: %d", maxAssetsPerSession);

    for(i=0U; i < NUM_ASSET_ACQUISITION_TYPES; i++)
    {
        AssetAcquisitionArray[i].instance_id_array = NULL;
        AssetAcquisitionArray[i].instance_id_array = ATM_CONTENT_MEM_API_CallocStaticP(
                pMemPool,
                maxAssetsPerSession,
                sizeof(uint32_t));
        ATM_XERR_CHECK_RAISE( AssetAcquisitionArray[i].instance_id_array != NULL, status, ATMLIB_MPL_CONTENT_STATUS_OUT_OF_RESOURCES);

        FreeSession(&AssetAcquisitionArray[i]);
    }

    /* Initialize global variables */
    ReadyNotifyCB             = NULL;
    AssetAcquisitionEnabledCB = NULL;
    AssetStateNotifyCB        = NULL;

    IsAssetAcquistionInited = false;
    AssetAcquisitionEnabledState = E_ASSET_ACQUISITION_ENABLED_STATE_DISABLED;

    status = ATMLIB_MPL_CONTENT_PCAT_Init();
    ATM_XERR_GO_STR(DAI_SYSTEM_STATUS_IS_OK(status), "status", status);

    /*Register for Asset notifications */
    stat = DAI_DAIDB_API_RegisterClient("DAI_ATM", &f_daidb_client_handle_atm);
    ATM_XERR_CHECK_RAISE( stat == DAI_DAIDB_STATUS_OK, status, ATMLIB_MPL_CONTENT_STATUS_OUT_OF_RESOURCES);

    update_prop_list = malloc(sizeof(DAIDB_PROPERTY_NAMES)*1);
    update_prop_list[0] = DAIDB_PROPERTY_CONTENT_STATUS;

    stat = DAI_DAIDB_API_RegisterNotificationListener(DAIDB_DB_NAME_DAIDB,
                                            f_daidb_client_handle_atm,
                                            AssetEventNotificationCallbackFromDB,
                                            DAIDB_API_NOTIFICATION_TYPE_UPDATE|DAIDB_API_NOTIFICATION_TYPE_DELETE|DAIDB_API_NOTIFICATION_TYPE_INSERT,
                                            1,
                                            update_prop_list);
    ATM_XERR_CHECK_RAISE( stat == DAI_DAIDB_STATUS_OK, status, ATMLIB_MPL_CONTENT_STATUS_OUT_OF_RESOURCES);

    stat = DAI_ACM_RegisterAssetNotifyCallback(AssetEventNotificationCallbackFromACM);
    ATM_XERR_CHECK_RAISE( stat == DAI_ACM_STATUS_OK, status, ATMLIB_MPL_CONTENT_STATUS_OUT_OF_RESOURCES);

    ATM_EXIT_POINT
        if (file_handle != DAI_CONFIG_HANDLE_INVALID)
        {
            temp_status = ATM_CONTENT_CONFIG_CloseFile(file_handle);
            status = (DAI_SYSTEM_STATUS_IS_OK(status)) ? temp_status : status;
        }

    status = (DAI_SYSTEM_STATUS_IS_OK(status)) ? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
    ATM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_Term)
        DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
    uint32_t i;

    ATM_LOG_LOW_REPORT_0("Start");

    ATM_XERR_CHECK_RAISE_S((atmMplContentInitCounter == 1U), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
    atmMplContentInitCounter--;

    /* (1) delete clients,  but ignore return status */
    /* (2) term API's, but ignore return status */
    /* (3) clean internal variables *1/ */
    AssetAcquisitionEnabledCB = NULL;
    AssetStateNotifyCB = NULL;
    IsAssetAcquistionInited = false;
    AssetAcquisitionEnabledState = E_ASSET_ACQUISITION_ENABLED_STATE_DISABLED;

    for(i = 0U; i < NUM_ASSET_ACQUISITION_TYPES; i++)
    {
        if (AssetAcquisitionArray[i].instance_id_array != NULL)
        {
            status = ATM_CONTENT_MEM_API_FreeStaticP(pThreadMemPool, AssetAcquisitionArray[i].instance_id_array);
            ATM_XERR_GO_STR(DAI_SYSTEM_STATUS_IS_OK(status), "status", status);
        }
    }

    DAI_DAIDB_API_UnRegisterClient(f_daidb_client_handle_atm);

    /*TBD - should this be here???? term API with PCAT*/
    status = ATMLIB_MPL_CONTENT_PCAT_Term();
    ATM_XERR_GO_STR(DAI_SYSTEM_STATUS_IS_OK(status), "status", status);

    ATM_EXIT_POINT
        status = (DAI_SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
    return status;
    ATM_LOG_FN_EXIT(status);
}


/*****************************************************************************/
/***********************Private functions ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static void FreeSession(ASSET_ACQUISITION_SESSION * asset_acquisition_session)
{
    asset_acquisition_session->session_handle = ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID;
    asset_acquisition_session->num_of_assets = 0U;
}

static DAI_SYSTEM_STATUS AddInstanceToAssetSessionArray(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle,
                                                                       uint32_t instance_id,
                                                                       ATMLIB_ASSET_ACQUISITION_TYPE type_request)
{
    ATM_DEBUG_DEFINE_FUNC(AddInstanceToAssetSessionArray)
    DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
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

static void HandleAssetAcquisitionEventDownloaded(uint32_t upid)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(HandleAssetAcquisitionEventDownloaded)
    /*currently - nothing to do with pcat_view_object_id*/

    ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_COMPLETED1(upid,0);

    if (AssetStateNotifyCB != NULL)
    {
        AssetStateNotifyCB(upid, E_CONTENT_ASSET_ACQUISITION_STATE_AVAILABLE);
    }
    else
    {
        ATM_LOG_ERROR_0("AssetStateNotifyCB has not been registered");
    }
    return;
}

static void HandleAssetAcquisitionEventDeleteAndRebook(uint32_t upid)
{
    ATM_DEBUG_DEFINE_FUNC(HandleAssetAcquisitionEventDeleteAndRebook)

    if (AssetStateNotifyCB != NULL)
    {
        AssetStateNotifyCB(upid, E_CONTENT_ASSET_ACQUISITION_STATE_TO_BE_DEL_AND_REBOOK);
    }
    else
    {
        ATM_LOG_ERROR_0("AssetStateNotifyCB has not been registered");
    }
    return;
}
/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static void HandleAssetAcquisitionEventBooked(uint32_t  upid,DAI_SYSTEM_STATUS status)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleAssetAcquisitionEventBooked)

    if(status == DAI_ACM_STATUS_OK)
    {
    	ATM_LOG_MIL_1("@upid:%u [booked]",upid);
    }
    else
    {
        ATM_LOG_MIL_1("@upid:%u [book failed]",upid);
    }
	return;
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static void HandleAssetAcquisitionEventCancelled(uint32_t  upid , DAI_SYSTEM_STATUS status)
{
    ATM_DEBUG_DEFINE_FUNC(HandleAssetAcquisitionEventCancelled)

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG     msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
    return;
    /*check that session_id is same as the one we stored in Init*/
    switch (status)
    {
        case DAI_ACM_STATUS_OK:
            /*nothing to do*/
            ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_CANCELLED(upid);
#ifdef ENABLE_DIAG_BDL_PROBE
            DIAG_LOG_BDL_PROBE_ASSET_CANCELLED(upid);
#endif /*ENABLE_DIAG_BDL_PROBE*/

#ifdef FEATURE_EMS_TEST_FRAME_WORK
            /*Set asset Cancel info in EMS*/
            EMS_SRV_Set_AssetInfo(upid,EMS_SRV_LDAI_ASSET_STATE_CANCELLED, E_CONTENT_ASSET_STATUS_UNAVAILABLE);

            if(EMS_SRV_Get_IsAssetVerificationRequested())
            {
            ATM_LOG_LOW_REPORT_1("Sending BDL ASSET CANCELLED Message to EMS for asset UPID=%u",upid);
            msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_ASSET_STATE;
            msg.info.ems_asset_state_info.asset_state = EMS_SRV_LDAI_ASSET_STATE_CANCELLED;
            msg.info.ems_asset_state_info.upid = upid;
            EMS_SRV_SendMessage(&msg);
            }
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/
            break;

        case DAI_ACM_STATUS_FAILURE:
            if (AssetStateNotifyCB != NULL)
            {
                AssetStateNotifyCB(upid, E_CONTENT_ASSET_ACQUISITION_STATE_TO_BE_DEL);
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

    return;
}
/************************************************************************
 * @brief Get download status string
 * @param[in] download_Status  status of download
 *
 * @retval None
 *
 ************************************************************************/
static char* GetDownloadStatusStr(_in_ E_ACM_CONTENT_STATUS download_Status)
{
    char *download_status_name = NULL;

    switch(download_Status)
    {
        case E_ACM_CONTENT_BOOKED:
            download_status_name = "Booked";
            break;

        case E_ACM_CONTENT_RECORDING:
            download_status_name = "Download Started";
            break;

        case E_ACM_CONTENT_DOWNLOADED:
            download_status_name = "Downloaded";
            break;

        case E_ACM_CONTENT_FAILED:
            download_status_name = "Download Failed";
            break;

        case E_ACM_CONTENT_PARTIAL:
            download_status_name = "Partial Download";
            break;

        default:
            download_status_name = "Invalid";
            break;
    }

    return download_status_name;
}
/*****************************************************************************/
/***********************Callbacks functions   ***********************/
/*****************************************************************************/
/************************************************************************
 * @brief Listener to moniter the book and cancel request status which is triggered by ATM
 * @param[in] instance_id  UPID ID
 * @param[in] asset_state  book/cancel request status
 *
 * @retval None
 *
 ************************************************************************/
static void AssetEventNotificationCallbackFromACM(uint32_t  instance_id, E_ACM_ATM_NOTIFY_TYPE notify_type,DAI_SYSTEM_STATUS asset_state)
{
    ATM_DEBUG_DEFINE_FUNC(AssetEventNotificationCallbackFromACM)

    ATM_LOG_LOW_REPORT_1("notify_type:%d",notify_type);
    switch(notify_type)
    {
        case E_ACM_ATM_NOTIFY_BOOKING_STATUS:
            HandleAssetAcquisitionEventBooked(instance_id,asset_state);
            break;
        case E_ACM_ATM_NOTIFY_CANCEL_STATUS:
            HandleAssetAcquisitionEventCancelled(instance_id,asset_state);
            break;
        default:
            ATM_LOG_ERROR_1("****NOTIFICATION TYPE IS INVALID [type:%d]****",notify_type);
            break;
    }
    return;
}

/************************************************************************
 * @brief Listener to moniter the DB updates from DAIDB
 * @param[in] payload  DB data
 *
 * @retval None
 *
 ************************************************************************/
static DAI_DAIDB_STATUS AssetEventNotificationCallbackFromDB(DAIDB_API_NOTIFICATION_PAYLOAD *payload)
{
    DAIDB_UPDATE_INFO update_payload = {{0}};
    DAIDB_DELETE_INFO delete_payload = {0};
    DAIDB_INSERT_INFO insert_payload = {0};
    DAI_DAIDB_STATUS status = DAI_DAIDB_STATUS_OK;
    int i =0 ;

    ATM_DEBUG_DEFINE_FUNC(AssetEventNotificationCallbackFromDB)

    if(payload != NULL)
    {
        ATM_LOG_LOW_REPORT_1("notify_type:%d",payload->type);
        switch(payload->type)
        {
            case DAIDB_API_NOTIFICATION_TYPE_UPDATE:
                update_payload = payload->payload.update_info;
                ATM_LOG_LOW_REPORT_1("[num_props_updated:%d]",update_payload.num_props_updated);
                for (i=0; i<update_payload.num_props_updated; i++)
                {
                    if(DAIDB_PROPERTY_CONTENT_STATUS == update_payload.prop_list[i])
                    {
                        ATM_LOG_MIL_2("@upid:%u [%s]",update_payload.upid,
                                        GetDownloadStatusStr(update_payload.db_record.content_status));
                        if(update_payload.db_record.content_status == E_ACM_CONTENT_DOWNLOADED)
                        {
                           HandleAssetAcquisitionEventDownloaded(update_payload.upid);
                        }
                    }
                    else
                    {
                        ATM_LOG_ERROR_1("INVALID PROPERTY IS NOTIFIED [property_id:%d]",update_payload.prop_list[i]);
                    }
                }
                break;
            case DAIDB_API_NOTIFICATION_TYPE_INSERT:
                insert_payload = payload->payload.insert_info;
                ATM_LOG_LOW_REPORT_1("@upid:%u [Inserted to DB]",insert_payload.upid);
                break;
            case DAIDB_API_NOTIFICATION_TYPE_DELETE:
                delete_payload = payload->payload.delete_info;
                ATM_LOG_MIL_1("@upid:%u [Deleted & To be Rebook]",delete_payload.upid);
                HandleAssetAcquisitionEventDeleteAndRebook(delete_payload.upid);
                break;
            default:
                ATM_LOG_ERROR_1("****NOTIFICATION TYPE IS INVALID [type:%d]****",payload->type);
                break;
        }
    }

    return status;
}

DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_PvrState(ATM_MPL_CONTENT_NOTIFY_READY notify_func)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_PvrState)
    DAI_SYSTEM_STATUS   status = ATMLIB_MPL_CONTENT_STATUS_OK;

    ATM_LOG_LOW_REPORT_0("Start");
    ATM_XERR_CHECK_RAISE(notify_func != NULL, status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);

    ReadyNotifyCB = notify_func;
    ATM_XERR_GO_STR(DAI_SYSTEM_STATUS_IS_OK(status), "status", status);

    /* It is assumed here that ATMLIB_MPL_CONTENT_PvrState call will be made only once */
    /* the box is in pvr mode, hence invoking the callback function right here */

    PVRReadyStateListener(0U);

    ATM_EXIT_POINT
    status = (DAI_SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
    return status;
}

/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_EnableAssetAcquisition(ATMLIB_MPL_CONTENT_NOTIFY_ASSET_ACQUISITION_ENABLED notify_func_enabled,
                                                        ATMLIB_MPL_CONTENT_NOTIFY_ASSET_STATE               notify_func_asset_state)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_EnableAssetAcquisition)
    DAI_SYSTEM_STATUS   status = ATMLIB_MPL_CONTENT_STATUS_OK;

    ATM_LOG_LOW_REPORT_0("Start");
    ATM_XERR_CHECK_RAISE(notify_func_enabled != NULL, status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE(notify_func_asset_state != NULL, status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE(AssetStateNotifyCB == NULL, status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);

    ATM_XDEBUG_CHECK_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_DISABLED);

    AssetAcquisitionEnabledCB = notify_func_enabled;
    AssetStateNotifyCB = notify_func_asset_state;

    AssetAcquisitionEnabledState = E_ASSET_ACQUISITION_ENABLED_STATE_REQUEST_ENABLED;
    status = AssetAcquisitionInit();
    ATM_XERR_GO_STR(DAI_SYSTEM_STATUS_IS_OK(status), "status", status);

    ATM_EXIT_POINT
    status = (DAI_SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
    ATM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_DisableAssetAcquisition(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_DisableAssetAcquisition)
    DAI_SYSTEM_STATUS   status;

    ATM_LOG_LOW_REPORT_0("Start");
    ATM_XDEBUG_CHECK_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED);

    AssetAcquisitionEnabledState = E_ASSET_ACQUISITION_ENABLED_STATE_REQUEST_DISABLED;

    AssetAcquisitionEnabledCB = NULL;
    AssetStateNotifyCB = NULL;

    ATM_LOG_LOW_REPORT_0("Disabled Asset Acquisition");

    status = ATMLIB_MPL_CONTENT_STATUS_OK;
    ATM_LOG_FN_EXIT(status);

    AssetAcquisitionEnabledState = E_ASSET_ACQUISITION_ENABLED_STATE_DISABLED;

    return status;
}

/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_StartSession(ATMLIB_MPL_CONTENT_SESSION_HANDLE * session_handle, ATMLIB_ASSET_ACQUISITION_TYPE acquisition_type)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_StartSession)
        DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

    ATM_XERR_CHECK_RAISE_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED, status, ATMLIB_MPL_CONTENT_STATUS_NOT_READY);
    ATM_XERR_CHECK_RAISE(session_handle!=NULL, status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);

    status = CreateHandle(session_handle, acquisition_type);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);
    ATM_LOG_LOW_REPORT_1("Session started. session_handle [%d]", *session_handle);

    ATM_EXIT_POINT
        return status;
}

/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_EndSession(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_EndSession)
        DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
    uint32_t i=0u;
    bool isValidState = false;

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG     msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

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
                ATM_LOG_LOW_REPORT_2("Going to call DAI_ACM_API_BookingRequest with [%d] assets, session_handle [%d]",
                        AssetAcquisitionArray[session_handle].num_of_assets, session_handle);

                AssetRequestDynamicDebugCounter++;
                for(i=0u; i<AssetAcquisitionArray[session_handle].num_of_assets; i++)
                {
                    ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_REQUESTED( AssetRequestDynamicDebugCounter,AssetAcquisitionArray[session_handle].instance_id_array[i]);
#ifdef ENABLE_DIAG_BDL_PROBE
                    DIAG_LOG_BDL_PROBE_ASSET_REQUESTED(AssetAcquisitionArray[session_handle].instance_id_array[i]);
#endif /*ENABLE_DIAG_BDL_PROBE*/

#ifdef FEATURE_EMS_TEST_FRAME_WORK
                    /*Set asset request info in EMS*/
                    EMS_SRV_Set_AssetInfo(AssetAcquisitionArray[session_handle].instance_id_array[i],EMS_SRV_LDAI_ASSET_STATE_REQUESTED, E_CONTENT_ASSET_STATUS_UNAVAILABLE);
                    if(EMS_SRV_Get_IsAssetVerificationRequested())
                    {
                    ATM_LOG_LOW_REPORT_1("Sending BDL ASSET REQUESTED Message to EMS for asset UPID=%u",AssetAcquisitionArray[session_handle].instance_id_array[i]);
                    msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_ASSET_STATE;
                    msg.info.ems_asset_state_info.asset_state = EMS_SRV_LDAI_ASSET_STATE_REQUESTED;
                    msg.info.ems_asset_state_info.upid = AssetAcquisitionArray[session_handle].instance_id_array[i];
                    EMS_SRV_SendMessage(&msg);
                    }
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

                }
                ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_TOT_REQUESTED( AssetRequestDynamicDebugCounter, AssetAcquisitionArray[session_handle].num_of_assets );
                status = DAI_ACM_API_BookingRequest(AssetAcquisitionArray[session_handle].instance_id_array,AssetAcquisitionArray[session_handle].num_of_assets);
                ATM_XERR_CHECK_RAISE( DAI_SYSTEM_STATUS_IS_OK(status), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

            }
            else
            {
                ATM_LOG_LOW_REPORT_1("No assets have been requested for session [%d]",
                        session_handle);
            }
            break;

        case ASSET_ACQUISITION_TYPE_CANCEL:
            ATM_LOG_LOW_REPORT_2("Going to call Cancel_Assets with [%d] assets, session_handle [%d]",
                    AssetAcquisitionArray[session_handle].num_of_assets, session_handle);

            for(i=0u; i<AssetAcquisitionArray[session_handle].num_of_assets; i++)
            {
                status =  DAI_ACM_API_CancelRequest(AssetAcquisitionArray[session_handle].instance_id_array[i]);
                ATM_XERR_GO(DAI_SYSTEM_STATUS_IS_OK(status));
            }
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

    status = (DAI_SYSTEM_STATUS_IS_OK(status)) ? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
    return status;

}

/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_CancelSession(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_CancelSession)
    DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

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
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_AssetRequest(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle,
                                              uint32_t instance_id)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_AssetRequest)
    DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

    ATM_XERR_CHECK_RAISE_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED, status, ATMLIB_MPL_CONTENT_STATUS_NOT_READY);
    ATM_LOG_LOW_REPORT_2("Adding instance_id [%d], session_handle [%d]", instance_id, session_handle);
    status = AddInstanceToAssetSessionArray(session_handle, instance_id, ASSET_ACQUISITION_TYPE_REQUEST);

    ATM_EXIT_POINT
    return status;

}

/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_CancelAssetRequest(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle,
                                                    uint32_t instance_id)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_CancelAssetRequest)
    DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

    ATM_XERR_CHECK_RAISE_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_ENABLED, status, ATMLIB_MPL_CONTENT_STATUS_NOT_READY);
    ATM_LOG_LOW_REPORT_2("Canceling instance_id [%d], session_handle [%d]", instance_id, session_handle);
    status = AddInstanceToAssetSessionArray(session_handle, instance_id, ASSET_ACQUISITION_TYPE_CANCEL);

    ATM_EXIT_POINT
    return status;
}
/*===========================================================================*/
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_IsSessionFull(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle, uint32_t *pOutMaxAssetsAllowed, bool *pIsFull)
{

    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_IsSessionFull)
    DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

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
DAI_SYSTEM_STATUS ATMLIB_MPL_CONTENT_GetMaxAssetsAllowed(uint32_t *pOutMaxAssetsAllowed)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_GetMaxAssetsAllowed)
    DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS;
    ATM_XERR_GO(pOutMaxAssetsAllowed != NULL);
    *pOutMaxAssetsAllowed = maxAssetsPerSession;
    status = ATMLIB_MPL_CONTENT_STATUS_OK;
    ATM_EXIT_POINT
    return status;
}

static DAI_SYSTEM_STATUS AssetAcquisitionInit(void)
{

    ATM_DEBUG_DEFINE_FUNC(AssetAcquisitionInit)

    DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

    HandleAssetAcquisitionEventInitSession();

    status = (DAI_SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;

    ATM_LOG_FN_EXIT(status);
    return status;
}

static void HandleAssetAcquisitionEventInitSession(void)
/*---------------------------------------------------------------------------*/
{/* TBD - error handling */
    ATM_DEBUG_DEFINE_FUNC(HandleAssetAcquisitionEventInitSession)

    ATM_XDEBUG_CHECK_P(AssetAcquisitionEnabledState, E_ASSET_ACQUISITION_ENABLED_STATE_REQUEST_ENABLED);

    /*Now that we have asset_acquisition_ sessionID -> asset_acquisition is enabled*/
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

    return;
}

static DAI_SYSTEM_STATUS CreateHandle(ATMLIB_MPL_CONTENT_SESSION_HANDLE * session_handle, ATMLIB_ASSET_ACQUISITION_TYPE acquisition_type)
{
    DAI_SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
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
static void PVRReadyStateListener(uint32_t user_data)
{
    ATM_DEBUG_DEFINE_FUNC(PVRReadyStateListener)

        /*if we've already called this function - jump*/
    ATM_XJMP_GO_P(IsAssetAcquistionInited, false);
    ReadyNotifyCB();
    IsAssetAcquistionInited = true;

    ATM_EXIT_POINT
    return;
}
