
#include "type.h"
#include "apitype.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"
#include "http_dns.h"

static ULONG g_http_dns_cb_handle = 0;
static HTTP_REQUEST_INFO http_request_info;/* HTTP request list */

#ifndef MEMORY_ERROR
#define MEMORY_ERROR 2
#endif



/******************************************************************************
 *
 *  Function Name :    RemoveDNSSessionRequest
 *  Description   :       Remove the HTTP request entry matching the provided object tag
 *  Context       :       Called in the context of the HTTP Task.
 *
 *  Input Params  :     obj_tag    object tag associated with the session
 *
 *  Output Params :    none
 *
 *  Changes       :
 *  Returns       :    OK :- of obj_tag was found and session ws removed
 *                     NOT_OK :- if obj_tag was not found
 *
 ******************************************************************************/
STATUS RemoveDNSSessionRequest(OBJ_TAG obj_tag)
{
    STATUS ret = NOT_OK;
    UBYTE indx = 0;
    HTTP_REQUEST *p_http_req = NULL;

    for(indx = 0; indx < HTTP_MAX_DNS_SESSIONS; indx++)
    {
        if(http_request_info.req_data[indx].http_request.http_req_tag != NULL)
        {
            if(CMIMemoryLock(http_request_info.req_data[indx].http_request.http_req_tag, (void **)&p_http_req) == OK)
            {
                if(p_http_req != NULL)
                {
                    if( obj_tag == p_http_req->object_tag )
                    {
                        NotifyAbortedRequest(obj_tag,p_http_req->security_scheme);

                        http_request_info.req_data[indx].handle = INVALID_DNS_HANDLE;
                        CMIMemoryUnlock(http_request_info.req_data[indx].http_request.http_req_tag);

                        if(http_request_info.req_data[indx].http_request.http_req_tag != NULL)
                        {
                            /* release the memory created to store http request details */
                            (void)CMIMemoryRelease(&http_request_info.req_data[indx].http_request.http_req_tag);
                            http_request_info.req_data[indx].http_request.http_req_tag = NULL;
                        }
                        ret = OK;
                        break;
                    }
                    else
                    {
                        CMIMemoryUnlock(http_request_info.req_data[indx].http_request.http_req_tag);
                    }
                }
            }
        }
    }
    return ret;
}

/******************************************************************************
 **CQ2371831**
 *  Function Name :    GetHttpSecurityScheme
 *  Description   :    Returns the HTTP security scheme from a given HTTP object tag.
 *  Context       :    Called in the context of the HTTP Task.
 *
 *  Input Params  :    obj_tag    object tag associated with the session
 *
 *  Output Params :    BOOLEAN *security scheme: security scheme of the HTTP request
 *
 *  Changes       :
 *  Returns       :    OK :- of obj_tag was found and security scheme returned
 *                     NOT_OK :- if obj_tag was not found
 *
 ******************************************************************************/
STATUS GetHttpSecurityScheme(OBJ_TAG obj_tag, BOOLEAN *security_scheme)
{
    STATUS ret = NOT_OK;
    UBYTE indx = 0;
    HTTP_REQUEST *p_http_req = NULL;

    for(indx = 0; indx < HTTP_MAX_DNS_SESSIONS; indx++)
    {
        if(http_request_info.req_data[indx].http_request.http_req_tag != NULL)
        {
            if(CMIMemoryLock(http_request_info.req_data[indx].http_request.http_req_tag, (void **)&p_http_req) == OK)
            {
                if(p_http_req != NULL)
                {
                    if( obj_tag == p_http_req->object_tag )
                    {
                        *security_scheme = p_http_req->security_scheme;
                        CMIMemoryUnlock(http_request_info.req_data[indx].http_request.http_req_tag);
                        ret = OK;
                        break;
                    }                    
                }
                CMIMemoryUnlock(http_request_info.req_data[indx].http_request.http_req_tag);
            }
        }
    }
    return ret;
}


