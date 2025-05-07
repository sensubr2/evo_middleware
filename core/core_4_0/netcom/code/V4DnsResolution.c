#ifndef CDI

#include "type.h"

#else

#include <string.h>

#include <netdb.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>


#include "type.h"
#include "apitype.h"
#include "DnsMediator.h"

STATUS DoDnsResolutionIPV4(UBYTE *fqdn, DNS_MEDIATOR_HANDLE DnsSessionHandle);
ADDR_FAMILY GetAddressType(struct hostent *host);

ADDR_FAMILY GetAddressType(struct hostent *host)
{
    if(host->h_addrtype == AF_INET)
        return IP_V4;            
    else if(host->h_addrtype == AF_INET6)
        return IP_V6;
    else        
        return INVALID_ADDRESS_FAMILY;
}

BOOLEAN IsFqdnAnIpAddress(char *fqdn,DNS_RESP *dns_resp)
{
    struct sockaddr_in  addr4 = {0};
    int status = 0;

    if ((status = inet_pton(AF_INET,fqdn,&(addr4.sin_addr))) > 0 )
    {
        dns_resp->address_type  = IP_V4;
        dns_resp->handle        = INVALID_DNS_HANDLE;
        dns_resp->dns_status    = OK;
        dns_resp->count         = 1;       
        strcpy((char *)dns_resp->ip_addr[0],fqdn);  

        HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "IsFqdnAnIpAddress","Dotted decimal IP[%s] is passed",fqdn));
        
        return TRUE;    
    }
    
    return FALSE;    
}

 
STATUS ResolveDns(UBYTE *fqdn,ULONG ClientHandle,FP_DNS_RESOLVED_CB cb)
{
    DNS_MEDIATOR_HANDLE DnsHandle = 0;

    DnsHandle = GetFreeDnsMediatorSession();

    StoreParamInDnsMediatorSession(DnsHandle,ClientHandle,cb);

    DoDnsResolutionIPV4(fqdn,DnsHandle);

    return OK;

}


/******************************************************************************
 *
 *  Function Name  : DoDnsResolutionIPV4
 *  Description    : Uses linux dns to resolve host names
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
STATUS DoDnsResolutionIPV4(UBYTE *fqdn, DNS_MEDIATOR_HANDLE DnsSessionHandle)
{
    struct hostent *host = NULL;
    struct in_addr **addr_list;
    DNS_RESP    dns_resp;
    STATUS status = OK;
    BYTE count = 0;

    host = gethostbyname((char*)fqdn);

    if (NULL != host)
    {
        addr_list = (struct in_addr **)host->h_addr_list;
        while ((host->h_addr_list[count] != NULL) && (count < MAX_DNS_ADDRESSES_SUPPORTED))
        {
            strcpy((char*)dns_resp.ip_addr[count],(const char *)inet_ntoa(*addr_list[count]));
            count++;
        }
    }
    else
    {
        status = NOT_OK;
    }
    dns_resp.count         = count;  
    dns_resp.address_type  = GetAddressType(host);
    dns_resp.dns_status    = status;
    dns_resp.handle        = DnsSessionHandle->ClientHandle;    

    DnsSessionHandle->DnsResolutionCB(&dns_resp);

    DestroyDnsMediatorSession(DnsSessionHandle);

    return status;
}

#endif

