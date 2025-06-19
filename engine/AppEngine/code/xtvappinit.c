/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  XTV Application XTV init module                     *
*  File Name           :  XtvAppInit.c                                        *
*  Author              :  Ramaraj Bijur                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with XTV Init                     *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.7.1.2  $$Author:   dipankard  $$Date:   Jun 05 2007 00:37:04  $ *
*                                                                             *
******************************************************************************/

#include <string.h>
#include "type.h"
#include "device.h"

#include "xtv1_037.h"
#include "xt_t048.h"
#include "xsignup.h"
#include "deviceman.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif
#include "x37_init.h"

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
#include "pcdbif_rmd.h"
#endif

#if ((defined FEATURE_LIVE_DB_SUPPORT) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
#include "pcdbif.h"
#endif

#if defined(FEATURE_IP_PDL) || defined(FEATURE_SYNC_AND_GO)
#include "mspif.h"
#endif/* FEATURE_IP_PDL */

#include "apitype.h"
#include "apigui.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidld.h"
#include "apidev.h"
#include "apidbm.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "api_upnp.h"
#include "locator.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_PPVR_SUPPORT
#include "system_common.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#endif /* FEATURE_PPVR_SUPPORT */

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* LPS */
#include "lpsapi_xclient.h"
#include "lpsapi_init.h"
#include "lpsapi_common.h"
#include "lpsapi_event.h"
#include "lpsapi_book.h"
#include "lpsapi_xsetup.h"
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
#include "urcm.h"
#endif /* FEATURE_UNIFIED_CONFLICT_HANDLING */

/* AppEngine */
#include "appevent.h"
#include "appbase.h"
#include "purchase.h"
#include "xtvappengclient.h"
#include "dvbsim.h"
#include "xtvsim.h"
#include "stream.h"
#include "transportstream.h"
#include "istorage.h"
#include "onsim.h"
#include "dvbeim.h"
#include "xtveim.h"
#include "xtvcontrol.h"
#include "xtvrcm.h"
#include "corestubs.h"
#include "xtvsignup.h"
#include "xtvseries.h"
#include "system.h"
#include "pluggabledevice.h"
#include "xtvpluggabledevice.h"
#include "xtvappinit.h"
#include "parental.h"
#include "videoguard.h"
#include "streamstate.h"
#include "remotebook.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "context.h"
#include "dlna.h"
#include "xtvpush.h"
#if defined(FEATURE_IP_PDL) || defined(FEATURE_SYNC_AND_GO)
#include "session.h"
#endif/* FEATURE_IP_PDL */

#include "clientdef.h"

#ifdef FEATURE_UPNP_MEDIASERVER
#include "remoteaction.h"
#include "remotecdsaction.h"
#endif /* FEATURE_UPNP_MEDIASERVER */

/*For Logger*/
#include "applog.h"

#ifdef FEATURE_FOLDER_SUPPORT
#include "xtvtag.h"
#endif

#ifdef ENABLE_EMD_SUPPORT
#include "system_common.h"
#include "dp_db_planner.h"
#endif

#ifdef FEATURE_EVO12_TO_TWILITE_MIGRATION
#include "x37_ctlg.h"
#include "lpsapi_list.h"
#endif /* FEATURE_EVO12_TO_TWILITE_MIGRATION */

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_sanity_check_api.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)   EPGE_XTVAPPINIT_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef FEATURE_XTV_TWO_STEP_INIT

typedef struct _XTV_DEVICE_NOTIFICATION_INFO
    {
    BOOLEAN xtv_notified; /* This tells that either XTV send us a notification or not for initiate device validation */
    XULONG xtv_physical_handle;/*XTVPhysical device handle*/
/*Location type gives the information either this  device is either internal or external .
Depending on the device location , validation and notification to EPG is handled. */
        UBYTE location_type;
}XTV_DEVICE_NOTIFICATION_INFO;

/*structure to hold XTV device handle list information which required on boot up to check wheter
xtv has already send the device detect notification before engine gets initilized*/
typedef struct _XTV_DEVICE_LIST
{
    XTV_DEVICE_NOTIFICATION_INFO device[XDEVMAN_MAX_DEVICES] ;
        XUSHORT         list_size;
    }XTV_DEVICE_LIST;
#endif /*FEATURE_XTV_TWO_STEP_INIT */

#define APPENGINE_XCLIENT_MSG_GROUP     (~LPS_XCLIENT_MSG_GROUP)
static DEVICEMAN_CLIENT_HANDLE f_deviceman_handle = DEVICEMAN_CLIENT_HANDLE_INVALID;
static XCLIENT_ID f_xtv_client_id = XCLIENT_ILLEGAL_ID;

static LPS_CLIENT_ID f_appeng_lps_client_id = LPS_INVALID_CLIENT_ID;

#ifdef FEATURE_MR_DVR_SERVER
/* ARA module's Client ID */
static XLONG f_ara_client_id = XCLIENT_ILLEGAL_ID;
#endif

#ifdef FEATURE_XTV_TWO_STEP_INIT
/*Holds handle  which is return by XTV on registering Command Function */
static XDEVMAN_USER_HANDLE  f_command_user_handle;

/*XTV device handle list  which required on boot up to check wheter
xtv has already send the device detect notification before engine gets initilized */
static XTV_DEVICE_LIST f_xtv_device_list;
#endif/*FEATURE_XTV_TWO_STEP_INIT*/

#ifdef FEATURE_EVO12_TO_TWILITE_MIGRATION
#define  INVALID_TRANS_ID     (0)
typedef struct _XTV_SAMRmDirPL
{
    XCHAR dirPath[256];
} XTV_SAMRmDirPL;
#endif /* FEATURE_EVO12_TO_TWILITE_MIGRATION */

/*******************************************************************************************
                                STATIC FUNCTIONS
 *****************************************************************************************/

static XSTATUS RegisterAppEngineWithXCLIENT(void);

/*Callback function to get  notification(PVR, RCM, CATALOG and XDEVMEN notification) from XTV*/
static XSTATUS
    PSCServerToAppEngineNotificationClBk(_in_ XCLIENT_ID client_id,
        _in_ XCLIENT_notifyParams *notification_payload);

static XSTATUS AppEngineXTVBookingNotificationClbk(
    _in_ LPS_XTV_NOTIFY_PARAMS *notification_payload);

#ifndef ENABLE_UNIFIED_PLANNER_SUPPORT
static STATUS AppEngineLPSNotificationClbk(_in_ LPS_CLIENT_ID lps_client_id,
                                              _in_ LPS_EVENT_NOTIFY_PAYLOAD *payload,
                                              _in_ BOOLEAN is_propagate);
#endif

/*Callback function to get  DeviceMan notification from XTV*/
static void
    DevicemanToAppEngineNotificationClBk(void * client_data,
        XLONG event_data_1,XLONG event_data_2);

#ifdef FEATURE_MR_DVR_SERVER
/* Callbacl handler for ARA callbacks which self post the ARA
notification to engine stream module */
static XLONG AraToAppEngineClBk(XLONG eventGroup, void* payload);
#endif

#ifdef FEATURE_XTV_TWO_STEP_INIT
/*Callback function to get  state change notification(XINIT_STATE) from XTV*/
static XSTATUS
    XTVToAppEngineStateNotificationClBk(_in_ XINIT_STATE new_state,  _in_ XULONG use_data);

/*Callback function to get  PVR status notification(XINIT_PVR_STATUS) from XTV*/
static XSTATUS
    XTVToAppEnginePVRStatusNotificationClBk(_in_ XINIT_PVR_STATUS pvr_status, _in_ XULONG payload, _in_ XULONG user_data);

/*Callback function to get  Command Entering Mode notification from XTV*/
static XSTATUS
    XTVToAppEngineCommandEnteringModeClBk(_in_ XINIT_MODE_BITMASK mode,_in_ XULONG  user_data);

/*Function to initialize the setting with XTV */
static XSTATUS
    InitXtvSettings(void);

/*Function to initialize the booking module for a new system state */
static XSTATUS
    InitializeBooking(ENGINE_SYSTEM_STATE state);

/*Function to uninitialize the booking module for existing system state */
static XSTATUS
    UnInitializeBooking(ENGINE_SYSTEM_STATE state);

static XSTATUS UnregisterAppEngineWithXCLIENT(void);

static XSTATUS PopulateMissedDeviceNotificationOnbootUp(void);

static void PopulateDeviceLocationType(_in_ XUSHORT dev_index);

#endif /* FEATURE_XTV_TWO_STEP_INIT */

/************************* Function related to EVO12 to Twilite Migration *************************/

#ifdef FEATURE_EVO12_TO_TWILITE_MIGRATION
extern STATUS OfsIsDirectoryExists(UBYTE *object_name, BOOLEAN *is_dir);
extern STATUS OfsRemoveDirectoryWithCallback(UBYTE *object_name, void *pCallbackFn, void *payload);
extern XSTATUS ENGAPIXtvEimIsDownloadEvent(_in_ LOCATOR* xtv_event_loc, _out_ BOOLEAN* is_download);
extern XSTATUS ENGAPIXtvEimGetEventList(_in_ XTV_EVENT_FILTER *xtv_evt_filter, _out_ XTV_EVENT_LIST *xtv_evt_list);
extern XSTATUS ENGAPIXtvEimGetPDLEventDownloadStatus(_in_ LOCATOR *xtv_event_loc, _out_ XDOWNLOAD_BOOKING_STATUS*  download_status);
extern XSTATUS ENGAPIXtvEimDestoryEventList(_in_ XTV_EVENT_FILTER *xtv_evt_filter);
extern STATUS ENGAPISessionGetSessionID(_in_  LOCATOR* tv_event_locator, _out_ MEDIA_SESSION_HANDLE*	session_handle, _in_  MEDIA_SESSION_QUERY_TYPE session_query_type);
extern STATUS ENGAPISessionPerformSessionOperation(_in_ MEDIA_SESSION_HANDLE	session_handle, _in_ SESSION_OPERATION session_operation,_in_ ULONG  operation_option);

// Below API call is required for transcoding events cleanup
extern XSTATUS LPS_API_GetTranscodedLocators(_in_ LOCATOR *source_event_locator, _out_ USHORT *no_of_locators, _out_ LOCATOR *transcoded_event_locator);
extern XSTATUS LPS_API_DeleteTranscodeEvent(_in_ LOCATOR *event_locator, _in_ XTV_TRANSCODE_EVENT_DELETE_OPTION cancel_option, _in_ ULONG transcode_id);

void XTVAPPINIT_PerformMigrationCleanup(void);
BOOLEAN XTVAPPINIT_CheckThumbnailCachingDirectory(void);
void XTVAPPINIT_ClearThumbnailCaching_DelDirClbk(XLONG status, XTV_SAMRmDirPL* payload);
void XTVAPPINIT_ClearThumbnailCaching(void);
void XTVAPPINIT_CheckAnddeletePDLEvents(void);
void XTVAPPINIT_DeleteTranscodingEvents(void);
#endif /* FEATURE_EVO12_TO_TWILITE_MIGRATION */