/******************************************************************************
 *
 *  Function Name : ActionHttpDNSResponse
 *  Description   :       Process an DNS response - to acquire or post an object to
 *                        the Web Server
 *  Context       :       Called in the context of the HTTP Task
 *
 *  Input Params  :      payload Contains MEMORY_TAG for ip address_list of the server and handle to the
 *                       corresponding HTTP request
 *  Output Params : none
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
void ActionHttpDNSResponse(DNS_RESP_PL *payload)
{
    DNS_RESP *resp = NULL;
    if((NULL != payload) && (NULL != payload->dns_resp_tag))
    {
        if(CMIMemoryLock(payload->dns_resp_tag, (void **)&resp) == OK)
        {
            HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ActionHttpDNSResponse",
                        "calling HandleDNSResponse"));
            HandleDNSResponse(resp);
            CMIMemoryUnlock(payload->dns_resp_tag);
        }
        CMIMemoryRelease(&payload->dns_resp_tag);
    }
}



/******************************************************************************
 *
 *  Function Name :        FindHttpRequest
 *  Description   :        Find HTTP request payload in request list from its handle
 *  Context       :         Called in the context of the HTTP Task.
 *
 *  Input Params  :       handle   handle for the particular HTTP request
 *
 *  Output Params :     none
 *
 *  Changes       :
 *  Returns       :         pointer to HTTP request if found
 *                             NULL if the request is not found
 *
 ******************************************************************************/
STATUS FindHttpRequest(ULONG handle, HTTP_PL_HTTP_REQUEST** http_request)
{
    UBYTE indx = 0;
    STATUS ret_status = NOT_OK;

    *http_request = NULL;
    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "FindHTTPRequest"," input handle = %d ",handle));

    if(INVALID_DNS_HANDLE != handle)
    {
        for(indx = 0 ; indx < HTTP_MAX_DNS_SESSIONS ; indx++)
        {
            if(http_request_info.req_data[indx].handle == handle)
            {
                *http_request = &http_request_info.req_data[indx].http_request;
                ret_status = OK;
                break;
            }
        }
    }

    if(HTTP_MAX_DNS_SESSIONS <= indx)
    {
        HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                    "FindHTTPRequest","Failed, Invalid input handle"));
    }

    return ret_status;
}

/****************************************************************************
*
*  Function Name:  GetHttpDnsHandle
*  Description   :    gives a unique handle for the dns session
*  Parameters    :  null
*  Returns       :   unique handle
*
*****************************************************************************/
ULONG GetHttpDnsHandle(void)
{
    g_http_dns_cb_handle++;
    if( INVALID_DNS_HANDLE == g_http_dns_cb_handle)
    {
        g_http_dns_cb_handle = 0;
    }
    return g_http_dns_cb_handle;
}

/****************************************************************************
*
*  Function Name : CloneDNSResponse
*  Description   : This function clones/copies DNS Response structure parameters
*  Parameters    : DNS_RESP * dst_resp_handle, DNS_RESP * src_resp_handle
*  Returns       : void
*
*****************************************************************************/
void CloneDNSResponse(DNS_RESP * dst_resp_handle, DNS_RESP * src_resp_handle)
{/*ULive01731493*/
    UBYTE iterator = 0;

    memset(dst_resp_handle, 0 , sizeof(DNS_RESP));

    dst_resp_handle->handle       = src_resp_handle->handle;
    dst_resp_handle->dns_status   = src_resp_handle->dns_status;
    dst_resp_handle->address_type = src_resp_handle->address_type;
    dst_resp_handle->count        = src_resp_handle->count;

    for(iterator = 0; iterator < MAX_HTTP_DNS_ADDRESSES_SUPPORTED ;iterator++)
    {
        strcpy((char *)dst_resp_handle->ip_addr[iterator],
                (char *)src_resp_handle->ip_addr[iterator]);

        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"CloneDNSResponse",
                   "HTTP DNS Mediator Callback: ip[%d]=[%s]",
                   iterator,dst_resp_handle->ip_addr[iterator]));
    }
}

