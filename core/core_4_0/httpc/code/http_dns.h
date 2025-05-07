#ifndef __HTTP_DNS_H__
#define __HTTP_DNS_H__

#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "ucos.h"
#include "cmi_cmm.h"
#include "coredbg.h"

#include "SocketClass.h"
#include "http_socket.h"
#include "DnsMediator.h"
#include "apiofs.h"

#include "httpcrequestpayload.h"
#include "httprequest.h"

#include "httpcevent_definitions.h"

#define HTTP_MAX_DNS_SESSIONS 30


typedef struct _dns_resp_payload_{
    void * dns_resp_tag;
}DNS_RESP_PL;

/***********************************
 Structure definitions
************************************/
typedef struct http_request_node{
    HTTP_PL_HTTP_REQUEST http_request;          /* HTTP request payload */
    ULONG handle;                           /* Handle for the http request */
} HTTP_REQUEST_NODE;

/* Data structure for storing HTTP request data */
typedef struct http_request_info{
    HTTP_REQUEST_NODE req_data[HTTP_MAX_DNS_SESSIONS];
    ULONG max_handle;
}HTTP_REQUEST_INFO;

STATUS ResolveDNSRequest(HTTP_PL_HTTP_REQUEST *http_request_tag,
                                UBYTE* fqdn,
                                HTTP_REQUEST *p_http_req,
                                UBYTE *p_relativeUli);
STATUS FindHttpRequest(ULONG handle, HTTP_PL_HTTP_REQUEST** req_payload);


 void postToHttpTask(void *payload, ULONG size_data, ULONG event);

 STATUS AddHttpRequest(HTTP_PL_HTTP_REQUEST *payload, ULONG handle);
 void RemoveHttpRequest(ULONG handle);
 void HandleDNSResponse(DNS_RESP *dns_resp);
 void ActionHttpDNSResponse(DNS_RESP_PL *payload);
STATUS RemoveDNSSessionRequest(OBJ_TAG obj_tag);
void  HttpDnsMediatorCallback(DNS_RESP *dns_resp);
void InitHttpRequestList(void);
ULONG GetHttpDnsHandle(void);
void CloneDNSResponse(DNS_RESP * dst_resp_handle, DNS_RESP * src_resp_handle);/*ULive01731493*/

#ifdef ENABLE_LP64_SUPPORT
STATUS GetHttpSecurityScheme(OBJ_TAG obj_tag, BOOLEAN *security_scheme);
#endif /* ENABLE_LP64_SUPPORT */

#endif
