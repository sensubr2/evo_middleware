/*****************************************************************************
*  Copyright (c) 2020       : Synamedia
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Cloud sync
*  Task/Module Name    : sek Update sync
*  File Name           : sek_update.c
*  Author              : Kunal Kishor
*  Originated          : 29th Dec 2019
*
******************************************************************************/

/* Threadpool Includes */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include "zlib.h"
#include "type.h"

#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apidld.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apidev.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"

#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "diag_log.h"
#include "apippm.h"
#include "memman_api.h"
#include "dp_db_planner.h"
#include "dp_db_service.h"
#include "cloudsync.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
#include "nwm.h"
#include "cloud_sync.h"
#include "safe_lib.h"
#include "dp_api.h"
#include "db_init.h"
#include "sek_update.h"
#include "vwsc_common.h"
#include "storage.h"
#include "dp_common.h"
#include "db_client_api.h"
#include "service_common.h"
#include "service_api.h"
#include "service_db_cfg.h"

/* Macros and constants */
#define SEK_UPDATE_THREAD_NAME  ("SEK_UPDATE_SYNC_THREAD")
#define SEK_UPDATE_FEATURE_CONFIG               "SEK_UPDATE_FEATURE_CONFIG"
#define SEK_SUPPORT_SERVICELIST_CACHE_FROM_CLOUD    "SUPPORT_SEK_SERVICE_LIST_CACHE_FROM_CLOUD"
#define ENABLE_SERVICE_LIST_UPDATE_ON_CONNECTION_CHANGE_EVENT    "ENABLE_SERVICE_LIST_UPDATE_ON_CONNECTION_CHANGE_EVENT"
#define MAX_SEK_UPDATE_SYNC_SESSIONS (1)
#define MAX_SEK_UPDATE_SYNC_URL_LENGTH (256)
#define MAX_SEK_UPDATE_MEDIA_FILED_LENGTH (512)
#define SERVICE_LOGO_UPDATE_PAGE_SIZE (40)
#define SERVICE_LIST_UPDATE_PAGE_SIZE (150)
#define MAX_SEK_APP_INFO_DESC_LENGTH  (512)
#define CTAP_SEK_UPDATE_SYNC_ENDPOINT "ctap/r1.3.0/channels/tuningInfo"
#define CTAP_SERVICE_LOGO_URI_UPDATE_SYNC_ENDPOINT "ctap/r1.3.0/channels"
#define CTAP_SHARED_CHANNELS_ENDPOINT "ctap/r1.6.0/shared/channels"
#define CTAP_CLIENT_TOKEN_ENDPOINT "ctap/r1.6.0/personal/clientToken"
#define SEK_UPDATE_MAX_UPDATE_STATUS_CLIENTS 1
#define MAX_CLIENT_TOKEN_LENGTH       (256)

/* Required updates read from config files */
#define CLIENT_CONFIG_CLOUD_SYNC_SEK_UPDATE            "CLIENT_CONFIG_CLOUD_SYNC_SEK_UPDATE"
#define CLIENT_CONFIG_CLOUD_SYNC_CHANNEL_LOGO_UPDATE   "CLIENT_CONFIG_CLOUD_SYNC_CHANNEL_LOGO_UPDATE"
#define CLIENT_CONFIG_CLOUD_SYNC_CHANNEL_LIST_UPDATE   "CLIENT_CONFIG_CLOUD_SYNC_CHANNEL_LIST_UPDATE"

/* Deployment modes of STBs in strings */
#define CLIENT_CONFIG_DEPLOYMENT_MODE_DTH              "DEPLOYMENT_MODE_DTH"
#define CLIENT_CONFIG_DEPLOYMENT_MODE_IPMDU            "DEPLOYMENT_MODE_IPMDU"
#define CLIENT_CONFIG_DEPLOYMENT_MODE_IPTVUNICAST      "DEPLOYMENT_MODE_IPTV_UNICAST"

/* Maximum number of STB modes(DTH, IP Unicast, IP Multicast) supported */
#define MAXIMUM_NUMBER_OF_STB_MODES_SUPPORTED      (3)

/* Timer Constant */
#define SEK_UPDATE_SYNC_RANDOM_TIME_HUNDRED_SEC    (100) /*Seconds*/
#define SEK_UPDATE_SYNC_TIME_DELAY_ZERO_SEC        (0) /*Seconds*/
#define SEK_UPDATE_SYNC_TIME_DELAY_24_HR_IN_MINS   (1440) /*minutes*/
#define SEK_UPDATE_SYNC_TIME_DELAY_10_MINS         (10) /*minutes*/

#define SERVICE_LOGO_UPDATE_SYNC_TIME_DELAY_5_MINS (5) /*minutes*/
#define SEK_UPDATE_SYNC_TIME_RETRY_15_MIN_IN_MINS  (15) /*minutes*/
#define SEK_UPDATE_MAX_RETRY_COUNT                 (3)

#define MAX_CONTENT_LEN_STRING_SIZE (128)
#define MAX_HTTP_HEADERS (10)
#define HTTP_RESPONSE_COMPRESSED_HEADER "Content-Encoding: gzip"
#define HTTP_RESPONSE_COMPRESSED_HEADER_LENGTH 22
#define APPROXIMATE_UNCOMPRESSED_DATA_LEN(COMPRESSED_DATA_LEN)  (COMPRESSED_DATA_LEN * 20 + 512)

#define IS_RECOVERABLE_ERROR(http_code) \
            ((http_code == HTTP_STATUS_CODE_500)||(http_code == HTTP_STATUS_CODE_502)||(http_code == HTTP_STATUS_CODE_503))

#define CHECK_IF_THIS_UPDATE_NEEDED(update_type) \
            ((f_active_deployment_mode != DEPLOYMENT_MODE_INVALID) && \
                ((update_type == SEK_UPDATE_EVENT_TYPE_SEK && \
                    f_cloud_update_info[f_active_deployment_mode].config_sek_update_needed) \
                || (update_type == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI && \
                    f_cloud_update_info[f_active_deployment_mode].config_channel_logo_update_needed) \
                || (update_type == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST && \
                    f_cloud_update_info[f_active_deployment_mode].config_channel_list_update_needed)))

typedef enum _sek_update_sync_event_type_
{
    SEK_UPDATE_SYNC_EVENT_TYPE_CONN_STATUS_CHANGE,
    SEK_UPDATE_SYNC_EVENT_TYPE_BAT_UPDATE,
    SEK_UPDATE_SYNC_EVENT_TYPE_TIMER_EXPIRED,
    SEK_UPDATE_SYNC_EVENT_TYPE_HTTP_RESPONSE_RECEIVED,
    SEK_UPDATE_SYNC_EVENT_TYPE_RETRY_ON_RECOVERABLE_ERRORS,
    SEK_UPDATE_SYNC_EVENT_TYPE_DEPMODE_UPDATE,
    SEK_UPDATE_SYNC_EVENT_TYPE_FTI_SETUP_DONE,
    SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG
} SEK_UPDATE_SYNC_EVENT_TYPE;


typedef enum _sek_update_delay_type_
{
    SEK_UPDATE_DELAY_TYPE_RETRY,
    SEK_UPDATE_DELAY_TYPE_IMMEDIATE,
    SEK_UPDATE_DELAY_TYPE_REFRESH
}SEK_UPDATE_DELAY_TYPE;

typedef enum _CLOUD_UPDATE_STATUS_
{
    CLOUD_UPDATE_INVALID = 0,
    CLOUD_UPDATE_WAIT_FOR_CLOUD_RESPONSE,
    CLOUD_UPDATE_DB_UPDATE_PARTIAL,
    CLOUD_UPDATE_DB_UPDATE_DONE,
    CLOUD_UPDATE_IN_RETRY_MODE
} CLOUD_UPDATE_STATUS;

typedef struct _sek_update_sync_resp_payload_
{
    size_t http_resp_payload_len;
    char * http_resp_payload;
} SEK_UPDATE_SYNC_RESP_PAYLOAD;

typedef struct _sek_update_sync_event_payload_
{
    SEK_UPDATE_SYNC_EVENT_TYPE event_type;
    union
    {
        VWS_NWM_CONN_STATUS conn_status;
        BOOLEAN bat_update;
        void* user_data;
        CLSYNC_SERVICE_LIST_UPDATE_PARAMS svc_list_update_params;
    } sync_event_payload;
} SEK_UPDATE_SYNC_EVENT_PAYLOAD;

typedef struct _sek_update_sync_session_
{
    bool is_sess_allocated;
    bool is_http_resp_compressed;
    size_t http_resp_payload_len;
    char * http_resp_payload;
    CLOUD_SYNC_SESSION *cloud_sync_session;
} SEK_UPDATE_SYNC_SESSION;

typedef struct _sek_update_request_data_
{
    SEK_UPDATE_SYNC_SESSION * sync_session;
    SEK_UPDATE_EVENT_TYPE update_type;
    BOOLEAN pagination;
    USHORT page_size;
    USHORT offset;
} SEK_UPDATE_REQUEST_DATA;

typedef struct _sek_update_listener_
{
    SEKUpdateStatusCallback clbk;
    SEK_UPDATE_EVENT_TYPE update_type;
} SEK_UPDATE_LISTENER;

/* Cloud Sync [SEK/LOGO] update info */
typedef struct _CLOUD_SYNC_UPDATE_INFO_
{
    bool config_sek_update_needed;
    bool config_channel_logo_update_needed;
    bool config_channel_list_update_needed;
    DEPLOYMENT_MODE deploy_mode;
} CLOUD_SYNC_UPDATE_INFO;

/* holds CTAP_CLIENT_TOKEN_ENDPOINT response */
typedef struct _client_token_
{
    char *token;
    USHORT token_length;
} CLIENT_TOKEN;

/* static Global variables */
static DEPLOYMENT_MODE f_active_deployment_mode = DEPLOYMENT_MODE_INVALID;
static CLOUD_SYNC_UPDATE_INFO f_cloud_update_info[MAXIMUM_NUMBER_OF_STB_MODES_SUPPORTED] = { \
        {FALSE, FALSE, FALSE, DEPLOYMENT_MODE_INVALID}, \
        {FALSE, FALSE, FALSE, DEPLOYMENT_MODE_INVALID}, \
        {FALSE, FALSE, FALSE, DEPLOYMENT_MODE_INVALID}};

static bool f_service_list_cache_from_cloud = FALSE;
static bool f_enable_service_list_update_on_conn_change_event = TRUE;
static SEK_UPDATE_SYNC_SESSION f_sek_update_sync_sess[MAX_SEK_UPDATE_SYNC_SESSIONS];

/* Network status : Connected or Disconnected */
static VWS_NWM_CONN_STATUS f_sek_update_conn_status = VWS_NWM_CONN_STATUS_NONE;

/* BAT status : BOOTUP or SUBSEQUENT */
static CLOUD_SYNC_BAT_UPDATE f_sek_update_bat_update = CLOUD_SYNC_NOTIF_BAT_INVALID;

/* On BAT update, this is TRUE once update is handled we make it FALSE to
avoid multiple updates in-case STB toggles between TLC and Connected */
static BOOLEAN f_sek_update_bat_changed = FALSE;

/* This is TRUE when LOGO update is yet to trigger or in Progress. If during LOGO update in
 Progress and new BAT triggers, this is made as FALSE to stop current update and retrigger fresh one */
static BOOLEAN f_service_logo_update_needed = FALSE;

/* Randomise value for periodic cloud sync queries [channel line up, SEK,channel Logo] */
static uint32_t f_cloud_sync_periodic_random_delay= 0;
/* Randomise value for Immediate cloud sync [Channel line up and SEK ]*/
static uint32_t f_cloud_sync_immediate_random_delay = 0;
/* Randomise value on BAT update event, to send SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST*/
static uint32_t f_cloud_sync_bat_sync_random_delay = 0;
/* This is TRUE when SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG/SEK_UPDATE_SYNC_EVENT_TYPE_BAT_UPDATE
   pends due to BAT not available/ no network connection.
   later on receiving BAT/network connection, send CHANNELS query immediately */
static BOOLEAN f_channel_list_request_pending = FALSE;

/* Used to hold current user profile type is Adults or not */
static BOOLEAN f_is_currently_in_adults_profile = FALSE;

/* To track cloud update progress */
static CLOUD_UPDATE_STATUS f_cloud_updates_status = CLOUD_UPDATE_INVALID;

static int f_sek_update_retry_counter = 0;
static BOOLEAN f_sek_update_request_pending = FALSE;
static ULONG f_sek_update_timer_id = API_TIMER_ID_INVALID;
static SYSTEMITC_API_QUEUE f_sek_update_sync_queue_handle = {0};
static SYSTEMUTIL_CTX_Context f_sek_update_sysutil_ctx;
static SEK_UPDATE_LISTENER f_sek_update_listeners[SEK_UPDATE_MAX_UPDATE_STATUS_CLIENTS] = {NULL};
static CLIENT_TOKEN f_client_token = {NULL, 0};

/* Internal function prototypes */
static BOOLEAN IsFreeSekUpdateSyncSessionAvailable(void);
static SEK_UPDATE_SYNC_SESSION *GetFreeSekUpdateSyncSession(void);
static void FreeSekUpdateSyncSessionResources(SEK_UPDATE_REQUEST_DATA *request_data);
static void FreeSekUpdateSyncSessionPayload(SEK_UPDATE_REQUEST_DATA *request_data);
static SYSTEM_STATUS HandleGetRequest(SEK_UPDATE_REQUEST_DATA *request_data);
static void SekUpdateSyncHttpAsyncNotificationCB(HTTP_API_Handle_t *sessionHandle,
                                    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData);
static size_t SekUpdateSyncHttpHeaderCB(const char *buffer, size_t size, size_t nitems, void *outstream);
static size_t SekUpdateSyncHttpWriteCB(const char *buffer, size_t size, size_t nitems, void *userdata);
static void *SekUpdateTask(void *args);
static SYSTEM_STATUS HandleParseAndUpdate(_in_ SEK_UPDATE_REQUEST_DATA *request_data);
static SYSTEM_STATUS HandleClientTokenResponse(_in_ SEK_UPDATE_REQUEST_DATA *request_data);
static void HandleConnStatusAndBATNotif(void *notif_payload);
static void HandleConnAndBatUpdate(uintptr_t event);
static void StartSekUpdate(SEK_UPDATE_REQUEST_DATA *request_data);
static void StartUpdate(SEK_UPDATE_EVENT_TYPE update_type);
static void HandleAsyncResponse(SEK_UPDATE_REQUEST_DATA *request_data);
static void RandomRetryTimerExpiryCb(ULONG timer_id, TAG param);
static void StopRandomSyncTimer(void);
static void StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE update_ype, SEK_UPDATE_DELAY_TYPE delay_type);
static ULONG GetUpdateDelay(SEK_UPDATE_EVENT_TYPE update_type, SEK_UPDATE_DELAY_TYPE delay_type);
static UBYTE *SekUpdateSyncEvent2Str(_in_ SEK_UPDATE_SYNC_EVENT_TYPE event);
static BOOLEAN ParseAndUpdateSEKValue(SYSTEMUTIL_JSON_Item channel_object, DP_SEK_LCN_UPDATE_PL *sek_lcn_array);
static BOOLEAN ParseAndUpdateServiceLogoURI(SYSTEMUTIL_JSON_Item channel_object, char** logo_url);
static BOOLEAN ParseAndUpdateAppInfo(SYSTEMUTIL_JSON_Item channel_object, char** app_info, uint16_t* app_info_len);
static void HandleUpdates(uintptr_t event);
static void ReadConfigFile(void);
static void HandleUnicastDeploymentModeServiceFetch(uintptr_t event);
static const char* FetchDeploymentModeInStrings(DEPLOYMENT_MODE dep_mode);
static void GetRequiredUpdatesOfAllDeploymentModes(SYSTEMCONFIG_HANDLE config_handle);
static SYSTEM_STATUS UnzipCompressedResponse(SEK_UPDATE_REQUEST_DATA *request_data);
static HTTP_API_Slist_t* CreateSlist(const char* headers[], USHORT headers_len);
static void StartUserProfileChannelsUpdate(void);