#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
static XSTATUS ResumeRecordsOnSoftwareUpdate(void);
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */
/****************Functions Internal To AppEngine ******************************/

#ifdef FEATURE_XTV_TWO_STEP_INIT

void
    XTVAPPINIT_InitGlobals(void)
    {
        EPGE_ENTRY_DBG((" XTVAPPINIT_InitGlobals "));

        memset( &f_xtv_device_list, 0, sizeof(XTV_DEVICE_LIST));
        f_command_user_handle = XDEVMAN_ILLEGAL_HANDLE;

        EPGE_EXIT_DBG((" XTVAPPINIT_InitGlobals "));
    }

/* It will initialise the XTV Module */
XSTATUS
    XTVAPPINIT_Init(void)
{
    XSTATUS                 xstatus               = XSTATUS_ERROR ;
    XULONG                  user_data             = 0;
    XDEVMAN_USER_HANDLE     device_user_handle    = XDEVMAN_ILLEGAL_HANDLE;
    XINIT_COMMAND_FUNCS     command_function      = {0};
#ifndef ENABLE_UNIFIED_PLANNER_SUPPORT
    STATUS                  lps_status            = ERROR;
#endif

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
    eHDDMGR_ID              ehddmgr_ID            = eHDDMGR_ILLEGAL_ID;
#endif

#ifndef ENABLE_UNIFIED_PLANNER_SUPPORT
    /* This callback is required to get the XTV notificaion from LPS
     * As LPS won't be having the seperate context, XCatalog/XRCM notifications
     * which are coming  to LPS will be redirected as it is to AppEngine
     * (in case of PPM component is not here), so AppEngine will invoke XTV noification
     * handlers of LPS to process XTV events
     */
    LPS_API_RegisterXTVEventNotificationClBk(AppEngineXTVBookingNotificationClbk);
    lps_status = LPS_API_AddClient((UBYTE*)CLIENT_NAME,&f_appeng_lps_client_id);
    if(lps_status == OK)
    {
        EPGE_DBG(("XTVAPPINIT_Init: Regiseter with LPS for Event Notification with client id[0x%X]",
            f_appeng_lps_client_id));
        /* The processed XCatalog/XRCM events notified to AppEngine via the below
         * registered callback
         */
        LPS_API_RegisterLPSEventNotificationClBk(f_appeng_lps_client_id, LPS_EVENT_MASK_ALL,
            AppEngineLPSNotificationClbk);
    }
    else
    {
        EPGE_DBG(("XTVAPPINIT_Init: Failed to regiseter with LPS for Event Notification"));
    }
#endif

    /*Registering Engine with XTV in broad cast mode to get the notification in Live mode*/
    xstatus = XTVAPPENGCLIENT_RegisterInBroadcastMode((XUCHAR *) CLIENT_NAME,  E_XCLIENT_NOTIFY_TYPE_FUNCTION,
                                                        (XCLIENT_notifyFUNC) PSCServerToAppEngineNotificationClBk);

    if(xstatus == XSTATUS_OK)
    {
        /*Regstering Call back function to get the state change notifications (XINIT_STATE)*/
        xstatus = XTVAPPENGCLIENT_RegisterStateNotifyFunction((XINIT_STATE_NOTIFY_FUNC) XTVToAppEngineStateNotificationClBk, user_data);

        /*Regstering Call back function to get the PVR status notifications (XINIT_PVR_STATUS)*/
        xstatus |= XTVAPPENGCLIENT_RegisterPVRStatusNotifyFunction((XINIT_PVR_STATUS_NOTIFY_FUNC) XTVToAppEnginePVRStatusNotificationClBk, user_data);

        /*Registering the Enter mode callback function to get the Entering mode notification like XINIT_MODE_LIVE_ONLY, XINIT_MODE_FULL_PVR */
        command_function.entering_mode_func = XTVToAppEngineCommandEnteringModeClBk;
        /*Registering NULL because Engine has nothing to do in stop device function*/
        command_function.stop_device_activity_func= NULL;
        xstatus |=XTVAPPENGCLIENT_RegisterCommandFunction((XCHAR *) CLIENT_NAME, command_function, user_data, &f_command_user_handle);

        /*Registering Engine as a client with XTV to get the XDEVMAN notifications
        (E_XDEVMAN_NOTIFY_ACTIVATION_STATE_CHANGED and E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY) */
        xstatus |=XDEVMAN_AddDevicesUser((XCHAR*) CLIENT_NAME , E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, &device_user_handle);

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
        xstatus |= eHDDMGR_RegisterClient((XUCHAR*) CLIENT_NAME, &ehddmgr_ID);
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

        xstatus |= PopulateMissedDeviceNotificationOnbootUp();

    }


    EPGE_DBG(("XTVAPPINIT_Init:exit: xstatus[%d]",xstatus));
    return xstatus;
}


/*Function to get current system state.*/
XSTATUS
    XTVAPPINIT_ConfirmEnteringState(_in_ XINIT_MODE_BITMASK entering_state, _in_ BOOLEAN proceed)
    {
        XSTATUS     xstatus         = XSTATUS_ERROR ;
        XSTATUS     mode_status     = XSTATUS_ERROR;

        EPGE_DBG(("XTVAPPINIT_ConfirmEnteringState: entering_state[%d],proceed[%d]",entering_state,proceed));
        if(f_command_user_handle != XDEVMAN_ILLEGAL_HANDLE)
        {
            mode_status = (proceed == TRUE) ? XSTATUS_OK: XSTATUS_ERROR;
            /*Informing XTV that Engine Engine has initialized(pass / fail), XTV can proceed further to change whole system state and can checking for conflicts etc*/
            xstatus=  XINIT_ClientEnteredMode(f_command_user_handle,entering_state, mode_status);
            EPGE_DBG(("XTVAPPINIT_ConfirmEnteringState:XINIT_ClientEnteredMode : returned : xstatus [%d]", xstatus));
        }
        else
        {
            EPGE_ERROR_DBG(("XTVAPPINIT_ConfirmEnteringState : f_command_user_handle is XDEVMAN_ILLEGAL_HANDLE"));
        }
        return xstatus;
    }

/* Function to Initialize Engine for Live mode*/
XSTATUS
    XTVAPPINIT_InitializeLiveMode(void)
    {
        XSTATUS             xstatus         = XSTATUS_ERROR;

        /*initializing the Engine stream module.Stream module need be initialize only once on boot up and
        it should not be uninitialize on PVR to Live transition(Safe Removal) */
        xstatus = STREAMSTATE_Init();
        EPGE_DBG(("XTVAPPINIT_InitializeLiveMode: STREAMSTATE_Init() xstatus[%d]", xstatus));

#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        xstatus |= XTVREVIEWBUFFER_Init();
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
        /*Opening all  PSCLite catalog and adding Engine as client with PSCLite and setting properties with PSCLite to do reminder booking in Live mode*/
        xstatus |= InitializeBooking(ENGINE_SYSTEM_STATE_LIVE);
        EPGE_DBG(("XTVAPPINIT_InitializeLiveMode: InitializeBooking : xstatus[%d]", xstatus));
#endif

#ifdef ENABLE_EMD_SUPPORT
#if IS_ZAPPER_OR_DVRLITE
        DBP_SetCurrentSystemMode(PVRDB_DB_TYPE_PLANNER, (DVR_SYSTEM_MODE)ENGINE_SYSTEM_STATE_LIVE);
#endif
#endif
        return xstatus;
    }

#ifdef FEATURE_EVO12_TO_TWILITE_MIGRATION
/*  To run the below function only once after image migration, we use
    NVRAM_GENERAL_SETTINGS_EX.subtitle_type_preference as FLAG. Currently Tatasky project is not using
    this BYTE. Once this migration activity is completed successfully, future tatasky projects can
    reuse this BYTE, as per project need. */
void XTVAPPINIT_PerformMigrationCleanup(void)
{
    STATUS  status = ERROR;
    if (XTVAPPINIT_CheckThumbnailCachingDirectory() == TRUE)
    {
     XTVAPPINIT_CheckAnddeletePDLEvents();
     XTVAPPINIT_DeleteTranscodingEvents();
     XTVAPPINIT_ClearThumbnailCaching();
    }
}

BOOLEAN XTVAPPINIT_CheckThumbnailCachingDirectory(void)
{
    uint8_t         *directory_path = (uint8_t *)"hdd://7//MDMTNL";
    STATUS          status = ERROR;
    BOOLEAN     is_dir = FALSE;

    status = OfsIsDirectoryExists((uint8_t *) directory_path, &is_dir);
    EPGE_DBG(("XTVAPPINIT_CheckThumbnailCachingDirectory:OfsIsDirectory directory_path[%s], status[%d], is_dir[%d]", directory_path, status, is_dir));
    if(status == OK && is_dir == TRUE)
    {
        is_dir = TRUE;
    }
    return is_dir;
}

void XTVAPPINIT_ClearThumbnailCaching_DelDirClbk(XLONG status, XTV_SAMRmDirPL* payload)
{
    EPGE_DBG(("XTVAPPINIT_ClearThumbnailCaching: execution end=%d\n", OSTimeGet()));
}

void XTVAPPINIT_ClearThumbnailCaching(void)
{
    XTV_SAMRmDirPL payload = {{0}};
    uint32_t        temp_strlen;
    uint8_t         *directory_path = (uint8_t *)"hdd://7//MDMTNL";
    STATUS          status = ERROR;

    temp_strlen = strlen((char *)directory_path)+1;
    strncpy((char *)payload.dirPath,(char *)directory_path,temp_strlen);
    EPGE_DBG(("XTVAPPINIT_ClearThumbnailCaching: execution start=%d\n", OSTimeGet()));
    status = OfsRemoveDirectoryWithCallback((uint8_t *) directory_path,
                                            XTVAPPINIT_ClearThumbnailCaching_DelDirClbk,
                                            (void*)&payload);
    EPGE_DBG(("XTVAPPINIT_ClearThumbnailCaching:OfsRemoveDirectoryWithCallback status[%d]", status));
}

