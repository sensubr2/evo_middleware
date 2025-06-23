/*****************************************************************************
*  Copyright (c) 2025  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
 *
 *  Project Name          : AppEngine
 *  Task/Module Name      : commerical icon rule info
 *  File Name             : commercialicon.c
 *  Author                :
 *  Originated            :
 *
 *  Description           : App Engine interface for
 *                          Rule file & Commerical icon download through HTTP.
 *                          BAT linkage descriptor parsing.
 *
 ******************************************************************************/
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <string.h>
#include <libgen.h>

#include "type.h"
#include "device.h"
#include "hditype.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "apidld.h"
#include "apicontext.h"
#include "apidlddg.h"
#include "apicagen.h"
#include "ucos.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "appevent.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "apirtc.h"

#ifdef FEATURE_OPEN_APP_SUPPORT
#include "http_api_async.h"
#include "http_client.h"
#include "sysutils.h"
#include "systemutil_json.h"
#include "vws_ref_error.h"
#include "vws_common.h"
#include "vwsc_common.h"
#include "vwss_sp_util.h"
#include "nwm.h"

#include "parental.h"
#include "apicagen.h"
#include "videoguard.h"
#include "appenglog.h"
#include "enqutils.h"
#include "dvbsim.h"
#include "storage.h"
#include "system_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "service_api.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safe_lib.h"
#endif /* FEATURE_OPEN_APP_SUPPORT */

#include "commercialicon.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)            EPGE_PREINTOTTAPP_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef FEATURE_OPEN_APP_SUPPORT
#define COMMERCIAL_ICON_CHMOD_PERMISSIONS   ((mode_t)((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IXUSR | (uint32_t)S_IRGRP | (uint32_t)S_IWGRP | (uint32_t)S_IXGRP |(uint32_t)S_IROTH | (uint32_t)S_IXOTH ))
#define COMMERCIAL_ICON_DIRECTORY_PERMISSIONS       (0777)
#define COMMERCIAL_ICON_SYSTEM_CALL_FAILURE       (-1)

/* Commercial Icon Client*/
#define COMMERCIAL_ICON_CLIENT_NAME "COMICN"
#define COMMERCIAL_ICON_NUMBER_OF_MILLISECONDS_PER_MINUTE (60 * 1000)
#define COMMERCIAL_ICON_HTTPS_STR "https"
#define COMMERCIAL_ICON_HTTPS_STR_LENGTH (5)
#define COMMERCIAL_ICON_HTTPS_OPTIONS_LENGTH (4)
#define COMMERCIAL_ICON_HTTPS_CERT_FILE "/NDS/config/CSDS_Cert.pem"
#define COMMERCIAL_ICON_HTTPS_DEFAULT_SSLVERSION 6
#define COMMERCIAL_ICON_HTTPS_VERIFY_HOST 0
#define COMMERCIAL_ICON_HTTPS_VERIFY_PEER 0
#define COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH (7)

typedef enum _COMMERCIAL_ICON_CACHE_STATUS_
{
    COMMERCIAL_ICON_STATUS_NOT_AVAILABLE = 0,
    COMMERCIAL_ICON_STATUS_INPROGRESS = 1,
    COMMERCIAL_ICON_STATUS_RULE_FILE_FAILED = 2,
    COMMERCIAL_ICON_STATUS_RULE_FILE_COMPLETE = 3,
    COMMERCIAL_ICON_STATUS_ICON_FILE_FAILED = 4,
    COMMERCIAL_ICON_STATUS_ICON_FILE_COMPLETE = 5,
} COMMERCIAL_ICON_CACHE_STATUS;

typedef struct _COMMERCIAL_ICON_CACHE_DATA_
{
    ULONG timer_id;
    ULONG start_x;
    ULONG start_y;
    ULONG move_around_position; /* pixels to shift*/
    ULONG move_around_timer; /* timer duration in seconds */
    COMMERCIAL_ICON_CACHE_STATUS cache_status;
    VWS_NWM_CONN_STATUS conn_status;
    SERVICE_REF service_ref;
    USHORT retry_index;
    UBYTE icon_file_url[COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH]; /* http url of icon file */
    UBYTE icon_file[ENG_COMMERCIAL_ICON_MAX_URL_LEN]; /* persisted path of icon file in flash */
    /* Hidden channel logo file path got from service logo db - needed to monitor for actual file to be acquired */
    UBYTE hidden_service_logo_file_path[DBS_DB_SERVICE_LOGO_MAX_LEN];
} COMMERCIAL_ICON_CACHE_DATA;
#endif

/*********************Global Variables *******************************************/

/*********************Static Variables *******************************************/
#ifdef FEATURE_OPEN_APP_SUPPORT
static CLIENT_COMMERCIAL_ICON_INFO f_commercial_icon_cfg;
static COMMERCIAL_ICON_CACHE_DATA f_commercial_icon_cache;
static HTTP_OPTION_VALUES f_https_options[] =
    {
        {HTTP_API_OPT_CAINFO, (void *)COMMERCIAL_ICON_HTTPS_CERT_FILE},
        {HTTP_API_OPT_SSLVERSION, (void *)COMMERCIAL_ICON_HTTPS_DEFAULT_SSLVERSION},
        {HTTP_API_OPT_SSL_VERIFYHOST,(void *)COMMERCIAL_ICON_HTTPS_VERIFY_HOST},
        {HTTP_API_OPT_SSL_VERIFYPEER, (void*)COMMERCIAL_ICON_HTTPS_VERIFY_PEER}
    };

#endif

/*********************Static API Declarations *******************************************/
#ifdef FEATURE_OPEN_APP_SUPPORT
static void ConnectivityStatusCallback(VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO *error_code);
static void HandleNWMStatusEvent(uint8_t *event_payload);
static void FetchIconFileFromIP(void);
static void FetchRuleFileFromIP(void);
static size_t HttpHeaderCB(void *ptr, size_t size, size_t nmemb, void *prv_data);
static size_t HttpWriteCBForRuleFile(char *buffer, size_t size, size_t nmemb, void *user_data);
static void HttpAsyncNotificationCBForRuleFile(HTTP_API_Handle_t *session_handle,
    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *user_data);
static size_t HttpWriteCBForIconFile(char *buffer, size_t size, size_t nmemb, void *user_data);
static void HttpAsyncNotificationCBForIconFile(HTTP_API_Handle_t *session_handle,
    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *user_data);
static void StartTimerForIPDownload(BOOLEAN failure_retry);
static void TimerCBForIPDownload(ULONG timer_id, TAG param);
static void UpdateCommercialIconFileExtension(void);
static void ProcessBATLinkageDescritor(void);
static void ProcessServiceLogoDBUpdateEvent(void);
static void TimerCBForLogoDBIconFile(ULONG timer_id, TAG param);
static BOOLEAN CheckForIconFileExistence(char *file_name);
static BOOLEAN HandleIconFileContent(char *src_name, char *dest_name);
static BOOLEAN PersistIconFileContent(char *src_file_name, char *src_buffer, size_t src_length);

#endif /* FEATURE_OPEN_APP_SUPPORT */