/******************* External Functions definition ***************************/

/******************************************************************************
*  Function Name : SEK_UPDATE_Init
******************************************************************************/
SYSTEM_STATUS SEK_UPDATE_Init(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    CLOUD_SYNC_CONN_STATUS_CB notif;
    SYSTEMUTIL_THR_Thread_t sek_update_thread = SYSTEMUTIL_THR_INITIALIZER;

    DIAG_DECLARE_FUNCTION("SEK_UPDATE_Init");

    notif.notif_cb = HandleConnStatusAndBATNotif;
    notif.notif_type = CLOUD_SYNC_NOTIF_TYPE_CONN_STATUS | CLOUD_SYNC_NOTIF_TYPE_BAT_UPDATE | CLOUD_SYNC_NOTIF_TYPE_DEP_MODE_SYNC_EVENT;

    if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&sek_update_thread,
                                                                  CLOUD_SYNC_CONFIG_FILE,
                                                                  SEK_UPDATE_THREAD_NAME)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("initialization of sync thread params from config file has failed"));
    }
    else if (VWS_STATUS_OK != VWS_ctxGet(&f_sek_update_sysutil_ctx))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("VWS_ctxGet failed  "));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMITC_API_CreateEventQueue(&f_sek_update_sync_queue_handle)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("thread event queue creation failure"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_Create(&sek_update_thread,
                                               SEK_UPDATE_THREAD_NAME,
                                               SekUpdateTask,
                                               NULL,
                                               NULL)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("vod dld sync thread creation failed"));
    }

    /* register connectivity, deployment mode change and BAT Update change callback with cloud sync module */
    else if (SYSTEM_STATUS_OK != (status = CLOUD_SYNC_RegisterNotifCallback(CLOUD_SYNC_NOTIF_CLIENT_SEK_UPDATE, &notif)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Cloud Sync conn and bat update registration has failed \n"));
    }
    else
    {
        status = SYSTEM_STATUS_OK;

        ReadConfigFile();

        DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("SEK_UPDATE_Init() is succesfull"));
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SEK_UPDATE_Init() is succesfull"));
    }

    return status;
}

/******************************************************************************
*  Function Name : SEK_UPDATE_RegisterUpdateStatusHandler
******************************************************************************/
SYSTEM_STATUS SEK_UPDATE_RegisterUpdateStatusHandler(SEK_UPDATE_EVENT_TYPE update_type, SEKUpdateStatusCallback handler)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    uint8_t idx = 0;
    DIAG_DECLARE_FUNCTION("SEK_UPDATE_RegisterUpdateStatusHandler");

    for (; idx < SEK_UPDATE_MAX_UPDATE_STATUS_CLIENTS; idx++)
    {
        if (f_sek_update_listeners[idx].clbk == NULL)
        {
            f_sek_update_listeners[idx].clbk = handler;
            f_sek_update_listeners[idx].update_type = update_type;
            status = SYSTEM_STATUS_OK;
            break;
        }
    }

    return status;
}

/******************************************************************************
*  Function Name : SEK_UPDATE_TriggerServiceListUpdate
******************************************************************************/
SYSTEM_STATUS SEK_UPDATE_TriggerServiceListUpdate(CLSYNC_SERVICE_LIST_UPDATE_PARAMS svc_list_update_params)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SEK_UPDATE_SYNC_EVENT_PAYLOAD event_payload = {0};

    DIAG_DECLARE_FUNCTION("SEK_UPDATE_TriggerServiceListUpdate");

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SEK_UPDATE_TriggerServiceListUpdate"));

    event_payload.event_type = SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG;
    event_payload.sync_event_payload.svc_list_update_params = svc_list_update_params;

    status = SYSTEMITC_API_PostEvent(&f_sek_update_sync_queue_handle,
                                        (uint32_t)event_payload.event_type , /* Event Type*/
                                        &event_payload, /* Payload */
                                        sizeof(SEK_UPDATE_SYNC_EVENT_PAYLOAD));

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Event post failed %d",status));
    }

    return (status);
}

SYSTEM_STATUS SEK_UPDATE_GetClientToken(char *client_token_buffer, USHORT *buffer_size)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("SEK_UPDATE_GetClientToken");

    do
    {
        if ((client_token_buffer == NULL) || (buffer_size == NULL) || (*buffer_size < MAX_CLIENT_TOKEN_LENGTH))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Invalid param, either null param or not passed minimum buffer size:%d ", MAX_CLIENT_TOKEN_LENGTH));
            break;
        }

        if (f_client_token.token_length == 0)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("No Cached client token available "));
            break;
        }

        memset_s(client_token_buffer, (rsize_t)*buffer_size, '\0', (rsize_t)*buffer_size);
        *buffer_size = (uint16_t)snprintf((char*)client_token_buffer, (size_t)MAX_CLIENT_TOKEN_LENGTH,
            "%s", f_client_token.token);

        status = SYSTEM_STATUS_OK;
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SEK_UPDATE_GetClientToken output return token [%s] token_length [%d]", client_token_buffer, *buffer_size));

    } while (0);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Get Client Token failed %d",status));
    }
    return (status);
}

/******************* Internal Functions definition ***************************/

static void ReadConfigFile(void)
{
    SYSTEMCONFIG_HANDLE  config_handle = SYSTEMCONFIG_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("ReadConfigFile");

    if(SYSTEMCONFIG_OpenFile( (char*)CLOUD_SYNC_CONFIG_FILE, &config_handle) != SYSTEMCONFIG_STATUS_OK)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Failed to open cloud_sync.cfg file"));
    }
    else if(!SYSTEM_STATUS_IS_OK((SYSTEMCONFIG_GetBooleanValue(
                                                    config_handle,
                                                    SEK_UPDATE_FEATURE_CONFIG,
                                                    SEK_SUPPORT_SERVICELIST_CACHE_FROM_CLOUD,
                                                     &f_service_list_cache_from_cloud))))
    {
        f_service_list_cache_from_cloud = FALSE;
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SEK_SUPPORT_SERVICELIST_CACHE_FROM_CLOUD read has failed; By default not supported"));
    }
    else if(!SYSTEM_STATUS_IS_OK((SYSTEMCONFIG_GetBooleanValue(
                                                    config_handle,
                                                    SEK_UPDATE_FEATURE_CONFIG,
                                                    ENABLE_SERVICE_LIST_UPDATE_ON_CONNECTION_CHANGE_EVENT,
                                                     &f_enable_service_list_update_on_conn_change_event))))
    {
        f_enable_service_list_update_on_conn_change_event = TRUE;
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("ENABLE_SERVICE_LIST_UPDATE_ON_CONNECTION_CHANGE_EVENT read has failed; By default vws connection status event handled"));
    }

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("ENABLE_SERVICE_LIST_UPDATE_ON_CONNECTION_CHANGE_EVENT supported %d", f_enable_service_list_update_on_conn_change_event));
    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SEK_SUPPORT_SERVICELIST_CACHE_FROM_CLOUD supported %d", f_service_list_cache_from_cloud));

    if(config_handle != SYSTEMCONFIG_HANDLE_INVALID)
    {
        GetRequiredUpdatesOfAllDeploymentModes(config_handle);
        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_CloseFile(config_handle)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Failed to close cloud_sync.cfg file"));
        }
    }
}

static const char* FetchDeploymentModeInStrings(DEPLOYMENT_MODE dep_mode)
{
    DIAG_DECLARE_FUNCTION("FetchDeploymentModeInStrings");

    switch(dep_mode)
    {
        case DEPLOYMENT_MODE_DTH:
            return (const char *)CLIENT_CONFIG_DEPLOYMENT_MODE_DTH;
        case DEPLOYMENT_MODE_IPMDU:
            return (const char *)CLIENT_CONFIG_DEPLOYMENT_MODE_IPMDU;
        case DEPLOYMENT_MODE_UNICAST:
            return (const char *)CLIENT_CONFIG_DEPLOYMENT_MODE_IPTVUNICAST;
        default :
            return (const char *)"NULL";
    }
}

static void GetRequiredUpdatesOfAllDeploymentModes(SYSTEMCONFIG_HANDLE config_handle)
{
    DEPLOYMENT_MODE      deploy_index  = DEPLOYMENT_MODE_INVALID;

    DIAG_DECLARE_FUNCTION("GetRequiredUpdatesOfAllDeploymentModes");

    for(deploy_index = DEPLOYMENT_MODE_DTH; deploy_index <= DEPLOYMENT_MODE_UNICAST; deploy_index++)
    {
        f_cloud_update_info[deploy_index].deploy_mode = deploy_index;
#ifdef ENABLE_CLOUD_SYNC_SEK_UPDATE
        if(!SYSTEM_STATUS_IS_OK((SYSTEMCONFIG_GetBooleanValue(
                                            config_handle,
                                            (const char *)CLIENT_CONFIG_CLOUD_SYNC_SEK_UPDATE,
                                            FetchDeploymentModeInStrings(deploy_index),
                                             &f_cloud_update_info[deploy_index].config_sek_update_needed))))
        {
            f_cloud_update_info[deploy_index].config_sek_update_needed = FALSE;
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("config_sek_update_needed read has failed; By default not supported"));
        }
#endif /* ENABLE_CLOUD_SYNC_SEK_UPDATE */
#ifdef ENABLE_CLOUD_SYNC_CHANNEL_LOGO_UPDATE
        if(!SYSTEM_STATUS_IS_OK((SYSTEMCONFIG_GetBooleanValue(
                                            config_handle,
                                            (const char *)CLIENT_CONFIG_CLOUD_SYNC_CHANNEL_LOGO_UPDATE,
                                            FetchDeploymentModeInStrings(deploy_index),
                                             &f_cloud_update_info[deploy_index].config_channel_logo_update_needed))))
        {
            f_cloud_update_info[deploy_index].config_channel_logo_update_needed = FALSE;
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("config_channel_logo_update_needed read has failed; By default not supported"));
        }
#endif /* ENABLE_CLOUD_SYNC_CHANNEL_LOGO_UPDATE */
        if(!SYSTEM_STATUS_IS_OK((SYSTEMCONFIG_GetBooleanValue(
                                            config_handle,
                                            (const char *)CLIENT_CONFIG_CLOUD_SYNC_CHANNEL_LIST_UPDATE,
                                            FetchDeploymentModeInStrings(deploy_index),
                                             &f_cloud_update_info[deploy_index].config_channel_list_update_needed))))
        {
            f_cloud_update_info[deploy_index].config_channel_list_update_needed = FALSE;
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("config_channel_list_update_needed read has failed; By default not supported"));
        }

        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("deploy_mode[%s] config_sek_update_needed[%u] config_channel_logo_update_needed[%u] config_channel_list_update_needed[%u] ",
            FetchDeploymentModeInStrings(f_cloud_update_info[deploy_index].deploy_mode),
            f_cloud_update_info[deploy_index].config_sek_update_needed, f_cloud_update_info[deploy_index].config_channel_logo_update_needed,
            f_cloud_update_info[deploy_index].config_channel_list_update_needed));
    }
}

/******************************************************************************
*  Function Name : HandleConnStatusAndBATNotif
******************************************************************************/
static void HandleConnStatusAndBATNotif(void *notif_payload)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SEK_UPDATE_SYNC_EVENT_PAYLOAD event_payload = {0};
    CLOUD_SYNC_EVENT_CHANGE_NOTIF *notif = (CLOUD_SYNC_EVENT_CHANGE_NOTIF *)notif_payload;

    DIAG_DECLARE_FUNCTION("HandleConnStatusAndBATNotif");

    if (notif_payload == NULL)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Notification payload is NULL...!! \n"));
        return;
    }
    else if (notif->notif_type == CLOUD_SYNC_NOTIF_TYPE_CONN_STATUS)
    {
        f_sek_update_conn_status = notif->notif_payload.conn_status;
        DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("Notified network Connection (%d)",
            f_sek_update_conn_status));
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Notified network Connection (%d)",
            f_sek_update_conn_status));
        event_payload.event_type = SEK_UPDATE_SYNC_EVENT_TYPE_CONN_STATUS_CHANGE;
    }
    else if (notif->notif_type == CLOUD_SYNC_NOTIF_TYPE_BAT_UPDATE)
    {
        f_sek_update_bat_update = notif->notif_payload.bat_update;
        f_sek_update_bat_changed = TRUE;
        DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("Notified BAT Update  (%d)", f_sek_update_bat_update));
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Notified BAT Update  (%d)", f_sek_update_bat_update));
        event_payload.event_type = SEK_UPDATE_SYNC_EVENT_TYPE_BAT_UPDATE;
    }
    else if (notif->notif_type == CLOUD_SYNC_NOTIF_TYPE_DEP_MODE_SYNC_EVENT)
    {
        DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("Notified Depmode update "));
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Notified Depmode update "));
        event_payload.event_type = SEK_UPDATE_SYNC_EVENT_TYPE_DEPMODE_UPDATE;
    }
    else if (notif->notif_type == CLOUD_SYNC_NOTIF_TYPE_FTI_SETUP_DONE)
    {
        DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("Notified FTI Setup done"));
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Notified FTI Setup done"));
        event_payload.event_type = SEK_UPDATE_SYNC_EVENT_TYPE_FTI_SETUP_DONE;
    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HandleConnStatusBATNotif called with"
            " invalid notif type (%d) ", notif->notif_type));
        return;
    }

    /* Send event to SEK Update sync task */
    status = SYSTEMITC_API_PostEvent(&f_sek_update_sync_queue_handle,
                                            (uint32_t)event_payload.event_type , /* Event Type*/
                                            &event_payload, /* Payload */
                                            sizeof(SEK_UPDATE_SYNC_EVENT_PAYLOAD));
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Event post failed %d",status));
    }
}

/*******************************************************************************
 *
 *  Function Name : SekUpdateTask
 *  Description   : This is the function handler for vod download background sync Task.
 *  Parameters    : [in]args - Task arguments
 *  Changes       :
 *  Returns       : NULL - always
 *
 ******************************************************************************/
