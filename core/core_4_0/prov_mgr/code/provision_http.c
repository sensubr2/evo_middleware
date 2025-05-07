/*
 * Copyright (c) Synamedia Limited 2021
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

/**
 * ============================
 * provision_http.c
 * ============================
 *
 * @Author - Anto Pradiph
 * @Created date - 18-02-2021
 *
 * @brief This file contains the provision http related APIs
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "system_common.h"

#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "netutils.h"

#include "coredbg.h"

#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"

#include "xprov_helper.h"

#include "system_common.h"
#include "systemitc_api.h"
#include "systemconfig.h"
#include "systemalarm.h"

/* safec library */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

#include "provision_api.h"
#include "provision_init.h"
#include "provision_platform.h"
#include "provision_http.h"
#include "provision_task.h"

static char* f_general_headers[] = {
    "Content-Type:application/octet-stream"
};

#define INSRT_FILE_LINE __FILE__,(long)__LINE__ /* Added to avoid warning in debug */

#define APPEND_HEADER(newlist, list, header) {\
                            newlist = HTTP_API_SlistAppend(list,header);\
                            if(newlist != NULL) { list = newlist; }\
                            else { HTTP_API_SlistFreeAll(list); }\
                        }

static void HttpAsyncNotificationCBProvRequest(HTTP_API_Handle_t *http_session_handle, HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData );
static size_t HttpWriteCBForProvRequest(char *buffer, size_t size, size_t nmemb, void *userdata);
static size_t HttpHeaderCBForProvRequest(void *ptr, size_t size, size_t nmemb, void *prv_data);
static SYSTEM_STATUS FormGeneralHeaders(HTTP_API_Slist_t **header_list);
static SYSTEM_STATUS FormHTTPHeaders(HTTP_OPTION_VALUES* headers, HTTP_API_Slist_t **header_list, uint8_t* nb_headers,SESSION_HEADER_DATA header_data);
static void GetUrlandCaCertPathFromConfig(uint8_t* url, uint8_t* ca_cert_path);

/**
 * @brief   Provision_HttpInit does the required htpp related initialization
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
            PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_HttpInit(void)
{
    STATUS status = NOT_OK;
    PROVISION_STATUS ret_status = PROVISION_STATUS_SUCCESS;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    status = HTTPCLIENT_API_Initialise();

    if (status!= OK)
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__,"HTTPCLIENT_API_Initialise Failed ..!!"));
        ret_status = PROVISION_STATUS_FAILED;
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, " Exit ..!!"));
    return ret_status;
}

/**
 * @brief   Provision_HttpTerm does the required htpp related termination
 *
 * @param   none
 *
 * @return  PROVISION_STATUS_SUCCESS  on Success
 *          PROVISION_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_HttpTerm(void)
{
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    HTTPCLIENT_API_Terminate();

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, " Exit ..!!"));
    return PROVISION_STATUS_SUCCESS;
}

/**
 * @brief   HttpAsyncNotificationCBProvRequest calback invoked
 *          by curl to provide the Final status of the HTTP request
 *
 * @param   http_session_handle - Handle to the HTTP session
 * @param   event - HTTP event refer HTTP_API_ASYNC_Event_t
 * @param   status - status of the request
 * @param   userdata - private data passed during request
 *
 * @return  None
 */