void XTVAPPINIT_CheckAnddeletePDLEvents(void)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    USHORT              loop_count          = 0;
    XTV_EVENT_FILTER    xtv_evt_filter      = {0};
    XTV_EVENT_LIST      xtv_evt_list        = {0};
    LOCATOR             xtv_event_locator   = {0};
    XDOWNLOAD_BOOKING_STATUS download_status   = E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL;
    BOOLEAN             isValid             = TRUE;
    BOOLEAN             isDownload          = FALSE;
    MEDIA_SESSION_HANDLE    session_handle      = INVALID_SESSION_HANDLE;

    xtv_evt_filter.xtv_evt_filter_mask = (XTV_EVENT_FILTER_XFILTER_MASK | XTV_EVENT_FILTER_XSORT_MASK);
    xtv_evt_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_CONTENT_DOWNLOAD_ALL;
    xtv_evt_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_DOWNLOADED_BY_END_TIME_DESCENDGING;

    xstatus = ENGAPIXtvEimGetEventList(&xtv_evt_filter, &xtv_evt_list);
    EPGE_DBG(("XTVAPPINIT_CheckAnddeletePDLEvents:ENGAPIXtvEimGetEventList xstatus[%d] size[%d]", xstatus, xtv_evt_list.xtv_event_id_list_size));

    if ((xstatus == XSTATUS_OK) && (xtv_evt_list.xtv_event_id_list_size > 0))
    {
        for (loop_count = 0; loop_count < xtv_evt_list.xtv_event_id_list_size; loop_count ++)
        {
            EPGE_DBG(("XTVAPPINIT_CheckAnddeletePDLEvents:ENGAPIXtvEimGetEventList loop[%d] xprog_id[%d]", loop_count, xtv_evt_list.xtv_event_id_list[loop_count]));
            xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_event_locator.loc.xtv_prog_id = xtv_evt_list.xtv_event_id_list[loop_count];

            xstatus = ENGAPIXtvEimIsDownloadEvent(&xtv_event_locator, &isDownload);
            EPGE_DBG(("XTVAPPINIT_CheckAnddeletePDLEvents:ENGAPIXtvEimIsDownloadEvent loop[%d] xstatus[%d] isDownload[%d]", loop_count, xstatus, isDownload));

            if(isDownload == TRUE)
            {
                xstatus = ENGAPIXtvEimGetPDLEventDownloadStatus(&xtv_event_locator, &download_status);
                EPGE_DBG(("XTVAPPINIT_CheckAnddeletePDLEvents:ENGAPIXtvEimGetPDLEventDownloadStatus loop[%d] xstatus[%d] download_status[%d]", loop_count, xstatus, download_status));

                isValid = ((download_status == E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING)
                                || (download_status == E_XDOWNLOAD_BOOKING_STATUS_SUSPENDED)
                                || (download_status == E_XDOWNLOAD_BOOKING_STATUS_STARTING_DOWNLOAD));

                EPGE_DBG(("XTVAPPINIT_CheckAnddeletePDLEvents:ENGAPIXtvEimGetPDLEventDownloadStatus loop[%d] isValid[%d]", loop_count, isValid));
                if(isValid == TRUE)
                {
                    xstatus = ENGAPISessionGetSessionID(&xtv_event_locator, &session_handle, E_QUERY_BY_XPROGRAM_ID);
                    EPGE_DBG(("XTVAPPINIT_CheckAnddeletePDLEvents:ENGAPISessionGetSessionID loop[%d] xstatus[%d] session_handle[%d]", loop_count, xstatus, session_handle));
                    xstatus = ENGAPISessionPerformSessionOperation(session_handle, SESSION_OPERATION_STOP, E_SUSPEND_REASON_STOPPED_FOR_DELETION);
                    EPGE_DBG(("XTVAPPINIT_CheckAnddeletePDLEvents:ENGAPISessionPerformSessionOperation loop[%d] xstatus[%d]", loop_count, xstatus));
                }
            }
        }
    }

    xstatus = ENGAPIXtvEimDestoryEventList(&xtv_evt_filter);
    EPGE_DBG(("XTVAPPINIT_CheckAnddeletePDLEvents:ENGAPIXtvEimDestoryEventList xstatus[%d]", xstatus));
}

void XTVAPPINIT_DeleteTranscodingEvents(void)
{
    XSTATUS             xstatus             = XSTATUS_ERROR;
    USHORT              loop_count          = 0;
    XTV_EVENT_FILTER    xtv_evt_filter      = {0};
    XTV_EVENT_LIST      xtv_evt_list        = {0};
    USHORT              no_of_locators      = 0;
    USHORT              loop_count_locator  = 0;
    LOCATOR             xtv_event_locator   = {0};
    static LOCATOR      transcoded_event_locator[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};

    xtv_evt_filter.xtv_evt_filter_mask = (XTV_EVENT_FILTER_XFILTER_MASK | XTV_EVENT_FILTER_XSORT_MASK);
    xtv_evt_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_RECORDED_FULL_PARTIAL;
    xtv_evt_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_START_TIME;

    xstatus = ENGAPIXtvEimGetEventList(&xtv_evt_filter, &xtv_evt_list);
    EPGE_DBG(("XTVAPPINIT_DeleteTranscodingEvents:ENGAPIXtvEimGetEventList xstatus[%d] size[%d]", xstatus, xtv_evt_list.xtv_event_id_list_size));

    if ((xstatus == XSTATUS_OK) && (xtv_evt_list.xtv_event_id_list_size > 0))
    {
        for (loop_count = 0; loop_count < xtv_evt_list.xtv_event_id_list_size; loop_count ++)
        {
            EPGE_DBG(("XTVAPPINIT_DeleteTranscodingEvents:ENGAPIXtvEimGetEventList loop[%d] xprog_id[%d]", loop_count, xtv_evt_list.xtv_event_id_list[loop_count]));

            xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_event_locator.loc.xtv_prog_id = xtv_evt_list.xtv_event_id_list[loop_count];

            xstatus = LPS_API_GetTranscodedLocators(&xtv_event_locator, &no_of_locators, (LOCATOR *) transcoded_event_locator);
            EPGE_DBG(("XTVAPPINIT_DeleteTranscodingEvents:LPS_API_GetTranscodedLocators loop[%d] no_of_locators[%d] xstatus[%d]", loop_count, no_of_locators, xstatus));

            if (xstatus == XSTATUS_OK)
            {
                for (loop_count_locator = 0; loop_count_locator < no_of_locators; loop_count_locator++)
                {
                    xstatus = LPS_API_DeleteTranscodeEvent(&transcoded_event_locator[loop_count_locator], XTV_TRANSCODE_EVENT_DELETE_OPTION_HISTORY, INVALID_TRANS_ID);
                    EPGE_DBG(("XTVAPPINIT_DeleteTranscodingEvents:LPS_API_DeleteTranscodeEvent loop[%d] locator_loop[%d] xstatus[%d]", loop_count, loop_count_locator, xstatus));
                }
            }
        }
    }

    xstatus = ENGAPIXtvEimDestoryEventList(&xtv_evt_filter);
    EPGE_DBG(("XTVAPPINIT_DeleteTranscodingEvents:ENGAPIXtvEimDestoryEventList xstatus[%d]", xstatus));
}
#endif /* FEATURE_EVO12_TO_TWILITE_MIGRATION */

/* Function to Initialize Engine for PVR mode This function need to be call to change Engine state from Live to PVR*/
XSTATUS
    XTVAPPINIT_InitializePVRMode(void)
    {
        XSTATUS     xstatus                     = XSTATUS_ERROR;
        XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;
        XLOCATOR    locator                     = {{{0}}};
        XULONG      hdd_status                  = 0;
        BOOLEAN     is_hdd_degraded_supported   = FALSE;
        BOOLEAN     is_hdd_spinDown_enabled     = FALSE;
        CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
        USHORT      used_no_contexts                    = 0;
        USHORT      loop_index                              = 0;
        STATUS     status                                      = ERROR;


#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
        /*Closing All PSCLite catalog and removing Engine from PSCLite client list*/
        xstatus = UnInitializeBooking(ENGINE_SYSTEM_STATE_LIVE);
        EPGE_DBG(("XTVAPPINIT_InitializePVRMode: UnInitializeBooking : xstatus[%d]", xstatus));
#endif
        /*opening all  XTV catalog, adding Engine as client with XTV and setting properties with XTV.*/
        xstatus = InitializeBooking(ENGINE_SYSTEM_STATE_PVR);
        EPGE_DBG(("XTVAPPINIT_InitializePVRMode: InitializeBooking : xstatus[%d]", xstatus));
        xstatus |= RegisterAppEngineWithXCLIENT();
        EPGE_DBG(("XTVAPPINIT_InitializePVRMode: RegisterAppEngineWithXCLIENT : xstatus[%d], f_xtv_client_id[0x%X]", xstatus,f_xtv_client_id));

#if defined(FEATURE_IP_PDL) || defined(FEATURE_SYNC_AND_GO)
        /*Initializing the session module with MSP.So MSP will  start sending Session notification to Engine*/
        SESSION_Initialize();
#endif
        if((xstatus == XSTATUS_OK)&&(f_xtv_client_id != XCLIENT_ILLEGAL_ID))
        {
            /* Need to add all context locators */
            status = ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts);
            if (OK == status)
            {
                for (loop_index= 0; loop_index < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_index++)
                {
                    status = STREAMSTATE_GetDestinationLocator(context_id_list[loop_index], &locator);
                    EPGE_DBG(("XTVAPPINIT_InitializePVRMode: STREAMSTATE_GetDestinationLocator : status[%d]", status));
                    if (OK == status)
                    {
                        EPGE_DBG(("XTVAPPINIT_InitializePVRMode: XPVR_AddDestinationClient : xstatus[%d]", xstatus));
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
                        lps_xtv_client_id = URCM_GetXClientID();
#else
                        LPS_API_GetXTVClientID(&lps_xtv_client_id);
#endif /* FEATURE_UNIFIED_CONFLICT_HANDLING */

                        if(XCLIENT_ILLEGAL_ID != lps_xtv_client_id)
                        {
                            /* Desination locator attached only to LPS XV client id as LPS is responsible for conflict */
                            xstatus |= XPVR_AddDestinationClient (&locator, lps_xtv_client_id);
                        }
                    }
                }
            }

            /* Register for getting notifications about the disk sleep state */
            xstatus |= DEVICEMAN_RegisterClient ((XCHAR*)"ENGINE_MSG",
                                                F_DEVICEMAN_CLIENT_NOTIFY_DEVICE(CLIENT_GetHDDSpinDownDeviceID()),
                                                DevicemanToAppEngineNotificationClBk,
                                                (void*)0, &f_deviceman_handle);
            EPGE_DBG(("XTVAPPINIT_InitializePVRMode: DEVICEMAN_RegisterClient : xstatus[%d]", xstatus));

            #ifdef FEATURE_DISK_SPINDOWN
                is_hdd_spinDown_enabled = TRUE;
            #endif /* FEATURE_DISK_SPINDOWN */

            /* Set the HDD power status change is requred/not required status */
            xstatus |= DEVICEMAN_SetClientPowerSave (f_deviceman_handle,
                                                    CLIENT_GetHDDSpinDownDeviceID(),
                                                    is_hdd_spinDown_enabled);
            EPGE_DBG(("XTVAPPINIT_InitializePVRMode: DEVICEMAN_SetClientPowerSave : xstatus[%d]", xstatus));
            /* xtv will take care of giving power either to USB or normal hard disk */
            XTVSIM_SetClientPowerNeed(XTRUE);

#ifdef FEATURE_MR_DVR_SERVER
            /* Registers with ARA module for receiving callbacks related to
               MRDVR playback */
            xstatus |= XTVAPPENGCLIENT_RegisterAsARAClient(&f_ara_client_id,
                                                     AraToAppEngineClBk);
#endif
        }

        XTVSIM_GetHDDState(&hdd_status);
        EPGE_DBG(("XTVAPPINIT_InitializePVRMode: Hard disk state %ld",hdd_status));

