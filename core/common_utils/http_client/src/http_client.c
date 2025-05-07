/******************************************************************************
*           Copyright (c) 2016       : Cisco                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Http Client                                         *
*  Task/Module Name    :  Engine interface for HTTP CLIENT Module             *
*  File Name           :  http_client.c                                       *
*  Author              :                                                      *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with HTTP request/responses       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*  Last Modification                                                          *
*  -------------------------------------------------------                    *
*  $Revision:     $$Author:   $$Date:     $                                   *
*                                                                             *
******************************************************************************/

#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "apitype.h"

/* Middleware specific headers */
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apidbm.h"
#include "apidld.h"
#include "apidlddg.h"

/* CMC */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_json.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemutil_xml.h"
#include "content_util.h"
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"

/*For Logger*/
#if (defined _DEBUG  || defined WIN32)
    #define HTTPCLIENT_DBG(params) printf params; printf("\n");
    #define HTTPCLIENT_ENTRY_DBG(params)  printf params; printf("\n");
    #define HTTPCLIENT_ERROR_DBG(params) printf params; printf("\n");
    #define HTTPCLIENT_EXIT_DBG(params) printf params; printf("\n");
#else
    #define HTTPCLIENT_ENTRY_DBG(params)
    #define HTTPCLIENT_DBG(params)
    #define HTTPCLIENT_ERROR_DBG(params)
    #define HTTPCLIENT_EXIT_DBG(params)
#endif


#define INT_DEFAULT_HTTP_TIMEOUT     (60U)         /* Default HTTP Timeout for Http Client Request */
#define JSON_RESPONSE_FORMAT_STR     "json"        /* response format string for JSON */

/* HTTP init levels. */
typedef enum _http_init_level
{
    HTTP_INIT_LEVEL_NONE,            /* Undefined HTTP init level. */
    HTTP_INIT_LEVEL_API,             /* HTTP init level for API initialization. */
    HTTP_INIT_LEVEL_ASYNC_API        /* HTTP init level for Async API initialization. */
}HTTP_INIT_LEVEL;

/* HTTP header types */
typedef enum _http_header_type
{
    HTTP_HEADER_ACCEPT,            /* Http Client header type for Accept header */
    HTTP_HEADER_CONTENT_TYPE,      /* Http Client header type for Content types. */
    HTTP_HEADER_EXPECT,            /* Http Client header type for expect header. */
    HTTP_HEADER_SOURCE_TYPE,       /* Http Client header type for Source type. */
    HTTP_HEADER_INVALID,           /* Invalid Http Client header type. */
    HTTP_HEADER_MAX = HTTP_HEADER_INVALID /* Maximum value of Http Client header types. */
}HTTP_HEADER_TYPE;

/* HTTP header list */
typedef enum _ppsc_http_header_list
{
    HTTP_GET_HEADER_LIST,          /* Http Client header list for Get method */
    /* HTTP header list for POST, PUT and DELETE can be added in future */
    HTTP_MAX_HEADER_LIST           /* Maximum value of Http Client header list. */
}HTTP_HEADER_LIST;

/* HTTP Response data types. */
typedef enum _response_data_type
{
    RESPONSE_DATA_TYPE_HEADER,            /* HTTP response data type for header */
    RESPONSE_DATA_TYPE_BODY               /* HTTP response data type for body */
}RESPONSE_DATA_TYPE;

static uint32_t f_http_max_parralel_requests = 0;
HTTP_API_ASYNC_Handle_t *g_http_client_async_queue_hdl = NULL;
/* As of now only the GET request method implemented in Http client. */
static HTTP_API_Slist_t *f_http_header_list[HTTP_MAX_HEADER_LIST] = {NULL};

static char *f_get_http_headers[HTTP_HEADER_MAX] =
{
    "Accept:application/"JSON_RESPONSE_FORMAT_STR,
    NULL,
    NULL
};