/*********************External Functions **********************************/

/******************************************************************************
 *  Function    : COMMERCIAL_ICON_Init
 *
 *  Description : Initialization of Commercial icon info module
 *
 *  Parameters  : None
 *
 *  Returns     : None
  *****************************************************************************/
void COMMERCIAL_ICON_Init(void)
{
    STATUS status = ERROR;
#ifdef FEATURE_OPEN_APP_SUPPORT
    NWM_CONNECTION_STATUS_CLIENT handler;

    EPGE_ENTRY_DBG(("COMMERCIAL_ICON_Init"));

    do
    {
        memset_s(&f_commercial_icon_cfg, sizeof(CLIENT_COMMERCIAL_ICON_INFO), 0, sizeof(CLIENT_COMMERCIAL_ICON_INFO));
        memset_s(&f_commercial_icon_cache, sizeof(COMMERCIAL_ICON_CACHE_DATA), 0, sizeof(COMMERCIAL_ICON_CACHE_DATA));
        memset_s(handler.client_name, sizeof(handler.client_name), '\0', sizeof(handler.client_name));
        memset_s(f_commercial_icon_cache.icon_file, sizeof(f_commercial_icon_cache.icon_file), '\0', sizeof(f_commercial_icon_cache.icon_file));

        status = CLIENT_GetCommercialIconInfo(&f_commercial_icon_cfg);

        if (status != OK)
        {
            EPGE_ERROR_DBG(("COMMERCIAL_ICON_Init Failed in CLIENT_GetCommercialIconInfo,.status:0x%08X", status));
            break;
        }

        EPGE_DBG(("commercial icon BAT linkage desc type 0x:%x",f_commercial_icon_cfg.linkage_type));
        EPGE_DBG(("commercial icon rule file url: %s",f_commercial_icon_cfg.rule_file_url));
        EPGE_DBG(("commercial icon periodic refresh interval:%d",f_commercial_icon_cfg.refresh_interval));
        EPGE_DBG(("commercial icon retry interval :%d",f_commercial_icon_cfg.retry_interval));
        EPGE_DBG(("commercial icon max retry count:%d",f_commercial_icon_cfg.max_retry_count));
        EPGE_DBG(("commercial icon ICON file storage path:%s",f_commercial_icon_cfg.icon_file_path));
        EPGE_DBG(("commercial icon ICON file name:%s",f_commercial_icon_cfg.icon_file_name));

        handler.callback = ConnectivityStatusCallback;
        handler.notify_retry_status = FALSE;

        if (EOK != strncpy_s(handler.client_name, sizeof(handler.client_name),
            COMMERCIAL_ICON_CLIENT_NAME, strnlen_s(COMMERCIAL_ICON_CLIENT_NAME,
            (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1))))
        {
            EPGE_ERROR_DBG(("COMMERCIAL_ICON_Init Failed in strncpy_s"));
            break;
        }

        /* register for connectivity status */
        if (SYSTEM_STATUS_OK != VWS_NWM_RegisterConnectionStatusHandler(handler))
        {
            EPGE_ERROR_DBG(("VWS_NWM_RegisterConnectionStatusHandler Failed...!!"));
            break;
        }

        f_commercial_icon_cache.timer_id = API_TIMER_ID_INVALID;
        /* Update the icon file name with proper extension, by reading the actual file
           extension present in persisted path */
        UpdateCommercialIconFileExtension();

        status = OK;
    }while (0);
    EPGE_EXIT_DBG(("exit with status:0x%08X", status));
#endif /* FEATURE_OPEN_APP_SUPPORT */

}

STATUS COMMERCIAL_ICON_EventHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = ERROR ;
#ifdef FEATURE_OPEN_APP_SUPPORT
    EPGE_ENTRY_DBG(("COMMERCIAL_ICON_EventHandler"));

    switch (event)
    {
        case AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY:
            /* check commercial box or not and then trigger http download of rule file */
            EPGE_DBG(("Received event AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY"));
            HandleNWMStatusEvent(payload);
            status = OK;
            break;
        case AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE:
            EPGE_DBG(("Received event AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE"));
            FetchIconFileFromIP();
            status = OK;
            break;
        case AP_EV_COMMERCIAL_ICON_SEND_NOTIFICATION:
            EPGE_DBG(("Received event AP_EV_COMMERCIAL_ICON_SEND_NOTIFICATION"));
            ENGAPISystemNotifyCommercialIconInfo();
            status = OK;
            break;
        default:
            status = STATUS_CONTINUE;
            break;
    }
    EPGE_EXIT_DBG(("COMMERCIAL_ICON_EventHandler status : %x", status));
#else
    status = STATUS_CONTINUE;
#endif /* FEATURE_OPEN_APP_SUPPORT */
    return status;
}

STATUS ENGAPISystemGetCommercialIconInfo(_out_ SYSTEM_COMMERCIAL_ICON_INFO *commercial_icon_info)
{
    STATUS status = ERROR;

#ifdef FEATURE_OPEN_APP_SUPPORT
    EPGE_ENTRY_DBG(("ENGAPISystemGetCommercialIconInfo"));

    if (commercial_icon_info != NULL)
    {
        commercial_icon_info->start_x = (USHORT)f_commercial_icon_cache.start_x;
        commercial_icon_info->start_y = (USHORT)f_commercial_icon_cache.start_y;
        commercial_icon_info->move_around_position = (SHORT)f_commercial_icon_cache.move_around_position;
        commercial_icon_info->move_around_timer = f_commercial_icon_cache.move_around_timer;
        APIStrCpy(commercial_icon_info->icon_file, f_commercial_icon_cache.icon_file);
        status = OK;
        EPGE_DBG((" returns x:%d y:%d pos:%d timer:%d icon_file:%s",commercial_icon_info->start_x,
            commercial_icon_info->start_y, commercial_icon_info->move_around_position,
            commercial_icon_info->move_around_timer, commercial_icon_info->icon_file));
    }
    EPGE_EXIT_DBG(("ENGAPISystemGetCommercialIconInfo status : %d", status));
#endif /* FEATURE_OPEN_APP_SUPPORT */
    return status;
}

void COMMERCIAL_ICON_ProcessNewBAT(void)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    EPGE_ENTRY_DBG(("COMMERCIAL_ICON_ProcessNewBAT"));
    EPGE_DBG((" calling ProcessBATLinkageDescritor"));
    ProcessBATLinkageDescritor();
    EPGE_EXIT_DBG(("COMMERCIAL_ICON_ProcessNewBAT"));
#endif /* FEATURE_OPEN_APP_SUPPORT */
}

