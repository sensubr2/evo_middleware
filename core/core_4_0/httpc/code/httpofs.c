/*****************************************************************************
 *  Copyright (c) 2000  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published, adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :    Core Phase 3.0
 *  Task/Module Name    :    httpc
 *  File Name           :    httpOfs.c
 *  Author              :    K.Cheung/W.Fookes
 *  Originated          :
 *
 *  Description         :    This module contains the Ofs 'API' to the HTTP
 *                      :    Client task. Functions in this module are called
 *                      :    ONLY from the OFS, in the OFS task context unless
 *                      :    otherwise noted.
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *  Issue    Author   Date     Time     Comment
 *
 *  $Revision:   1.1  $$Author:   MCKEER  $$Date:   Dec 04 2002 17:03:36  $
 *
 ******************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <string.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* HDI includes */

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apixdbg.h"
#include "apirtc.h"

/* Intermodule includes */
#include "cmi_cmm.h"
#include "coretask.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"

#include "httprequest.h"

#include "httpcevt.h"
#include "httpc.h"
#include "coredbg.h"
#include "strlib.h"

#include "SocketClass.h"
#include "http_socket.h"
#include "http_sgw.h"


/* Intramodule includes */
#include "httpctsk.h"
#include "httpcint.h"

#define MAX_LINE_LEN (1000)
#define TAG_VALUE_SEPARATOR ':'
#define CR_LF "\r\n"


#define STD_ENTRY_LIST_LEN (6)
#define HTTP_HEADER_DELIMITER_AND_SEPARATOR_STR_LEN (4) /* Size of ": \r\n" */
#define HTTP_HEADER_SEPARATOR_STR_LEN               (2) /* Size of "\r\n" */


/* token text strings for field name */
const HTTP_STD_TOKEN f_cache_field_name_list[STD_ENTRY_LIST_LEN + 1] =
{
    { HDR_HOST,               "host"                   },
    { HDR_DATE_CONDITIONAL,   "if-modified-since"      },
    { HDR_USER_AGENT,         "user-agent"             },
    { HDR_CONTENT_TYPE,       "content-type"           },
    { HDR_CONTENT_LENGTH,     "content-length"         },
    { HDR_RANGE,              "range"                  },
    { HDR_END,                ""                       }
};


static HTTP_CONNECTION f_http_client_details[MAX_NUM_CONCURRENT_HTTP_CLIENTS];
/*Local Functions*/
static void FreeHttpConnection(HTTPFNCLBK client_id);
static STATUS GetFreeHttpConnection(HTTPFNCLBK http_client_id, HTTP_CONNECTION **http_conn);



/*******************************************************************************
 *
 *  Function Name : FreeHttpConnection
 *  Description   : Free a HTTP Connection Entry based upon the client_id supplied
 *
 *  Parameters    : HTTPFNCLBK client_id
 *
 *  Changes       :
 ******************************************************************************/
static void FreeHttpConnection(HTTPFNCLBK client_id)
{
    UBYTE i = 0;

    for(i = 0; i < MAX_NUM_CONCURRENT_HTTP_CLIENTS; i++)
    {
        if(f_http_client_details[i].http_client_id == client_id)
        {
            f_http_client_details[i].http_client_id = NULL;
            f_http_client_details[i].server_info.host.host_id[0] = '\0';
            f_http_client_details[i].server_info.server_type = NON_PROXY;

            if(f_http_client_details[i].user_agent_tag != NULL)
            {
                CMIMemoryRelease(&(f_http_client_details[i].user_agent_tag));
            }

            break;
        }
    }

    if(i >= MAX_NUM_CONCURRENT_HTTP_CLIENTS)
    {
        HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    " FreeHttpConnection",
                    "ERROR - Http Session does not exist"));
    }
}

/*******************************************************************************
 *
 *  Function Name : GetFreeHttpConnection
 *  Description   : Siezes a HTTP Connection Entry, if one is free of usage
 *
 *  Parameters    : HTTPFNCLBK client_id
 *                  HTTP_CONNECTION **http_conn
 *
 *  Returns       : status
 ******************************************************************************/