static void *SekUpdateTask(void *args)
{
    uintptr_t           event;
    size_t              payload_size = 0U;
    UBYTE               payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    SYSTEM_STATUS       itc_status = SYSTEMITC_NOT_OK;
    SEK_UPDATE_SYNC_EVENT_PAYLOAD  *event_pld = NULL;
    SEK_UPDATE_EVENT_TYPE update_type = SEK_UPDATE_EVENT_TYPE_UNDEFINED;
    CLSYNC_SERVICE_LIST_UPDATE_PARAMS svc_list_update_params = {FALSE, FALSE};

    /*lint -save -e716 */
    while(true)
    /*lint -restore */
    {
        itc_status = SYSTEMITC_API_PendEvent(&f_sek_update_sync_queue_handle,
                                             SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK == itc_status)
        {
            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            itc_status = SYSTEMITC_API_ReadEvent(&f_sek_update_sync_queue_handle,
                                                 &event,
                                                 (void *)payload,
                                                 &payload_size);

            if (SYSTEMITC_OK == itc_status)
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SekUpdateTask event  %s",
                    SekUpdateSyncEvent2Str(event)));
                event_pld = (SEK_UPDATE_SYNC_EVENT_PAYLOAD *)payload;
                switch (event)
                {
                    case SEK_UPDATE_SYNC_EVENT_TYPE_FTI_SETUP_DONE:
                        /* User may select DEPLOYMENT mode and again go back and select another one,
                        therefore we are waiting for FINISH of FTI and then start update activity */
                        /* no break required, should continue */
                    case SEK_UPDATE_SYNC_EVENT_TYPE_BAT_UPDATE:
                        /* DEPMODE_UPDATE is triggered only incase of FTI, therfore we are
                         dependent on BAT_UPDATE to get active deployment mode */
                        f_active_deployment_mode = ENGAPIStorageGetDeploymentMode();
                        DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("ENGAPIStorageGetDeploymentMode() deploy_mode[%d]",
                        f_active_deployment_mode));
                        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("ENGAPIStorageGetDeploymentMode() deploy_mode[%d]",
                        f_active_deployment_mode));
                        /* no break required, should continue */
                    case SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG:
                        /*may need to flush the acquired DB*/
                        (void)DBS_API_ResetDb((DBS_DB_SERVICE_TYPE)DBS_DB_SERVICE_TYPE_IP);
                        if (event == SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG)
                        {
                            svc_list_update_params = event_pld->sync_event_payload.svc_list_update_params;

                            if (svc_list_update_params.use_existing_profile_type == FALSE)
                            {
                                f_is_currently_in_adults_profile = svc_list_update_params.is_adults_profile;
                            }
                            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("is_currently_in_adults_profile[%d] use_existing_profile_type[%d]",
                                f_is_currently_in_adults_profile, svc_list_update_params.use_existing_profile_type));
                        }
                        /* no break required, should continue */
                    case SEK_UPDATE_SYNC_EVENT_TYPE_CONN_STATUS_CHANGE:
                    case SEK_UPDATE_SYNC_EVENT_TYPE_DEPMODE_UPDATE:
                        /* fetch randomization delay [milliseconds] for immediate sync */
                        /* Duration define in CFG file range from[0 to CLIENT_ID_SEK_IMMEDIATE_UPDATE-1]*/
                         ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_SEK_IMMEDIATE_UPDATE, &f_cloud_sync_immediate_random_delay);
                         /* fetch randomized delay [milliseconds] for periodic sync */
                         /* Duration define in CFG file range from [0 to CLIENT_ID_SEK_PERIODIC_UPDATE-1]*/
                         ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_SEK_PERIODIC_UPDATE, &f_cloud_sync_periodic_random_delay);

                         /* fetch random delay value on BAT update event, to send SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST */
                         ENGAPISystemGetClientRandomizedDelayDuration(CLIENT_ID_BAT_SYNC_DELAY, &f_cloud_sync_bat_sync_random_delay);

                        /* Incase of non-FTI, there will no SEK_UPDATE_SYNC_EVENT_TYPE_FTI_SETUP_DONE notification
                        hence explicity checking if FTI SETUP is done */
                        if(TRUE == ENGAPIStorageIsSetupDone())
                        {
                            if(f_active_deployment_mode == DEPLOYMENT_MODE_INVALID)
                            {
                                f_active_deployment_mode = ENGAPIStorageGetDeploymentMode();
                            }
                            HandleUpdates(event);
                        }
                    break;

                    case SEK_UPDATE_SYNC_EVENT_TYPE_TIMER_EXPIRED:
                    case SEK_UPDATE_SYNC_EVENT_TYPE_RETRY_ON_RECOVERABLE_ERRORS:
                        update_type = (SEK_UPDATE_EVENT_TYPE)(event_pld->sync_event_payload.user_data);

                        if (VWS_NWM_CONN_STATUS_CONNECTED == f_sek_update_conn_status)
                        {
                            /*some error has occured/timer for service list refresh has expired; retrigger the update*/
                            if(update_type == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST)
                            {
                                StartUpdate(SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST);
                            }
                            else if(update_type == SEK_UPDATE_EVENT_TYPE_SEK)
                            {
                                StartUpdate(SEK_UPDATE_EVENT_TYPE_SEK);
                            }
                            else if(update_type == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI)
                            {
                             /* If New BAT arrives during LOGO update, we made logo_update as FALSE in HandleConnAndBatUpdate() */
                                if( f_service_logo_update_needed )
                                {
                                    StartUpdate(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI);
                                }
                                else if(CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SEK))
                                {
                                    f_service_logo_update_needed = FALSE;
                                    StartUpdate(SEK_UPDATE_EVENT_TYPE_SEK);
                                }
                                else if(CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI))
                                {
                                    f_service_logo_update_needed = TRUE;
                                    StartUpdate(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI);
                                }
                            }
                            else if (update_type == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST)
                            {
                                StartUserProfileChannelsUpdate();
                            }
                        }
                        else
                        {
                            if ((update_type == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST) ||
                                (update_type == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST))
                            {
                                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("In disconnected state, timer expired for CHANNEL_LIST, mark channel_list_request_pending as TRUE "));
                                f_channel_list_request_pending = TRUE;
                            }

                            f_sek_update_bat_changed = TRUE;
                        }
                    break;

                    case SEK_UPDATE_SYNC_EVENT_TYPE_HTTP_RESPONSE_RECEIVED:
                        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("event_pld [%x] ", event_pld));
                        HandleAsyncResponse(event_pld->sync_event_payload.user_data);
                    break;

                    default:
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("Unhandled Event"));
                    break;
                }
            }
            else
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMITC_API_ReadEvent failed, itc_status = 0x%X",
                                    itc_status));
            }
        }
        else
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMITC_API_PendEvent failed, itc_status = 0x%X",
                                itc_status));
        }
    }

    return NULL;
}

/******************************************************************************
*  Function Name : GetFreeSekUpdateSyncSession
******************************************************************************/
static BOOLEAN IsFreeSekUpdateSyncSessionAvailable(void)
{
    BOOLEAN found = FALSE;
    uint8_t idx = 0;

    DIAG_DECLARE_FUNCTION("IsFreeSekUpdateSyncSessionAvailable");

    for (; idx < MAX_SEK_UPDATE_SYNC_SESSIONS; idx++)
    {
        if (f_sek_update_sync_sess[idx].is_sess_allocated == FALSE)
        {
            found = TRUE;
            break;
        }
    }
    DIAG_LOG_INFO(cloud_sync_diag_segment_id, (" returns with found:%d\n",found));
    return found;
}

static SEK_UPDATE_SYNC_SESSION *GetFreeSekUpdateSyncSession(void)
{
    SEK_UPDATE_SYNC_SESSION *sync_session = NULL;
    uint8_t idx = 0;

    DIAG_DECLARE_FUNCTION("GetFreeSekUpdateSyncSession");

    for (; idx < MAX_SEK_UPDATE_SYNC_SESSIONS; idx++)
    {
        if (f_sek_update_sync_sess[idx].is_sess_allocated == FALSE)
        {
            memset_s(&f_sek_update_sync_sess[idx], sizeof(SEK_UPDATE_SYNC_SESSION), 0,
                sizeof(SEK_UPDATE_SYNC_SESSION));
            f_sek_update_sync_sess[idx].is_sess_allocated = TRUE;
            sync_session = &f_sek_update_sync_sess[idx];
            f_sek_update_request_pending = FALSE;
            break;
        }
        else
        {
            f_sek_update_request_pending = TRUE;
        }
    }
    return sync_session;
}

/******************************************************************************
*  Function Name : FreeSekUpdateSyncSessionResources()
******************************************************************************/
static void FreeSekUpdateSyncSessionResources(SEK_UPDATE_REQUEST_DATA *request_data)
{
    DIAG_DECLARE_FUNCTION("FreeSekUpdateSyncSessionResources");

    if (request_data == NULL || request_data->sync_session == NULL)
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("sync_session is NULL ....!!\n"));
    }
    else
    {
        /* free sync sessions if valid */
        if (request_data->sync_session->cloud_sync_session != NULL)
        {
            (void)CLOUD_SYNC_FreeSession(request_data->sync_session->cloud_sync_session);
            request_data->sync_session->cloud_sync_session = NULL;
        }
        request_data->sync_session->is_sess_allocated = FALSE;
    }
    return;
}

/******************************************************************************
*  Function Name : FreeSekUpdateSyncSessionPayload()
******************************************************************************/
static void FreeSekUpdateSyncSessionPayload(SEK_UPDATE_REQUEST_DATA *request_data)
{
    DIAG_DECLARE_FUNCTION("FreeSekUpdateSyncSessionPayload");

    if (request_data == NULL || request_data->sync_session == NULL)
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("sync_session is NULL ....!!\n"));
    }
    else
    {
        /* reset sync data payload, if valid */
        if (request_data->sync_session->http_resp_payload != NULL)
        {
            CLOUD_SYNC_Free(request_data->sync_session->http_resp_payload);
            request_data->sync_session->http_resp_payload = NULL;
        }

        /* reset session structure */
        memset_s(request_data->sync_session, sizeof(SEK_UPDATE_SYNC_SESSION), 0, sizeof(SEK_UPDATE_SYNC_SESSION));
    }
    return;
}


static void HandleUnicastDeploymentModeServiceFetch(uintptr_t event)
{
    DIAG_DECLARE_FUNCTION("HandleUnicastDeploymentModeServiceFetch");

    /*the flow comes here for any change in connection status or deployment mode change*/
    if(f_service_list_cache_from_cloud == TRUE)
    {
        /*stop anytimers*/
        StopRandomSyncTimer();

        if(VWS_NWM_CONN_STATUS_CONNECTED == f_sek_update_conn_status)
        {
            f_channel_list_request_pending = FALSE;
            if (event == SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG && IsFreeSekUpdateSyncSessionAvailable())
            {
                /* No Random delay required incase of EPG triggered sync event */
                StartUpdate(SEK_UPDATE_EVENT_TYPE_CLIENT_TOKEN);
            }
            else
            {
                /*Network connected Start the service list Fetch*/
                DIAG_LOG_INFO(cloud_sync_diag_segment_id,("VWS_NWM_CONN_STATUS_CONNECTED == f_sek_update_conn_status start update with randomization"));
                StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST, SEK_UPDATE_DELAY_TYPE_IMMEDIATE);
            }
        }
        else
        {
            /*may need to flush the acquired DB*/
            (void)DBS_API_ResetDb((DBS_DB_SERVICE_TYPE)DBS_DB_SERVICE_TYPE_IP);
        }
    }
    else
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,(" Donot take any aciton; Service List fetch is not supporte for this project"));
    }
}


/******************************************************************************
*  Function Name : HandleConnStatusAndBATNotif
******************************************************************************/
static void HandleUpdates(uintptr_t event)
{
    DIAG_DECLARE_FUNCTION("HandleUpdates");

    if(ENGAPIStorageGetDeploymentMode() == DEPLOYMENT_MODE_UNICAST)
    {
        /*Unicast mode of deployment is not coupled with BAT updates; hence bifurcating the flow*/
        /*TODO: clear the existing service DB; mode of deployment is changed*/
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Unicast HandleUpdates with event[%d] channel_list_request_pending[%d] enable_service_list_update_on_conn_change_event[%d] ",
        event, f_channel_list_request_pending, f_enable_service_list_update_on_conn_change_event));

        if((event == SEK_UPDATE_SYNC_EVENT_TYPE_CONN_STATUS_CHANGE) &&
            (f_channel_list_request_pending == FALSE) &&
            (f_enable_service_list_update_on_conn_change_event == FALSE))
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("In unicast mode, Ignore SEK_UPDATE_SYNC_EVENT_TYPE_CONN_STATUS_CHANGE event based on config"));
        }
        else
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,("Unicast Deployment Mode; Handle Updates"));
            HandleUnicastDeploymentModeServiceFetch(event);
        }
    }
    else
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,("NON Unicast Deployment Mode; Handle Updates"));
        /*merge onto the existing service fetch flow*/
        HandleConnAndBatUpdate(event);
    }
}