void COMMERCIAL_ICON_HandleCAEvents(void)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    EPGE_ENTRY_DBG(("COMMERCIAL_ICON_HandleCAEvents"));

    EPGE_DBG(("Received CA event with cache_status:%d nwm_conn_status:%d ",
        f_commercial_icon_cache.cache_status, f_commercial_icon_cache.conn_status));

    /* Always process BAT linkage descriptor in DTH mode, as a fail safe way of handling
       http errors if any in IP based flow. */
    EPGE_DBG(("on CA event calling ProcessBATLinkageDescritor"));
    ProcessBATLinkageDescritor();

    /* Received CA event while in connected mode, trigger IP flow also */
    if ((f_commercial_icon_cache.conn_status == VWS_NWM_CONN_STATUS_CONNECTED) &&
        (f_commercial_icon_cache.cache_status != COMMERCIAL_ICON_STATUS_ICON_FILE_COMPLETE))
    {
        EPGE_DBG(("on CA event calling FetchRuleFileFromIP"));
        FetchRuleFileFromIP();
    }

    EPGE_EXIT_DBG(("COMMERCIAL_ICON_HandleCAEvents"));
#endif /* FEATURE_OPEN_APP_SUPPORT */

}

void COMMERCIAL_ICON_HandleServiceLogoUpdate(void)
{
#ifdef FEATURE_OPEN_APP_SUPPORT
    EPGE_ENTRY_DBG(("COMMERCIAL_ICON_HandleServiceLogoUpdate"));

    ProcessServiceLogoDBUpdateEvent();

    EPGE_EXIT_DBG(("COMMERCIAL_ICON_HandleServiceLogoUpdate"));
#endif

}

/*********************Internal Functions **********************************/

#ifdef FEATURE_OPEN_APP_SUPPORT

static void ConnectivityStatusCallback(VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO *error_code)
{
    STATUS ret_status = ERROR ;

    EPGE_ENTRY_DBG(("ConnectivityStatusCallback"));
    ret_status = APISendSelfEvent(AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY, (void*)&status, (int)sizeof(VWS_NWM_CONN_STATUS));

    if (ret_status != OK)
    {
        EPGE_ERROR_DBG(("Posting of event AP_EV_COMMERCIAL_ICON_NWM_CONNECTIVITY failed...!! "));
    }
    EPGE_EXIT_DBG(("ConnectivityStatusCallback"));
}

static void HandleNWMStatusEvent(uint8_t *event_payload)
{
    EPGE_ENTRY_DBG(("HandleNWMStatusEvent"));

    VWS_NWM_CONN_STATUS *conn_status = (VWS_NWM_CONN_STATUS*)event_payload;
    if (conn_status == NULL)
    {
        EPGE_ERROR_DBG(("Failed due to NULL payload in NWM event"));
    }
    else if (*conn_status == VWS_NWM_CONN_STATUS_CONNECTED)
    {
        EPGE_DBG(("received NWM event:%d handled", *conn_status));
        f_commercial_icon_cache.conn_status = *conn_status;

        /* No need to fetch rule file on every connection event,
           if already files are acquired - periodic update is sufficient */
        if (f_commercial_icon_cache.cache_status != COMMERCIAL_ICON_STATUS_ICON_FILE_COMPLETE)
        {
            FetchRuleFileFromIP();
        }
    }
    else
    {
        f_commercial_icon_cache.conn_status = *conn_status;
        EPGE_DBG(("received NWM event:%d not handled", *conn_status));
    }
    EPGE_EXIT_DBG(("HandleNWMStatusEvent"));
}

static void FetchIconFileFromIP(void)
{
    USHORT options_length = 0;
    char *sub_string = NULL;

    EPGE_ENTRY_DBG(("FetchIconFileFromIP"));

    /* clear old timer data */
    if (f_commercial_icon_cache.timer_id != API_TIMER_ID_INVALID)
    {
        APIClearTimerCallback(f_commercial_icon_cache.timer_id);
        f_commercial_icon_cache.timer_id = API_TIMER_ID_INVALID;
    }

    if ((EOK == strstr_s((char*)f_commercial_icon_cache.icon_file_url, (rsize_t)COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH,
                 (const char*)COMMERCIAL_ICON_HTTPS_STR, (rsize_t)COMMERCIAL_ICON_HTTPS_STR_LENGTH, &sub_string)) &&
        (sub_string != NULL))
    {
        options_length = COMMERCIAL_ICON_HTTPS_OPTIONS_LENGTH;
        EPGE_DBG(("found the url as https, add required options"));
    }

    if (OK != HTTPCLIENT_SendAsyncRequest((UBYTE *)f_commercial_icon_cache.icon_file_url,
                                     HttpAsyncNotificationCBForIconFile,
                                     HttpWriteCBForIconFile,
                                     HttpHeaderCB,
                                     APPENG_HTTP_REQUEST_METHOD_GET,
                                     (ULONG)0,
                                     f_https_options, options_length, NULL))
    {
        EPGE_ERROR_DBG(("Sending http request failed for icon file failed, start the retry timer"));
        StartTimerForIPDownload(TRUE);
    }
    EPGE_EXIT_DBG(("FetchIconFileFromIP"));
}

static void FetchRuleFileFromIP(void)
{
    UBYTE commercial_property_value = false;
    STATUS status = ERROR;
    USHORT options_length = 0U;
    char *sub_string = NULL;

    EPGE_ENTRY_DBG(("FetchRuleFileFromIP"));

    status = ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL,
                                            &commercial_property_value);
    EPGE_DBG(("ENGAPIVideoguardReadCaPersonalProperty, with status:%d commercial_property_value:%d",status, commercial_property_value));
    if (commercial_property_value)
    {
        /* clear old timer data */
        if (f_commercial_icon_cache.timer_id != API_TIMER_ID_INVALID)
        {
            APIClearTimerCallback(f_commercial_icon_cache.timer_id);
            f_commercial_icon_cache.timer_id = API_TIMER_ID_INVALID;
        }

        if ((EOK == strstr_s((char*)f_commercial_icon_cfg.rule_file_url, (rsize_t)COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH,
                     (const char*)COMMERCIAL_ICON_HTTPS_STR, (rsize_t)COMMERCIAL_ICON_HTTPS_STR_LENGTH, &sub_string)) &&
            (sub_string != NULL))
        {
            options_length = COMMERCIAL_ICON_HTTPS_OPTIONS_LENGTH;
            EPGE_DBG(("found the url as https, add required options"));
        }

        if (OK != HTTPCLIENT_SendAsyncRequest((UBYTE *)f_commercial_icon_cfg.rule_file_url,
                                         HttpAsyncNotificationCBForRuleFile,
                                         HttpWriteCBForRuleFile,
                                         HttpHeaderCB,
                                         APPENG_HTTP_REQUEST_METHOD_GET,
                                         (ULONG)0,
                                         f_https_options, options_length, NULL))
        {
            EPGE_ERROR_DBG(("Sending http request for rule file failed, start the retry timer"));
            StartTimerForIPDownload(TRUE);
        }
        else
        {
            f_commercial_icon_cache.cache_status = COMMERCIAL_ICON_STATUS_INPROGRESS;
        }

    }
    else
    {
        EPGE_DBG(("Non commercial STB, no more processing required"));
    }
    EPGE_EXIT_DBG(("FetchRuleFileFromIP"));
}

static size_t HttpHeaderCB(void *ptr, size_t size, size_t nmemb, void *prv_data)
{
    EPGE_DBG(("Inside HttpHeaderCB"));
    return (size * nmemb);
}

