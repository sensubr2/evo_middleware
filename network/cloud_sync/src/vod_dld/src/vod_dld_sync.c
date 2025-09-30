/*****************************************************************************
*  Copyright (c) 2019       : Synamedia
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Cloud sync
*  Task/Module Name    : vod dld sync
*  File Name           : vod_dld_sync.c
*  Author                : Amit
*  Originated          : 29th July 2019
*
*  Description         : This file provides the functionality to sync the vod dld events with cloud.
*
*
******************************************************************************/

/* Threadpool Includes */
#include <stdint.h>
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "diag_log.h"
#include "apippm.h"
#include "memman_api.h"
#include "dp_db_planner.h"
#include "cloudsync.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
#include "nwm.h"
#include "cloud_sync.h"
#include "safe_lib.h"
#include "dp_api.h"
#include "vod_dld_sync.h"
#include "vwsc_common.h"

#define VOD_DLD_SYNC_THREAD_NAME  ("VOD_SYNC_THREAD")
#define MAX_VOD_DLD_SYNC_SESSIONS (1)
#define MAX_DOWNLOAD_ID_LEN (64)
#define MAX_VOD_DLD_SYNC_URL_LENGTH (256)
#define CTAP_VOD_DLD_SYNC_ENDPOINT "ctap/r1.3.0/devices/me/downloads/sync"
#define MAX_CONTENT_LEN_STRING_SIZE (128)
#define MAX_HTTP_HEADERS (10)
#define MAX_SQL_QUERY_SIZE (256)

#define VOD_DLD_SYNC_FEATURE_CONFIG "VOD_DLD_SYNC_FEATURE_CONFIG"
#define VOD_DLD_SYNC_SUPPORTED      "SUPPORT_VOD_DLD_SYNC_FROM_CLOUD"

typedef enum _vod_dld_sync_event_type_
{
    VOD_DLD_SYNC_EVENT_TYPE_START,
    VOD_DLD_SYNC_EVENT_TYPE_CONN_STATUS_CHANGE,
    VOD_DLD_SYNC_EVENT_TYPE_PVR_MODE_CHANGE,
    VOD_DLD_SYNC_EVENT_TYPE_HTTP_REQ_COMPLETE,
    VOD_DLD_SYNC_TYPE_MAX
} VOD_DLD_SYNC_EVENT_TYPE;

typedef struct _vod_dld_sync_http_req_complete_notif
{
    void* user_data;
    HTTP_API_ASYNC_Event_t download_status;
    HTTP_API_Handle_t *http_session_handle;
    STATUS status;
} VOD_DLD_SYNC_HTTP_REQ_COMPLETE_NOTIF;

typedef struct _vod_dld_sync_properties_
{
    uint8_t download_id[MAX_DOWNLOAD_ID_LEN];
} VOD_DLD_SYNC_PROPERTIES;

typedef struct _vod_dld_sync_req_payload_
{
    char *json_payload;
    uint32_t payload_len;
    uint32_t num_of_properties;
    VOD_DLD_SYNC_PROPERTIES *sync_properties;
} VOD_DLD_SYNC_REQ_PAYLOAD;

typedef struct _vod_dld_sync_event_payload_
{
    VOD_DLD_SYNC_EVENT_TYPE event_type;
    union
    {
        VWS_NWM_CONN_STATUS conn_status;
        DVR_SYSTEM_MODE dvr_mode;
        VOD_DLD_SYNC_HTTP_REQ_COMPLETE_NOTIF http_notif_payload;
    } sync_event_payload;
} VOD_DLD_SYNC_EVENT_PAYLOAD;

typedef struct _vod_dld_sync_session_
{
    bool is_sess_allocated;
    VOD_DLD_SYNC_SESS_TYPE sync_sess_type;
    VOD_DLD_SYNC_REQ_PAYLOAD req_payload;
    CLOUD_SYNC_SESSION *cloud_sync_session;
} VOD_DLD_SYNC_SESSION;

static VOD_DLD_SYNC_SESSION f_vod_dld_sync_sess[MAX_VOD_DLD_SYNC_SESSIONS];
static VWS_NWM_CONN_STATUS f_connectivity_status = VWS_NWM_CONN_STATUS_NONE;
static DVR_SYSTEM_MODE f_pvr_mode = DVR_SYSTEM_MODE_NONE;
static SYSTEMITC_API_QUEUE f_vod_dld_sync_queue_handle = {0};

static void HandleSyncDeleteTableEnteriesSession(VOD_DLD_SYNC_SESSION *sync_session);
static void HandleDiskFormatSession(VOD_DLD_SYNC_SESSION *sync_session);
static void HandleDiskChangeSession(VOD_DLD_SYNC_SESSION *sync_session);
static void HandleSyncSession(VOD_DLD_SYNC_SESSION *sync_session);
static VOD_DLD_SYNC_SESSION *GetFreeSyncSession(void);
static VOD_DLD_SYNC_SESS_TYPE GetSyncSessionType(void);
static void HandleVodDldSyncEvent(VOD_DLD_SYNC_EVENT_PAYLOAD *payload);
static void HandleConnStatusChange(void);
static void HandlePvrModeChange(void);
static void HandleConnStatusPvrModeChangeNotif(void *notif);
static char* CreateSyncReqJsonPayload(VOD_DLD_SYNC_PROPERTIES *sync_properties, uint32_t count);
static SYSTEM_STATUS SendHttpRequest(VOD_DLD_SYNC_SESSION *sync_session);
static size_t VodDldSyncHttpWriteCallback(const char *buffer, size_t size, size_t nitems, void *outstream);
static void VodDldSyncHttpAsyncNotificationCallback(HTTP_API_Handle_t *sessionHandle,
                                    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData);