static BOOLEAN f_initialized = 0U;
/*******************************************************************************
 *  Function Name : CreateHeaderList
 *  Description   : Creates a list of HTTP headers based on the http methoods
 *                  to process the request
 *
 *  Parameters    : none
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void CreateHeaderList(void)
{
    HTTP_HEADER_TYPE header[] = {HTTP_HEADER_ACCEPT,
                                       HTTP_HEADER_CONTENT_TYPE,
                                       HTTP_HEADER_EXPECT,
                                       HTTP_HEADER_SOURCE_TYPE,
                                       HTTP_HEADER_INVALID};

    char                    **http_headers = NULL;
    HTTP_HEADER_LIST header_list_type = HTTP_MAX_HEADER_LIST;
    STATUS                  int_status = OK;

    uint8_t                header_idx = 0;

    HTTPCLIENT_ENTRY_DBG(("CreateHeaderList"));

    for (header_list_type = 0; header_list_type < HTTP_MAX_HEADER_LIST; header_list_type++)
    {
        int_status = OK;
        switch (header_list_type)
        {
            case HTTP_GET_HEADER_LIST:
            {
                http_headers = f_get_http_headers;
            }
            break;

            default:
            {
                int_status = ERROR;
            }
            break;
        }

        if (OK == int_status)
        {
            header_idx = 0;
            while (header[header_idx] != HTTP_HEADER_INVALID)
            {
                if (NULL != http_headers[header[header_idx]])
                {
                    f_http_header_list[header_list_type] = HTTP_API_SlistAppend(
                                                                        f_http_header_list[header_list_type],
                                                                        http_headers[header[header_idx]]);
                }
                header_idx++;
            }
        }
    }

    HTTPCLIENT_EXIT_DBG(("Exit"));
    return;
}

/*******************************************************************************
 *  Function Name : FreeHeaderList
 *  Description   : Frees header list created
 *
 *  Parameters    : none
 *
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
static void FreeHeaderList(void)
{
    HTTP_HEADER_LIST header_list_type = HTTP_MAX_HEADER_LIST;

    for (header_list_type = 0; header_list_type < HTTP_MAX_HEADER_LIST; header_list_type++)
     {
        if (NULL != f_http_header_list[0])
        {
            HTTP_API_SlistFreeAll(f_http_header_list[0]);
            f_http_header_list[0] = NULL;
        }
    }

    return;
}

/*******************************************************************************
 *  Function Name : HTTPCLIENT_API_Initialise
 *  Description   : Initilizes the HTTP Client
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : OK => Success
 *                  ERROR => Failure
 *****************************************************************************/
STATUS HTTPCLIENT_API_Initialise(void)
{
    STATUS status = ERROR;
    SYSTEM_STATUS http_status = HTTP_API_E_INTERNAL_ERROR;
    HTTP_INIT_LEVEL http_init_level = HTTP_INIT_LEVEL_NONE;

    HTTPCLIENT_ENTRY_DBG(("HTTPCLIENT_Initialise"));

    if(f_initialized)
    {
        HTTPCLIENT_ENTRY_DBG(("already initialized. ignoring call."));
        return OK;
    }

    /*Initialize HTTP for sync transfers*/
    http_status = HTTP_API_Init();
    if (http_status == HTTP_API_E_OK)
    {
        http_init_level = HTTP_INIT_LEVEL_API;
        /*Initialize HTTP for async transfer*/
        http_status = HTTP_API_ASYNC_Init();
        if (http_status == HTTP_API_E_OK)
        {
            http_init_level = HTTP_INIT_LEVEL_ASYNC_API;
            g_http_client_async_queue_hdl = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT,
                                                &f_http_max_parralel_requests);

            status = (g_http_client_async_queue_hdl != NULL)?OK:ERROR;
            CreateHeaderList();
        }
    }

    if (OK != status)
    {
        switch (http_init_level)
        {
            case HTTP_INIT_LEVEL_ASYNC_API:
                HTTP_API_ASYNC_Term();
                /*lint -fallthrough */
            case HTTP_INIT_LEVEL_API:
                HTTP_API_Term();
                /*lint -fallthrough */
            default:
                break;
        }
    }
    else
    {
        f_initialized = TRUE;
    }

    HTTPCLIENT_DBG(("Init level %d status: %d", http_init_level, status));
    HTTPCLIENT_EXIT_DBG(("status %d", status));
    return status;
}

