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
*  Task/Module Name    :  Service Query Module                                *
*  File Name           :  dp_profile.c											  *
*  Author              :  Surendra Singh                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal Profile							  *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.47  $$Author:   surendras  $$Date:   Jul 19 2007 17:17:54  $*
*                                                                             *
******************************************************************************/

/* Core Includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apievent.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "apimodem.h"
#include "apirtc.h"
#include "apidld.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"
#include "service_common.h"

#include "http_api.h"
#include "http_api_async.h"
#include "http_client.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Girgit */
#include "gimtypes.h"

#ifdef ENABLE_SAFEC_LIB_SUPPORT
/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/* AppEngine Includes */
#include "cfg.h"
#include "appbase.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "appevent.h"
#include "istorage.h"
#include "dvbsim.h"
#include "favourites.h"
#include "onsim.h"
#include "blocked.h"
#include "autofav.h"
#include "states.h"
#include "profile.h"
#ifdef FEATURE_SKIPPED_SERVICE
#include "skippedservice.h"
#endif /* FEATURE_SKIPPED_SERVICE */
#include "servicequery.h"
#include "streamstate.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

#ifdef ENABLE_REF_API_SUPPORT
#include "vwss_sp.h"
#endif /* ENABLE_REF_API_SUPPORT */

/* For Logger */
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_PROFILE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*********************Internal macro definitions*****************************/
#define MAX_AVATAR_IMAGE_SIZE_ALLOWED   (262144) /* 256KB of max avatar files can be downloaded */
#define MAX_MEDIA_URI_LENGTH            (256)
#define CONTENT_LENGTH_HEADER           ("Content-Length:")
#define CONTENT_LENGTH_HEADER_LEN       (15)
#define MAX_HEADER_LEN                  (1024)
#define AVATAR_FILE_NAME_FORMAT         "%u.%s" /* <profile_id>.<extension> */
#define MAX_RETRY_COUNT                 (3)

#define DIRECTORY_PERMISSIONS           (0x0FFFU)
#define FILE_PERMISSIONS                ((mode_t)((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IXUSR | \
                                            (uint32_t)S_IRGRP | (uint32_t)S_IWGRP | (uint32_t)S_IXGRP | \
                                            (uint32_t)S_IROTH | (uint32_t)S_IXOTH ))

#define HTTP_STATUS_CODE_200            (200)
#define HTTP_STATUS_CODE_404            (404)
#define HTTP_STATUS_CODE_408            (408)
#define HTTP_STATUS_CODE_429            (429)
#define HTTP_STATUS_CODE_500            (500)
#define HTTP_STATUS_CODE_503            (503)
#define HTTP_STATUS_TIME_OUT_0          (0)

/* Input data for avatar media download request. */
typedef struct _AVATAR_REQUEST_INFO
{
    USHORT      profile_id;
    UBYTE       avatar_url[VWS_MAX_MEDIA_URI_LENGTH];
    BOOLEAN     is_retry;
} AVATAR_REQUEST_INFO;

/* Structure to store download info. */
typedef struct _AVATAR_MEDIA_INFO
{
    USHORT  profile_id;
    ULONG   content_length; /* File length */
    ULONG   offset;         /* offset on which chunk data receives */
    UBYTE   *file_data;     /* Buffer */
} AVATAR_DOWNLOAD_INFO;

/* Payload for avatar media download request. */
typedef struct _PROFILE_AVATAR_REQUEST_PAYLOAD
{
    AVATAR_REQUEST_INFO *req_info;
} PROFILE_AVATAR_REQUEST_PAYLOAD;

/* Payload for HTTP async response. */
typedef struct _PROFILE_AVATAR_ASYNC_RESPONSE
{
    HTTP_API_ASYNC_Event_t      event;               /* Async event type of HTTP response. */
    SYSTEM_STATUS               status;              /* Status of HTTP response. */
    HTTP_API_Handle_t           *http_session_hdl;   /* Session handle of HTTP. */
    ULONG                       user_data;           /* File information */
} PROFILE_AVATAR_ASYNC_RESPONSE;

