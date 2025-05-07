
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

STATUS DoDnsResolutionIPV6(UBYTE *fqdn, DNS_MEDIATOR_HANDLE DnsSessionHandle);
ADDR_FAMILY GetAddressType(struct addrinfo *temp_struct);
void * GetAddress(struct addrinfo *temp_struct);


BOOLEAN IsFqdnAnIpAddress(char *fqdn,DNS_RESP *dns_resp)
{
    struct sockaddr_in6 addr6 = {0};
    struct sockaddr_in  addr4 = {0};
    int status = 0;

    if ((status = inet_pton(AF_INET,fqdn,&(addr4.sin_addr))) > 0 )
    {
        dns_resp->address_type  = IP_V4;
    }
    else if ((status = inet_pton(AF_INET6,fqdn,&(addr6.sin6_addr))) > 0 )
    {
        dns_resp->address_type  = IP_V6;              
    }

    if(status > 0)
    {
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


 
STATUS ResolveDns(UBYTE *fqdn,ULONG ClientHandle, FP_DNS_RESOLVED_CB cb)
{
    DNS_MEDIATOR_HANDLE DnsHandle = 0;

    DnsHandle = GetFreeDnsMediatorSession();

    StoreParamInDnsMediatorSession(DnsHandle,ClientHandle,cb);

    DoDnsResolutionIPV6(fqdn,DnsHandle);
    
    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
               "ResolveDns",
               "dns_session_handle->UtilHandle[%d]",DnsHandle->UtilHandle));

    return OK;

}
ADDR_FAMILY GetAddressType(struct addrinfo *temp_struct)
{
    if(temp_struct->ai_family == AF_INET)
        return IP_V4;            
    else if(temp_struct->ai_family == AF_INET6)
        return IP_V6;
    else        
        return INVALID_ADDRESS_FAMILY;
}

void * GetAddress(struct addrinfo *temp_struct)
{
   struct sockaddr_in  *ipv4 ;
   struct sockaddr_in6 *ipv6 ;
   
    if (temp_struct->ai_family == AF_INET) 
    { 
        ipv4 = (struct sockaddr_in *)temp_struct->ai_addr;
        return &(ipv4->sin_addr);
    }
    else 
    { 
        ipv6 = (struct sockaddr_in6 *)temp_struct->ai_addr;
        return &(ipv6->sin6_addr);
    }


}
/******************************************************************************
 *
 *  Function Name  : DoDnsResolutionIPV6
 *  Description    : Uses linux dns to resolve host names
 *  Parameters     : DNS_OBJECT *dns_object
 *  Returns        : SOCKET_STATUS
 ******************************************************************************/
STATUS DoDnsResolutionIPV6(UBYTE *fqdn, DNS_MEDIATOR_HANDLE DnsSessionHandle)
{
    DNS_RESP        dns_resp;
    LONG            ret_val = -1;
    STATUS          status = OK;
    BYTE            count = 0;    
    struct addrinfo hint_struct,
                    *res_struct = NULL,
                    *temp_struct = NULL;
    void *address;
   
    memset(&dns_resp, 0 ,sizeof(DNS_RESP));
    memset(&hint_struct,0,sizeof(hint_struct));
    
    hint_struct.ai_family   = AF_UNSPEC;
    hint_struct.ai_socktype = SOCK_STREAM;
    hint_struct.ai_protocol = IPPROTO_TCP;
    
    ret_val = getaddrinfo((const char *)fqdn,NULL,&hint_struct,&res_struct);

    if (0 == ret_val)
    {
       temp_struct = res_struct;

       while ((NULL != temp_struct)&&(count < MAX_DNS_ADDRESSES_SUPPORTED))
       {
           address = GetAddress(temp_struct);
           
           // convert the IP to a string 
           inet_ntop(temp_struct->ai_family,
                     address,
                     (char *)dns_resp.ip_addr[count],
                     (socklen_t)sizeof(dns_resp.ip_addr[count]));
       
           dns_resp.address_type   = GetAddressType(temp_struct);

           HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "DoDnsResolutionIPV6",
                      "ip_addr[%d]=[%s]",
                      count,dns_resp.ip_addr[count]));           
           count++;       
           temp_struct = temp_struct->ai_next;
       }     

    }
    else
    {
       HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
              "DoDnsResolutionIPV6",
              "failed")); 

        status = NOT_OK;
    }
    dns_resp.count          = count;  
    dns_resp.dns_status     = status;
    dns_resp.handle         = DnsSessionHandle->ClientHandle;    

    freeaddrinfo(res_struct); // free the linked list of address

    DnsSessionHandle->DnsResolutionCB(&dns_resp);

    DestroyDnsMediatorSession(DnsSessionHandle);

    return status;
}

#endif