/******************************************************************************
*  Function Name : HandleConnStatusAndBATNotif
******************************************************************************/
static void HandleConnAndBatUpdate(uintptr_t event)
{
    BOOLEAN is_set_service_in_active_profile_bit = FALSE;
    SYSTEM_STATUS sys_status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("HandleConnAndBatUpdate");

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("HandleConnAndBatUpdate ENTRY f_sek_update_request_pending[%u] "
        "f_service_logo_update_needed[%u] f_cloud_updates_status[%u] ", f_sek_update_request_pending, f_service_logo_update_needed, f_cloud_updates_status));
    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("HandleConnAndBatUpdate ENTRY f_sek_update_conn_status :%u  f_sek_update_bat_changed %s"
        " f_sek_update_bat_update %u", f_sek_update_conn_status, f_sek_update_bat_changed ? "TRUE" : "FALSE" , f_sek_update_bat_update));

    if(CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI) && CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SEK))
    {
        if (event == SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG)
        {
            /* when EPG request event, set as TRUE to process the request */
            f_sek_update_bat_changed = TRUE;
        }

        if (f_sek_update_bat_changed && (VWS_NWM_CONN_STATUS_CONNECTED == f_sek_update_conn_status))
        {
            /*Stop the Running timer if any thing is running, Incase Of Boot up and pending request.  */
            StopRandomSyncTimer();
            if ((f_sek_update_bat_update == CLOUD_SYNC_NOTIF_BAT_ON_BOOT_UP) ||
                (f_sek_update_request_pending == TRUE) ||
                (event == SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG))
            {
                /*If service logo uri update in progress, will not get free session and StartUpdate will return after updating as pending request.*/
                StartUpdate(SEK_UPDATE_EVENT_TYPE_SEK);
            }
            else
            {
                if(f_service_logo_update_needed == TRUE && (f_cloud_updates_status == CLOUD_UPDATE_WAIT_FOR_CLOUD_RESPONSE ||
                    f_cloud_updates_status == CLOUD_UPDATE_DB_UPDATE_PARTIAL))
                {
                    /*BAT update when service logo uri update in progress. Mark f_service_logo_update_needed as false.
                    Start SEK Timer from HandleParseAndUpdate() after finishing current request.*/
                    f_service_logo_update_needed = FALSE;
                }
                else
                {
                    f_service_logo_update_needed = FALSE;
                    StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_SEK, SEK_UPDATE_DELAY_TYPE_REFRESH);
                }
            }
        }
        else if(f_service_logo_update_needed && (VWS_NWM_CONN_STATUS_CONNECTED == f_sek_update_conn_status))
        {
            /*Network disconnected when service logo url timer was running. Stop the timers and run service logo update activity immediately on network restore.*/
            StopRandomSyncTimer();
            StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI, SEK_UPDATE_DELAY_TYPE_REFRESH);
        }
        else if (f_sek_update_bat_changed && (VWS_NWM_CONN_STATUS_CONNECTED != f_sek_update_conn_status))
        {
            /*Mark the request Pending */
            f_sek_update_request_pending = TRUE;
            /*Mark the service logo uri request needed as false. SEK update is priority ans logo uri update will be triggered in that flow. */
            f_service_logo_update_needed = FALSE;
            DIAG_LOG_MIL(cloud_sync_diag_segment_id,(" Mark the Request as pending "));
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,(" Mark the Request as pending "));
        }
        else
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, (" Either BAT or IP Network is not present !!\n"));
        }
    }
    else if(CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SEK))
    {
        if (event == SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG)
        {
            /* when EPG request event, set as TRUE to process the request */
            f_sek_update_bat_changed = TRUE;
        }

        if (f_sek_update_bat_changed && (VWS_NWM_CONN_STATUS_CONNECTED == f_sek_update_conn_status))
        {
            /*Stop the Running timer if any thing is running, Incase Of Boot up and pending request.  */
            StopRandomSyncTimer();
            if ((f_sek_update_bat_update == CLOUD_SYNC_NOTIF_BAT_ON_BOOT_UP) ||
                (f_sek_update_request_pending == TRUE) ||
                (event == SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG))
            {
                /*If any other update in progress, will not get free session and StartUpdate will return after updating as pending request.*/
                StartUpdate(SEK_UPDATE_EVENT_TYPE_SEK);
            }
            else
            {
                StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_SEK, SEK_UPDATE_DELAY_TYPE_REFRESH);
            }
        }
        else if (f_sek_update_bat_changed && (VWS_NWM_CONN_STATUS_CONNECTED != f_sek_update_conn_status))
        {
            /*Mark the request Pending */
            f_sek_update_request_pending = TRUE;
            DIAG_LOG_MIL(cloud_sync_diag_segment_id,(" Mark the Request as pending "));
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,(" Mark the Request as pending "));
        }
        else
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, (" Either BAT or IP Network is not present !!\n"));
        }
    }
    else if(CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI))
    {
        if (f_sek_update_bat_changed && (VWS_NWM_CONN_STATUS_CONNECTED == f_sek_update_conn_status))
        {
            /*Stop the Running timer if any thing is running, Incase Of Boot up and pending request.  */
            StopRandomSyncTimer();
            if ((f_sek_update_bat_update == CLOUD_SYNC_NOTIF_BAT_ON_BOOT_UP) ||
                (f_sek_update_request_pending == TRUE))
            {
                f_service_logo_update_needed = TRUE;
                StartUpdate(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI);
            }
            else
            {
                if(f_service_logo_update_needed == TRUE && (f_cloud_updates_status == CLOUD_UPDATE_WAIT_FOR_CLOUD_RESPONSE ||
                    f_cloud_updates_status == CLOUD_UPDATE_DB_UPDATE_PARTIAL))
                {
                    /*BAT update when service logo uri update in progress. Mark f_service_logo_update_needed as false.
                    Start SEK Timer from HandleParseAndUpdate() after finishing current request.*/
                    f_service_logo_update_needed = FALSE;
                }
                else
                {
                    f_service_logo_update_needed = TRUE;
                    StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI, SEK_UPDATE_DELAY_TYPE_REFRESH);
                }
            }
        }
        else if (f_sek_update_bat_changed && (VWS_NWM_CONN_STATUS_CONNECTED != f_sek_update_conn_status))
        {
            /*Mark the request Pending */
            f_sek_update_request_pending = TRUE;
            /*Mark the service logo uri request needed as false.*/
            f_service_logo_update_needed = FALSE;
            DIAG_LOG_MIL(cloud_sync_diag_segment_id,(" Mark the Request as pending "));
            DIAG_LOG_INFO(cloud_sync_diag_segment_id,(" Mark the Request as pending "));
        }
        else
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, (" Either BAT or IP Network is not present !!\n"));
        }
    }
    else if((CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST)) &&
        ((event == SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG) ||
        (event == SEK_UPDATE_SYNC_EVENT_TYPE_BAT_UPDATE) ||
        (f_channel_list_request_pending == TRUE)) )
    {
        /* cases were channels query needs to be sent,
           1.On getting trigger from EPG (SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG) & BAT received earlier itself.
           2.On BAT update event with CLOUD_SYNC_NOTIF_BAT_ON_SUBSEQUENT
           3.On bootup BAT was not received but got EPG request(will get ignored as BAT not available),
             later on receiving BAT, channels query sent.
           4.Bootup without RF in connected mode, EPG sync request got pending due to no BAT,
             later got into disconnected state and then connect RF- EPG request not processed
             due to diconnected state. Later on network reconnection, need to send the CHANNEL query.
         */
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, (" HandleConnAndBatUpdate inside SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST"));

        if (f_sek_update_bat_changed && (VWS_NWM_CONN_STATUS_CONNECTED == f_sek_update_conn_status))
        {
            /*Stop the Running timer if any thing is running, Incase Of Boot up and pending request.  */
            StopRandomSyncTimer();

            if (((event == SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG) ||
                (f_channel_list_request_pending == TRUE)) &&
                IsFreeSekUpdateSyncSessionAvailable())
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id,("EPG SYNC request processed for event[%d] channel_list_request_pending[%d] ",event , f_channel_list_request_pending));
                f_channel_list_request_pending = FALSE;

                /* No Random delay required incase of EPG triggered sync event
                 Always fetch the clientToken & after the token response is parsed,
                 send channels query only if its non adults profile.*/
                StartUpdate(SEK_UPDATE_EVENT_TYPE_CLIENT_TOKEN);

                if (f_is_currently_in_adults_profile)
                {
                    /* In Adults profile, without calling cloud API, directly mark all
                     services as valid for viewing in service DB and send LTV_SERVICE notification */
                    is_set_service_in_active_profile_bit = TRUE;
                    sys_status = DBS_API_UpdateServiceInActiveProfile(is_set_service_in_active_profile_bit);

                    if (!SYSTEM_STATUS_IS_OK(sys_status))
                    {
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Failed in DBS_API_UpdateServiceInActiveProfile with return_status 0x%08X", sys_status));
                    }
                    else
                    {
                        /* send LTV_SERVICE notification for EPG to refresh the channel lineup cache */
                        sys_status = DB_PostEvent(DP_API_DATA_TYPE_SERVICE, (uint32_t)DP_EV_CLSYNC_CHANNEL_LIST_UPDATE,
                                                        (void*)&f_is_currently_in_adults_profile, (uint32_t)sizeof(BOOLEAN*));
                        if (SYSTEM_STATUS_IS_OK(sys_status))
                        {
                            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("DB_PostEvent successfull for DP_EV_CLSYNC_CHANNEL_LIST_UPDATE"));
                            sys_status = SYSTEM_STATUS_OK;
                        }
                        else
                        {
                            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Failure in DB_PostEvent."));
                            sys_status = SYSTEM_STATUS_NOT_OK;
                        }
                    }
                }
            }
            else
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id,(" Trigger SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST with SEK_UPDATE_DELAY_TYPE_IMMEDIATE "));
                StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST, SEK_UPDATE_DELAY_TYPE_IMMEDIATE);
            }
        }
        else
        {
            /* when request from EPG got pending due to BAT not available OR
               BAT update during offline mode, mark channels request as pending.
             */
            if ((event == SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG) ||
                (f_sek_update_bat_update == CLOUD_SYNC_NOTIF_BAT_ON_SUBSEQUENT))
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id,("EPG SYNC request pending due to BAT not avilable OR BAT update during offline mode"));
                f_channel_list_request_pending = TRUE;
            }
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, (" HandleConnAndBatUpdate NOT triggering SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST sek_update_bat_changed[%d] sek_update_conn_status[%d]\n", f_sek_update_bat_changed, f_sek_update_conn_status));
        }
    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, (" HandleConnAndBatUpdate event[%d] non handled anywhere, NO ACTION \n",event));
    }

    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("HandleConnAndBatUpdate EXIT f_sek_update_request_pending[%u] "
        "f_service_logo_update_needed [%u] f_cloud_updates_status[%u] ", f_sek_update_request_pending, f_service_logo_update_needed, f_cloud_updates_status));
    DIAG_LOG_INFO(cloud_sync_diag_segment_id,("HandleConnAndBatUpdate EXIT f_sek_update_conn_status :%u  f_sek_update_bat_changed %s"
        " f_sek_update_bat_update %u", f_sek_update_conn_status, f_sek_update_bat_changed ? "TRUE" : "FALSE" , f_sek_update_bat_update));

}

/******************************************************************************
*  Function Name : StartUpdate
******************************************************************************/
static void StartUpdate(SEK_UPDATE_EVENT_TYPE update_type)
{
    SEK_UPDATE_REQUEST_DATA *update_request = NULL;
    SYSTEM_STATUS       sys_status = SYSTEMITC_NOT_OK;
    BOOLEAN is_set_service_in_active_profile_bit = FALSE;

    DIAG_DECLARE_FUNCTION("StartUpdate");

    if (NULL == (update_request = CLOUD_SYNC_Malloc(sizeof(SEK_UPDATE_REQUEST_DATA))))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Memory allocation failed...!! \n"));
    }
    else
    {
        update_request->update_type = update_type;
        update_request->offset = 0;
        if(update_type == SEK_UPDATE_EVENT_TYPE_SEK)
        {
            /* Reset service in active profile bit for all services */
            sys_status = DBS_API_UpdateServiceInActiveProfile(is_set_service_in_active_profile_bit);
            if (!SYSTEM_STATUS_IS_OK(sys_status))
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Failed in DBS_API_UpdateServiceInActiveProfile with return_status 0x%08X", sys_status));
            }
        }

        if((update_type == SEK_UPDATE_EVENT_TYPE_SEK) ||
            (update_type == SEK_UPDATE_EVENT_TYPE_CLIENT_TOKEN))
        {
            update_request->pagination = FALSE;
            update_request->page_size = 0;
        }
        else if (update_type == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI)
        {
            update_request->pagination = TRUE;
            update_request->page_size = SERVICE_LOGO_UPDATE_PAGE_SIZE;
        }
        else if ( (update_type == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST ) ||
            (update_type == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST))
        {
            update_request->pagination = TRUE;
            update_request->page_size = SERVICE_LIST_UPDATE_PAGE_SIZE;
        }
        StartSekUpdate(update_request);
    }
}

/******************************************************************************
*  Function Name : StartSekUpdate
******************************************************************************/
static void StartSekUpdate(SEK_UPDATE_REQUEST_DATA *update_request)
{
    SEK_UPDATE_SYNC_SESSION *sync_session = NULL;
    DIAG_DECLARE_FUNCTION("StartSekUpdate");

    if (NULL == (sync_session = GetFreeSekUpdateSyncSession()))
    {
        CLOUD_SYNC_Free(update_request);
        update_request = NULL;
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("GetFreeSekUpdateSyncSession failed...!!\n"));
    }
    else
    {
        CLOUD_SYNC_CreateSession(&sync_session->cloud_sync_session);
        if (sync_session->cloud_sync_session == NULL)
        {
            CLOUD_SYNC_Free(update_request);
            update_request = NULL;
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("CLOUD_SYNC_CreateSession failed...!!\n"));
        }
        else
        {
            update_request->sync_session = sync_session;
            HandleGetRequest(update_request);
        }
    }
}

static HTTP_API_Slist_t* CreateSlist(const char* headers[], USHORT headers_len)
{
    USHORT count = 0U;
    HTTP_API_Slist_t *header_list = NULL;
    HTTP_API_Slist_t *header_list_tmp = NULL;

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("CreateSlist"));

    for(;count < headers_len;count++)
    {
        header_list_tmp = header_list;
        if(!(header_list = HTTP_API_SlistAppend(header_list,headers[count])))
        {
            /*its OK to pass NULL, its handled gracefully.*/
            HTTP_API_SlistFreeAll(header_list_tmp);
            header_list_tmp = NULL;
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("HTTP_API_SlistAppend failed for header : %s",headers[count]));
            break;
        }
    }

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("CreateSlist ptr [0x%p]",header_list));
    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("CreateSlist"));

    return header_list;
}