static size_t VodDldSyncHttpHeaderCallback(const char *buffer, size_t size, size_t nitems, void *outstream);
static void RemoveItemFromDeleteTable(uint8_t * download_id);
static void FreeSyncSessionResources(VOD_DLD_SYNC_SESSION *sync_session);
static size_t HttpDataReadCallback(char *buffer, size_t size, size_t n_items, void *in_stream);
static HTTP_API_Slist_t *CreateHttpHeaderList(VOD_DLD_SYNC_SESSION *sync_session, HTTP_REQUEST_METHOD http_method, HTTP_OPTION_VALUES *headers, uint8_t *header_options_len);
static void HandleHttpDownloadCompleteEvent(VOD_DLD_SYNC_HTTP_REQ_COMPLETE_NOTIF *payload);
static void *VodDldTask(void *args);
static BOOLEAN IsVodDldSyncSupported(void);

/******************************************************************************
*  Function Name : VOD_DLD_SYNC_Init
******************************************************************************/
SYSTEM_STATUS VOD_DLD_SYNC_Init(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    CLOUD_SYNC_CONN_STATUS_CB notif;
    SYSTEMUTIL_THR_Thread_t vod_dld_sync_thread = SYSTEMUTIL_THR_INITIALIZER;

    DIAG_DECLARE_FUNCTION("VOD_DLD_SYNC_Init");

    notif.notif_cb = HandleConnStatusPvrModeChangeNotif;
    notif.notif_type = CLOUD_SYNC_NOTIF_TYPE_CONN_STATUS | CLOUD_SYNC_NOTIF_TYPE_DVR_MODE;

    if (!IsVodDldSyncSupported())
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id,("VOD Download sync not supported"));
        status = SYSTEM_STATUS_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&vod_dld_sync_thread,
                                                                  CLOUD_SYNC_CONFIG_FILE,
                                                                  VOD_DLD_SYNC_THREAD_NAME)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("initialization of sync thread params from config file has failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMITC_API_CreateEventQueue(&f_vod_dld_sync_queue_handle)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("thread event queue creation failure"));
    }
    else if (!SYSTEM_STATUS_IS_OK(status = SYSTEMUTIL_THR_Create(&vod_dld_sync_thread,
                                               VOD_DLD_SYNC_THREAD_NAME,
                                               VodDldTask,
                                               NULL,
                                               NULL)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id,("vod dld sync thread creation failed"));
    }
    /* register connectivity and pvr mode change callback with cloud sync module */
    else if (SYSTEM_STATUS_OK != (status = CLOUD_SYNC_RegisterNotifCallback(CLOUD_SYNC_NOTIF_CLIENT_VOD_DLD, &notif)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Cloud Sync conn and pvr mode change registration has failed \n"));
    }
    else
    {
        status = SYSTEM_STATUS_OK;
    }

    return (status);
}

/******************************************************************************
*  Function Name : VOD_DLD_SYNC_IsSessionActive
******************************************************************************/
bool VOD_DLD_SYNC_IsSessionActive(VOD_DLD_SYNC_SESS_TYPE session_type)
{
    bool session_status = FALSE;
    uint8_t idx = 0;

    DIAG_DECLARE_FUNCTION("VOD_DLD_SYNC_IsSessionActive");

    for (; idx < MAX_VOD_DLD_SYNC_SESSIONS; idx++)
    {
        if ((f_vod_dld_sync_sess[idx].is_sess_allocated == TRUE) &&
             (session_type == f_vod_dld_sync_sess[idx].sync_sess_type))
        {
            session_status = TRUE;
            break;
        }
    }

    return (session_status);
}

static BOOLEAN IsVodDldSyncSupported(void)
{
    SYSTEM_STATUS       status = SYSTEM_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    bool                is_sync_enabled = true;

    DIAG_DECLARE_FUNCTION("IsVodDldSyncSupported");

    do
    {
        if (SYSTEMCONFIG_OpenFile((char *) CLOUD_SYNC_CONFIG_FILE, &config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Failed to open cloud_sync.cfg file"));
            status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetBooleanValue(config_handle,
                    VOD_DLD_SYNC_FEATURE_CONFIG, VOD_DLD_SYNC_SUPPORTED, &is_sync_enabled)))
        {
            /* Supporting vod download sync functionality by default  */
            is_sync_enabled = true;
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Failed to read "VOD_DLD_SYNC_SUPPORTED" config"));
            status = SYSTEM_STATUS_OK;
            break;
        }
        status = SYSTEM_STATUS_OK;
    } while(false);

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("is_sync_enabled: %d", is_sync_enabled));
    return is_sync_enabled;
}

