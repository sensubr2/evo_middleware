/*
Copyright (c) Cisco Systems, Inc. 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
Cisco and may not be used except in accordance with the terms
of the licence that you have entered into with Cisco.
Use of this material without an express licence from Cisco
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

 Scope: Implementation of Videoscape Web Service Client API
 ======
*/

/*########################## INCLUDE ######################*/

#include "fcntl.h"
#include "vwsc_api.h"
#include "vwsc_common.h"

#include "vwsc_util.h"
#include "vwsc_api_rest.h"
#include "vwsc_uhe_api.h"
#include "vwsc_config.h"
#include "vwsc_provisioning.h"
#include "vwsc_householdData.h"
#include "vwsc_sessionguard.h"
#include "string.h"
#include "systemconfig.h"

#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_thread.h"

#include "vgc_common.h"
#include "vgc_drm.h"
#include "vwss_api_types.h"
#include "vws_mem.h"
#include "csdsc.h"
#include "apicagen.h"

#include "vwsc_oauth.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#define VWSC_SG_THREAD_NAME   "VWSC_SG"
#define AUTH_CHALLENGE_LENGTH 16
#define MAX_AUTH_HEADER_LENGTH 1024
#define MAX_KEY_PARSE_STR_SIZE 15

#define AUTHORISATION_SCHEMA " cisco_vgdrm "
#define COOKIE_EXPIRY_SIZE 20
#define COOKIE_EXPIRY_STRING "Expires="
#define COOKIE_EXPIRY_STRING_LEN 8
#define COOKIE_EXPIRY_PREFIX_LEN 13

#define SG_VWS_TIMESTAMP "timestamp"
#define SG_VWS_SC "sc"
#define SG_VWS_LWCOOKIE  "lwCookie "
#define SG_VWS_RESPONSE "response"

extern VWSC_SG_Connection_t g_vwsc_sg_connection;

extern void VGDRM_Support_GetSACStatus(VGDRM_SAC_STATUS_INFO *sgw_sac_info);

VWSC_STATIC SYSTEM_STATUS SG_Get_Authentication_Response(const uint8_t* challenge, uint8_t **resp, uint32_t* resp_length);

VWSC_STATIC void SG_CreateAuthenticationHeader(char **auth_header_buffer);

VWSC_STATIC VWSC_Conn_params_t * SG_GetVWSC_Conn_Param (void);

VWSC_STATIC void SG_hex2bin (char *hex, uint8_t *buf, int len);

VWSC_STATIC void * SG_Task (void *p);

VWSC_STATIC SYSTEM_STATUS SG_CreateEventQueue(void);

VWSC_STATIC SYSTEM_STATUS SG_CreateTask(void);

VWSC_STATIC SYSTEM_STATUS SG_DestroyEventQueue(void);


VWSC_STATIC void SG_Handle_401_Response(void *payload_buffer, int32_t payload_size);
VWSC_STATIC SYSTEM_STATUS  SG_Handle_Retry_Request(void *payload_buffer,int32_t payload_size);



VWSC_STATIC void SG_Read_Header_Val(char *buffer,size_t buffer_size, const char *s_key,const char *s_end, char*outbuffer, size_t outbuffer_len);

SYSTEMUTIL_THR_Mutex_t g_vwsc_sg_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

VWSC_STATIC time_t f_sg_cmty_cookie_exp = 0;

VWSC_STATIC void SG_DeleteCmtyCookie(void);
VWSC_STATIC void SG_StoreCommunityCookie(const char *community_cookie);
VWSC_STATIC SYSTEM_STATUS SG_ParseExpiry(const char *community_cookie);
VWSC_STATIC SYSTEM_STATUS SG_ExpiryToSeconds(const char *date, time_t *time);

SYSTEMITC_API_QUEUE g_vwsc_sg_queue_handle;

#define VWSC_SG_TEMP_TIMESTAMPSIZE 16
#define VWSC_SG_TEMP_SELFCHALLEGE_SIZE 48
#define VWSC_SG_TEMP_LWCOOKIE_SIZE 256
#define VWSC_SG_TEMP_RESPONSE_SIZE 48
#define SG_COOKIE_STORAGE_PATH "/mnt/flash/cookies"
#define SG_CMTY_COOKIE_FILE_NAME SG_COOKIE_STORAGE_PATH"/CmtyCookie.txt"