static size_t HttpWriteCBForRuleFile(char *buffer, size_t size, size_t nmemb, void *user_data)
{
    size_t length = size * nmemb;
    SYSTEMUTIL_JSON_Item root_obj = NULL;
    SYSTEMUTIL_CTX_Context ctx = NULL;
    LONG int_value = 0;

    EPGE_DBG(("Inside HttpWriteCBForRuleFile with length:%d",length));

    do
    {
        if (buffer == NULL || length <= 0)
        {
            EPGE_ERROR_DBG(("Failed as either buffer[%x] is NULL or length [%d] is zero", buffer, length));
            break;
        }

        EPGE_DBG(("HttpWriteCBForRuleFile response chunk = %s", buffer));

        f_commercial_icon_cache.cache_status = COMMERCIAL_ICON_STATUS_RULE_FILE_FAILED;
        if (!(root_obj = VWSS_UTIL_InitSystemUtilJson(&ctx, (char *)buffer)))
        {
            EPGE_ERROR_DBG(("HttpWriteCBForRuleFile SYSTEMUTIL_JSON_Parse error, body=%s, %p", buffer, ctx));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetStringValueFromJSON(root_obj, "iconFile", (void *)&f_commercial_icon_cache.icon_file_url, (size_t)COMMERCIAL_ICON_MAX_RULE_FILE_URL_LENGTH)))
        {
            EPGE_ERROR_DBG(("HttpWriteCBForRuleFile iconFile not found in json response "));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(root_obj,
                                        "startX",
                                        (void *)&int_value)))
        {
            EPGE_ERROR_DBG(("startX info is not available"));
            break;
        }
        f_commercial_icon_cache.start_x = (ULONG)int_value;

        if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(root_obj,
                                        "startY",
                                        (void *)&int_value)))
        {
            EPGE_ERROR_DBG(("startY info is not available"));
            break;
        }
        f_commercial_icon_cache.start_y = (ULONG)int_value;

        if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(root_obj,
                                        "moveAroundPosition",
                                        (void *)&int_value)))
        {
            EPGE_ERROR_DBG(("moveAroundPosition info is not available"));
            break;
        }
        f_commercial_icon_cache.move_around_position= (ULONG)int_value;

        if (!SYSTEM_STATUS_IS_OK(VWSS_UTIL_GetItemValueFromJSON(root_obj,
                                        "moveAroundTimer",
                                        (void *)&int_value)))
        {
            EPGE_ERROR_DBG(("moveAroundTimer info is not available"));
            break;
        }
        f_commercial_icon_cache.move_around_timer = (ULONG)int_value;
        f_commercial_icon_cache.cache_status = COMMERCIAL_ICON_STATUS_RULE_FILE_COMPLETE;
        f_commercial_icon_cache.retry_index = 0;

        EPGE_DBG(("HttpWriteCBForRuleFile iconFile %s", f_commercial_icon_cache.icon_file_url));
        EPGE_DBG(("HttpWriteCBForRuleFile start_x %d", f_commercial_icon_cache.start_x));
        EPGE_DBG(("HttpWriteCBForRuleFile start_y %d", f_commercial_icon_cache.start_y));
        EPGE_DBG(("HttpWriteCBForRuleFile move_around_position %d", f_commercial_icon_cache.move_around_position));
        EPGE_DBG(("HttpWriteCBForRuleFile move_around_timer %d", f_commercial_icon_cache.move_around_timer));

    } while (0);

    /* clear json context and root item created */
    if (root_obj)
    {
        SYSTEMUTIL_JSON_Item_Delete(root_obj);
    }

    if (ctx)
    {
        VWSS_UTIL_TermSystemUtilJson(&ctx);
    }
    return length;
}

static void HttpAsyncNotificationCBForRuleFile(HTTP_API_Handle_t *session_handle,
    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *user_data)
{
    ULONG http_code = 0U;
    ULONG payload = 0;

    EPGE_DBG(("session_handle %p, status 0x%x, event %d, user_data %p",session_handle, status, event, user_data));
    EPGE_DBG(("cache_status:%d", f_commercial_icon_cache.cache_status));

    HTTP_API_GetInfo(session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code);
    if ((HTTP_STATUS_CODE_200 != http_code) || (HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED != event))
    {
        EPGE_ERROR_DBG(("Rule file request failed, http code %d event %d", http_code, event));
        f_commercial_icon_cache.cache_status = COMMERCIAL_ICON_STATUS_RULE_FILE_FAILED;
    }

    /* Destroy session created in HTTPCLIENT_SendAsyncRequest(). */
    if (NULL != session_handle)
    {
        HTTP_API_SessionDestroy(session_handle);
        session_handle = NULL;
    }

    if (f_commercial_icon_cache.cache_status == COMMERCIAL_ICON_STATUS_RULE_FILE_COMPLETE)
    {
        if (OK != APISendSelfEvent(AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE, (void *)&payload, (int)sizeof(payload)))
        {
            EPGE_ERROR_DBG(("Posting of event AP_EV_COMMERCIAL_ICON_FETCH_ICON_FILE failed...!! "));
        }
    }
    else
    {
        StartTimerForIPDownload(TRUE);
    }

}
static size_t HttpWriteCBForIconFile(char *buffer, size_t size, size_t nmemb, void *user_data)
{
    size_t length = size * nmemb;
    FILE *dest_fp = NULL;
    unsigned char *dest_buffer = NULL;
    struct stat dest_file_stat = {0};
    size_t dest_bytes_read = 0;
    int mem_diff = 0;

    EPGE_DBG(("Inside HttpWriteCBForIconFile with length:%d",length));
    do
    {
        if (buffer == NULL || length <= 0)
        {
            EPGE_ERROR_DBG(("Failed as either buffer[%x] is NULL or length [%d] is zero", buffer, length));
            break;
        }

        /* icon file will not exist for very first time, that failure is ignored */
        dest_fp = fopen((const char*)f_commercial_icon_cache.icon_file, "rb");
        if (dest_fp != NULL)
        {
            if (fstat(fileno(dest_fp), &dest_file_stat) == COMMERCIAL_ICON_SYSTEM_CALL_FAILURE)
            {
                EPGE_ERROR_DBG(("fstat failed for %s (%s)", f_commercial_icon_cache.icon_file, strerror(errno)));
            }

            if (dest_file_stat.st_size > 0)
            {
                EPGE_DBG(("APIMalloc for dest_file_stat for size[%d]", dest_file_stat.st_size));
                dest_buffer = (unsigned char*)APIMalloc((size_t)dest_file_stat.st_size);
                if (dest_buffer != NULL)
                {
                    dest_bytes_read = fread(dest_buffer, sizeof(unsigned char), (size_t)dest_file_stat.st_size, dest_fp);
                }
            }
        }
        else
        {
            EPGE_DBG(("dest_file will not exist for very first time, that failure is ignored"));
        }

        if ((dest_bytes_read == length) &&
            ((memcmp_s(buffer, length, dest_buffer, dest_bytes_read, &mem_diff) == EOK) &&
             (mem_diff == 0)))
        {
            EPGE_DBG(("File contents are same, skip writing into flash multiple times"));
            f_commercial_icon_cache.cache_status = COMMERCIAL_ICON_STATUS_ICON_FILE_COMPLETE;
            f_commercial_icon_cache.retry_index = 0;
            break;
        }

        if (PersistIconFileContent((char*)f_commercial_icon_cache.icon_file_url, buffer, length) == TRUE)
        {
            EPGE_ERROR_DBG(("PersistIconFileContent success"));
            f_commercial_icon_cache.cache_status = COMMERCIAL_ICON_STATUS_ICON_FILE_COMPLETE;
            f_commercial_icon_cache.retry_index = 0;
        }
    } while (0);

    if (dest_fp != NULL)
    {
        fclose(dest_fp);
        dest_fp = NULL;
    }

    if (dest_buffer != NULL)
    {
        APIFree(dest_buffer);
        dest_buffer = NULL;
    }

    return length;
}

