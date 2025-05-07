/*****************************************************************************
 *  Copyright (c) 2002 : NDS
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS . without
 *  whose prior written permission its contents must not be published, adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :    Core Phase 3.5
 *  Task/Module Name    :    httpc
 *  File Name           :    httpctsk.c
 *  Author              :    R.Mckee
 *  Creation Date       :    20/11/2002
 *
 *  Description         :    HTTP Client Task.
 *                           Functions within this module are normally called in
 *                           the context of the HTTPC Task.
 *                           EXCEPT:
 *                           QueueHttpRequest() and HttpAbortObject() are called
 *                           ONLY in the context of the OFS task.
 *                           DispatchNextHttpRequest() called ALSO in the context
 *                           of the OFS task.
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *  Issue    Author   Date     Time     Comment
 *
 *  $Revision:   1.10  $$Author:   MCKEER  $$Date:   Apr 29 2003 10:45:54  $
 *
 ******************************************************************************/

/* ANSI includes */
#include <string.h>

#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apiofs.h"     /* APP/OFS function prototypes and definitions */



/* Intermodule includes */
#include "ucos.h"
#include "coretask.h"
#include "cmi_cmm.h"    /* compact memory manager function prototypes and definitions */
#include "coredbg.h"


#ifdef HTTPC_USED
#include "ip_util.h" /* HTTPC/IP utility function prototypes and definitions */
#endif
#include "ofs.h"
#include "ofsevent.h"   /* HTTP/OFS events & payloads */


/* Intramodule includes */
#include "ipevent.h"    /* IP/HTTPC event definitions */
#include "httpcevt.h"   /* HTTPC events & payloads */
#include "httpc.h"
#include "httphdr_stream.h"
#include "httphdr_cache.h"
#include "http_url.h"

#include "mem_obj.h"
#include "http_resp_export.h"

#include "http_header.h"
#include "SocketClass.h"
#include "http_socket.h"
#include "DnsMediator.h"

#include "httpip.h"     /* HTTPC IP interface function prototypes */
#include "httpcrequestpayload.h"
#include "http_dns.h"
#include "httpctsk.h"   /* HTTPC Task data structure and externals */
#include "httpcint.h"   /* HTTPC intra task function prototypes */
#include "httpresponseprocessor_export.h"

#include "socket_selection.h"

/*Latest Arm compilers version >=6, inline specifier allowed on function declarations only.
  For resolving linker errors removed inline at function definition.*/
#if (__GNUC__ >= 6)
#undef INLINE
#define INLINE 
#endif

/*INLINE functions*/
INLINE USHORT GetPortFromInput(NET_LOC *p_dest_host, BOOLEAN security_used);
INLINE BOOLEAN IfProxyIsNotUsed(SERVER_INFO* server_info);
INLINE USHORT GetPortFromServerInfo(SERVER_INFO* server_info, 
                                           BOOLEAN security_used);
INLINE ULONG ConvertObjectTimeoutToTimerTicks(ULONG obj_timeout);

extern UBYTE SecGetMaxSocketSessions(void);
extern void RegisterHttpCbWithPowerMgr(void);
extern void UpdateHttpObject( HTTP_SESSION *HttpSession,HTT_RESULT HttpError);
extern void CloseSessionAndDispatchNext(HTTP_SESSION *HttpSession, 
                                                 BOOLEAN decrement,
                                                 BOOLEAN security_used);
extern void AddLastChunkRequiredToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers);
extern void AddReceiveZeroResponseHandlerToResponseHandler(HEADER_RESPONSE_HANDLER * response_handlers);
extern void IpClearLastError(void);
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
extern STATUS ConnectSocketSession(HTTP_SESSION **HttpSession,
                                           ADDR_OBJECT *addr,
                                           UBYTE addr_count,
                                           BOOLEAN security_used,
                                           BOOLEAN http_is_streamingdata,
                                           NW_DEV_TYPE *http_int_pref);
#else
extern STATUS ConnectSocketSession(HTTP_SESSION **HttpSession,
                                           ADDR_OBJECT *addr,
                                           UBYTE addr_count,
                                           BOOLEAN security_used,
                                           BOOLEAN http_is_streamingdata);
#endif
extern STATUS PostToOfsTask(void *payload, int size_of_payload, int event_to_post);

extern void InitHttpDiagSession(void);
/***********************************
  External variables
 ************************************/

/* HTTPC event queue*/
OS_EVENT *HTT_EV_QUEUE;
OS_EVENT *http_request_queue_sem;

/***********************************
  Local variables
 ************************************/
PENDING_REQ_ENTRY *f_pendlist_head[NUM_HTTP_QUEUES] = {NULL, NULL}; /* start of request pending list */

static UBYTE f_concurrent_requests  = 0;  /* total number of active requests  */
static UBYTE f_secure_requests      = 0;  /* number of active secure requests */
static UBYTE f_max_secure_requests  = 1;  /* maximum number of active secure requests */

/****************************************************************************
 *
 *  Function Name : InitHttpc
 *  Description   : Http client task data initialisation.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void InitHttpc(void)
{

    InitHttpSessions();
    f_concurrent_requests = 0;
    f_secure_requests = 0;
    f_max_secure_requests = SecGetMaxSocketSessions();
    /* maximum number of secure requests must be limited to the total */
    if (f_max_secure_requests > MAX_HTTP_SESSIONS)
    {
        f_max_secure_requests = MAX_HTTP_SESSIONS;
    }

    /* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
    /* Register with Power manger for standby notification */

    RegisterHttpCbWithPowerMgr();

    /* Initialise the request list */
    InitHttpRequestList();
    CreateHttpRequestSem ();
}