static STATUS GetFreeHttpConnection(HTTPFNCLBK http_client_id, HTTP_CONNECTION **http_conn)
{
    STATUS status = NOT_OK;
    UBYTE i = 0;

    if(http_client_id != NULL)
    {
        for(i = 0; i < MAX_NUM_CONCURRENT_HTTP_CLIENTS; i++)
        {
            if(f_http_client_details[i].http_client_id == http_client_id)
            {
                *http_conn = &f_http_client_details[i];
                status = OK;
                break;
            }
        }

        if (MAX_NUM_CONCURRENT_HTTP_CLIENTS == i)
        {
            for(i = 0; i < MAX_NUM_CONCURRENT_HTTP_CLIENTS; i++)
            {
                if(f_http_client_details[i].http_client_id == NULL)
                {
                    *http_conn = &f_http_client_details[i];
                    status = OK;
                    break;
                }
                else if(i == (MAX_NUM_CONCURRENT_HTTP_CLIENTS - 1))
                {
                    status = ERR_OFS_MAX_SESSIONS_EXCEEDED;
                }
            }
        }
    }
    else
    {
        HTTPC_MSG((CORE_SEVERITY_FATAL,
                    INS_FILE_LINE,
                    " GetFreeHttpConnection",
                    " ERROR - Client ID supplied is NULL"));
    }

    if(OK == status)
    {
        HTTPC_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    " GetFreeHttpConnection",
                    " INFORMATION !!! Free HTTP Connection Index = %d", i));
    }
    else
    {
        HTTPC_MSG((CORE_SEVERITY_FATAL,
                    INS_FILE_LINE,
                    " GetFreeHttpConnection",
                    " ERROR - Status = %d", status));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetHttpConnectionByClientId
 *  Description   : Get the HTTP connection entry for the client_id specified
 *                  Returns NULL on failure.
 *
 *  Parameters    : HTTPFNCLBK client_id
 *
 *  Returns       : HTTP_CONNECTION
 ******************************************************************************/
HTTP_CONNECTION *GetHttpConnectionByClientId(HTTPFNCLBK client_id)
{
    UBYTE i = 0;
    HTTP_CONNECTION *http_conn = NULL;

    if(client_id != NULL)
    {
        for(i = 0; i < MAX_NUM_CONCURRENT_HTTP_CLIENTS; i++)
        {
            if(f_http_client_details[i].http_client_id == client_id)
            {
                http_conn = &f_http_client_details[i];
                break;
            }
        }
    }
    else
    {
        HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    " GetHttpConnectionByClientId",
                    " ERROR - NULL client id"));
    }

    return http_conn;
}

/****************************************************************************
 *
 *  Function Name : HTTConfigReturnPath
 *  Description   : Configures an IP interface - posts on a copy of the
 *                  parameters received at the API.
 *  Context       : Called in the context of the APP - so there may be other
 *                  calls from OFS within the module.
 *
 *  Input Params  : if_config  points to interface configuration data from the
 *                             API (this contains a union of structures that
 *                             differ according to the interface type)
 *  Output Params : nil
 *  Changes       :
 *  Returns       : OK,
 *                  ERR_OFS_INVALID_REQ,
 *                  ERR_OFS_UNSPECIFIED,
 *                  ERR_OFS_NO_INTERNAL_RESOURCE
 *
 ******************************************************************************/
STATUS HTTConfigReturnPath(HTTPFNCLBK client_id, IP_NETWK_IFACE *if_config)
{
    STATUS status = ERR_OFS_INVALID_REQ;
    MEMORY_TAG cfg_tag = NULL;
    IP_NETWK_IFACE *p_cfg;
    HTTP_CONNECTION *http_conx_entry = NULL;

    HTTP_PL_RETURN_PATH_CONFIGURATION http_payload;

    if (if_config)
    {
        status = ERR_OFS_NO_INTERNAL_RESOURCE;
        if (CMIMemoryRequest(&cfg_tag, 0, sizeof(IP_NETWK_IFACE)) == OK)
        {
            status = ERR_OFS_UNSPECIFIED;

            if (CMIMemoryLock(cfg_tag, (void**)&p_cfg) == OK)
            {
                (void)memcpy(p_cfg, if_config, sizeof(IP_NETWK_IFACE)); /* copy configuration details */
                (void)CMIMemoryUnlock(cfg_tag);

                status = GetFreeHttpConnection(client_id, (HTTP_CONNECTION **)&http_conx_entry);

                if(OK == status)
                {
                    http_conx_entry->http_client_id = client_id;
                    http_payload.ifaceCfg_tag = cfg_tag;
                    http_payload.client_id = client_id;

                    if (OSQEasyPost(&http_payload,
                                sizeof(http_payload),
                                HTT_EV_QUEUE,
                                OFS_TASK,
                                HTT_TASK,
                                HTTP_EV_CONFIG_RETURN_PATH) == OK)
                    {
                        status = OK;
                    }
                }
                else
                {
                    HTTPC_MSG((CORE_SEVERITY_FATAL,
                                INS_FILE_LINE,
                                " HTTConfigReturnPath",
                                " ERROR - GetFreeHttpConnection() returns status = %d ",
                                status));
                }
            }
        }
    }

    if (status != OK)
    {
        HTTPC_MSG((CORE_SEVERITY_FATAL,
                    INS_FILE_LINE,
                    " HTTConfigReturnPath",
                    " ERROR - status = %d ", status));
        if (cfg_tag)
        {
            (void)CMIMemoryRelease(&cfg_tag);
        }
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name    : HTTRegisterClient
 *  Description         : Fetches an HTTP connection entry, and assigns the client callback to the entry
 *
 *  Input Params      : HTTPFNCLBK client_id
 *
 *  Output Params   : nil
 *  Changes           :
 *  Returns            : OK,
 *                          ERR_OFS_UNSPECIFIED
 *
 ******************************************************************************/
/* Refer CR 898856 */
STATUS HTTRegisterClient(HTTPFNCLBK client_id)
{
    STATUS status = ERR_OFS_UNSPECIFIED;

    if (NULL != client_id)
    {
        HTTP_CONNECTION *http_conn_entry = NULL;

        /* Get an http connection entry */
        if(OK == (status = GetFreeHttpConnection(client_id, (HTTP_CONNECTION **)&http_conn_entry)))
        {
            if (NULL != http_conn_entry)
            {
                http_conn_entry->http_client_id = client_id;
            }
        }
        HTTPC_EXT_MSG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "HTTRegisterClient",
                    "returns status = %d ", status));
    }

    return status;
}