/* Structure to store the session info. */
typedef struct _PROFILE_AVATAR_SESSION_INFO
{
    USHORT              profile_id;
    UBYTE               avatar_url[VWS_MAX_MEDIA_URI_LENGTH]; /* CDN url can be used when retry */
    HTTP_API_Handle_t   *http_session_hdl;                    /* HTTP session handle to cancel when parallel request received */
    UBYTE               retry_count;
} PROFILE_AVATAR_SESSION_INFO;

/**********************Static declaration section******************/
static PROFILE_AVATAR_SESSION_INFO f_download_req_info[EPGE_NV_MAX_NUM_USERS] = {0};

/*********************Internal functions definitions*****************************/
const char *GetFileNameExtension(const UBYTE *file_name);

static STATUS HandleAvatarMediaUpdateRequest(void *payload);

static void HandleHttpAsyncNotification(void *payload);

static void HttpAsyncNotificationForFileDownload(HTTP_API_Handle_t *session_handle,
                                HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status,void *user_data);

static size_t HttpHeaderCBForFileDownload(const char *buffer,
                                                    size_t size, size_t nitems, void *outstream);

static size_t HttpWriteCBForFileDownload(const char *buffer,
                                                    size_t size, size_t nitems, void *outstream);

static STATUS CreateAvatarMediaDirectory(void);

static STATUS WriteDataIntoFile(_in_ AVATAR_DOWNLOAD_INFO *media_info);

static BOOLEAN IsRetryAllowed(_in_ long http_code,
                                      _in_ HTTP_API_ASYNC_Event_t event);

static STATUS ResetExistingAvatarImage(_in_ USHORT profile_id);

static BOOLEAN IsRequestInProgress(_in_ USHORT profile_id,
                            _out_ HTTP_API_Handle_t **session_handle);

static void UpdateRequestInfo(_in_ AVATAR_REQUEST_INFO *req_info,
                                        _in_ HTTP_API_Handle_t *session_handle);

static STATUS GetRequestInfoIndex(_in_ USHORT profile_id,
                                            _out_ USHORT *request_index);

static void CleanupSessionInfo(_in_ HTTP_API_Handle_t *http_session_hdl,
                                         _in_ AVATAR_DOWNLOAD_INFO *media_info);

/*********************External functions definitions*****************************/
void ENGAPIProfileRegisterViewingTimeStatusHandler(
        _in_ ViewingTimeStatusClBk clbkFunc)
{
}

STATUS ENGAPIProfileGetViewingTimeStatus(_out_ USHORT *viewing_status)
{
    return ERROR;
}

STATUS ENGAPIProfileRefreshServiceList (_in_ LIST_REFRESH_MODE refresh_mode)
{
    return ERROR;
}

STATUS ENGAPIProfileUpdateAvatarImage(_in_ USHORT user_id, _in_ UBYTE *avatar_url)
{
    STATUS                          status = ERROR;
    PROFILE_AVATAR_REQUEST_PAYLOAD  req_payload = {0};

    EPGE_ENTRY_DBG(("ENGAPIProfileUpdateAvatarImage"));

    if ((user_id < EPGE_NV_MAX_NUM_USERS) && (avatar_url != NULL))
    {
        EPGE_DBG(("ENGAPIProfileUpdateAvatarImage: user_id[%d] avatar_url[%s]",
                user_id, avatar_url));

        req_payload.req_info = (AVATAR_REQUEST_INFO *)APIMalloc(
                                    sizeof(AVATAR_REQUEST_INFO));
        if (NULL != req_payload.req_info)
        {
            memzero_s(req_payload.req_info, sizeof(AVATAR_REQUEST_INFO));
            req_payload.req_info->profile_id = user_id;
            strcpy_s((char *)req_payload.req_info->avatar_url,
                    (rsize_t )VWS_MAX_MEDIA_URI_LENGTH,
                    (const char *)avatar_url);

            if (OK != (status = APISendSelfEvent(AP_EV_MISC_PROFILE_AVATAR_HTTP_REQUEST,
                            &req_payload, sizeof(req_payload))))
            {
                EPGE_ERROR_DBG(("Error in posting event to APP task, status:%d", status));
                APIFree(req_payload.req_info);
                req_payload.req_info = NULL;
            }
            else
            {
                EPGE_DBG(("ENGAPIProfileUpdateAvatarImage: status[%d]", status));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIProfileUpdateAvatarImage: "
                    "Failed to allocate memory for req_info"));
        }
    }
    EPGE_EXIT_DBG(("ENGAPIProfileUpdateAvatarImage"));
    return status;
}