static void HttpAsyncNotificationCBProvRequest( HTTP_API_Handle_t *http_session_handle,
                        HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData )
{
    PL_HTTP_SESSION_INFO * session_info_ptr = (PL_HTTP_SESSION_INFO*)userData;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    PL_PROVISION_TASK_MSG prov_msg = {0};
    uint32_t http_code = 0U;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"Entry ..!! "));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "event %d, status %d, session info ptr %X",event, status, (ULONG)userData));

    if (http_session_handle != NULL)
    {
        HTTP_API_GetInfo(http_session_handle, HTTP_API_INFO_RESPONSE_CODE, &http_code);

        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "HTTP resp code %d", http_code));

        if (session_info_ptr != NULL)
        {
            switch (event)
            {
                case HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED:
                case HTTP_API_ASYNC_EVENT_ERROR:
                {
                    session_info_ptr->http_resp_code = http_code;
                    prov_msg.event = EV_HTTP_ASYNC_RESP_CB;
                    prov_msg.event_pld.session_info_ptr = session_info_ptr;

                    sys_status = Provision_PostEvent(&prov_msg);
                    if (!SYSTEM_STATUS_IS_OK(sys_status))
                    {
                        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed to post http async resp payload to provision task"));
                    }
                }
                break;

                default:
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Unhandled HTTP ASYNC event"));
                break;
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Invalid userData recieved in Async notifcation"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Invalid HTTP session handle recieved in Async notifcation"));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit"));
}

/**
 * @brief   HttpWriteCBForProvRequest calback invoked by curl to provide the HTTP body
 *
 * @param   buffer - pointer to the HTTP body
 * @param   size - 1 always
 * @param   nmemb - size of the header string
 * @param   userdata - private data passed during request
 *
 * @return  size of the body string read
 */
static size_t HttpWriteCBForProvRequest(char *buffer, size_t size, size_t nmemb, void *userdata)
{
    PL_HTTP_SESSION_INFO* session_info_ptr =(PL_HTTP_SESSION_INFO*) userdata;
    uint8_t* dest_buffer = NULL;
    uint32_t offset = 0;
    uint32_t data_size_limit = 0;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry..!!"));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "size %d, nmemb %d ",size,nmemb));

    if ((session_info_ptr != NULL)&&(buffer != NULL))
    {
        dest_buffer = session_info_ptr->resp_buffer;
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "prov handle %d",session_info_ptr->prov_handle));

        if (dest_buffer != NULL)
        {
            dest_buffer = (uint8_t*)Provision_ReallocateMem(dest_buffer, (session_info_ptr->buffer_size+nmemb));
        }
        else
        {
            dest_buffer = (uint8_t*)Provision_AllocateMem(session_info_ptr->buffer_size+nmemb);
        }

        if (dest_buffer != NULL)
        {
            offset = session_info_ptr->buffer_size;

            data_size_limit = (session_info_ptr->req_type == HTTP_REQ_TYPE_GET_DRM)?
                                                                DRM_STRUCT_LENGTH_MAX:
                                                                REPORT_PROV_STAT_RESPONSE_LENGTH_MAX;

            session_info_ptr->resp_buffer = dest_buffer;

            if (EOK == memcpy_s(dest_buffer+offset, data_size_limit, buffer, nmemb))
            {
                session_info_ptr->buffer_size += nmemb;
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                                "Failed copy data from server to local buffer"));
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                            "Failed allocate memory for local buffer"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,
                        "UserData recieved is invalid or input buffer is NULL!!"));
    }

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit..!!"));
    return (size * nmemb);
}

/**
 * @brief   HttpHeaderCBForProvRequest calback invoked by curl to provide the header
 *
 * @param   ptr - pointer to the header string
 * @param   size - 1 always
 * @param   n_items - size of the header string
 * @param   prv_data - private data passed during request
 *
 * @return  size of the header string read
 */
static size_t HttpHeaderCBForProvRequest(void *ptr, size_t size, size_t nmemb, void *prv_data)
{
    uint8_t resp_buffer[HTTP_HEADER_LENGTH_MAX] = {0};

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry..!!"));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "size %d, nmemb %d session info ptr %X",size,nmemb,(ULONG)prv_data));

    if (ptr != NULL)
    {
    if (nmemb < HTTP_HEADER_LENGTH_MAX)
    {
        if (EOK == memcpy_s(resp_buffer, HTTP_HEADER_LENGTH_MAX, ptr, nmemb))
        {
            resp_buffer[nmemb] = 0;
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "HTTP Header : [%s]",resp_buffer));
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Failed to copy header to local buffer"));
        }
        /***********************************************************
            ToDo : Get content length here and use it in
                   write callback or Async callback for validation
        ************************************************************/
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Header Length exceeds limit"));
    }
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit..!!"));
    return (size * nmemb);
}