/* Store Community Cookie in /mnt/flash */
VWSC_STATIC void SG_StoreCommunityCookie(const char *community_cookie)
{
    int filedes = -1;
    ssize_t bytes = 0;
    ssize_t size = strnlen_s(community_cookie, VWSC_MAX_CH_COOKIE_SIZE) + 1;
    SYSTEM_STATUS sys_status = VWS_STATUS_ERROR;

    sys_status = SG_ParseExpiry(community_cookie);
    if (VWS_STATUS_OK != sys_status)
    {
        VWSC_DIAG_LOG_ERROR(("Expiry Date parsing failed"));
        return;
    }

    /* Create cookies directory in /mnt/flash
     * Note: Can be return -1, if path aleady exists.
     * So not checking the return value. */
    mkdir(SG_COOKIE_STORAGE_PATH, S_IRWXU | S_IRWXG);

    /* Create cmty cookie file */
    filedes = open(SG_CMTY_COOKIE_FILE_NAME,
                   O_WRONLY | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
    if(filedes < 0)
    {
        VWSC_DIAG_LOG_ERROR(("File open failed"));
        return;
    }

    bytes = write(filedes, community_cookie, size);
    if (bytes != size)
    {
        VWSC_DIAG_LOG_ERROR(("write failed"));
    }
    close(filedes);
}

/* Retrieve Community Cookie in /mnt/flash */
VWSC_STATIC SYSTEM_STATUS SG_RetrieveCommunityCookie(char *community_cookie)
{
    int filedes = -1;
    ssize_t bytes = 0;
    SYSTEM_STATUS sys_status = VWS_STATUS_ERROR;

    VWSC_DIAG_LOG_FN_ENTRY(("SG_RetrieveCommunityCookie"));

    filedes = open(SG_CMTY_COOKIE_FILE_NAME, O_RDONLY);
    if(filedes < 0)
    {
        VWSC_DIAG_LOG_ERROR(("File open failed"));
        return sys_status;
    }

    memset_s((void *)community_cookie, VWSC_MAX_CH_COOKIE_SIZE, 0, VWSC_MAX_CH_COOKIE_SIZE);
    bytes = read(filedes, community_cookie, VWSC_MAX_CH_COOKIE_SIZE - 1);
    /* handle read failure */
    if (bytes < 0)
    {
        VWSC_DIAG_LOG_ERROR(("read failed"));
    }
    else{
      community_cookie[bytes] = '\0';
      if (bytes != strnlen_s(community_cookie, VWSC_MAX_CH_COOKIE_SIZE))
      {
          VWSC_DIAG_LOG_ERROR(("read failed: bytes = %d", bytes));
      }
      else
      {
          sys_status = SG_ParseExpiry(community_cookie);
      }
    }
    close(filedes);

    VWSC_DIAG_LOG_FN_EXIT(sys_status);
    return sys_status;
}

    /* Parse Expiry*/
VWSC_STATIC SYSTEM_STATUS SG_ParseExpiry(const char *community_cookie)
{
    char *temp = NULL;
    char expiry_date[COOKIE_EXPIRY_SIZE];
    time_t time = 0;
    SYSTEM_STATUS sys_status = VWS_STATUS_ERROR;

    VWSC_DIAG_LOG_INFO(("SG_ParseExpiry"));

    memset_s(expiry_date, COOKIE_EXPIRY_SIZE, 0, COOKIE_EXPIRY_SIZE);
    if((EOK == strstr_s(community_cookie, VWSC_MAX_CH_COOKIE_SIZE, COOKIE_EXPIRY_STRING, \
                        COOKIE_EXPIRY_STRING_LEN, &temp)) && (NULL != temp))
    {
        memcpy_s(expiry_date, (COOKIE_EXPIRY_SIZE - 1), temp+COOKIE_EXPIRY_PREFIX_LEN, \
                                                    (COOKIE_EXPIRY_SIZE - 1));
        VWSC_DIAG_LOG_INFO(("Community Cookie expiry_date = %s", expiry_date));

        if(VWS_STATUS_OK == SG_ExpiryToSeconds(expiry_date, &time))
        {
            f_sg_cmty_cookie_exp = time;
            if(FALSE == VWSC_SG_IsCmtyCookieExpired())
            {
                sys_status = VWS_STATUS_OK;
            }
        }
    }

    VWSC_DIAG_LOG_FN_EXIT(sys_status);
    return sys_status;
}

/* Converts Date & Time string into Seconds and returns
 * it if Success else returns 0/(-1) */
/* The expected date format is dd-Mon-yy HH:MM:SS(e.g. "28-May-21 04:52:01").
 * In case the date format is different, need to update Control String in
 * strptime() call accordingly. */
VWSC_STATIC SYSTEM_STATUS SG_ExpiryToSeconds(const char *date, time_t *time)
{
    struct tm storage={0,0,0,0,0,0,0,0,0};
    SYSTEM_STATUS sys_status = VWS_STATUS_ERROR;

    VWSC_DIAG_LOG_FN_ENTRY(("SG_ExpiryToSeconds"));

    if(strptime(date,"%d-%b-%y %H:%M:%S",&storage))
    {
        *time=mktime(&storage);
        if(*time == -1)
        {
            VWSC_DIAG_LOG_ERROR(("mktime() failed"));
        }
        else
        {
            sys_status = VWS_STATUS_OK;
        }
    }
    else
    {
         VWSC_DIAG_LOG_ERROR(("strptime() failed"));
    }

    VWSC_DIAG_LOG_FN_EXIT(sys_status);
    return sys_status;
}

/* Remove Community Cookie from NVRAM and reset Cache */
VWSC_STATIC void SG_DeleteCmtyCookie(void)
{
    int filedes = -1;

    /* Clear the contents of the file, how it works:
     * When you open a file with O_WRONLY & O_TRUNC flags it creates an empty
     * file for writing. If a file with the same name already exists, its
     * contents are erased and the file is treated as an empty new file.
     */
    memset_s(g_vwsc_sg_connection.sg_cookieinfo.cmty_cookie, VWSC_MAX_CH_COOKIE_SIZE, \
                                                         0, VWSC_MAX_CH_COOKIE_SIZE);
    f_sg_cmty_cookie_exp = 0;

    filedes = open(SG_CMTY_COOKIE_FILE_NAME, O_WRONLY | O_TRUNC);
    if(filedes < 0)
    {
        VWSC_DIAG_LOG_ERROR(("File open failed"));
    }
    else
    {
        close(filedes);
    }
}

/*******************************************************************************
 *
 *  Function Name : VWSC_SG_IsCmtyCookieExpired
 *  Description   : Validate the Community Cookie Expiry date with respect to
 *                  the Current date.
 *  Parameters    :
 *  Changes       :
 *  Returns       : TRUE - if Community Cookie is Expired.
 *                  FALSE - if Community Cookie is Valid.
 *
 ******************************************************************************/
BOOLEAN VWSC_SG_IsCmtyCookieExpired(void)
{
    BOOLEAN ret = FALSE;
    time_t current_time = time(NULL);

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_SG_IsCmtyCookieExpired"));

    if(current_time == -1)
    {
        VWSC_DIAG_LOG_ERROR(("Get Current Epoc time is failed"));
        return ret;
    }
    else
    {
        VWSC_DIAG_LOG_INFO(("currentTime : %d", current_time));
    }

    if(f_sg_cmty_cookie_exp < current_time)
    {
        VWSC_DIAG_LOG_INFO(("CmtyCookieExpired!"));

        SG_DeleteCmtyCookie();

        ret = TRUE;
    }

    VWSC_DIAG_LOG_FN_EXIT(ret);
    return ret;
}

/*******************************************************************************
 *  *
 *  Function Name : VWSC_SG_GetCmtyCookie
 *  Description   : Get Community Cookie from Cache
 *  Parameters    : cmty_cookie
 *  Changes       :
 *  Returns       : VWS_STATUS_OK - on success
 *                  VWS_STATUS_ERROR - on failure
 *
 *******************************************************************************/
SYSTEM_STATUS VWSC_SG_GetCmtyCookie(char *cmty_cookie)
{
    SYSTEM_STATUS sys_status = VWS_STATUS_ERROR;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_SG_GetCmtyCookie"));

    if((NULL != cmty_cookie) && \
       (strnlen_s(g_vwsc_sg_connection.sg_cookieinfo.cmty_cookie,VWSC_MAX_CH_COOKIE_SIZE) > 0))
    {
        memcpy_s(cmty_cookie, VWSC_MAX_CH_COOKIE_SIZE, \
             g_vwsc_sg_connection.sg_cookieinfo.cmty_cookie, \
             strnlen_s(g_vwsc_sg_connection.sg_cookieinfo.cmty_cookie,VWSC_MAX_CH_COOKIE_SIZE));

        sys_status =  VWS_STATUS_OK;
    }

    VWSC_DIAG_LOG_FN_EXIT(sys_status);
    return sys_status;
}
/*******************************************************************************
 *
 *  Function Name : VWSC_SG_Init
 *  Description   :  First this function creates an ITC queue and
                    then a task which operates on  this ITC queue.
 *                  Also retrieves the Community Cookie info from
 *                  FLASH and update in Cache.
 *  Parameters    :
 *  Changes       :
 *  Returns       : VWS_STATUS_OK - if component initialized succesfully.
 *                  VWS_STATUS_ERROR - otherwise.
 *
 ******************************************************************************/


SYSTEM_STATUS VWSC_SG_Init(void)
{
    char cmty_cookie[VWSC_MAX_CH_COOKIE_SIZE];
    uint32_t offset = 0;
    SYSTEM_STATUS sys_status = VWS_STATUS_ERROR;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_SG_Init"));

    sys_status = SG_CreateEventQueue();
    g_vwsc_sg_connection.auth_header = NULL;

    if(sys_status == VWS_STATUS_OK)
    {
        VWSC_DIAG_LOG_INFO(("VWS SG event Queue created"));
        sys_status = SG_CreateTask();
        if (VWS_STATUS_OK != sys_status)
        {
            VWSC_DIAG_LOG_FATAL(("SG_CreateTask : Failed"));
            SG_DestroyEventQueue();
        }
    }
    else
    {
         VWSC_DIAG_LOG_ERROR(("VWS SG event Queue Failed "));
    }

    /*Reset the SG communication Structure */
    memset_s(&g_vwsc_sg_connection, sizeof(g_vwsc_sg_connection), 0, sizeof(g_vwsc_sg_connection));

    if(VWS_STATUS_OK == SG_RetrieveCommunityCookie(cmty_cookie))
    {
        char * cmty_ptr = g_vwsc_sg_connection.sg_cookieinfo.cmty_cookie;

        offset += snprintf(cmty_ptr, VWSC_MAX_CH_COOKIE_SIZE-offset, "cookie: ");
        /* Move the pointer where we can copy the cmty=*/
        cmty_ptr = cmty_ptr+offset;

        /*Cmty Cookie */
        SG_Read_Header_Val(cmty_cookie,strnlen_s(cmty_cookie, VWSC_MAX_CH_COOKIE_SIZE) + 1, \
                           "Set-Cookie: ", ";",cmty_ptr,VWSC_MAX_CH_COOKIE_SIZE);
        VWSC_DIAG_LOG_INFO(("Cmty Cookie= %s;", g_vwsc_sg_connection.sg_cookieinfo.cmty_cookie));
    }
    VWSC_DIAG_LOG_FN_EXIT(sys_status);
    return sys_status;
}

/*******************************************************************************
 *
 *  Function Name : SG_DestroyEventQueue
 *  Description   : This function destoys the ITC message queue created for
 *                  interactions with SG Task, and terminates the ITC.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : VWS_STATUS_OK - if able to succesfully delete ITC message
 *                  queue created for SG Task communication.
 *                  VWS_STATUS_ERROR - in case of the failure.
 *
 ******************************************************************************/

SYSTEM_STATUS SG_DestroyEventQueue(void)
{
    SYSTEM_STATUS   ret_status = VWS_STATUS_ERROR;
    SYSTEM_STATUS   itc_status = SYSTEMITC_NOT_OK;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    itc_status = SYSTEMITC_API_DeleteEventQueue(&g_vwsc_sg_queue_handle);
    if (SYSTEMITC_OK == itc_status)
    {
        itc_status = SYSTEMITC_API_Term();
        if (SYSTEMITC_OK == itc_status)
        {
            ret_status = VWS_STATUS_OK;
        }
    }

    VWSC_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : CreateVWSSGEventQueue
 *  Description   : This function initializes SYSTEM-ITC component and creates
 *                  ITC message queue for interactions with VWSC_SG thread.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : VWS_STATUS_OK - if able to succesfully create ITC message
 *                  queue for VWS SG Task communication.
 *                  VWS_STATUS_ERROR - in case of the failure.
 *
 ******************************************************************************/
VWSC_STATIC SYSTEM_STATUS SG_CreateEventQueue(void)
{
    SYSTEM_STATUS   ret_status = VWS_STATUS_ERROR;
    SYSTEM_STATUS   itc_status = SYSTEMITC_NOT_OK;

    VWSC_DIAG_LOG_FN_ENTRY(__FUNCTION__);

    itc_status = SYSTEMITC_API_Init();
    if (SYSTEMITC_OK == itc_status)
    {
        itc_status = SYSTEMITC_API_CreateEventQueue(&g_vwsc_sg_queue_handle);
        if (SYSTEMITC_OK == itc_status)
        {
            ret_status = VWS_STATUS_OK;
        }
        else
        {
            SYSTEMITC_API_Term();

            VWSC_DIAG_LOG_ERROR(("SYSTEMITC_API_CreateEventQueue failed, "
                                "itc_status = 0x%X", itc_status));
        }
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("SYSTEMITC_API_Init failed, itc_status = 0x%X",itc_status));
    }

    VWSC_DIAG_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : VWS_SG_CreateTask
 *  Description   : This function initializes SYSTEMUTIL Thread module, Mandatory
 *                  thread parameters like STACKSIZE, PRIORITY
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : VWS_STATUS_OK - if VWS_SG Task is succesfully created.
 *                  VWS_STATUS_ERROR - incase of failure.
 *
 ******************************************************************************/
VWSC_STATIC SYSTEM_STATUS SG_CreateTask(void)
{
    SYSTEM_STATUS status    = VWS_STATUS_OK;
    SYSTEMUTIL_THR_Thread_t vwsc_sg_thread = SYSTEMUTIL_THR_INITIALIZER;
    /*     Thread Management    */

     VWSC_DIAG_LOG_FN_ENTRY(("SG_CreateTask()"));
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Init()))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Init() failed !"));
    }

    /* Thread initialization, from config file */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&vwsc_sg_thread,
                                                                           VWSC_DEFAULT_PATHNAME,
                                                                           VWSC_SG_THREAD_NAME)))
    {
        status =  VWS_STATUS_ERROR;
        VWSC_DIAG_LOG_ERROR(("ERROR in SYSTEMUTIL_THR_InitThreadParamFromConfigFile !!!"));
    }

    if(status == VWS_STATUS_OK)
    {
        VWSC_DIAG_LOG_INFO(("VWSC_SG Create Thread !!!"));
        /* Thread creation */
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Create(&vwsc_sg_thread,
                                                  VWSC_SG_THREAD_NAME,
                                                  SG_Task,
                                                  NULL,
                                                  NULL)))
        {
            status =  VWS_STATUS_ERROR;
            VWSC_DIAG_LOG_ERROR(("ERROR in SYSTEMUTIL_THR_Create !!!"));
        }
    }

    VWSC_DIAG_LOG_FN_EXIT(status);
    return (status);
}