/*******************************************************************************
 *  Function Name : HTTPCLIENT_API_Terminate
 *  Description   : Terminate all the resources configured for HHTP client
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void HTTPCLIENT_API_Terminate(void)
{
    if(f_initialized)
    {
        FreeHeaderList();
        f_initialized = FALSE;
    }
    return;
}

/*******************************************************************************
 *  Function Name : HTTPCLIENT_API_CancelDownload
 *  Description   : to cancel the asynchronous HTTP request
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : OK => Success
 *                  ERROR => Failure
 *****************************************************************************/
STATUS HTTPCLIENT_API_CancelDownload(HTTP_API_Handle_t *http_session_handle)
{
    STATUS status = ERROR;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;

    HTTPCLIENT_ENTRY_DBG(("HTTPCLIENT_API_CancelDownload"));

    if (NULL == http_session_handle)
    {
        return (status);
    }

    sys_status = HTTP_API_ASYNC_CancelDownload(
                            g_http_client_async_queue_hdl,
                            http_session_handle);

    HTTPCLIENT_DBG(("HTTP_API_ASYNC_CancelDownload::status 0x%x", sys_status));

    if (sys_status == HTTP_API_E_OK)
    {
        status = OK;
    }

    HTTPCLIENT_EXIT_DBG(("HTTPCLIENT_API_CancelDownload::status %d", status));
    return (status);
}


/*******************************************************************************
 *  Function Name : HTTPCLIENT_API_SendAsyncRequest
 *  Description   : to send the asynchronous HTTP request
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : OK => Success
 *                  ERROR => Failure
 *****************************************************************************/