#ifdef FEATURE_EMS_TEST_FRAME_WORK
        if ( hdd_status != DEVICEINFO_DISK_STATE_FAILED )
        {
            EMS_SRV_SET_CompStatusInBootup(EMS_SRV_BOOTUP_INITHDD_COMPLETE);
        }    
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

        /*function to support degraded mode*/
        is_hdd_degraded_supported=CLIENT_HddDegradedModeSupported();

        if ((xstatus == XSTATUS_OK) ||(hdd_status == DEVICEINFO_DISK_STATE_FAILED && is_hdd_degraded_supported == TRUE) )
        {
            /*Setting property with XTV*/
            xstatus |= InitXtvSettings();
            EPGE_DBG(("XTVAPPINIT_InitializePVRMode: InitXtvSettings:status[%d]",xstatus));

#ifdef FEATURE_EVO12_TO_TWILITE_MIGRATION
            /* Below codes are part of cleanup activity required for migration from EVO12 to twilite
               - cleanup of thumbnail cached directory, as it is no longer required in twilight.
               - deletion of PDL events (Downloading/suspended states)
               - deletion of previous transcoded events */
            XTVAPPINIT_PerformMigrationCleanup();
#endif /* FEATURE_EVO12_TO_TWILITE_MIGRATION */
        }
        else
        {
            EPGE_ERROR_DBG(("Failed to initialize the PVR Mode"));
        }
        EPGE_DBG(("XTVAPPINIT_InitializePVRMode:exit :status[%d]",xstatus));
        return xstatus;
    }

/* Function to uninitialize PVR mode.  This function need to be call for Safe Removal*/
XSTATUS
    XTVAPPINIT_UnInitializePVRMode(void)
    {
        XSTATUS xstatus = XSTATUS_ERROR;
        XCLIENT_ID 	lps_xtv_client_id = XCLIENT_ILLEGAL_ID;
        XLOCATOR    locator                     = {{{0}}};
        CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
        USHORT      	used_no_contexts                    = 0;
        USHORT      	loop_index                              = 0;
        STATUS     	status                                      = ERROR;

#if defined(FEATURE_IP_PDL) || defined(FEATURE_SYNC_AND_GO)
        /*Uninitializing the session module with MSP.MSP will not send any notification to Engine after uninitialization*/
        SESSION_UnInitialize();
#endif

        /* Need to remove all context locators */
        status = ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts);
        if (OK == status)
        {
            for (loop_index = 0; loop_index < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_index++)
            {
                status = STREAMSTATE_GetDestinationLocator(context_id_list[loop_index], &locator);
                EPGE_DBG(("XTVAPPINIT_UnInitializePVRMode : STREAMSTATE_GetDestinationLocator : status[%d]",status));
                if (OK == status)
                {
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
                    lps_xtv_client_id = URCM_GetXClientID();
#else
                    LPS_API_GetXTVClientID(&lps_xtv_client_id);
#endif /* FEATURE_UNIFIED_CONFLICT_HANDLING */

                    if (XCLIENT_ILLEGAL_ID != lps_xtv_client_id)
                    {
                        /* Desination locator attached only to LPS XV client id as LPS is responsible for conflict */
                        xstatus |= XPVR_RemoveDestinationClient(&locator, lps_xtv_client_id);
                        EPGE_DBG(("XTVAPPINIT_UnInitializePVRMode : XPVR_RemoveDestinationClient : xstatus[%d]",xstatus));
                    }
                }
            }
        }
        else
        {
            EPGE_DBG(("XTVAPPINIT_UnInitializePVRMode : ENGAPIStreamStateGetContextIDList : status[%d]",status));
        }

        /*Closing all  XTV catalog and removing Engine from XTV client list*/
        xstatus |= UnInitializeBooking(ENGINE_SYSTEM_STATE_PVR);
        EPGE_DBG(("XTVAPPINIT_UnInitializePVRMode: UnInitializeBooking : xstatus[%d]", xstatus));

        xstatus |= UnregisterAppEngineWithXCLIENT();
        EPGE_DBG(("XTVAPPINIT_UnInitializePVRMode: UnregisterAppEngineWithXCLIENT : xstatus[%d]", xstatus));

        /*Unregistering with  DEVICEMAN .DEVICEMAN will not send any notification to Engine after Unregister*/
        xstatus |= DEVICEMAN_UnregisterClient(f_deviceman_handle);
        EPGE_DBG(("XTVAPPINIT_UnInitializePVRMode: DEVICEMAN_UnregisterClient : xstatus[%d]", xstatus));

#ifdef FEATURE_BOOKED_PROGRAMS_IN_NVRAM
        /*Opening all  PSCLite catalog and adding Engine as client with PSCLite and setting properties with PSCLite*/
        xstatus |= InitializeBooking(ENGINE_SYSTEM_STATE_LIVE);
        EPGE_DBG(("XTVAPPINIT_UnInitializePVRMode: InitializeBooking : xstatus[%d]", xstatus));
#endif

#ifdef FEATURE_MR_DVR_SERVER
        /* Deregistering from ARA module */
        xstatus |= XTVAPPENGCLIENT_DeregisterARAClient(f_ara_client_id);
#endif

        if(xstatus != XSTATUS_OK)
        {
            EPGE_ERROR_DBG(("Failed to UnInitialize the XTV Module"));
        }

        return xstatus;
    }

XSTATUS XTVAPPINIT_EnableMode(XINIT_MODE_BITMASK mode, BOOLEAN enable)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    UBYTE is_static_pvr_whitelist_enabled = FALSE;
    UBYTE is_local_pvr_enabled = TRUE;

    EPGE_DBG(("XTVAPPINIT_EnableMode: mode = %d enable %d", mode, enable));

    if ((mode == XINIT_MODE_FULL_PVR) && enable)
    {
        if (OK != (status = STORAGE_API_GetLocalPVRInfo(&is_local_pvr_enabled)))
        {
            EPGE_DBG(("STORAGE_API_GetLocalPVRInfo failed"));
        }

#if (defined ALIGN_WITH_OVP) && (defined FEATURE_USB_XTVLITE)
        /* On Enable PVR request, make sure the device is whitelisted & preferred booking target is local */
        if (!is_local_pvr_enabled || !PLUGGABLEDEVICE_GetStaticPVRWhitelistValidationStatus())
        {
            EPGE_DBG(("XTVAPPINIT_EnableMode: forcefully resetting PVR mode to disable"));
            enable = FALSE;
        }
#elif (defined ALIGN_WITH_OVP) && !(defined FEATURE_USB_XTVLITE)
        /* Read from client cfg only for static PVR on IVP platform */
        if (OK != (status = CLIENT_IsStaticPVRWhiteListEnabled (&is_static_pvr_whitelist_enabled)))
        {
            EPGE_DBG(("CLIENT_IsStaticPVRWhiteListEnabled failed"));
        }
        /* On Enable PVR request, make sure the device is whitelisted & preferred booking target is local */
        if (!is_local_pvr_enabled ||
            (is_static_pvr_whitelist_enabled && !PLUGGABLEDEVICE_GetStaticPVRWhitelistValidationStatus()))
        {
            EPGE_DBG(("XTVAPPINIT_EnableMode: forcefully resetting PVR mode to disable"));
            enable = FALSE;
        }
#endif
    }

    if((mode == XINIT_MODE_FULL_PVR) && (enable == TRUE))
    {
        xstatus = XINIT_EnablePvrMode();
    }
#if (defined FEATURE_HDD_EXTENDER_SUPPORT || defined ENABLE_LINUX_FS_SUPPORT)
    else
    {
        xstatus = XINIT_EnableMode(mode, enable);
    }
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */
    EPGE_DBG(("XTVAPPINIT_EnableMode:XINIT_EnableMode xstatus = %u", xstatus));

    EPGE_EXIT_DBG(("XTVAPPINIT_EnableMode"));
    return xstatus;
}

#else /* FEATURE_XTV_TWO_STEP_INIT */