/****************************************************************************
 *
 *  Function Name : HTTConfigServer
 *  Description   : Sets, updates or clears the Proxy Server address.
 *  Context       : Called in the context of the APP - so there may be other
 *                  calls from OFS within the module.
 *
 *  Input Params  : proxy_config  points to a structure containing the Proxy
 *                                Server name (or dotted-decimal IP address)
 *                                and port number. If name is a null string,
 *                                no Proxy Server will be used.
 *
 *
 *  Output Params : nil
 *  Changes       :
 *  Returns       : OK,
 *                  ERR_OFS_INVALID_REQ,
 *                  ERR_OFS_UNSPECIFIED,
 *                  ERR_OFS_NO_INTERNAL_RESOURCE
 *
 ******************************************************************************/
STATUS HTTConfigServer(HTTPFNCLBK client_id, PROXY_SERVER *proxy_config)
{
    STATUS status = ERR_OFS_INVALID_REQ;
    MEMORY_TAG cfg_tag = NULL;
    PROXY_SERVER *p_cfg;
    HTTP_CONNECTION *htt_conn_entry = NULL;
    HTTP_PL_SERVER_CONFIGURATION http_payload;

    if (proxy_config)
    {
        status = ERR_OFS_NO_INTERNAL_RESOURCE;
        if (CMIMemoryRequest(&cfg_tag, 0, sizeof(PROXY_SERVER)) == OK)
        {
            status = ERR_OFS_UNSPECIFIED;
            if (CMIMemoryLock(cfg_tag, (void**)&p_cfg) == OK)
            {
                (void)memcpy(p_cfg, proxy_config, sizeof(PROXY_SERVER)); /* copy configuration details */
                (void)CMIMemoryUnlock(cfg_tag);

                htt_conn_entry = GetHttpConnectionByClientId(client_id);

                if(htt_conn_entry != NULL)
                {
                    http_payload.client_id = client_id;
                    http_payload.server_info = &htt_conn_entry->server_info;
                    http_payload.servCfg_tag = cfg_tag;

                    if (OSQEasyPost(&http_payload,
                                sizeof(http_payload),
                                HTT_EV_QUEUE,
                                OFS_TASK,
                                HTT_TASK,
                                HTTP_EV_SERVER_CONFIGURATION) == OK)
                    {
                        status = OK;
                    }
                }
                else
                {
                    HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                " HTTConfigServer",
                                "ERROR - htt_conn_entry = NULL"));
                }
            }
        }
    }

    if (status != OK)
    {
        if (cfg_tag)
        {
            (void)CMIMemoryRelease(&cfg_tag);
        }
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name : HTTConfigUserAgent
 *  Description   : Saves a copy of the Browser name for use in subsequent
 *                  HTTP requests
 *  Context       : Called in the context of the APP - so there may be other
 *                  calls from OFS within the module.
 *
 *  Input Params  : user_agent  points to string name of Browser
 *
 *  Output Params : nil
 *  Changes       :
 *  Returns       : OK,
 *                  ERR_OFS_INVALID_REQ,
 *                  ERR_OFS_UNSPECIFIED,
 *                  ERR_OFS_NO_INTERNAL_RESOURCE
 *
 ******************************************************************************/
STATUS HTTConfigUserAgent(HTTPFNCLBK client_id, const UBYTE *user_agent)
{
    STATUS status = ERR_OFS_INVALID_REQ;
    MEMORY_TAG buff_tag = NULL;
    size_t buff_length = 0;
    UBYTE *p_buff;
    HTTP_PL_USER_AGENT_CONFIG payload;
    HTTP_CONNECTION *htt_conn_entry = NULL;

    if (user_agent)
    {
        buff_length = strlen((char *)user_agent) + 1;
        status = ERR_OFS_NO_INTERNAL_RESOURCE;

        if (CMIMemoryRequest(&buff_tag, 0, buff_length) == OK)
        {
            status = ERR_OFS_UNSPECIFIED;

            if (CMIMemoryLock(buff_tag, (void**)&p_buff) == OK)
            {
                (void)memcpy(p_buff, user_agent, buff_length); /* copy Browser name */
                (void)CMIMemoryUnlock(buff_tag);

                htt_conn_entry = GetHttpConnectionByClientId(client_id);

                if(htt_conn_entry != NULL)
                {
                    payload.htt_conn_entry = htt_conn_entry;
                    payload.userAgent_tag = buff_tag;       /* NB. NULL if user_agent is NULL */

                    if (OSQEasyPost(&payload,
                                sizeof(HTTP_PL_USER_AGENT_CONFIG),
                                HTT_EV_QUEUE,
                                OFS_TASK,
                                HTT_TASK,
                                HTTP_EV_USER_AGENT_CONFIG) == OK)
                    {
                        status = OK;
                    }
                    else
                    {
                        (void)CMIMemoryRelease(&buff_tag);
                    }
                }
            }
        }
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name : HTTConnectLink
 *  Description   : request to open communication link
 *  Context       : Called in the context of the APP - so there may be other
 *                  calls from OFS within the module.
 *
 *  Input Params  : nil
 *  Output Params : nil
 *  Changes       :
 *  Returns       : OK
 *                  ERR_OFS_UNSPECIFIED
 *
 ******************************************************************************/
STATUS HTTConnectLink(HTTPFNCLBK client_id)
{
    STATUS status;
    HTTP_PL_OPEN_COMM_LINK payload;

    payload.client_id = client_id;

    status = OSQEasyPost(&payload,
            sizeof(HTTP_PL_OPEN_COMM_LINK),
            HTT_EV_QUEUE,
            OFS_TASK,
            HTT_TASK,
            HTTP_EV_OPEN_COMM_LINK);
    if (status != OK)
    {
        status = ERR_OFS_UNSPECIFIED;
    }

    return (status);
}

/****************************************************************************
 *
 *  Function Name : HTTConnectLinkEx
 *  Description   : request to open communication link
 *  Context       :
 *
 *
 *  Input Params  : nil
 *  Output Params : nil
 *  Changes       :
 *  Returns       : OK
 *                  ERR_OFS_UNSPECIFIED
 *
 ******************************************************************************/
STATUS HTTConnectLinkEx(HTTPFNCLBK client_id, IP_IF_TYPE if_type)
{
    STATUS status;

    HTTP_PL_OPEN_COMM_LINK  conn;

    conn.if_type    = if_type;
    conn.client_id  = client_id;

    status = OSQEasyPost(&conn,
            sizeof(conn),
            HTT_EV_QUEUE,
            OFS_TASK,
            HTT_TASK,
            HTTP_EV_OPEN_COMM_LINK_EX);
    if (status != OK)
    {
        status = ERR_OFS_UNSPECIFIED;
    }
    return (status);
}

/****************************************************************************
 *
 *  Function Name : HTTDisconnectLink
 *  Description   : request to close communication link
 *  Context       : Called in the context of the APP - so there may be other
 *                  calls from OFS within the module.
 *
 *  Input Params  : nil
 *  Output Params : nil
 *  Changes       :
 *  Returns       : OK,
 *                  ERR_OFS_UNSPECIFIED
 *
 ******************************************************************************/
STATUS HTTDisconnectLink(HTTPFNCLBK client_id)
{
    STATUS status;
    HTTP_PL_CLOSE_COMM_LINK payload;

    payload.client_id = client_id;

    status = OSQEasyPost(&payload,
            sizeof(HTTP_PL_CLOSE_COMM_LINK),
            HTT_EV_QUEUE,
            OFS_TASK,
            HTT_TASK,
            HTTP_EV_CLOSE_COMM_LINK);

    FreeHttpConnection(client_id);

    if (status != OK)
    {
        status = ERR_OFS_UNSPECIFIED;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : HTTAcquireObject
 *  Description   : dispatch object acquisition request to HTTP if HTTP is not busy
 *                  otherwise, put request into queue
 *  Context       : Called in the context of the OFS Task.
 *
 *  Input Params  : object_name
 *                  last_modified
 *                  obj_tag
 *                  security_scheme
 *  Output Params : nil
 *  Changes       :
 *  Returns       : OK,
 *                  ERROR
 *
 ******************************************************************************/
STATUS HTTAcquireObject(HTTPFNCLBK client_id,
        UBYTE      *object_name,
        HTTP_TIME_STAMP last_modified,
        OBJ_TAG    obj_tag,
        BOOLEAN    security_scheme,
        HTTP_EXTRA_PARAMS *extra_params)
{
    MEMORY_TAG req_tag = NULL;
    HTTP_REQUEST *p_req;
    MEMORY_TAG name_tag = NULL;
    UBYTE *p_name = NULL;
    STATUS status = ERROR;    /* initialise returned status */


    if (CMIMemoryRequest(&req_tag, 0, sizeof(HTTP_REQUEST)) == OK)
    {
        if (CMIMemoryLock(req_tag, (void**)&p_req) == OK)
        {
            if (CMIMemoryRequest(&name_tag, 0, strlen((char*)object_name) + 1) == OK)
            {
                if (CMIMemoryLock(name_tag, (void**)&p_name) == OK)
                {
                    (void)strcpy((char*)p_name, (char*)object_name);  /* copy name details */
                    (void)CMIMemoryUnlock(name_tag);            /* unlock memory block for name - memory for "name_tag" is to be released by HTTP module */
                    p_req->req_type = HTTP_EV_HTTP_GET;
                    p_req->relativeuUli_tag = name_tag;
                    p_req->object_tag = obj_tag;
                    p_req->last_modified = last_modified;
                    p_req->incData_size = 0;
                    p_req->incData_tag = NULL;
                    p_req->security_scheme = security_scheme;
                    p_req->client_id = client_id;
                    p_req->xtra_params = *extra_params;

                    status = QueueHttpRequest(p_req, req_tag);  /* memory for "req_tag" is to be released by HTTP module */
                }
            }
        }
    }

    if (status != OK)
    {
        status = ERROR;

        /* release memory resource if failed to make an request */
        if (name_tag)
        {
            (void)CMIMemoryRelease(&name_tag);
        }

        /********** CQ755370 *********/
        /* Following piece of code is changed to avoid releasing the memory twice. CMI memory
           of HTTP request should be freed if either memory request for name_tag fails or memory
           lock of name_tag or req_tag fails. Otherwise req_tag memory will be released in
           QueueHttpRequest() or DispatchNextHttpRequest() */
        if ((req_tag)&&(NULL == p_name))
        {
            (void)CMIMemoryRelease(&req_tag);
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : HTTAcquireHeaderObject
 *  Description   : dispatch object header request to HTTP if HTTP is not busy
 *                  otherwise, put request into queue
 *  Context       : Called in the context of the OFS Task.
 *
 *  Input Params  : object_name
 *                  last_modified
 *                  validate_obj
 *                  obj_tag
 *                  security_scheme
 *                  extra_params
 *  Output Params : nil
 *  Changes       :
 *  Returns       : OK,
 *                  ERROR
 *
 ******************************************************************************/
STATUS HTTAcquireHeaderObject(HTTPFNCLBK client_id,
        UBYTE      *object_name,
        OFS_HTTP_VALIDATION_MODEL validate_obj,
        OBJ_TAG    obj_tag,
        BOOLEAN    security_scheme,
        HTTP_EXTRA_PARAMS *extra_params)
{
    MEMORY_TAG req_tag = NULL;
    HTTP_REQUEST *p_req;
    MEMORY_TAG name_tag = NULL;
    UBYTE *p_name = NULL;
    STATUS status = ERROR;    /* initialise returned status */

    if (CMIMemoryRequest(&req_tag, NO_DISCARD, sizeof(HTTP_REQUEST)) == OK)
    {
        if (CMIMemoryLock(req_tag, (void**)&p_req) == OK)
        {
            if (CMIMemoryRequest(&name_tag, NO_DISCARD, strlen((char*)object_name) + 1) == OK)
            {
                if (CMIMemoryLock(name_tag, (void**)&p_name) == OK)
                {
                    (void)strcpy((char*)p_name, (char*)object_name);  /* copy name details */
                    (void)CMIMemoryUnlock(name_tag);   /* unlock memory block for name - memory to be released by HTTP module */
                    p_req->req_type = HTTP_EV_HTTP_HEAD;
                    p_req->relativeuUli_tag = name_tag;
                    p_req->object_tag = obj_tag;
                    p_req->last_modified = validate_obj.validation_params.download_time;
                    p_req->incData_size = 0;
                    p_req->incData_tag = NULL;
                    p_req->security_scheme = security_scheme;
                    p_req->client_id = client_id;
                    p_req->xtra_params = *extra_params;
                    status = QueueHttpRequest(p_req, req_tag);  /* memory for "req_tag" is to be released by HTTP module */
                }
            }
        }
    }

    if (status != OK)
    {
        status = ERROR;

        /* release memory resource if failed to make an request */
        if (name_tag)
        {
            (void)CMIMemoryRelease(&name_tag);
        }
        /********** CQ755370 *********/
        /* Following piece of code is changed to avoid releasing the memory twice. CMI memory
           of HTTP request should be freed if either memory request for name_tag fails or memory
           lock of name_tag or req_tag fails. Otherwise req_tag memory will be released in
           QueueHttpRequest() or DispatchNextHttpRequest() */
        if ((req_tag)&&(NULL == p_name))
        {
            (void)CMIMemoryRelease(&req_tag);
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : HTTPost
 *  Description   : dispatch object post request to HTTP if HTTP is not busy
 *                  otherwise, put request into queue
 *  Context       : Called in the context of the OFS Task.
 *
 *  Input Params  : HTTPFNCLBK client_id
 *                  object_name_tag
 *                  data_size
 *                  data_tag
 *                  obj_tag
 *                  security_scheme
 *  Output Params : nil
 *  Changes       :
 *  Returns       : OK,
 *                  ERROR
 *
 ******************************************************************************/
STATUS HTTPost(HTTPFNCLBK client_id,
        MEMORY_TAG object_name_tag,
        ULONG      data_size,
        MEMORY_TAG data_tag,
        OBJ_TAG    obj_tag,
        BOOLEAN    security_scheme,
        HTTP_EXTRA_PARAMS *extra_params)
{
    MEMORY_TAG req_tag= NULL;
    HTTP_REQUEST *p_req = NULL;
    STATUS status = ERROR;           /* initialise returned status */

    if ( data_tag && data_size)
    {
        if(CMIMemoryRequest(&req_tag, 0, sizeof(HTTP_REQUEST)) == OK)
        {
            if(CMIMemoryLock(req_tag, (void**)&p_req) == OK)
            {
                p_req->req_type = HTTP_EV_HTTP_POST;
                p_req->relativeuUli_tag = object_name_tag;
                p_req->object_tag = obj_tag;
                p_req->last_modified = 0;
                p_req->incData_size = data_size;
                p_req->incData_tag = data_tag;
                p_req->security_scheme = security_scheme;
                p_req->client_id = client_id;
                p_req->xtra_params = *extra_params;

                status = QueueHttpRequest(p_req, req_tag);
            }
        }
    }
    if (status != OK)
    {
        status = ERROR;

        /* release memory resource if failed to make an request */
        /********** CQ755370 *********/
        /* Following piece of code is changed to avoid releasing the memory twice.
           CMI memory of HTTP request should be freed if memory lock of req_tag
           fails.Otherwise req_tag memory will be released in QueueHttpRequest()
           or DispatchNextHttpRequest().*/
        if ((req_tag)&&(NULL == p_req))
        {
            (void)CMIMemoryRelease(&req_tag);
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : HTTReadObject
 *  Description   : abort or read object acquired into data memory area
 *  Context       : Called in the context of the OFS Task.
 *
 *  Input Params  : target_obj    OFS tag for item
 *                  ptr_object    pointer to memory where object is to be placed
 *                  object_size   of memory
 *                  abandon_read  TRUE if read is to be abandoned rather than
 *                                read
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
void HTTReadObject(OBJ_TAG target_obj,
        UBYTE   *ptr_object,
        ULONG   object_size,
        BOOLEAN abandon_read)
{
    HTTP_PL_READ_OBJECT read_req_payload;

    read_req_payload.object_tag = target_obj;
    read_req_payload.ptr_object = ptr_object;
    read_req_payload.object_size = object_size;
    read_req_payload.action_status = ACTIVATE_READ; /* preset action_status  */

    if (abandon_read == FALSE)
    {
        read_req_payload.action_status = ABANDON_READ;
    }

    /* send read request to HTTP task */
    (void)OSQEasyPostDlyLoop(&read_req_payload, sizeof(HTTP_PL_READ_OBJECT),HTT_EV_QUEUE,
            OFS_TASK, HTT_TASK, HTTP_EV_READ_OBJ, 1, 0);
}

/*******************************************************************************
 *
 *  Function Name : HTTCancelAcquisition
 *  Description   : This cancels the GET/POST for the specified object, whether
 *                  already in progress or still queued in the pending list.
 *  Context       : Called in the context of the OFS Task.
 *
 *  Input Params  : target_obj  object tag identifying object to be cancelled
 *  Output Params : nil
 *  Changes       :
 *  Returns       : OK     if successfully cancelled
 *                         ...OFS_EV_HTTP_READ_STATUS(READ_FAILED) will be
 *                            returned if the operation had already started
 *                  ERROR  object not found (already complete?)
 *
 ******************************************************************************/
STATUS HTTCancelAcquisition(OBJ_TAG target_obj)
{

    /* NB. This cannot send an event, but must make a direct call
       into httpctsk module so that it can abort any GET/POST that is
       currently in progress or queued */
    return HttpAbortObject(target_obj);
}

/*******************************************************************************
 *
 *  Function Name : HTTReadResponseHdrEntry
 *  Description   : Extracts the content form the header after the entry point
 *                  and returns it through value_ptr.
 *
 *  Parameters    : IN    : UBYTE *hdr_ptr, HTTP Header
 *                  IN    : ULONG hdr_length, HTTP Header length
 *                  IN    : UBYTE *entry_ptr, Entry point
 *                  IN    : ULONG entry_length, Length of the entry
 *                  OUT   : UBYTE *value_ptr, data corresponding to entry
 *                  IN/OUT:ULONG *value_length, length of data extracted.
 *  Changes       : none
 *  Returns       : STATUS OK if success, NOT_OK other wise.
 *
 ******************************************************************************/
STATUS HTTReadResponseHdrEntry(UBYTE *hdr_ptr,
        ULONG hdr_length,
        UBYTE *entry_ptr,
        ULONG entry_length,
        UBYTE *value_ptr,
        ULONG *value_length)
{
    STATUS status = NOT_OK;
    MEMORY_TAG mtag_search_str = NULL;
    MEMORY_TAG  mtag_hdr_str = NULL;
    UBYTE *search_string = NULL;
    UBYTE  *curr_ptr = NULL;
    UBYTE  *header = NULL;
    UBYTE  *buffer_ptr = NULL;
    char lineBuffer[MAX_LINE_LEN];
    ULONG length = 0;

    do
    {
        if((NULL == hdr_ptr)||(NULL == entry_ptr) || (NULL == value_ptr)||(NULL == value_length))
            break;

        if((CMIMemoryRequest(&mtag_search_str, NO_DISCARD, (size_t)(entry_length + 1)))!= OK)
        {
            HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        " HTTReadResponseHdrEntry",
                        "ERROR - CMIMemoryRequest() failed for mtag_search_str !!!! "));
            break;
        }
        if((CMIMemoryRequest(&mtag_hdr_str, NO_DISCARD, (size_t)(hdr_length + 1)))!= OK)
        {
            HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        " HTTReadResponseHdrEntry",
                        " ERROR - CMIMemoryRequest() failed for mtag_hdr_str !!!! "));
            break;
        }

        if((CMIMemoryLock(mtag_search_str, (void **) &search_string))!= OK)
            break;
        if((CMIMemoryLock(mtag_hdr_str, (void **) &header))!= OK)
            break;

        memcpy((void*)search_string, (void*)entry_ptr, entry_length);
        search_string[entry_length]='\0';
        memcpy((void*)header, (void*)hdr_ptr, hdr_length);
        header[hdr_length]='\0';
        buffer_ptr = header;

        while (buffer_ptr < (header + hdr_length))
        {

            lineBuffer[0] = '\0';
            strgetline((char *)buffer_ptr, lineBuffer, CR_LF);
            buffer_ptr += strlen (lineBuffer) + strlen(CR_LF);

            curr_ptr = (UBYTE *)strstrci((char *)lineBuffer, (char *)entry_ptr);

            if(NULL == curr_ptr)
                continue;

            curr_ptr = curr_ptr + entry_length;
            curr_ptr = (UBYTE *)strskp((char *)curr_ptr);

            if(*curr_ptr != TAG_VALUE_SEPARATOR)
                continue;

            curr_ptr++;
            /* To ignore the empty spaces between the tag value separator and the value.  */
            curr_ptr = (UBYTE *)strskp((char *)curr_ptr);
            length = strlen((char *)curr_ptr);

            if(length > *value_length)
            {
                *value_length = length;
                status = ERR_OFS_INSUFFICIENT_MEMORY;
                break;
            }

            memcpy((void *)value_ptr, (void *) curr_ptr, length);
            *value_length = length;
            status = OK;
            break;

        }

        if(NULL == curr_ptr)
        {
            status = ERR_OFS_HEADER_ENTRY_NOT_FOUND;
            break;
        }

    }while(FALSE);

    if(search_string != NULL)
        CMIMemoryUnlock((MEMORY_TAG) mtag_search_str);
    if(header != NULL)
        CMIMemoryUnlock((MEMORY_TAG) mtag_hdr_str);

    if(mtag_search_str !=NULL)
        CMIMemoryRelease((MEMORY_TAG *) &mtag_search_str);
    if(mtag_hdr_str !=NULL)
        CMIMemoryRelease((MEMORY_TAG *) &mtag_hdr_str);

    return status;
}


/******************************************************************************
 *
 *  Function Name : HTTIsStrStdHttpHdrAndConvertToLowerCase
 *  Description   : Converts the input string to lower case and checks whether
 *                  its a standard HTTP header entry or client proprietary.
 *                  HTTP headers are case insensitive, so we can send lower
 *                  case strings.
 *  Parameters    : UBYTE *entry_str_ptr,
 *                  ULONG entry_len,
 *                  BOOLEAN *is_std_entry
 * Returns        : OK incase of success else ERROR.
 ******************************************************************************/
STATUS HTTIsStrStdHttpHdrAndConvertToLowerCase(UBYTE *entry_str_ptr,
        ULONG entry_len,
        BOOLEAN *is_std_entry)
{
    STATUS    status = ERROR;
    ULONG     count = 0;

    if ((entry_str_ptr != NULL) &&
            (entry_len > 0) &&
            (is_std_entry != NULL))
    {
        status = OK;

        /* Converting the input string to lower case */
        while(count < entry_len)
        {
            entry_str_ptr[count] = tolower(entry_str_ptr[count]);
            count++;
        }
        count = 0;
        *is_std_entry = FALSE;
        while(count < STD_ENTRY_LIST_LEN)
        {
            if (memcmp(entry_str_ptr,
                        f_cache_field_name_list[count].tokenText,
                        entry_len) == 0)
            {
                *is_std_entry = TRUE;
                break;
            }
            count++;
        }
    }

    if (status != OK)
    {
        HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "HTTIsStrStdHttpHdrAndConvertToLowerCase",
                    "ERROR - status = %d",
                    status));
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : HTTAttachEntryValueStrAndFormHttpHdr
 *  Description   : Forms a http header entry.
 *                  In this case header is formed from combination of entry and value.
 *  Parameters    : UBYTE *http_hdr_entry_ptr,
 *                  ULONG http_hdr_entry_len,
 *                  UBYTE *entry_str_ptr,
 *                  UBYTE *value_str_ptr
 * Returns        : OK incase of success else ERROR.
 ******************************************************************************/
void HTTAttachEntryValueStrAndFormHttpHdr(UBYTE *http_hdr_entry_ptr,
        ULONG http_hdr_entry_len,
        UBYTE *entry_str_ptr,
        UBYTE *value_str_ptr)
{
    STATUS    status = ERROR;
    const char header_entry_string[] = "%s: %s\r\n";

    if ((http_hdr_entry_ptr != NULL) &&
            (http_hdr_entry_len > 0) &&
            (entry_str_ptr != NULL) &&
            (value_str_ptr != NULL))
    {
        /* Check whether http_hdr_entry_len is proper */
        if (http_hdr_entry_len != ((strlen((const char *)entry_str_ptr) + strlen((const char *)value_str_ptr) + HTTP_HEADER_DELIMITER_AND_SEPARATOR_STR_LEN)))
        {
            HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "HTTAttachEntryValueStrAndFormHttpHdr",
                        "ERROR - Invalid str len"));
        }
        else
        {
            (void)sprintf((char *)http_hdr_entry_ptr, header_entry_string, entry_str_ptr, value_str_ptr);
            status = OK;
        }
    }

    if (status != OK)
    {
        HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "HTTAttachEntryValueStrAndFormHttpHdr",
                    "ERROR - status = %d",
                    status));
    }
}

/******************************************************************************
 *
 *  Function Name : HTTAttachEntryStrAndFormHttpHdr
 *  Description   : Forms a http header entry.
 *                  In this case header is formed from entry string only.
 *  Parameters    : UBYTE *http_hdr_entry_ptr,
 *                  ULONG http_hdr_entry_len,
 *                  UBYTE *entry_str_ptr,
 *  Returns       : OK incase of success else ERROR.
 ******************************************************************************/
STATUS HTTAttachEntryStrAndFormHttpHdr(UBYTE *http_hdr_entry_ptr,
        ULONG http_hdr_entry_len,
        UBYTE *entry_str_ptr)
{
    STATUS    status = ERROR;
    const char header_entry_string[] = "%s\r\n";

    if ((http_hdr_entry_ptr != NULL) &&
            (http_hdr_entry_len > 0) &&
            (entry_str_ptr != NULL))
    {
        /* Check whether http_hdr_entry_len is proper */
        if (http_hdr_entry_len != ((strlen((const char *)entry_str_ptr) + HTTP_HEADER_SEPARATOR_STR_LEN)))
        {
            HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "HTTAttachEntryStrAndFormHttpHdr",
                        "ERROR - Invalid str len"));
        }
        else
        {
            (void)sprintf((char *)http_hdr_entry_ptr, header_entry_string, entry_str_ptr);
            status = OK;
        }
    }

    if (status != OK)
    {
        HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "HTTAttachEntryStrAndFormHttpHdr",
                    "ERROR - status = %d",
                    status));
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name : HTTHeaderSizeForThisEnrtyAndValue
 *  Description   : Returns the header entry size as per entry and value size
 *  Parameters    : ULONG entry_len,
 *                  ULONG value_len,
 *                  ULONG *http_hdr_entry_len
 * Returns        : OK incase of success else ERROR.
 ******************************************************************************/
STATUS HTTHeaderSizeForThisEnrtyAndValue(ULONG entry_len,
        ULONG value_len,
        ULONG *http_hdr_entry_len)
{
    STATUS    status = ERROR;

    if ((entry_len > 0) &&
            (value_len > 0) &&
            (http_hdr_entry_len != NULL))
    {
        status = OK;
        *http_hdr_entry_len = entry_len + value_len + HTTP_HEADER_DELIMITER_AND_SEPARATOR_STR_LEN;
    }
    else
    {
        HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "HTTHeaderSizeForThisEnrtyAndValue",
                    "ERROR - status = %d",
                    status));
    }

    return status;
}

/******************************************************************************
 *
 *  Function Name  : HTTHeaderSizeForThisEnrty
 *  Description    : Returns the header entry size as per entry
 *  Parameters     : ULONG entry_len,
 *                   ULONG *http_hdr_entry_len
 *  Returns        : OK incase of success else ERROR.
 ******************************************************************************/
STATUS HTTHeaderSizeForThisEnrty (ULONG entry_len,
        ULONG *http_hdr_entry_len)
{
    STATUS    status = ERROR;

    if ((entry_len > 0) && (http_hdr_entry_len != NULL))
    {
        status = OK;
        *http_hdr_entry_len = entry_len + HTTP_HEADER_SEPARATOR_STR_LEN;
    }
    else
    {
        HTTPC_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "HTTHeaderSizeForThisEnrty",
                    "ERROR - status = %d",
                    status));
    }

    return status;
}