STATUS PROFILE_UpdateSettings(void)
{
    return ERROR;
}

void PROFILE_HandleTimeAvailable(void)
{
}

STATUS PROFILE_Init(void)
{
    USHORT  loop_index = 0;

    memzero_s(&f_download_req_info, sizeof(f_download_req_info));
    for (; loop_index < EPGE_NV_MAX_NUM_USERS; loop_index ++)
    {
        f_download_req_info[loop_index].profile_id = ILLEGAL_USER_ID;
    }

    CreateAvatarMediaDirectory();
    return OK;
}

BOOLEAN PROFILE_IsProfileModeActive(void)
{
    return FALSE;
}

STATUS PROFILE_GetServiceListForActiveProfile(_out_ DVB_SERVICE_LIST *srv_list)
{
    return ERROR;
}

BOOLEAN PROFILE_FindServiceInActiveProfile(_in_ LOCATOR *serv_locator)
{
    return FALSE;
}

BOOLEAN PROFILE_IsProfileServiceListEnabled(void)
{
    return FALSE;
}

void PROFILE_ResetProfileServiceListToDefault(void)
{
}

void PROFILE_InitialiseUserInfo(BOOLEAN flush, ULONG source_mask)
{
}

STATUS PROFILE_CheckIfPseudoChIsInProfileServiceList(
        _in_ SERVICE_CHANNEL_NUM pseudo_ch, _in_ UBYTE fav_user_id,
        _out_ BOOLEAN *found)
{
    return ERROR;
}

BOOLEAN PROFILE_IsProfileServiceListSupported(_in_ UBYTE fav_user_id)
{
    return FALSE;
}

STATUS PROFILE_HandleStatusChange(_in_ ULONG event, _in_ void* payload)
{
    return FALSE;
}

STATUS PROFILE_RefreshProfileServiceListOnFTAUpdate(
        _out_ NVRAM_PROFILE_SERVICE_LIST* profile_serv_list,
        _out_ BOOLEAN *is_refreshed)
{
    return OK;
}

STATUS PROFILE_PutAllServiceLists(NVRAM_PROFILE_SERVICE_LIST *profile_serv_list)
{
    return OK;
}

STATUS PROFILE_Rollback(void)
{
    return OK;
}

STATUS PROFILE_RebuildONSProfileServiceListForNVRAM(
    NVRAM_PROFILE_SERVICE_LIST *profile_serv_list, BOOLEAN *is_rebuilt)
{
    return OK;
}

STATUS PROFILE_EventHandler(_in_ ULONG event, _in_ void *payload)
{
    STATUS status = OK;

    EPGE_DBG(("PROFILE_EventHandler: event:%x", event));

    switch (event)
    {
        case AP_EV_MISC_PROFILE_AVATAR_HTTP_REQUEST:
            HandleAvatarMediaUpdateRequest(payload);
            break;

        case AP_EV_MISC_PROFILE_AVATAR_HTTP_ASYNC_RESP_CB:
            HandleHttpAsyncNotification(payload);
            break;

        default:
            status = ERROR;
            EPGE_ERROR_DBG(("PROFILE_EventHandler: invalid event:%x received", event));
            break;
    }
    return status;
}

STATUS PROFILE_DeleteAvatarImage(_in_ UBYTE *avatar_filename)
{
    STATUS      status = ERROR;
    UBYTE       file_name[MAX_MEDIA_URI_LENGTH] = {0};
    int         file_status = 0;

    snprintf((char *)file_name, (size_t)MAX_MEDIA_URI_LENGTH,
            (const char *)"%s%s%s",
            AVATAR_MEDIA_URI_BASE_PATH, AVATAR_MEDIA_URI_FOLDER_PATH,
            avatar_filename);

    EPGE_DBG(("PROFILE_DeleteAvatarImage: file_name:%s to be deleted", file_name));

    file_status = unlink(file_name);
    if (file_status == 0)
    {
        status = OK;
    }
    else
    {
        /* Check if the failure is because of other then "file not present" */
        if (errno != ENOENT)
        {
            EPGE_ERROR_DBG(("unlink Failed status 0x%X, errno: 0x%x", file_status, errno));
        }
        else
        {
            EPGE_DBG(("Unlink Failed because the file is already deleted"));
            status = OK;
        }
    }
    EPGE_DBG(("PROFILE_DeleteAvatarImage: status:%d", status));
    return status;
}