/******************************************************************************
*  Function Name : HandleGetRequest
******************************************************************************/
static SYSTEM_STATUS HandleGetRequest(SEK_UPDATE_REQUEST_DATA *request_data)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    const char *header_list_arr[] = {"Accept-Encoding: gzip,deflate",
                                     "ALIGN-WITH-OVP-ALLOW-REQUESTS-DURING-SYNC:true"};
    HTTP_API_Slist_t *header_list = NULL;

    DIAG_DECLARE_FUNCTION("HandleGetRequest");

    if (request_data == NULL || request_data->sync_session == NULL)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HandleGetRequest sync_session is NULL!!\n"));
        return status;
    }

    /* Send http request */
    if(request_data->update_type == SEK_UPDATE_EVENT_TYPE_SEK)
    {
        snprintf((char*)request_data->sync_session->cloud_sync_session->http_req_payload.url, (size_t)MAX_SEK_UPDATE_SYNC_URL_LENGTH,
            "http://127.0.0.1:%u/%s", VWSC_GET_HTTPSERVER_PORTNUM(), CTAP_SEK_UPDATE_SYNC_ENDPOINT);
    }
    else if(request_data->update_type == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI)
    {
        snprintf((char*)request_data->sync_session->cloud_sync_session->http_req_payload.url, (size_t)MAX_SEK_UPDATE_SYNC_URL_LENGTH,
            "http://127.0.0.1:%u/%s?offset=%d&limit=%d&radioFilter=withRadio", VWSC_GET_HTTPSERVER_PORTNUM(), CTAP_SERVICE_LOGO_URI_UPDATE_SYNC_ENDPOINT, request_data->offset, request_data->page_size);
    }
    else if(request_data->update_type == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST ||
        (request_data->update_type == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST))
    {
        if (f_client_token.token_length == 0)
        {
            snprintf((char*)request_data->sync_session->cloud_sync_session->http_req_payload.url, (size_t)MAX_SEK_UPDATE_SYNC_URL_LENGTH,
                "http://127.0.0.1:%u/%s?offset=%d&limit=%d&isPlayable=true", VWSC_GET_HTTPSERVER_PORTNUM(), CTAP_SERVICE_LOGO_URI_UPDATE_SYNC_ENDPOINT, request_data->offset, request_data->page_size);
        }
        else
        {
            snprintf((char*)request_data->sync_session->cloud_sync_session->http_req_payload.url, (size_t)MAX_REQ_URL_LEN,
                "http://127.0.0.1:%u/%s?clientToken=%s&isPlayable=true", VWSC_GET_HTTPSERVER_PORTNUM(), CTAP_SHARED_CHANNELS_ENDPOINT, f_client_token.token);
        }

        /* For Channel list query, to enable gzip compression from server add the header
        "Accept-Encoding: gzip,deflate" in the http request */
        if (NULL == (header_list = CreateSlist(header_list_arr, 2U)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("CreateHttpHeaderList failed"));
        }
        else
        {
            HTTP_OPTION_VALUES headers[] =
            {
               {HTTP_API_OPT_HTTPHEADER,(void*)header_list},
            };
            if (header_list != NULL)
            {
                request_data->sync_session->cloud_sync_session->http_req_payload.req_header_options = &headers[0];
                request_data->sync_session->cloud_sync_session->http_req_payload.req_header_options_len = (const USHORT) sizeof(headers)/sizeof(HTTP_OPTION_VALUES) ;
            }
        }
    }
    else if ( request_data->update_type == SEK_UPDATE_EVENT_TYPE_CLIENT_TOKEN)
    {
        snprintf((char*)request_data->sync_session->cloud_sync_session->http_req_payload.url, (size_t)MAX_SEK_UPDATE_SYNC_URL_LENGTH,
            "http://127.0.0.1:%u/%s", VWSC_GET_HTTPSERVER_PORTNUM(), CTAP_CLIENT_TOKEN_ENDPOINT);
    }

    request_data->sync_session->cloud_sync_session->http_req_payload.pReqCompCallback = SekUpdateSyncHttpAsyncNotificationCB;
    request_data->sync_session->cloud_sync_session->http_req_payload.pWriteCallback = SekUpdateSyncHttpWriteCB;
    request_data->sync_session->cloud_sync_session->http_req_payload.pHdrCallback = SekUpdateSyncHttpHeaderCB;
    request_data->sync_session->cloud_sync_session->http_req_payload.req_method = HTTP_REQUEST_METHOD_GET;
    request_data->sync_session->cloud_sync_session->http_req_payload.user_data = (ULONG)request_data;

    DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("HandleGetRequest() url[%s]\n",
        request_data->sync_session->cloud_sync_session->http_req_payload.url));
    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("HandleGetRequest() url[%s]\n",
        request_data->sync_session->cloud_sync_session->http_req_payload.url));
    if (SYSTEM_STATUS_OK != (status = CLOUD_SYNC_SendRequest(request_data->sync_session->cloud_sync_session)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("CLOUD_SYNC_SendRequest() failed"));
        /* free the resources if taken */
        FreeSekUpdateSyncSessionResources(request_data);
        FreeSekUpdateSyncSessionPayload(request_data);
        CLOUD_SYNC_Free(request_data);
        request_data = NULL;
    }
    else
    {
        f_cloud_updates_status = CLOUD_UPDATE_WAIT_FOR_CLOUD_RESPONSE;
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("CLOUD_SYNC_SendRequest() passed"));
    }

    return status;
}

/******************************************************************************
*  Function Name : HandleAsyncResponse
******************************************************************************/
static void HandleAsyncResponse(SEK_UPDATE_REQUEST_DATA *request_data)
{
    char *realloced_mem = NULL;

    DIAG_DECLARE_FUNCTION("HandleAsyncResponse");

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("HandleAsyncResponse ENTRY"));

    if (request_data == NULL || request_data->sync_session == NULL)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HandleAsyncResponse async_resp is NULL!!\n"));
        return;
    }

    DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("HandleAsyncResponse -> "
        "sync_session->http_resp_payload_len %d", request_data->sync_session->http_resp_payload_len));
    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("HandleAsyncResponse -> "
        "sync_session->http_resp_payload_len %d", request_data->sync_session->http_resp_payload_len));

    if (request_data->sync_session->http_resp_payload && request_data->sync_session->http_resp_payload_len > 0)
    {/*Null terminate the response buffer. System util API to parse json
        *expects a NULL terminated string*/
        realloced_mem = (char *)CLOUD_SYNC_Realloc(request_data->sync_session->http_resp_payload,
            request_data->sync_session->http_resp_payload_len + 1);

        if (!realloced_mem)
        {
            FreeSekUpdateSyncSessionResources(request_data);
            FreeSekUpdateSyncSessionPayload(request_data);
            CLOUD_SYNC_Free(request_data);
            request_data = NULL;
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HTTP Response buffer memory RE allocatoin failed!!\n"));
        }
        else
        {
            request_data->sync_session->http_resp_payload = realloced_mem;
            request_data->sync_session->http_resp_payload[request_data->sync_session->http_resp_payload_len] = 0;

            FreeSekUpdateSyncSessionResources(request_data);
            if (request_data->update_type == SEK_UPDATE_EVENT_TYPE_CLIENT_TOKEN)
            {
                HandleClientTokenResponse(request_data);
            }
            else
            {
                HandleParseAndUpdate(request_data);
            }
        }
    }
}

/******************************************************************************
*  Function Name : SekUpdateFinishedClbk
******************************************************************************/
static void SekUpdateFinishedClbk(SEK_UPDATE_STATUS status, TAG user_data)
{
    USHORT counter = 0;
    DP_SEK_LCN_UPDATE_PL *sek_lcn_array = NULL;
    DP_PL_SERVICE_SEK_UPDATE_BY_LCN *payload = (DP_PL_SERVICE_SEK_UPDATE_BY_LCN *)user_data;
    DP_SEK_CHANNEL_LIST_PL* sek_channel_list = NULL;

    DIAG_DECLARE_FUNCTION("SekUpdateFinishedClbk");

    /*Update other modules about update done*/
    for (counter = 0; counter < SEK_UPDATE_MAX_UPDATE_STATUS_CLIENTS; counter++)
    {
        if (((f_sek_update_listeners[counter].update_type & payload->update_event) == payload->update_event) && (f_sek_update_listeners[counter].clbk != NULL))
        {
            f_sek_update_listeners[counter].clbk(status, payload->update_event);
        }
    }

    if(payload->update_event == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI)
    {
        DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("SekUpdateFinishedClbk :: Service Logo URI Update Done."));
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SekUpdateFinishedClbk :: Service Logo URI Update Done."));
        sek_lcn_array = payload->sek_update_data.sek_lcn_array;
        for(counter = 0U; counter < payload->total; counter++)
        {
            if(sek_lcn_array->update_data.service_logo_url)
            {
                CLOUD_SYNC_Free((void *)sek_lcn_array->update_data.service_logo_url);
                sek_lcn_array->update_data.service_logo_url = NULL;
            }
            sek_lcn_array++;
        }
    }

    if((payload->update_event == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST)
        || (payload->update_event == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST))
    {
        DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("SekUpdateFinishedClbk :: PROFILE_VALID or Channel List URI Update Done."));
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SekUpdateFinishedClbk :: PROFILE_VALID or  Channel List URI Update Done."));
        sek_channel_list = payload->sek_update_data.sek_channel_list_array;
        for(counter = 0U; counter < payload->total; counter++)
        {
            if(sek_channel_list->service_logo_url)
            {
                CLOUD_SYNC_Free((void *)sek_channel_list->service_logo_url);
                sek_channel_list->service_logo_url = NULL;
            }
            if(sek_channel_list->app_info)
            {
                CLOUD_SYNC_Free((void *)sek_channel_list->app_info);
                sek_channel_list->app_info = NULL;
            }

            sek_channel_list++;
        }
    }

    if(payload->update_event == SEK_UPDATE_EVENT_TYPE_SEK)
    {
        DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("SekUpdateFinishedClbk :: SEK Update Done."));
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SekUpdateFinishedClbk :: SEK Update Done."));

        /* Again Check Any request is pending , if present , mark the f_sek_update_bat_changed as true
           So it will not run 24 timers but it will do randomization of 100 sec */
        if (f_sek_update_request_pending == TRUE)
        {
            f_sek_update_bat_changed = TRUE;
        }
        else if(CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI))
        {
            DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("SekUpdateFinishedClbk :: SEK Update Done. Starting timer for Service Logo URI update Now."));
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SekUpdateFinishedClbk :: SEK Update Done. Starting timer for Service Logo URI update Now."));
            f_service_logo_update_needed = TRUE;
            f_cloud_updates_status = CLOUD_UPDATE_INVALID;
            StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI, SEK_UPDATE_DELAY_TYPE_REFRESH);
        }

        if(CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SEK))
        {
            if(f_service_logo_update_needed == FALSE)
            {
                /*Request is proccesed , Now mark as bat_changed as false , So it can server another request*/
                f_sek_update_bat_changed = FALSE;

                f_cloud_updates_status = CLOUD_UPDATE_DB_UPDATE_DONE;
                /*For Non-IPMC cases, just start the Service Key timer with 24 hours time*/
                StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_SEK, SEK_UPDATE_DELAY_TYPE_REFRESH);
            }
        }
    }

    if((payload->update_event == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI)
        || (payload->update_event == SEK_UPDATE_EVENT_TYPE_SEK))
    {
        if (payload->sek_update_data.sek_lcn_array)
        {
            CLOUD_SYNC_Free(payload->sek_update_data.sek_lcn_array);
            payload->sek_update_data.sek_lcn_array = NULL;
        }
    }

    if((payload->update_event == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST)
        || (payload->update_event == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST))
    {
        if (payload->sek_update_data.sek_channel_list_array)
        {
            CLOUD_SYNC_Free(payload->sek_update_data.sek_channel_list_array);
            payload->sek_update_data.sek_channel_list_array = NULL;
        }
    }

    if (payload)
    {
        CLOUD_SYNC_Free((void *)payload);
        payload = NULL;
    }
}

/******************************************************************************
*  Function Name : ParseAndUpdateSEKValue
******************************************************************************/
static BOOLEAN ParseAndUpdateSEKValue(SYSTEMUTIL_JSON_Item channel_object, DP_SEK_LCN_UPDATE_PL *sek_lcn_array)
{
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    BOOLEAN valid_item = TRUE;

    DIAG_DECLARE_FUNCTION("ParseAndUpdateSEKValue");

    if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(channel_object, REF_API_JSON_FIELD_SEK)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SEK Value not found in Channel Object"));
        valid_item = FALSE;
    }
    else
    {
        sek_lcn_array->update_data.sek_value = (uint32_t)atoi(SYSTEMUTIL_JSON_Item_GetString(item_json_object));
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("lcn[%d] sek[%d]\n",
            sek_lcn_array->svc_lcn, sek_lcn_array->update_data.sek_value));
    }
    return valid_item;
}



/******************************************************************************
*  Function Name : ParseAndUpdateChannelList
******************************************************************************/
static BOOLEAN ParseAndUpdateChannelList(SYSTEMUTIL_JSON_Item channel_object, DP_SEK_CHANNEL_LIST_PL *sek_channel_list_array)
{
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    BOOLEAN valid_item = TRUE;

    DIAG_DECLARE_FUNCTION("ParseAndUpdateChannelList");

    do
    {
        valid_item = ParseAndUpdateServiceLogoURI(channel_object, &sek_channel_list_array->service_logo_url);
        if(!valid_item)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("media not found in Channel Object"));
            /* service_logo_url is not a mandatory param. So if it is not found set to null */
            sek_channel_list_array->service_logo_url = NULL;
        }

        if(FALSE == (valid_item = ParseAndUpdateAppInfo(channel_object, &sek_channel_list_array->app_info, &sek_channel_list_array->app_info_len)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("error in updating app info"));
            break;
        }

        if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(channel_object, REF_API_JSON_FIELD_SEK)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SEK Value not found in Channel Object"));
            valid_item = FALSE;
            break;
        }

        sek_channel_list_array->sek_value = (uint32_t)atoi(SYSTEMUTIL_JSON_Item_GetString(item_json_object));
        sek_channel_list_array->serv_ref.service_id = (USHORT)sek_channel_list_array->svc_lcn;
        sek_channel_list_array->serv_ref.transport_stream_id = 0;
        sek_channel_list_array->serv_ref.original_network_id = 0;
        sek_channel_list_array->service_type = 0;
        sek_channel_list_array->db_service_type = DBS_DB_SERVICE_TYPE_IP;
        sek_channel_list_array->service_in_active_profile = BIT_SERVICE_IN_ACTIVE_PROFILE;
        if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(channel_object, REF_API_JSON_FIELD_SERVICE_NAME)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Name Value not found in Channel Object"));
            valid_item = FALSE;
            break;
        }
        snprintf((char*)sek_channel_list_array->service_name, (size_t)MAX_SERVICE_NAME, "%s", SYSTEMUTIL_JSON_Item_GetString(item_json_object));

        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("lcn[%d] sek[%d], logo url[%s], name[%s] service_in_active_profile[%d]\n",
            sek_channel_list_array->svc_lcn, sek_channel_list_array->sek_value,
            (sek_channel_list_array->service_logo_url == NULL ? "NO URL":sek_channel_list_array->service_logo_url),
            sek_channel_list_array->service_name, sek_channel_list_array->service_in_active_profile));
    }while(0);
    return valid_item;
}


/******************************************************************************
*  Function Name : ParseAndUpdateServiceLogoURI
******************************************************************************/
static BOOLEAN ParseAndUpdateServiceLogoURI(SYSTEMUTIL_JSON_Item channel_object, char** logo_url)
{
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    SYSTEMUTIL_JSON_Item media_array_object = NULL;
    SYSTEMUTIL_JSON_Item media_object = NULL;
    char *temp_json_str = NULL;
    char *media_regular_uri = NULL;
    char *media_inverted_uri = NULL;
    BOOLEAN valid_item = TRUE;
    USHORT media_array_counter = 0;
    USHORT counter = 0;
    int cmp_status = 0;

    DIAG_DECLARE_FUNCTION("ParseAndUpdateServiceLogoURI");

    do
    {
        if (NULL == (media_array_object = SYSTEMUTIL_JSON_Object_GetItem(channel_object, REF_API_JSON_FIELD_MEDIA)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("media not found in Channel Object"));
            valid_item = FALSE;
            break;
        }

        if (SYSTEMUTIL_JSON_Item_GetType(media_array_object) != SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("media object is not an array."));
            valid_item = FALSE;
            break;
        }

        if (0 == (media_array_counter = SYSTEMUTIL_JSON_Array_GetSize(media_array_object)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("media array in json response is empty."));
            valid_item = FALSE;
            break;
        }
        else
        {
            for(counter = 0U; counter < media_array_counter; counter++)
            {
                if (NULL == (media_object = SYSTEMUTIL_JSON_Array_GetItem(media_array_object, counter)))
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Array item at index[%d] is NULL", counter));
                    valid_item = FALSE;
                    /*Ignore this item and continue with next in array. Break counter loop*/
                    break;
                }

                if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(media_object,
                    REF_API_JSON_FIELD_TYPE)))
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("type Value not found in Channel Object"));
                    valid_item = FALSE;
                    /*Ignore this item and continue with next in array. Break counter loop*/
                    break;
                }
                else
                {
                    temp_json_str = (char *)SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                    if((EOK == strcmp_s(temp_json_str, MAX_SEK_UPDATE_SYNC_URL_LENGTH, "regular", &cmp_status))
                        && (cmp_status == 0))
                    {
                        item_json_object = SYSTEMUTIL_JSON_Object_GetItem(media_object,
                                                        REF_API_JSON_FIELD_URL);
                        temp_json_str = (char *)SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                        media_regular_uri = temp_json_str;
                    }

                    if((EOK == strcmp_s(temp_json_str, MAX_SEK_UPDATE_SYNC_URL_LENGTH, "inverted", &cmp_status))
                        && (cmp_status == 0))
                    {
                        item_json_object = SYSTEMUTIL_JSON_Object_GetItem(media_object,
                                                        REF_API_JSON_FIELD_URL);
                        temp_json_str = (char *)SYSTEMUTIL_JSON_Item_GetString(item_json_object);
                        media_inverted_uri = temp_json_str;
                    }
                }
            }
            if(valid_item == TRUE)
            {
                /*Allocate memory for url only if entry was valid else ignore this entry*/
                if(NULL == (*logo_url = CLOUD_SYNC_Malloc(MAX_SEK_UPDATE_MEDIA_FILED_LENGTH)))
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Memory allocation failed for uri"));
                    valid_item = FALSE;
                    break;
                }
                else
                {
                    snprintf((char*)*logo_url, (size_t)MAX_SEK_UPDATE_MEDIA_FILED_LENGTH,
                        "["DB_MEDIA_FIELD DB_MEDIA_TYPE_INV_FIELD DB_MEDIA_FIELD DB_MEDIA_TYPE_REG_FIELD, media_inverted_uri, media_regular_uri);
                }
            }
        }
    }while(0);

    return valid_item;
}