/**
 * @brief   FormGeneralHeaders forms the generic headers
 * @param   pointer to the header list
 * @return  0 always
 */
static SYSTEM_STATUS FormGeneralHeaders(HTTP_API_Slist_t **header_list)
{

    HTTP_API_Slist_t* tmp_header_list = NULL;
    uint8_t hdr_indx = 0;

    for(;hdr_indx < sizeof(f_general_headers)/sizeof(f_general_headers[0]); hdr_indx++)
    {
        APPEND_HEADER(*header_list, tmp_header_list, f_general_headers[hdr_indx])
    }

    return OK;
}

/**
 * @brief   FormHTTPHeaders read URL from the config or fills the default one
 *
 * @param   pointer to the url
 *
 * @return  None
 */
static SYSTEM_STATUS FormHTTPHeaders(HTTP_OPTION_VALUES* headers,
                                        HTTP_API_Slist_t **header_list,
                                        uint8_t* nb_headers,
                                        SESSION_HEADER_DATA header_data)
{
    uint8_t content_len_Str[CONTENT_LEN_HEADER_STR_LEN_MAX] = {'\0'};
    SYSTEM_STATUS status = NOT_OK;
    uint8_t num_headers = 0U;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));

    status = FormGeneralHeaders(header_list);

    /*we have a payload to be sent to server*/
    if((status == OK) )
    {
        sprintf((char*)content_len_Str, "Content-Length: %d" , header_data.size);

        if((*header_list = HTTP_API_SlistAppend(*header_list, (char*)content_len_Str)) == NULL)
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"HTTP_API_SlistAppend : Content-Length: header failed"));
            status = NOT_OK;
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"HTTP_API_SlistAppend : Content-Length: %d added",header_data.size));
        }
    }

    /********************************************************************
        ToDo : The code below need to be modified according to the
               expectation from the actual server
    ********************************************************************/

    if(status == OK)
    {
        *(headers+num_headers++) = (HTTP_OPTION_VALUES){HTTP_API_OPT_HTTPHEADER, (void*)*header_list};

        *(headers+num_headers++) = (HTTP_OPTION_VALUES){HTTP_API_OPT_POSTFIELDS, header_data.data};

        *(headers+num_headers++) = (HTTP_OPTION_VALUES){HTTP_API_OPT_POSTFIELDSIZE, header_data.size};

        *(headers+num_headers++) = (HTTP_OPTION_VALUES){HTTP_API_OPT_VERBOSE, 1};

        *(headers+num_headers++) = (HTTP_OPTION_VALUES){HTTP_API_OPT_CAINFO, header_data.ca_cert_path};

        *(headers+num_headers++) = (HTTP_OPTION_VALUES){HTTP_API_OPT_SSLVERSION, 6};

        *(headers+num_headers++) = (HTTP_OPTION_VALUES){HTTP_API_OPT_SSL_VERIFYPEER, 0};

        *(headers+num_headers++) = (HTTP_OPTION_VALUES){HTTP_API_OPT_SSL_VERIFYHOST, 0};
    }

    *nb_headers = num_headers;
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Number of headers appended %d",num_headers));
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit..!!"));
    return status;
}

/**
 * @brief   Reads read URL and ca cert path from the config or fills the default one
 *
 * @param   pointer to the url and ca cert path
 *
 * @return  None
 */