static void HttpAsyncNotificationCBForIconFile(HTTP_API_Handle_t *session_handle,
    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *user_data)
{
    ULONG http_code = 0U;
    BOOLEAN failure_retry = FALSE;
    ULONG payload = 0;

    EPGE_DBG(("session_handle %p, status 0x%x, event %d, user_data %p",session_handle, status, event, user_data));

    HTTP_API_GetInfo(session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code);
    if ((HTTP_STATUS_CODE_200 != http_code) || (HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED != event))
    {
        EPGE_ERROR_DBG(("Icon file request failed, http code %d event %d", http_code, event));
        f_commercial_icon_cache.cache_status = COMMERCIAL_ICON_STATUS_ICON_FILE_FAILED;
    }

    /* Destroy session created in HTTPCLIENT_SendAsyncRequest(). */
    if (NULL != session_handle)
    {
        HTTP_API_SessionDestroy(session_handle);
        session_handle = NULL;
    }

    /* start periodic refresh timer on successful download else start retry interval timer*/
    if (f_commercial_icon_cache.cache_status == COMMERCIAL_ICON_STATUS_ICON_FILE_FAILED)
    {
        failure_retry = TRUE;
    }
    else
    {
        if (OK != APISendSelfEvent(AP_EV_COMMERCIAL_ICON_SEND_NOTIFICATION, (void *)&payload, (int)sizeof(payload)))
        {
            EPGE_ERROR_DBG(("Posting of event AP_EV_COMMERCIAL_ICON_SEND_NOTIFICATION failed...!! "));
        }
    }
    StartTimerForIPDownload(failure_retry);
}

/* start timer with refresh_interval delay(long duration), if failure_retry is FALSE
   start timer with retry_interval delay(short duration),.if failure_retry is TRUE
   If maximum retry attempts are completed with failure, then start the refresh_interval delay timer.
 */
static void StartTimerForIPDownload(BOOLEAN failure_retry)
{
    ULONG delay = (ULONG)f_commercial_icon_cfg.refresh_interval * COMMERCIAL_ICON_NUMBER_OF_MILLISECONDS_PER_MINUTE;
    EPGE_DBG(("failure_retry:%d retry_index:%d cache_status:%d",failure_retry, f_commercial_icon_cache.retry_index, f_commercial_icon_cache.cache_status));

    /* clear old timer data */
    if (f_commercial_icon_cache.timer_id != API_TIMER_ID_INVALID)
    {
        APIClearTimerCallback(f_commercial_icon_cache.timer_id);
        f_commercial_icon_cache.timer_id = API_TIMER_ID_INVALID;
    }

    if (failure_retry)
    {
        if(f_commercial_icon_cache.retry_index < f_commercial_icon_cfg.max_retry_count)
        {
            delay = (ULONG)f_commercial_icon_cfg.retry_interval * COMMERCIAL_ICON_NUMBER_OF_MILLISECONDS_PER_MINUTE;
            f_commercial_icon_cache.retry_index++;
        }
    }

    /* reset retry_index after attempting max_retry_count requests */
    if (delay == (f_commercial_icon_cfg.refresh_interval * COMMERCIAL_ICON_NUMBER_OF_MILLISECONDS_PER_MINUTE))
    {
        f_commercial_icon_cache.retry_index = 0;
    }

    EPGE_DBG(("starting timer with delay:%d retry_index:%d", delay, f_commercial_icon_cache.retry_index));
    /* register for cache refresh timer callback */
    if (OK != APISetTimerCallback(delay,
                                NULL,
                                TimerCBForIPDownload,
                                &f_commercial_icon_cache.timer_id))
    {
        EPGE_ERROR_DBG(("StartTimerForIPDownload Timer callback registration failed"));
        f_commercial_icon_cache.timer_id = API_TIMER_ID_INVALID;
    }

}

static void TimerCBForIPDownload(ULONG timer_id, TAG param)
{
    EPGE_DBG(("Timer expiry with retry_index:%d cache status:%d", f_commercial_icon_cache.retry_index, f_commercial_icon_cache.cache_status));

    f_commercial_icon_cache.timer_id = API_TIMER_ID_INVALID;

    if (f_commercial_icon_cache.cache_status == COMMERCIAL_ICON_STATUS_ICON_FILE_FAILED)
    {
        FetchIconFileFromIP();
    }
    else
    {
        FetchRuleFileFromIP();
    }
}