/******************************************************************************
*  Function Name : ParseAndUpdateAppInfo
******************************************************************************/
static BOOLEAN ParseAndUpdateAppInfo(SYSTEMUTIL_JSON_Item channel_object, char** app_info, uint16_t* app_info_len)
{
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    char                 *temp_json_str = NULL;
    BOOLEAN              valid_item = TRUE;

    DIAG_DECLARE_FUNCTION("ParseAndUpdateAppInfo");
    do{
        if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(channel_object,
            REF_API_JSON_FIELD_APP_ID)))
        {
            /*This is probably not an app channel, exiting normally*/
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("app ID not found in Channel Object, probably not an app channel"));
            *app_info = NULL;
            *app_info_len = 0U;
        }
        else
        {
            temp_json_str = (char *)SYSTEMUTIL_JSON_Item_GetString(item_json_object);
            if(NULL == (*app_info = CLOUD_SYNC_Malloc(MAX_SEK_APP_INFO_DESC_LENGTH)))
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Memory allocation failed for app info"));
                valid_item = FALSE;
                break;
            }
            else
            {
                *app_info_len = (uint16_t)snprintf((char*)*app_info, (size_t)MAX_SEK_APP_INFO_DESC_LENGTH,
                    SEK_UPDATE_APP_INFO_JSON, temp_json_str);
            }
            if(*app_info_len >= MAX_SEK_APP_INFO_DESC_LENGTH)
            {
                valid_item = FALSE;
                *app_info_len = 0U;
                CLOUD_SYNC_Free(*app_info);
                *app_info = NULL;
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("app info data too big, supplied len : %d, max allowed len: %d",*app_info_len, MAX_SEK_APP_INFO_DESC_LENGTH));
            }
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("found app info data : len: %d, val: %s",*app_info_len,*app_info));
        }
    }while(0);

    return valid_item;
}

/******************************************************************************
*  Function Name : UnzipCompressedResponse
******************************************************************************/
static SYSTEM_STATUS UnzipCompressedResponse(SEK_UPDATE_REQUEST_DATA *request_data)
{
    z_stream infstream;
    int err = Z_OK;
    bool tried_raw_deflate = FALSE;
    char *uncompressed_buffer = NULL;
    char *reallocated_mem = NULL;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("UnzipCompressedResponse");

    DIAG_LOG_FN_ENTRY();
    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("\nUnzipCompressedResponse Entry\n"));

    /* zlib struct */
    infstream.zalloc = Z_NULL;
    infstream.zfree = Z_NULL;
    infstream.opaque = Z_NULL;
    infstream.avail_in = 0;
    infstream.next_in = Z_NULL;

    /* "windowBits can also be greater than 15 for optional gzip decoding.
    Add 32 to windowBits to enable zlib and gzip decoding with automatic header detection"
    http://www.zlib.net/manual.html */
    err = inflateInit2(&infstream, MAX_WBITS+32);
    if (err != Z_OK)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("\ninflateInit2 failed %d\n", err));
        return status;
    }

    /* setup "compressed_buffer" as the input and "uncompressed_buffer" as the compressed output */
    infstream.avail_in = (uInt)request_data->sync_session->http_resp_payload_len; /* size of input */
    infstream.next_in = (Bytef *)request_data->sync_session->http_resp_payload; /* input char array */

    do {
        /* make a guess about the uncompressed size ((20 * compressed data size) + 512) */
        uncompressed_buffer = (char *)CLOUD_SYNC_Malloc(APPROXIMATE_UNCOMPRESSED_DATA_LEN(infstream.avail_in));
        if (uncompressed_buffer == NULL)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("\nfailed due to memory allocation failed\n"));
            break;
        }
        if (ERR_IS_NOTOK(memset_s(uncompressed_buffer, APPROXIMATE_UNCOMPRESSED_DATA_LEN(infstream.avail_in),
            0,APPROXIMATE_UNCOMPRESSED_DATA_LEN(infstream.avail_in))))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("\nmemset_s failed\n"));
            break;
        }

        infstream.avail_out = (uInt)APPROXIMATE_UNCOMPRESSED_DATA_LEN(
            request_data->sync_session->http_resp_payload_len); /* size of output */
        infstream.next_out = (Bytef *)uncompressed_buffer; /* output char array */

        err = inflate(&infstream, Z_NO_FLUSH);

        /* All negative return codes are errors, in the context of HTTP compression, Z_NEED_DICT is
        also an error. In the case where we get Z_DATA_ERROR this could be because we received raw
        deflate compressed data. */
        if(err == Z_DATA_ERROR && !tried_raw_deflate)
        {
            inflateEnd(&infstream);
            tried_raw_deflate = true;
            infstream.zalloc = Z_NULL;
            infstream.zfree = Z_NULL;
            infstream.opaque = Z_NULL;
            infstream.avail_in = 0;
            infstream.next_in = Z_NULL;
            err = inflateInit2(&infstream, -MAX_WBITS);
            if (err != Z_OK)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("\ninflateInit2 failed %d\n", err));
                break;
            }
            else
            {
                infstream.avail_in = (uInt)request_data->sync_session->http_resp_payload_len;
                infstream.next_in = (Bytef *)request_data->sync_session->http_resp_payload;
                continue;
            }
        }
        else if (err < Z_OK || err == Z_NEED_DICT)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("\ninflate failed %d\n", err));
            break;
        }
        else if (err == Z_STREAM_END)
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("inflate finished successfully\n"));
            break;
        }
        else
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("inflate return err = %d\n", err));
            break;
        }
    }while(infstream.avail_in > 0);

    err = inflateEnd(&infstream);
    if (err != Z_OK)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("\ninflateEnd failed %d\n", err));
    }
    else
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("\ninflateEnd Passed\n"));
        status = SYSTEM_STATUS_OK;
    }

    if (status == SYSTEM_STATUS_OK)
    {
        /* Reallocate memory for uncompressed data size and update the http_resp_payload with the
        uncompressed json response */
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("total_out: %d Avail out: %d Uncompressed size is: %lu\n",
            infstream.total_out, infstream.avail_out, strnlen_s(uncompressed_buffer, infstream.total_out)));
        request_data->sync_session->http_resp_payload_len = strnlen_s(uncompressed_buffer, infstream.total_out);
        reallocated_mem = (char *)CLOUD_SYNC_Realloc(request_data->sync_session->http_resp_payload,
            request_data->sync_session->http_resp_payload_len);

        if (!reallocated_mem)
        {
            /* If memory reallocation fails, free up the allocated memory */
            FreeSekUpdateSyncSessionResources(request_data);
            FreeSekUpdateSyncSessionPayload(request_data);
            CLOUD_SYNC_Free(request_data);
            request_data = NULL;
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HTTP Response buffer memory reallocation failed!!\n"));
        }
        else
        {
            /* Update the http_resp_payload with the reallocated memory and update the
            uncompressed json response to the http_resp_payload buffer */
            request_data->sync_session->http_resp_payload = reallocated_mem;
            if (ERR_IS_NOTOK(memcpy_s(request_data->sync_session->http_resp_payload,
                request_data->sync_session->http_resp_payload_len, uncompressed_buffer,
                request_data->sync_session->http_resp_payload_len)))
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Copying uncompressed buffer to payload response failed!!\n"));
                status = SYSTEM_STATUS_NOT_OK;
            }
            request_data->sync_session->http_resp_payload[request_data->sync_session->http_resp_payload_len] = 0;

            status = SYSTEM_STATUS_OK;
        }
    }

    if (uncompressed_buffer)
    {
        CLOUD_SYNC_Free (uncompressed_buffer);
        uncompressed_buffer = NULL;
    }

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("\nUnzipCompressedResponse Exit\n"));
    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, status);

    return status;
}

static SYSTEM_STATUS HandleClientTokenResponse(_in_ SEK_UPDATE_REQUEST_DATA *request_data)
{
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_OK;
    SYSTEMUTIL_JSON_Item json_root_object = NULL;
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    char                 *temp_json_str = NULL;
    uint16_t             client_token_length = 0;

    DIAG_DECLARE_FUNCTION("HandleClientTokenResponse");

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("sync_session->http_resp_payload_len [%d]",
        request_data->sync_session->http_resp_payload_len));
    do
    {
        if ((NULL == request_data->sync_session->http_resp_payload) || (request_data->sync_session->http_resp_payload_len == 0))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("clientToken response payload is NULL"));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        if (!(json_root_object = SYSTEMUTIL_JSON_Parse((const char *)request_data->sync_session->http_resp_payload,
            f_sek_update_sysutil_ctx)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMUTIL_JSON_Parse failed. "));

            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object,
            REF_API_JSON_FIELD_CLIENT_TOKEN)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("clientToken not found in json response"));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        temp_json_str = (char *)SYSTEMUTIL_JSON_Item_GetString(item_json_object);
        if (temp_json_str == NULL)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("clientToken GetString value failed from json object"));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        if(f_client_token.token == NULL)
        {
            if(NULL == (f_client_token.token = CLOUD_SYNC_Malloc((size_t)MAX_CLIENT_TOKEN_LENGTH)))
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Memory allocation failed for client token cache"));
                break;
            }
        }

        memset_s(f_client_token.token, (rsize_t)MAX_CLIENT_TOKEN_LENGTH, '\0', (rsize_t)MAX_CLIENT_TOKEN_LENGTH);
        f_client_token.token_length = 0;

        f_client_token.token_length = (uint16_t)snprintf((char*)f_client_token.token, (size_t)MAX_CLIENT_TOKEN_LENGTH,
            "%s", temp_json_str);
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("token_len:%d client_token_cache: [%s]", f_client_token.token_length, f_client_token.token));
    }while(0);

    /* reset sync data payload, if valid */
    if (request_data->sync_session->http_resp_payload != NULL)
    {
        CLOUD_SYNC_Free(request_data->sync_session->http_resp_payload);
        request_data->sync_session->http_resp_payload = NULL;
        request_data->sync_session->http_resp_payload_len = 0;
    }

    CLOUD_SYNC_Free(request_data);
    request_data = NULL;

    if (json_root_object)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root_object);
        json_root_object = NULL;
    }
    if (f_active_deployment_mode == DEPLOYMENT_MODE_DTH)
    {
        if (!f_is_currently_in_adults_profile)
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("In DTH Non Adults profile, send channels query after clientToken response"));
            StartUserProfileChannelsUpdate();
        }
        else
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("In DTH Adults profile, NOT send channels query after clientToken response"));
        }
    }
    else if (f_active_deployment_mode == DEPLOYMENT_MODE_UNICAST)
    {
        StartUpdate(SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST);
    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("deployment mode [%d] not handled", f_active_deployment_mode));
    }
    return ret_status;
}