/******************************************************************************
*  Function Name : HandleConnStatusPvrModeChangeNotif
******************************************************************************/
static void HandleConnStatusPvrModeChangeNotif(void *notif_payload)
{
    VOD_DLD_SYNC_EVENT_PAYLOAD event_payload = {0};
    CLOUD_SYNC_EVENT_CHANGE_NOTIF *notif = (CLOUD_SYNC_EVENT_CHANGE_NOTIF *)notif_payload;

    DIAG_DECLARE_FUNCTION("HandleConnStatusPvrModeChangeNotif");

    if (notif_payload == NULL)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Notification payload is NULL...!! \n"));
        return;
    }
    else if (notif->notif_type == CLOUD_SYNC_NOTIF_TYPE_CONN_STATUS)
    {
        f_connectivity_status = notif->notif_payload.conn_status;
        event_payload.event_type = VOD_DLD_SYNC_EVENT_TYPE_CONN_STATUS_CHANGE;
        event_payload.sync_event_payload.conn_status = notif->notif_payload.conn_status;
    }
    else if (notif->notif_type == CLOUD_SYNC_NOTIF_TYPE_DVR_MODE)
    {
        f_pvr_mode = notif->notif_payload.pvr_mode;
        event_payload.event_type = VOD_DLD_SYNC_EVENT_TYPE_PVR_MODE_CHANGE;
        event_payload.sync_event_payload.dvr_mode = notif->notif_payload.pvr_mode;
    }
    else
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HandleConnStatusPvrModeChangeNotif called with invalid notif type (%d) \n", notif->notif_type));
        return;
    }

    /* Send event to vod download sync task */
    SYSTEMITC_API_PostEvent(&f_vod_dld_sync_queue_handle,
                                            event_payload.event_type , /* Event Type*/
                                            &event_payload, /* Payload */
                                            sizeof(VOD_DLD_SYNC_EVENT_PAYLOAD));
}

/******************************************************************************
*  Function Name : HandleVodDldSyncEvent
******************************************************************************/
static void HandleVodDldSyncEvent(VOD_DLD_SYNC_EVENT_PAYLOAD *payload)
{
    if (payload == NULL)
    {
        return;
    }

    switch (payload->event_type)
    {
        case VOD_DLD_SYNC_EVENT_TYPE_CONN_STATUS_CHANGE:
            HandleConnStatusChange();
        break;

        case VOD_DLD_SYNC_EVENT_TYPE_PVR_MODE_CHANGE:
            HandlePvrModeChange();
        break;

        default:
        break;
    }
}


/******************************************************************************
*  Function Name : HandleConnStatusChange
******************************************************************************/
static void HandleConnStatusChange(void)
{
    VOD_DLD_SYNC_SESSION *sync_session = NULL;
    VOD_DLD_SYNC_SESS_TYPE sync_sess_type = GetSyncSessionType();

    DIAG_DECLARE_FUNCTION("HandleConnStatusChange");

    /* Handle sync use-case */
    if ((sync_sess_type  <= VOD_DLD_SYNC_SESS_TYPE_START) ||
         ((sync_sess_type >= VOD_DLD_SYNC_SESS_TYPE_MAX)))
    {
        /* Session type should always be  greater than VOD_DLD_SYNC_SESS_TYPE_START and less than
            VOD_DLD_SYNC_SESS_TYPE_MAX */
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Invalid session type...!!\n"));
    }
    else if (NULL == (sync_session = GetFreeSyncSession()))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("GetFreeSyncSession failed...!!\n"));
    }
    else
    {
        CLOUD_SYNC_CreateSession(&sync_session->cloud_sync_session);
        if (sync_session->cloud_sync_session == NULL)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("CLOUD_SYNC_CreateSession failed...!!\n"));
            FreeSyncSessionResources(sync_session);
            sync_session = NULL;
        }
        else
        {
            sync_session->sync_sess_type = sync_sess_type;
            HandleSyncSession(sync_session);
        }
    }
}

/******************************************************************************
*  Function Name : HandlePvrModeChange
******************************************************************************/
static void HandlePvrModeChange(void)
{
    VOD_DLD_SYNC_SESSION *sync_session = NULL;
    VOD_DLD_SYNC_SESS_TYPE sync_sess_type = GetSyncSessionType();

    DIAG_DECLARE_FUNCTION("HandlePvrModeChange");

    /* Handle sync use-case */
    if ((sync_sess_type  <= VOD_DLD_SYNC_SESS_TYPE_START) ||
         ((sync_sess_type >= VOD_DLD_SYNC_SESS_TYPE_MAX)))
    {
        /* Session type should always be  greater than VOD_DLD_SYNC_SESS_TYPE_START and less than
            VOD_DLD_SYNC_SESS_TYPE_MAX */
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Invalid session type...!!\n"));
    }
    else if (NULL == (sync_session = GetFreeSyncSession()))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("GetFreeSyncSession failed...!!\n"));
    }
    else
    {
        CLOUD_SYNC_CreateSession(&sync_session->cloud_sync_session);
        if (sync_session->cloud_sync_session == NULL)
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("CLOUD_SYNC_CreateSession failed...!!\n"));
        }
        else
        {
            sync_session->sync_sess_type = sync_sess_type;
            HandleSyncSession(sync_session);
        }
    }
}

/******************************************************************************
*  Function Name : HandleSyncSession
******************************************************************************/
static void HandleSyncSession(VOD_DLD_SYNC_SESSION *sync_session)
{
    if (sync_session == NULL)
    {
        return;
    }

    switch (sync_session->sync_sess_type)
    {
        case VOD_DLD_SYNC_SESS_TYPE_SYNC_DELETE_TABLE_ENTERIES_TO_CLOUD:
            HandleSyncDeleteTableEnteriesSession(sync_session);
        break;

        case VOD_DLD_SYNC_SESS_TYPE_DISK_FORMAT:
            HandleDiskFormatSession(sync_session);
        break;

        case VOD_DLD_SYNC_SESS_TYPE_DISK_CHANGE:
            HandleDiskChangeSession(sync_session);
        break;

        default:
        break;
    }
}

/******************************************************************************
*  Function Name : HttpDataReadCallback
******************************************************************************/
static size_t HttpDataReadCallback(char *buffer, size_t size, size_t n_items, void *in_stream)
{
    VOD_DLD_SYNC_REQ_PAYLOAD *json_req_payload = (VOD_DLD_SYNC_REQ_PAYLOAD *)in_stream;
    size_t len = 0;

    if ((json_req_payload != NULL) && (json_req_payload->payload_len > 0U))
    {
        len = (json_req_payload->payload_len > (size*n_items)) ? (size*n_items) : json_req_payload->payload_len;

        memcpy_s((void *)buffer, (size*n_items), (const void *)json_req_payload->json_payload, len);

        json_req_payload->payload_len -= len;

        json_req_payload->json_payload += len;
    }

    return (len);
}

/******************************************************************************
*  Function Name : CreateHttpHeaderList
******************************************************************************/
static HTTP_API_Slist_t *CreateHttpHeaderList(VOD_DLD_SYNC_SESSION *sync_session, HTTP_REQUEST_METHOD http_method, HTTP_OPTION_VALUES *headers, uint8_t *header_options_len)
{
    HTTP_API_Slist_t *header_list = NULL;
    uint8_t content_len_str[MAX_CONTENT_LEN_STRING_SIZE] = {'\0'};

    DIAG_DECLARE_FUNCTION("CreateHttpHeaderList");

    if ((sync_session == NULL) || (header_options_len == NULL) || (headers == NULL))
    {
        return (header_list);
    }

   *header_options_len = 0U;

    switch (http_method)
    {
         case HTTP_REQUEST_METHOD_PUT:
         {
            sprintf((char*)content_len_str, "Content-Length: %d" , sync_session->req_payload.payload_len);

            if ((header_list = HTTP_API_SlistAppend(header_list, "Content-Type:application/json")) == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HTTP_API_SlistAppend : Content-Type to header failed"));
            }
            else if ((header_list = HTTP_API_SlistAppend(header_list, "Accept:application/json")) == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HTTP_API_SlistAppend : Accept: application/json to header failed"));
            }
            else if ((header_list = HTTP_API_SlistAppend(header_list, "Expect:")) == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HTTP_API_SlistAppend : Expect: header failed"));
            }
            else if ((header_list = HTTP_API_SlistAppend(header_list, (char*)content_len_str)) == NULL)
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("HTTP_API_SlistAppend : Content-Length: header failed"));
            }
            else
            {
                 headers[*header_options_len++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_HTTPHEADER, (void*)header_list};
                 headers[*header_options_len++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_READDATA, (void*)&sync_session->req_payload};
                 headers[*header_options_len++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_INFILESIZE, (void*)(sync_session->req_payload.payload_len)};
                 headers[*header_options_len++] = (HTTP_OPTION_VALUES){HTTP_API_OPT_READFUNCTION, (void*)HttpDataReadCallback};
            }
         }
         break;
         default:
         break;
    }

    return (header_list);
}

/******************************************************************************
*  Function Name : RemoveItemFromDeleteTable
******************************************************************************/
static void RemoveItemFromDeleteTable(uint8_t * download_id)
{
    DBP_CONTENT_REQUEST req = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_PROPERTY dbp_content_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    DIAG_DECLARE_FUNCTION("RemoveItemFromDeleteTable");

    if (download_id == NULL)
    {
        return;
    }

    req.db_type = PVRDB_DB_TYPE_DELETED;
    req.source = CATALOG_SOURCE_PLANNER;
    req.filter_content.content_property = &dbp_content_property[0];

    DBP_UPDATE_CHAR_CONTENT_PROP(req.filter_content.content_property, EMD_DELETED_PROP_DOWNLOAD_ID,
                                 download_id, (ULONG)strnlen_s((const char *)download_id, MAX_DOWNLOAD_ID_LEN),
                                 req.filter_content.num_of_properties);

    if (!SYSTEM_STATUS_IS_OK(DBP_DeleteContentEx(&req)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("DBP_DeleteContentEx failed"));
    }

    return;
}

/******************************************************************************
*  Function Name : VodDldSyncHttpWriteCallback
******************************************************************************/
static size_t VodDldSyncHttpWriteCallback(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    size_t number_of_bytes = 0;

    number_of_bytes = size * nitems;

    return (number_of_bytes);
}

/******************************************************************************
*  Function Name : VodDldSyncHttpAsyncNotificationCallback
******************************************************************************/
static void VodDldSyncHttpAsyncNotificationCallback(HTTP_API_Handle_t *sessionHandle,
                                    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData)
{
    VOD_DLD_SYNC_EVENT_PAYLOAD event_payload = {0};

    DIAG_DECLARE_FUNCTION("VodDldSyncHttpAsyncNotificationCallback");

    event_payload.event_type = VOD_DLD_SYNC_EVENT_TYPE_HTTP_REQ_COMPLETE;
    event_payload.sync_event_payload.http_notif_payload.user_data = userData;
    event_payload.sync_event_payload.http_notif_payload.download_status = event;
    event_payload.sync_event_payload.http_notif_payload.status  = status;
    event_payload.sync_event_payload.http_notif_payload.http_session_handle = sessionHandle;

    SYSTEMITC_API_PostEvent(&f_vod_dld_sync_queue_handle,
                                        event_payload.event_type , /* Event Type*/
                                        &event_payload, /* Payload */
                                        sizeof(VOD_DLD_SYNC_EVENT_PAYLOAD));
    return;
}

/******************************************************************************
*  Function Name : HandleHttpDownloadCompleteEvent
******************************************************************************/
static void HandleHttpDownloadCompleteEvent(VOD_DLD_SYNC_HTTP_REQ_COMPLETE_NOTIF *payload)
{
    uint8_t indx = 0;
    ULONG http_response_code = 0;
    VOD_DLD_SYNC_HTTP_REQ_COMPLETE_NOTIF *http_notif_payload = payload;
    VOD_DLD_SYNC_SESSION *sync_session;

    if (payload == NULL)
    {
        return;
    }

    sync_session = (VOD_DLD_SYNC_SESSION *)payload->user_data;

    if ((HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == http_notif_payload->download_status) &&
         (HTTP_API_E_OK == HTTP_API_GetInfo(http_notif_payload->http_session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_response_code)) &&
         (http_response_code == HTTP_STATUS_CODE_200))
    {
        /* delete all the enteries from the deleted table */
        for (; indx < sync_session->req_payload.num_of_properties; indx++)
        {
            RemoveItemFromDeleteTable(&sync_session->req_payload.sync_properties[indx].download_id[0]);
        }
    }

    /* Free the resources */
    (void)CLOUD_SYNC_FreeSession(sync_session->cloud_sync_session);
    sync_session->cloud_sync_session = NULL;

    /* free sync session */
    FreeSyncSessionResources(sync_session);
    sync_session = NULL;

    CLOUD_SYNC_Free(http_notif_payload);
    http_notif_payload = NULL;
}


/******************************************************************************
*  Function Name : VodDldSyncHttpHeaderCallback
******************************************************************************/
static size_t VodDldSyncHttpHeaderCallback(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    size_t number_of_bytes = 0;

    number_of_bytes = size * nitems;

    return (number_of_bytes);
}

/******************************************************************************
*  Function Name : SendHttpRequest
******************************************************************************/
static SYSTEM_STATUS SendHttpRequest(VOD_DLD_SYNC_SESSION *sync_session)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    HTTP_API_Slist_t *header_list = NULL;
    HTTP_OPTION_VALUES headers[MAX_HTTP_HEADERS] = {{0}};
    uint8_t nb_headers = 0U;

    DIAG_DECLARE_FUNCTION("SendHttpRequest");

    if (sync_session == NULL)
    {
        return (status);
    }

    switch(sync_session->sync_sess_type)
    {
        case VOD_DLD_SYNC_SESS_TYPE_SYNC_DELETE_TABLE_ENTERIES_TO_CLOUD:
        {
            if (NULL == (header_list = CreateHttpHeaderList(sync_session, HTTP_REQUEST_METHOD_PUT, &headers[0], &nb_headers)))
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("CreateHttpHeaderList failed"));
            }
            else
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("CreateHttpHeaderList passed"));
                sync_session->cloud_sync_session->http_req_payload.req_method = HTTP_REQUEST_METHOD_PUT;
                status = SYSTEM_STATUS_OK;
            }
        }
        break;
        default:
        break;
    }

    /* Send http request */
    if (status == SYSTEM_STATUS_OK)
    {
        snprintf((char*)sync_session->cloud_sync_session->http_req_payload.url, MAX_VOD_DLD_SYNC_URL_LENGTH, "http://127.0.0.1:%u/%s", VWSC_GET_HTTPSERVER_PORTNUM(), CTAP_VOD_DLD_SYNC_ENDPOINT);
        sync_session->cloud_sync_session->http_req_payload.user_data = (ULONG)sync_session;
        sync_session->cloud_sync_session->http_req_payload.req_header_options = &headers[0];
        sync_session->cloud_sync_session->http_req_payload.req_header_options_len = nb_headers;
        sync_session->cloud_sync_session->http_req_payload.pHdrCallback = VodDldSyncHttpHeaderCallback;
        sync_session->cloud_sync_session->http_req_payload.pWriteCallback = VodDldSyncHttpWriteCallback;
        sync_session->cloud_sync_session->http_req_payload.pReqCompCallback = VodDldSyncHttpAsyncNotificationCallback;

        if ((CloudSyncGetPvrMode() == DVR_SYSTEM_MODE_PVR) &&
            (SYSTEM_STATUS_OK != (status = CLOUD_SYNC_SendRequest(sync_session->cloud_sync_session))))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("CLOUD_SYNC_SendRequest() failed"));
        }
        else
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("CLOUD_SYNC_SendRequest() passed"));
        }
    }

    return (status);
}

/******************************************************************************
*  Function Name : HandleSyncDeleteTableEnteriesSession
******************************************************************************/
static void HandleSyncDeleteTableEnteriesSession(VOD_DLD_SYNC_SESSION *sync_session)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    DBP_CONTENT_RES_PROP_VALUE  *p_ppvr_result_prop = NULL;
    DBP_CONTENT_PROPERTY ppvr_property[1]   = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_REQUEST request             = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  result              = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_REQUEST_RESULT req_res      = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    ULONG prop_id_list[]                    = {EMD_PLANNER_PROP_DOWNLOAD_ID};
    uint32_t query_length = 0;
    uint8_t where[MAX_SQL_QUERY_SIZE]    = {0};
    uint32_t indx = 0;
    VOD_DLD_SYNC_PROPERTIES *sync_properties = NULL;

    DIAG_DECLARE_FUNCTION("HandleSyncDeleteTableEnteriesSession");

     if (sync_session == NULL)
     {
         return;
     }

    /* loop through all the delete table enteries and sync the same with cloud */

    /* update db type to deleted */
    request.db_type = PVRDB_DB_TYPE_DELETED;

    req_res.request = &request;
    request.content_req_prop.num_props = sizeof(prop_id_list)/sizeof(ULONG);
    request.content_req_prop.prop_id_list = &prop_id_list[0];
    request.num_of_req_results = 1;

    request.filter_content.content_property = &ppvr_property[0];
    request.filter_content.num_of_properties = 0;
    request.filter_str = NULL;

    /* response properties */
    req_res.result = &result;

    /* Start : Form query */
    query_length += sprintf((char *)(where + query_length), " %s " SQL_NOT_NULL,
                DP_DB_GetPropertyName(PVRDB_DB_TYPE_DELETED, EMD_DELETED_PROP_DOWNLOAD_ID));

    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("where clause (%s)\n", where));

    request.filter_str = &where[0];

    if (DP_API_STATUS_NOT_OK == (sstatus = DBP_GetContentCountEx(&req_res)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("DBP_GetContentCountEx failed...!!\n"));
    }
    else if (result.total_available_results == 0)
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("result.total_available_results returns zero...!!\n"));
    }
    else if (NULL == (p_ppvr_result_prop = (DBP_CONTENT_RES_PROP_VALUE *) CLOUD_SYNC_Malloc(sizeof(DBP_CONTENT_RES_PROP_VALUE) * result.total_available_results * request.content_req_prop.num_props)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("Memory allocation for DBP_CONTENT_RES_PROP_VALUE failed ...!!\n"));
    }
    else if (NULL == (sync_properties = (VOD_DLD_SYNC_PROPERTIES*) CLOUD_SYNC_Malloc(sizeof(VOD_DLD_SYNC_PROPERTIES) * result.total_available_results)))
    {
        DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("result.total_available_results returns zero...!!\n"));
    }
    else
    {
        sync_session->req_payload.sync_properties = sync_properties;
        sync_session->req_payload.num_of_properties = result.total_available_results;

        for (indx = 0; indx < result.total_available_results; indx++)
        {
            p_ppvr_result_prop[indx].char_value.char_value = &sync_properties[indx].download_id[0];
            p_ppvr_result_prop[indx].char_value.length = MAX_DOWNLOAD_ID_LEN;
        }

        result.content_res_props = &p_ppvr_result_prop[0];

        if (DP_API_STATUS_NOT_OK == (sstatus = DBP_GetContent(&request, &result)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("DBP_GetContent failed...!!\n"));
        }
        else
        {
            DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("DBP_GetContent Passed...!!\n"));

            for (indx = 0; indx < result.total_available_results; indx++)
            {
                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("downlaodId (%s) @ idx (%d)\n", sync_properties[indx].download_id, indx));
            }

            /* Create json request and send to download aggregator micro service */
            if (NULL == (sync_session->req_payload.json_payload = CreateSyncReqJsonPayload(sync_properties, result.total_available_results)))
            {
                DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("CreateSyncReqJsonPayload failed...!!\n"));
            }
            else
            {
                sync_session->req_payload.payload_len = (uint32_t)strlen((const char *)sync_session->req_payload.json_payload);
                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("JSON req paylaod [%s]\n", sync_session->req_payload.json_payload));

                /* Send sync request */
                status = SendHttpRequest(sync_session);

                DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Http request status [%d]\n", status));
            }
        }
    }

    if (status != SYSTEM_STATUS_OK)
    {
        /* Free the resources */
        (void)CLOUD_SYNC_FreeSession(sync_session->cloud_sync_session);
        sync_session->cloud_sync_session = NULL;
        /* Free vod sync session */
        FreeSyncSessionResources(sync_session);
        sync_session = NULL;
    }

    if (p_ppvr_result_prop != NULL)
    {
        CLOUD_SYNC_Free(p_ppvr_result_prop);
        p_ppvr_result_prop = NULL;
    }
}

/*****************************************************************************
*  Function Name : CreateSyncReqJsonPayload

SYNC JSON Payload
=============
{
"downloads": [{
      "downloadId": "5c9b4e4c4a5d5a0c026fb7e6",
      "status": "deleted",
   }, {
      "downloadId": "5c2b1e5e5a18cb0063572483",
      "status": "deleted"
   }]
}
******************************************************************************/
static char* CreateSyncReqJsonPayload(VOD_DLD_SYNC_PROPERTIES *sync_properties, uint32_t count)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    char *json_payload = NULL;
    SYSTEMUTIL_JSON_Item sync_req_payload = NULL;
    SYSTEMUTIL_JSON_Item obj_item = NULL;
    SYSTEMUTIL_JSON_Item string_item = NULL;
    SYSTEMUTIL_JSON_Item array_item = NULL;
    SYSTEMUTIL_CTX_Context cloud_sync_context = NULL;
    uint32_t indx = 0;

    DIAG_DECLARE_FUNCTION("CreateSyncReqJsonPayload");

   if ((sync_properties == NULL) || (count == 0U))
   {
       return json_payload;
   }

    do
    {
        if (NULL == (cloud_sync_context = CLOUD_SYNC_GetContext()))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("CLOUD_SYNC_GetContext failed...!!\n"));
        }
        else if (NULL == (sync_req_payload = SYSTEMUTIL_JSON_Item_CreateObject(cloud_sync_context)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMUTIL_JSON_Item_CreateObject failed...!!\n"));
        }
        else if (NULL == (array_item = SYSTEMUTIL_JSON_Item_CreateArray(cloud_sync_context)))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMUTIL_JSON_Item_CreateArray failed...!!\n"));
        }
        else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_JSON_Object_AddItem(sync_req_payload, "downloads", array_item))
        {
            DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMUTIL_JSON_Object_AddItem failed (downloads).....!!\n"));
        }
        else
        {
            for (indx = 0; indx < count; indx++)
            {
                /* Create json object and add to the array */
                if (NULL == (obj_item = SYSTEMUTIL_JSON_Item_CreateObject(cloud_sync_context)))
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMUTIL_JSON_Item_CreateObject failed ....!!\n"));
                    break;
                }
                else if (NULL == (string_item = SYSTEMUTIL_JSON_Item_CreateString((const char*)&sync_properties[indx].download_id, cloud_sync_context)))
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMUTIL_JSON_Item_CreateString (string/downloadId) failed ....!!\n"));
                    break;
                }
                else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_JSON_Object_AddItem(obj_item, "downloadId", string_item))
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMUTIL_JSON_Object_AddItem failed (string/downlaodId) ....!!\n"));
                    break;
                }
                else if (NULL == (string_item = SYSTEMUTIL_JSON_Item_CreateString("deleted", cloud_sync_context)))
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMUTIL_JSON_Item_CreateString (string/deleted) failed ....!!\n"));
                    break;
                }
                else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_JSON_Object_AddItem(obj_item, "status", string_item))
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMUTIL_JSON_Object_AddItem failed (string/status) ....!!\n"));
                    break;
                }
                else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_JSON_Array_AddItem(array_item, obj_item))
                {
                    DIAG_LOG_ERROR(cloud_sync_diag_segment_id, ("SYSTEMUTIL_JSON_Object_AddItem failed (array_item/obj_item) ....!!\n"));
                    break;
                }
                else
                {
                    /* reset obj_item and string item after adding the same to array object  to avoid double free of  string_item */
                    obj_item = NULL;
                    string_item = NULL;
                    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("Download ID (%s) added to JSON request paylaod \n", sync_properties[indx].download_id));
                }
            }

            if (indx == count)
            {
                /* All the items added */
                if (NULL != (json_payload =  SYSTEMUTIL_JSON_Print(sync_req_payload, cloud_sync_context)))
                {
                    SYSTEMUTIL_JSON_Item_Delete(sync_req_payload);
                    sync_req_payload = NULL;
                    status = SYSTEM_STATUS_OK;
                    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("download sync JSON object created successfully ....!!\n"));
                }
                else
                {
                    DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("download sync JSON object creation failed ....!!\n"));
                }
            }
        }
    } while (FALSE);

    if (status != SYSTEM_STATUS_OK)
    {
        if (sync_req_payload != NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(sync_req_payload);
            sync_req_payload = NULL;
        }

        if (obj_item != NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(obj_item);
            obj_item = NULL;
        }

        if (string_item != NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(string_item);
            string_item = NULL;
        }

        if (array_item != NULL)
        {
            SYSTEMUTIL_JSON_Item_Delete(array_item);
            array_item = NULL;
        }
    }

    return (json_payload);
}


/******************************************************************************
*  Function Name : HandleDiskFormatSession
******************************************************************************/
static void HandleDiskFormatSession(VOD_DLD_SYNC_SESSION *sync_session)
{
    /* To be handled later */
}

/******************************************************************************
*  Function Name : HandleDiskChangeSession
******************************************************************************/
static void HandleDiskChangeSession(VOD_DLD_SYNC_SESSION *sync_session)
{
    /* To be handled later */
}

/******************************************************************************
*  Function Name : GetFreeSyncSession
******************************************************************************/
static VOD_DLD_SYNC_SESSION *GetFreeSyncSession(void)
{
    VOD_DLD_SYNC_SESSION *sync_session = NULL;
    uint8_t idx = 0;

    for (; idx < MAX_VOD_DLD_SYNC_SESSIONS; idx++)
    {
        if (f_vod_dld_sync_sess[idx].is_sess_allocated == FALSE)
        {
            memset_s(&f_vod_dld_sync_sess[idx], sizeof(VOD_DLD_SYNC_SESSION), 0, sizeof(VOD_DLD_SYNC_SESSION));
            f_vod_dld_sync_sess[idx].is_sess_allocated = TRUE;
            sync_session = &f_vod_dld_sync_sess[idx];
            break;
        }
    }
    return (sync_session);
}

/******************************************************************************
*  Function Name : FreeSessionResources()
******************************************************************************/
static void FreeSyncSessionResources(VOD_DLD_SYNC_SESSION *sync_session)
{
    DIAG_DECLARE_FUNCTION("FreeSyncSessionResources");

    if (sync_session == NULL)
    {
        DIAG_LOG_INFO(cloud_sync_diag_segment_id, ("sync_session is NULL ....!!\n"));
    }
    else
    {
        /* reset json request payload, if valid */
        if (NULL != sync_session->req_payload.json_payload)
        {
            CLOUD_SYNC_GetContext()->freeFn((void *)sync_session->req_payload.json_payload);
            sync_session->req_payload.json_payload = NULL;
        }

        /* reset sync properties payload, if valid */
        if (sync_session->req_payload.sync_properties != NULL)
        {
            CLOUD_SYNC_Free(sync_session->req_payload.sync_properties);
            sync_session->req_payload.sync_properties = NULL;
        }

        /* reset session structure */
        memset_s(sync_session, sizeof(VOD_DLD_SYNC_SESSION), 0, sizeof(VOD_DLD_SYNC_SESSION));
    }
    return;
}


/******************************************************************************
*  Function Name : GetSyncSessionType
******************************************************************************/
static VOD_DLD_SYNC_SESS_TYPE GetSyncSessionType(void)
{
    VOD_DLD_SYNC_SESS_TYPE session_type = VOD_DLD_SYNC_SESS_TYPE_START;

    /* This function should identify the session type and return the same. It will also make sure if all the preconditions
         to handle the session are met. If not, then return invalid session type.
         This user story is about syncing delete table enteries so returning session type of sync delete enteries.
         This would be modified later by proper state machine as there would be a use-case of multiple sync sessions.
    */

    if ((f_connectivity_status == VWS_NWM_CONN_STATUS_CONNECTED) &&
        (f_pvr_mode == DVR_SYSTEM_MODE_PVR))
    {
        session_type = VOD_DLD_SYNC_SESS_TYPE_SYNC_DELETE_TABLE_ENTERIES_TO_CLOUD;
    }

    return (session_type);
}

/*******************************************************************************
 *
 *  Function Name : VodDldTask
 *  Description   : This is the function handler for vod download background sync Task.
 *  Parameters    : [in]args - Task arguments
 *  Changes       :
 *  Returns       : NULL - always
 *
 ******************************************************************************/
static void *VodDldTask(void *args)
{
    uintptr_t           event;
    size_t            payload_size = 0U;

    UBYTE               payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    SYSTEM_STATUS       itc_status = SYSTEMITC_NOT_OK;
    VOD_DLD_SYNC_EVENT_PAYLOAD  *event_pld = NULL;

    /*lint -save -e716 */
    while(true)
    /*lint -restore */
    {
        itc_status = SYSTEMITC_API_PendEvent(&f_vod_dld_sync_queue_handle,
                                             SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK == itc_status)
        {
            payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            itc_status = SYSTEMITC_API_ReadEvent(&f_vod_dld_sync_queue_handle,
                                                 &event,
                                                 (void *)payload,
                                                 &payload_size);

            if (SYSTEMITC_OK == itc_status)
            {
                event_pld = (VOD_DLD_SYNC_EVENT_PAYLOAD *)payload;
                switch (event)
                {
                    case VOD_DLD_SYNC_EVENT_TYPE_CONN_STATUS_CHANGE:
                    case VOD_DLD_SYNC_EVENT_TYPE_PVR_MODE_CHANGE:
                        HandleVodDldSyncEvent(event_pld);
                    break;

                    case VOD_DLD_SYNC_EVENT_TYPE_HTTP_REQ_COMPLETE:
                        HandleHttpDownloadCompleteEvent(&event_pld->sync_event_payload.http_notif_payload);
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