static void UpdateCommercialIconFileExtension(void)
{
    FFS_ACTIVE_FILES_INFO   active_files_info = {0, NULL};
    ULONG                   active_files_number = 0;
    FFS_ERROR               ffs_error = FFS_ERR_NOT_SUPPORTED;
    char* file_ext = NULL;
    char* file_name = NULL;
    char *icon_dir_path = NULL; /* it holds "/mnt/flash/icon" */
    char *icon_dir_name = NULL; /* to pass it to APIFFS as "icon" */

    do
    {
        icon_dir_path = strdup((const char*)f_commercial_icon_cfg.icon_file_path);
        if (icon_dir_path == NULL)
        {
            EPGE_ERROR_DBG(("failed in strdup with error:(%s)", strerror(errno)));
            break;
        }

        icon_dir_name = basename(icon_dir_path);
        if (icon_dir_name == NULL)
        {
            EPGE_ERROR_DBG(("failed in basename with error:(%s)", strerror(errno)));
            break;
        }

        ffs_error = APIFFS_GetNoOfActiveFileNames((UBYTE*)icon_dir_name, &active_files_number);

        if (ffs_error != FFS_ERR_OK || active_files_number == 0)
        {
            EPGE_ERROR_DBG(("APIFFS_GetNoOfActiveFileNames failed with ffs error:%d active_files_number:%d", ffs_error, active_files_number));
            break;
        }

        if (active_files_number > 1)
        {
            EPGE_ERROR_DBG(("APIFFS_GetNoOfActiveFileNames with more than one file, active_files_number:%d", active_files_number));
            /* Delete all files as cleanup and start fresh collection */
            ffs_error = APIFFS_DeleteDirectory((UBYTE*)icon_dir_name);
            EPGE_DBG(("APIFFS_DeleteDirectory returned with ffs error:%d ", ffs_error));
            break;
        }
        EPGE_DBG(("Number of files found in %s as %d", f_commercial_icon_cfg.icon_file_path, active_files_number));
        /*got number of active files, now get the active files.*/
        active_files_info.p_active_file_names = APIMalloc(active_files_number * sizeof(FFS_ACTIVE_FILE_NAMES));
        if (active_files_info.p_active_file_names == NULL)
        {
            EPGE_ERROR_DBG(("APIMalloc failed for active_files_info"));
            break;
        }
        memset_s(active_files_info.p_active_file_names, active_files_number * sizeof(FFS_ACTIVE_FILE_NAMES), 0, active_files_number * sizeof(FFS_ACTIVE_FILE_NAMES));
        active_files_info.no_of_active_files = active_files_number;

        ffs_error = APIFFS_GetAllActiveFileNames((UBYTE*)icon_dir_name, &active_files_info);
        if (ffs_error != FFS_ERR_OK)
        {
            EPGE_ERROR_DBG(("APIFFS_GetAllActiveFileNames failed with ffs error:%d", ffs_error));
            break;
        }

        file_name = (char*)&(active_files_info.p_active_file_names[0].file_name);
        if (file_name == NULL)
        {
            EPGE_ERROR_DBG(("Got file name as NULL"));
            break;
        }

        file_ext = strrchr((const char*)file_name, '.');
        if (file_ext == NULL)
        {
            EPGE_ERROR_DBG(("Got file extension as NULL for file_name:%s", file_name));
            break;
        }
        EPGE_DBG(("extension of file %s is %s", file_name, file_ext));

        snprintf((char*)f_commercial_icon_cache.icon_file, (size_t )ENG_COMMERCIAL_ICON_MAX_URL_LEN, "%s/%s%s",
        f_commercial_icon_cfg.icon_file_path, f_commercial_icon_cfg.icon_file_name, file_ext);

        EPGE_DBG(("constructed file name from persisted path as %s", f_commercial_icon_cache.icon_file));
    } while (0);

    if (active_files_info.p_active_file_names != NULL)
    {
        APIFree(active_files_info.p_active_file_names);
        active_files_info.p_active_file_names = NULL;
    }

    if (icon_dir_path)
    {
        free(icon_dir_path);
        icon_dir_path = NULL;
    }
}

static void ProcessBATLinkageDescritor(void)
{
    UBYTE commercial_property_value = false;
    STATUS status = ERROR;
    UBYTE byte_data = 0;
    USHORT short_data = 0;
    USHORT bits_processed =0;
    BOOLEAN data_changed = FALSE;
    USHORT private_data_length = COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH;
    UBYTE private_data_bytes[COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH] = {0};

    do
    {
        if (ENGAPIStorageGetDeploymentMode() != DEPLOYMENT_MODE_DTH)
        {
            EPGE_ERROR_DBG(("Not a DTH stb, skip BAT linkage descriptor processing"));
            break;
        }

        if (f_commercial_icon_cfg.linkage_type == 0)
        {
            EPGE_ERROR_DBG(("Linkage type not configured from client.cfg"));
            break;
        }

        status = ENGAPIVideoguardReadCaPersonalProperty(CA_PERSONAL_PROPERTY_IS_COMMERICAL,
                                                &commercial_property_value);
        EPGE_DBG(("ENGAPIVideoguardReadCaPersonalProperty, with status:%d commercial_property_value:%d",status, commercial_property_value));
        if (commercial_property_value == false)
        {
            EPGE_DBG(("Not a commercial stb, skip BAT linkage descriptor processing"));
            break;
        }

        status = DVBSIM_GetReplacementServiceBATLinkage(f_commercial_icon_cfg.linkage_type, private_data_bytes, &private_data_length, &f_commercial_icon_cache.service_ref);
        if (status != OK)
        {
            EPGE_ERROR_DBG(("DVBSIM_GetReplacementServiceBATLinkage failed with status:%d linkage_type:%x", status, f_commercial_icon_cfg.linkage_type));
            break;
        }

        if (private_data_length != COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH)
        {
            EPGE_ERROR_DBG(("DVBSIM_GetReplacementServiceBATLinkage failed private_data_length[%d] is not of expected length[%d]", private_data_length, COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH));
            break;
        }


        EPGE_DBG(("DVBSIM_GetReplacementServiceBATLinkage returned with length:%d srv_ref (%d , %d , %d)",
            private_data_length, f_commercial_icon_cache.service_ref.original_network_id,
            f_commercial_icon_cache.service_ref.transport_stream_id, f_commercial_icon_cache.service_ref.service_id));

        byte_data = RetrieveByteFromSection(private_data_bytes, &bits_processed);
        if (byte_data != (COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH-1))
        {
            EPGE_ERROR_DBG(("private descriptor data length[%d] is not of expected length[%d]",byte_data, (COMMERCIAL_ICON_LINKAGE_DESC_PRIVATE_DATA_LENGTH-1)));
            break;
        }

        EPGE_DBG(("Before parsing linkage desc, start_x:%d start_y:%d move_around_position:%d move_around_timer:%d",
            f_commercial_icon_cache.start_x, f_commercial_icon_cache.start_y, f_commercial_icon_cache.move_around_position,
            f_commercial_icon_cache.move_around_timer));

        short_data = RetrieveShortFromSection(private_data_bytes, &bits_processed);
        if ( short_data != f_commercial_icon_cache.start_x)
        {
            f_commercial_icon_cache.start_x = short_data;
            data_changed = TRUE;
        }

        short_data = RetrieveShortFromSection(private_data_bytes, &bits_processed);
        if ( short_data != f_commercial_icon_cache.start_y)
        {
            f_commercial_icon_cache.start_y = short_data;
            data_changed = TRUE;
        }

        byte_data = RetrieveByteFromSection(private_data_bytes, &bits_processed);
        if (byte_data != f_commercial_icon_cache.move_around_position)
        {
            f_commercial_icon_cache.move_around_position = byte_data;
            data_changed = TRUE;
        }

        byte_data = RetrieveByteFromSection(private_data_bytes, &bits_processed);
        if (byte_data != f_commercial_icon_cache.move_around_timer)
        {
            f_commercial_icon_cache.move_around_timer = byte_data;
            data_changed = TRUE;
        }

        EPGE_DBG(("After parsing linkage desc, start_x:%d start_y:%d move_around_position:%d move_around_timer:%d data_changed:%d",
            f_commercial_icon_cache.start_x, f_commercial_icon_cache.start_y, f_commercial_icon_cache.move_around_position,
            f_commercial_icon_cache.move_around_timer, data_changed));

        /* notify if there is an update */
        if (data_changed == TRUE)
        {
            ENGAPISystemNotifyCommercialIconInfo();
        }
    } while (0);

}