/******************************************************************************
*  Function Name : HandleParseAndUpdate
******************************************************************************/
static SYSTEM_STATUS HandleParseAndUpdate(SEK_UPDATE_REQUEST_DATA *request_data)
{
    SYSTEMUTIL_JSON_Item json_root_object = NULL;
    SYSTEMUTIL_JSON_Item channels_array_object = NULL;
    SYSTEMUTIL_JSON_Item channel_object = NULL;
    SYSTEMUTIL_JSON_Item item_json_object = NULL;
    DP_PL_SERVICE_SEK_UPDATE_BY_LCN *payload = NULL;
    DP_SEK_LCN_UPDATE_PL *sek_lcn_array = NULL;
    DP_SEK_CHANNEL_LIST_PL *sek_channel_list = NULL;
    USHORT number_of_services = 0;
    USHORT counter = 0;
    USHORT count = 0;
    USHORT total = 0;
    BOOLEAN valid_item = TRUE;
    SYSTEM_STATUS ret_status = SYSTEM_STATUS_OK;

    DIAG_DECLARE_FUNCTION("HandleParseAndUpdate");

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("sync_session->http_resp_payload_len [%d]",
        request_data->sync_session->http_resp_payload_len));

    do
    {
        if ((NULL == request_data->sync_session->http_resp_payload) || (request_data->sync_session->http_resp_payload_len == 0))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HandleParseAndUpdate sek_update_resp_data is NULL"));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        if (request_data->sync_session->is_http_resp_compressed)
        {
            ret_status = UnzipCompressedResponse (request_data);

            if ((ret_status != SYSTEM_STATUS_OK) || (NULL == request_data)
                || (NULL == request_data->sync_session->http_resp_payload)
                || (request_data->sync_session->http_resp_payload_len == 0))
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HandleParseAndUpdate uncompressed data is NULL"));
                ret_status = SYSTEM_STATUS_NOT_OK;
                break;
            }
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Uncompressed size is: %lu\n", request_data->sync_session->http_resp_payload_len));
        }

        if (!(json_root_object = SYSTEMUTIL_JSON_Parse((const char *)request_data->sync_session->http_resp_payload,
            f_sek_update_sysutil_ctx)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMUTIL_JSON_Parse failed. "));

            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object,
            REF_API_JSON_FIELD_COUNT)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("count not found in json response"));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }
        count = (USHORT)SYSTEMUTIL_JSON_Item_GetUInt32(item_json_object);

        if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object,
                    REF_API_JSON_FIELD_TOTAL)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("total not found in json response"));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }
        total = (USHORT)SYSTEMUTIL_JSON_Item_GetUInt32(item_json_object);

        if (NULL == (channels_array_object = SYSTEMUTIL_JSON_Object_GetItem(json_root_object,
            REF_API_JSON_FIELD_CHANNELS)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Channels array not found in json response"));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        if (SYSTEMUTIL_JSON_Item_GetType(channels_array_object) != SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Channels object is not an array."));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        if (0 == (number_of_services = SYSTEMUTIL_JSON_Array_GetSize(channels_array_object)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Channel array in json response is empty."));
            ret_status = SYSTEM_STATUS_NOT_OK;
            break;
        }
        else
        {
            if(NULL == (payload = CLOUD_SYNC_Malloc(sizeof(DP_PL_SERVICE_SEK_UPDATE_BY_LCN))))
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Memory allocation failed for dp post payload."));
                ret_status = SYSTEM_STATUS_NOT_OK;
                break;
            }
            else
            {
                if((request_data->update_type == SEK_UPDATE_EVENT_TYPE_SEK)
                    || (request_data->update_type == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI))
                {
                    if(NULL == (payload->sek_update_data.sek_lcn_array = CLOUD_SYNC_Malloc(sizeof(DP_SEK_LCN_UPDATE_PL) * number_of_services)))
                    {
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Memory allocation failed for sek lcn array."));
                        CLOUD_SYNC_Free(payload);
                        payload = NULL;
                        ret_status = SYSTEM_STATUS_NOT_OK;
                        break;
                    }
                    sek_lcn_array = payload->sek_update_data.sek_lcn_array;
                }
                else if((request_data->update_type == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST)
                    || (request_data->update_type == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST))
                {
                   if(NULL == (payload->sek_update_data.sek_channel_list_array =
                                            CLOUD_SYNC_Malloc(sizeof(DP_SEK_CHANNEL_LIST_PL) * number_of_services)))
                   {
                       DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Memory allocation failed for sek channel list array."));
                       CLOUD_SYNC_Free(payload);
                       payload = NULL;
                       ret_status = SYSTEM_STATUS_NOT_OK;
                       break;
                   }
                   sek_channel_list = payload->sek_update_data.sek_channel_list_array;
                }

                payload->total = number_of_services;
                payload->number_of_services = 0;
                payload->user_data = payload;
                payload->update_finished = (SEK_UPDATE_DONE_CLBK) SekUpdateFinishedClbk;
                payload->update_event = request_data->update_type;

                for(counter = 0U; counter < number_of_services;)
                {
                    valid_item = TRUE;
                    if (NULL == (channel_object = SYSTEMUTIL_JSON_Array_GetItem(channels_array_object, counter)))
                    {
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Array item at index[%d] is NULL", counter));
                        /*Ignore this item and continue with next in array.*/
                        valid_item = FALSE;
                        counter++;
                        continue;
                    }

                    if (NULL == (item_json_object = SYSTEMUTIL_JSON_Object_GetItem(channel_object,
                        REF_API_JSON_FIELD_LCN)))
                    {
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("LCN Value not found in Channel Object"));
                        /*Ignore this item and continue with next in array.*/
                        valid_item = FALSE;
                        counter++;
                        continue;
                    }
                    else
                    {
                        if(request_data->update_type == SEK_UPDATE_EVENT_TYPE_SEK)
                        {
                            sek_lcn_array->svc_lcn = SYSTEMUTIL_JSON_Item_GetUInt32(item_json_object);
                            valid_item = ParseAndUpdateSEKValue(channel_object, sek_lcn_array);
                            if(valid_item == FALSE)
                            {
                                /*Ignore this item and continue with next in array.*/
                                counter++;
                                continue;
                            }
                            else
                            {
                                /*Only for Valid entries.*/
                                payload->number_of_services++;
                                sek_lcn_array++;
                            }
                        }

                        if(request_data->update_type == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI)
                        {
                            sek_lcn_array->svc_lcn = SYSTEMUTIL_JSON_Item_GetUInt32(item_json_object);
                            valid_item = ParseAndUpdateServiceLogoURI(channel_object, &sek_lcn_array->update_data.service_logo_url);
                            if(valid_item == FALSE)
                            {
                                /*Ignore this item and continue with next in array.*/
                                counter++;
                                continue;
                            }
                            else
                            {
                                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("lcn[%d] media[%s]\n",
                                            sek_lcn_array->svc_lcn, sek_lcn_array->update_data.service_logo_url));
                                /*Only for Valid entries.*/
                                payload->number_of_services++;
                                sek_lcn_array++;
                            }
                        }

                        if((request_data->update_type == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST)
                            || (request_data->update_type == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST))
                        {
                            sek_channel_list->svc_lcn = SYSTEMUTIL_JSON_Item_GetUInt32(item_json_object);
                            valid_item = ParseAndUpdateChannelList(channel_object, sek_channel_list);
                            if(valid_item == FALSE)
                            {
                                /*Ignore this item and continue with next in array.*/
                                counter++;
                                continue;
                            }
                            else
                            {
                                /*Only for Valid entries.*/
                                payload->number_of_services++;
                                sek_channel_list++;
                            }
                        }
                    }
                    counter++;
                }
                if (ret_status == SYSTEM_STATUS_OK)
                {
                    if(request_data->offset + count < total)
                    {
                        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Channel List NOT Acquired Completely total:%d count:%d offset:%d",total, count, request_data->offset));
                        payload->partial = TRUE;
                    }
                    else
                    {
                        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Channel List Acquired Completely total:%d count:%d offset:%d",total, count, request_data->offset));
                        payload->partial = FALSE;
                    }

                    ret_status = DB_PostEvent(DP_API_DATA_TYPE_SERVICE, DP_EV_CLSYNC_SEK_UPDATE,
                                                    (void*)&payload, sizeof(DP_PL_SERVICE_SEK_UPDATE_BY_LCN *));
                    if (SYSTEM_STATUS_IS_OK(ret_status))
                    {
                        DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("DB_PostEvent successfull for event_type[%d]\n", payload->update_event));
                        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("DB_PostEvent successfull for event_type[%d]\n", payload->update_event));
                        ret_status = SYSTEM_STATUS_OK;
                    }
                    else
                    {
                        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Failure in DB_PostEvent."));
                        ret_status = SYSTEM_STATUS_NOT_OK;
                    }
                }
            }
        }
    }while(0);

    /* reset sync data payload, if valid */
    if (request_data->sync_session->http_resp_payload != NULL)
    {
        CLOUD_SYNC_Free(request_data->sync_session->http_resp_payload);
        request_data->sync_session->http_resp_payload = NULL;
        request_data->sync_session->http_resp_payload_len = 0;
    }

    if((request_data->update_type == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST)
        || (request_data->update_type == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST))
    {
        if(request_data->offset + count < total)
        {
            /*Request for next page*/
            request_data->offset += count;
            StartSekUpdate(request_data);
        }
        else
        {
            /* After processing channels query response, start Periodic refresh for both
               DTH(SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST) and Unicast(SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST) mode*/
            if (request_data->update_type == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST)
            {
                StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST, SEK_UPDATE_DELAY_TYPE_REFRESH);
            }
            else
            {
                StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST, SEK_UPDATE_DELAY_TYPE_REFRESH);
            }
            /*Update done*/
            CLOUD_SYNC_Free(request_data);
            request_data = NULL;
        }
    }
    else if(request_data->update_type == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI)
    {
        if(f_service_logo_update_needed == TRUE)
        {
            if(request_data->offset + count < total)
            {
                /*Request for next page*/
                request_data->offset += count;
                f_cloud_updates_status = CLOUD_UPDATE_DB_UPDATE_PARTIAL;
                StartSekUpdate(request_data);
            }
            else
            {
                /* Done with updates, so making BAT changed as FALSE */
                f_sek_update_bat_changed = FALSE;
                if (f_sek_update_request_pending == TRUE)
                {
                    f_sek_update_bat_changed = TRUE;
                }
                /*Update done*/
                CLOUD_SYNC_Free(request_data);
                request_data = NULL;
                if(CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SEK))
                {
                    f_service_logo_update_needed = FALSE;
                    f_cloud_updates_status = CLOUD_UPDATE_DB_UPDATE_DONE;
                    StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_SEK, SEK_UPDATE_DELAY_TYPE_REFRESH);
                }
                else if(CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI))
                {
                    f_service_logo_update_needed = TRUE;
                    f_cloud_updates_status = CLOUD_UPDATE_DB_UPDATE_DONE;
                    StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI, SEK_UPDATE_DELAY_TYPE_REFRESH);
                }
            }
        }
        else if(f_service_logo_update_needed == FALSE)
        {
            if (f_sek_update_request_pending == TRUE)
            {
                f_sek_update_bat_changed = TRUE;
            }
            /*A new BAT version arrived while Service Logo Update in progress, therfore
             stop the update and restart SEK or LOGO timer which ever is supported */
            CLOUD_SYNC_Free(request_data);
            request_data = NULL;
            if(CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SEK))
            {
                f_service_logo_update_needed = FALSE;
                f_cloud_updates_status = CLOUD_UPDATE_INVALID;
                StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_SEK, SEK_UPDATE_DELAY_TYPE_REFRESH);
            }
            else if(CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI))
            {
                f_service_logo_update_needed = TRUE;
                f_cloud_updates_status = CLOUD_UPDATE_INVALID;
                StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI, SEK_UPDATE_DELAY_TYPE_REFRESH);
            }
        }
    }
    else if(request_data->update_type == SEK_UPDATE_EVENT_TYPE_SEK)
    {
        CLOUD_SYNC_Free(request_data);
        request_data = NULL;
    }

    if (json_root_object)
    {
        SYSTEMUTIL_JSON_Item_Delete(json_root_object);
        json_root_object = NULL;
    }

    return ret_status;
}

/*callback handlers*/
/******************************************************************************
*  Function Name : SekUpdateSyncHttpHeaderCB
******************************************************************************/
static size_t SekUpdateSyncHttpHeaderCB(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    char *sub_string = NULL;
    SEK_UPDATE_REQUEST_DATA *sek_user_data = NULL;

    sek_user_data = (SEK_UPDATE_REQUEST_DATA*)outstream;

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("header line - %s", buffer));

    if (EOK == strstr_s(buffer,
                nitems,
                HTTP_RESPONSE_COMPRESSED_HEADER,
                HTTP_RESPONSE_COMPRESSED_HEADER_LENGTH,
                &sub_string))
    {
        sek_user_data->sync_session->is_http_resp_compressed = TRUE;
    }

    return (size * nitems);
}

/******************************************************************************
*  Function Name : SekUpdateSyncHttpAsyncNotificationCB
******************************************************************************/
static void SekUpdateSyncHttpAsyncNotificationCB(HTTP_API_Handle_t *session_handle,
                                    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData)
{
    SEK_UPDATE_SYNC_EVENT_PAYLOAD event_payload = {0};
    ULONG http_code = 0U;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    SEK_UPDATE_REQUEST_DATA *sek_user_data = NULL;
    BOOLEAN retry_started = FALSE;

    sek_user_data = (SEK_UPDATE_REQUEST_DATA*)userData;

    DIAG_DECLARE_FUNCTION("SekUpdateSyncHttpAsyncNotificationCB");

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Got the callback for HTTP request "));

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("sek_user_data->http_resp_payload [%x] ",
        sek_user_data->sync_session->http_resp_payload));
    DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("sek_user_data->http_resp_payload_len [%d] ",
        sek_user_data->sync_session->http_resp_payload_len));
    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("sek_user_data->http_resp_payload_len [%d] ",
        sek_user_data->sync_session->http_resp_payload_len));
    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("userData [%x] ", userData));

    if (HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED != event)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HttpAsyncNotificationCallback : request failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = HTTP_API_GetInfo(session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HttpAsyncNotificationCallback : HTTP_API_GetInfo failed"));
    }
    else if (http_code != HTTP_STATUS_CODE_200)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HttpAsyncNotificationCallback : request failed "));
        /*If there was a recoverable failure, retry immediately.*/
        if(IS_RECOVERABLE_ERROR(http_code))
        {
            DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("This is a recoverable error. Retry immediately now. http_code[%d] Retry Counter[%d]\n", http_code, f_sek_update_retry_counter));
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("This is a recoverable error. Retry immediately now. http_code[%d] Retry Counter[%d]\n", http_code, f_sek_update_retry_counter));
            if(f_sek_update_retry_counter < SEK_UPDATE_MAX_RETRY_COUNT)
            {
                event_payload.event_type = SEK_UPDATE_SYNC_EVENT_TYPE_RETRY_ON_RECOVERABLE_ERRORS;
                event_payload.sync_event_payload.user_data = (void*)(sek_user_data->update_type);
                f_cloud_updates_status = CLOUD_UPDATE_IN_RETRY_MODE;

                sys_status = SYSTEMITC_API_PostEvent(&f_sek_update_sync_queue_handle,
                                                (uint32_t)event_payload.event_type , /* Event Type*/
                                                &event_payload, /* Payload */
                                                sizeof(SEK_UPDATE_SYNC_EVENT_PAYLOAD));

                if (SYSTEM_STATUS_IS_OK(sys_status))
                {
                    f_sek_update_retry_counter++;
                    retry_started = TRUE;
                }
            }
            else
            {
                /* Start normal retry timer after 3 trials.*/
                DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("Retrial counter[%d] :: Start normal retry timer now !\n", f_sek_update_retry_counter));
                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Retrial counter[%d] :: Start normal retry timer now !\n", f_sek_update_retry_counter));
            }
        }

        /*retry after some time for other cases than recoverable errors or failure in retry for recoverable errors.*/
        if(retry_started == FALSE)
        {
            DIAG_LOG_MIL(cloud_sync_diag_segment_id,  ("Starting retry timer now! http_code[%d] update_type[%d]\n", http_code, sek_user_data->update_type));
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Starting retry timer now! http_code[%d] update_type[%d]\n", http_code, sek_user_data->update_type));

            f_cloud_updates_status = CLOUD_UPDATE_IN_RETRY_MODE;
            StartRandomSyncTimer(sek_user_data->update_type, SEK_UPDATE_DELAY_TYPE_RETRY);
        }
    }
    else
    {
        event_payload.event_type = SEK_UPDATE_SYNC_EVENT_TYPE_HTTP_RESPONSE_RECEIVED;
        event_payload.sync_event_payload.user_data = userData;

        sys_status = SYSTEMITC_API_PostEvent(&f_sek_update_sync_queue_handle,
                                            (uint32_t)event_payload.event_type , /* Event Type*/
                                            &event_payload, /* Payload */
                                            sizeof(SEK_UPDATE_SYNC_EVENT_PAYLOAD));
    }

    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Event post failed %d",status));
        FreeSekUpdateSyncSessionResources(sek_user_data);
        FreeSekUpdateSyncSessionPayload(sek_user_data);
        if(sek_user_data != NULL)
        {
            CLOUD_SYNC_Free(sek_user_data);
            sek_user_data = NULL;
        }
    }
    else
    {
        /*If it was retrial case i.e. http_code other than 200, free everything except event_payload.*/
        if(http_code != HTTP_STATUS_CODE_200)
        {
            DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("Retrying now :: Retrial counter[%d]\n", f_sek_update_retry_counter));
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Retrying now :: Retrial counter[%d]\n", f_sek_update_retry_counter));
            FreeSekUpdateSyncSessionResources(sek_user_data);
            FreeSekUpdateSyncSessionPayload(sek_user_data);
            if(sek_user_data != NULL)
            {
                CLOUD_SYNC_Free(sek_user_data);
                sek_user_data = NULL;
            }
        }
    }

    return;
}