const char *GetFileNameExtension(const UBYTE *file_name)
{
    const char *file_ext = strrchr((char *)file_name, '.');
    if ((NULL == file_ext) || (file_ext == (char *)file_name))
    {
        return "";
    }
    return (char *)(file_ext + 1); // +1 for skipping dot character
}

static STATUS HandleAvatarMediaUpdateRequest(void *payload)
{
    STATUS                          status = ERROR;
    PROFILE_AVATAR_REQUEST_PAYLOAD  *req_payload = (PROFILE_AVATAR_REQUEST_PAYLOAD *)payload;
    HTTP_API_Handle_t               *session_handle = NULL;
    AVATAR_DOWNLOAD_INFO            *media_info = NULL;

    /* Cancel the on-going http request for this profile if any. */
    if (IsRequestInProgress(req_payload->req_info->profile_id, &session_handle))
    {
        if (OK != HTTPCLIENT_CancelRequest(session_handle))
        {
            EPGE_ERROR_DBG(("HandleAvatarMediaUpdateRequest: Failed to cancel request"));
        }
    }

    /* Delete the existing Avatar image and reset NVRAM entry.
     * We shouldn't be showing old Avatar incase of download fails. */
    ResetExistingAvatarImage(req_payload->req_info->profile_id);

    media_info = (AVATAR_DOWNLOAD_INFO *)APIMalloc(
                                sizeof(AVATAR_DOWNLOAD_INFO));
    if (NULL != media_info)
    {
        memzero_s(media_info, sizeof(AVATAR_DOWNLOAD_INFO));

        media_info->profile_id = req_payload->req_info->profile_id;
        EPGE_DBG(("HandleAvatarMediaUpdateRequest: user_id:%d url:%s",
                media_info->profile_id, req_payload->req_info->avatar_url));

        status = HTTPCLIENT_SendAsyncRequest(req_payload->req_info->avatar_url,
                                        HttpAsyncNotificationForFileDownload,
                                        HttpWriteCBForFileDownload,
                                        HttpHeaderCBForFileDownload,
                                        APPENG_HTTP_REQUEST_METHOD_GET,
                                        (ULONG) media_info,
                                        NULL,
                                        (const USHORT)0U,
                                        &session_handle);
        EPGE_DBG(("HandleAvatarMediaUpdateRequest: status:%d session_handle:%x",
                    status, session_handle));
        UpdateRequestInfo(req_payload->req_info, session_handle);
        if (OK != status)
        {
            EPGE_ERROR_DBG(("HandleAvatarMediaUpdateRequest: Failed to download "
                    "avatar image, status:%d", status));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("HandleAvatarMediaUpdateRequest: Failed to allocate "
                "memory for media_info"));
    }
    APIFree(req_payload->req_info);
    req_payload->req_info = NULL;
    return status;
}