/****************************************************************************
 *
 *  Function Name : ActionHttpConfigServer
 *  Description   : register proxy configuration
 *                  The configuration data is received in a malloc'd
 *                  buffer which we are responsible for freeing.
 *                  IPV6 Wild card address is represented by :: or 0:0:0:0:0:0:0:0 as
 *                  mentioned in RFC 3513
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : payload containing memory tag for configuration data
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 *
 ******************************************************************************/
static void ActionHttpConfigServer(HTTP_PL_SERVER_CONFIGURATION *payload)
{
    OFS_PL_HTTP_SERVER_CONFIG_STATUS ofs_payload;
    PROXY_SERVER *p_cfg;
    SERVER_INFO *server_info = NULL;

    ofs_payload.client_id = payload->client_id;
    ofs_payload.server_status = SERVER_NOT_CONFIGURED;
    server_info = payload->server_info;

    /* lock memory to get access to data */
    if (CMIMemoryLock(payload->servCfg_tag, (void**)&p_cfg) == OK)
    {
        if(server_info != NULL)
        {
            /* check if server_domain name is set */
            if ((p_cfg->server_domain == NULL) ||
                    (*(p_cfg->server_domain) == '\0') ||
                    (!strcmp((char *)(p_cfg->server_domain), "0.0.0.0")) ||
                    (!strcmp((char *)(p_cfg->server_domain), "::")) ||
                    (!strcmp((char *)(p_cfg->server_domain), "0:0:0:0:0:0:0:0")))
            {
                /* proxy server is not used */
                server_info->host.host_id[0] = '\0';
                server_info->host.port = TCP_HTTP_PORT;         /* default port for HTTP */
                server_info->host.secure_port = TCP_HTTPS_PORT; /* default port for HTTPS */
                server_info->server_type = NON_PROXY;           /* set server type to be non_proxy */
            }
            else
            {
                /* update server info with details supplied */
                (void)strcpy((char *)server_info->host.host_id, (char *)p_cfg->server_domain);
                server_info->host.port = p_cfg->port;               /* store server normal port */
                server_info->host.secure_port = p_cfg->secure_port; /* store server secure port */
                server_info->server_type = PROXY;                   /* set server type to be proxy */
            }
            ofs_payload.server_status = SERVER_CONFIGURED;
        }
    }

    (void)OSQEasyPost(&ofs_payload,
            sizeof(OFS_PL_HTTP_SERVER_CONFIG_STATUS),
            OFS_EV_QUEUE,
            HTT_TASK,
            OFS_TASK,
            OFS_EV_HTTP_SERVER_CONFIG_STATUS);

    /* Now free the buffer in which OFS passed us the config params */
    (void)CMIMemoryRelease(&payload->servCfg_tag);

}


/****************************************************************************
 *
 *  Function Name : ActionHttpUserAgentConfig
 *  Description   : Save User Agent (ie. Browser) name
 *                  The user agent data is received in a malloc'd
 *                  buffer which we are responsible for freeing.
 *  Context       : Called in the context of the HTTP Task.
 *
 *  Input Params  : payload containing memory tag for user agent data
 *
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ActionHttpUserAgentConfig(HTTP_PL_USER_AGENT_CONFIG *payload)
{
    /* First, we must release any existing User Agent name buffer */
    if (payload->htt_conn_entry->user_agent_tag)
    {
        (void)CMIMemoryRelease(&payload->htt_conn_entry->user_agent_tag);
    }

    /* Now we simply save the tag passed in */
    payload->htt_conn_entry->user_agent_tag = payload->userAgent_tag; /* NULL if none */
}

/******************************************************************************
 *
 *  Function Name :    HandleHttpRequest
 *  Description   :        Process an HTTP request - Sends a message to util task for resolving host name.
 *
 *  Context       :        Called in the context of the HTTP Task
 *
 *  Input Params  :        payload     Contains object reference and other info for
 *                                             constructing an HTTP Request message
 *  Output Params :    none
 *  Changes       :        none
 *  Returns       :         void
 *
 ******************************************************************************/
static void HandleHttpRequest(HTTP_PL_HTTP_REQUEST *payload)
{
    UBYTE               *URL = NULL;
    HTTP_CONNECTION     *htt_conn_entry = NULL;
    HTTP_REQUEST        *http_req = NULL;
    STATUS              dns_status = OK;
    HTTP_URL            self;  

    if(CMIMemoryLock(payload->http_req_tag, (void **)&http_req) == OK)
    {
        /* process request */
        if (CMIMemoryLock(http_req->relativeuUli_tag, (void**)&URL) == OK)
        {       
            if((htt_conn_entry = GetHttpConnectionByClientId(http_req->client_id)) != NULL)
            {
                HttpUrl_Init(&self,
                             (const char*)URL,
                             http_req->security_scheme,
                             htt_conn_entry->server_info.server_type);

                HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            "HandleHttpRequest",
                            "ResolvePathString() returned url as = %s",self.net_loc.host_id));

                if (IfProxyIsNotUsed(&(htt_conn_entry->server_info)))
                    dns_status = ResolveDNSRequest(payload,self.net_loc.host_id,http_req,URL);
                else
                    dns_status = ResolveDNSRequest(payload,htt_conn_entry->server_info.host.host_id,http_req,URL);

                if(http_req->relativeuUli_tag != NULL)
                    CMIMemoryUnlock(http_req->relativeuUli_tag);

                HttpUrl_UnInit(&self);
                
            }
            
        }
        else
        {
            HTTPC_MSG((CORE_SEVERITY_CRITICAL,
                        INS_FILE_LINE,
                        "HandleHttpRequest",
                        "ERROR - CMIMeomoryLock() FAILED for http_req->relativeuUli_tag \n"));

            if((NULL != http_req)&&(NULL != payload->http_req_tag))
                CMIMemoryUnlock(payload->http_req_tag);
        }
    }

    if((dns_status != OK) && (http_req != NULL))
    {
        /*when status is not ok we free the uli memory. in success case the memory is freed
                when the response is received from the HTTP server*/
        if(http_req->relativeuUli_tag != NULL)
        {
            (void)CMIMemoryRelease(&http_req->relativeuUli_tag);
            http_req->relativeuUli_tag = NULL;
        }

        if(payload->http_req_tag != NULL)
        {
            (void)CMIMemoryRelease(&payload->http_req_tag);
            payload->http_req_tag = NULL;
        }
    }

}