/*******************************************************************************
 *
 *  Function Name : SG_Task
 *  Description   : VWSC Session Guard thread Handler
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
VWSC_STATIC void * SG_Task (void *p)
{
    uint32_t                       payload_size;                                  /**< data payload size */
    uintptr_t                      event = 0U;                                   /**< received event */
    SYSTEM_STATUS                  system_status;                                /**< system status */
    uint8_t                        payload_buffer[SYSTEMITC_API_MAX_PAYLOAD_SIZE]; /**< received message */
    size_t                         payload_size_64bit = 0;

    VWSC_DIAG_LOG_FN_ENTRY(("SG_Task()"));

    (void) p;
    while(true)
    {
        /* waiting for an event posted into the ITC queue */
        system_status = SYSTEMITC_API_PendEvent(&g_vwsc_sg_queue_handle,
                                              SYSTEMITC_API_PEND_FOREVER);

        if( !SYSTEM_STATUS_IS_OK(system_status) )
        {
            VWSC_DIAG_LOG_ERROR(("Error in  SYSTEMITC_API_PendEvent() !!"));
            continue;
        }

        payload_size_64bit = SYSTEMITC_API_MAX_PAYLOAD_SIZE;

        system_status = SYSTEMITC_API_ReadEvent(&g_vwsc_sg_queue_handle,
                                              &event,
                                              &payload_buffer,
                                              &payload_size_64bit);

        payload_size = (uint32_t)payload_size_64bit;

        if( !SYSTEM_STATUS_IS_OK(system_status) )
        {
            VWSC_DIAG_LOG_ERROR(("Failed to read event queue"));
            continue;
        }

        VWSC_DIAG_LOG_INFO(("SG_Task received payload_buffer %p,payload_size %d, event %d",payload_buffer,payload_size, event));

        switch(event)
        {
            case VWSC_SG_EVENT_UNAUTHORISE:
                SG_Handle_401_Response(payload_buffer,payload_size);
                break;

            case VWSG_SG_EVENT_RETRY_REQUEST:
                system_status = SG_Handle_Retry_Request(payload_buffer,payload_size);
                break;
            case VWSG_SG_EVENT_REDIRECT_REQUEST:
                system_status = SG_Handle_Retry_Request(payload_buffer,payload_size);
                break;
#ifdef CSDS_SUPPORT_ENABLED
            case VWSG_SG_EVENT_RETURN_PATH:
                system_status = CSDSC_HandleReturnPathStatus(payload_buffer, payload_size);
                break;

            case VWSG_SG_EVENT_HTTP_RESPONSE_WRITE_CB:
                system_status = CSDSC_HandleHttpResponse(payload_buffer, payload_size);
                break;

            case VWSG_SG_EVENT_HTTP_NOTIFY_CB:
                system_status = CSDSC_HandleDownloadComplete(payload_buffer, payload_size);
                break;

            case VWSG_SG_EVENT_CSDS_RETRY_EVENT:
                system_status = CSDSC_HandleRetryTimerExpiry();
                break;

            case VWSG_SG_EVENT_CSDS_REGISTER_CB:
                system_status = CSDSC_HandleRegister_Callback(payload_buffer, payload_size);
                break;

#endif /* CSDS_SUPPORT_ENABLED */

            case VWSG_SG_EVENT_OAUTH_HTTP_WRITE_CB:
                system_status = VWSC_OAUTH_HandleHttpWriteCb(payload_buffer, payload_size);
                break;

            case VWSG_SG_EVENT_OAUTH_HTTP_ASYNC_CB:
                system_status = VWSC_OAUTH_HandleHttpAsyncCb(payload_buffer, payload_size);
                break;

        default:
            VWSC_DIAG_LOG_ERROR(("Unknown message received: %d", event));
            break;
        }
        VWSC_DIAG_LOG_INFO(("SG_Task : event %u", event));
    }

    return NULL;
}

