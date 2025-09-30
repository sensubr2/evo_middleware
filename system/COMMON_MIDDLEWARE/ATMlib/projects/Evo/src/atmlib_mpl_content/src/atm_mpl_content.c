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
#ifdef ENABLE_DIAG_BDL_PROBE
#include "diag_bdl_probe.h"
#endif /*ENABLE_DIAG_BDL_PROBE*/

#include "xtv1_037.h"
#include "xtvtypes.h"
#include "bdlmgr_common.h"
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "xdb.h"
#include "xinfo.h"
#include "x37_ctlg.h"

#include "ctlg.h"
#include "asp_mpl.h"
#include "saevtb_sqlite.h"
#include "saevtb_booking.h"

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_asset_state_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/** @brief Defines needed for initialiazing an asset acquisition session in SBM  */
#define CONTENT_CONFIG_FILE_SECTION_NAME          "ATM_MPL_CONTENT_CONFIGURATION"

/*default values in case we cannot retrieve them from the config file*/
#define GCRID_DEFAULT_VALUE                                       0x10003U
#define ASSET_ACQUISITION_BOOKING_POLLING_INTERVAL_DEFAULT        900U      /*in seconds = 15m*/
#define ASSET_ACQUISITION_BOOKING_POLLING_LOOKAHEAD_DEFAULT       3600U     /*in seconds =  1h*/
#define DEFAULT_MAX_ASSET_ACQUISITION                             1500U

/* Clientname used for xclient notifications  add */
#define ATM_CLIENT_NAME "ATM_CLIENT"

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

static MEMMAN_API_MemoryPoolHandle  *pThreadMemPool = NULL;

static uint32_t atmMplContentInitCounter = 0U;
int   AssetRequestDynamicDebugCounter     = 0;

static XCLIENT_ID xtv_client_ID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS AssetAcquisitionInit(void);
static void FreeSession(ASSET_ACQUISITION_SESSION * asset_acquisition_session);
static void GetContentBookingValuesFromConfigFile(uint32_t *gcrid);
static XSTATUS ATM_XClientNotificationClBk(_in_ XCLIENT_ID client_id, _in_ XCLIENT_notifyParams *pNotifyParams);
static void HandleAssetAcquisitionEventDownloaded(XULONG upid);
static void HandleAssetAcquisitionEventInitSession(void);
static void HandleAssetAcquisitionEventCancelled(uint32_t  upid , SYSTEM_STATUS status);
static SYSTEM_STATUS CreateHandle(ATMLIB_MPL_CONTENT_SESSION_HANDLE * session_handle, ATMLIB_ASSET_ACQUISITION_TYPE acquisition_type);
static SYSTEM_STATUS Cancel_Assets(uint32_t *upids, uint32_t numberUpids);
static void PVRReadyStateListener(uint32_t user_data);
static SYSTEM_STATUS AddInstanceToAssetSessionArray(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle,
                                                                       uint32_t instance_id,
                                                                       ATMLIB_ASSET_ACQUISITION_TYPE type_request);
