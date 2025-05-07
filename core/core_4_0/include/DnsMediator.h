#ifndef __DNS_MEDIATOR_H__
#define __DNS_MEDIATOR_H__

/* ANSI includes */

/* General includes */

#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "SocketClass.h"


#define INVALID_DNS_MEDIATOR_HANDLE     (0x0)
#define MAX_DNS_MEDIATOR_SESSIONS       (32)
#define MAX_DNS_ADDRESSES_SUPPORTED     (3)

typedef struct _dns_resp_{
    ULONG           handle;
    ULONG           dns_status;
    ULONG           count;     
    ADDR_FAMILY  address_type; 
    UBYTE            ip_addr[MAX_DNS_ADDRESSES_SUPPORTED][MAX_IP_ADDR_SIZE];
}DNS_RESP;

typedef STATUS (*FP_DNS_RESOLVED_CB)(DNS_RESP *dns_resp);


typedef struct _dns_mediator_sessions_
{
    BOOLEAN             InUse;
    ULONG               ClientHandle;
    ULONG               UtilHandle;
    FP_DNS_RESOLVED_CB  DnsResolutionCB;    
}DNS_MEDIATOR_SESSION;

typedef DNS_MEDIATOR_SESSION* DNS_MEDIATOR_HANDLE; 


void StoreParamInDnsMediatorSession(DNS_MEDIATOR_HANDLE DnsHandle,
                                              ULONG ClientHandle,
                                              FP_DNS_RESOLVED_CB cb);
void DestroyDnsMediatorSession(DNS_MEDIATOR_HANDLE DnsHandle);
void InitDnsMediatorSession(void);
BOOLEAN IsFqdnAnIpAddress(char *fqdn,DNS_RESP *dns_resp);
STATUS ResolveDns(UBYTE *fqdn,ULONG HttpHandle, FP_DNS_RESOLVED_CB cb);
DNS_MEDIATOR_HANDLE GetFreeDnsMediatorSession();
DNS_MEDIATOR_HANDLE GetDnsMediatorSessionFromUtilHandle(ULONG UtilHandle);
DNS_MEDIATOR_HANDLE GetFreeDnsMediatorSession(void);


#endif