/******************************************************************************
 *
 *  Function Name : ActionHttpRequest
 *  Description   : Process an HTTP request - to acquire or post an object to
 *                  the Web Server
 *  Context       : Called in the context of the HTTP Task
 *
 *  Input Params  : payload     Contains object reference and other info for
 *                              constructing an HTTP Request message
 *  Output Params : none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
static void ActionHttpRequest(HTTP_PL_HTTP_REQUEST *payload)
{

    if(NULL != payload)
    {
        HandleHttpRequest(payload);
    }
}

/****************************************************************************
*
*  Function Name:  CopyAddressObjectFromDnsResponse   
*  Description   :    copies IP address and port number from DNS response to ADDR_OBJECT.
*  Parameters    :
*  Returns       :
*    
*****************************************************************************/
static UBYTE CopyAddressObjectFromDnsResponse(DNS_RESP *dns_resp,
                                                            ADDR_OBJECT* address_to_copy,
                                                            USHORT port)
{

    UBYTE indx;

    for(indx=0; indx<MAX_HTTP_DNS_ADDRESSES_SUPPORTED; indx++)
    {       
        if(0 != strcmp((char *)dns_resp->ip_addr[indx],"\0"))
        {     
            address_to_copy->port = port;
            strcpy(address_to_copy->ip_addr, (const char*)dns_resp->ip_addr[indx]);
            address_to_copy->address_type = dns_resp->address_type;
            address_to_copy++;
        }
        else
        {
            break;
        }
    }
    return indx;
}

/******************************************************************************
 *
 *  Function Name :     ConnectHTTP
 *  Description   :         attempt to make a socket connection to the server domain
 *  Context       :         Called in the context of the HTTP Task.
 *
 *  Input Params  :     p_dest_host     NET_LOC pointer
 *                      HttpSession     address of a HTTP_SESSION pointer
 *                      security_used     TRUE/FALSE
 *                      server_info     server details
 *                      addr  - pointer to a list of ip addresses of server
 *
 *  Output Params : none
 *
 *  Changes       :
 *  Returns       : OK :- When socket conect successfully
 *                  ERROR :- When there is an error connecting to a socket
 *
 ******************************************************************************/
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
 static STATUS ConnectHttp(NET_LOC *p_dest_host,
                               HTTP_SESSION **HttpSession,
                               BOOLEAN security_used,
                               BOOLEAN http_is_streamingdata,
                               NW_DEV_TYPE *http_int_pref,
                               SERVER_INFO server_info,
                               DNS_RESP *dns_resp)
#else                               
static STATUS ConnectHttp(NET_LOC *p_dest_host,
                              HTTP_SESSION **HttpSession,
                              BOOLEAN security_used,
                              BOOLEAN http_is_streamingdata,
                              SERVER_INFO server_info,
                              DNS_RESP *dns_resp)
#endif                              
{

    ADDR_OBJECT     addr_obj[MAX_HTTP_DNS_ADDRESSES_SUPPORTED];
    USHORT          port;
    UBYTE           number_of_address_copied = 0;

    
    *HttpSession = NULL;    
    IpClearLastError();/* clear any previous HTTP socket error */
    memset(addr_obj , 0 , sizeof(addr_obj));

    if (IfProxyIsNotUsed(&server_info))
        port = GetPortFromInput(p_dest_host, security_used);
    else
        port = GetPortFromServerInfo(&server_info,security_used);

    number_of_address_copied = CopyAddressObjectFromDnsResponse(dns_resp, addr_obj, port);

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT 
    return ConnectSocketSession(HttpSession,
                                addr_obj,
                                number_of_address_copied,
                                security_used,
                                http_is_streamingdata,
                                http_int_pref);
#else
    return ConnectSocketSession(HttpSession,
                                addr_obj,
                                number_of_address_copied,
                                security_used,
                                http_is_streamingdata);
#endif
}