static void HandleAssetAcquisitionEventDeleteAndRebook(XULONG upid);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************    API functions   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_Init(MEMMAN_API_MemoryPoolHandle *pMemPool)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_Init)

    SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
    SYSTEM_STATUS temp_status;
    uint32_t i;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    XSTATUS stat = XSTATUS_OK;
    ASSET_ACQUISTION_STATUS  saevtb_status;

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
    ReadyNotifyCB             = NULL;
    AssetAcquisitionEnabledCB = NULL;
    AssetStateNotifyCB        = NULL;

    IsAssetAcquistionInited = false;
    AssetAcquisitionEnabledState = E_ASSET_ACQUISITION_ENABLED_STATE_DISABLED;

    status = ATMLIB_MPL_CONTENT_PCAT_Init();
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

    /*Register for xclient notifications */ 
    stat = XCLIENT_Add((XUCHAR*)ATM_CLIENT_NAME ,&xtv_client_ID);

    ATM_XERR_CHECK_RAISE( stat == XSTATUS_OK, status, ATMLIB_MPL_CONTENT_STATUS_OUT_OF_RESOURCES);

    stat = XCLIENT_Open(xtv_client_ID ,E_XCLIENT_NOTIFY_TYPE_FUNCTION, ATM_XClientNotificationClBk);

    ATM_XERR_CHECK_RAISE( stat == XSTATUS_OK, status, ATMLIB_MPL_CONTENT_STATUS_OUT_OF_RESOURCES);

    stat = XCLIENT_SetPropNumber (xtv_client_ID,E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS,
                                 (XULONG)( F_XCLIENT_MSG_GROUP_CATALOG_UPDATE |
                                    F_XCLIENT_MSG_GROUP_CATALOG_ADD|
                                    F_XCLIENT_MSG_GROUP_CATALOG_DELETE|
                                    F_XCLIENT_MSG_GROUP_BDL_EVENTS ));

    ATM_XERR_CHECK_RAISE( stat == XSTATUS_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    /* Initialize crid's assets acquisition module */ 
    saevtb_status = Saevtb_AssetAcquisition_Init();
    ATM_XERR_CHECK_RAISE( saevtb_status  == ASSET_ACQUISTION_STATUS_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    ATM_EXIT_POINT

        if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
        {
            temp_status = SYSTEMCONFIG_CloseFile(file_handle);
            status = (SYSTEM_STATUS_IS_OK(status)) ? temp_status : status;
        }

    status = (SYSTEM_STATUS_IS_OK(status)) ? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
    ATM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_Term)
        SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
    uint32_t i;
    XSTATUS xstat;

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
            status = MEMMAN_API_FreeStaticP(pThreadMemPool, AssetAcquisitionArray[i].instance_id_array);
            ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
        }
    }

    Saevtb_AssetAcquisition_Term();
    xstat = XCLIENT_Close(xtv_client_ID);
    ATM_XERR_CHECK_RAISE(xstat == XSTATUS_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    /*TBD - should this be here???? term API with PCAT*/
    status = ATMLIB_MPL_CONTENT_PCAT_Term();
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

    ATM_EXIT_POINT
        status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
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

static void GetContentBookingValuesFromConfigFile(uint32_t *gcrid)
{
    ATM_DEBUG_DEFINE_FUNC(GetContentBookingValuesFromConfigFile)
        SYSTEM_STATUS status;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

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

        /* Close config file */
        status = SYSTEMCONFIG_CloseFile(file_handle);
        ATM_XDEBUG_CHECK_P(status, SYSTEMCONFIG_STATUS_OK);
    }
    else
    {
        ATM_LOG_WARNING_2("Unable to open atm config file:[%s], status:[0x%x]. Using Default", ATMLIB_CONFIG_FILE_NAME, status);
        *gcrid = GCRID_DEFAULT_VALUE;
    }
    ATM_LOG_FN_EXIT(status);
}

static void HandleAssetAcquisitionEventDownloaded(XULONG upid)
/*---------------------------------------------------------------------------*/
{
   ASSET_ACQUISTION_STATUS status = ASSET_ACQUISTION_STATUS_OK;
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
    /* Callback function to CRID_Resolver in Core_4_0 where the temporary list of UPIDs for booking is maintained. */
    /* The UPID which is downloaded successfully should be removed from booking temporary list. */	
    status = Saevtb_AssetAcquisition_HandleEventDownloaded(upid);

    return;
}

static void HandleAssetAcquisitionEventDeleteAndRebook(XULONG upid)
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