STATUS HTTPCLIENT_API_SendAsyncRequest(
                    UBYTE *url,
                    HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                    void *write_cb,
                    void *header_cb,
                    HTTP_REQUEST_METHOD requestMethod,
                    ULONG user_data,
                    HTTP_OPTION_VALUES *req_header_options,
                    const USHORT req_header_options_len,
                    HTTP_API_Handle_t **session_handle)
{
    HTTP_API_Slist_t    *header_list = NULL;
    HTTP_API_Handle_t   *http_session_handle = NULL;

    HTTP_OPTION_VALUES get_options [] = {{HTTP_API_OPT_HTTPGET,(void *)1}};
    HTTP_OPTION_VALUES generic_options [] =
                                    {
                                        {HTTP_API_OPT_URL,url},
                                        {HTTP_API_OPT_HTTP_VERSION,(void *)HTTP_API_VERSION_1_1},
                                        {HTTP_API_OPT_TIMEOUT,(void *)INT_DEFAULT_HTTP_TIMEOUT},
                                        {HTTP_API_OPT_WRITEFUNCTION,write_cb},
                                        {HTTP_API_OPT_WRITEDATA,(void *)(user_data)},
                                        {HTTP_API_OPT_WRITEHEADER,(void *)(user_data)},
                                        {HTTP_API_OPT_HEADERFUNCTION, header_cb},
                                        {HTTP_API_OPT_SECURITY_MODE, (void *)(HTTP_API_SECURITY_MODE_CLEAR_SCHEME)}
                                    };

    SYSTEM_STATUS sys_status = SYSTEM_STATUS_OK;
    STATUS status = ERROR;
    UBYTE number_of_options = 0;
    UBYTE option_idx = 0;

    HTTPCLIENT_ENTRY_DBG(("HTTPCLIENT_API_SendAsyncRequest"));

    do
    {
        if (NULL == url)
        {
            HTTPCLIENT_ERROR_DBG(("url is NULL !!!!!!!!!!!!!!!!!!!!!!!!!!\n"));
            break;
        }
        /*Create a session handle for making this request. If this is not assigned then no request can
          be made break from making further requests*/
        http_session_handle = HTTP_API_SessionCreate();

        if (http_session_handle == NULL)
        {
            HTTPCLIENT_ERROR_DBG(("Failed to create HTTP session!!!!!\n"));
            break;
        }

        HTTPCLIENT_DBG(("Http url %s\n", url));
        if (requestMethod == HTTP_REQUEST_METHOD_GET)
        {
            number_of_options = sizeof(get_options)/sizeof(HTTP_OPTION_VALUES);
            for (;option_idx < number_of_options;option_idx++)
            {
                sys_status |= HTTP_API_Setopt(http_session_handle,
                    get_options[option_idx].http_option,get_options[option_idx].option_value);
            }

            /*Get the HTTP method and header list for requesting this property*/
            header_list = f_http_header_list[HTTP_GET_HEADER_LIST];
        }

        if (header_list != NULL)
        {
            sys_status |= HTTP_API_Setopt(http_session_handle,HTTP_API_OPT_HTTPHEADER,header_list);
            if (sys_status != HTTP_API_E_OK)
            {
                HTTPCLIENT_ERROR_DBG(("Requst failed for setting options of header"));
                break;
            }
        }

        if (requestMethod == HTTP_REQUEST_METHOD_POST)
        {
            if (HTTP_API_E_OK != (sys_status |= HTTP_API_Setopt(http_session_handle,HTTP_API_OPT_POST,1)))
            {
                HTTPCLIENT_ERROR_DBG(("Requst failed for setting options of header"));
                break;
            }
        }

        if (requestMethod == HTTP_REQUEST_METHOD_PUT)
        {
            if (HTTP_API_E_OK != (sys_status |= HTTP_API_Setopt(http_session_handle,HTTP_API_OPT_UPLOAD,1)))
            {
                HTTPCLIENT_ERROR_DBG(("Requst failed for setting options (HTTP_API_OPT_UPLOAD) of header"));
                break;
            }
        }

        if (requestMethod == HTTP_REQUEST_METHOD_DELETE)
        {
            if (HTTP_API_E_OK != (sys_status |= HTTP_API_Setopt(http_session_handle,HTTP_API_OPT_DELETE,1)))
            {
                HTTPCLIENT_ERROR_DBG(("Requst failed for setting options (HTTP_REQUEST_METHOD_DELETE) of header"));
                break;
            }
        }

        number_of_options = sizeof(generic_options)/sizeof(HTTP_OPTION_VALUES);
        HTTPCLIENT_DBG(("Requst method %lu headers set number_of_options %d", requestMethod, number_of_options));

        for (option_idx = 0;option_idx < number_of_options;option_idx++)
        {
            sys_status |= HTTP_API_Setopt(http_session_handle,
                            generic_options[option_idx].http_option,
                            generic_options[option_idx].option_value);
        }

        HTTPCLIENT_DBG(("Requst method %lu headers set number_of_options %d", requestMethod, req_header_options_len));

        for (option_idx = 0;option_idx < req_header_options_len;option_idx++)
        {
            sys_status |= HTTP_API_Setopt(http_session_handle,
                            req_header_options[option_idx].http_option,
                            req_header_options[option_idx].option_value);
        }

        if (sys_status != HTTP_API_E_OK)
        {
            HTTPCLIENT_ERROR_DBG(("HTTP req_header_options setting failed "));
            break;
        }

        HTTPCLIENT_DBG(("Generic headers set"));
        sys_status = HTTP_API_ASYNC_Perform(
                            g_http_client_async_queue_hdl,
                            http_session_handle,
                            httpAsyncCB,
                            (void *)(user_data));

        if (sys_status == HTTP_API_E_OK)
        {
             HTTPCLIENT_DBG(("Request sent successfully"));
             *session_handle = http_session_handle;
             status = OK;
        }
    } while(0);

    if ((OK != status) && (NULL != http_session_handle))
    {
        HTTPCLIENT_ERROR_DBG(("ERROR in sending request sys_status[0x%08x]", sys_status));
        HTTP_API_SessionDestroy(http_session_handle);
        status = ERROR;
    }

    HTTPCLIENT_EXIT_DBG(("SendRequestToHttp status %d", status));
    return status;
}