static void HandleHttpAsyncNotification(void *payload)
{
    PROFILE_AVATAR_ASYNC_RESPONSE   *async_payload = (PROFILE_AVATAR_ASYNC_RESPONSE *)payload;
    AVATAR_DOWNLOAD_INFO            *media_info = (AVATAR_DOWNLOAD_INFO *)async_payload->user_data;
    NVRAM_USER                      nv_user = {0};
    PROFILE_AVATAR_REQUEST_PAYLOAD  req_payload = {0};
    long                            http_code = 0U;
    BOOLEAN                         is_retry_required = FALSE;
    USHORT                          profile_id = media_info->profile_id;
    USHORT                          request_index = 0;

    EPGE_DBG(("HandleHttpAsyncNotification: status:0x%X event:%d session_handle:%p user_data:%p",
            async_payload->status, async_payload->event, async_payload->http_session_hdl, async_payload->user_data));

    if (OK != GetRequestInfoIndex(profile_id, &request_index))
    {
        EPGE_ERROR_DBG(("Failed to get request info"));
        CleanupSessionInfo(async_payload->http_session_hdl, media_info);
        return;
    }

    HTTP_API_GetInfo(async_payload->http_session_hdl, HTTP_API_INFO_RESPONSE_CODE, &http_code);

    is_retry_required = IsRetryAllowed(http_code, async_payload->event);
    EPGE_DBG(("HandleHttpAsyncNotification: is_retry_required:%d", is_retry_required));

    switch (async_payload->event)
    {
        case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
            switch (http_code)
            {
                case HTTP_STATUS_CODE_200:
                    if (OK == WriteDataIntoFile(media_info))
                    {
                        EPGE_DBG(("HandleHttpAsyncNotification: File write succeeded"));
                        /* Update profile file name in NVRAM */
                        if (OK == STORAGE_API_GetUser(&nv_user, profile_id))
                        {
                            snprintf((char *)nv_user.avatar_file_name,
                                (size_t)EPGE_NV_MAX_AVATAR_FILE_NAME,
                                AVATAR_FILE_NAME_FORMAT,
                                profile_id,
                                GetFileNameExtension(f_download_req_info[request_index].avatar_url));
                            EPGE_DBG(("HandleHttpAsyncNotification: updating avatar_url:%s",
                                    nv_user.avatar_file_name));

                            if (OK != STORAGE_API_PutUser(&nv_user, media_info->profile_id))
                            {
                                EPGE_ERROR_DBG(("HandleHttpAsyncNotification: Failed to update user info"));
                            }
                        }
                    }
                    break;

                case HTTP_STATUS_CODE_404:
                    EPGE_DBG(("HandleHttpAsyncNotification: File not found"));
                    break;

                default:
                    EPGE_DBG(("HandleHttpAsyncNotification: http_code:%d not handled", http_code));
                    break;
            }
            break;

        case HTTP_API_ASYNC_EVENT_ERROR:
            EPGE_ERROR_DBG(("HandleHttpAsyncNotification: download failed"));
            break;

        case HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED:
            EPGE_DBG(("HandleHttpAsyncNotification: download cancelled by user"));
            break;

        default:
            break;
    }

    CleanupSessionInfo(async_payload->http_session_hdl, media_info);

    if ((TRUE == is_retry_required) &&
        (f_download_req_info[request_index].retry_count < MAX_RETRY_COUNT))
    {
        /* Reset existing http session handle */
        f_download_req_info[request_index].http_session_hdl = NULL;

        req_payload.req_info = (AVATAR_REQUEST_INFO *)APIMalloc(
                                    sizeof(AVATAR_REQUEST_INFO));
        if (NULL != req_payload.req_info)
        {
            memzero_s(req_payload.req_info, sizeof(AVATAR_REQUEST_INFO));

            /* Doing retry for the request */
            req_payload.req_info->is_retry = TRUE;
            req_payload.req_info->profile_id = profile_id;
            strcpy_s((char *)req_payload.req_info->avatar_url,
                    (rsize_t )VWS_MAX_MEDIA_URI_LENGTH,
                    (const char *)f_download_req_info[request_index].avatar_url);

            HandleAvatarMediaUpdateRequest(&req_payload);
        }
        else
        {
            EPGE_ERROR_DBG(("HandleHttpAsyncNotification: "
                    "Failed to allocate memory for req_info"));
        }
    }
    else
    {
        /* Shouldn't reset profile info for cancelled event */
        if (HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED != async_payload->event)
        {
            /* Reset download req info */
            memzero_s(&f_download_req_info[request_index],
                sizeof(f_download_req_info[request_index]));
            f_download_req_info[request_index].profile_id = ILLEGAL_USER_ID;
        }
    }
}