static void HandleAssetAcquisitionEventCancelled(uint32_t  upid , SYSTEM_STATUS status)
{
    ATM_DEBUG_DEFINE_FUNC(HandleAssetAcquisitionEventCancelled)

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG     msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    /*check that session_id is same as the one we stored in Init*/
    switch (status)
    {
        case ATMLIB_MPL_CONTENT_STATUS_OK:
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

        case ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND:
            /*nothing to do - print error*/
            ATM_LOG_ERROR_1("Notified that instance:[%d] was not found. Why did this happen???",upid);
            break;

        case ATMLIB_MPL_CONTENT_STATUS_ERROR:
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
/*****************************************************************************/
/***********************Callbacks functions   ***********************/
/*****************************************************************************/


/* Call back function for ATM to XTV Communication */
static XSTATUS ATM_XClientNotificationClBk(_in_ XCLIENT_ID client_id, _in_ XCLIENT_notifyParams *pNotifyParams)
{

    ATM_DEBUG_DEFINE_FUNC(ATM_XClientNotificationClBk)
    XCATHANDLE cat_handle  = XCATHANDLE_ILLEGAL;
    XPROGRAM_ID prog_id    = XPROGRAM_ID_ILLEGAL;
    XPROGHANDLE proghandle = XPROGHANDLE_ILLEGAL;
    XULONG upid            = 0;
    XULONG current_status  = 0,event_status=0;
    XSTATUS stat           = XSTATUS_OK;
    XBOOL is_strategy_bdl  = XFALSE;
    SYSTEM_STATUS status   = ATMLIB_MPL_CONTENT_STATUS_OK;
    SAEVTB_ASSET_DOWNLOAD_FAIL_DATA saevtb_fail_data={0};
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG     msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */
    XBOOL is_keep = XTRUE;

    status  = ATMLIB_MPL_CONTENT_GetXcatHandle (&cat_handle);
    ATM_XERR_GO(status == ATMLIB_MPL_CONTENT_STATUS_OK);

    ATM_XERR_GO(pNotifyParams != NULL);

    if(pNotifyParams != NULL)
    {
        prog_id = pNotifyParams->identifier;
        /* If the search fails here, it is still not an error */
        stat = XCATALOG_FindById(cat_handle,&proghandle,prog_id);

        if(stat == XSTATUS_OK)
        {

        switch(pNotifyParams->reason)
        {
            case E_BDL_NOTIFY_REBOOK_ASSET:

                /* An explicit rebook request is received here*/
                stat = XCATALOG_GetPropNumber(cat_handle,proghandle, E_XCATALOG_PROP_UCRID, &upid);
                ATM_XERR_GO(stat == XSTATUS_OK);

                stat = XCATALOG_GetPropNumber(cat_handle, proghandle, E_XCATALOG_PROP_EVENT_STATUS,(XULONG *) &event_status);
                ATM_XERR_GO(stat == XSTATUS_OK);

                ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_DOWNLOAD_FAILED(prog_id,upid,event_status);
#ifdef ENABLE_DIAG_BDL_PROBE
                DIAG_LOG_BDL_PROBE_ASSET_STATE(upid,prog_id,"Download Failed");
#endif /*ENABLE_DIAG_BDL_PROBE*/

#ifdef FEATURE_EMS_TEST_FRAME_WORK
                if(EMS_SRV_Get_IsAssetVerificationRequested())
                {
                ATM_LOG_LOW_REPORT_1("Sending BDL ASSET FAILED Message to EMS for asset UPID=%u",upid);
                msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_ASSET_STATE;
                msg.info.ems_asset_state_info.asset_state = EMS_SRV_LDAI_ASSET_STATE_FAILED;
                msg.info.ems_asset_state_info.upid = upid;
                EMS_SRV_SendMessage(&msg);
                }
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

                saevtb_fail_data.upid = upid;
                /*currently passing cat handle from ATM MPL content layer, But ASP should have its own catalogue handle in future*/
                saevtb_fail_data.cat_handle = cat_handle;
                saevtb_fail_data.event_status = SAEVTB_ASSET_STAT_SUSPENDED;
                HandleAssetAcquisitionEventDownloadFailed(saevtb_fail_data);
                break;


            /* E_BDL_NOTIFY_SCHEDULE_UPDATED is raised when a bdl asset in suspended state is rebooked, and scheduling parameters */
            /* are updated for the existing record.This is treated similar to program_added notification only. */
            /* The fall through is intentional here */
            case E_BDL_NOTIFY_SCHEDULE_UPDATED:
            case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
                stat = XCATALOG_GetPropBool(cat_handle, proghandle,E_XCATALOG_PROP_STRATEGY_BDL,&is_strategy_bdl);
                ATM_XERR_GO(stat == XSTATUS_OK);

                if (is_strategy_bdl == XTRUE)
                {
                    stat = XCATALOG_GetPropNumber(cat_handle, proghandle, E_XCATALOG_PROP_UCRID, &upid);
                    ATM_XERR_GO(stat == XSTATUS_OK);
                    HandleAssetAcquisitionEventBooked(upid);
                    ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_BOOKED_1(prog_id,upid);
#ifdef ENABLE_DIAG_BDL_PROBE
                    DIAG_LOG_BDL_PROBE_ASSET_STATE(upid,prog_id,"Booked");
#endif /*ENABLE_DIAG_BDL_PROBE*/

#ifdef FEATURE_EMS_TEST_FRAME_WORK
                if(EMS_SRV_Get_IsAssetVerificationRequested())
                {
                ATM_LOG_LOW_REPORT_1("Sending BDL ASSET BOOKED Message to EMS for asset UPID=%u",upid);
                msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_ASSET_STATE;
                msg.info.ems_asset_state_info.asset_state = EMS_SRV_LDAI_ASSET_STATE_BOOKED;
                msg.info.ems_asset_state_info.upid = upid;
                EMS_SRV_SendMessage(&msg);
                }
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

                }
                break;

            case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:

                stat = XCATALOG_GetPropBool(cat_handle, proghandle,E_XCATALOG_PROP_STRATEGY_BDL,&is_strategy_bdl);
                ATM_XERR_GO(stat == XSTATUS_OK);
                if (is_strategy_bdl == XTRUE)
                {
                    if( pNotifyParams->result.unsigned_val == E_XCATALOG_PROP_BDL_MGR_STATUS)
                    {
                        stat   = XCATALOG_GetPropLong(cat_handle, proghandle, E_XCATALOG_PROP_BDL_MGR_STATUS, &current_status);
                        ATM_XERR_GO(stat == XSTATUS_OK);
                        if((current_status & BDLMGR_CE_STATUS_CONTENT_ACQUIRED) &&
                                (current_status & BDLMGR_CE_STATUS_IMPORT_SUCCEED))
                         {
                            stat = XCATALOG_GetPropNumber(cat_handle, proghandle, E_XCATALOG_PROP_UCRID, &upid);
                            ATM_XERR_GO(stat == XSTATUS_OK);
                            HandleAssetAcquisitionEventDownloaded(upid);
#ifdef ENABLE_DIAG_BDL_PROBE
                            DIAG_LOG_BDL_PROBE_ASSET_STATE(upid,prog_id,"Downloaded");
#endif /*ENABLE_DIAG_BDL_PROBE*/

#ifdef FEATURE_EMS_TEST_FRAME_WORK
                            if(EMS_SRV_Get_IsAssetVerificationRequested())
                            {
                            ATM_LOG_LOW_REPORT_1("Sending BDL ASSET DOWNLOADED Message to EMS for asset UPID=%u",upid);
                            msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_ASSET_STATE;
                            msg.info.ems_asset_state_info.asset_state = EMS_SRV_LDAI_ASSET_STATE_DOWNLOADED;
                            msg.info.ems_asset_state_info.upid = upid;
                            EMS_SRV_SendMessage(&msg);
                            }
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

                        }
                    }
                    else if( pNotifyParams->result.unsigned_val == E_XCATALOG_PROP_EVENT_STATUS)
                    {
                        stat = XCATALOG_GetPropNumber(cat_handle, proghandle, E_XCATALOG_PROP_EVENT_STATUS,(XULONG *) &event_status);
                        ATM_XERR_GO(stat == XSTATUS_OK);

                        if((event_status == E_XEVENT_STAT_SUSPENDED_RECORDING) ||(event_status == E_XEVENT_STAT_FAILED_RECORDING))
                        {
                            stat = XCATALOG_GetPropNumber(cat_handle,proghandle, E_XCATALOG_PROP_UCRID, &upid);
                            ATM_XERR_GO(stat == XSTATUS_OK);

                            ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_DOWNLOAD_FAILED(prog_id,upid,event_status);
#ifdef ENABLE_DIAG_BDL_PROBE
                            DIAG_LOG_BDL_PROBE_ASSET_STATE(upid,prog_id,(event_status==E_XEVENT_STAT_SUSPENDED_RECORDING?"Download Suspended":"Download Failed"));
#endif /*ENABLE_DIAG_BDL_PROBE*/

#ifdef FEATURE_EMS_TEST_FRAME_WORK
                            if(EMS_SRV_Get_IsAssetVerificationRequested())
                            {
                            ATM_LOG_LOW_REPORT_2("Sending BDL ASSET %s Message to EMS for asset UPID=%u",
                                                  event_status==E_XEVENT_STAT_SUSPENDED_RECORDING?"SUSPENDED":"FAILED",
                                                  upid);
                            msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_ASSET_STATE;
                            msg.info.ems_asset_state_info.asset_state = (event_status==E_XEVENT_STAT_SUSPENDED_RECORDING?(EMS_SRV_LDAI_ASSET_STATE_SUSPENDED):(EMS_SRV_LDAI_ASSET_STATE_FAILED));
                            msg.info.ems_asset_state_info.upid = upid;
                            EMS_SRV_SendMessage(&msg);
                            }
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

                            saevtb_fail_data.upid = upid;
                            /*currently passing cat handle from ATM MPL content layer, But ASP should have its own catalogue handle in future*/
                            saevtb_fail_data.cat_handle = cat_handle;
                            if(event_status == E_XEVENT_STAT_SUSPENDED_RECORDING)
                            {
                                saevtb_fail_data.event_status = SAEVTB_ASSET_STAT_SUSPENDED;
                            }
                            else if(event_status == E_XEVENT_STAT_FAILED_RECORDING)
                            {
                                saevtb_fail_data.event_status = SAEVTB_ASSET_STAT_FAILED;
                            }
                            HandleAssetAcquisitionEventDownloadFailed(saevtb_fail_data);
                        }
                    }
                    else if( pNotifyParams->result.unsigned_val == E_XCATALOG_PROP_KEEP)
                    {
                        stat = XCATALOG_GetPropNumber(cat_handle, proghandle, E_XCATALOG_PROP_EVENT_STATUS,(XULONG *) &event_status);
                        ATM_XERR_GO(stat == XSTATUS_OK);

                        stat = XCATALOG_GetPropBool(cat_handle, proghandle,E_XCATALOG_PROP_KEEP,&is_keep);
                        ATM_XERR_GO(stat == XSTATUS_OK);

                        if(event_status == E_XEVENT_STAT_RECORDED && is_keep == XTRUE)
                        {
                            stat = XCATALOG_GetPropNumber(cat_handle,proghandle, E_XCATALOG_PROP_UCRID, &upid);
                            ATM_XERR_GO(stat == XSTATUS_OK);

                            HandleAssetAcquisitionEventDownloaded(upid);
                        }
                    }
                }
                break;
            case E_XCATALOG_NOTIFY_PROGRAM_DELETED:

                stat = XCATALOG_GetPropBool(cat_handle, proghandle,E_XCATALOG_PROP_STRATEGY_BDL,&is_strategy_bdl);
                ATM_XERR_GO(stat == XSTATUS_OK);

                if (is_strategy_bdl == XTRUE)
                {
                    stat = XCATALOG_GetPropNumber(cat_handle, proghandle, E_XCATALOG_PROP_UCRID, &upid);
                    ATM_XERR_GO(stat == XSTATUS_OK);
                    ATM_LOG_MIL_DYNAMIC_RECORD_ASSET_BOOKING_REMOVED(prog_id,upid);
#ifdef ENABLE_DIAG_BDL_PROBE
                    DIAG_LOG_BDL_PROBE_ASSET_STATE(upid,prog_id,"Deleted");
#endif /*ENABLE_DIAG_BDL_PROBE*/

#ifdef FEATURE_EMS_TEST_FRAME_WORK
                    if(EMS_SRV_Get_IsAssetVerificationRequested())
                    {
                        ATM_LOG_LOW_REPORT_1("Sending BDL ASSET DELETED Message to EMS for asset UPID=%u",upid);
                    msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_ASSET_STATE;
                    msg.info.ems_asset_state_info.asset_state = EMS_SRV_LDAI_ASSET_STATE_DELETED;
                    msg.info.ems_asset_state_info.upid = upid;
                    EMS_SRV_SendMessage(&msg);
                    }
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

                    saevtb_fail_data.upid = upid;
                    saevtb_fail_data.event_status = SAEVTB_ASSET_STAT_REMOVED;
                    HandleAssetAcquisitionEventDownloadFailed(saevtb_fail_data);
/*TODO: Delete and rebook handling should be trigger only in case of disk conflict, 
which is initiated from ACM module. This handling should be applicable only for SCD based delivery*/
/*#ifdef ENABLE_DAI_SCD_ZAPPER
                    HandleAssetAcquisitionEventDeleteAndRebook(upid);
#endif */
                }
                break;

            default:
                /* Ignore other notifications */
                break;
        }
        }
    }
    ATM_EXIT_POINT
    /* return ok as the caller is not handling the error */
    return XSTATUS_OK;

}

SYSTEM_STATUS ATMLIB_MPL_CONTENT_PvrState(ATM_MPL_CONTENT_NOTIFY_READY notify_func)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_PvrState)
    SYSTEM_STATUS   status = ATMLIB_MPL_CONTENT_STATUS_OK;

    ATM_LOG_LOW_REPORT_0("Start");
    ATM_XERR_CHECK_RAISE(notify_func != NULL, status, ATMLIB_MPL_CONTENT_STATUS_INVALID_PARAMS);

    ReadyNotifyCB = notify_func;
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

    /* It is assumed here that ATMLIB_MPL_CONTENT_PvrState call will be made only once */
    /* the box is in pvr mode, hence invoking the callback function right here */

    PVRReadyStateListener(0U);

    ATM_EXIT_POINT
    status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_EnableAssetAcquisition(ATMLIB_MPL_CONTENT_NOTIFY_ASSET_ACQUISITION_ENABLED notify_func_enabled,
                                                        ATMLIB_MPL_CONTENT_NOTIFY_ASSET_STATE               notify_func_asset_state)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_EnableAssetAcquisition)
    SYSTEM_STATUS   status = ATMLIB_MPL_CONTENT_STATUS_OK;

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
    ATM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_DisableAssetAcquisition(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_DisableAssetAcquisition)
    SYSTEM_STATUS   status;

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
    ASSET_ACQUISTION_STATUS booking_status = ASSET_ACQUISTION_STATUS_OK;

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
                ATM_LOG_LOW_REPORT_2("Going to call Saevtb_AssetAcquisition_Request with [%d] assets, session_handle [%d]",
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

                booking_status =  Saevtb_AssetAcquisition_Request(AssetAcquisitionArray[session_handle].instance_id_array,AssetAcquisitionArray[session_handle].num_of_assets);
                ATM_XERR_CHECK_RAISE( booking_status == ASSET_ACQUISTION_STATUS_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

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

            status =  Cancel_Assets(AssetAcquisitionArray[session_handle].instance_id_array,AssetAcquisitionArray[session_handle].num_of_assets);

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

SYSTEM_STATUS ATMLIB_MPL_CONTENT_GetAssetState(unsigned long upid, ATMLIB_CONTENT_ASSET_STATE *asset_state)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_GetAssetState)

    SYSTEM_STATUS   status          = ATMLIB_MPL_CONTENT_STATUS_OK;
    XSTATUS         cat_status      = X_OK;
    XCATHANDLE      cat_handle      = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle     = XPROGHANDLE_ILLEGAL;
    XULONG          check_upid      = 0;
    XULONG          download_state  = 0;
    XEVENT_STATUS   event_status    = 0;
    XBOOL           is_strategy_bdl = XFALSE;
    XBOOL           is_keep         = XTRUE;

    /*Check ATM Mpl Content is Initialised*/
    ATM_XERR_CHECK_RAISE((atmMplContentInitCounter != 0U), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    status = ATMLIB_MPL_CONTENT_GetXcatHandle(&cat_handle);
    ATM_XERR_CHECK_RAISE((status == ATMLIB_MPL_CONTENT_STATUS_OK), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

    /*It's not a ERROR if UPID is not found in the catalog search
    Asset might have not added into catalog yet.(Either Asset is not Requested or not Booked)*/
    cat_status = XCATALOG_FindByUpid(cat_handle,&prog_handle,upid);
    if(cat_status != X_OK)
    {
        *asset_state = E_ATMLIB_CONTENT_ASSET_STATE_UNKNOWN;
        ATM_LOG_LOW_REPORT_1("Asset Not found in the catalog, UPID[%u]",upid);
        ATM_XJMP_GO_S(cat_status == X_OK);
    }

    /*Cross-Check the UPID and Program Handle*/
    cat_status = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_UCRID, &check_upid);
    ATM_XERR_CHECK_RAISE(cat_status == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
    ATM_XERR_CHECK_RAISE(upid == check_upid, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
    ATM_XERR_GO(upid == check_upid);

    /*Check the Asset is Cancelled or Deleted from Catalog.
    is_keep=FALSE --> Asset Deleted/Cancelled
    is_keep=TRUE  --> Asset is NOT Deleted/Cancelled*/
    cat_status = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_KEEP,&is_keep);
    ATM_XERR_CHECK_RAISE(cat_status == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
    if(is_keep == XFALSE)
    {
        /*The program is cancelled and deleted from catalog*/
        *asset_state = E_ATMLIB_CONTENT_ASSET_STATE_DELETED;
        ATM_LOG_LOW_REPORT_1("Asset_State[CANCELLED&DELETED] --> UPID[%u]",upid);
        ATM_XJMP_GO_S(is_keep != XFALSE);
    }

    /*Verify the Asset is BDL
    is_strategy_bdl=TRUE  --> BDL Asset
    is_strategy_bdl=FALSE --> NOT a BDL Asset*/
    cat_status = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_BDL,&is_strategy_bdl);
    ATM_XERR_CHECK_RAISE(cat_status == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
    if(is_strategy_bdl != XTRUE)
    {
        ATM_LOG_ERROR_1("Not a BDL Asset, UPID[%u]",upid);
        ATM_XJMP_GO_S(is_strategy_bdl == XTRUE);
    }

    /*Get the Current Asset State*/
    cat_status = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS,(XULONG *) &event_status);
    ATM_XERR_CHECK_RAISE(cat_status == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
    switch(event_status)
    {
        /*The program is scheduled to be recorded*/
        case E_XEVENT_STAT_RECORD:
            /*NOTE: There is no separate handling for Asset request in catalog.
              If asset is booked which means that the asset is requested*/
            *asset_state = E_ATMLIB_CONTENT_ASSET_STATE_BOOKED;
            ATM_LOG_LOW_REPORT_1("Asset_State[REQUESTED&BOOKED] --> UPID[%u]",upid);
            break;

        /*The program was recorded*/
        case E_XEVENT_STAT_RECORDED:
            cat_status = XCATALOG_GetPropLong(cat_handle, prog_handle, E_XCATALOG_PROP_BDL_MGR_STATUS, &download_state);
            ATM_XERR_CHECK_RAISE(cat_status == X_OK, status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
            if((download_state & BDLMGR_CE_STATUS_CONTENT_ACQUIRED)&&
               (download_state & BDLMGR_CE_STATUS_IMPORT_SUCCEED))
            {
                *asset_state = E_ATMLIB_CONTENT_ASSET_STATE_DOWNLOADED;
                ATM_LOG_LOW_REPORT_1("Asset_State[DOWNLOADED] --> UPID[%u]",upid);
            }
            break;

        /*The program failed to be recorded*/
        case E_XEVENT_STAT_FAILED_RECORDING:
            *asset_state = E_ATMLIB_CONTENT_ASSET_STATE_FAILED;
            ATM_LOG_LOW_REPORT_1("Asset_State[DOWNLOAD_FAILED] --> UPID[%u]",upid);
            break;

        /*The Program recording had been interrupted, content is temporarily unavailable*/
        case E_XEVENT_STAT_SUSPENDED_RECORDING:
            *asset_state = E_ATMLIB_CONTENT_ASSET_STATE_SUSPENDED;
            ATM_LOG_LOW_REPORT_1("Asset_State[SUSPENDED] --> UPID[%u]",upid);
            break;

        default:
            *asset_state = E_ATMLIB_CONTENT_ASSET_STATE_UNKNOWN;
            ATM_LOG_LOW_REPORT_1("Asset_State[UNKNOWN] --> UPID[%u]",upid);
            break;
    }

ATM_EXIT_POINT
    return status;
}

static SYSTEM_STATUS AssetAcquisitionInit(void)
{

    ATM_DEBUG_DEFINE_FUNC(AssetAcquisitionInit)

    SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
    uint32_t gcrid       = 0;

    /*get values - if not in config, use default value*/
    GetContentBookingValuesFromConfigFile(&gcrid);

    ASP_SetGroupCrid(gcrid);

    HandleAssetAcquisitionEventInitSession();

    status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;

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

static SYSTEM_STATUS Cancel_Assets(uint32_t *upids, uint32_t numberUpids)
{
    ATM_DEBUG_DEFINE_FUNC(Cancel_Assets)
    int i                  = 0;
    uint32_t upid            = 0;
    XPROGHANDLE proghandle = XPROGHANDLE_ILLEGAL;
    XSTATUS stat           = XSTATUS_OK;
    SYSTEM_STATUS status   = ATMLIB_MPL_CONTENT_STATUS_OK;
    XCATHANDLE cat_handle  = XCATHANDLE_ILLEGAL;
    ASSET_ACQUISTION_STATUS cancel_status;

    /*continue to delete from xcatalog*/
    status  = ATMLIB_MPL_CONTENT_GetXcatHandle (&cat_handle);

    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    for (i = 0; i < numberUpids ; i++) {

        upid = upids[i];

        /* Delete from crid's temporary list */
        cancel_status = Saevtb_AssetCancel_Request(upid);
        ATM_LOG_LOW_REPORT_1("Saevtb_AssetCancel_Request status : %d", cancel_status);

        switch(cancel_status)
        {

            /* If the return value is cancelled/not cancelled,check in xcatalog to see if the item is booked */
            /* The fallthrough is intentional */
            case ASSET_ACQUISTION_STATUS_CANCELLED:
                /* The asset was present in the temporary list maintained by crid */
                /* and was deleted from the temporary list */
            case ASSET_ACQUISTION_STATUS_NOT_CANCELLED:
                /* Asset is not present in the temporary list */
                /* search for the upid xcatalog */

                ATM_LOG_LOW_REPORT_0("Continuing to cancel from xcatalog ");

                stat = XCATALOG_FindByUpid(cat_handle,&proghandle,upid);

                if (stat == XSTATUS_OK) {
                    stat =  XCATALOG_SetPropNumber(cat_handle,proghandle,E_XCATALOG_PROP_KEEP,XFALSE);
                    status = (stat == XSTATUS_OK)?ATMLIB_MPL_CONTENT_STATUS_OK:ATMLIB_MPL_CONTENT_STATUS_ERROR;
                    ATM_LOG_LOW_REPORT_2("Cancel_Assets Deleted asset with prog_handle: %d,upid %d ", proghandle,upid);

                }
                else if (cancel_status == ASSET_ACQUISTION_STATUS_NOT_CANCELLED){
                    /* if the upid was not present in the temporary list and catalog, then this is an error */
                    status = ATMLIB_MPL_CONTENT_STATUS_ERROR;
                }
                break;
            default:
                ATM_LOG_LOW_REPORT_2("Unhandled error:%d  returned from Saevtb_AssetCancel_Request for upid:%d",cancel_status,upid);
        }

        HandleAssetAcquisitionEventCancelled(upid, status);
    }

    ATM_EXIT_POINT

    ATM_LOG_FN_EXIT(status);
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