/* function to initialise the both Live and PVR at the same time*/
XSTATUS XTVAPPINIT_InitialiseXTV(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XLOCATOR locator;
    XCLIENT_ID lps_xtv_client_id = XCLIENT_ILLEGAL_ID;
    XULONG hdd_status = 0;
    BOOLEAN is_hdd_degraded_supported = FALSE;
    BOOLEAN is_hdd_spinDown_enabled = FALSE;
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    USHORT     used_no_contexts      = 0;
    USHORT     loop_index            = 0;
    STATUS     status                = ERROR;
    STATUS     lps_status            = ERROR;
#ifdef FEATURE_UPNP_MEDIASERVER
    UMS_PVR_MODE ums_pvr_mode = UMS_PVR_MODE_LIVE;
#endif /* FEATURE_UPNP_MEDIASERVER */

    EPGE_ENTRY_DBG(("XTVAPPINIT_InitialiseXTV"));

    XTVSIM_GetHDDState(&hdd_status);
    EPGE_DBG(("XTVAPPINIT_InitialiseXTV: Hard disk state %ld",hdd_status));
    is_hdd_degraded_supported = CLIENT_HddDegradedModeSupported();

#ifndef ENABLE_UNIFIED_PLANNER_SUPPORT
    /* This callback is required to get the XTV notificaion from LPS
     * As LPS won't be having the seperate context, XCatalog/XRCM notifications
     * which are coming  to LPS will be redirected as it is to AppEngine
     * (in case of PPM component is not here), so AppEngine will invoke XTV noification
     * handlers of LPS to process XTV events
     */
    LPS_API_RegisterXTVEventNotificationClBk(AppEngineXTVBookingNotificationClbk);
    lps_status = LPS_API_AddClient((UBYTE*)CLIENT_NAME,&f_appeng_lps_client_id);
    if(lps_status == OK)
    {
        EPGE_DBG(("XTVAPPINIT_InitialiseXTV: Regiseter with LPS for Event Notification with client id[0x%X]",
            f_appeng_lps_client_id));
        /* The processed XCatalog/XRCM events notified to AppEngine via the below
         * registered callback
         */
        LPS_API_RegisterLPSEventNotificationClBk(f_appeng_lps_client_id, LPS_EVENT_MASK_ALL,
            AppEngineLPSNotificationClbk);
    }
    else
    {
        EPGE_DBG(("XTVAPPINIT_InitialiseXTV: Failed to regiseter with LPS for Event Notification"));
    }
#endif
    /*CQ690482-to align with XTV's DVR Lite changes, HDD status is checked before add client*/
    if (!(hdd_status == DEVICEINFO_DISK_STATE_FAILED && is_hdd_degraded_supported == TRUE))
    {
        /*In without XTV 2step Init, LPS has to be initialized in PVR mode*/
        if (XSTATUS_OK != LPS_API_InitializeBooking(LPS_SYSTEM_MODE_PVR))
        {
            EPGE_ERROR_DBG(("InitializeBooking: XTVAPPENGCLIENT_SetGroupNotificationMask : xstatus[%d]", xstatus));
        }

        xstatus = RegisterAppEngineWithXCLIENT();

        EPGE_DBG(("XTVAPPINIT_InitialiseXTV: RegisterAppEngineWithXCLIENT return xstatus = %d & f_xtv_client_id = %d ",
            xstatus, f_xtv_client_id));

        if(xstatus == XSTATUS_OK)
        {
#ifdef FEATURE_MR_DVR_SERVER
            /* Registers with ARA module for receiving callbacks related to
               MRDVR playback */
            xstatus |= XTVAPPENGCLIENT_RegisterAsARAClient(&f_ara_client_id,
                                                            AraToAppEngineClBk);
#endif

            status = ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts);
            if (OK == status)
            {
                for (loop_index= 0; loop_index < EPGE_MAX_NUMBER_OF_CONTEXTS; loop_index++)
                {
                    status = STREAMSTATE_GetDestinationLocator(context_id_list[loop_index], &locator);
                    EPGE_DBG(("XTVAPPINIT_InitializePVRMode: STREAMSTATE_GetDestinationLocator : status[%d]", status));
                    if (OK == status)
                    {
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
                        lps_xtv_client_id = URCM_GetXClientID();
#else
                        LPS_API_GetXTVClientID(&lps_xtv_client_id);
#endif
                        if(XCLIENT_ILLEGAL_ID != lps_xtv_client_id)
                        {
                            /* Destinations (decoder locators) attached only with XTV client id of LPS as LPS is responsiblee for conflicts
                            * Because RCM notifies conflict events to the clients which are attached with monitored destinations(decoders)
                            * (Note: even without this we are getting Tuner immediate conflicts but disk immediate and tuner booking conflict events are not
                            *  coming to clients)
                            */
                            xstatus |= XPVR_AddDestinationClient (&locator, lps_xtv_client_id);
                        }
                    }
                }
            }
            /* Register for getting notifications about the disk sleep state */
            xstatus |= DEVICEMAN_RegisterClient ((XCHAR*)"ENGINE_MSG",
                                                F_DEVICEMAN_CLIENT_NOTIFY_DEVICE(CLIENT_GetHDDSpinDownDeviceID()),
                                                DevicemanToAppEngineNotificationClBk,
                                                (void*)0, &f_deviceman_handle);
        #ifdef FEATURE_DISK_SPINDOWN
            is_hdd_spinDown_enabled = TRUE;
        #endif /* FEATURE_DISK_SPINDOWN */
            /* Set the HDD power status change is requred/not required status */
            xstatus |= DEVICEMAN_SetClientPowerSave (f_deviceman_handle,
                                                    CLIENT_GetHDDSpinDownDeviceID(),
                                                    is_hdd_spinDown_enabled);
            EPGE_DBG(("XTVAPPINIT_InitialiseXTV: After setting the xclient data xstatus = %d ",xstatus));
        }
    }

    if ((xstatus == XSTATUS_OK) ||(hdd_status == DEVICEINFO_DISK_STATE_FAILED && is_hdd_degraded_supported == TRUE) )
    {
        /* In case of degraded mode only, register with XTV in broadcast mode */
        if (hdd_status == DEVICEINFO_DISK_STATE_FAILED)
        {
            xstatus = XCLIENT_RegisterBroadcast((XUCHAR *) CLIENT_NAME,  E_XCLIENT_NOTIFY_TYPE_FUNCTION,
                (XCLIENT_notifyFUNC) PSCServerToAppEngineNotificationClBk);
        }
        xstatus |= STREAMSTATE_Init();
#ifdef EPGENGINE_CONFIG_ENABLE_RB_SUPPORT
        xstatus |= XTVREVIEWBUFFER_Init();
#endif /* EPGENGINE_CONFIG_ENABLE_RB_SUPPORT */

/* This function is not tested as proper buildtree (psclite +PCDB enabled) unavailability*/
#if ((defined FEATURE_LIVE_DB_SUPPORT) && (defined FEATURE_BOOKED_PROGRAMS_IN_NVRAM))
        PCDB_PopulateLiveDatabase();
#endif

        EPGE_DBG(("XTVAPPINIT_InitialiseXTV: XTV module Initialise xstatus = %d",xstatus));
    }
    else
    {
        EPGE_FATAL_DBG(("XTVAPPINIT_InitialiseXTV: Failed to initialise the XTV Module xstatus = %d",xstatus));
    }

#ifdef FEATURE_UPNP_MEDIASERVER
    if ((xstatus == XSTATUS_OK) && !(hdd_status == DEVICEINFO_DISK_STATE_FAILED))
    {
        ums_pvr_mode = UMS_PVR_MODE_PVR;
        status = REMOTECDSACTION_NotifyPVRModeStatus(&ums_pvr_mode);
        EPGE_DBG(("XTVAPPINIT_InitialiseXTV: REMOTECDSACTION_NotifyPVRModeStatus: "
            "PVR mode updated status = %d", status));
    }
#endif /* FEATURE_UPNP_MEDIASERVER */

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    if ((xstatus == XSTATUS_OK) && !(hdd_status == DEVICEINFO_DISK_STATE_FAILED))
    {
         EMS_SRV_SET_CompStatusInBootup(EMS_SRV_BOOTUP_INITHDD_COMPLETE);
         EMS_SRV_SET_CompStatusInBootup(EMS_SRV_BOOTUP_INITLIVE_COMPLETE);
         EMS_SRV_SET_CompStatusInBootup(EMS_SRV_BOOTUP_INITPVR_COMPLETE);
    }
    else
    {
         EMS_SRV_SET_CompStatusInBootup(EMS_SRV_BOOTUP_INITLIVE_COMPLETE);
    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    /* Code to reboook events, which were cancelled due to software download */
#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
    ResumeRecordsOnSoftwareUpdate();
#endif
    EPGE_EXIT_DBG(("XTVAPPINIT_InitialiseXTV"));
    return xstatus;
}
#endif /* FEATURE_XTV_TWO_STEP_INIT */

/*Function to get current system state.*/
XSTATUS
    XTVAPPINIT_GetXTVSystemState(_out_ XINIT_STATE *system_state)
    {
        XSTATUS     xstatus     = XSTATUS_ERROR ;

        EPGE_DBG(("XTVAPPINIT_GetXTVSystemState"));
        EPGE_DBG(("Calling XINIT_GetState"));

        xstatus = XINIT_GetState(system_state);

        EPGE_DBG(("XINIT_GetState : returned : system_state [%u], status [%d]", *system_state, xstatus));
        EPGE_DBG(("XTVAPPINIT_GetXTVSystemState return : status[%d]", xstatus));

        return xstatus;
    }

#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
/*Function to check whether XTV has notified any device detection before Engine gets initialized if yes then return xtv physical device handle*/
BOOLEAN XTVAPPINIT_IsXTVDeviceNotified(_in_ ULONG core_device_handle,
    _out_ BOOLEAN *xtv_notified, _out_ XULONG *xtv_device_phy_handle,
    _out_ UBYTE *location_type)
{
    BOOLEAN                 notification            = FALSE;
    XUSHORT                 count                   = 0;
    XULONG                  xtv_physical_handle     = ILLEGAL_DEVICE_HANDLE;
    STATUS                  status                  = ERROR;
    ENG_PLUGGABLE_DEVICE    plug_device             = {0};

    if (xtv_notified == NULL || xtv_device_phy_handle == NULL || location_type == NULL)
    {
        EPGE_ERROR_DBG(("XTVAPPINIT_IsXTVDeviceNotified: Input Null param"));
        return FALSE;
    }

    EPGE_DBG(("XTVAPPINIT_IsXTVDeviceNotified: :device_handle[%d]",core_device_handle));
    status =  ENGAPIPluggableDeviceGetDeviceFromDeviceHandle(core_device_handle, &plug_device);
    if (status == OK)
    {
        status = XTVPLUGGABLEDEVICE_GetXTVPhysicalDeviceHandleFromCoreHandle(&plug_device, &xtv_physical_handle);
        if (status == OK)
        {
            for (count = 0; count < f_xtv_device_list.list_size; count++)
            {
                if (f_xtv_device_list.device[count].xtv_physical_handle == xtv_physical_handle)
                {
                    notification                = TRUE;
                    *xtv_notified = f_xtv_device_list.device[count].xtv_notified;
                    *xtv_device_phy_handle = f_xtv_device_list.device[count].xtv_physical_handle;
                    *location_type = f_xtv_device_list.device[count].location_type;

                    f_xtv_device_list.device[count].xtv_notified = FALSE;

                    EPGE_DBG(("XTVAPPINIT_IsXTVDeviceNotified: :XTV notified on bootup"));
                    break;
                }
            }
        }
    }
    EPGE_DBG(("XTVAPPINIT_IsXTVDeviceNotified: notification=[%s]",(notification==TRUE)?"TRUE":"FALSE"));
    return notification;
}
#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING  */

XSTATUS XTVAPPINIT_GetCurrentMode(_out_ XINIT_MODE_BITMASK *mode)
{
    return XINIT_GetCurrentMode(mode);
}

/*Function to get Device Manager handler*/
DEVICEMAN_CLIENT_HANDLE XTVAPPINIT_GetDeviceManagerHandle (void)
{
    return f_deviceman_handle;
}

/****************************Static Functions *************************************/

static XSTATUS RegisterAppEngineWithXCLIENT(void)
{
    LPS_XCLIENT_PARAMS register_params = {0};
    XSTATUS xstatus = XSTATUS_ERROR;

    register_params.client_name = (XUCHAR *)CLIENT_NAME;
    register_params.func = (XCLIENT_notifyFUNC)PSCServerToAppEngineNotificationClBk;
    register_params.notify_group_mask = APPENGINE_XCLIENT_MSG_GROUP;

    xstatus = LPS_API_RegisterWithXCLIENT(&register_params, &f_xtv_client_id);

    EPGE_DBG(("RegisterAppEngineWithXCLIENT: f_xtv_client_id = %d & xstatus[%ld]",
        f_xtv_client_id, xstatus));

    return xstatus;
}
STATUS XTVAPPINIT_HandlePassiveStandby(_in_ OPERATING_MODES mode)
{
    STATUS status = OK;

    if (SHUTDOWN_MODE == mode)
    {
        f_xtv_client_id = XCLIENT_ILLEGAL_ID;
        f_deviceman_handle = DEVICEMAN_CLIENT_HANDLE_INVALID;
#ifdef FEATURE_XTV_TWO_STEP_INIT
        XTVAPPINIT_InitGlobals();
#endif
    }
    else if (STANDBY_MODE == mode)
    {
#ifdef FEATURE_XTV_TWO_STEP_INIT
        XTVAPPINIT_Init();
#endif
    }

    return status;
}