static void HttpAsyncNotificationForFileDownload(HTTP_API_Handle_t *session_handle,
                                HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status,void *user_data)
{
    PROFILE_AVATAR_ASYNC_RESPONSE async_payload = {0};

    EPGE_DBG(("status:0x%X event:%d session_handle:%p user_data:%p",
            status, event, session_handle, user_data));

    async_payload.event = event;
    async_payload.status = status;
    async_payload.http_session_hdl = session_handle;
    async_payload.user_data = (ULONG )user_data;
    if (OK != APISendSelfEvent(AP_EV_MISC_PROFILE_AVATAR_HTTP_ASYNC_RESP_CB,
                    &async_payload, sizeof(async_payload)))
    {
        EPGE_ERROR_DBG(("Error in posting event to APP task"));
    }
}

static size_t HttpHeaderCBForFileDownload(const char *buffer,
                                                    size_t size, size_t nitems, void *outstream)
{
    AVATAR_DOWNLOAD_INFO   *media_info = (AVATAR_DOWNLOAD_INFO *)outstream;
    char                        *sub_string = NULL;

    EPGE_DBG(("buffer:%s outstream:%p size:%d nmemb:%d", buffer, outstream, size, nitems));

    /* Get content length to download */
    if (EOK == strstr_s((char *)buffer, (rsize_t)MAX_HEADER_LEN, (const char *)CONTENT_LENGTH_HEADER,
                    (rsize_t)CONTENT_LENGTH_HEADER_LEN, &sub_string))
    {
        media_info->content_length = (ULONG) atoi(sub_string + CONTENT_LENGTH_HEADER_LEN);
        EPGE_DBG(("content_length: %d", media_info->content_length));

        /* Added validation of max file size can be downloaded */
        if (media_info->content_length < MAX_AVATAR_IMAGE_SIZE_ALLOWED)
        {
            media_info->offset = 0;
            media_info->file_data = (UBYTE *) APIMalloc(media_info->content_length);
            if (NULL == media_info->file_data)
            {
                EPGE_ERROR_DBG(("Failed to allocate memory"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("content_length[%d] is exceeds limit[%d]",
                    media_info->content_length, MAX_AVATAR_IMAGE_SIZE_ALLOWED));
        }
    }
    return (size * nitems);
}

static size_t HttpWriteCBForFileDownload(const char *buffer,
                                                    size_t size, size_t nitems, void *outstream)
{
    AVATAR_DOWNLOAD_INFO   *media_info = (AVATAR_DOWNLOAD_INFO *)outstream;
    size_t                  written = (size * nitems);

    if ((NULL != media_info->file_data) &&
        ((media_info->offset + (size * nitems)) <= media_info->content_length))
    {
        memcpy_s((media_info->file_data + media_info->offset),
                (media_info->content_length - media_info->offset),
                buffer, (size * nitems));
        media_info->offset += (size * nitems);
    }
    else
    {
        written = 0;
        EPGE_ERROR_DBG(("HttpWriteCBForFileDownload: Data length exceeded,"
            " or media_info->file_data is NULL, offset[%d] content_length[%d]",
            media_info->offset, media_info->content_length));
    }

    EPGE_DBG(("written:%d size:%d nmemb:%d user_data:%p offset:%d",
                written, size, nitems, media_info, media_info->offset));
    return written;
}

static STATUS CreateAvatarMediaDirectory(void)
{
    int     fd = INVALID_FD;
    STATUS  status = ERROR;
    UBYTE   dir_path[MAX_AVATAR_MEDIA_URI_LEN + 1] = {0};

    EPGE_DBG(("CreateAvatarMediaDirectory"));

    snprintf((char *)dir_path,
                MAX_AVATAR_MEDIA_URI_LEN,
                "%s%s",
                AVATAR_MEDIA_URI_BASE_PATH,
                AVATAR_MEDIA_URI_FOLDER_PATH);

    if (INVALID_FD == mkdir(dir_path, DIRECTORY_PERMISSIONS) && errno != EEXIST)
    {
        EPGE_ERROR_DBG(("mkdir FAILED for %s (%s)", dir_path, strerror(errno)));
    }
    else
    {
        fd = open(dir_path, O_RDONLY);
        if (INVALID_FD == fd)
        {
            EPGE_ERROR_DBG(("open FAILED for %s (%s)", dir_path, strerror(errno)));
        }
        else if(INVALID_FD == fchmod(fd, FILE_PERMISSIONS))
        {
            EPGE_ERROR_DBG(("fchmod FAILED for %s (%s)", dir_path, strerror(errno)));
            /* Bypassing the error status here as writing to the file has to take care of it*/
            status = OK;
        }
        else
        {
            status = OK;
        }

        if (INVALID_FD != fd)
        {
            (void)close(fd);
        }
    }
    return(status);
}

static STATUS WriteDataIntoFile(_in_ AVATAR_DOWNLOAD_INFO *media_info)
{
    STATUS      status = ERROR;
    UBYTE       file_name[MAX_MEDIA_URI_LENGTH] = {0};
    ULONG       file_id = 0;
    USHORT      request_index = 0;
    BOOLEAN     reopen_required = FALSE;
    int         fd_to = INVALID_FD;
    int         bytes_written = 0;
    int         create_mode = O_CREAT;

    if (OK == GetRequestInfoIndex(media_info->profile_id, &request_index))
    {
        snprintf((char *)file_name, (size_t)MAX_MEDIA_URI_LENGTH,
                (const char *)"%s%s" AVATAR_FILE_NAME_FORMAT,
                AVATAR_MEDIA_URI_BASE_PATH, AVATAR_MEDIA_URI_FOLDER_PATH,
                media_info->profile_id,
                GetFileNameExtension(f_download_req_info[request_index].avatar_url));
        EPGE_DBG(("WriteDataIntoFile: file_name:%s to be stored", file_name));

#ifdef JFFS_USED
        create_mode = ConvertOpenFlags(O_CREAT);
#endif /* JFFS_USED */

        fd_to = open(file_name, (O_RDWR | create_mode | O_EXCL), FILE_PERMISSIONS);
        EPGE_DBG(("fd_to:%d errno:%d file_name:%s", fd_to, errno, file_name));
        if (fd_to >= 0)
        {
            bytes_written = write(fd_to, media_info->file_data, media_info->content_length);
            EPGE_DBG(("fd_to:%d bytes_written:%d content_length:%d",
                fd_to, bytes_written, media_info->content_length));
        }
        close(fd_to);
        fd_to = INVALID_FD;
        if (bytes_written > 0)
        {
            status = OK;
        }
    }
    EPGE_DBG(("WriteDataIntoFile: status:%d", status));
    return status;
}

/* Retry when 200 with partial data, timeout (0/408/429) and server error (500/503) */
static BOOLEAN IsRetryAllowed(_in_ long http_code,
                                      _in_ HTTP_API_ASYNC_Event_t event)
{
    BOOLEAN is_retry_allowed = FALSE;

    EPGE_DBG(("IsRetryAllowed: http_code:%d event:%d", http_code, event));

    switch(http_code)
    {
        case HTTP_STATUS_CODE_200:
            if ((event == HTTP_API_ASYNC_EVENT_ERROR) && (http_code == HTTP_STATUS_CODE_200))
            {
                is_retry_allowed = TRUE;
                EPGE_DBG(("IsRetryAllowed: Failure Case partial data, "
                    "request failed http_code:%d", http_code));
            }
            else
            {
                EPGE_DBG(("IsRetryAllowed: Success Case NO NEED to Try http_code:%d", http_code));
            }
            break;

        case HTTP_STATUS_TIME_OUT_0:
            /*Retry during timeout 408 or 0 which enhances the switching behavior */
            if (HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED == event)
            {
                is_retry_allowed = FALSE;
                EPGE_DBG(("IsRetryAllowed: Request cancelled by client. "
                    "no need to retry.... http_code 0"));
                break;
            }
            /* fall through without break */
        case HTTP_STATUS_CODE_500:
        case HTTP_STATUS_CODE_503:
        case HTTP_STATUS_CODE_429:
        case HTTP_STATUS_CODE_408:
            EPGE_DBG(("IsRetryAllowed: Allowing retry of request"));
            is_retry_allowed = TRUE;
            break;

        default:
            EPGE_DBG(("IsRetryAllowed: not retrying, http_code:%d", http_code));
            break;
    }
}

static STATUS ResetExistingAvatarImage(_in_ USHORT profile_id)
{
    STATUS      status = OK;
    NVRAM_USER  nv_user = {0};

    if (OK == STORAGE_API_GetUser(&nv_user, profile_id))
    {
        if ((EPGE_NV_MAX_AVATAR_FILE_NAME > 0) && (nv_user.avatar_file_name[0] != '\0'))
        {
            (void)PROFILE_DeleteAvatarImage(nv_user.avatar_file_name);
            memzero_s(nv_user.avatar_file_name, EPGE_NV_MAX_AVATAR_FILE_NAME);

            status = STORAGE_API_PutUser(&nv_user, profile_id);
        }
    }
    EPGE_DBG(("ResetExistingAvatarImage: status:%d", status));
    return status;
}

static BOOLEAN IsRequestInProgress(_in_ USHORT profile_id,
                                    _out_ HTTP_API_Handle_t **session_handle)
{
    BOOLEAN in_progress = FALSE;
    USHORT  loop_index = 0;

    for (; loop_index < EPGE_NV_MAX_NUM_USERS; loop_index ++)
    {
        if (f_download_req_info[loop_index].profile_id == profile_id)
        {
            if (NULL != f_download_req_info[loop_index].http_session_hdl)
            {
                *session_handle = f_download_req_info[loop_index].http_session_hdl;
                in_progress = TRUE;
            }
            else
            {
                EPGE_DBG(("IsRequestInProgress: retry request"));
            }
            break;
        }
    }
    EPGE_DBG(("IsRequestInProgress: in_progress:%d", in_progress));
    return in_progress;
}

static void UpdateRequestInfo(_in_ AVATAR_REQUEST_INFO *req_info,
                                        _in_ HTTP_API_Handle_t *session_handle)
{
    USHORT  loop_index = 0;
    BOOLEAN req_found = FALSE;

    /* Check for existing slot if any on-going for the profile */
    for (; loop_index < EPGE_NV_MAX_NUM_USERS; loop_index ++)
    {
        if (f_download_req_info[loop_index].profile_id == req_info->profile_id)
        {
            req_found = TRUE;
            break;
        }
    }

    /* Check for empty/free slot for fresh request */
    if (FALSE == req_found)
    {
        for (loop_index = 0; loop_index < EPGE_NV_MAX_NUM_USERS; loop_index ++)
        {
            if (f_download_req_info[loop_index].profile_id == ILLEGAL_USER_ID)
            {
                req_found = TRUE;
                break;
            }
        }
    }

    if (req_found)
    {
        f_download_req_info[loop_index].retry_count ++;
        f_download_req_info[loop_index].profile_id = req_info->profile_id;
        f_download_req_info[loop_index].http_session_hdl = session_handle;
        strcpy_s((char *)f_download_req_info[loop_index].avatar_url,
            (rsize_t )VWS_MAX_MEDIA_URI_LENGTH,
            (const char *)req_info->avatar_url);
        EPGE_DBG(("UpdateRequestInfo: profile_id:%d loop_index:%d retry_count:%d avatar_url:%s",
            req_info->profile_id, loop_index,
            f_download_req_info[loop_index].retry_count,
            f_download_req_info[loop_index].avatar_url));
    }
}

static STATUS GetRequestInfoIndex(_in_ USHORT profile_id,
                                            _out_ USHORT *request_index)
{
    STATUS  status = ERROR;
    USHORT  loop_index = 0;

    for (; loop_index < EPGE_NV_MAX_NUM_USERS; loop_index ++)
    {
        if (f_download_req_info[loop_index].profile_id == profile_id)
        {
            *request_index = loop_index;
            status = OK;
            break;
        }
    }
    return status;
}

static void CleanupSessionInfo(_in_ HTTP_API_Handle_t *http_session_hdl,
                                         _in_ AVATAR_DOWNLOAD_INFO *media_info)
{
    /* Destroy session created in HTTPCLIENT_SendAsyncRequest(). */
    if (NULL != http_session_hdl)
    {
        HTTP_API_SessionDestroy(http_session_hdl);
    }

    if (media_info != NULL)
    {
        if (NULL != media_info->file_data)
        {
            APIFree(media_info->file_data);
            media_info->file_data = NULL;
        }
        APIFree(media_info);
        media_info = NULL;
    }
}