static void ProcessServiceLogoDBUpdateEvent(void)
{
    DBS_GET_LOGO_FILE_PATH_SERVICE_FILTER logo_service_ref;
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    ULONG delay = COMMERCIAL_ICON_NUMBER_OF_MILLISECONDS_PER_MINUTE;

    do
    {
        if ( f_commercial_icon_cache.service_ref.original_network_id == 0 ||
             f_commercial_icon_cache.service_ref.transport_stream_id == 0 ||
             f_commercial_icon_cache.service_ref.service_id == 0 )
        {
            EPGE_ERROR_DBG(("service ref is invalid, cant query the service logo db for icon file"));
            break;
        }

        if (f_commercial_icon_cache.timer_id != API_TIMER_ID_INVALID)
        {
            EPGE_ERROR_DBG(("periodic timer already active, skip service logo db flow"));
            break;
        }

        logo_service_ref.serv_ref.original_network_id = f_commercial_icon_cache.service_ref.original_network_id;
        logo_service_ref.serv_ref.transport_stream_id = f_commercial_icon_cache.service_ref.transport_stream_id;
        logo_service_ref.serv_ref.service_id = f_commercial_icon_cache.service_ref.service_id;
        memset_s(logo_service_ref.logo_file_path, sizeof(logo_service_ref.logo_file_path), '\0', sizeof(logo_service_ref.logo_file_path));

        return_status = DBS_API_GetLogoFilePathUsingServiceRef(&logo_service_ref);

        if(return_status != DP_API_STATUS_OK)
        {
            EPGE_ERROR_DBG(("Failed in DBS_API_GetLogoFileNameUsingServiceRef with status:%x", return_status));
            break;
        }

        if (strnlen_s((const char*)logo_service_ref.logo_file_path, (size_t)DBS_DB_SERVICE_LOGO_MAX_LEN) == 0)
        {
            EPGE_ERROR_DBG(("Failed as hidden service logo file path not found in service logo db for service N:%d T:%d S:%d)",
                logo_service_ref.serv_ref.original_network_id,
                logo_service_ref.serv_ref.transport_stream_id,
                logo_service_ref.serv_ref.service_id));
            break;
        }

        EPGE_DBG(("From service logo db, got icon file as:%s", logo_service_ref.logo_file_path));
        EPGE_DBG(("Before service logo update, icon file as:%s", f_commercial_icon_cache.icon_file));

        APIStrCpy(f_commercial_icon_cache.hidden_service_logo_file_path, logo_service_ref.logo_file_path);
        EPGE_DBG(("After service logo update, hidden_service_logo_file_path as:%s", f_commercial_icon_cache.hidden_service_logo_file_path));


        /* check for file existence, if not found - monitor in a periodic interval till the file is acquired */
        if (CheckForIconFileExistence((char*)f_commercial_icon_cache.hidden_service_logo_file_path) == FALSE)
        {
            /* start monitoring for file in a periodic interval, every 1 min*/
            if (OK != APISetTimerCallback(delay,
                                        (TAG)FALSE,
                                        TimerCBForLogoDBIconFile,
                                        &f_commercial_icon_cache.timer_id))
            {
                EPGE_ERROR_DBG(("Timer callback registration failed"));
                f_commercial_icon_cache.timer_id = API_TIMER_ID_INVALID;
            }

            break;
        }
        /* compare file contents src:"/mnt/flash/poster/commercial.png" with dest:"/mnt/flash/icon/commercial.png"] before writing into flash */
        if (HandleIconFileContent((char*)f_commercial_icon_cache.hidden_service_logo_file_path, (char*)f_commercial_icon_cache.icon_file) == FALSE)
        {
            EPGE_ERROR_DBG(("Failed in HandleIconFileContent"));
            break;
        }
        ENGAPISystemNotifyCommercialIconInfo();
    } while (0);

}

static void TimerCBForLogoDBIconFile(ULONG timer_id, TAG param)
{
    ULONG delay = COMMERCIAL_ICON_NUMBER_OF_MILLISECONDS_PER_MINUTE;
    BOOLEAN file_found = FALSE;
    f_commercial_icon_cache.timer_id = API_TIMER_ID_INVALID;

    do
    {
        /* Check for hidden service logo file existence, if not found, start the timer again with user_data as FALSE.
           if file is found, start timer for one more time with user_data as TRUE, to be sure on file data is acquired
           completely (by EVO_MDM, MDM_ENC_Handle_Section_Acquired()).
         */
        file_found = CheckForIconFileExistence((char*)f_commercial_icon_cache.hidden_service_logo_file_path);
        if (file_found == FALSE || (BOOLEAN)param == FALSE)
        {
            if (file_found == TRUE)
            {
                /* After file is found, wait for another 30 secs for file write to complete. */
                delay = delay/2;
            }
            EPGE_DBG(("file_found[%d] timer_param[%d]", file_found, (BOOLEAN)param));
            /* run timer for one more iteration after the file is found - to give enough time collect the file data properly.*/
            if (OK != APISetTimerCallback(delay,
                                        (TAG)file_found,
                                        TimerCBForLogoDBIconFile,
                                        &f_commercial_icon_cache.timer_id))
            {
                EPGE_ERROR_DBG(("Timer callback registration failed"));
            }
            break;
        }

        if (HandleIconFileContent((char*)f_commercial_icon_cache.hidden_service_logo_file_path, (char*)f_commercial_icon_cache.icon_file) == FALSE)
        {
            EPGE_ERROR_DBG(("Failed in HandleIconFileContent"));
            break;
        }
        ENGAPISystemNotifyCommercialIconInfo();

    } while (0);
}

static BOOLEAN CheckForIconFileExistence(char *file_name)
{
    struct stat file_stat = {0};
    FILE* icon_fp = NULL;
    BOOLEAN file_found = FALSE;

    do
    {
        if(file_name == NULL)
        {
            EPGE_ERROR_DBG(("Failed as NULL param"));
            break;
        }

        icon_fp = fopen((const char*)file_name, "r");
        if (icon_fp == NULL)
        {
            EPGE_ERROR_DBG(("fopen failed for %s (%s)", file_name, strerror(errno)));
            break;
        }

        if (fstat(fileno(icon_fp), &file_stat) == COMMERCIAL_ICON_SYSTEM_CALL_FAILURE)
        {
            EPGE_ERROR_DBG(("fstat failed for %s (%s)", file_name, strerror(errno)));
            break;
        }

        if (file_stat.st_size <= 0)
        {
            EPGE_ERROR_DBG(("file is empty %s (%s)", file_name, strerror(errno)));
            break;
        }
        EPGE_DBG(("found file[%s] success", file_name));
        file_found = TRUE;
    } while (0);

    if (icon_fp != NULL)
    {
        fclose(icon_fp);
        icon_fp = NULL;
    }

    return file_found;
}

/* compares file contents of src("/mnt/flash/poster/commercial.png") and dest
    ("/mnt/flash/icon/commercial.png"), if they differ then update the dest file content */