/****************************************************************************
 *
 *  Function Name : HttpcTask
 *  Description   :
 *
 *  Input Params  : pdata (not used, needed to satisfy the kernel's task def)
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void HttpcTask(void *pdata)
{
    OSMsg *msg;
    UBYTE err;
    ULONG event;
    void *payload;

    /* Wait for the task synchronisation semaphore */
    OSSemPend (task_sync_sem, OS_NO_TIMEOUT, &err);

    /* initialise data for HTTPC  */
    InitHttpc();
    InitHttpDiagSession();

    /* Now return the semaphore back to the system */
    (void)OSSemPost(task_sync_sem);

    for(;;)
    {

        msg = (OSMsg *)OSQPend(HTT_EV_QUEUE, OS_NO_TIMEOUT, &err);

        event = msg->msg_ev;
        payload = msg->msg_pl;

        switch (event)
        {
            case HTTP_EV_POLL_TIMER:
                ProcessSocketsOnTimerExpiry();
                break;

            case HTTP_EV_ABORT_OBJECT:
                ActionAbortObject((HTTP_PL_ABORT_OBJECT *)payload);
                break;

            case HTTP_EV_SUSPEND_OBJECT:
                ActionSuspendObject((HTTP_PL_SUSPEND_OBJECT *)payload);
                break;

            case HTTP_EV_SERVER_CONFIGURATION:
                ActionHttpConfigServer((HTTP_PL_SERVER_CONFIGURATION *)payload);
                break;

            case HTTP_EV_USER_AGENT_CONFIG:
                ActionHttpUserAgentConfig((HTTP_PL_USER_AGENT_CONFIG *)payload);
                break;

            case HTTP_EV_HTTP_GET:
            case HTTP_EV_HTTP_HEAD:
            case HTTP_EV_HTTP_POST:
                ActionHttpRequest((HTTP_PL_HTTP_REQUEST *)payload);
                break;
            case HTTP_EV_DNS_RESP:
                ActionHttpDNSResponse((DNS_RESP_PL *)payload);
                break;
            case HTTP_EV_READ_OBJ:
                ActionHttpReadObj((HTTP_PL_READ_OBJECT *)payload);
                break;

#ifndef ENABLE_IP_MPF_SUPPORT
            case HTTP_EV_OPEN_COMM_LINK:
                ActionHttpOpen((HTTP_PL_OPEN_COMM_LINK *)payload);
                break;

            case HTTP_EV_OPEN_COMM_LINK_EX:
                ActionHttpOpenEx((HTTP_PL_OPEN_COMM_LINK *)payload);
                break;
            case HTTP_EV_CONFIG_RETURN_PATH:
                ActionHttpConfigReturnPath((HTTP_PL_RETURN_PATH_CONFIGURATION *)payload);
                break;

            case HTTP_EV_CLOSE_COMM_LINK:
                CloseAllSocketsOfClient((HTTP_PL_CLOSE_COMM_LINK *)payload);
                ActionHttpClose((HTTP_PL_CLOSE_COMM_LINK *)payload);
                break;

            case IP_EV_INTERFACE_STATUS:
                ActionIpInterfaceStatus((IP_PL_INTERFACE_STATUS *)payload);
                break;
#if defined(ENABLE_BRIDGE_SUPPORT)
            case IP_EV_SUB_INTERFACE_STATUS:
                ActionIpSubInterfaceStatus((IP_PL_SUB_INTERFACE_STATUS *)payload);
                break;
#endif
            case IP_EV_RETRIGGER_IP_ACQUISITION:
                ActionRetriggerIPAcquisition(msg->mailbox, msg->mb_count);
                break;

                /* CQ 1115232 - Added USB ACM device support */
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_WIFI_SUPPORT)
            case IP_EV_PNP_NETWORK_DEVICE_UPDATE:
                ActionHttpUpdatePnPNetworkDevice(payload);
                break;
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI  || ENABLE_JUNGO_USB_SUPPORT || ENABLE_WIFI_SUPPORT*/

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT) || defined(ENABLE_USB_ETHERNET_SUtrecksockePPORT_FOR_CDI)
            case IP_EV_PNP_DEVICE_CARRIER_STATUS:
                ActionHttpUpdatePnPDeviceCarrierStatus(payload);
                break;
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI  || ENABLE_JUNGO_USB_SUPPORT */

                /*CQ861259: PDL - asset download stuck at 0% ..*/
            case IP_EV_ETHERNET_DHCP_STATUS_UPDATE:
                ActionHttpUpdateEthernetDhcpStatus ((IP_PL_ETHERNET_DHCP_STATUS_UPDATE *)payload);
                break;
#endif /* ENABLE_IP_MPF_SUPPORT */
                /* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
            case HTTP_EV_CLOSE_SOCKETS:
                ActionHttpCloseSockets(payload, msg->mailbox, msg->mb_count);
                break;

            default:
                break;
        }
        /*Free the OS msg buffer*/
        OSFreeMsgBuffer(msg);
    }
}
void CreateHttpRequestSem(void)
{
    http_request_queue_sem =  OSSemCreate(1);
}

BOOLEAN IsPendingRequestToBeDispatched (void)
{
    if (f_concurrent_requests < MAX_HTTP_SESSIONS)
    {
        return TRUE;
    }
    return FALSE;
}

void CompareAcqPriorityAndAppendRequest (PENDING_REQ_ENTRY *p_Entry, BOOLEAN security_used)
{
    PENDING_REQ_ENTRY **p_pointer;
    PENDING_REQ_ENTRY *p_current;

    /* get head of appropriate link */
    p_pointer = &f_pendlist_head[security_used];

    /* move through the link to find the end */
    for (p_current = *p_pointer;
            p_current != NULL;
            p_pointer = &p_current->next, p_current = *p_pointer)
    {
        /* Priority Queue */
        if(p_current->p_req->xtra_params.http_acq_priority > p_Entry->p_req->xtra_params.http_acq_priority)
        {
            *p_pointer = p_Entry;
            p_Entry->next = p_current;
            break;
        }
    }
    /* hooks new entry to link */
    *p_pointer = p_Entry; /* p_pointer now indicates the 'next' pointer that we need to link from */
}