VWSC_STATIC void SG_Handle_401_Response(void *payload_buffer, int32_t payload_size)
{
    char  *auth_header = NULL;
    SYSTEM_STATUS status;
    VWSC_Conn_params_t *conn_params = NULL;
    VWSC_SG_Payload_Unauthorized_t *payload = (VWSC_SG_Payload_Unauthorized_t *)payload_buffer;

    VWSC_DIAG_LOG_FN_ENTRY(("SG_Handle_401_Response()"));

    VWSC_DIAG_LOG_INFO(("Handling VWSC_SG_EVENT_AUTHORISE: challenge[%s] is_oauth_request[%d] received",
        g_vwsc_sg_connection.sg_cookieinfo.challenge, payload->is_oauth_request));

    /* Get Authentication Response from drm and form the authorisation header.
     * Note: challenge won't be available incase of OAUTH Refresh token invalid.
     */
    if (g_vwsc_sg_connection.sg_cookieinfo.challenge[0] != 0)
    {
        SG_CreateAuthenticationHeader(&auth_header);
    }

    VWSC_SG_LOCK_MUTEX(&g_vwsc_sg_mutex)
    g_vwsc_sg_connection.auth_header = auth_header;
    VWSC_SG_UNLOCK_MUTEX(&g_vwsc_sg_mutex)

    /* Allow device_assertion flow for OAuth token exchange URL */
    if (VWSC_OAUTH_IsSGauthorizationViaOAUTH() || (VWSC_OAUTH_IsAuthorizationForTokenExchangeSupported() && payload->is_oauth_request))
    {
        /* Acquire acces token for the connection. Not interested on return status */
        status = VWSC_OAUTH_DeviceAssertion(payload->conn, payload->user_data);
        VWSC_DIAG_LOG_INFO(("Access Token requested, VWSC_OAUTH_DeviceAssertion status: %d", status));
    }
    else
    {
        /* Get the Connection Param */
        conn_params = SG_GetVWSC_Conn_Param();
        if(conn_params)
        {
            VWSC_DIAG_LOG_INFO((" SG_Handle_401_Response handling conn %p,Path %s\n",conn_params->conn,conn_params->vwsc_req_params.path));
            /*Resending the request with Auth Header */
            status = VWSC_Pass_Through_REST_Request(conn_params->conn,conn_params->vwsc_req_params.method,
                                                    conn_params->vwsc_req_params.path,conn_params->vwsc_req_params.query,
                                                    conn_params->vwsc_req_params.payload,
                                                    conn_params->vwsc_req_params.payload_len,
                                                    conn_params->vwsc_req_params.destination,
                                                    NULL, 0);
            if (!SYSTEM_STATUS_IS_OK(status))
            {
                 VWSC_DIAG_LOG_ERROR(("Failed to send VWSC_Pass_Through_REST_Request"));
            }
        }
        else
        {
            VWSC_DIAG_LOG_ERROR(("Failed to Get Connection Params"));
        }
    }

    return;
}