static BOOLEAN HandleIconFileContent(char *src_name, char *dest_name)
{
    FILE *src_fp = NULL, *dest_fp = NULL;
    unsigned char *src_buffer = NULL, *dest_buffer = NULL;
    struct stat src_file_stat = {0}, dest_file_stat = {0};
    size_t src_bytes_read = 0, dest_bytes_read = 0;
    int mem_diff = 0;
    BOOLEAN status = FALSE;

    do
    {
        if (src_name == NULL || dest_name == NULL)
        {
            EPGE_ERROR_DBG(("Failed as NULL param src_name[%x] dest_name[%x]", src_name, dest_name));
            break;
        }

        /* dest_file will not exist for very first time, that failure is ignored */
        dest_fp = fopen((const char*)dest_name, "rb");
        if (dest_fp != NULL)
        {
            if (fstat(fileno(dest_fp), &dest_file_stat) == COMMERCIAL_ICON_SYSTEM_CALL_FAILURE)
            {
                EPGE_ERROR_DBG(("fstat failed for %s (%s)", dest_name, strerror(errno)));
            }

            if (dest_file_stat.st_size > 0)
            {
                EPGE_DBG(("APIMalloc for dest_file_stat for size[%d]", dest_file_stat.st_size));
                dest_buffer = (unsigned char*) APIMalloc((size_t)dest_file_stat.st_size);
                if (dest_buffer != NULL)
                {
                    dest_bytes_read = fread(dest_buffer, sizeof(unsigned char), (size_t)dest_file_stat.st_size, dest_fp);
                }
            }
        }
        else
        {
            EPGE_DBG(("dest_file will not exist for very first time, that failure is ignored"));
        }

        src_fp = fopen((const char*)src_name, "rb");
        if (src_fp == NULL)
        {
            EPGE_ERROR_DBG(("fopen failed for %s (%s)", src_name, strerror(errno)));
            break;
        }

        if (fstat(fileno(src_fp), &src_file_stat) == COMMERCIAL_ICON_SYSTEM_CALL_FAILURE)
        {
            EPGE_ERROR_DBG(("fstat failed for %s (%s)", src_name, strerror(errno)));
            break;
        }

        if (src_file_stat.st_size > 0)
        {
            EPGE_DBG(("APIMalloc for src_file_stat for size[%d]", src_file_stat.st_size));
            src_buffer = (unsigned char*)APIMalloc((size_t)src_file_stat.st_size);
        }

        if (src_buffer == NULL)
        {
            EPGE_ERROR_DBG(("Failed in APIMalloc src_buffer:%x", src_buffer));
            break;
        }

        src_bytes_read = fread(src_buffer, sizeof(unsigned char), (size_t)src_file_stat.st_size, src_fp);

        EPGE_DBG(("dest_bytes_read[%d] src_bytes_read[%d]", dest_bytes_read, src_bytes_read));

        if ((dest_bytes_read != src_bytes_read) ||
            ((memcmp_s(src_buffer, src_bytes_read, dest_buffer, dest_bytes_read, &mem_diff) == EOK) &&
             (mem_diff != 0)))
        {
            EPGE_DBG(("File contents are different, write the latest icon file to persistence"));
            status = PersistIconFileContent(src_name, (char*)src_buffer, src_bytes_read);
            break;
        }
        status = TRUE;
        EPGE_DBG(("Both src[%s] and dest[%s] contents are same", src_name, dest_name));
    } while (0);

    if (src_fp != NULL)
    {
        fclose(src_fp);
        src_fp = NULL;
    }

    if (dest_fp != NULL)
    {
        fclose(dest_fp);
        dest_fp = NULL;
    }

    if (src_buffer != NULL)
    {
        APIFree(src_buffer);
        src_buffer = NULL;
    }

    if (dest_buffer != NULL)
    {
        APIFree(dest_buffer);
        dest_buffer = NULL;
    }

    return status;
}

static BOOLEAN PersistIconFileContent(char *src_file_name, char *src_buffer, size_t src_length)
{
    FILE* icon_fp = NULL;
    size_t  bytes = 0;
    char* file_ext = NULL;
    BOOLEAN write_status = FALSE;
    do
    {
        if (src_file_name == NULL || src_buffer == NULL || src_length == 0 )
        {
            EPGE_ERROR_DBG(("Failed as invalid param, src_file_name:%x buffer:%x length:%d ", src_file_name, src_buffer, src_length));
            break;
        }

        if (COMMERCIAL_ICON_SYSTEM_CALL_FAILURE == mkdir((const char*)f_commercial_icon_cfg.icon_file_path, COMMERCIAL_ICON_DIRECTORY_PERMISSIONS) &&  errno != EEXIST)
        {
            EPGE_ERROR_DBG(("mkdir FAILED for %s (%s)", f_commercial_icon_cfg.icon_file_path, strerror(errno)));
            break;
        }

        icon_fp = fopen((const char*)f_commercial_icon_cfg.icon_file_path, "r");
        if (icon_fp == NULL)
        {
            EPGE_ERROR_DBG(("open failed for %s (%s)", f_commercial_icon_cfg.icon_file_path, strerror(errno)));
            break;
        }

        if (COMMERCIAL_ICON_SYSTEM_CALL_FAILURE == fchmod(fileno(icon_fp), COMMERCIAL_ICON_CHMOD_PERMISSIONS))
        {
            EPGE_ERROR_DBG(("chmod failed for %s (%s)", f_commercial_icon_cfg.icon_file_path, strerror(errno)));
            break;
        }

        if (icon_fp)
        {
            fclose(icon_fp);
            icon_fp = NULL;
        }

        file_ext = strrchr((const char*)src_file_name, '.');
        if (file_ext == NULL)
        {
            EPGE_ERROR_DBG(("Got file extension as NULL for url:%s", f_commercial_icon_cache.icon_file_url));
            break;
        }
        EPGE_DBG(("extension for file %s is %s", src_file_name, file_ext));
        memset_s(f_commercial_icon_cache.icon_file, (rsize_t)ENG_COMMERCIAL_ICON_MAX_URL_LEN,
            '\0', (rsize_t) ENG_COMMERCIAL_ICON_MAX_URL_LEN);

        snprintf((char*)f_commercial_icon_cache.icon_file, (size_t )ENG_COMMERCIAL_ICON_MAX_URL_LEN, "%s/%s%s",
                f_commercial_icon_cfg.icon_file_path, f_commercial_icon_cfg.icon_file_name, file_ext);

        icon_fp = fopen((const char*)f_commercial_icon_cache.icon_file, "wb");
        if (icon_fp == NULL)
        {
            EPGE_ERROR_DBG(("fopen failed for icon file with error:(%s)", strerror(errno)));
            break;
        }

        if (COMMERCIAL_ICON_SYSTEM_CALL_FAILURE == fchmod(fileno(icon_fp), COMMERCIAL_ICON_CHMOD_PERMISSIONS))
        {
            EPGE_ERROR_DBG(("chmod failed for icon file with error:(%s)", strerror(errno)));
            break;
        }

        bytes = fwrite(src_buffer, sizeof(unsigned char), (size_t)src_length, icon_fp);
        if (bytes != src_length)
        {
            EPGE_ERROR_DBG(("fwrite failed for icon file with error:(%s)", strerror(errno)));
            break;
        }
        write_status = TRUE;
        EPGE_DBG(("Icon file write success"));
    } while (0);

    if (icon_fp)
    {
        fclose(icon_fp);
        icon_fp = NULL;
    }
    return write_status;
}

#endif /* FEATURE_OPEN_APP_SUPPORT */