/****************************************************************************
*
*  Function Name:  HttpDnsMediatorCallback
*  Description   :    callback from Dns mediator to http client
*  Parameters    : DNS_RESP - resolved hostname details
*  Returns       : void
*
*****************************************************************************/
void  HttpDnsMediatorCallback(DNS_RESP *dns_resp)
{/*ULive01731493*/
    DNS_RESP *http_dns_resp;
    DNS_RESP_PL payload;
    MEMORY_TAG tag = NULL;

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"HttpDnsMediatorCallback",
               "DNS status = %d handle = %d",dns_resp->dns_status,dns_resp->handle));

    if((CMIMemoryRequest(&tag, NO_DISCARD, sizeof(DNS_RESP))) == OK)
    {
        if((CMIMemoryLock(tag, (void **)&http_dns_resp)) == OK)
        {
            CloneDNSResponse(http_dns_resp, dns_resp);

            CMIMemoryUnlock(tag);
        }
        else
        {
            CMIMemoryRelease(&tag);
        }
    }

    if(NULL != tag)
    {
        payload.dns_resp_tag = tag;

        postToHttpTask(&payload,sizeof(payload) ,HTTP_EV_DNS_RESP);
        //todo check return status
    }
}


/******************************************************************************
 *
 *  Function Name  : ResolveDNSRequest
 *  Description    : Uses Treck dns or linux dns to resolve host names
 *                   depending on DISABLE_TRECK_DNS_CLIENT
 *  Parameters     : UBYTE* fqdn[in] :- fully qualified domain name
 *                   ULONG handle[in] :- unique handle
 *  Returns        : void
 ******************************************************************************/
STATUS ResolveDNSRequest(HTTP_PL_HTTP_REQUEST *http_request_tag,
                                UBYTE* fqdn,
                                HTTP_REQUEST *http_req,
                                UBYTE *InputURL)
{
    STATUS          dns_resolve_status = NOT_OK;
    ULONG           handle = 0;
    DNS_RESP        dns_resp;

    HTTPC_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "ResolveDNSRequest",
                "FQDN passed = [%s] ",(char *)fqdn));

    if(IsFqdnAnIpAddress((char*)fqdn,&dns_resp))
    {
        dns_resolve_status = OK;

        ConnectAndSendHttpRequest(&dns_resp,http_req,InputURL);

        if(http_request_tag->http_req_tag != NULL)
        {
            CMIMemoryRelease(&http_request_tag->http_req_tag );
            http_request_tag->http_req_tag = NULL;
        }
    }
    else
    {
        handle = GetHttpDnsHandle();

        ResolveDns(fqdn, handle,(FP_DNS_RESOLVED_CB)HttpDnsMediatorCallback);

        if(OK == AddHttpRequest(http_request_tag,handle))
        {
            dns_resolve_status = OK;
        }
    }

    return dns_resolve_status;
}

/******************************************************************************
 *
 *  Function Name :    HandleDNSResponse
 *  Description   :    Process an Http request - acquire or post an object to
 *                     the Web Server.
 *  Context       :    Called in the context of the HTTP Task
 *
 *  Input Params  :    dns_resp     Contains handle to HTTP request and ip addresses of the host
 *
 *  Output Params :    none
 *  Changes       :    none
 *  Returns       :    void
 *
 ******************************************************************************/
void HandleDNSResponse(DNS_RESP *dns_resp)
{
    UBYTE                   *URL_Tag = NULL;
    STATUS                  status = NOT_OK;
    HTTP_REQUEST            *http_req = NULL;
    HTTP_PL_HTTP_REQUEST    *http_req_pl = NULL;

    status = MEMORY_ERROR;

    HTTPC_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "HandleDNSResponse",
                "dns_status = %d",dns_resp->dns_status));

    /*dont process UTIL_DNS_REQUEST_SENT. it used only to trace if the dns req has
      gone or not*//*ULive01731493*/
        /* Find the HTTP request in request list using its handle */
        if( OK == FindHttpRequest(dns_resp->handle,&http_req_pl) )
        {
            if(CMIMemoryLock(http_req_pl->http_req_tag, (void **)&http_req) == OK)
            {
                /* process request */
                if (CMIMemoryLock(http_req->relativeuUli_tag, (void**)&URL_Tag) == OK)
                {
                    status = ConnectAndSendHttpRequest(dns_resp,http_req,URL_Tag);

                    CMIMemoryUnlock(http_req->relativeuUli_tag);
                }
                else
                {
                    HTTPC_MSG((CORE_SEVERITY_CRITICAL,
                                INS_FILE_LINE,
                                "HandleHttpRequest",
                                "ERROR - CMIMeomoryLock() FAILED for p_http_req->relativeuUli_tag \n"));
                }
            }
            else
            {
                HTTPC_MSG((CORE_SEVERITY_CRITICAL,
                            INS_FILE_LINE,
                            "HandleDNSResponse",
                            "ERROR - CMIMeomoryLock() FAILED for phttp_req->http_req_tag \n"));
            }
        }
        else
        {
            HTTPC_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                        "HandleDNSResponse",
                        "ERROR - FindHTTPRequest() returns status = %d",
                        status));
        }

        if((status != OK) && (http_req != NULL))
        {
            /*when status is not ok we free the uli memory. in success case the memory is freed
              when the response is received from the HTTP server*/
            if(http_req->relativeuUli_tag != NULL)
            {
                /* release the memory created to store http request details */
                (void)CMIMemoryRelease(&http_req->relativeuUli_tag);
                http_req->relativeuUli_tag = NULL;
            }
        }

        if(http_req != NULL)
        {
            CMIMemoryUnlock(http_req_pl->http_req_tag);

            if(http_req_pl->http_req_tag != NULL)
            {
                /* release the memory created to store http request details */
                (void)CMIMemoryRelease(&http_req_pl->http_req_tag);
                http_req_pl->http_req_tag = NULL;
            }
        }
}