VWSC_STATIC SYSTEM_STATUS  SG_Handle_Retry_Request(void *payload_buffer,int32_t payload_size)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    VWSC_DIAG_LOG_FN_ENTRY(("SG_Handle_Retry_Request()"));
    VWSC_SG_Payload_Retry_t *retry_request = (VWSC_SG_Payload_Retry_t *)payload_buffer;
    VWSC_Conn_params_t *conn_param = retry_request->conn_param;
    VWSC_DIAG_LOG_INFO(("Handling VWSG_SG_EVENT_RETRY_REQUEST payload_buffer: %p payload_size: %d", payload_buffer, payload_size));
    if(conn_param)
    {
        /*Resending the request with Auth Header */
        status = VWSC_Pass_Through_REST_Request(conn_param->conn,conn_param->vwsc_req_params.method,
                                                conn_param->vwsc_req_params.path,conn_param->vwsc_req_params.query,
                                                conn_param->vwsc_req_params.payload,
                                                conn_param->vwsc_req_params.payload_len,
                                                conn_param->vwsc_req_params.destination,
                                                NULL, 0);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
             VWSC_DIAG_LOG_ERROR(("Failed to send VWSC_Pass_Through_REST_Request"));

        }
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("Failed to Get Connection Params"));
    }

    return status;
}


VWSC_STATIC void SG_CreateAuthenticationHeader(char **auth_header_buffer)

{

    uint8_t  bin_challenge[AUTH_CHALLENGE_LENGTH];
    uint8_t *resp = NULL;
    uint32_t resp_length = 0U;
    char *auth_header = NULL;
    SYSTEM_STATUS status = VWS_STATUS_OK;

    SYSTEMUTIL_CTX_Context    sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item      json_root = NULL;

    char timestamp[VWSC_SG_TEMP_TIMESTAMPSIZE];
    char sc[VWSC_SG_TEMP_SELFCHALLEGE_SIZE];
    char lw_cookie[VWSC_SG_TEMP_LWCOOKIE_SIZE];
    char reponse[VWSC_SG_TEMP_RESPONSE_SIZE];
    char challenge [VWSC_MAX_CHALLEGE_SIZE];

    VWSC_DIAG_LOG_FN_ENTRY(("SG_CreateAuthenticationHeader()"));

    memcpy_s(challenge, VWSC_MAX_CHALLEGE_SIZE,g_vwsc_sg_connection.sg_cookieinfo.challenge, VWSC_MAX_CHALLEGE_SIZE);

    SG_hex2bin(challenge, bin_challenge, AUTH_CHALLENGE_LENGTH*2);

    status = SG_Get_Authentication_Response(bin_challenge, &resp, &resp_length);

    if(status == VWS_STATUS_OK)
    {
        if((resp) && resp_length>0)
        {
            json_root = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                                       (const char *)resp);

            auth_header= (uint8_t *)VWS_calloc(MAX_AUTH_HEADER_LENGTH, 1);

            uint32_t offset = 0;
            /* Authorisation:*/
            offset += snprintf(auth_header+offset, MAX_AUTH_HEADER_LENGTH -offset, "Authorization:");
            /* cisco_vgdrm */
            offset += snprintf(auth_header+offset, MAX_AUTH_HEADER_LENGTH -offset, AUTHORISATION_SCHEMA);
             /* chCookie= */
            offset += snprintf(auth_header+offset, MAX_AUTH_HEADER_LENGTH -offset, "chCookie=\"%s\",",g_vwsc_sg_connection.sg_cookieinfo.ch_cookie);

            /*timestamp=*/
            if (VWSS_API_STATUS_OK !=  VWSS_UTIL_GetItemValueFromJSON(json_root, "timestamp",(void *)&timestamp))
            {
                VWSC_DIAG_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed.. Error in reading timestamp ."));
            }
            /*sc=*/
            offset += snprintf(auth_header+offset, MAX_AUTH_HEADER_LENGTH -offset, "timestamp=\"%s\",",timestamp);
            if (VWSS_API_STATUS_OK !=  VWSS_UTIL_GetItemValueFromJSON(json_root, "sc",(void *)&sc))
            {
                VWSC_DIAG_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed.. Error in reading sc ."));
            }

            offset += snprintf(auth_header+offset, MAX_AUTH_HEADER_LENGTH -offset, "sc=\"%s\",",sc);

            /*lwcookie */
            if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(json_root, "lwCookie",(void *)&lw_cookie))
            {
                VWSC_DIAG_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed.. Error in reading lw_cookie ."));
            }

            offset += snprintf(auth_header+offset, MAX_AUTH_HEADER_LENGTH -offset, "lwCookie=\"%s\",",lw_cookie);

           /*reponse */
            if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(json_root, "response",(void *)&reponse))
            {
                VWSC_DIAG_LOG_ERROR(("VWSS_UTIL_InitSystemUtilJson Failed.. Error in reading reponse ."));
            }

            offset += snprintf(auth_header+offset, MAX_AUTH_HEADER_LENGTH -offset, "response=\"%s\"",reponse);

            VWSC_DIAG_LOG_INFO(("Auth Header -> %s",auth_header));
            *auth_header_buffer = auth_header;
            VWS_free(resp);
            /* Destroy JSON items */
            SYSTEMUTIL_JSON_Item_Delete(json_root);
            VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);
        }
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("get_authentication_response Failed.Not able to get Auth Header"));
    }

    return;

}

