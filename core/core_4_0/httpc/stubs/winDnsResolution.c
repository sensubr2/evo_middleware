

#include "type.h"

/* API includes */
#include "apitype.h"
#include "DnsMediator.h"
//#include "winsock2.h"

STATUS DoDnsResolutionIPV4(char *fqdn, DNS_MEDIATOR_HANDLE DnsSessionHandle);

/******************************************************************************
 *
 *  Function Name  : ResolveDNSRequest
 *  Description    : Uses Treck dns or linux dns to resolve host names
 *                   depending on DISABLE_TRECK_DNS_CLIENT
 *  Parameters     : UBYTE* fqdn[in] :- fully qualified domain name
 *                   ULONG handle[in] :- unique handle
 *  Returns        : void
 ******************************************************************************/
#define __func__ __FUNCTION__

STATUS ResolveDns(char *fqdn,ULONG ClientHandle, FP_DNS_RESOLVED_CB cb)
{
    ULONG UtilHandle = 0;
    DNS_MEDIATOR_HANDLE DnsHandle = 0;
    UBYTE error_flag;

    printf("inside %s\n",__func__);    

    InitDnsMediatorSession();

    DnsHandle = GetFreeDnsMediatorSession();

    StoreParamInDnsMediatorSession(DnsHandle,ClientHandle,cb);

    printf("ResolveDns : DnsHandle[%d]\n",DnsHandle);    
   
    DoDnsResolutionIPV4(fqdn,DnsHandle);
        
    printf("dns_session_handle->UtilHandle[%d]\n",DnsHandle->UtilHandle);

    return OK;
    
}

int gethostbyname_wrapper(char *fqdn, int *count, char resolved_data[][129], int max_array_size, int *address_type);
STATUS DoDnsResolutionIPV4(char *fqdn, DNS_MEDIATOR_HANDLE DnsSessionHandle)
{
    //struct hostent *host = NULL;
   // struct in_addr **addr_list;
    DNS_RESP    dns_resp;
    STATUS status = OK;
    BYTE count = 0;
    
  //  host = gethostbyname((BYTE*)fqdn);
	status= gethostbyname_wrapper((char*)fqdn,&dns_resp.count,(char *)dns_resp.ip_addr,MAX_DNS_ADDRESSES_SUPPORTED,&dns_resp.address_type );
	
   // dns_resp.address_type   = host->h_addrtype;
    dns_resp.dns_status     = status;
    dns_resp.handle         = DnsSessionHandle->ClientHandle;    
    
    DnsSessionHandle->DnsResolutionCB(&dns_resp);

    DestroyDnsMediatorSession(DnsSessionHandle);
   
    return status;
}