STATUS AddNewRequestToQueueAndDispatch (PENDING_REQ_ENTRY *p_Entry, BOOLEAN security_used)
{
    STATUS status = OK;
    BOOLEAN dispatch_request = FALSE;
    UBYTE err = 0;

    /* enter prevention in avoiding interference from OFS task calls to HttpAbortObject.. */
    OSSemPend (http_request_queue_sem, 0, &err);

    CompareAcqPriorityAndAppendRequest (p_Entry, security_used);                

    dispatch_request = IsPendingRequestToBeDispatched ();

    OSSemPost(http_request_queue_sem);

    /* exit prevention in avoiding interference from OFS task calls to HttpAbortObject.. */
    /* Kick off next request if permitted */
    if (dispatch_request)
    {
        status = DispatchNextHttpRequest(FALSE, security_used);
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : QueueHttpRequest
 *  Description   : Appends an HTTP(S) request to the end of the appropriate
 *                  pending list, then attempts to dispatch the request to the
 *                  HTTPC Task if the maximum number of concurrent requests has
 *                  not been reached.
 *  Context       : Called only in the context of the OFS Task
 *
 *  Input Params  : p_NewReq    An http request to be added to a pending list
 *                  NewReq_tag  memory tag identifies the memory allocated for
 *                  the "p_NewReq"
 *  Output Params : none
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/
STATUS QueueHttpRequest(HTTP_REQUEST *p_NewReq, MEMORY_TAG NewReq_tag)
{
    STATUS status = ERROR;

    PENDING_REQ_ENTRY *p_Entry;

    /* allocate memory for the new request */
    p_Entry = (PENDING_REQ_ENTRY*)APIPseudoMalloc(sizeof(PENDING_REQ_ENTRY));

    if ( p_Entry != NULL )
    {
        p_Entry->req_tag = NewReq_tag;  /* keep this tag for memory release later */
        p_Entry->p_req = p_NewReq;
        p_Entry->next = NULL;

        status = AddNewRequestToQueueAndDispatch ( p_Entry, p_NewReq->security_scheme);

    }
    else  /********** CQ755370 *********/
    {
        if(p_NewReq->relativeuUli_tag)
        {
            (void)CMIMemoryRelease(&(p_NewReq->relativeuUli_tag));
        }

        /* CMI memory for HTTP request should be freed if APIPseudoMalloc() fails */
        (void)CMIMemoryRelease(&NewReq_tag);
    }

    return (status);

}


void DecrementConcurrentHttpRequestCount (BOOLEAN security_used)
{
    /* CQ 992757 - when counter is 0 and if we decrement it further,
       the value was rounding off to 255 as it is unsigned char */
    if (security_used && (f_secure_requests > 0))
    {
        f_secure_requests--;
    }
    else if (f_concurrent_requests > 0)
    {
        f_concurrent_requests--;
    }
}

void IncrementConcurrentSecureHttpRequestCount (void)
{
    f_secure_requests++;
}

/* non-secured http request */
void IncrementConcurrentNonSecureHttpRequestCount (void)
{
    f_concurrent_requests++;
}

PENDING_REQ_ENTRY * GetNextEntryFromNonSecureHttpRequestQueue (void)
{
    PENDING_REQ_ENTRY *p_Entry = NULL;

    /* share the socket session(s) - send a normal request */
    p_Entry = f_pendlist_head[HTTP_REQUEST_Q];
    f_pendlist_head[HTTP_REQUEST_Q] = p_Entry->next; /* update pendlist */

    return p_Entry;
}

/* HTTPS */
PENDING_REQ_ENTRY * GetNextEntryFromSecureHttpRequestQueue (void)
{
    PENDING_REQ_ENTRY *p_Entry = NULL;
    /* share the socket session(s) - send a normal request */
    p_Entry = f_pendlist_head[HTTPS_REQUEST_Q];
    f_pendlist_head[HTTPS_REQUEST_Q] = (p_Entry)->next; /* update pendlist */

    return p_Entry;
}

PENDING_REQ_ENTRY * GetNextEntryFromPendingRequestQueue(BOOLEAN security_used)
{
    PENDING_REQ_ENTRY *p_Entry = NULL;

    /* get an entry from the pending list - check secure requests first */
    if (((f_pendlist_head[HTTPS_REQUEST_Q] != NULL) &&
                (f_secure_requests < f_max_secure_requests) ))
    {
        /* ok to send a secure request */
        // f_concurrent_requests++;
        if ((security_used) && (f_pendlist_head[HTTP_REQUEST_Q] != NULL))
        {
            IncrementConcurrentNonSecureHttpRequestCount (); 
            p_Entry = GetNextEntryFromNonSecureHttpRequestQueue ();
        }
        else
        {
            /* send a secure request */
            IncrementConcurrentSecureHttpRequestCount ();
            p_Entry = GetNextEntryFromSecureHttpRequestQueue ();
        }
    }
    else  /********** CQ755370 *********/
    {
        /* no secure requests or reached max - check for a normal request */
        if (f_pendlist_head[HTTP_REQUEST_Q] != NULL)
        {
            IncrementConcurrentNonSecureHttpRequestCount (); 
            p_Entry = GetNextEntryFromNonSecureHttpRequestQueue ();
        }
    }
    return p_Entry;
}

USHORT PostHttpRequestToHttpTaskToTrigger (PENDING_REQ_ENTRY *p_Entry)
{
    USHORT status = NOT_OK;
    HTTP_REQUEST *http_req;
    HTTP_PL_HTTP_REQUEST payload;
    MEMORY_TAG http_req_tag;

    if((status = CMIMemoryRequest(&http_req_tag, 0, sizeof(HTTP_REQUEST))) == OK)
    {
        if((status = CMIMemoryLock(http_req_tag, (void **)&http_req)) == OK)
        {
            memcpy(http_req, p_Entry->p_req, sizeof(HTTP_REQUEST));

            CMIMemoryUnlock(http_req_tag);

            payload.http_req_tag = http_req_tag;

            /* payload size was exceeding 64 bytes
               which was causing OSQEasyPost to fail on HDI Box
               so payload is changed to have the memory tag
               instead of entire http request stucture*/

            postToHttpTask(&payload,
                    sizeof(HTTP_PL_HTTP_REQUEST),
                    p_Entry->p_req->req_type);
        }
        else
        {
            /* release the memory created to store http request details */
            (void)CMIMemoryRelease(&http_req_tag);
        }
    }

    return status;

}

/*******************************************************************************
 *
 *  Function Name : DispatchNextHttpRequest
 *  Description   : check if any object requests are queued to be sent to HTTP
 *  Context       : Called in the context of the HTTPC Task
 *                  (with decrement = TRUE) whenever object acquisition fails,
 *                  aborts, or Read completes.
 *                  It is also called from QueueHttpRequest()
 *                  (with decrement = FALSE).
 *
 *  Input Params  : decrement     TRUE/FALSE
 *                  security_used TRUE/FALSE
 *  Output Params : none
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *
 ******************************************************************************/
STATUS DispatchNextHttpRequest(BOOLEAN decrement, BOOLEAN security_used)
{
    PENDING_REQ_ENTRY *p_Entry= NULL;
    STATUS status = OK;
    UBYTE err = 0;

    OSSemPend (http_request_queue_sem, 0, &err);  /* prevent interference from OFS task calls to HttpAbortObject.. */

    if (decrement)
    {
        DecrementConcurrentHttpRequestCount (security_used);
    }

    p_Entry = GetNextEntryFromPendingRequestQueue (security_used);

    OSSemPost (http_request_queue_sem); /* prevent interference from OFS task calls to HttpAbortObject.. */

    if ( p_Entry != NULL )
    {
        status = PostHttpRequestToHttpTaskToTrigger (p_Entry);
        /* release memory for request and entry to link list */
        (void)CMIMemoryRelease(&p_Entry->req_tag);

        APIPseudoFree(p_Entry);

    }
    return (status);
}

/****************************************************************************
 *
 *  Function Name : HttpAbortObject
 *  Description   : Searches for the request in the queues and deletes it if
 *                  found, otherwise it may already have been picked off by
 *                  the HTTP task, if so we abort the socket session.
 *  Context       : Called in the context of the OFS Task.
 *
 *  Input Params  : target_obj    OBJ_TAG identifying object to be aborted
 *  Output Params : none
 *  Changes       :
 *  Returns       : OK
 *                  ERROR
 *                  ERR_OFS_OBJ_IN_USE
 *
 ******************************************************************************/
STATUS HttpAbortObject(OBJ_TAG target_obj)
{
    STATUS status = ERROR;    /* initialise returned status */
    PENDING_REQ_ENTRY **p_pointer;
    PENDING_REQ_ENTRY *p_current;
    HTTP_PL_ABORT_OBJECT payload;
    UBYTE http_q = (UBYTE)HTTP_REQUEST_Q;

    OSEnterCritical();     /* keep chain handling thread-safe */
    while ((http_q < (UBYTE)NUM_HTTP_QUEUES) && (status != OK))
    {
        p_pointer = &f_pendlist_head[http_q];
        for (p_current = *p_pointer;
                p_current != NULL;
                p_pointer = &p_current->next, p_current = *p_pointer)
        {
            if (p_current->p_req->object_tag == target_obj)
            {
                HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "HttpAbortObject", "request deleted "));

                /* Delete this request from the pending list */
                *p_pointer = p_current->next; /* copy forward link to previous pointer */
                OSExitCritical();

                /* ULive02060765 */
                if(p_current->p_req->relativeuUli_tag)
                {
                    (void)CMIMemoryRelease(&(p_current->p_req->relativeuUli_tag));
                }
                (void)CMIMemoryRelease(&p_current->req_tag);    /* release request memory */
                APIPseudoFree(p_current);                       /* release pending entry memory */
                status = OK;
                break;                        /* look no further */
            }
        }

        http_q++;
    }

    /* Not found in queues - perhaps it is being actively fetched */
    if (status != OK)
    {
        /* Still in OS CRITICAL */
        OSExitCritical();
        payload.object_tag = target_obj;

        if(!postToHttpTaskWithRet(&payload, sizeof(HTTP_PL_ABORT_OBJECT), HTTP_EV_ABORT_OBJECT))
        {
            status = ERR_OFS_OBJ_IN_USE;
        }
    }

    return (status);

}