VWSC_STATIC void SG_hex2bin (char *hex, uint8_t *buf, int len)/*len should be even!!*/
{
    uint32_t i, j;
    uint8_t d;

    j = 0U;
    for (i = 0U; i < (uint32_t)len; i += 2U)
    {
        d = 0U;

        if ((hex[i] >= 'a') && (hex[i] <= 'f')){
            d |= ((uint8_t)hex[i] - (uint8_t)'a') + 10U;
        }
        else
        {
            if ((hex[i] >= 'A') && (hex[i] <= 'F')){
                d |= ((uint8_t)hex[i] - (uint8_t)'A') + 10U;
            }
            else
            {
                if ((hex[i] >= '0') &&(hex[i] <= '9')){
                    d |= ((uint8_t)hex[i] - (uint8_t)'0');
                }
            }
        }

        d = (uint8_t)((uint32_t)d<<4U);/* first convert to uint32_t in order to remove warning */

        if ((hex[i + 1U] >= 'a') && (hex[i + 1U] <= 'f'))
        {
            d |= ((uint8_t)hex[i + 1U] - (uint8_t)'a') + 10U;
        }
        else
        {
            if ((hex[i + 1U] >= 'A') && (hex[i + 1U] <= 'F')){
                d |= ((uint8_t)hex[i + 1U] - (uint8_t)'A') + 10U;
            }
            else
            {
                if ((hex[i + 1U] >= '0') && (hex[i + 1U] <= '9')){
                    d |= ((uint8_t)hex[i + 1U] - (uint8_t)'0');
                }
            }
        }

        buf[j++] = d;
    }
}

VWSC_STATIC SYSTEM_STATUS SG_Get_Authentication_Response(const uint8_t* challenge, uint8_t **resp, uint32_t* resp_length)
    {
        VGC_DRM_HANDLE obj_handle = VGC_DRM_INVALID_OBJECT_HANDLE;
        uint32_t local_resp_length;
        uint8_t *local_resp;
        SYSTEM_STATUS status = VWS_STATUS_OK;
        VGDRM_SAC_STATUS_INFO sac_status;

        VWSC_DIAG_LOG_FN_ENTRY(("SG_Get_Authentication_Response()"));

        *resp_length = 0;
        *resp = NULL;

        memset(&sac_status,0,sizeof(VGDRM_SAC_STATUS_INFO));

        VGDRM_Support_GetSACStatus(&sac_status);

        VWSC_DIAG_LOG_INFO(("SG_Get_Authentication_Response %d" ,sac_status.sac_error_type));
        if(sac_status.sac_error_type == VGDRM_SAC_STATUS_OK)
        {
            /*assume VGDRM is activate at this point*/
            if(VGC_DRM_Session_CreateObject (&obj_handle) != VGC_DRM_STATUS_OK) {
                VWSC_DIAG_LOG_ERROR(("VGC_DRM_Session_CreateObject failed"));
            }
            else
            {
                if (VGC_DRM_Session_JoinRunningSession (obj_handle, VGC_DEFAULT_AUTHENTICATION_URL_TYPE)!=VGC_DRM_STATUS_OK){
                      VWSC_DIAG_LOG_INFO(("VGC_DRM_Session_JoinRunningSession failed" ));
                      status = VWS_STATUS_ERROR;
                }
                else if(VGC_DRM_Session_GetAuthenticationResponseLength(obj_handle, &local_resp_length) != VGC_DRM_STATUS_OK) {
                      VWSC_DIAG_LOG_ERROR(("VGC_DRM_Session_GetAuthenticationResponseLength failed"));
                      status = VWS_STATUS_ERROR;

                }
                else
                {
                    VWSC_DIAG_LOG_INFO(("VGC_DRM_Session_GetAuthenticationResponseLength returned length %d", local_resp_length));
                    local_resp = (uint8_t *)VWS_calloc(local_resp_length, 1);

                    if(!local_resp) {
                           VWSC_DIAG_LOG_ERROR(("failed to alloc %d bytes", local_resp_length));
                           status = VWS_STATUS_ERROR;
                    }
                    else
                    {
                        if (VGC_DRM_Session_GetAuthenticationResponse(obj_handle,
                             VGC_DRM_AUTHENTICATION_FORMAT_TYPE_JSON,
                             challenge,
                             local_resp,
                             local_resp_length) != VGC_DRM_STATUS_OK) {
                             VWSC_DIAG_LOG_ERROR(("VGC_DRM_Session_GetAuthenticationResponse failed"));
                             status = VWS_STATUS_ERROR;
                        }
                        else
                        {
                            *resp_length = local_resp_length;
                            *resp = local_resp;
                             VWSC_DIAG_LOG_INFO(("VGC_DRM_Session_GetAuthenticationResponse return resp = %s", local_resp));
                        }
                    }
                }
                if (obj_handle != VGC_DRM_INVALID_OBJECT_HANDLE) {
                    (void)VGC_DRM_Session_DestroyObject(obj_handle);
                }
            }
       }
       return status;
}