/******************************************************************************
 *
 *  Function Name :    AddHttpRequest
 *  Description   :       Adds Http request entry
 *  Context       :       Called in the context of the HTTP Task.
 *
 *  Input Params  :     payload     Http request data
 *                            p_httpUrl   pointer to http url
 *
 *  Output Params :    handle       handle to the added request in the list
 *
 *  Changes       :
 *  Returns       :    OK :- When slot in http request info is avaialable
 *                     NOT_OK :- When there is not slot available for adding
 *                               entries to the http request info
 *
 ******************************************************************************/
STATUS AddHttpRequest(HTTP_PL_HTTP_REQUEST *http_request, ULONG handle)
{
    STATUS ret = NOT_OK;
    UBYTE indx = 0;

    for(indx = 0; indx < HTTP_MAX_DNS_SESSIONS; indx++)
    {
        /* Add the request in a free slot */
        if(http_request_info.req_data[indx].handle == INVALID_DNS_HANDLE)
        {

            HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "AddHTTPRequest",
                        "Adding HTTP request with handle = %d",handle));

            http_request_info.req_data[indx].http_request = *http_request;
            http_request_info.req_data[indx].handle = handle;

            ret = OK;
            break;
        }
    }

    return ret;
}

/******************************************************************************
 *
 *  Function Name :    RemoveHTTPRequest
 *  Description   :       Remove the HTTP request entry
 *  Context       :       Called in the context of the HTTP Task.
 *
 *  Input Params  :     handle    handle for request list
 *
 *  Output Params :    none
 *
 *  Changes       :
 *  Returns       :    OK :- When entry was found and removed from http info
 *                     NOT_OK :- When entry is not there in http info
 *
 ******************************************************************************/
void RemoveHttpRequest(ULONG handle)
{
    UBYTE indx = 0;

    HTTPC_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                "RemoveHTTPRequest",
                "Handle = %d ", handle));

    if(INVALID_DNS_HANDLE != handle)
    {
        for(indx = 0; indx < HTTP_MAX_DNS_SESSIONS; indx++)
        {
            if(http_request_info.req_data[indx].handle == handle)
            {
                http_request_info.req_data[indx].handle = INVALID_DNS_HANDLE;
                break;
            }
        }
    }
    return ;
}

/******************************************************************************
 *
 *  Function Name    :    InitHttpRequestList
 *  Description    :    Initialise the HTTP request list
 *  Context        :    Called in the context of the HTTP Task.
 *
 *  Input Params    :    none
 *
 *  Output Params    :     none
 *
 *  Changes        :
 *  Returns        :    OK
 *                          ERROR
 *
 ******************************************************************************/
void InitHttpRequestList(void)
{
    UBYTE indx = 0;

    for(indx = 0; indx < HTTP_MAX_DNS_SESSIONS; indx++)
    {
        http_request_info.req_data[indx].http_request.http_req_tag = NULL;
        http_request_info.req_data[indx].handle = INVALID_DNS_HANDLE;
    }
}