INLINE BOOLEAN IsMethod_GET(HTTP_REQUEST_OBJECT *Request)
{
    return ((HTTP_EV_HTTP_GET == Request->Method)? TRUE : FALSE);
}
INLINE BOOLEAN IsMethod_HEAD(HTTP_REQUEST_OBJECT *Request)
{
    return ((HTTP_EV_HTTP_HEAD == Request->Method)? TRUE : FALSE);
}
INLINE BOOLEAN IsMethod_POST(HTTP_REQUEST_OBJECT *Request)
{
    return ((HTTP_EV_HTTP_POST == Request->Method)? TRUE : FALSE);
}

void SetRedirectionNumber(HTTP_SESSION *HttpSession,HTTP_REQUEST *http_req)
{ 
    HTTP_REQUEST_OBJECT *Request = &(HttpSession->Request);

    if (IsMethod_GET(Request) || IsMethod_HEAD(Request))
    {
        HttpSession->acq_params.redirection_prop.num_redirects
            = min(http_req->xtra_params.redirection_prop.num_redirects,HTTP_MAX_REDIRECTS);
    }
    else if (IsMethod_POST(Request))
    {
        HttpSession->acq_params.redirection_prop.num_redirects = 0;
    }

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"SetRedirectionNumber",
                "num_redirects = [%d]",HttpSession->acq_params.redirection_prop.num_redirects));


    if(HttpSession->acq_params.redirection_prop.num_redirects > 0)
    {
        AddRedirectionHandlerToResponseHandler(&HttpSession->response_handler);
    }
}

INLINE void DoNotCacheIfRequestIsAQuery(HTTP_URL *URLObject,HTTP_SESSION *HttpSession)
{
    /* if the request contains parameters, do not retrieve a cached page
       if the request is for streaming, no need to cache */
    if(strchr((const char *)URLObject->uri, '?') != NULL)               
        HttpSession->parsed_response.content.IsCacheble = FALSE;               
}