/* Call back function for PSC to Application Communication */
static XSTATUS
    PSCServerToAppEngineNotificationClBk(_in_ XCLIENT_ID client_id,
        _in_ XCLIENT_notifyParams *notification_payload)
    {
        LOCATOR             xtv_locator             = {0}   ;
        XULONG              extra_data              = 0     ;
        XNOTIFY_PAYLOAD     *xpayload               = NULL  ;
        XSTATUS xstatus = XSTATUS_ERROR;
        STATUS status = NOT_OK;
        EPGE_XNOTIFY_PAYLOAD payload = {CONTEXT_ID_INVALID, {0}};
        CONTEXT_ID context_id = CONTEXT_ID_INVALID;
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
        PCDB_RMD_MEDIA_DATA media_data = {0};
        STATUS              ofs_status = OK;
        XSTATUS             xdbstatus  = XSTATUS_ERROR;
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */
        if(notification_payload != NULL)
        {
            xpayload = (XNOTIFY_PAYLOAD *) notification_payload;
            xtv_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_locator.loc.xtv_prog_id = xpayload->identifier;
            extra_data = xpayload->result.unsigned_val;

            status = ENGAPIContextGetPrimaryContextID(&context_id);
            if (OK == status)
            {
                payload.context_id = context_id;
                payload.xnotify_payload = *xpayload;
            }

            EPGE_DBG(("PSCServerToAppEngineNotificationClBk: for progid = %ld reason = %ld & extra_data = %d",  \
                        xtv_locator.loc.xtv_prog_id,notification_payload->reason,extra_data));

#ifdef FEATURE_EMS_TEST_FRAME_WORK
            EMS_SRV_MSG             msg={0};
            if (IsEMSRequestedXtvAppNotification( ))
            {
                EPGE_DBG(("Sending Message to EMS notification payload reason[%d]",notification_payload->reason));
                msg.msg_class =E_EMS_SRV_CLASS_XTVAPP_NOTIFICATION;

                msg.info.ems_xtvapp_notification_info.notification_reason = notification_payload->reason;
                /*Recevied Xconnection value from xtv_locator.loc.xtv_prog_id */
                msg.info.ems_xtvapp_notification_info.XConnection=xtv_locator.loc.xtv_prog_id;
                EMS_SRV_SendMessage(&msg);
            }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

            switch(notification_payload->reason)
            {
                /* PVR : Live (Xconnection Life Cycle) */
                case E_XPVR_NOTIFY_CREATED_LIVE     :
                case E_XPVR_NOTIFY_START_LIVE       :
                case E_XPVR_NOTIFY_STOP_LIVE        :
                case E_XPVR_NOTIFY_END_LIVE:
				/* cq 2381319 - in LIVE suspended cases, to cleanup the RB of previous service,
								WARN_LIVE is also notified to EPGEngine from XTV.
								For more details refer to CQ details */
				case E_XPVR_NOTIFY_WARN_LIVE		:
                    xstatus = XPVR_GetXconnectionInfoEx((XCONNECTION)(xpayload->identifier), XPVR_XCON_INFO_TYPE_CONEXT_ID, &context_id);
                    if (OK == xstatus)
                    {
                        payload.context_id = context_id;
                        APISendSelfEvent(AP_EV_XPVR_NOTIFY_LIVE, &payload, sizeof(EPGE_XNOTIFY_PAYLOAD));
                    }
                    break;

                /* PVR: Record (Xconnection Life Cycle) */
                case E_XPVR_NOTIFY_START_RECORD     :
                case E_XPVR_NOTIFY_STOP_RECORD      :
                     status = APISendSelfEvent(AP_EV_XPVR_NOTIFY_RECORD, &payload, sizeof(EPGE_XNOTIFY_PAYLOAD));
#ifdef FEATURE_EMS_TEST_FRAME_WORK
                    if (OK == status)
                    {
                        EMS_SRV_MSG             msg={0};
                        if (IsEMSRecordHandlingRequested( ))
                        {
                            EPGE_DBG(("Sending Message to EMS notification payload reason[%d]",notification_payload->reason));
                            msg.msg_class =E_EMS_SRV_CLASS_RECORDING_STATUS;
                            if ( notification_payload->reason  == E_XPVR_NOTIFY_START_RECORD)
                            {
                                msg.type = E_EMS_SRV_MSG_CLASS_TYPE_RECORDING_STARTED;
                            }
                            else
                            {
                                msg.type =  E_EMS_SRV_MSG_CLASS_TYPE_RECORDING_STOPED;
                            }
                            /*Recevied Xconnection value from xtv_locator.loc.xtv_prog_id */
                            msg.info.ems_record_info.XConnection=xtv_locator.loc.xtv_prog_id;
                            EMS_SRV_SendMessage(&msg);
                        }
                    }
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

                    break;

                /* PVR: PlayBack (Xconnection Life Cycle) */
                case E_XPVR_NOTIFY_START_PLAY       :
                case E_XPVR_NOTIFY_STOP_PLAY        :
                /* CQ762335: Added E_XPVR_NOTIFY_CREATED_PLAY to the notification for the added state STREAM_STATE_CREATED */
                case E_XPVR_NOTIFY_CREATED_PLAY     :
                case E_XPVR_NOTIFY_WARN_PLAY        :
                    status = APISendSelfEvent(AP_EV_XPVR_NOTIFY_PLAYBACK, &payload, sizeof(EPGE_XNOTIFY_PAYLOAD));
                    if ((status != OK) && (notification_payload->reason == E_XPVR_NOTIFY_STOP_PLAY))
                    {
                        VIDEOGUARD_CaOverrideClearModePermission(FALSE);
                    }
                    break;

#ifdef FEATURE_IP_PDL
         /* PVR: Progressive Playback */
                case E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT    :
                    APISendSelfEvent(AP_EV_XPVR_NOTIFY_PROGRESSIVE_PLAYBACK , &payload, sizeof(EPGE_XNOTIFY_PAYLOAD));
                    break;
#endif /*FEATURE_IP_PDL */

                /* PVR: Trick Play Module */
                case E_XPVR_NOTIFY_SPEED            :
                case E_XPVR_NOTIFY_OFFSET           :
                case E_XPVR_NOTIFY_REACHED_BEGIN    :
                case E_XPVR_NOTIFY_REACHED_END      :
                case E_XPVR_NOTIFY_REACHED_NEW_EVENT:
                case E_XPVR_NOTIFY_SERVER_BUFFER_DEPTH_EXPIRED:
#ifdef FEATURE_HEP_BILL_ON_VIEW
                case E_XPVR_NOTIFY_OFFSET_REACHED :
#endif
                    APISendSelfEvent(AP_EV_XPVR_NOTIFY_TRICKPLAY, &payload, sizeof(EPGE_XNOTIFY_PAYLOAD));
                    break;

                /* PVR: Tuner and RB */
                case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD   :
                case E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD    :
                case E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT     :
                case E_XPVR_NOTIFY_END_REVIEW_BUFFER:
                case E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE:
                    APISendSelfEvent(AP_EV_XPVR_NOTIFY_TUNER_RB, &payload, sizeof(EPGE_XNOTIFY_PAYLOAD));
                    break;

                /* PVR: XTV Subscription for PVR feature */
                case E_XPVR_NOTIFY_ENABLE               :
                    APISendSelfEvent(AP_EV_XPVR_NOTIFY_XTV_ENABLE, &payload, sizeof(EPGE_XNOTIFY_PAYLOAD));
                    break;

                /* DM: Device manager notifications */
                case E_XDEVICE_MANAGER_NOTIFY               :
                    APISendSelfEvent(AP_EV_XDEVICE_MANAGER, notification_payload, sizeof(XNOTIFY_PAYLOAD));
                    break;

                case E_XCLIENT_NOTIFY_CLIENT_ADDED          :
                case E_XPVR_NOTIFY_LIVE_SNATCHED            :
                case E_XPVR_NOTIFY_DESTROYED_LIVE           :
                case E_XPVR_NOTIFY_CREATED_RECORD           :
                case E_XPVR_NOTIFY_DESTROYED_RECORD         :
                case E_XPVR_NOTIFY_DESTROYED_PLAY           :
                case E_XPVR_NOTIFY_REACHED_INTERRUPTION     :
                case E_XPVR_NOTIFY_TUNING_STATE_CHANGED     :
                    EPGE_DBG(("[0x%x] XTV notification skipped", notification_payload->reason));
                    break;

#ifdef EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING
            /*Storage Device */
                case E_XDEVMAN_NOTIFY_ACTIVATION_STATE_CHANGED :
                    EPGE_DBG(("PSCServerToAppEngineNotificationClBk: E_XDEVMAN_NOTIFY_ACTIVATION_STATE_CHANGED "
                        "[0x%x]", notification_payload->result.unsigned_short_val[1]));
                    switch ( notification_payload->result.unsigned_short_val[1])
                    {
                        case  XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED :
                        case XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT :
                        case XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE:
                            APISendSelfEvent(AP_EV_XDEVMAN_NOTIFY_DEVICE_STATE, notification_payload, sizeof(XNOTIFY_PAYLOAD));
                            break;
                        default:
                            EPGE_DBG(("[0x%x] XTV notification skipped", notification_payload->result.unsigned_short_val[1]));
                            break;
                    }
                    break;
                case E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY :
                    EPGE_DBG(("PSCServerToAppEngineNotificationClBk: E_XDEVMAN_NOTIFY_DEVICE_ACTIVITY"));
                    APISendSelfEvent(AP_EV_XDEVMAN_NOTIFY_DEVICE_ACTIVITY, notification_payload, sizeof(XNOTIFY_PAYLOAD));
                    break;
#endif /* EPGE_XTV_STORAGE_DEVICE_NOTIFICATION_HANDLING  */

#ifdef  FEATURE_HDD_EXTENDER_SUPPORT
                case E_eHDDMGR_NOTIFY_eHDD_ACTIVITY :
                    EPGE_DBG(("PSCServerToAppEngineNotificationClBk: E_eHDDMGR_NOTIFY_eHDD_ACTIVITY"));
                    APISendSelfEvent(APP_EV_E_HDDMGR_NOTIFY_E_HDD_ACTIVITY, notification_payload, sizeof(XNOTIFY_PAYLOAD));
                    break;
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

                case E_XDEVMAN_NOTIFY_NO_PVR_DISK_DETECTED:
                    EPGE_DBG(("PSCServerToAppEngineNotificationClBk: E_XDEVMAN_NOTIFY_NO_PVR_DISK_DETECTED"));
                    APISendSelfEvent(APP_EV_XDEVMAN_NOTIFY_NO_PVR_DISK_DETECTED, notification_payload, sizeof(XNOTIFY_PAYLOAD));
                    break;

                default:
                    EPGE_ERROR_DBG(("Unknown Type Notify message reason: %ld",notification_payload->reason));
                    break;
            }
        }
        return XSTATUS_OK;
    }

