

#include <string.h>

/* General includes */

#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "coresock.h"
#include "SocketClass.h"
#include "DnsMediator.h"
#include "TreckDnsResolution.h"


ADDR_FAMILY GetAddressType(PFHOSTENT* host);
STATUS DoDnsResolutionAsync(UBYTE *fqdn,ULONG *handle);
void DNSMediatorCallback(ASYNC_DNS_STATUS dns_status, ULONG handle, PFHOSTENT* host);
void FillIpAddress(PFHOSTENT* host,DNS_RESP *dns_resp);
/*ULive01731493*/
void HandleDNSSuccessStatus(ASYNC_DNS_STATUS dns_status, ULONG handle, PFHOSTENT* host);
void HandleDNSFailureStatus(ASYNC_DNS_STATUS dns_status, ULONG handle, PFHOSTENT* host);
extern void dnsInitHostent(PFHOSTENT p_host);

/******************************************************************************
 *
 *  Function Name  : IsFqdnAnIpAddress
 *  Description    : Check fully qualified domain name is an IP Address or not
 *  Parameters     : char* fqdn[in] :- fully qualified domain name
 *  Returns        : TRUE/FALSE
 ******************************************************************************/
BOOLEAN IsFqdnAnIpAddress(char *fqdn,DNS_RESP *dns_resp)
{
    PFHOSTENT p_host = NULL;
    HOSTENT   host;

    /* if IP address is in dotted decimal notation, then no need to invoke "gethostbyname()". */
    if(inet_aton(fqdn) != 0)
    {
        HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "IsFqdnAnIpAddress","Dotted decimal IP[%s] is passed",fqdn));

        /*call DNS CallBack with the ip address*/
        dns_resp->handle         = INVALID_DNS_HANDLE;
        dns_resp->dns_status     = UTIL_DNS_OK;
        dns_resp->count          = 1;

        /* initialize HOSTENT structure with default values */
        dnsInitHostent(&host);

        /* fill up "HOSTENT" structure with proper values*/
        host.h_addrtype = AF_INET;
        p_host = &host;
        if(p_host != NULL)
            dns_resp->address_type   = GetAddressType(&p_host);

        strcpy((char *)dns_resp->ip_addr[0],fqdn);

        return TRUE;

    }

    return FALSE;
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
STATUS ResolveDns(UBYTE *fqdn,ULONG ClientHandle, FP_DNS_RESOLVED_CB cb)
{
    DNS_MEDIATOR_HANDLE     DnsHandle = 0;

    DnsHandle = GetFreeDnsMediatorSession();
    StoreParamInDnsMediatorSession(DnsHandle,ClientHandle,cb);
    DoDnsResolutionAsync(fqdn,&(DnsHandle->UtilHandle));

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,"ResolveDns",
                "dns_session_handle->UtilHandle[%d]",
                DnsHandle->UtilHandle));

    return OK;

}

/******************************************************************************
 *
 *  Function Name  : DoDnsResolutionAsync
 *  Description    : Uses Treck dns to resolve host names
 *                   depending on DISABLE_TRECK_DNS_CLIENT
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
STATUS DoDnsResolutionAsync(UBYTE *fqdn,ULONG *handle)
{
    STATUS dns_resolve_status = NOT_OK;

    HTTP_ASYNC_DNS_QUERY http_async_dns_query;

    http_async_dns_query.dns_resp_callback   = (DNS_RESP_CB)DNSMediatorCallback;
    http_async_dns_query.dns_handle          = handle;

    dns_resolve_status = HttpGetHostByNameAsync((BYTE *)fqdn, &http_async_dns_query);


    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
               "DoDnsResolutionAsync",
               "fqdn = [%s] *handle = [%d]",
               fqdn,*(http_async_dns_query.dns_handle)));
    return dns_resolve_status;
}

/******************************************************************************
 *
 *  Function Name  : HandleDNSSuccessStatus
 *  Description    : This function handles the DNS Success notification callback
 *  Parameters     : ASYNC_DNS_STATUS dns_status, ULONG handle, PFHOSTENT* host
 *  Returns        : None
 ******************************************************************************/
void HandleDNSSuccessStatus(ASYNC_DNS_STATUS dns_status, ULONG handle, PFHOSTENT* host)
{/*ULive01731493*/
    DNS_RESP    dns_resp    = {0,};
    DNS_MEDIATOR_SESSION  * DnsSessionHandle = NULL;

    dns_status = dns_status; /*To avoid PC Lint warnings */

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "HandleDNSSuccessStatus",
               "Processing DNS Resolution Success Status...[%d]", dns_status));

    memset(&dns_resp,0x0,sizeof(DNS_RESP));

    FillIpAddress(host,&dns_resp); /*Count, AddrType & IP Address params are updated*/
    DnsSessionHandle = (DNS_MEDIATOR_SESSION *)GetDnsMediatorSessionFromUtilHandle(handle);
    dns_resp.handle = DnsSessionHandle->ClientHandle;
    dns_resp.dns_status = OK;

    DnsSessionHandle->DnsResolutionCB(&dns_resp);
    DestroyDnsMediatorSession(DnsSessionHandle);
}