/******************************************************************************
 *
 *  Function Name :    ConnectAndInitHttpRequest
 *  Description   :       Process an HTTP request - acquire or post an object to
 *                            the Web Server.
 *  Context       :       Called in the context of the HTTP Task
 *
 *  Input Params  :     dns_resp     Contains handle to HTTP request and ip address of the host
 *                      http_req   Contains the HTTP request data
 *                      p_relativeUli Contains the ULI to be connected to
 *
 *  Output Params :    none
 *  Changes       :      none
 *  Returns       :       STATUS :- OK on success and NOT_OK on failure
 *
 ******************************************************************************/
STATUS ConnectAndSendHttpRequest(DNS_RESP *dns_resp,
                                         HTTP_REQUEST *http_req,
                                         UBYTE *InputURL)
{
    HTTP_URL        URLObject;
    HTT_RESULT      result = HTT_NO_INTERNAL_RESOURCE;
    STATUS          status = MEMORY_ERROR;
    HTTP_SESSION    *HttpSession = NULL;
    HTTP_CONNECTION *htt_conn_entry = NULL;    

    if(dns_resp->dns_status == OK)
    {
        if((htt_conn_entry = GetHttpConnectionByClientId(http_req->client_id)) != NULL)
        {

            HttpUrl_Init(&URLObject,
                         (const char*)InputURL,
                         http_req->security_scheme,
                         htt_conn_entry->server_info.server_type);

            HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "ConnectAndSendHttpRequest",
                        "ConnectHttp connecting to ip[%s]",dns_resp->ip_addr[0]));

            /* get a socket connection for this session */
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT  /*passing interface perference for multi-if support*/
            status = ConnectHttp(&(URLObject.net_loc),
                                 &HttpSession,
                                 http_req->security_scheme,
                                 http_req->xtra_params.http_is_streaming_data,
                                 http_req->xtra_params.http_interface_preference.nw_pref,
                                 htt_conn_entry->server_info,
                                 dns_resp);                               
#else
            status = ConnectHttp(&(URLObject.net_loc),
                                 &HttpSession,
                                 http_req->security_scheme,
                                 http_req->xtra_params.http_is_streaming_data,
                                 htt_conn_entry->server_info,
                                 dns_resp);                               
#endif

            if (status != OK)
            {
                result = (HTT_RESULT)ProcessHttpSocketError(&(HttpSession->http_socket_object));
                UpdateHttpObject(HttpSession,result);

                HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            "ConnectAndSendHttpRequest",
                            "ERROR - ConnectHttp() returns status = %d, result = %d ",
                            status,
                            result));

            }
            else if (HttpSession != NULL)
            {
                InitResponseHandlerToDefault(&(HttpSession->response_handler));
                InitHttpObject(HttpSession,http_req);                
                DoNotCacheIfRequestIsAQuery(&URLObject,HttpSession);
                SetRedirectionNumber(HttpSession,http_req);               

                /* Create an Http request */
                status = CreateHttpRequest(HttpSession,
                                           &URLObject,
                                           htt_conn_entry);

            }

            HttpUrl_UnInit(&URLObject);

        }
    }

    /* Remove the HTTP request form request list */
    RemoveHttpRequest(dns_resp->handle);

    if( OK != dns_resp->dns_status)
        result = HTT_DNS_NAME_RESOLVE_ERROR;

    /* http_req was already prepared earlier, we only post it if the status is not OK*/
    if ( status == OK )
    {
        SetExtendedError(FAULT_HTTP, NO_ERROR);
    }
    else if( http_req != NULL )
    {
        HttpPostResultToOFS(http_req,result);
        (void)DispatchNextHttpRequest(TRUE,http_req->security_scheme);
    }

    HTTPC_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                "ConnectAndSendHttpRequest",
                "Exit - returns status = %d",status));

    return status;
}

/******************************************************************************
 *
 *  Function Name : ConvertObjectTimeoutToTimerTicks
 *
 *  Description   : Returns the timeout in terms of timer ticks
 *  Input Params  : ULONG obj_timeout
 *
 *  Output Params : none
 *  Returns       : ULONG
 ******************************************************************************/
INLINE ULONG ConvertObjectTimeoutToTimerTicks(ULONG obj_timeout)
{
    return ((obj_timeout / RTC_TIMER_UNITS_MS) / RTC_TIMER_TICKS);
}

void InitHttpcAcquisitionParams(HTTP_ACQUISITION_PARAMS   *acq_params, HTTP_REQUEST *http_req)
{
    HTTP_EXTRA_PARAMS *xtra_params = &http_req->xtra_params;

    /* initialise session acquisition params  */
    (void)memset(acq_params, 0, sizeof(HTTP_ACQUISITION_PARAMS));

    if (TRUE == xtra_params->client_provides_memory)
    {
        acq_params->ReadDataToMemory    = ReadDataToClientMemory;
        acq_params->ReadObjectToMemory  = ReadObjectToClientMemory;
    }
    else
    {
        acq_params->ReadDataToMemory    = ReadDataToOFSMemory;        
        acq_params->ReadObjectToMemory  = ReadObjectToOFSMemory;
    }
    acq_params->client_provides_memory           = xtra_params->client_provides_memory;
    acq_params->notify_cb                        = http_req->client_id;
    acq_params->http_response_hdr_req            = xtra_params->http_response_hdr_req;
    acq_params->obj_acquisition_timeout          = ConvertObjectTimeoutToTimerTicks(xtra_params->obj_acquisition_timeout);
    acq_params->http_client_proprietary_hdr_size = xtra_params->http_client_proprietary_hdr_size;
    acq_params->http_client_proprietary_hdr_tag  = xtra_params->http_client_proprietary_hdr_tag;
    acq_params->http_std_or_full_hdr_size        = xtra_params->http_std_or_full_hdr_size;
    acq_params->http_std_or_full_hdr_tag         = xtra_params->http_std_or_full_hdr_tag;
    acq_params->header_type_bitmask              = xtra_params->header_type_bitmask;
    acq_params->http_last_chunk_required         = xtra_params->http_last_chunk_required;
    acq_params->http_error_resp_required         = xtra_params->http_error_resp_required;
    acq_params->validation_object                = xtra_params->validation_obj;    
}