VWSC_STATIC VWSC_Conn_params_t * SG_GetVWSC_Conn_Param (void)
{
   VWSC_Conn_params_t *conn_params=NULL;
   VWSC_Connection_t *un_auth_conn = g_vwsc_sg_connection.un_auth_conn;
   uint32_t i;

   VWSC_DIAG_LOG_FN_ENTRY(("SG_GetVWSC_Conn_Param()"));
   for(i=0;i<VWSC_MAX_CONCURRENT_CONNECTION; i++)
   {
       if(un_auth_conn == g_vwsc_sg_connection.conn_param[i].conn)
       {
          conn_params=&g_vwsc_sg_connection.conn_param[i];
       }
   }
    VWSC_DIAG_LOG_INFO((" SG_GetVWSC_Conn_Param %p \n",conn_params));
    return conn_params;

}

/*******************************************************************************
 *
 *  Function Name : VWSC_SG_ParseHeader
 *  Description   : parses the header for WWW-Authenticate,Set-Cookie:

 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void VWSC_SG_ParseHeader(char *buffer,VWSC_Conn_params_t *conn_param,size_t size)
{
    char* start = NULL;
    uint32_t offset = 0;

    VWSC_DIAG_LOG_FN_ENTRY(("VWSC_SG_ParseHeader()"));

    /* To aviod any SafeC warnings */
    if(size > MAX_WWWAUTHENTICATE_HEADER_SIZE)
    {
        if((EOK == strstr_s(buffer,size, WWWAUTHENTICATE_HEADER,MAX_WWWAUTHENTICATE_HEADER_SIZE,&start) )
                  &&(start != NULL) && conn_param->need_to_authorise)
        {
            /*Read  Chanllege*/
            SG_Read_Header_Val(buffer,size,"ch=\"", "\",",g_vwsc_sg_connection.sg_cookieinfo.challenge,VWSC_MAX_CHALLEGE_SIZE);
            /*Read ch Cookie */
            SG_Read_Header_Val(buffer,size,"chCookie=\"", "\"",g_vwsc_sg_connection.sg_cookieinfo.ch_cookie,VWSC_MAX_CH_COOKIE_SIZE);
        }
        else if((EOK == strstr_s(buffer,size, SETCOOKIE_HEADER,MAX_SETCOOKIE_HEADER_SIZE,&start) )
                  &&(start != NULL) && (!conn_param->need_to_authorise))
        {
            char * sg_ptr = g_vwsc_sg_connection.sg_cookieinfo.sg_cookie;

            VWSC_DIAG_LOG_INFO(("SETCOOKIE_HEADER header = %s", buffer));

            offset += snprintf(sg_ptr, VWSC_MAX_SG_COOKIE_SIZE-offset, "cookie: ");
            /* Move the pointer where we can copy the SgSession=*/
            sg_ptr = sg_ptr+offset;

            /*SG Cookies */
            SG_Read_Header_Val(buffer,size,"Set-Cookie: ", ";",sg_ptr,VWSC_MAX_SG_COOKIE_SIZE);
            VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_HeaderCallback-> SgSession= %s;", g_vwsc_sg_connection.sg_cookieinfo.sg_cookie));
        }

        start = NULL;
        if(EOK == strstr_s(buffer, size, CMTYCOOKIE_HEADER, MAX_SETCOOKIE_HEADER_SIZE, &start) && start != NULL)
        {
            /* Store Community Cookie in FLASH & Cache if Community Cookie is expired/updated */
            char * cmty_ptr = g_vwsc_sg_connection.sg_cookieinfo.cmty_cookie;

            VWSC_DIAG_LOG_INFO(("SETCOOKIE_HEADER header = %s", buffer));

            offset += snprintf(cmty_ptr, VWSC_MAX_CH_COOKIE_SIZE-offset, "cookie: ");
            /* Move the pointer where we can copy the Community Cookie=*/
            cmty_ptr = cmty_ptr+offset;

            /* Community Cookie */
            if(size > VWSC_MAX_CH_COOKIE_SIZE)
            {
                VWSC_DIAG_LOG_ERROR(("Recieved Cookie size[%d] is greater than the Max. Size", size));
            }
            else
            {
                SG_Read_Header_Val(buffer,size,"Set-Cookie: ", ";",cmty_ptr,VWSC_MAX_CH_COOKIE_SIZE);
                VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_HeaderCallback-> Cmty_cookie %s;", g_vwsc_sg_connection.sg_cookieinfo.cmty_cookie));
                SG_StoreCommunityCookie(buffer);
            }
        }

        start = NULL;
        if(EOK == strstr_s(buffer,size, WSBCOOKIE_HEADER,MAX_SETCOOKIE_HEADER_SIZE,&start))
        {
            if(start != NULL)
            {
                char * sg_ptr = g_vwsc_sg_connection.sg_cookieinfo.wsb_cookie;

                VWSC_DIAG_LOG_INFO(("SETCOOKIE_HEADER header = %s", buffer));

                offset += snprintf(sg_ptr, VWSC_MAX_SG_COOKIE_SIZE-offset, "cookie: ");
                /* Move the pointer where we can copy the WsbSession=*/
                sg_ptr = sg_ptr+offset;

                /*SG Cookies */
                SG_Read_Header_Val(buffer,size,"Set-Cookie: ", ";",sg_ptr,VWSC_MAX_SG_COOKIE_SIZE);
                VWSC_DIAG_LOG_INFO(("VWSC_HTTP_API_HeaderCallback-> wsb_cookie  %s;", g_vwsc_sg_connection.sg_cookieinfo.wsb_cookie));
            }
        }
    }
    return;

}