#ifndef ENABLE_UNIFIED_PLANNER_SUPPORT
static STATUS AppEngineXTVBookingNotificationClbk(_in_ LPS_XTV_NOTIFY_PARAMS *notification_payload)
{
    ULONG event = 0;
    STATUS status = OK;
#ifdef FEATURE_PPVR_SUPPORT
    DBP_NOTIFY_PL notify_pl = notification_payload->payload.pl;
#else
    XNOTIFY_PAYLOAD notify_pl = notification_payload->payload.xtv_payload;
#endif

    switch (notification_payload->notification_source)
    {
        case NOTIFICATION_SOURCE_XCATALOG_PROGRAM:
            event = AP_EV_XCATALOG_NOTIFY_PROGRAM;
            break;

        case NOTIFICATION_SOURCE_XCATALOG_RECORD:
            event = AP_EV_XCATALOG_NOTIFY_RECORD;
            break;

        case NOTIFICATION_SOURCE_XCONFLICT:
            event = AP_EV_XCONFLICT_NOTIFY;
            break;

        case NOTIFICATION_SOURCE_XCATALOG_REMINDER:
            event = AP_EV_XCATALOG_NOTIFY_REMIND;
            break;

        case NOTIFICATION_SOURCE_XSIGNUP:
            event = AP_EV_XSIGNUP_NOTIFY_DB_READY;
            break;

        default:
            status = ERROR;
            break;
    }

    if (ERROR != status)
    {
        /* CSCux37991: In order to handle the Multi XTV Event deletion, this logic is added.
            Notify the first delete notification & ignore the other notifications in same context */
        if ( (event == AP_EV_XCATALOG_NOTIFY_PROGRAM) &&
             (notify_pl.reason == E_XCATALOG_NOTIFY_PROGRAM_DELETED) &&
             (XTVEIM_GetMultiEventDeletionCount() > 1) )
        {
            EPGE_DBG(("AppEngineXTVBookingNotificationClbk: Event E_XCATALOG_NOTIFY_PROGRAM_DELETED is ignored"));
        }
        else
        {
            status = APISendSelfEvent(event, notification_payload,
                sizeof(LPS_XTV_NOTIFY_PARAMS));
        }
    } /* end if (ERROR != status) */

    return status;
}
#endif

#ifndef ENABLE_UNIFIED_PLANNER_SUPPORT
static STATUS AppEngineLPSNotificationClbk(_in_ LPS_CLIENT_ID lps_client_id,_in_ LPS_EVENT_NOTIFY_PAYLOAD *payload,
    _in_ BOOLEAN is_propagate)
{
    STATUS status = OK;

    EPGE_DBG((" AppEngineLPSNotificationClbk:  f_appeng_lps_client_id[0x%X]:: received callback with lps_client_id[0x%X], event[0x%X]",
        f_appeng_lps_client_id,lps_client_id,payload->lps_event_id));

    if ((NULL != payload)&&(f_appeng_lps_client_id == lps_client_id))
    {
        EPGE_DBG(("AppEngineLPSNotificationClbk: lps_client_id = 0x%X, calling XTVSIM_HandleLPSEvents",lps_client_id));
        status = XTVSIM_HandleLPSEvents(payload, is_propagate);
    }

    return status;
}
#endif

#ifdef FEATURE_MR_DVR_SERVER
/* Callback handler for ARA notifications. Runs in XTV context. */
static XLONG AraToAppEngineClBk( XLONG eventGroup, void* ara_clbk_payload)
{
    XLONG status = OK;

    EPGE_ENTRY_DBG(("AraToAppEngineClBk"));

    status = APISendSelfEvent(AP_EV_MISC_ARA_NOTIFICATION, ara_clbk_payload, sizeof(ARA_CALLBACK_PAYLOAD_STRUCT));

    EPGE_DBG(("AraToAppEngineClBk: status = %d",status));

    EPGE_EXIT_DBG(("AraToAppEngineClBk"));

    return status;
}
#endif /* #if FEATURE_MR_DVR_SERVER */

/*Callback function to get  DeviceMan notification*/
static void
    DevicemanToAppEngineNotificationClBk(void * client_data, XLONG event_data_1, XLONG event_data_2)
    {
        STATUS status = OK;
        XSTATUS xstatus = XSTATUS_ERROR;
        XNOTIFY_PAYLOAD payload = {0};
        DEVICEMAN_NOTIFY notify_type = E_DEVICEMAN_NOTIFY_UNDEF;

        EPGE_ENTRY_DBG(("DevicemanToAppEngineNotificationClBk:Got power save notification"));
        notify_type = DEVICEMAN_NOTIFY_EVENT_TYPE (event_data_1, event_data_2);

        EPGE_DBG(("DevicemanToAppEngineNotificationClBk:for notify type = %d",notify_type));
        if (notify_type == E_DEVICEMAN_NOTIFY_POWER_STATE)
        {
            payload.result.unsigned_short_val [0] = DEVICEMAN_NOTIFY_POWER_STATE (event_data_1, event_data_2);
            payload.result.unsigned_short_val [1] = DEVICEMAN_NOTIFY_DEVICE (event_data_1, event_data_2);

            payload.reason = E_XDEVICE_MANAGER_NOTIFY;
            status = APISendSelfEvent (AP_EV_XDEVICE_MANAGER, (void *)&payload, sizeof(XNOTIFY_PAYLOAD));
            if (OK!=status)
            {
                EPGE_ERROR_DBG(("DevicemanToAppEngineNotificationClBk: APISendSelfEvent Failed - Wrong status = %d",status));
            }

        }
        /*When format is initiated XTV wants all there clients (Engine, MDM, etc.) to call
        below API with command status sucess (in case clients don' have any pending tasks)
        to inform them that they can go ahead with format.*/
        else if (notify_type == E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS)
        {
            xstatus = DEVICEMAN_CommandStatusCallback(f_deviceman_handle,
                DEVICEMAN_NOTIFY_COMMAND_TAG(event_data_2), E_COMMAND_STATUS_SUCCESS);

            if (xstatus != DEVICEMAN_OK)
            {
                EPGE_ERROR_DBG(("DevicemanToAppEngineNotificationClBk : "
                    "DEVICEMAN_CommandStatusCallback returned xstatus=%d",xstatus));
            }
        }
        EPGE_EXIT_DBG(("DevicemanToAppEngineNotificationClBk"));
    }

#ifdef FEATURE_XTV_TWO_STEP_INIT
/*Callback function to get  state change notification(XINIT_STATE) from XTV*/
static XSTATUS
    XTVToAppEngineStateNotificationClBk(_in_ XINIT_STATE new_state,  _in_ XULONG user_data)
    {
        PL_STATE_CHANGE  payload = {0};

        payload.state = new_state;
        payload.user_data= user_data;

        EPGE_DBG(("XTVToAppEngineStateNotificationClBk:new_state[%d] ", new_state));
        APISendSelfEvent(AP_EV_MISC_NOTIFY_SYSTEM_STATES, &payload, sizeof(PL_STATE_CHANGE));

        return XSTATUS_OK;
    }

/*Callback function to get  PVR state change notification(XINIT_PVR_STATUS) from XTV*/
static XSTATUS
    XTVToAppEnginePVRStatusNotificationClBk(_in_ XINIT_PVR_STATUS pvr_status, _in_ XULONG payload, _in_ XULONG user_data)
    {

#if defined(FEATURE_USB_XTVLITE) || defined(FEATURE_PASSIVE_STANDBY)
        PL_XTV_PVR_STATUS pvr_status_payload = {0};

        pvr_status_payload.pvr_status   = pvr_status;
        pvr_status_payload.payload      = payload;
        pvr_status_payload.user_data    = user_data;

        EPGE_DBG(("XTVToAppEnginePVRStatusNotificationClBk:pvr_status[%d],payload[%d] ", pvr_status, payload));
        APISendSelfEvent(AP_EV_MISC_NOTIFY_PVR_STATUS, &pvr_status_payload, sizeof(PL_XTV_PVR_STATUS));
#endif /* FEATURE_USB_XTVLITE  || FEATURE_PASSIVE_STANDBY*/

        return XSTATUS_OK;
    }

/*Callback function to get  Command Entering Mode notification from XTV*/
static XSTATUS
    XTVToAppEngineCommandEnteringModeClBk(_in_ XINIT_MODE_BITMASK mode,_in_ XULONG  user_data)
    {
        PL_SYSTEM_ENTERING_STATE payload = {0};

        payload.entering_state  = mode;
        payload.user_data       = user_data;

        EPGE_DBG(("XTVToAppEngineCommandEnteringModeClBk:mode[%d] ",mode));
        APISendSelfEvent(AP_EV_MISC_NOTIFY_SYSTEM_ENTERING_STATE, &payload, sizeof(PL_SYSTEM_ENTERING_STATE));

        return XSTATUS_ASYNCHRONOUS;
    }