/******************************************************************************
*  Function Name : SekUpdateSyncHttpWriteCB
******************************************************************************/
static size_t SekUpdateSyncHttpWriteCB(const char *buffer, size_t size, size_t nitems, void *userdata)
{
    size_t length = 0U;
    size_t realloc_size = 0U;
    SEK_UPDATE_REQUEST_DATA *sek_user_data = NULL;
    char *realloced_mem = NULL;
    BOOLEAN incomplete = FALSE;

    DIAG_DECLARE_FUNCTION("SekUpdateSyncHttpWriteCB");

    DIAG_LOG_FN_ENTRY();
    if (userdata)
    {
        sek_user_data = (SEK_UPDATE_REQUEST_DATA*)userdata;
        length = (size * nitems);
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SekUpdateSyncHttpWriteCB length %d",length));

        if ((length > 0U) && (buffer != NULL))
        {


            if (sek_user_data->sync_session->http_resp_payload)
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SekUpdateSyncHttpWriteCB "
                    "sek_user_data->http_resp_payload[%x]", sek_user_data->sync_session->http_resp_payload));
                realloc_size = sek_user_data->sync_session->http_resp_payload_len + length;
                /* Reallocating the buffer if response data comes chunk by chunk */
                realloced_mem = (void *)CLOUD_SYNC_Realloc(sek_user_data->sync_session->http_resp_payload, realloc_size);

                if (realloced_mem)
                {
                    sek_user_data->sync_session->http_resp_payload = realloced_mem;
                    /* Copy the chunk received newly from the 'buffer' */
                    memcpy_s((sek_user_data->sync_session->http_resp_payload + sek_user_data->sync_session->http_resp_payload_len),
                        length, buffer, length);
                    sek_user_data->sync_session->http_resp_payload_len += length;
                    DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("SekUpdateSyncHttpWriteCB "
                        "sek_user_data->http_resp_payload_len %d",sek_user_data->sync_session->http_resp_payload_len));
                    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SekUpdateSyncHttpWriteCB "
                        "sek_user_data->http_resp_payload_len %d",sek_user_data->sync_session->http_resp_payload_len));
                }
                else
                {
                    length = 0U;
                    incomplete = TRUE;
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id,
                        ("HTTP Response buffer memory RE allocatoin failed,RE Alloc size:%u", realloc_size));
                }
            }
            else
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SekUpdateSyncHttpWriteCB "
                    "sek_user_data->http_resp_payload[%x]", sek_user_data->sync_session->http_resp_payload));
                /* Considers the first chunk of http response */
                sek_user_data->sync_session->http_resp_payload = (void *)CLOUD_SYNC_Malloc(length);
                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SekUpdateSyncHttpWriteCB "
                    "sek_user_data->http_resp_payload[%x]", sek_user_data->sync_session->http_resp_payload));
                if (sek_user_data->sync_session->http_resp_payload != NULL)
                {
                    /* Copy the chunk received newly from the 'buffer' */
                    memcpy_s((sek_user_data->sync_session->http_resp_payload + sek_user_data->sync_session->http_resp_payload_len),
                        length, buffer, length);
                    sek_user_data->sync_session->http_resp_payload_len += length;
                    DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("SekUpdateSyncHttpWriteCB "
                        "sek_user_data->http_resp_payload_len %d",sek_user_data->sync_session->http_resp_payload_len));
                    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("SekUpdateSyncHttpWriteCB "
                        "sek_user_data->http_resp_payload_len %d",sek_user_data->sync_session->http_resp_payload_len));
                }
                else
                {
                    length = 0U;
                    incomplete = TRUE;
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HTTP Response buffer memory allocation"
                        " failed, Alloc size:%u",length));
                }
            }
        }
    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Userdata NULL or invalid session handle"));
    }

    if (incomplete && sek_user_data->sync_session && sek_user_data->sync_session->http_resp_payload)
    {
        CLOUD_SYNC_Free(sek_user_data->sync_session->http_resp_payload);
        sek_user_data->sync_session->http_resp_payload = NULL;
        sek_user_data->sync_session->http_resp_payload_len = 0;
    }

    DIAG_LOG_FN_EXIT(cloud_sync_diag_segment_id, length);
    return length;
}


/******************************************************************************
*  Function Name : GetUpdateDelay
----------------------------------------------------------------------------
Boot-Up (In Connected)  |  0       |  0 seconds  |  Direct impact on Boot-Up time
                        |          |             |    (Maximum impact on Boot-Up is 10 seconds)
TLC to Connected        |  0       |  0 seconds  | Maximum delay in syncing box will be 10 seconds
Subsequent BAT update   |  0       | 100 seconds | -NA-
Successive BAT Updates  |  0       | 100 seconds | One after another immediately during processing
24 Hours Sync           | 24 Hours | 100 seconds | -NA-
Retry(In case of sync failure)           | 15 Mins | 100 seconds | -NA-
******************************************************************************/
static ULONG GetUpdateDelay(SEK_UPDATE_EVENT_TYPE update_type, SEK_UPDATE_DELAY_TYPE delay_type)
{
    ULONG delay = SEK_UPDATE_SYNC_TIME_DELAY_ZERO_SEC;

    DIAG_DECLARE_FUNCTION("GetUpdateDelay");
    DIAG_LOG_INFO(cloud_sync_diag_segment_id, (" immediate_random_delay[%d] , periodic_random_delay[%d] bat_sync_random_delay[%d]\n",
        f_cloud_sync_immediate_random_delay, f_cloud_sync_periodic_random_delay, f_cloud_sync_bat_sync_random_delay));

    if(delay_type == SEK_UPDATE_DELAY_TYPE_RETRY)
    {
        /*In case of irrecoverable errors, retry after 15 minutes + random 100 seconds */
        delay = (SEK_UPDATE_SYNC_TIME_RETRY_15_MIN_IN_MINS * SECONDS_PER_MINUTE * 1000);/*milliseconds*/
        /*Add randomized millisecond duration */
        delay += f_cloud_sync_immediate_random_delay;
    }
    else if(delay_type == SEK_UPDATE_DELAY_TYPE_REFRESH)
    {
       if(update_type == SEK_UPDATE_EVENT_TYPE_SEK)
        {
            if (f_sek_update_bat_changed == FALSE)
            {
                delay = (SEK_UPDATE_SYNC_TIME_DELAY_24_HR_IN_MINS * SECONDS_PER_MINUTE * 1000);/*milliseconds*/
               /* Adding a random milliseconds [based on configuration CLIENT_ID_SEK_PERIODIC_UPDATE]*/
                delay += f_cloud_sync_periodic_random_delay;
            }
            else
            {
              /*Add randomized millisecond duration */
               delay += f_cloud_sync_immediate_random_delay;
            }
        }
        else if(update_type == SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI)
        {
            /* Adding a few randomized millisecond [based on configuration CLIENT_ID_SEK_IMMEDIATE_UPDATE ]*/
            delay = (ULONG)f_cloud_sync_immediate_random_delay;

            if(CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI)
                && CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SEK))
            {
               delay += (SERVICE_LOGO_UPDATE_SYNC_TIME_DELAY_5_MINS * SECONDS_PER_MINUTE * 1000);/*milliseconds*/
            }
            else if(CHECK_IF_THIS_UPDATE_NEEDED(SEK_UPDATE_EVENT_TYPE_SERVICE_LOGO_URI) && f_sek_update_bat_changed == FALSE)
            {
                delay = (SEK_UPDATE_SYNC_TIME_DELAY_24_HR_IN_MINS * SECONDS_PER_MINUTE * 1000);/*milliseconds*/
                /* Adding a random milliseconds [based on configuration CLIENT_ID_SEK_PERIODIC_UPDATE]*/
                delay += f_cloud_sync_periodic_random_delay;
            }
        }
        else if((update_type == SEK_UPDATE_EVENT_TYPE_CHANNEL_LIST) ||
            (update_type == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST))
        {
            /*24 hrs retry*/
            delay = (SEK_UPDATE_SYNC_TIME_DELAY_24_HR_IN_MINS * SECONDS_PER_MINUTE * 1000);/*milliseconds*/
            /* Adding a randomized milliseconds factor [based on configuration CLIENT_ID_SEK_PERIODIC_UPDATE]*/
            delay += f_cloud_sync_periodic_random_delay;
        }
    }
    else if(delay_type == SEK_UPDATE_DELAY_TYPE_IMMEDIATE)
    {
        if( update_type == SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST)
        {
            /* On BAT update randomize with 10mins + bat update random delay */
            delay = (SEK_UPDATE_SYNC_TIME_DELAY_10_MINS * SECONDS_PER_MINUTE * 1000);/*milliseconds*/
            /* Adding a randomized milliseconds factor [based on configuration CLIENT_ID_BAT_SYNC_DELAY]*/
            delay += f_cloud_sync_bat_sync_random_delay;
        }
        else
        {
            /*Just add the randomization factor and perform immediate update*/
            delay += f_cloud_sync_immediate_random_delay;
        }
    }

    DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("timer has started succesfully delay [%d] for event_type[%d]\n",delay, update_type));
    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("timer has started succesfully delay [%d] for event_type[%d]\n",delay, update_type));
    return delay;
}


/******************************************************************************
*  Function Name : StartRandomSyncTimer
******************************************************************************/
static void StartRandomSyncTimer(SEK_UPDATE_EVENT_TYPE update_type, SEK_UPDATE_DELAY_TYPE delay_type)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    ULONG delay = 0;

    DIAG_DECLARE_FUNCTION("StartRandomSyncTimer");

    /*Reset retry conter.*/
    if(f_sek_update_retry_counter != 0)
    {
        DIAG_LOG_MIL(cloud_sync_diag_segment_id, ("Retry counter value[%d] :: Resetting it to 0 !!!",f_sek_update_retry_counter));
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Retry counter value[%d] :: Resetting it to 0 !!!",f_sek_update_retry_counter));
        f_sek_update_retry_counter = 0;
    }

    delay = GetUpdateDelay(update_type, delay_type);

    if (API_TIMER_ID_INVALID != f_sek_update_timer_id)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("timer already running %d",f_sek_update_timer_id));
    }
    else
    {
        status = (SYSTEM_STATUS)APISetTimerCallback((ULONG)delay, (TAG)update_type, RandomRetryTimerExpiryCb,
             (ULONG *)&f_sek_update_timer_id);

        if (OK == status)
        {
            status = SYSTEM_STATUS_OK;
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("timer has started succesfully delay [%d] for event_type[%d]\n",delay, update_type));
        }
        else
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, (" Failed to set the timer "));
        }
    }
}

static void StartUserProfileChannelsUpdate(void)
{
    SYSTEM_STATUS       sys_status = SYSTEMITC_NOT_OK;
    BOOLEAN is_set_service_in_active_profile_bit = FALSE;

    /* Reset service in active profile bit for all services */
    sys_status = DBS_API_UpdateServiceInActiveProfile(is_set_service_in_active_profile_bit);
    if (!SYSTEM_STATUS_IS_OK(sys_status))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Failed in DBS_API_UpdateServiceInActiveProfile with return_status 0x%08X", sys_status));
    }

    StartUpdate(SEK_UPDATE_EVENT_TYPE_USER_PROFILE_CHANNEL_LIST);

}

/******************************************************************************
*  Function Name : StopRandomSyncTimer
******************************************************************************/
static void StopRandomSyncTimer(void)
{
    DIAG_DECLARE_FUNCTION("StopRandomSyncTimer");

    if (API_TIMER_ID_INVALID != f_sek_update_timer_id)
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("stopping timer [0x%x]",f_sek_update_timer_id));
        APIClearTimerCallback((ULONG)f_sek_update_timer_id);
        f_sek_update_timer_id = API_TIMER_ID_INVALID;
    }
}

/*timer functions*/
/******************************************************************************
*  Function Name : RandomRetryTimerExpiryCb
******************************************************************************/
static void RandomRetryTimerExpiryCb(ULONG timer_id, TAG param)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SEK_UPDATE_SYNC_EVENT_PAYLOAD event_payload = {0};

    DIAG_DECLARE_FUNCTION("RandomRetryTimerExpiryCb");

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("timer callback recived "));

    event_payload.event_type = SEK_UPDATE_SYNC_EVENT_TYPE_TIMER_EXPIRED;
    event_payload.sync_event_payload.user_data = param;

    /*callback is one time only, need to start timer again*/
    f_sek_update_timer_id = API_TIMER_ID_INVALID;

    status = SYSTEMITC_API_PostEvent(&f_sek_update_sync_queue_handle,
                                        (uint32_t)event_payload.event_type , /* Event Type*/
                                        &event_payload, /* Payload */
                                        sizeof(SEK_UPDATE_SYNC_EVENT_PAYLOAD));

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Event post failed %d",status));
    }

    return;
}

/******************************************************************************
*  Function Name : SekUpdateSyncEvent2Str
******************************************************************************/
static UBYTE *SekUpdateSyncEvent2Str(_in_ SEK_UPDATE_SYNC_EVENT_TYPE event)
{
    switch (event)
    {
        case  SEK_UPDATE_SYNC_EVENT_TYPE_CONN_STATUS_CHANGE:
            return (UBYTE *)"SEK_UPDATE_SYNC_EVENT_TYPE_CONN_STATUS_CHANGE";
        case  SEK_UPDATE_SYNC_EVENT_TYPE_BAT_UPDATE:
            return (UBYTE *)"SEK_UPDATE_SYNC_EVENT_TYPE_BAT_UPDATE";
        case  SEK_UPDATE_SYNC_EVENT_TYPE_TIMER_EXPIRED:
            return (UBYTE *)"SEK_UPDATE_SYNC_EVENT_TYPE_TIMER_EXPIRED";
        case  SEK_UPDATE_SYNC_EVENT_TYPE_HTTP_RESPONSE_RECEIVED:
            return (UBYTE *)"SEK_UPDATE_SYNC_EVENT_TYPE_HTTP_RESPONSE_RECEIVED";
        case SEK_UPDATE_SYNC_EVENT_TYPE_RETRY_ON_RECOVERABLE_ERRORS:
            return (UBYTE *)"SEK_UPDATE_SYNC_EVENT_TYPE_RETRY_ON_RECOVERABLE_ERRORS";
        case SEK_UPDATE_SYNC_EVENT_TYPE_DEPMODE_UPDATE:
            return (UBYTE *)"SEK_UPDATE_SYNC_EVENT_TYPE_DEPMODE_UPDATE";
        case SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG:
            return (UBYTE *)"SEK_UPDATE_SYNC_EVENT_TYPE_REQUEST_FROM_EPG";
        case SEK_UPDATE_SYNC_EVENT_TYPE_FTI_SETUP_DONE:
            return (UBYTE *)"SEK_UPDATE_SYNC_EVENT_TYPE_FTI_SETUP_DONE";
        default :
            return (UBYTE *)"null";
    }
    return (UBYTE *)"unknown";
}