static void GetUrlandCaCertPathFromConfig(uint8_t* url, uint8_t* ca_cert_path)
{
    PROVISION_CONFIG* prov_config_ptr = NULL;

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry..!!"));

    prov_config_ptr = Provision_GetConfigutation();

    if (prov_config_ptr != NULL)
    {
        snprintf(ca_cert_path, PROVISION_MAX_CA_CERT_PATH_LENGTH, "%s", prov_config_ptr->ca_cert_path);
        snprintf(url, PROVISION_MAX_URL_LENGTH-1, "%s", prov_config_ptr->url);
    }
    else
    {
        snprintf(ca_cert_path, PROVISION_MAX_CA_CERT_PATH_LENGTH, "%s", DEFAULT_CA_FILE_PATH);
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Exit..!!"));
}
/**
 * @brief   Provision_HttpSendReq forms the URL
 *          and send the data to provision server
 *
 * @param   data - data to be sent to the server
 * @param   buf_size - size of the buffer
 * @param   req_type - type of the prov request
 * @param   prov_handle - provision handle
 *
 * @return  provision_STATUS_SUCCESS  on Success & provision_STATUS_FAILED  on failure.
 */
PROVISION_STATUS Provision_HttpSendReq(uint8_t* data, ULONG buf_size, HTTP_PROV_REQ_TYPE req_type, PROVISION_HANDLE prov_handle)
{
    uint8_t url[PROVISION_MAX_URL_LENGTH] = {0};
    uint8_t ca_cert_path[PROVISION_MAX_CA_CERT_PATH_LENGTH] = {0};
    PROVISION_STATUS ret_status = PROVISION_STATUS_FAILED;
    HTTP_REQUEST_METHOD request = HTTP_REQUEST_METHOD_POST;
    PL_HTTP_SESSION_INFO * session_info = NULL;
    HTTP_API_Handle_t *http_session_handle;
    HTTP_OPTION_VALUES headers[10U] = {{0}};
    HTTP_API_Slist_t *header_list = NULL;
    STATUS status = NOT_OK;
    uint8_t nb_headers = 0;
    SESSION_HEADER_DATA session_header = {0};

    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Entry ..!!"));
    if ((data != NULL) && (prov_handle != PROVISON_HANDLE_INVALID))
    {
        GetUrlandCaCertPathFromConfig(url, ca_cert_path);

        session_header.data = data;
        session_header.ca_cert_path = ca_cert_path;
        session_header.size = buf_size;

        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"ca_cert_path - %s ..!!",ca_cert_path));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"url - %s ..!!",url));
        PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__,"i/p buf_size %d", buf_size));

        status = FormHTTPHeaders(headers, &header_list, &nb_headers, session_header);

        if (status == OK)
        {
            session_info = (PL_HTTP_SESSION_INFO*)Provision_AllocateMem(sizeof(PL_HTTP_SESSION_INFO));
            if (EOK != memset_s(session_info, sizeof(PL_HTTP_SESSION_INFO), 0, sizeof(PL_HTTP_SESSION_INFO)))
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed to reset the session info "));
            }

            if (session_info != NULL)
            {
                session_info->prov_handle = prov_handle;
                session_info->req_type = req_type;

                if (OK != HTTPCLIENT_API_SendAsyncRequest((uint8_t *)url,
                                                HttpAsyncNotificationCBProvRequest,
                                                HttpWriteCBForProvRequest,
                                                HttpHeaderCBForProvRequest,
                                                request,
                                                (ULONG)session_info,
                                                headers,
                                                (const USHORT)nb_headers, &http_session_handle))
                {
                    PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Sending http request failed req[%s]", url));

                    /* Free the memory allocated for session info */
                    Provision_FreeMem(session_info);
                    session_info = NULL;
                }
                else
                {
                    ret_status = PROVISION_STATUS_SUCCESS;
                    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, "Sending http Succeeded"));
                }
            }
            else
            {
                PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed to allocate memory for session info"));
            }
        }
        else
        {
            PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Failed to form the HTTP headers"));
        }
    }
    else
    {
        PROV_MGR_DBG((CORE_SEVERITY_CRITICAL, INSRT_FILE_LINE, __FUNCTION__, "Invalid input param for HTTP Send"));
    }
    PROV_MGR_DBG((CORE_SEVERITY_HIGH_REPORT, INSRT_FILE_LINE, __FUNCTION__, " Exit ..!!"));
    return ret_status;
}

