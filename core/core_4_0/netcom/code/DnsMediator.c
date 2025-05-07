
#include "SocketClass.h"
#include "DnsMediator.h"


DNS_MEDIATOR_SESSION g_dns_session_list[MAX_DNS_MEDIATOR_SESSIONS];


OS_EVENT * dns_sync_sem;

void InitDnsMediatorSession(void)
{
    UBYTE i;
    UBYTE error_flag; 

    dns_sync_sem = OSSemCreate(1);

    OSSemPend (dns_sync_sem, OS_NO_TIMEOUT, &error_flag);

    for (i = 0; i < MAX_DNS_MEDIATOR_SESSIONS; i++)
    {
        g_dns_session_list[i].ClientHandle = 0;
        g_dns_session_list[i].UtilHandle = 0;
        g_dns_session_list[i].DnsResolutionCB = NULL;    
        g_dns_session_list[i].InUse = FALSE;    
    }


    (void)OSSemPost(dns_sync_sem); 


}

DNS_MEDIATOR_HANDLE GetFreeDnsMediatorSession(void)

{
    UBYTE i;
    UBYTE error_flag;
    DNS_MEDIATOR_HANDLE DnsMediatorHandle = INVALID_DNS_MEDIATOR_HANDLE;

    OSSemPend (dns_sync_sem, OS_NO_TIMEOUT, &error_flag);

    for (i = 0; i < MAX_DNS_MEDIATOR_SESSIONS; i++)
    {
        if(g_dns_session_list[i].InUse == FALSE)
        {
            g_dns_session_list[i].InUse = TRUE;            
            DnsMediatorHandle = (DNS_MEDIATOR_HANDLE)&(g_dns_session_list[i]);
            break;
        }       
    }
    (void)OSSemPost(dns_sync_sem);
    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "GetFreeDnsMediatorSession",
                "dnsm_handle = [%p]",
                DnsMediatorHandle));


    return DnsMediatorHandle;

}

DNS_MEDIATOR_HANDLE GetDnsMediatorSessionFromUtilHandle(ULONG UtilHandle)
{
    UBYTE i;
    UBYTE error_flag;
    DNS_MEDIATOR_HANDLE DnsMediatorHandle = INVALID_DNS_MEDIATOR_HANDLE;

    OSSemPend (dns_sync_sem, OS_NO_TIMEOUT, &error_flag);        

    for (i = 0; i < MAX_DNS_MEDIATOR_SESSIONS; i++)
    {
        if(g_dns_session_list[i].UtilHandle == UtilHandle)
        {
            DnsMediatorHandle = (DNS_MEDIATOR_HANDLE)&(g_dns_session_list[i]);
            break;
        }       
    }
    (void)OSSemPost(dns_sync_sem);
    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "GetDnsMediatorSessionFromUtilHandle",
                "dnsm_handle = [%p],UtilHandle = [%d]",
                DnsMediatorHandle,UtilHandle));


    return DnsMediatorHandle;

}

void StoreParamInDnsMediatorSession(DNS_MEDIATOR_HANDLE DnsMediatorHandle,
        ULONG ClientHandle,
        FP_DNS_RESOLVED_CB DnsResolvedCb)
{
    UBYTE error_flag;

    OSSemPend (dns_sync_sem, OS_NO_TIMEOUT, &error_flag);

    DnsMediatorHandle->ClientHandle    =   ClientHandle;     
    DnsMediatorHandle->DnsResolutionCB =   DnsResolvedCb;         //HttpDnsMediatorCallback

    (void)OSSemPost(dns_sync_sem);

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "StoreParamInDnsMediatorSession",
                "dnsm_handle = [%p],ClientHandle = [%d]",
                DnsMediatorHandle,ClientHandle));

}

void DestroyDnsMediatorSession(DNS_MEDIATOR_HANDLE DnsMediatorHandle)
{

    UBYTE error_flag;

    OSSemPend (dns_sync_sem, OS_NO_TIMEOUT, &error_flag);

    DnsMediatorHandle->InUse  =   FALSE;

    (void)OSSemPost(dns_sync_sem);

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "DestroyDnsMediatorSession","dnsm_handle = [%p]",
                DnsMediatorHandle));
}