/*Function to initialize the setting with XTV */
static XSTATUS
    InitXtvSettings(void)
    {
        STATUS                      status          = ERROR;
        XSTATUS                     xstatus         = XSTATUS_ERROR;
        NVRAM_XTV_GENERAL_SETTINGS  xtv_general     = {0};
        LONG                        bit_rate        = 0;
        LONG                        service_mask    = 0;
        USHORT                      skip_length     = 0;
        ISO639                      lang_pref[MAX_AUDIO_PREF_LANG]      = {{{0}}};
        ISO639                      sub_lang_pref[MAX_SUBTITLE_PREF_LANG]   = {{{0}}};
        LONG                         fixed_rb_depth = 0;
#ifdef FEATURE_HDD_EXTENDER_SUPPORT
        BOOLEAN                     is_authorized = FALSE;
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

        /* Get the XTV properties from the NVRAM & store them in the PSC */
        status = STORAGE_API_GetXtvGeneralSettings(&xtv_general);

        EPGE_DBG(("InitXtvSettings: NVRAM_GetXtvGeneralSettings: status[%d] ",status));
        if(status == OK)
        {
            /* User configurable settings have to set to the PSC directly */
            xstatus = XSETUP_SetDeletionMode((XDEL_MODE)xtv_general.disk_event_deletion_mode);
            EPGE_DBG(("InitXtvSettings: XSETUP_SetDeletionMode: xstatus[%d] ",xstatus));

            if (OK == CLIENT_GetFixedRBDepth (&fixed_rb_depth))
            {
        #ifndef FEATURE_USB_XTVLITE
                xtv_general.review_buffer_duration = fixed_rb_depth;
        #endif
            }
            xstatus |=XSETUP_SetReviewBufferDuration(xtv_general.review_buffer_duration);
            EPGE_DBG(("InitXtvSettings: XSETUP_SetReviewBufferDuration: xstatus[%d] ",xstatus));

            xstatus |=XSETUP_SetStartRecordGuardTime (xtv_general.start_guard_time);
            EPGE_DBG(("InitXtvSettings: XSETUP_SetStartRecordGuardTime: xstatus[%d] ",xstatus));

            xstatus |=XSETUP_SetEndRecordGuardTime (xtv_general.end_guard_time);
            EPGE_DBG(("InitXtvSettings: XSETUP_SetEndRecordGuardTime: xstatus[%d] ",xstatus));

            xstatus |=XSETUP_SetAllowedLatency (xtv_general.record_latency_duration);
            EPGE_DBG(("InitXtvSettings: XSETUP_SetAllowedLatency: xstatus[%d] ",xstatus));

#ifdef FEATURE_HDD_EXTENDER_SUPPORT
            xstatus |=XSETUP_SetXferThreshold(xtv_general.transfer_threshold);
            EPGE_DBG(("InitXtvSettings: XSETUP_SetXferThreshold: xstatus[%d] ",xstatus));
            is_authorized = SYSTEM_IsFeatureAuthorized(FEATURE_ID_HDD_EXTENDER);

            xstatus |=XSETUP_SetEntitlement(XSETUP_FEATURE_EHDD_ENTITLEMENT, is_authorized);
            EPGE_DBG(("InitXtvSettings: XSETUP_SetEntitlement: xstatus[%d] ",xstatus));
#endif /* FEATURE_HDD_EXTENDER_SUPPORT */

            /* The following settings are not user configurable */
            bit_rate = CLIENT_GetDefaultAverageBitRate();
            xstatus |= XTVCONTROL_SetDefaultAverageBitrate (bit_rate);
            EPGE_DBG(("InitXtvSettings: XTVCONTROL_SetDefaultAverageBitrate: xstatus[%d] ",xstatus));

            service_mask = CLIENT_GetRBAllowedServiceTypes ();
            xstatus |= XTVCONTROL_SetRBAllowedServiceTypes(service_mask);
            EPGE_DBG(("InitXtvSettings: XTVCONTROL_SetRBAllowedServiceTypes: xstatus[%d] ",xstatus));

            skip_length = CLIENT_GetCaHoleSkipLength();
            xstatus |= XTVCONTROL_SetCAHoleSkipLength (skip_length);
            EPGE_DBG(("InitXtvSettings: XTVCONTROL_SetCAHoleSkipLength: xstatus[%d] ",xstatus));

            CLIENT_getDefaultAudioPrefLang ((ISO639*) &lang_pref);
            xstatus |=XTVCONTROL_SetFavAudioLanguage(&lang_pref[0], LANG_CODE_STR_LEN);
            EPGE_DBG(("InitXtvSettings: XTVCONTROL_SetFavAudioLanguage: xstatus[%d] ",xstatus));

            CLIENT_getDefaultSubtitlePrefLang ((ISO639*) &sub_lang_pref );
            xstatus |=XTVCONTROL_SetFavSubtitleLanguage(&sub_lang_pref[0], LANG_CODE_STR_LEN);
            EPGE_DBG(("InitXtvSettings: XTVCONTROL_SetFavSubtitleLanguage: xstatus[%d] ",xstatus));

			xstatus |=XSETUP_SetTimeBeforeRecord(CLIENT_PreTuneConfigurationTime());
            EPGE_DBG(("InitXtvSettings: XSETUP_SetTimeBeforeRecord: xstatus[%d] ",xstatus));

        }
        return xstatus;
    }

/*Function to initialize the booking module for a new system state.
if System is transitioning from LIVE to PVR then opening all XTV catalog, adding Engine as client with XTV and setting properties with XTV.
if System is transitioning from PVR to LIVE then opening all PSCLite catalog and adding Engine as client with PSCLite and setting properties with PSCLite */
static XSTATUS InitializeBooking(ENGINE_SYSTEM_STATE state)
{
    XSTATUS                 xstatus             = XSTATUS_ERROR;

    EPGE_ENTRY_DBG(("InitializeBooking"));

    xstatus = LPS_API_InitializeBooking(state);
    if (XSTATUS_OK != xstatus)
    {
        EPGE_ERROR_DBG(("InitializeBooking: XTVAPPENGCLIENT_SetGroupNotificationMask : xstatus[%d]", xstatus));
    }

    return xstatus;
}

static XSTATUS UnregisterAppEngineWithXCLIENT(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    xstatus = LPS_API_UnregisterWithXCLIENT(f_xtv_client_id);
    EPGE_DBG(("UnregisterAppEngineWithXCLIENT: LPS_API_UnregisterWithXCLIENT : xstatus[%d]", xstatus));

    return xstatus;
}

/*Function to uninitialize the booking module for existing system state.
If current system state is PVR then closing all XTV catalog and removing Engine from XTV client list
If current system state is Live then closing All PSCLite catalog and removing Engine from PSCLite client list */
static XSTATUS UnInitializeBooking(ENGINE_SYSTEM_STATE state)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    /*Destry cached event list*/
    XTVEIM_DestoryEventListCache();

    /*Uninitialize booking in LPS*/
    xstatus = LPS_API_UninitializeBooking(state);

    return xstatus;
}

static XSTATUS PopulateMissedDeviceNotificationOnbootUp(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XUSHORT dev_idx = 0;

    XULONG physical_handle_list[XDEVMAN_MAX_DEVICES] = {0};
            /*To check whether XTV has already send any device detect notification before Engine get initialized*/
    xstatus = XDEVMAN_GetConnectedPhysicalDevices(XTVPLUGGABLE_PHYSICAL_DEVICE_TYPE,
                                                            physical_handle_list, &f_xtv_device_list.list_size);
    EPGE_DBG(("PopulateMissedDeviceNotificationOnbootUp:: XDEVMAN_GetConnectedPhysicalDevices returns [%d]", xstatus));
    if ((xstatus == XSTATUS_OK) && (f_xtv_device_list.list_size > 0))
    {
        for (dev_idx = 0; dev_idx < f_xtv_device_list.list_size; dev_idx++)
        {
            /*XTV has already notified device detected before Engine gets initialized*/
            f_xtv_device_list.device[dev_idx].xtv_physical_handle = physical_handle_list[dev_idx];
            f_xtv_device_list.device[dev_idx].xtv_notified = TRUE;
            PopulateDeviceLocationType(dev_idx);
        }/*end of for loop*/
    }
    EPGE_DBG(("PopulateMissedDeviceNotificationOnbootUp:: xstatus[%d]", xstatus));
        return xstatus;
    }

static void PopulateDeviceLocationType(_in_ XUSHORT dev_index)
{

    if (TRUE == XTVPLUGGABLEDEVICE_ValidateCapability(f_xtv_device_list.device[dev_index].xtv_physical_handle, XDEVMAN_LD_CAPABILITY_PVR))
    {
        f_xtv_device_list.device[dev_index].location_type = MASS_STORAGE_TYPE_INTERNAL;
    }
    else if (TRUE == XTVPLUGGABLEDEVICE_ValidateCapability(f_xtv_device_list.device[dev_index].xtv_physical_handle, XDEVMAN_LD_CAPABILITY_STREAMING_CONTENT_STORAGE))
    {
        f_xtv_device_list.device[dev_index].location_type = MASS_STORAGE_TYPE_EXTERNAL;
    }
    else
    {
        EPGE_DBG(("PopulateDeviceLocationType:: Invalid capability flag"));
    }
}

XSTATUS XTVAPPINIT_PopulateMissedDeviceNotificationOnbootUp(void)
{
    return PopulateMissedDeviceNotificationOnbootUp();
}

#endif /* FEATURE_XTV_TWO_STEP_INIT */

#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
/* Code to reboook events, which were cancelled due to software download */
static XSTATUS ResumeRecordsOnSoftwareUpdate(void)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_EVENT_FILTER xtv_evt_filter = {0};
    XTV_EVENT_LIST xtv_evt_list = {0};
    LOCATOR xtv_event = {0};
    XTV_EVENT_STATUS_INFO event_status_info ={0};
    XRECORD_REASON record_reason = E_XREC_ERR_REASON_OK;
    USHORT loop_count = 0;
    USHORT max_events_check = 10; /* Considering only first ten events from record list */
    USHORT records_resumed_cnt = 0;

    xtv_evt_filter.xtv_evt_filter_mask = (XTV_EVENT_FILTER_XFILTER_MASK | XTV_EVENT_FILTER_XSORT_MASK);
    xtv_evt_filter.xtv_evt_filter_xfilter_type = XTV_EVENT_XFILTER_TYPE_RECORDED;
    xtv_evt_filter.xtv_evt_filter_xsort_type = XTV_EVENT_XSORT_TYPE_TIME_REVERSE;

    xstatus = ENGAPIXtvEimGetEventList(&xtv_evt_filter, &xtv_evt_list);
    EPGE_DBG(("ResumeRecordsOnSoftwareUpdate:ENGAPIXtvEimGetEventList xstatus[%d] size[%d]", xstatus, xtv_evt_list.xtv_event_id_list_size));

    if ((xstatus == XSTATUS_OK) && (xtv_evt_list.xtv_event_id_list_size > 0))
    {
        if (xtv_evt_list.xtv_event_id_list_size < max_events_check)
        {
            max_events_check = xtv_evt_list.xtv_event_id_list_size; 
        }
        for (loop_count = 0; 
            loop_count < max_events_check && records_resumed_cnt < EPGE_MAX_NUM_TUNERS;
            loop_count++)
        {
            EPGE_DBG(("ResumeRecordsOnSoftwareUpdate: loop[%d] xprog_id[%d]", loop_count, xtv_evt_list.xtv_event_id_list[loop_count]));
            xtv_event.loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_event.loc.xtv_prog_id = xtv_evt_list.xtv_event_id_list[loop_count];
            xstatus = LPS_API_GetXTVEventStatusInfo(&xtv_event, &event_status_info);
            record_reason = event_status_info.xtv_event_record_status_reason;
            EPGE_DBG(("ResumeRecordsOnSoftwareUpdate: xstatus = [%d], record_reason = [%d]", xstatus, record_reason));
            if ((xstatus == XSTATUS_OK) && (record_reason == E_XREC_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE))
            {
                xstatus = LPS_API_ResumeRecording(&xtv_event);
                if (xstatus == XSTATUS_OK)
                {
                    records_resumed_cnt++;
                }
            }
        }
    }
    return xstatus;
}
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */
