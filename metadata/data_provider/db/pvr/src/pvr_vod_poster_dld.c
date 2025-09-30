/*****************************************************************************
*  Copyright (c) 2014       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : META DATA
*  Task/Module Name    : PVR
*  File Name           : pvr_vod_poster_dld.c
*  Originated
*
*  Description         :PVR VOD
*
******************************************************************************/
/* Std includes */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/stat.h>
#include <errno.h>
#include <string.h>

/* cmcf includes */
#include "diag_log.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"


#include "locator.h"
#include "pvr_log.h"

/* Service includes */
#include "dbengine_api.h"
#include "db_client_api.h"
#include "dp_api.h"
#include "dp_internal.h"
#include "dp_db_planner.h"

/* http include */
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
#include "pvr_vod_poster_dld.h"
#include "nwm.h"

#define DATA_PROVIDER_PVR_CLIENT  "PVR"
#define HTTP_STATUS_CODE_200 (200)

#define VOD_POSTER_DLD_MAX_EMD_PLANNER_PROP (2)
#define MAX_VOD_POSTER_DLD_SESSIONS (10)
#define INVALID_SESSION_SLOT (0xFFFFFFFF)

#define VOD_POSTER_DIR_PATH ("/tmp/vod_poster")
#define VOD_POSTER_FILE_PATH_LENGTH (256)
#define VOD_POSTER_CHMOD_PERMISSIONS   ((mode_t)((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IXUSR | (uint32_t)S_IRGRP | (uint32_t)S_IWGRP | (uint32_t)S_IXGRP |(uint32_t)S_IROTH | (uint32_t)S_IXOTH ))

typedef enum _vod_dld_http_resp_type
{
    VOD_POSTER_HTTP_RESP_TYPE_BODY,
    VOD_POSTER_HTTP_RESP_TYPE_HEADER
} VOD_POSTER_HTTP_RESP_TYPE;

typedef struct _vod_poster_http_dld_complete_notif
{
    uint32_t user_data;
    HTTP_API_ASYNC_Event_t download_status;
    HTTP_API_Handle_t *http_session_handle;
    STATUS status;
} VOD_POSTER_HTTP_DLD_COMPLETE_NOTIF;

typedef struct _vod_poster_http_resp
{
    uint32_t user_data;
    char *response_buffer;
    uint32_t buffer_size;
    VOD_POSTER_HTTP_RESP_TYPE response_data_type;
} VOD_POSTER_HTTP_RESP;

typedef enum _vod_poster_dld_session_state
{
   SESSION_STATE_DLD_UNDEF,
   SESSION_STATE_DLD_START,
   SESSION_STATE_DLD_IN_PROGRESS,
   SESSION_STATE_DLD_ERROR,
   SESSION_STATE_DLD_COMPLETE,
   SESSION_STATE_DLD_MAX
} VOD_POSTER_DLD_SESSION_STATE;

typedef struct _vod_poster_dld_session
{
    uint32_t prog_id;
    FILE * file_handle;
    VOD_POSTER_DLD_SESSION_STATE session_state;
    HTTP_API_Handle_t *http_session_handle;
    uint8_t file_path[VOD_POSTER_FILE_PATH_LENGTH + 1];
    uint8_t poster_url[VOD_POSTER_URL_SIZE];
    bool is_bg_session;
} VOD_POSTER_DLD_SESSION;

typedef struct _vod_pending_event_info
{
    unsigned long prog_id;
    uint8_t poster_url[VOD_POSTER_URL_SIZE];
} VOD_PENDING_EVENT_INFO;

typedef struct _vod_pending_posters_info
{
    uint32_t num_of_enteries;
    uint32_t num_of_enteries_processed;
    VOD_PENDING_EVENT_INFO *vod_pending_event_info;
} VOD_PENDING_POSTERS_INFO;

static VOD_PENDING_POSTERS_INFO g_vod_pending_poster_info = {0};
static VOD_POSTER_DLD_SESSION g_vod_poster_dld_session[MAX_VOD_POSTER_DLD_SESSIONS];
static VWS_NWM_CONN_STATUS g_connectivity_status = VWS_NWM_CONN_STATUS_NONE;
static DVR_SYSTEM_MODE g_pvr_mode = DVR_SYSTEM_MODE_NONE;

static void FreeSessionResources(uint32_t slot_idx);
static uint32_t GetFreeSessionSlot(void);
static SYSTEM_STATUS GetPosterFilePath(uint8_t *poster_url, uint32_t prog_id, uint8_t *file_path, uint32_t file_path_length);
static uint32_t GetFreeSessionSlot(void);
static uint32_t GetFreeSessionSlot(void);
static SYSTEM_STATUS GetPosterFilePath(uint8_t *poster_url, uint32_t prog_id, uint8_t *file_path, uint32_t file_path_length);
static SYSTEM_STATUS CheckAndCreateDirectory(void);
static void FreeHttpResponsePayload(VOD_POSTER_HTTP_RESP *http_poster_resp_payload);
static size_t HttpWriteCallback(const char *buffer, size_t size, size_t nitems, void *outstream);
static void HttpAsyncNotificationCallback(HTTP_API_Handle_t *sessionHandle,
                                    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData);
static size_t HttpHeaderCallback(const char *buffer, size_t size, size_t nitems, void *outstream);
static SYSTEM_STATUS CopySessionParams(uint32_t slot_idx, uint8_t *event_payload, uint32_t payload_size, uint8_t *poster_url, bool is_bg_session);
static SYSTEM_STATUS HandleDownloadSucceeded(uint32_t slot_idx);
static bool IsPosterDownloadInProgress(uint8_t *event_payload, uint32_t payload_size);
static uint32_t IsDownloadEvent(uint8_t *event_payload, uint32_t payload_size, uint8_t *poster_url);
static SYSTEM_STATUS DownloadPoster(uint8_t *event_payload, uint32_t payload_size, uint8_t *poster_url, bool is_bg_session, bool *is_request_sent);
static void SetConnectivityStatus (VWS_NWM_CONN_STATUS connectivity_status);
static VWS_NWM_CONN_STATUS GetConnectivityStatus (void);
static void SetPvrMode(DVR_SYSTEM_MODE pvr_mode);
static DVR_SYSTEM_MODE GetPvrMode (void);
static void ConnectivityStatusCallback(VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO *error_code);
static bool IsBgSessionInProg(void);
static void HandleLiveMode(void);
static void HandlePvrMode(void);
static void HandleConnectedStatus(void);
static void HandleDisConnectedStatus(void);
static uint32_t GetNumOfPendingEnteries(void);
static VOD_PENDING_EVENT_INFO *GetNextPendingEntry(void);
static void GetPendingPosterEventInfo(void);
static void ResetPendingEntriesInfo(void);
static void CancelOnGoingReqs(void);
static SYSTEM_STATUS ResetPosterURLinPlannerDB(unsigned long prog_id);
/******************************************************************************
*  Function Name : FreeSessionResources()
******************************************************************************/
static void FreeSessionResources(uint32_t slot_idx)
{
    PVR_DECLARE_FUNCTION(("FreeSessionResources"));
    PVR_LOG_FN_ENTRY();

    if (slot_idx > MAX_VOD_POSTER_DLD_SESSIONS)
    {
        PVR_LOG_ERROR(("Invalid session slot index...!!"));
    }
    else if (g_vod_poster_dld_session[slot_idx].session_state == SESSION_STATE_DLD_UNDEF)
    {
        PVR_LOG_INFO1(("Session not allocated...!!"));
    }
    else if ((g_vod_poster_dld_session[slot_idx].file_handle != NULL) && (fclose(g_vod_poster_dld_session[slot_idx].file_handle ) < 0))
    {
         PVR_LOG_ERROR(("file close failed...!!"));
    }
    else if ((remove((const char*)&g_vod_poster_dld_session[slot_idx].file_path[0])) < 0)
    {
         PVR_LOG_ERROR(("file delete failed...!!"));
    }
    else
    {
        PVR_LOG_INFO1(("Session resources freed successfully...!!"));
    }

    memset(&g_vod_poster_dld_session[slot_idx], 0, sizeof(VOD_POSTER_DLD_SESSION));

    return;
}


/******************************************************************************
*  Function Name : GetFreeSessionSlot()
******************************************************************************/
static uint32_t GetFreeSessionSlot(void)
{
    uint32_t free_session_slot = INVALID_SESSION_SLOT;
    uint8_t idx = 0;

    PVR_DECLARE_FUNCTION(("GetFreeSessionSlot"));
    PVR_LOG_FN_ENTRY();

    for (; idx < MAX_VOD_POSTER_DLD_SESSIONS; idx++)
    {
        if (g_vod_poster_dld_session[idx].session_state == SESSION_STATE_DLD_UNDEF)
        {
            free_session_slot = idx;
            memset(&g_vod_poster_dld_session[idx], 0, sizeof(VOD_POSTER_DLD_SESSION));
            g_vod_poster_dld_session[idx].session_state = SESSION_STATE_DLD_START;
            break;
        }
    }

    PVR_LOG_FN_EXIT(free_session_slot);

    return (free_session_slot);
}


/******************************************************************************
*  Function Name : GetPosterFilePath()
******************************************************************************/
static SYSTEM_STATUS GetPosterFilePath(uint8_t *poster_url, uint32_t prog_id, uint8_t *file_path, uint32_t file_path_length)
{
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    char *poster_name = NULL;

    PVR_DECLARE_FUNCTION(("GetPosterFilePath"));
    PVR_LOG_FN_ENTRY();

    if ((poster_url == NULL) || (file_path == NULL) || (file_path_length == 0) )
    {
        PVR_LOG_ERROR(("Invalid parameters...!!"));
    }
    else if ((poster_name = strrchr((const char*)&poster_url[0], '/')) == NULL)
    {
        PVR_LOG_ERROR(("Invalid URL...!!"));
    }
    else if (strlen(&poster_name[1]) == 0)
    {
        PVR_LOG_ERROR(("Invalid Poster Name...!!"));
    }
    else
    {
        snprintf((char*)&file_path[0], file_path_length, "%s/%d_%s", VOD_POSTER_DIR_PATH, prog_id, &poster_name[1]);
        system_status = SYSTEM_STATUS_OK;

        PVR_LOG_INFO1(("Poster file path %s ", file_path));
    }

    PVR_LOG_FN_EXIT(system_status);

    return (system_status);

}

/******************************************************************************
*  Function Name : CheckAndCreateDirectory()
******************************************************************************/
static SYSTEM_STATUS CheckAndCreateDirectory(void)
{
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    struct stat file_stat;
    int file_stat_status;

    PVR_DECLARE_FUNCTION(("CheckAndCreateDirectory"));
    PVR_LOG_FN_ENTRY();

    if (((file_stat_status = stat(VOD_POSTER_DIR_PATH, &file_stat)) < 0)  && (ENOENT != errno))
    {
        PVR_LOG_INFO1(("stat system call failed...!!"));
    }
    else if((file_stat_status >= 0) && (S_ISDIR(file_stat.st_mode)))
    {
        PVR_LOG_INFO1(("directory already exists...!!"));
        system_status = SYSTEM_STATUS_OK;
    }
    else if (mkdir(VOD_POSTER_DIR_PATH, VOD_POSTER_CHMOD_PERMISSIONS) < 0)
    {
        PVR_LOG_INFO1(("directory creation failed...!!"));
    }
    else
    {
        PVR_LOG_INFO1(("directory %s created !!", VOD_POSTER_DIR_PATH));
        system_status = SYSTEM_STATUS_OK;
    }

    PVR_LOG_FN_EXIT(system_status);

    return (system_status);
}

/******************************************************************************
*  Function Name : FreeHttpResponsePaylod
******************************************************************************/
static void FreeHttpResponsePayload(VOD_POSTER_HTTP_RESP *http_poster_resp_payload)
{
    PVR_DECLARE_FUNCTION(("FreeHttpResponsePayload"));
    PVR_LOG_FN_ENTRY();

    if (NULL != http_poster_resp_payload)
    {
        if (NULL != http_poster_resp_payload->response_buffer)
        {
            PVRFree(http_poster_resp_payload->response_buffer);
        }
    }

    return;
}

/******************************************************************************
*  Function Name : HttpWriteCallback
******************************************************************************/
static size_t HttpWriteCallback(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    size_t number_of_bytes = 0;
    VOD_POSTER_HTTP_RESP http_poster_resp_payload;
    memset_s(&http_poster_resp_payload, sizeof(VOD_POSTER_HTTP_RESP),0,sizeof(VOD_POSTER_HTTP_RESP));

    PVR_DECLARE_FUNCTION(("HttpWriteCallback"));
    PVR_LOG_FN_ENTRY();

    number_of_bytes = size * nitems;

    if ((NULL == buffer) || (number_of_bytes == 0))
    {
        PVR_LOG_ERROR(("Invalid parameters...!! "));
        number_of_bytes = 0;
    }
    else if ((http_poster_resp_payload.response_buffer = (char*)PVRMalloc(number_of_bytes))  == NULL)
    {
        PVR_LOG_ERROR(("http response buffer allocation failed for size:%d...!! ", number_of_bytes));
        number_of_bytes = 0;
    }
    else
    {
        http_poster_resp_payload.response_data_type = VOD_POSTER_HTTP_RESP_TYPE_BODY;
        http_poster_resp_payload.user_data = (uint32_t)outstream;
        http_poster_resp_payload.buffer_size = number_of_bytes;
        memcpy_s(http_poster_resp_payload.response_buffer, number_of_bytes, buffer, number_of_bytes);

        /* Send http write callback event to PVR task */
        if (DP_API_STATUS_OK != PVR_PostEventToPVRTask(EMD_PLANNER_EVENT_VOD_POSTER_DLD_WRITE,
                         (void*)&http_poster_resp_payload, sizeof(VOD_POSTER_HTTP_RESP)))
        {
            PVR_LOG_ERROR(("Posting of event:%s failed...!! ", "VOD_POSTER_DLD_WRITE_EVENT"));
            number_of_bytes = 0;
        }
        else
        {
            status = SYSTEM_STATUS_OK;
        }
    }

    if (status != SYSTEM_STATUS_OK)
    {
        FreeHttpResponsePayload(&http_poster_resp_payload);
    }

    PVR_LOG_FN_EXIT(number_of_bytes);

    return (number_of_bytes);
}

/******************************************************************************
*  Function Name : HttpAsyncNotificationCallback
******************************************************************************/
static void HttpAsyncNotificationCallback(HTTP_API_Handle_t *sessionHandle,
                                    HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData)
{
    SYSTEM_STATUS ret_status  = SYSTEM_STATUS_NOT_OK;
    VOD_POSTER_HTTP_DLD_COMPLETE_NOTIF http_notif_payload;

    PVR_DECLARE_FUNCTION(("HttpAsyncNotificationCallback"));
    PVR_LOG_FN_ENTRY();

    http_notif_payload.user_data = (uint32_t)userData;
    http_notif_payload.download_status = event;
    http_notif_payload.status  = status;
    http_notif_payload.http_session_handle = sessionHandle;

    PVR_LOG_INFO1(("Http download complete status:%d", event));

    /* Send download complete event to pvr task */
    if (DP_API_STATUS_OK != PVR_PostEventToPVRTask(EMD_PLANNER_EVENT_VOD_POSTER_DLD_COMPLETE,
                      (void*)&http_notif_payload, sizeof(VOD_POSTER_HTTP_DLD_COMPLETE_NOTIF)))
    {
        PVR_LOG_ERROR(("Posting of event:%s failed...!! ", "EMD_PLANNER_EVENT_VOD_POSTER_DLD_COMPLETE"));
    }
    else
    {
        ret_status = SYSTEM_STATUS_OK;
    }

    return;
}

/******************************************************************************
*  Function Name : HttpHeaderCallback
******************************************************************************/
static size_t HttpHeaderCallback(const char *buffer, size_t size, size_t nitems, void *outstream)
{
    size_t number_of_bytes = 0;

    PVR_DECLARE_FUNCTION(("HttpHeaderCallback"));
    PVR_LOG_FN_ENTRY();

    number_of_bytes = size * nitems;

    PVR_LOG_FN_EXIT(number_of_bytes);

    return (number_of_bytes);
}

/******************************************************************************
*  Function Name : CopySessionParams
******************************************************************************/
static SYSTEM_STATUS CopySessionParams(uint32_t slot_idx, uint8_t *event_payload, uint32_t payload_size, uint8_t *poster_url, bool is_bg_session)
{
    SYSTEM_STATUS system_status = SYSTEM_STATUS_OK;

    PVR_DECLARE_FUNCTION(("CopySessionParams"));
    PVR_LOG_FN_ENTRY();

    payload_size = payload_size;

    g_vod_poster_dld_session[slot_idx].prog_id = *((uint32_t*)event_payload);

    memcpy_s((void*)&g_vod_poster_dld_session[slot_idx].poster_url[0], VOD_POSTER_URL_SIZE,
                       (const void *)&poster_url[0] , strlen(&poster_url[0]));

    g_vod_poster_dld_session[slot_idx].is_bg_session = is_bg_session;

    PVR_LOG_INFO1(("poster_url:%s", &g_vod_poster_dld_session[slot_idx].poster_url[0]));

    PVR_LOG_FN_EXIT(system_status);

    return (system_status);
}

/******************************************************************************
*  Function Name : HandleDownloadSucceeded
******************************************************************************/
static SYSTEM_STATUS HandleDownloadSucceeded(uint32_t slot_idx)
{
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    struct stat file_stat;
    char *poster_file_buffer = NULL;

    PVR_DECLARE_FUNCTION(("HandleDownloadSucceeded"));
    PVR_LOG_FN_ENTRY();

    if (stat((const char*)&g_vod_poster_dld_session[slot_idx].file_path[0] , &file_stat) < 0)
    {
        PVR_LOG_ERROR(("stat failed:%s...!!", &g_vod_poster_dld_session[slot_idx].file_path[0]));
    }
    else if ((poster_file_buffer = (char*)PVRMalloc(file_stat.st_size)) == NULL)
    {
        PVR_LOG_ERROR(("Memory allocation failed for file :%s", &g_vod_poster_dld_session[slot_idx].file_path[0]));
    }
    else if ((g_vod_poster_dld_session[slot_idx].file_handle = fopen((const char*)&g_vod_poster_dld_session[slot_idx].file_path[0], "rb")) == NULL)
    {
        PVR_LOG_ERROR(("file open for read failed...!!"));
    }
    else if ((fseek(g_vod_poster_dld_session[slot_idx].file_handle, 0, SEEK_SET)) < 0)
    {
        PVR_LOG_ERROR(("file seek failed...!!"));
    }
    else if ((fread(&poster_file_buffer[0], file_stat.st_size, 1, g_vod_poster_dld_session[slot_idx].file_handle)) != 1)
    {
        PVR_LOG_ERROR(("file read failed...!!"));
    }
    else if ((system_status = PVR_StorePosterToHDD(g_vod_poster_dld_session[slot_idx].prog_id,
                              g_vod_poster_dld_session[slot_idx].poster_url, poster_file_buffer, file_stat.st_size)) != SYSTEM_STATUS_OK)
    {
        PVR_LOG_ERROR(("Storing of poster to HDD failed...!!"));
    }

    if ((fclose(g_vod_poster_dld_session[slot_idx].file_handle)) < 0)
    {
        PVR_LOG_ERROR(("File close failed...!!"));
    }

    g_vod_poster_dld_session[slot_idx].file_handle = NULL;

    if (poster_file_buffer != NULL)
    {
        PVRFree(poster_file_buffer);
    }

    PVR_LOG_FN_EXIT(system_status);

    return (system_status);
}

/******************************************************************************
*  Function Name : IsPosterDownloadInProgress
******************************************************************************/
static bool IsPosterDownloadInProgress(uint8_t *event_payload, uint32_t payload_size)
{
    bool is_dld_in_progress = FALSE;
    uint8_t idx = 0;

    PVR_DECLARE_FUNCTION(("IsPosterDownloadInProgress"));
    PVR_LOG_FN_ENTRY();

    payload_size = payload_size;

    for (; idx < MAX_VOD_POSTER_DLD_SESSIONS; idx++)
    {
        if ((g_vod_poster_dld_session[idx].session_state != SESSION_STATE_DLD_UNDEF) &&
            (g_vod_poster_dld_session[idx].prog_id == *((uint32_t*)event_payload)))
        {
            is_dld_in_progress = TRUE;
            break;
        }
    }

    PVR_LOG_FN_EXIT(is_dld_in_progress);

    return (is_dld_in_progress);
}

/******************************************************************************
*  Function Name : GetConnectivityStatus
******************************************************************************/
static VWS_NWM_CONN_STATUS GetConnectivityStatus (void)
{
    return (g_connectivity_status);
}

/******************************************************************************
*  Function Name : SetConnectivityStatus
******************************************************************************/
static void SetConnectivityStatus (VWS_NWM_CONN_STATUS connectivity_status)
{
    g_connectivity_status = connectivity_status;
    PVR_LOG_INFO1(("SetConnectivityStatus: g_connectivity_status: [%d]", g_connectivity_status));
}

/******************************************************************************
*  Function Name : SetPvrMode
******************************************************************************/
static void SetPvrMode(DVR_SYSTEM_MODE pvr_mode)
{
    g_pvr_mode = pvr_mode;
    PVR_LOG_INFO1(("SetPvrMode: g_pvr_mode: [%d]", g_pvr_mode));
}

/******************************************************************************
*  Function Name : GetPvrMode
******************************************************************************/
static DVR_SYSTEM_MODE GetPvrMode (void)
{
    return (g_pvr_mode);
}

/******************************************************************************
*  Function Name : ConnectivityStatusCallback
******************************************************************************/
static void ConnectivityStatusCallback(VWS_NWM_CONN_STATUS status, VWS_NWM_CONN_ERROR_INFO *error_code)
{
    PVR_DECLARE_FUNCTION(("ConnectivityStatusCallback"));
    PVR_LOG_FN_ENTRY();

    /* Send download complete event to pvr task */
    if (DP_API_STATUS_OK != PVR_PostEventToPVRTask(EMD_PLANNER_EVENT_CONNECTIVITY_STATUS,
                      (void*)&status, sizeof(VWS_NWM_CONN_STATUS)))
    {
        PVR_LOG_ERROR(("Posting of event:%s failed...!! ", "EMD_PLANNER_EVENT_CONNECTIVITY_STATUS"));
    }
}

/******************************************************************************
*  Function Name : IsDownloadEvent
******************************************************************************/
/*!
*  \brief         This function will check if booked event is download or not.
*
*  \param[in]     event_payload: client will send status of update as
*                       mandates in payload
*  \param[in]     payload_size: Size of the payload.
*  \param[out]   None
*
*  \return        bool
******************************************************************************/
static uint32_t IsDownloadEvent(uint8_t *event_payload, uint32_t payload_size, uint8_t *poster_url)
{
    SYSTEM_STATUS system_status;
    uint32_t  prog_id = 0;
    uint32_t  offset = 0;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT    content_result = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[VOD_POSTER_DLD_MAX_EMD_PLANNER_PROP] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    unsigned long pvr_prop_id[VOD_POSTER_DLD_MAX_EMD_PLANNER_PROP];
    unsigned long is_download_event = FALSE;

    PVR_DECLARE_FUNCTION(("IsDownloadEvent"));
    PVR_LOG_FN_ENTRY();

    prog_id = *((uint32_t *)event_payload);
    PVR_LOG_INFO1(("Program_Id: %d", prog_id));

    /* Initialize the request properties */
    memset_s((void*)&pvr_prop_id[0], sizeof(pvr_prop_id), 0xFF, sizeof(pvr_prop_id));

    content_request.content_req_prop.prop_id_list = &pvr_prop_id[0];

    /* Initialize the result properties */
    content_result.content_res_props = &ppvr_result_prop[0];

    /* Sort as NONE and Index to begin with as Zero. */
    content_request.num_of_req_results = 1;

    /* Initialize the filter properties */
    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
        prog_id, content_request.filter_content.num_of_properties);

    content_request.filter_content.content_property = &ppvr_property[0];

    /* Fetch Is Download Event Property. */
    DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
        EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT, content_request.content_req_prop.num_props);

    DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props, &is_download_event, offset);

    if (poster_url != NULL)
    {
        /* Fetch Poster Url Property. */
        DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
            EMD_PLANNER_PROP_EVENT_MEDIA, content_request.content_req_prop.num_props);

        DBP_UPDATE_CHAR_CONTENT_RES_PROP(content_result.content_res_props,
            poster_url, VOD_POSTER_URL_SIZE, offset);
    }

    if ((system_status = DBP_GetContent(&content_request, &content_result)) != DP_API_STATUS_OK)
    {
        PVR_LOG_ERROR(("Failed to get booked content details."));
    }
    else
    {
        PVR_LOG_INFO1(("Fetched content details: is_download_event : %d poster_url %s ", is_download_event, (poster_url) ? poster_url : " "));
    }

    PVR_LOG_FN_EXIT(is_download_event);

    return (is_download_event);
}


/******************************************************************************
*  Function Name : PVR_VOD_HandlePosterDldComplete
******************************************************************************/
/*!
*  \brief         This function will store the downloaded poster to HDD.
*
*  \param[in]     event_payload: poster data
*  \param[in]     payload_size: Size of the payload.
*  \param[out]   None
*
*  \return        SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS PVR_VOD_HandlePosterDldComplete(uint8_t *event_payload, uint32_t payload_size)
{
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    VOD_POSTER_HTTP_DLD_COMPLETE_NOTIF *http_dld_complete_payload = (VOD_POSTER_HTTP_DLD_COMPLETE_NOTIF *)event_payload;
    VOD_PENDING_EVENT_INFO *vod_pending_event_info = NULL;
    bool is_bg_session = FALSE;
    bool is_request_sent = FALSE;
    ULONG http_response_code = 0;

    PVR_DECLARE_FUNCTION(("PVR_VOD_HandlePosterDldComplete"));
    PVR_LOG_FN_ENTRY();

    if ((event_payload == NULL) ||  (payload_size == 0))
    {
        PVR_LOG_ERROR(("Invalid parameters...!!"));
    }
    else if ((http_dld_complete_payload->user_data == INVALID_SESSION_SLOT) ||
                (http_dld_complete_payload->user_data >= MAX_VOD_POSTER_DLD_SESSIONS))
    {
        PVR_LOG_ERROR(("Invalid session slot...!!"));
    }
    else if (g_vod_poster_dld_session[http_dld_complete_payload->user_data].session_state != SESSION_STATE_DLD_IN_PROGRESS)
    {
        PVR_LOG_ERROR(("Session state is %d ", g_vod_poster_dld_session[http_dld_complete_payload->user_data].session_state));
    }
    else if (g_vod_poster_dld_session[http_dld_complete_payload->user_data].file_handle == NULL)
    {
        PVR_LOG_ERROR(("Invalid file handle...!!"));
    }
    else if ((fclose(g_vod_poster_dld_session[http_dld_complete_payload->user_data].file_handle)) < 0)
    {
        PVR_LOG_ERROR(("File close failed...!!"));
    }
    else
    {
        g_vod_poster_dld_session[http_dld_complete_payload->user_data].file_handle = NULL;
        g_vod_poster_dld_session[http_dld_complete_payload->user_data].session_state = SESSION_STATE_DLD_COMPLETE;

        PVR_LOG_INFO1(("download status:%d", http_dld_complete_payload->download_status));

        if ((HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == http_dld_complete_payload->download_status) &&
            (HTTP_API_E_OK == HTTP_API_GetInfo(http_dld_complete_payload->http_session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_response_code)) &&
            (http_response_code == HTTP_STATUS_CODE_200))
        {
            system_status = HandleDownloadSucceeded(http_dld_complete_payload->user_data);

            is_bg_session = g_vod_poster_dld_session[http_dld_complete_payload->user_data].is_bg_session;

            PVR_LOG_INFO1(("PVR_VOD_HandlePosterDldComplete: is_bg_Session %d", is_bg_session));
        }
        else if (HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED == http_dld_complete_payload->download_status)
        {
            PVR_LOG_INFO1(("PVR_VOD_HandlePosterDldComplete: is_bg_Session %d",
                    g_vod_poster_dld_session[http_dld_complete_payload->user_data].is_bg_session));

            system_status = SYSTEM_STATUS_OK;
        }
        else
        {
            /* In case of error, reset the media URL in the planner DB so that request for the same event is not
                 sent again during connected or PVR mode switching.
            */
            system_status = SYSTEM_STATUS_OK;
            ResetPosterURLinPlannerDB((unsigned long)g_vod_poster_dld_session[http_dld_complete_payload->user_data].prog_id);

            is_bg_session = g_vod_poster_dld_session[http_dld_complete_payload->user_data].is_bg_session;

            PVR_LOG_INFO1(("PVR_VOD_HandlePosterDldComplete: is_bg_Session %d", is_bg_session));
        }
    }

    if(http_dld_complete_payload->user_data != INVALID_SESSION_SLOT)
    FreeSessionResources(http_dld_complete_payload->user_data);

    if (http_dld_complete_payload != NULL)
    {
        HTTP_API_SessionDestroy(http_dld_complete_payload->http_session_handle);
        http_dld_complete_payload->http_session_handle = NULL;
    }

    /* If download completed for bg session, then send download request for next pending poster */
    if (is_bg_session)
    {
        /* Update the count of processed enteries */
        g_vod_pending_poster_info.num_of_enteries_processed++;

        /* Get next pending entry */
        if (NULL != (vod_pending_event_info = GetNextPendingEntry()))
        {
            system_status = DownloadPoster((uint8_t*)&vod_pending_event_info->prog_id, sizeof(vod_pending_event_info->prog_id),
                                                    vod_pending_event_info->poster_url, TRUE, &is_request_sent);

            if (system_status != SYSTEM_STATUS_OK)
            {
                PVR_LOG_ERROR(("DownloadPoster failed, reseting pending enteries info...!!"));
                ResetPendingEntriesInfo();
            }
        }
        else
        {
            /* all the pending enteries are processed, reset pending entries info */
            ResetPendingEntriesInfo();
        }
    }

    PVR_LOG_FN_EXIT(system_status);

    return (system_status);
}

/******************************************************************************
*  Function Name : PVR_VOD_HandlePosterData
******************************************************************************/
/*!
*  \brief         This function will write the data to poster file
*
*  \param[in]     event_payload: poster data
*  \param[in]     payload_size: Size of the payload.
*  \param[out]   None
*
*  \return        SYSTEM_STATUS
******************************************************************************/
SYSTEM_STATUS PVR_VOD_HandlePosterData(uint8_t *event_payload, uint32_t payload_size)
{
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    VOD_POSTER_HTTP_RESP *http_poster_resp_payload = (VOD_POSTER_HTTP_RESP *)event_payload;
    size_t  bytes_written = 0;

    PVR_DECLARE_FUNCTION(("PVR_VOD_HandlePosterData"));
    PVR_LOG_FN_ENTRY();

    if ((event_payload == NULL) ||  (payload_size == 0))
    {
        PVR_LOG_ERROR(("Invalid parameters...!!"));
    }
    else if ((http_poster_resp_payload->user_data == INVALID_SESSION_SLOT) ||
                (http_poster_resp_payload->user_data >= MAX_VOD_POSTER_DLD_SESSIONS))
    {
        PVR_LOG_ERROR(("Invalid session slot...!!"));
    }
    else if ((http_poster_resp_payload->response_buffer == NULL) || (!http_poster_resp_payload->buffer_size))
    {
        PVR_LOG_ERROR(("Invalid response buffer or buffer size...!!"));
    }
    else if (g_vod_poster_dld_session[http_poster_resp_payload->user_data].session_state != SESSION_STATE_DLD_IN_PROGRESS)
    {
        PVR_LOG_ERROR(("Session state is %d", g_vod_poster_dld_session[http_poster_resp_payload->user_data].session_state));
    }
    else if (g_vod_poster_dld_session[http_poster_resp_payload->user_data].file_handle == NULL)
    {
        PVR_LOG_ERROR(("file handle in invalid..!!"));
    }
    else if ((bytes_written = fwrite(http_poster_resp_payload->response_buffer, http_poster_resp_payload->buffer_size, 1,
                           g_vod_poster_dld_session[http_poster_resp_payload->user_data].file_handle)) != 1)
    {
        PVR_LOG_ERROR(("file write failed response_buffer %p buffer_size %d bytes_written = %d", http_poster_resp_payload->response_buffer, http_poster_resp_payload->buffer_size, bytes_written));
    }
    else
    {
        PVR_LOG_INFO1(("file write succeeded..!!"));
        system_status = SYSTEM_STATUS_OK;
    }

    if (system_status != SYSTEM_STATUS_OK && http_poster_resp_payload->user_data == INVALID_SESSION_SLOT)
    {
        PVR_LOG_INFO1(("Setting session state to SESSION_STATE_DLD_ERROR "));
        g_vod_poster_dld_session[http_poster_resp_payload->user_data].session_state = SESSION_STATE_DLD_ERROR;
    }

    FreeHttpResponsePayload(http_poster_resp_payload);

    PVR_LOG_FN_EXIT(system_status);

    return (system_status);
}


/******************************************************************************
*  Function Name : DownloadPoster
******************************************************************************/
/*!
*  \brief         This function will initiate vod event poster download request.
*
*  \param[in]     event_payload: client will send status of update as
*                       mandates in payload
*  \param[in]     payload_size: Size of the payload.
*  \param[out]   None
*
*  \return        SYSTEM_STATUS
******************************************************************************/
static SYSTEM_STATUS DownloadPoster(uint8_t *event_payload, uint32_t payload_size, uint8_t *poster_url, bool is_bg_session, bool *is_request_sent)
{
    SYSTEM_STATUS download_status = SYSTEM_STATUS_NOT_OK;
    uint32_t free_slot = INVALID_SESSION_SLOT;
    uint32_t prog_id = 0;

    PVR_DECLARE_FUNCTION(("DownloadPoster"));
    PVR_LOG_FN_ENTRY();

    if ((event_payload == NULL) || (poster_url == NULL) || (payload_size == 0))
    {
        PVR_LOG_ERROR(("Invalid parameter...!!"));
    }
    else if (IsPosterDownloadInProgress(event_payload, payload_size))
    {
        PVR_LOG_ERROR(("Poster download for content is already in progress, we shoud never come here...!!"));
        download_status = SYSTEM_STATUS_OK;
    }
    else if (HTTPCLIENT_API_Initialise() != OK)
    {
        PVR_LOG_ERROR(("HTTPCLIENT_API_Initialise Failed...!!"));
    }
    else if ((free_slot = GetFreeSessionSlot()) == INVALID_SESSION_SLOT)
    {
        PVR_LOG_ERROR(("Max vod poster download sessions reached...!!"));
    }
    else if ((CopySessionParams(free_slot, event_payload, payload_size, poster_url, is_bg_session) != SYSTEM_STATUS_OK))
    {
        PVR_LOG_ERROR(("CopySessionParams failed...!!"));
    }
    else if ((GetPosterFilePath(poster_url, g_vod_poster_dld_session[free_slot].prog_id, &g_vod_poster_dld_session[free_slot].file_path[0], VOD_POSTER_FILE_PATH_LENGTH)) != SYSTEM_STATUS_OK)
    {
        PVR_LOG_ERROR(("GetPosterFilePath failed...!!"));
    }
    else if (CheckAndCreateDirectory() != SYSTEM_STATUS_OK)
    {
        PVR_LOG_ERROR(("Create directory failed...!!"));
    }
    else if ((g_vod_poster_dld_session[free_slot].file_handle = fopen((const char*)&g_vod_poster_dld_session[free_slot].file_path[0], "wb")) == NULL)
    {
        PVR_LOG_ERROR(("File open faled...!!"));
    }
    else if ((fchmod(fileno(g_vod_poster_dld_session[free_slot].file_handle), VOD_POSTER_CHMOD_PERMISSIONS)) < 0)
    {
        PVR_LOG_ERROR(("Changing file permission failed...!!"));
    }
    else if (HTTPCLIENT_API_SendAsyncRequest(poster_url, HttpAsyncNotificationCallback,
                                           HttpWriteCallback, HttpHeaderCallback,
                                           HTTP_REQUEST_METHOD_GET , free_slot, NULL, 0, &g_vod_poster_dld_session[free_slot].http_session_handle) != OK)
    {
        PVR_LOG_ERROR(("Http request failed...!!"));
    }
    else
    {
        PVR_LOG_INFO1(("Http request sent successfully...!!"));
        g_vod_poster_dld_session[free_slot].session_state = SESSION_STATE_DLD_IN_PROGRESS;
        *is_request_sent = TRUE;
        download_status = SYSTEM_STATUS_OK;
    }

    if ((download_status != SYSTEM_STATUS_OK) &&
         (free_slot != INVALID_SESSION_SLOT))
    {
        FreeSessionResources(free_slot);
    }

    PVR_LOG_FN_EXIT(download_status);

    return (download_status);
}

/******************************************************************************
*  Function Name : PVR_VOD_CheckAndRequestPosterDownload
******************************************************************************/
/*!
*  \brief         This function will check if booked event is download or not.
*                   If download event, then request for poster download.
*
*  \param[in]     event_payload: client will send status of update as
*                       mandates in payload
*  \param[in]     payload_size: Size of the payload.
*  \param[out]   is_request_sent
*
*  \return        bool
******************************************************************************/
bool PVR_VOD_CheckAndRequestPosterDownload(uint8_t *event_payload, uint32_t payload_size, bool *is_request_sent)
{
    bool is_download_event = FALSE;
    uint8_t *poster_url = NULL;

    PVR_DECLARE_FUNCTION(("PVR_VOD_CheckAndRequestPosterDownload"));
    PVR_LOG_FN_ENTRY();

    if (IsDownloadEvent(event_payload, payload_size, NULL))
    {
        is_download_event = TRUE;

        if ((GetConnectivityStatus() != VWS_NWM_CONN_STATUS_CONNECTED) ||
            (GetPvrMode() != DVR_SYSTEM_MODE_PVR))
        {
            PVR_LOG_INFO1(("connnectivity is not there OR box not in PVR mode, not sending poster download request...!!"));
            PVR_LOG_INFO1(("connnectivity status %d Pvr mode %d", GetConnectivityStatus(), GetPvrMode()));
            *is_request_sent = FALSE;
        }
        else if ((poster_url = (uint8_t*)PVRMalloc(VOD_POSTER_URL_SIZE)) == NULL)
        {
            PVR_LOG_ERROR(("Memory allocation for poster URL Failed...!!"));
        }
        else
        {
            /* Get poster URL */
            memset((void*)poster_url, 0, VOD_POSTER_URL_SIZE);
            (void)IsDownloadEvent(event_payload, payload_size, poster_url);

            PVR_LOG_INFO1(("Vod Event Poster URL %s", poster_url));

            if ((strnlen_s((const char*)poster_url, VOD_POSTER_URL_SIZE) == 0) ||
                 ((DownloadPoster(event_payload, payload_size, poster_url, FALSE, is_request_sent)) != SYSTEM_STATUS_OK))
            {
                PVR_LOG_ERROR(("Vod Event Poster Download Request Failed...!!"));
                *is_request_sent = FALSE;
            }

            PVRFree(poster_url);
            poster_url = NULL;
        }
    }

    return (is_download_event);
}

/******************************************************************************
*  Function Name : PVR_VOD_PosterDownloadInit
******************************************************************************/
/*!
*  \brief         This function will initialize poster download module and register for network connectivity status.
*
*  \return        void
******************************************************************************/
void  PVR_VOD_PosterDownloadInit(void)
{
    VWS_NWM_CONN_STATUS conn_status;
    NWM_CONNECTION_STATUS_CLIENT handler;

    handler.callback = ConnectivityStatusCallback;
    handler.notify_retry_status = FALSE;

    #ifdef ENABLE_SAFEC_LIB_SUPPORT
    errno_t safec_status = EOK;

    safec_status = memset_s(handler.client_name, sizeof(handler.client_name),
        '\0', sizeof(handler.client_name));
    if (safec_status == EOK)
    {
        safec_status = strncpy_s(handler.client_name, sizeof(handler.client_name),
            DATA_PROVIDER_PVR_CLIENT, strnlen_s(DATA_PROVIDER_PVR_CLIENT,
            (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1)));
        if (safec_status != EOK)
        {
            PVR_LOG_ERROR(("VWS_NWM_RegisterConnectionStatusHandler Failed in strncpy_s,.status:0x%08X", safec_status));
        }
    }
    else
    {
        PVR_LOG_ERROR(("VWS_NWM_RegisterConnectionStatusHandler Failed in memset_s,.status:0x%08X", safec_status));
    }

    #else
    memset(handler.client_name, '\0', sizeof(handler.client_name));
    strncpy(handler.client_name, DATA_PROVIDER_PVR_CLIENT,
        (size_t)(VWS_NWM_CLIENT_NAME_MAX_SIZE - 1));
    #endif

    PVR_DECLARE_FUNCTION(("PVR_VOD_PosterDownloadInit"));
    PVR_LOG_FN_ENTRY();

    conn_status = VWS_NWM_GetConnectionState();

    SetConnectivityStatus (conn_status);

    /* register for connectivity status */
    if (SYSTEM_STATUS_OK != VWS_NWM_RegisterConnectionStatusHandler(handler))
    {
        PVR_LOG_ERROR(("VWS_NWM_RegisterConnectionStatusHandler Failed...!!"));
    }
}

static bool IsBgSessionInProg(void)
{
    bool is_bg_session = FALSE;
    uint8_t idx = 0;

    PVR_DECLARE_FUNCTION(("IsBgSessionInProg"));
    PVR_LOG_FN_ENTRY();

    for (; idx < MAX_VOD_POSTER_DLD_SESSIONS; idx++)
    {
        if ((g_vod_poster_dld_session[idx].session_state == SESSION_STATE_DLD_IN_PROGRESS) &&
            (g_vod_poster_dld_session[idx].is_bg_session == TRUE))
        {
            is_bg_session = TRUE;
            break;
        }
    }

    return (is_bg_session);
}

static void ResetPendingEntriesInfo(void)
{
    PVR_DECLARE_FUNCTION(("ResetPendingEntriesInfo"));
    PVR_LOG_FN_ENTRY();

    g_vod_pending_poster_info.num_of_enteries = 0;
    g_vod_pending_poster_info.num_of_enteries_processed = 0;

    if (NULL != g_vod_pending_poster_info.vod_pending_event_info)
    {
        PVRFree(g_vod_pending_poster_info.vod_pending_event_info);
        g_vod_pending_poster_info.vod_pending_event_info = NULL;
    }
}

static uint32_t GetNumOfPendingEnteries(void)
{
    PVR_DECLARE_FUNCTION(("GetNumOfPendingEnteries"));
    PVR_LOG_FN_ENTRY();

    return (g_vod_pending_poster_info.num_of_enteries);
}

static void GetPendingPosterEventInfo(void)
{
    SYSTEM_STATUS sstatus = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_RES_PROP_VALUE  *p_ppvr_result_prop = NULL;
    DBP_CONTENT_PROPERTY ppvr_property[4]   = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_REQUEST request             = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT  result              = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_REQUEST_RESULT req_res      = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    ULONG prop_id_list[]                    = {EMD_PLANNER_PROP_PROGRAMID, EMD_PLANNER_PROP_EVENT_MEDIA};
    uint32_t query_length = 0;
    uint8_t where[512]    = {0};
    uint32_t indx = 0;
    VOD_PENDING_EVENT_INFO* vod_pending_info = NULL;

    #ifdef ENABLE_POSTER_STORAGE_IN_XTVFS
        const char* poster_url_path = "%http://127.0.0.1:80%";
    #else
        const char* poster_url_path = "%/mnt/db/Poster%";
    #endif
        const int IP_EVENT_TYPE_ABR_VOD = 2;

    /* reset the previous pending enteries list, if still available */
    ResetPendingEntriesInfo();

    req_res.request = &request;
    request.content_req_prop.num_props = sizeof(prop_id_list)/sizeof(ULONG);
    request.content_req_prop.prop_id_list = &prop_id_list[0];
    request.num_of_req_results = 2;

    request.filter_content.content_property = &ppvr_property[0];
    request.filter_content.num_of_properties = 0;
    request.filter_str = NULL;

    /* Response properties */
    req_res.result = &result;

    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT,
        TRUE, request.filter_content.num_of_properties);

    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_IP_EVENT_TYPE,
        IP_EVENT_TYPE_ABR_VOD, request.filter_content.num_of_properties);

    request.filter_str = &where[0];

    query_length = DBP_FormatContentQueryEx(PVRDB_DB_TYPE_PLANNER, &request.filter_content,
                                      (UBYTE *)SQL_EQUALS, (UBYTE *)SQL_AND, &where[query_length]);

    query_length += sprintf((char *)(&where[query_length]), SQL_AND);

    request.filter_content.num_of_properties = 0;

    DBP_UPDATE_CHAR_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_EVENT_MEDIA,
        poster_url_path, strlen(poster_url_path) , request.filter_content.num_of_properties);

    query_length += DBP_FormatContentQueryEx(PVRDB_DB_TYPE_PLANNER, &request.filter_content,
                                                  (UBYTE *)SQL_NOT_LIKE, (UBYTE *)SQL_AND, &where[query_length]);

    query_length += sprintf((char *)(&where[query_length]), SQL_AND);

    query_length += sprintf((char *)(&where[query_length]), "%s %s %s",
              DP_DB_GetPropertyName(PVRDB_DB_TYPE_PLANNER, EMD_PLANNER_PROP_EVENT_MEDIA), SQL_IS_NOT, SQL_INVALID);

    query_length += sprintf((char *)(&where[query_length]), SQL_AND);

    query_length += sprintf((char *)(&where[query_length]), "%s %s",
              DP_DB_GetPropertyName(PVRDB_DB_TYPE_PLANNER, EMD_PLANNER_PROP_EVENT_MEDIA), SQL_NOT_NULL);

    PVR_LOG_INFO1(("GetPendingPosterEventInfo:: SQL Query [%s]", &where[0]));

    if (DP_API_STATUS_NOT_OK == (sstatus = DBP_GetContentCountEx(&req_res)))
    {
        PVR_LOG_INFO1(("GetPendingPosterEventInfo:: DBP_GetContentCountEx failed...!!"));
    }
    else if (result.total_available_results == 0)
    {
        PVR_LOG_INFO1(("GetPendingPosterEventInfo:: No pending events found...!!"));
    }
    else if (NULL == (p_ppvr_result_prop = (DBP_CONTENT_RES_PROP_VALUE *) PVRMalloc(sizeof(DBP_CONTENT_RES_PROP_VALUE) * result.total_available_results * request.content_req_prop.num_props)))
    {
        PVR_LOG_INFO1(("GetPendingPosterEventInfo:: Memory Allocation Failed...!!"));
    }
    else if (NULL == (vod_pending_info = (VOD_PENDING_EVENT_INFO*) PVRMalloc(sizeof(VOD_PENDING_EVENT_INFO) * result.total_available_results)))
    {
        PVR_LOG_INFO1(("GetPendingPosterEventInfo:: Memory Allocation for VOD_PENDING_EVENT_INFO Failed...!!"));
    }
    else
    {
        for (indx = 0; indx < result.total_available_results; indx++)
        {
            p_ppvr_result_prop[(indx * request.content_req_prop.num_props)].integer_value = &vod_pending_info[indx].prog_id;
            p_ppvr_result_prop[(indx * request.content_req_prop.num_props) + 1].char_value.char_value = &vod_pending_info[indx].poster_url[0];
            p_ppvr_result_prop[(indx * request.content_req_prop.num_props) + 1].char_value.length = VOD_POSTER_URL_SIZE;
        }

        result.content_res_props = &p_ppvr_result_prop[0];

        if (DP_API_STATUS_NOT_OK == (sstatus = DBP_GetContent(&request, &result)))
        {
            PVR_LOG_INFO1(("GetPendingPosterEventInfo:: DBP_GetContent Failed...!!"));
        }
        else
        {
            g_vod_pending_poster_info.num_of_enteries = result.total_available_results;
            g_vod_pending_poster_info.num_of_enteries_processed = 0;
            g_vod_pending_poster_info.vod_pending_event_info = vod_pending_info;

            for (indx = 0; indx < result.total_available_results; indx++)
            {
                PVR_LOG_INFO1(("GetPendingPosterEventInfo:: idx %d prog_id %d poster_url %s",
                        indx, vod_pending_info[indx].prog_id, vod_pending_info[indx].poster_url));
            }
        }
    }

    if (p_ppvr_result_prop != NULL)
    {
        PVRFree(p_ppvr_result_prop);
        p_ppvr_result_prop = NULL;
    }

    if (sstatus != DP_API_STATUS_OK)
    {
        PVRFree(vod_pending_info);
        vod_pending_info = NULL;
    }
}

static VOD_PENDING_EVENT_INFO *GetNextPendingEntry(void)
{
    PVR_DECLARE_FUNCTION(("GetNextPendingEntry"));
    PVR_LOG_FN_ENTRY();

    if ((g_vod_pending_poster_info.num_of_enteries == 0) ||
       (g_vod_pending_poster_info.num_of_enteries == g_vod_pending_poster_info.num_of_enteries_processed))
    {
        return (NULL);
    }

    return (&g_vod_pending_poster_info.vod_pending_event_info[g_vod_pending_poster_info.num_of_enteries_processed]);
}

static void HandlePvrMode(void)
{
    uint32_t num_of_enteries = 0;
    bool is_request_sent = FALSE;
    VOD_PENDING_EVENT_INFO *vod_dld_event_info = NULL;
    SYSTEM_STATUS system_status;

    PVR_DECLARE_FUNCTION(("HandlePvrMode"));
    PVR_LOG_FN_ENTRY();

    if (GetConnectivityStatus() != VWS_NWM_CONN_STATUS_CONNECTED)
    {
        PVR_LOG_INFO1(("HandlePvrMode:: Box is in Disconnected mode, so ignoring pvr mode change notification...!!"));
    }
    else if (!IsBgSessionInProg())
    {
        /* 1. Get pending enteries for which poster needs to be downloaded.
            2. Start poster download if number of enteries are > 0.
        */
        GetPendingPosterEventInfo();

        num_of_enteries = GetNumOfPendingEnteries();

        if (num_of_enteries > 0)
        {
            vod_dld_event_info = GetNextPendingEntry();

            if (vod_dld_event_info != NULL)
            {
                system_status = DownloadPoster((uint8_t*)&vod_dld_event_info->prog_id, sizeof(vod_dld_event_info->prog_id),
                         vod_dld_event_info->poster_url, TRUE, &is_request_sent);

                if (system_status != SYSTEM_STATUS_OK)
                {
                    PVR_LOG_ERROR(("DownloadPoster failed, reseting pending event info list...!!"));
                    ResetPendingEntriesInfo();
                }
            }
        }
    }
    else
    {
        /* TODO: bg session is in progress, wait for bg session to get completed */
        /* start the timer and retry later */
    }
}

static void HandleConnectedStatus(void)
{
    uint32_t num_of_enteries = 0;
    bool is_request_sent = FALSE;
    VOD_PENDING_EVENT_INFO *vod_dld_event_info = NULL;
    SYSTEM_STATUS system_status;

    PVR_DECLARE_FUNCTION(("HandleConnectedStatus"));
    PVR_LOG_FN_ENTRY();

    if (GetPvrMode() != DVR_SYSTEM_MODE_PVR)
    {
        PVR_LOG_INFO1(("HandleConnectedStatus:: Box is in LIVE mode, so ignoring connected notifiction...!!"));
    }
    else if (!IsBgSessionInProg())
    {
        /* 1. Get enteries for which poster needs to be downloaded.
             2. Start poster download if number of enteries are > 0.
        */
        GetPendingPosterEventInfo();

        num_of_enteries = GetNumOfPendingEnteries();

        if (num_of_enteries > 0)
        {
            vod_dld_event_info = GetNextPendingEntry();

            if (vod_dld_event_info != NULL)
            {
                system_status = DownloadPoster((uint8_t*)&vod_dld_event_info->prog_id, sizeof(vod_dld_event_info->prog_id),
                         vod_dld_event_info->poster_url, TRUE, &is_request_sent);

                if (system_status != SYSTEM_STATUS_OK)
                {
                    PVR_LOG_ERROR(("DownloadPoster failed, reseting pending event info list...!!"));
                    ResetPendingEntriesInfo();
                }
            }
        }
    }
    else
    {
        /* TODO: bg session is in progress, wait for bg session to get completed */
        /* start the timer and retry later */
    }
}

/******************************************************************************
*  Function Name : CancelOnGoingReqs
******************************************************************************/
static void CancelOnGoingReqs(void)
{
    bool is_bg_session = FALSE;
    uint8_t idx = 0;

    PVR_DECLARE_FUNCTION(("CancelOnGoingReqs"));
    PVR_LOG_FN_ENTRY();

    for (; idx < MAX_VOD_POSTER_DLD_SESSIONS; idx++)
    {
        if ((g_vod_poster_dld_session[idx].session_state == SESSION_STATE_DLD_IN_PROGRESS) &&
            (g_vod_poster_dld_session[idx].http_session_handle != NULL))
        {
            if (OK != HTTPCLIENT_API_CancelDownload(g_vod_poster_dld_session[idx].http_session_handle))
            {
                PVR_LOG_INFO1(("HTTPCLIENT_API_CancelDownload failed...!!"));
            }
        }
    }
    /* Since box has moved to TLC or LIVE mode, reset the pending enteries info list as we will be
        initializing the pending event list and initiating the poster download once box is switched back to PVR or
        connected mode. */
    ResetPendingEntriesInfo();
}

/******************************************************************************
*  Function Name : ResetPosterURLinPlannerDB
******************************************************************************/
static SYSTEM_STATUS ResetPosterURLinPlannerDB(unsigned long prog_id)
{
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     filter_content_element;
    DBP_CONTENT_ELEMENT     update_content_element;
    DBP_CONTENT_PROPERTY    filter_prop = {0};
    DBP_CONTENT_PROPERTY    update_prop = {0};
    UBYTE  *url = "";
    LONG   url_len = strlen(url);

    PVR_DECLARE_FUNCTION(("ResetPosterURLinPlannerDB"));
    PVR_LOG_FN_ENTRY();

    /* Initialize the filter properties */
    filter_prop.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
    filter_prop.property_value.integer_value = prog_id;
    filter_content_element.num_of_properties = 1;
    filter_content_element.content_property = &filter_prop;

    /* Initialize the update properties */
    update_prop.pvr_property_id = EMD_PLANNER_PROP_EVENT_MEDIA;
    update_prop.property_value.char_value.char_value = url;
    update_prop.property_value.char_value.length = url_len;
    update_content_element.content_property = &update_prop;
    update_content_element.num_of_properties = 1;

    /* Update the Event Media by providing Program Id */
    status = DBP_UpdateContent(&filter_content_element, &update_content_element, 1);

    PVR_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
*  Function Name : HandleLiveMode
******************************************************************************/
static void HandleLiveMode(void)
{
    PVR_DECLARE_FUNCTION(("HandleLiveMode"));
    PVR_LOG_FN_ENTRY();

    /* Cancel all the ongoing requests */
    CancelOnGoingReqs();
}

/******************************************************************************
*  Function Name : HandleDisConnectedStatus
******************************************************************************/
static void HandleDisConnectedStatus(void)
{
    PVR_DECLARE_FUNCTION(("HandleDisConnectedStatus"));
    PVR_LOG_FN_ENTRY();

    /* Cancel all the ongoing requests */
    CancelOnGoingReqs();
}

/******************************************************************************
*  Function Name : PVR_VOD_HandlePVRModeChangeNotification
******************************************************************************/
/*!
*  \brief         This function will udpate the PVR mode.
*
*  \return        void
******************************************************************************/
void  PVR_VOD_HandlePVRModeChangeNotification(uint8_t *event_payload, uint32_t payload_size)
{
    ULONG new_mode = DVR_SYSTEM_MODE_NONE;

    PVR_DECLARE_FUNCTION(("PVR_VOD_HandlePVRModeChangeNotification"));
    PVR_LOG_FN_ENTRY();

    if ((event_payload == NULL) ||  (payload_size == 0))
    {
        PVR_LOG_ERROR(("Invalid parameters...!!"));
    }
    else if (event_payload != NULL)
    {
        new_mode = *((ULONG *)event_payload);

        PVR_LOG_INFO1(("PVR_VOD_HandlePVRModeChangeNotification: new_mode: [%d]", new_mode));

        SetPvrMode((DVR_SYSTEM_MODE)new_mode);

        if (GetPvrMode() == DVR_SYSTEM_MODE_PVR)
        {
            PVR_LOG_INFO1(("PVR_VOD_HandlePVRModeChangeNotification:System Moved to PVR Mode!!!"));
            HandlePvrMode();
        }
        else
        {
            PVR_LOG_INFO1(("System Moved to Zapper Mode!!!"));
            HandleLiveMode();
        }
    }
}

void  PVR_VOD_HandleConnectivityStatusNotification(uint8_t *event_payload, uint32_t payload_size)
{
    VWS_NWM_CONN_STATUS *conn_status = (VWS_NWM_CONN_STATUS*)event_payload;

    PVR_DECLARE_FUNCTION(("PVR_VOD_HandleConnectivityStatusNotification"));
    PVR_LOG_FN_ENTRY();

    if ((event_payload == NULL) ||  (payload_size == 0))
    {
        PVR_LOG_ERROR(("Invalid parameters...!!"));
    }
    else if (event_payload != NULL)
    {
        SetConnectivityStatus(*conn_status);

        switch (*conn_status) {

            case VWS_NWM_CONN_STATUS_CONNECTED:
            HandleConnectedStatus();
            break;

            case VWS_NWM_CONN_STATUS_DISCONNECTED:
            HandleDisConnectedStatus();
            break;

            default:
            break;
       }
    }
}