VWSC_STATIC void SG_Read_Header_Val(char *buffer,size_t buffer_size ,const char *s_key,const char *s_end, char*outbuffer, size_t outbuffer_len)
{

    char* start = NULL;
    char* end   = NULL;
    int len=0;
    if(EOK == strstr_s(buffer,buffer_size, s_key,
                       strnlen_s(s_key,MAX_KEY_PARSE_STR_SIZE),
                       &start))
    {
        start += strnlen_s(s_key,MAX_KEY_PARSE_STR_SIZE);

        if(EOK == strstr_s((const char*)start,buffer_size,s_end,
                    strnlen_s(s_end,MAX_KEY_PARSE_STR_SIZE), &end))
        {
            len = end-start;
            if(len < outbuffer_len)
            {
                memcpy_s(outbuffer,outbuffer_len,start,len);
                outbuffer[len] ='\0';
            }
            else
            {
                VWSC_DIAG_LOG_ERROR(("SG_Read_Header_Val  Buffer size not sufficient to handle header header_size[%d] buffer_size[%d]\n", len, outbuffer_len));
            }
        }
        else
        {
            VWSC_DIAG_LOG_ERROR(("SG_Read_Header_Val  parsing header Failed"));
        }
    }
    else
    {
        VWSC_DIAG_LOG_ERROR(("SG_Read_Header_Val  parsing header Failed"));
    }
    VWSC_DIAG_LOG_INFO(("read_header_val %s, Header Value %s ",s_key,outbuffer ));
    return;
}

/*******************************************************************************
 *
 *  Function Name : VWSC_SG_Get_FreeConnParam
 *  Description   : Gets the Free Conn Param

 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

VWSC_Conn_params_t * VWSC_SG_Get_FreeConnParam(void)
{
    VWSC_Conn_params_t *conn_param =NULL;
    uint32_t i=0;

    for(i=0;i<VWSC_MAX_CONCURRENT_CONNECTION;i++)
    {
        if(!g_vwsc_sg_connection.conn_param[i].conn)
        {
            conn_param = &(g_vwsc_sg_connection.conn_param[i]);
        }
    }

    return conn_param;
}

/*******************************************************************************
 *
 *  Function Name : VWSC_SG_Find_ConnParam
 *  Description   : Finds the  Conn Param

 *  Parameters    : conn handle
 *  Changes       :
 *  Returns       : conn_param
 *
 ******************************************************************************/


VWSC_Conn_params_t * VWSC_SG_Find_ConnParam(VWSC_Connection_t *conn)
{
    VWSC_Conn_params_t *conn_param =NULL;
    uint32_t i=0;

    for(i=0;i<VWSC_MAX_CONCURRENT_CONNECTION;i++)
    {
        if(g_vwsc_sg_connection.conn_param[i].conn == conn)
        {
            conn_param = &(g_vwsc_sg_connection.conn_param[i]);
        }
    }

    return conn_param;
}

/*******************************************************************************
 *
 *  Function Name : VWSC_SG_Release_ConnParam
 *  Description   : Releases the Connection Param
 *  Parameters    : conn_param
 *  Changes       :
 *  Returns       : VWS_STATUS_OK - on success
                    VWS_STATUS_ERROR - on failure
 *
 ******************************************************************************/
SYSTEM_STATUS VWSC_SG_Release_ConnParam(VWSC_Conn_params_t *conn_param)
{
    SYSTEM_STATUS sys_status = VWS_STATUS_ERROR;
    uint32_t i=0;

    for(i=0;i<VWSC_MAX_CONCURRENT_CONNECTION;i++)
    {
        if(&(g_vwsc_sg_connection.conn_param[i]) == conn_param)
        {
            /*Free the Cached Conn_param will reset the all params*/
            memset_s(conn_param,sizeof(VWSC_Conn_params_t),0,sizeof(VWSC_Conn_params_t));
            /*At this point will reset the tries to 0 */
            conn_param->resent_authRequest = false;
            conn_param->conn = NULL;
            sys_status = VWS_STATUS_OK;
        }
    }

    return sys_status;
}

/*******************************************************************************
 *
 *  Function Name : VWSC_SG_Cache_Request_Params
 *  Description   : Finds the  Conn Param

 *  Parameters    : Request params and conn_param
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

void VWSC_SG_Cache_Request_Params(VWSC_Conn_params_t *conn_param,
                                                   int32_t destination,const char* method,
                                                   const char* path,const char *payload,
                                                   size_t payload_len,const char* query,
                                                   const char *url_buf,uint32_t url_len)
{
    conn_param->vwsc_req_params.destination = destination;
    conn_param->vwsc_req_params.path = path;
    conn_param->vwsc_req_params.payload = payload;
    conn_param->vwsc_req_params.payload_len = payload_len;
    conn_param->vwsc_req_params.query = query;
    if (method)
    {
        strncpy_s(conn_param->vwsc_req_params.method, VWSC_MAX_METHOD_LEN,
            method, strnlen_s(method, VWSC_MAX_METHOD_LEN - 1));
    }

    if(url_buf)
    {
        strncpy_s(conn_param->vwsc_req_params.urlbuf, VWS_MAX_URI_LEN,
            url_buf, url_len);
        conn_param->vwsc_req_params.url_len = url_len;
    }
    return;
}

void VWSC_SG_ResetCookie(void)
{
    memset_s(g_vwsc_sg_connection.sg_cookieinfo.sg_cookie, VWSC_MAX_SG_COOKIE_SIZE, 0, VWSC_MAX_SG_COOKIE_SIZE);
    memset_s(g_vwsc_sg_connection.sg_cookieinfo.ch_cookie, VWSC_MAX_CH_COOKIE_SIZE, 0, VWSC_MAX_CH_COOKIE_SIZE);
    memset_s(g_vwsc_sg_connection.sg_cookieinfo.challenge, VWSC_MAX_CHALLEGE_SIZE, 0, VWSC_MAX_CHALLEGE_SIZE);
}