void InitRequestObject(HTTP_REQUEST_OBJECT *Request,HTTP_REQUEST *http_req)
{
    Request->Method         = http_req->req_type;
    Request->last_modified  = http_req->last_modified;
    Request->URL_tag        = http_req->relativeuUli_tag;
    Request->postData_tag   = http_req->incData_tag;
    Request->postData_size  = http_req->incData_size;
}

void InitHttpSocketObject(HTTP_SOCKET_OBJECT *http_socket_object,HTTP_REQUEST *http_req)
{
    http_socket_object->IsSecureSocket          = http_req->security_scheme;
    http_socket_object->download_priority       = http_req->xtra_params.http_download_priority;
    http_socket_object->read_small_chunks       = FALSE;
    http_socket_object->http_is_streaming_data  = http_req->xtra_params.http_is_streaming_data;

}
void InitRespBufferObject(RESPONSE_BUFFER_OBJECT *resp_buff_obj)
{
    resp_buff_obj->client_buffer            = NULL;
    resp_buff_obj->client_buffer_size       = 0;   
}

void InitHeaderBufferObject(HEADER_BUFFER_OBJECT *header_buff_obj)
{

    header_buff_obj->hdr_mem_obj.tag  = NULL;   
    header_buff_obj->curr_indx_to_buffer     = 0;
}

void InitHttpObject(HTTP_SESSION *HttpSession,HTTP_REQUEST *http_req)
{
    HttpSession->obj_tag = http_req->object_tag; /* save OFS object tag */

    InitHttpSocketObject(&(HttpSession->http_socket_object),http_req);
    InitHttpcAcquisitionParams(&(HttpSession->acq_params), http_req);
    InitRequestObject(&(HttpSession->Request),http_req);  
    InitHeaderBufferObject(&(HttpSession->header_buff_obj));
    InitRespBufferObject(&(HttpSession->resp_buff_obj));

    if (TRUE == http_req->xtra_params.client_provides_memory)
    {
        AddDownloadCompleteHandlerToResponseHandler(&HttpSession->response_handler);
        AddDownloadStatusHandlerToResponseHandler(&HttpSession->response_handler);
    }

    if(http_req->xtra_params.http_error_resp_required == TRUE)
    {
        AddErrorResponseHandlerToResponseHandler(&HttpSession->response_handler);
    }
    if(http_req->xtra_params.enable_sgw_processing == TRUE)
    {
        AddSgwProcessorToResponseHandler(&HttpSession->response_handler);
    }

    if(TRUE == http_req->xtra_params.http_last_chunk_required)
    {
        AddLastChunkRequiredToResponseHandler(&HttpSession->response_handler);
        AddReceiveZeroResponseHandlerToResponseHandler(&HttpSession->response_handler);
    }
}

INLINE USHORT GetPortFromInput(NET_LOC *p_dest_host, BOOLEAN security_used)
{
    if (security_used)
        return p_dest_host->secure_port;

    return p_dest_host->port;
}
INLINE BOOLEAN IfProxyIsNotUsed(SERVER_INFO* server_info)
{
    return (BOOLEAN)(server_info->server_type != PROXY);
}
INLINE USHORT GetPortFromServerInfo(SERVER_INFO* server_info, BOOLEAN security_used)
{
    if (security_used)
        return  server_info->host.secure_port;
    return server_info->host.port;
}

/******************************************************************************
 *
 *  Function Name : HttpRequestRetry
 *
 *  Description   : This function send a fresh http request to perform a retry.
 *
 *
 *  Parameters    : MEMORY_TAG - tag pointing to the http request structure.
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void HttpRequestRetry(MEMORY_TAG *req_tag)
{
    HTTP_PL_HTTP_REQUEST http_req;

    http_req.http_req_tag = req_tag;

    HandleHttpRequest(&http_req);

}

/******************************************************************************
 *
 *  Function Name  : HttpPostResultToOFS
 *  Description    : Post the result to OFS
 *  Parameters     : HTTP_REQUEST * [in]http_req,
 *                   HTT_RESULT [in]result
 *  Returns        : Does not return anything
 ******************************************************************************/
void HttpPostResultToOFS(HTTP_REQUEST* http_req , HTT_RESULT result)
{
    OFS_PL_HTTP_RESULT pld = {0};

    pld.object_tag          = http_req->object_tag;
    pld.security_scheme     = http_req->security_scheme;
    pld.http_result         = result;
    pld.object_size         = 0;
    pld.last_modified       = 0;
    pld.new_url             = 0;
    pld.hdr_tag             = NULL;
    pld.hdr_size            = 0;

    HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                "HttpPostResultToOFS",
                "ERROR - for object tag = 0x%lu, result = %d ",
                http_req->object_tag,
                result));
    PostToOfsTask(&pld,sizeof(OFS_PL_HTTP_RESULT),OFS_EV_HTTP_RESULT);

    HTTPC_MSG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "HttpPostResultToOFS",
                "FAILURE .. Sending OFS_EV_HTTP_RESULT  result = %d",result));

}

void postToHttpTask(void *payload, ULONG size_data, ULONG event_to_post)
{
    (void)postToHttpTaskWithRet(payload,size_data,event_to_post);
}


STATUS postToHttpTaskWithRet(void *payload, ULONG size_data, ULONG event_to_post)
{
    return OSQEasyPost(payload,
            size_data,
            HTT_EV_QUEUE,
            HTT_TASK,
            OSGetTaskID(),
            event_to_post);
}
/* End of file */