/******************************************************************************
 *
 *  Function Name  : HandleDNSFailureStatus
 *  Description    : This function handles the DNS Failure notification callback
 *  Parameters     : ASYNC_DNS_STATUS dns_status, ULONG handle, PFHOSTENT* host
 *  Returns        : None
 ******************************************************************************/
void HandleDNSFailureStatus(ASYNC_DNS_STATUS dns_status, ULONG handle, PFHOSTENT* host)
{/*ULive01731493*/
    DNS_RESP    dns_resp    = {0,};
    DNS_MEDIATOR_SESSION  * DnsSessionHandle = NULL;

    dns_status = dns_status; /*To avoid PC Lint warnings */

    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "HandleDNSFailureStatus",
               "Processing DNS Resolution Failure Status...[%d]", dns_status));

    memset(&dns_resp,0x0,sizeof(DNS_RESP));

    dns_resp.count = 0;
    /* Reference: 'dns_resp.ip_addr' shall be initialized to ZERO */
    dns_resp.address_type = GetAddressType(host);
    DnsSessionHandle = (DNS_MEDIATOR_SESSION *)GetDnsMediatorSessionFromUtilHandle(handle);

    dns_resp.handle = DnsSessionHandle->ClientHandle;
    dns_resp.dns_status = NOT_OK;

    DnsSessionHandle->DnsResolutionCB(&dns_resp);
    DestroyDnsMediatorSession(DnsSessionHandle);
}

/******************************************************************************
 *
 *  Function Name  : DNSMediatorCallback
 *  Description    : This is the DNS Response Callback handler function that is
 *                   triggered when Asynchronous mode of DNS handlig is initiated.
 *  Parameters     : ASYNC_DNS_STATUS dns_status, ULONG handle, PFHOSTENT* host
 *  Returns        : None
 ******************************************************************************/
void DNSMediatorCallback(ASYNC_DNS_STATUS dns_status, ULONG handle, PFHOSTENT* host)
{/*ULive01731493*/
    HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "DNSMediatorCallback",
               "Received Status: DNS Status:%d Handle:%ld", dns_status, handle));

    switch(dns_status)
    {
        case UTIL_DNS_OK:
        {
            HandleDNSSuccessStatus(dns_status, handle, host);
        }break;

        case UTIL_DNS_NAME_RESOLVE_ERROR:
        case UTIL_DNS_REQUEST_OVERLOAD:
        case UTIL_DNS_TIMED_OUT:
        {
            HandleDNSFailureStatus(dns_status, handle, host);
        }break;

        default:
        {
            HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE, "DNSMediatorCallback",
                       "Reached Default Case: DNS Status is unhandled"));
        }
    }
}

ADDR_FAMILY GetAddressType(PFHOSTENT* host)
{/*ULive01731493*/
    ADDR_FAMILY addrtype = INVALID_ADDRESS_FAMILY;

    if((host != NULL) && (*host != NULL))
    {
        if(((*host)->h_addrtype) == AF_INET)
        {
            addrtype = IP_V4;
        }
        else if(((*host)->h_addrtype) == AF_INET6)
        {
            addrtype = IP_V6;
        }
    }
    return addrtype;
}

void FillIpAddress(PFHOSTENT* host,DNS_RESP *dns_resp)
{
    struct in_addr in = {0,};
    struct sal_un_in_addr *temp_ptr = NULL;
    ULONG       iterator = 0;

    if((host != NULL) && (*host != NULL))
    {
        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                   "FillIpAddress",
                   "(*host)->ip_addr.s_un.s_addr [%d]",
                   (*host)->ip_addr.s_un.s_addr));

        dns_resp->address_type = GetAddressType(host);

        in.s_addr = (*host)->ip_addr.s_un.s_addr;
        strcpy((char *)&(dns_resp->ip_addr[iterator]),inet_ntoa(in));
        dns_resp->count = 1;

        HTTPC_MSG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                   "FillIpAddress",
                   "ip_addr[%d] = [%s]",
                   iterator,inet_ntoa(in)));
        /* Remaining addresses shall be copied from h_addr_list if present */
        for(iterator = 1; iterator < MAX_DNS_ADDRESSES_SUPPORTED;iterator++)
        {
            if(NULL != ((*host)->h_addr_list[iterator]))
            {
                temp_ptr = (struct sal_un_in_addr *)((*host)->h_addr_list[iterator]);

                /* If IP address is 0 then no need to copy */
                if(0 != temp_ptr->s_un.s_addr)
                {
                    in.s_addr = temp_ptr->s_un.s_addr;
                    strcpy((char *)&(dns_resp->ip_addr[iterator]),inet_ntoa(in));
                    dns_resp->count += 1;
                }
            }
        }
    }


}

