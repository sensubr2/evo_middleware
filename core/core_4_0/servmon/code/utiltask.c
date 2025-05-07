/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : Utility Task
*  File Name           : UtilTask.c
*  Author              : Madhusudhan D N.
*  Originated          :
*
*  Description         : Utility task implementation
*
******************************************************************************/


/*Ansi includes*/
#include <stdio.h>
#include <string.h>
#ifdef IP_STACK_USED
/* General includes */
#include "type.h"
#include "ucos.h"
#include "xtvtypes.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apiofs.h"
#include "apisvm.h"
#include "apievent.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "cmi_cmm.h"
#include "coresock.h"
#include "execreq.h"
#include "rtc.h"
#ifdef POWER_MGR_SUPPORT
#include "power_mgr_interface.h"
#include "power_mgr_internal.h"
#endif


/* Intramodule includes */
#include "utilevent.h"
#ifdef OCT_USED
#include "provmgr.h"
#include "oct_nq.h"
#endif /* OCT_USED */

#if defined (CDI) && defined (ENABLE_PING_UTIL)
#include "utilpingint.h"
#endif /* CDI  && ENABLE_PING_UTIL*/

#ifdef OCT_USED
static void ActionResolveOctServNames(void);
#endif /* OCT_USED */

#include "DnsMediator.h"
#include "dnsutil.h"
#include "utildns.h"
#include "coredbg.h"
#include "TreckDnsResolution.h"

DNS_SESSION dns_sessions[MAX_DNS_SESSIONS];
DNS_CACHE dns_cache[MAX_DNS_CACHE_ENTRIES];
/* Below timeval needs to be non const, as linux system call 'select' is expected to modify it.
   In 64 bit platforms, if a const pointer is passed to select call, the calling process crashes. */
static timeval dns_select_timeout = {UTIL_DNS_TIMEOUT_SECONDS, UTIL_DNS_TIMEOUT_MICROSECONDS}; /* secs, usecs */
static BOOLEAN util_dns_poll_timer = FALSE;
static ULONG g_dns_cb_handle = 0;
extern int getNumberOfDnsServer(void);
extern void dnsInitHostent(PFHOSTENT p_host);
extern void InitDnsMediatorSession(void);


OS_EVENT *UTIL_EV_QUEUE;

static void InitUtil(void);
static void UtilInitAsyncDNS(void);
static STATUS ConvertUtilDNSStatus(ASYNC_DNS_STATUS dns_status);
static void UtilDNSDeleteFQDN(MEMORY_TAG fqdn_tag);
static void UtilDNSDeleteHost(MEMORY_TAG host_tag);
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static void RegisterUtilCbWithPowerMgr(void);
#ifdef POWER_MGR_SUPPORT
static STATUS UtilPowerMgrCB(POWER_STATES power_state);
static STATUS UtilPingTriggerCLoseSockets(void);
static STATUS UtilDNSTriggerCLoseSockets(void);
#endif
static STATUS ActionHandleDNSCloseSockets(void);
static STATUS UtilDNSCloseAllSockets(void);

#ifdef IP_CMDC_LINEAR_OFFERS
typedef struct _FECM_REQ_PARAMS
{
    ULONG casm_req_id;
    ULONG rmd_req_id;
    BOOLEAN fecm_request_inprogress;
    DVB_EVENT_REF evt_ref;
    BOOLEAN in_use;
}FECM_REQ_PARAMS;

#define MAX_FECM_DATA_LEN (1024)

typedef struct rmd_response_fecm
{
    MEMORY_TAG fecm_payload_tag;
    ULONG req_id;
}RMD_RESPONSE_FECM;

#define MAX_FECM_REQUESTS (4)
static FECM_REQ_PARAMS  g_fecm_req_params[MAX_FECM_REQUESTS] = {
                       {0, 0, 0, {0,0,0,0}, FALSE},
                       {0, 0, 0, {0,0,0,0}, FALSE},
                       {0, 0, 0, {0,0,0,0}, FALSE},
                       {0, 0, 0, {0,0,0,0}, FALSE}
                       };

static STATUS ActionProcessOfferResponse(void *payload);
static STATUS ActionSendFecmRequest(FECM_REQ_PARAMS *req_params);
static STATUS ActionDisableFecmRequest(FECM_REQ_PARAMS *req_params);
static void Util_Base64DecodeFecm(UBYTE * input, int length, BYTE * output, int * decoded_size);

#define UTIL_ERROR_DBG_PPD(params) printf("utiltask.c: ERR %s() %d ", __FUNCTION__, __LINE__); printf params; printf ("\n");

#if (defined _DEBUG)
    #define  UTIL_DBG_PPD(params)    printf("utiltask.c: DBG %s() %d ", __FUNCTION__, __LINE__); printf params; printf ("\n");
#else
    #define UTIL_DBG_PPD(params)
#endif

/* Enable below line when u need PPD debug prints in release image */
//#define UTIL_DBG_PPD(params) printf("utiltask.c: DBG %s() %d ", __FUNCTION__, __LINE__); printf params; printf ("\n");

#endif

/************************************************************************************
 *
 *  Function Name : ConvertUtilDNSStatus
 *
 *  Description   : convers from ASYNC_DNS_STATUS to STATUS
 *
 *
 *  Parameters    :dns_status[in] :- ASYNC_DNS_STATUS
 *
 *  Changes       :
 *  Returns       :STATUS :- the converted value from ASYNC_DNS_STATUS
 *
 ***********************************************************************************/
static STATUS ConvertUtilDNSStatus(ASYNC_DNS_STATUS dns_status)
{
    STATUS ret_status = NOT_OK;

    switch(dns_status)
    {
        case UTIL_DNS_OK:
        case UTIL_DNS_REQUEST_SENT:
        {
            ret_status = OK;
            break;
        }
        case UTIL_DNS_NOT_OK:
        case UTIL_DNS_NAME_RESOLVE_ERROR:
        case UTIL_DNS_REQUEST_OVERLOAD:
        {
            break;
        }
        default:
            break;
    }

    return ret_status;
}
/************************************************************************************
 *
 *  Function Name : UtilInitAsyncDNS
 *
 *  Description   : This function retrieves the dns servers, initializes dns sessions
 *                  and also initializes the dns cache
 *
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *
 ***********************************************************************************/
void UtilInitAsyncDNS(void)
{
    UtilInitializeDNSSessions();

    UtilInitializeCache();
}
/*******************************************************************************
 *
 * Function Name : InitUtil
 * Description   : initialises all the task parameters
 *
 * Parameters    : None
 *
 * Changes       : none
 * Returns       : none
 *
 ******************************************************************************/

static void InitUtil(void)
{
#if defined(CDI) && defined(ENABLE_PING_UTIL)

/* Initialize all the ping entries */
    InitPing();

#endif /* (CDI) && (ENABLE_PING_UTIL) */

    UtilInitAsyncDNS();

    /* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
    RegisterUtilCbWithPowerMgr();
}

/****************************************************************************
 *
 *  Function Name : RegisterUtilCbWithPowerMgr
 *  Description   : This function registers with power manager to get standby notifications.
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static void RegisterUtilCbWithPowerMgr(void)
{
#ifdef POWER_MGR_SUPPORT
    /* Register with Power manger for standby notification */
    UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "-> RegisterUtilCbWithPowerMgr",
                    "Entry"));
    if (OK != PowerManager_CoreInternalRegisterCallback(POWER_MGR_INTERNAL_UTIL, UtilPowerMgrCB))
    {
        UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "RegisterUtilCbWithPowerMgr",
                        "PowerManager_CoreInternalRegisterCallback failed !!!!"));
    }
    UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "<- RegisterUtilCbWithPowerMgr",
                    "Exit"));
#endif
}
/****************************************************************************
 *
 *  Function Name : UtilTask
 *  Description   :
 *
 *  Input Params  : pdata (not used, needed to satisfy the kernel's task def)
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
/*CQ 997762 - Ping support using Asynchronous DNS */
void UtilTask(void *pdata)
{

    UBYTE err;
    OSMsg *msg;
    ULONG event;
    void *payload;
    UTIL_PING_SYNC_RETURN util_sync_status;

    pdata = pdata; /* to remove warnings */

    /* synchronise all tasks */
    OSSemPend(task_sync_sem, 0 , &err);

    InitUtil();
    InitDnsMediatorSession();

    /* post to next task */
    OSSemPost(task_sync_sem);

    for(;;)
    {

        /* get a message from the queue */
        msg = OSQPend(UTIL_EV_QUEUE, 0, &err);

        event = msg->msg_ev;
        payload = msg->msg_pl;

        switch(event)
        {
#if defined(CDI) && defined(ENABLE_PING_UTIL)

          case  UTIL_EV_START_PING:
                ActionStartPing((UTIL_PL_PING_REQUEST*)payload);
                break;

          case UTIL_EV_CONTINUE_PING:
               ActionContinuePing((PING_ASYNC_DNS_HANDLE*)payload);
               break;

          case UTIL_EV_HANDLE_PING_RESPONSE:
               ActionHandlePingResponse((UTIL_PL_PING_RESPONSE*)payload);
               break;

          case UTIL_EV_HANDLE_PING_TIMEOUT:
               ActionHandlePingTimeout((UTIL_PING_TIMEOUT_RESPONSE*)payload);
               break;

          /* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
          case UTIL_EV_CLOSE_PING_SOCKETS:
               util_sync_status.status = ActionHandlePingCloseSockets();
               break;
#endif /* (CDI) && (ENABLE_PING_UTIL) */
          case UTIL_EV_RESOLVE_SRV_REQUEST:
#ifdef OCT_USED
                /*
                known issue :
                Since OCT Aquisition is decoupled with IP aquisition, We dont know at this point whether STB has aquired IP or not.
                Moreover box having CM will get initial IP from CM and will renew the IP only when its about to expire,
                so till IP is renewed (or dhcpd is restarted) STB wont be able to resolve FQDN.
                */
                ActionResolveOctServNames();
#endif /* OCT_USED */
                break;
          /* CQ 775921 : The below macro expands into a switch case which can be used for context switch
                         from some other task. Check macro definition for more details  */
          case EXECCONTEXT_DELEGATE_HANDLER(payload)
               break;
            case UTIL_EV_RESOLVE_DNS_REQUEST:
            {
                ActionProcessDNSRequest((UTIL_PL_DNS_RESOLVE_REQUEST*)payload);
                break;
            }
            case UTIL_EV_POLL_ON_DNS_SOCKETS:
            {
                ActionResolveDNSRequests();
                break;
            }
            case UTIL_EV_ADD_TO_DNS_CACHE:
            {
                util_sync_status.status = ActionProcessAddtoCache((UTIL_PL_DNS_ADD_TO_CACHE*)payload);
                break;

            }

            case UTIL_EV_DELETE_FROM_CACHE:
            {
                UtilDeleteFromCache(((UTIL_PL_DEL_FROM_CACHE *)payload)->fqdn);
                util_sync_status.status = OK;
            }
            break;

            case UTIL_EV_UPDATE_TO_DNS_CACHE:
            {
                util_sync_status.status = ActionProcessUpdatetoCache((UTIL_PL_DNS_ADD_TO_CACHE*)payload);
                break;

            }

            case UTIL_EV_FIND_IN_DNS_CACHE:
            {
                util_sync_status.status = ActionProcessFindInCache((UTIL_PL_DNS_FIND_IN_CACHE*)payload);
                break;
            }
            case UTIL_EV_SET_HOST_BY_NAME:
            {
                util_sync_status.status = ActionProcessSetHostByName((UTIL_PL_DNS_SET_HOST_NAME*)payload);
                break;
            }
            /* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
            case UTIL_EV_CLOSE_DNS_SOCKETS:
            {
                util_sync_status.status = ActionHandleDNSCloseSockets();
                break;
            }
#ifdef IP_CMDC_LINEAR_OFFERS
            case UTIL_EV_FECM_REQUEST:
            {
                util_sync_status.status = ActionSendFecmRequest((FECM_REQ_PARAMS *) payload);
                break;
            }
            case UTIL_EV_PPD_OFFER_RESPONSES:
            {
                util_sync_status.status = ActionProcessOfferResponse(payload);
                break;
            }
            case UTIL_EV_DISABLE_FECM:
            {
                util_sync_status.status = ActionDisableFecmRequest((FECM_REQ_PARAMS *)payload);
                break;
            }
#endif
            default:
                  util_sync_status.status = ERROR;
                  break;
        }

        if(msg->mailbox)
        {
            OSSyncResponse(&util_sync_status,sizeof(util_sync_status),msg->mailbox,UTIL_TASK,0,UTIL_EV_SYNC_RETURN,msg->mb_count);
        }

        /*Free the OS msg buffer*/
        OSFreeMsgBuffer(msg);
    }
}

#ifdef POWER_MGR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : UtilPowerMgrCB
 *  Description   : Callback registered with power manager for notifying system standby
 *
 *  Parameters    : power_state
 *
 *  Changes       : None
 *  Returns       : OK on successful sockets closure, else NOT_OK
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS UtilPowerMgrCB(POWER_STATES power_state)
{
    STATUS status = OK;


    UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "-> UtilPowerMgrCB",
                   "Entry"));

    if ((STANDBY_TO_SHUTDOWN == power_state) || (STANDBY_TO_SUSPEND == power_state))
    {
        /* Step 1 : Trigger closing of Ping sockets */
        status = UtilPingTriggerCLoseSockets();


        UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "UtilPowerMgrCB",
                        "status=%d", status));

        /* Step 2 : Trigger closing of DNS sockets */
        status |= UtilDNSTriggerCLoseSockets();
    }

    UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "<- UtilPowerMgrCB",
                   "Exit ret_val = %d", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : UtilPingTriggerCLoseSockets
 *  Description   : Closes all Ping sockets
 *
 *  Parameters    : None

 *  Changes       : None
 *  Returns       : OK on successful sockets closure, else NOT_OK
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS UtilPingTriggerCLoseSockets(void)
{
    STATUS status = OK;
#if defined(CDI) && defined(ENABLE_PING_UTIL)
    ULONG return_event = 0;
    UTIL_PING_SYNC_RETURN return_payload;

    UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "-> UtilPingTriggerCLoseSockets",
                   "Entry"));

    status = OSQEasyPostSyncTimeout(NULL,
                                        0,
                                        UTIL_EV_QUEUE,
                                        OSGetTaskID(),
                                        UTIL_TASK,
                                        UTIL_EV_CLOSE_PING_SOCKETS,
                                        &return_event,
                                        &return_payload,
                                        sizeof(UTIL_PING_SYNC_RETURN),
                                        OS_NO_TIMEOUT);

    UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "UtilPingTriggerCLoseSockets",
                   "OS Sync post status = %d", status));

    if(OK == status)
    {
        status = return_payload.status;
    }

    UTIL_PING_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                   "<- UtilPingTriggerCLoseSockets",
                   "Exit status=%d", status));
#endif
    return status;
}


/*******************************************************************************
 *
 *  Function Name : UtilDNSTriggerCLoseSockets
 *  Description   : Closes all DNS sockets
 *
 *  Parameters    : None

 *  Changes       : None
 *  Returns       : OK on successful sockets closure, else NOT_OK
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS UtilDNSTriggerCLoseSockets(void)
{
    ULONG return_event = 0;
    UTIL_PING_SYNC_RETURN return_payload;
    STATUS status = NOT_OK;

    UTIL_ADNS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "-> UtilDNSTriggerCLoseSockets",
                    "Entry"));

    status = OSQEasyPostSyncTimeout(NULL,
                                        0,
                                        UTIL_EV_QUEUE,
                                        OSGetTaskID(),
                                        UTIL_TASK,
                                        UTIL_EV_CLOSE_DNS_SOCKETS,
                                        &return_event,
                                        &return_payload,
                                        sizeof(UTIL_PING_SYNC_RETURN),
                                        OS_NO_TIMEOUT);

    UTIL_ADNS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "UtilDNSTriggerCLoseSockets",
                    "OS Sync post status = %d", status));

    if(OK == status)
    {
        status = return_payload.status;
    }

    UTIL_ADNS_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "<- UtilDNSTriggerCLoseSockets",
                    "Exit status=%d", status));

    return status;
}
#endif

/******************************************************************************
 *
 *  Function Name : ActionResolveOctServNames
 *
 *  Description   : This function will resolve the oct contained server names
 *                  from FQDN to IP address and also post an event to application saying OCT
 *                  contained FQDNs are now resolved.
 *
 *  Parameters    : void
 *
 *  Changes       : On-Demand active server list
 *  Returns       : void
 *
 ******************************************************************************/
#ifdef OCT_USED
static void ActionResolveOctServNames(void)
{
    OCT_ResolveSrvNames();
}
#endif
/******************************************************************************
 *
 *  Function Name : UtilValidateDNSSessionTimeout
 *
 *  Description   : This function will check if a particular DNS Session has
 *                  timed out or not
 *
 *  Parameters    : this_session :- [in]Dns session to be timeout validated
 *
 *  Changes       :
 *  Returns       : STATUS :- OK on success and NOT_OK on timeout
 *
 ******************************************************************************/
ASYNC_DNS_STATUS UtilValidateDNSSessionTimeout(DNS_SESSION* this_session)
{
    ASYNC_DNS_STATUS ret_status = UTIL_DNS_OK;

    this_session->timeout--;

    if(this_session->timeout <= 0)
    {
       ret_status=  UTIL_DNS_TIMED_OUT;
    }

    return ret_status;
}
/******************************************************************************
 *
 *  Function Name : UtilTryNextDNSServer
 *
 *  Description   : This function will increment the dns server index so that
 *                  dns resolution can be done using this new server
 *
 *  Parameters    : this_session :- [in]Dns session
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void UtilTryNextDNSServer(DNS_SESSION* this_session)
{
    this_session->retryservers++;
}

/******************************************************************************
 *
 *  Function Name : ActionResolveDNSRequests
 *
 *  Description   : This function is responsible for polling on sockets that are
 *                  pending dns requests. The pending requests are sent to the
 *                  dns servers. The response from the server is processed and
 *                  stored in cache.
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ActionResolveDNSRequests(void)
{
    struct fd_set fd_read;
    int32_t result = 0,i = 0;
    int32_t max_socket_fd = 0, socket_fd = 0;
    ASYNC_DNS_STATUS ret_status = UTIL_DNS_NOT_OK;
    MEMORY_TAG host_tag = NULL;
    HOSTENT* host_ent = NULL;
    BYTE* fqdn = NULL;
    /* CQ978339 */
    struct sal_un_in_addr temp_addr[CFG_MAX_HX_ADDRS-1];
    ASYNC_DNS_STATUS add_to_cache_status = UTIL_DNS_NOT_OK;

    UTIL_ADNS_DBG((CORE_SEVERITY_ENTRY,
                   INS_FILE_LINE,
                   "ActionResolveDNSRequests" ,
                   "Entering ActionResolveDNSRequests "));

    util_dns_poll_timer = FALSE;

    sal_fdzero(&fd_read);

    for(i =0 ; i < MAX_DNS_SESSIONS ; i++)
    {
        if((TRUE == dns_sessions[i].is_valid) && (INVALID_SOCKET != dns_sessions[i].fd))
        {
            socket_fd = dns_sessions[i].fd;
            if( socket_fd >= max_socket_fd)
            {
                max_socket_fd = socket_fd + 1;
            }

            sal_fdset(dns_sessions[i].fd , &fd_read);
        }
    }

    if (max_socket_fd > 0)
    {
        result = sal_select(max_socket_fd,&fd_read,(PFDSET)0,(PFDSET)0,&dns_select_timeout);

        if (result < 0)
        {
             UTIL_ADNS_DBG((CORE_SEVERITY_WARNING,
                            INS_FILE_LINE,
                            "ActionResolveDNSRequests",
                            "SOCKET ERROR!! select() result = %d errno = %d ",
                            result, sal_getlasterror()));

        }
    }

    for(i =0 ; i < MAX_DNS_SESSIONS ; i++)
    {
        if((dns_sessions[i].is_valid != TRUE) || (NULL == dns_sessions[i].fqdn))
        {
            continue;
        }

        if( OK == CMIMemoryLock(dns_sessions[i].fqdn, (void**)&fqdn))
        {
            if(OK == CMIMemoryRequest(&host_tag,NO_DISCARD,sizeof(HOSTENT)))
            {
                if(OK == CMIMemoryLock(host_tag,(void**)&host_ent))
                {
                    /*if the previous dns session with the same fqdn in the loop was already resolved
                    no need to read response from dns server.  search for the fqdn in cache*/
                    if(UTIL_DNS_OK == UtilFindInCache(fqdn,&host_ent))
                    {
                        dns_sessions[i].dns_response_callback(UTIL_DNS_OK,dns_sessions[i].dns_cb_handle,&host_ent);
                        sal_fdclr(dns_sessions[i].fd ,&fd_read);
                        UtilDeleteDNSSession(&dns_sessions[i]);

                        UtilDNSDeleteHost(host_tag);
                        host_tag = NULL;

                        UTIL_ADNS_DBG((CORE_SEVERITY_WARNING,
                                       INS_FILE_LINE,
                                       "ActionResolveDNSRequests",
                                       "found in cache"));

                        continue;
                    }
                    if(sal_fdisset(dns_sessions[i].fd ,&fd_read))
                    {
                        UTIL_ADNS_DBG((CORE_SEVERITY_WARNING,
                                       INS_FILE_LINE,
                                       "ActionResolveDNSRequests",
                                       "DNS Socket %u is SET",dns_sessions[i].fd));

                        /*CQ978339 We need to initialize h_addr_list[1] and [2]  here else
                          if multiple IP addresses are available for this host it won't
                          be parsed .
                          Note : This is because DNS client stores the first IP address
                          in ip_addr variable in HOSTENT structure itself */

                        /* CQ 992431  */
                        memset(temp_addr, 0 , sizeof(temp_addr));

                        host_ent->h_addr_list[1] = (PFCHAR)(&temp_addr[0]);
                        host_ent->h_addr_list[2] = (PFCHAR)(&temp_addr[1]);

                        ret_status = UtilRetreiveDNSData(&dns_sessions[i],host_ent,fqdn);

                        if(UTIL_DNS_OK == ret_status)
                        {
                             add_to_cache_status = UtilAddToDNSCache(fqdn,host_ent,FALSE);

                        UTIL_ADNS_DBG((CORE_SEVERITY_WARNING,
                                       INS_FILE_LINE,
                                       "ActionResolveDNSRequests",
                                       "added DNS info to cache FQDN: %s",fqdn));
						
                             dns_sessions[i].dns_response_callback(add_to_cache_status,dns_sessions[i].dns_cb_handle,&host_ent);

                             /*Delete the DNS Session once it is resolved*/
                             UtilDeleteDNSSession(&dns_sessions[i]);

                             UtilDNSDeleteHost(host_tag);
                             host_tag = NULL;

                             continue;
                         }

                    }

                    ValidateDNSSessionTimeoutAndRetryServer(&dns_sessions[i],(UBYTE*)fqdn);

                    CMIMemoryUnlock(host_tag);
                }

                if(NULL != host_tag)
                {
                    CMIMemoryRelease(&host_tag);
                    host_tag = NULL;
                }
            }

            if(dns_sessions[i].fqdn != NULL)
            {
                CMIMemoryUnlock(dns_sessions[i].fqdn);
            }

        }
        else
        {
            dns_sessions[i].dns_response_callback(UTIL_DNS_NAME_RESOLVE_ERROR,dns_sessions[i].dns_cb_handle,NULL);

            UtilDeleteDNSSession(&dns_sessions[i]);

            UTIL_ADNS_DBG((CORE_SEVERITY_CRITICAL,
                           INS_FILE_LINE,
                           "ActionResolveDNSRequests",
                           "Fqdn retrieval error :: CMI memory Lock failed"));
        }
    }

    RequestDNSPollTimer(UTIL_DNS_POLL_TICK);

                UTIL_ADNS_DBG((CORE_SEVERITY_WARNING,
                               INS_FILE_LINE,
                               "ActionResolveDNSRequests",
                               "END"));
	
}
/******************************************************************************
 *
 *  Function Name : ValidateDNSSessionTimeoutAndRetryServer
 *
 *  Description   : validate the DNS session and retry sending the request
 *                  to either the same sever or next server depending on
 *                  whether it as timed out the retries on the same server
 *
 *  Parameters    : fqdn :- [in]full qualified domain name
 *                  this_session :- [in]DNS session
 *
 *  Changes       :
 *  Returns       : UTIL_DNS_NOT_OK on timeout and UTIL_DNS_OK on no timeout
 *
 ******************************************************************************/
void ValidateDNSSessionTimeoutAndRetryServer(DNS_SESSION* this_session,UBYTE* fqdn)
{
    ASYNC_DNS_STATUS ret_status = UTIL_DNS_OK;
    ASYNC_DNS_STATUS response_status = UTIL_DNS_NOT_OK;

                UTIL_ADNS_DBG((CORE_SEVERITY_WARNING,
                               INS_FILE_LINE,
                               "ValidateDNSSessionTimeoutAndRetryServer",
                               "start"));

    if(this_session != NULL)
    {
        ret_status = UtilValidateDNSSessionTimeout(this_session);

        /*if session has timed out*/
        if(UTIL_DNS_TIMED_OUT == ret_status)
        {
            this_session->timeout = DNS_RETRY_TIMEOUT;

            this_session->retry++;


#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
	   /*   Get the Valid server index to retry DNS resolution    */
	    this_session->retry = getValidDNSServerIndex(this_session->retry);
#endif

            /* ULive01938533: CLONE of 1746126: [Viasat OTT MNT] To retry alternate
        	DNS server , instead of trying 1st server for 3 times and the ...*/

            if(this_session->retry > MAX_DNS_RETRIES)
            {
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
		this_session->retry = 0;
                /*  
                Reset the number of retries to the valid server index.
                0 th index may not valid in co-exitence scenarios.
                Valid DNS server may be in other indexes, find out the right index starting with 0.
                If we dont perform it, we might exit without retrying 
                */
		this_session->retry = getValidDNSServerIndex(this_session->retry);

#else
                /*reset the number of retries for the new server*/
                this_session->retry = 0;

#endif
                /*Close the DNS Socket*/
                if(this_session->fd != INVALID_SOCKET)
                {
                    sal_closesocket(this_session->fd );
                    this_session->fd = INVALID_SOCKET;
                }

                if(NULL != this_session->dns_packet)
                {
                    UtilTrFreeRawBuffer(this_session->dns_packet);
                    this_session->dns_packet = NULL;
                }

                UtilTryNextDNSServer(this_session);
            }

            if(this_session->retryservers < getNumberOfDnsServer())
            {
                response_status = UtilSendDNSRequest(this_session,(BYTE*)fqdn);

                UTIL_ADNS_DBG((CORE_SEVERITY_WARNING,
                               INS_FILE_LINE,
                               "ValidateDNSSessionTimeoutAndRetryServer",
                               "retry request details - retry:%d , retryservers: %d FD:%d",this_session->retry,this_session->retryservers,this_session->fd));

                /*ULive01133334-[IL]: EPG killed on ethernet unplug & plug-in scenario. */
                /*request is not sent when ethernet goes down just as the packet is being sent*/
            	if(UTIL_DNS_REQUEST_SENT != response_status )
                {
                	this_session->dns_response_callback(UTIL_DNS_NAME_RESOLVE_ERROR,this_session->dns_cb_handle,NULL);

                	UtilDeleteDNSSession(this_session);
                }
            }
            else if( this_session->retryservers >= getNumberOfDnsServer())
            {
                UTIL_ADNS_DBG((CORE_SEVERITY_WARNING,
                               INS_FILE_LINE,
                               "ValidateDNSSessionTimeoutAndRetryServer",
                               "UTIL_DNS_NAME_RESOLVE_ERROR"
                             ));
                /*send DNS_NAME_RESOLVE_ERROR to client*/
                this_session->dns_response_callback(UTIL_DNS_NAME_RESOLVE_ERROR,this_session->dns_cb_handle,NULL);

                /*Delete DNS Session*/
                UtilDeleteDNSSession(this_session);
             }
        }
    }
                UTIL_ADNS_DBG((CORE_SEVERITY_WARNING,
                               INS_FILE_LINE,
                               "ValidateDNSSessionTimeoutAndRetryServer",
                               "end"));
	
}

/*******************************************************************************
 *
 * Function Name : ActionHandleDNSCloseSockets
 * Description   : Closes all the DNS sockets
 * Parameters    :UCOS OSSyncResponse handler arguments payload, mailbox &
 *                  mailbox_count
 * Returns       : OK on success. NOT_OK on failure.
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS ActionHandleDNSCloseSockets(void)
{
    STATUS status;

    UTIL_ADNS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "-> ActionHandlePingCloseSockets",
                    "Entry"));

    status = UtilDNSCloseAllSockets();

    UTIL_ADNS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                    "<- ActionHandlePingCloseSockets",
                    "Exit status=%d",status));

    return status;
}


/*******************************************************************************
 *
 * Function Name : UtilDNSCloseAllSockets
 * Description   : Closes all the DNS sockets
 * Parameters    :None
 * Returns       :  OK on success. NOT_OK on failure.
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS UtilDNSCloseAllSockets(void)
{
    UBYTE indx;

    UTIL_ADNS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"-> UtilDNSCloseAllSockets", "Entry"));

    for(indx = 0; indx < MAX_DNS_SESSIONS; indx++)
    {
        if((INVALID_SOCKET != dns_sessions[indx].fd) && (TRUE == dns_sessions[indx].is_valid))
        {
            sal_closesocket(dns_sessions[indx].fd);

            /* Make the socket invalid, to avoid any misuse of it somewhere else further */
            dns_sessions[indx].fd = INVALID_SOCKET;
            dns_sessions[indx].is_valid = FALSE;

            /* Calling the client's callback is deliberately avoided below, considering there could be a risk that
                        the registered client could disturb the shutdown process by having any OS Async posts further
                        in its callback implementation. Hence the following peace of code has been made a dead code */
#if 0
            /* Call the client's callback to say DNS could not be resolved */
            if (NULL != dns_sessions[i].dns_response_callback)
            {
                dns_sessions[i].dns_response_callback(UTIL_DNS_NAME_RESOLVE_ERROR,
                                                        dns_sessions[i].dns_cb_handle,
                                                        NULL);
            }
#endif
        }
    }

    UTIL_ADNS_DBG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,"<- UtilDNSCloseAllSockets", "Exit"));

    return OK;
}


/******************************************************************************
 *
 *  Function Name : ActionProcessDNSRequest
 *
 *  Description   : This function is responsible for sending dns request to the
 *                  DNS server incase it is not present in cache and it is not
 *                  in dotted decimal notation
 *
 *  Parameters    : payload :- [in]DNS Request payload
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ActionProcessDNSRequest(UTIL_PL_DNS_RESOLVE_REQUEST* payload)
{
    HandleProcessDNSRequest(payload->fqdn,payload->dns_response_cb,payload->dns_cb_handle);
}

/******************************************************************************
 *
 *  Function Name : HandleProcessDNSRequest
 *
 *  Description   : This function is responsible for sending dns request to the
 *                  DNS server incase it is not present in cache and it is not
 *                  in dotted decimal notation
 *
 *  Parameters    : fqdn :- [in]full qualified domain name
 *                  dns_response_cb :- [in]callback of the client to get DNS updates
 *                  dns_cb_handle :- [in]handle to uniquely identify the dns req
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
ASYNC_DNS_STATUS HandleProcessDNSRequest(MEMORY_TAG fqdn_tag,DNS_RESP_CB dns_response_cb , ULONG dns_cb_handle)
{
    ASYNC_DNS_STATUS in_cache_status = UTIL_DNS_NOT_OK;
    ASYNC_DNS_STATUS response_status = UTIL_DNS_NOT_OK;
    ULONG ip_addr = 0;
    LONG iter = 0;
    BYTE* req_fqdn = NULL;
    MEMORY_TAG host_tag = NULL;
    HOSTENT* host_ent = NULL;

    do
    {
        if(OK == CMIMemoryRequest(&host_tag,NO_DISCARD,sizeof(HOSTENT)))
        {
            if(OK == CMIMemoryLock(host_tag,(void**)&host_ent))
            {
                memset(host_ent, 0, sizeof(HOSTENT));
                if(OK == CMIMemoryLock(fqdn_tag,(void**)&req_fqdn))
                {
                    /*if fqdn is an ip address then return as is*/
                    if((ip_addr = inet_aton((char *)req_fqdn)) != 0)
                    {
                        /*if ip address is in dotted decimal notation*/
                        host_ent->ip_addr.s_un.s_addr = ip_addr;
                        host_ent->h_addrtype = AF_INET;

                        dns_response_cb(UTIL_DNS_OK,dns_cb_handle,&host_ent);

                        UtilDNSDeleteFQDN(fqdn_tag);
                        fqdn_tag = NULL;

                        UtilDNSDeleteHost(host_tag);
                        host_tag = NULL;

                        response_status = UTIL_DNS_OK;

                        break;
                    }
                    else/*if ip address is not in dotted decimal notation*/
                    {
                        /*if valid entry is present in cache then return from cache*/
                        in_cache_status = UtilFindInCache(req_fqdn,&host_ent);

                        if(UTIL_DNS_OK == in_cache_status)
                        {
                            dns_response_cb(UTIL_DNS_OK,dns_cb_handle,&host_ent);

                            UtilDNSDeleteFQDN(fqdn_tag);
                            fqdn_tag = NULL;

                            UtilDNSDeleteHost(host_tag);
                            host_tag = NULL;

                            response_status = UTIL_DNS_OK;

                            break;
                        }
                        else
                        {
                            /*if not present in cache then send a dns request*/
                            for(iter =0 ; iter < MAX_DNS_SESSIONS ; iter++)
                            {
                                if(FALSE == dns_sessions[iter].is_valid)
                                {
                                    dns_sessions[iter].fqdn = fqdn_tag;
                                    dns_sessions[iter].time = OSTimeGet();
                                    dns_sessions[iter].timeout = DNS_RETRY_TIMEOUT;
                                    dns_sessions[iter].is_valid = TRUE;
                                    dns_sessions[iter].dns_cb_handle = dns_cb_handle;
                                    dns_sessions[iter].dns_response_callback = dns_response_cb;


#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
				   /* 1st time request for DNS resolution always should be from index 0 to find out a proper DNS server index */
				    dns_sessions[iter].retry = 0; 
				    dns_sessions[iter].retry = getValidDNSServerIndex(dns_sessions[iter].retry);
#endif


                                    response_status = UtilSendDNSRequest(&dns_sessions[iter],req_fqdn);

                	UTIL_ADNS_DBG((CORE_SEVERITY_WARNING,
                               INS_FILE_LINE,
                               "HandleProcessDNSRequest",
                               "FIRST request details - retry:%d , retryservers: %d, FD: %d",dns_sessions[iter].retry,dns_sessions[iter].retryservers,dns_sessions[iter].fd));

                                    if(UTIL_DNS_REQUEST_SENT != response_status )
                                    {
                                       dns_response_cb(UTIL_DNS_NAME_RESOLVE_ERROR,dns_cb_handle,NULL);

                                       UtilDeleteDNSSession(&dns_sessions[iter]);
                                       fqdn_tag = NULL;
                                    }
                                    else
                                    {
                                       /*send the request sent notification to client*/
                                        dns_response_cb(response_status,dns_sessions[iter].dns_cb_handle,NULL);

                                       /*If there are any pending requests. please poll*/
                                        RequestDNSPollTimer(UTIL_DNS_POLL_TICK);
                                    }
                                    break;
                                }
                            }

                            if(iter >= MAX_DNS_SESSIONS)
                            {
                                response_status = UTIL_DNS_REQUEST_OVERLOAD;
                                dns_response_cb(UTIL_DNS_REQUEST_OVERLOAD,dns_cb_handle,NULL);

                                UtilDNSDeleteFQDN(fqdn_tag);
                                fqdn_tag = NULL;

                                UtilDNSDeleteHost(host_tag);
                                host_tag = NULL;

                                break;
                            }
                        }
                    }

                    if(NULL != fqdn_tag)
                    {
                        CMIMemoryUnlock(fqdn_tag);
                    }
                }
                else
                {
                    CMIMemoryRelease(&fqdn_tag);
                }

                if(NULL != host_tag)
                {
                    CMIMemoryUnlock(host_tag);
                }
            }

            if(NULL != host_tag)
            {
                CMIMemoryRelease(&host_tag);
                host_tag = NULL;
            }
        }
    }while(FALSE);

    return response_status;
}
/******************************************************************************
 *
 *  Function Name : ActionProcessAddtoCache
 *
 *  Description   : This function is responsible for adding resolved entry to
 *                  cache
 *
 *  Parameters    : payload :- [in]fqdn<-->ip address mapping to be added
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
STATUS ActionProcessAddtoCache(UTIL_PL_DNS_ADD_TO_CACHE* payload)
{
    ASYNC_DNS_STATUS add_cache_status = UTIL_DNS_NOT_OK;
    STATUS ret_status = NOT_OK;

    add_cache_status = UtilAddToDNSCache(payload->fqdn,payload->p_host,payload->bDottedDecimal);

    ret_status = ConvertUtilDNSStatus(add_cache_status);

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : ActionProcessUpdatetoCache
 *
 *  Description   : This function is responsible for adding resolved entry to
 *                  cache
 *
 *  Parameters    : payload :- [in]fqdn<-->ip address mapping to be added
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
STATUS ActionProcessUpdatetoCache(UTIL_PL_DNS_ADD_TO_CACHE* payload)
{
    ASYNC_DNS_STATUS add_cache_status = UTIL_DNS_NOT_OK;
    STATUS ret_status = NOT_OK;

    add_cache_status = UtilUpdateToDNSCache(payload->fqdn,payload->p_host,payload->bDottedDecimal);

    ret_status = ConvertUtilDNSStatus(add_cache_status);

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : ActionProcessFindInCache
 *
 *  Description   : This function is responsible for finding resolved entry in
 *                  cache
 *
 *  Parameters    : payload :- [in]fqdn<-->ip address mapping to be found in
 *                             cache
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
STATUS ActionProcessFindInCache(UTIL_PL_DNS_FIND_IN_CACHE* payload)
{
    ASYNC_DNS_STATUS in_cache_status = UTIL_DNS_NOT_OK;
    STATUS ret_status = NOT_OK;

    in_cache_status = UtilFindInCache(payload->fqdn,payload->p_host);

    ret_status = ConvertUtilDNSStatus(in_cache_status);

    return ret_status;
}

#ifdef IP_CMDC_LINEAR_OFFERS
#define FECM_REQ_MAX_IDENTIFIER_VALUE (32767)
/******************************************************************************
 *
 *  Function Name : generateUniqueFecmHandle
 *
 *  Description   : This function is responsible for generating unique fecm handle.
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : unique fecm handle
 *
 ******************************************************************************/
static ULONG generateUniqueFecmHandle(void)
{
    static USHORT last_fecm_handle = 1;

    /* Request message identifier used to
       track and match request/responses,
       value should be 0 - 32767 */
    if(last_fecm_handle > FECM_REQ_MAX_IDENTIFIER_VALUE)
    {
        last_fecm_handle = 1;
    }
    ++last_fecm_handle;

    UTIL_DBG_PPD(("generateUniqueFecmHandle: Fecm hanlde:[%u]", last_fecm_handle));

    return (ULONG)last_fecm_handle;
}

/******************************************************************************
 *
 *  Function Name : Util_DisableFecm
 *
 *  Description   : This function is responsible for disabling/destroying fecm request.
 *
 *  Parameters    : [In] ULONG req_id
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
ULONG Util_DisableFecm(ULONG req_id)
{
    STATUS ret_status = NOT_OK;
    FECM_REQ_PARAMS req_params = {0, };

    UTIL_DBG_PPD(("Entered Util_DisableFecm() : req_id = %lu", req_id));

    req_params.casm_req_id = req_id;
    ret_status = OSQEasyPost(&req_params, sizeof(req_params), UTIL_EV_QUEUE, OSGetTaskID(), UTIL_TASK, UTIL_EV_DISABLE_FECM);
    if(OK == ret_status)
    {
        UTIL_DBG_PPD(("Util_DisableFecm(): UTIL_EV_DISABLE_FECM event successfully posted to Utiltask"));
    }
    else
    {
        UTIL_ERROR_DBG_PPD(("Util_DisableFecm(): Cannot disable fecm request. ret_status = %d", ret_status));
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : ActionDisableFecmRequest
 *
 *  Description   : This function is responsible for triggering the appropriate RMD API to
 *                  to cancel/destroy the ongoing fecm reuest.
 *
 *  Parameters    : [in] req_params
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
static STATUS ActionDisableFecmRequest(FECM_REQ_PARAMS *req_params)
{
    STATUS ret_status = OK;
    UBYTE index = 0;

    if(NULL != req_params)
    {
        for(; index < MAX_FECM_REQUESTS; index++)
        {
            UTIL_DBG_PPD(("ActionDisableFecmRequest(): req_params->casm_req_id = %lu, g_fecm_req_params[index].casm_req_id = %lu", req_params->casm_req_id, g_fecm_req_params[index].casm_req_id));
            if( (TRUE == g_fecm_req_params[index].in_use) && (g_fecm_req_params[index].casm_req_id == req_params->casm_req_id) )
            {
                UTIL_DBG_PPD(("ActionDisableFecmRequest(): req_params->casm_req_id matching with g_fecm_req_params[index].casm_req_id at index = %u", index));
                /* Reset both rmd_req_id and casm_req_id to 0.
                   This will eventually result in destroying the corresponding request and discarding the response */
                UTIL_DBG_PPD(("ActionDisableFecmRequest(): req_params->casm_req_id = %lu. Resetting rmd_req_id and casm_req_id to 0, g_fecm_req_params[index].fecm_request_inprogress and g_fecm_req_params[index].in_use to FALSE.", req_params->casm_req_id));
                g_fecm_req_params[index].rmd_req_id = 0;
                g_fecm_req_params[index].casm_req_id = 0;
                g_fecm_req_params[index].fecm_request_inprogress = FALSE;
                g_fecm_req_params[index].in_use = FALSE;

                break;
            }
            else
            {
                UTIL_DBG_PPD(("ActionDisableFecmRequest(): index = %d, req_params->casm_req_id = %lu, g_fecm_req_params[index].casm_req_id = %lu, g_fecm_req_params[index].in_use = %d. This request is already disabled OR request id not matching.", index, req_params->casm_req_id, g_fecm_req_params[index].casm_req_id, g_fecm_req_params[index].in_use));
            }
        }

        if(index >= MAX_FECM_REQUESTS)
        {
             UTIL_DBG_PPD(("ActionDisableFecmRequest(): rmd_req_id is not matching with g_fecm_req_params[indx].rmd_req_id-s. Cannot disable Fecm request!!!"));
        }

    }
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : Util_RequestFecmRmd
 *
 *  Description   : This function is responsible for initiating the offer id request.
 *
 *  Parameters    : [In] DVB_EVENT_REF *event_ref
 *                  [Out] ULONG *req_id        unique id generated for each fecm request
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
ULONG Util_RequestFecmRmd(DVB_EVENT_REF *event_ref, ULONG *req_id)
{
    STATUS ret_status = NOT_OK;
    ULONG casm_req_id = 0;
    FECM_REQ_PARAMS req_params = {0, };

    UTIL_DBG_PPD(("Entered Util_RequestFecm()"));

    if(NULL != event_ref)
    {
        req_params.evt_ref = *event_ref;

        casm_req_id = generateUniqueFecmHandle();
        /* Fill this casm request is in req_params as well */
        req_params.casm_req_id = casm_req_id;

        /* Post this request to Util task */
        UTIL_DBG_PPD(("Util_RequestFecm(): Posting UTIL_EV_FECM_REQUEST event to Utiltask : casm_req_id = %lu", casm_req_id));
        ret_status = OSQEasyPost(&req_params, sizeof(req_params), UTIL_EV_QUEUE, OSGetTaskID(), UTIL_TASK, UTIL_EV_FECM_REQUEST);
        if(OK == ret_status)
        {
            UTIL_DBG_PPD(("Util_RequestFecm(): UTIL_EV_FECM_REQUEST event successfully posted to Utiltask"));
            *req_id = casm_req_id;
        }
        else
        {
            UTIL_ERROR_DBG_PPD(("Util_RequestFecm(): Cannot send fecm request. ret_status = %d", ret_status));
        }
    }
    else
    {
        UTIL_ERROR_DBG_PPD(("Util_RequestFecm(): event_ref is NULL. Cannot proceed with fecm request"));
    }


    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : ActionSendFecmRequest
 *
 *  Description   : This function is responsible for triggering the appropriate RMD API to
 *                  to send content detail query to get offer id.
 *
 *  Parameters    : payload :- [in] req_params
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
static STATUS ActionSendFecmRequest(FECM_REQ_PARAMS *req_params)
{
    ULONG req_id = 0;
    STATUS ret_status = NOT_OK;
    UBYTE index = 0;

    if(NULL != req_params)
    {
        for(; index < MAX_FECM_REQUESTS; index++)
        {
            if(g_fecm_req_params[index].in_use == FALSE)
            {
                g_fecm_req_params[index].in_use = TRUE;

                g_fecm_req_params[index].casm_req_id = req_params->casm_req_id;

                ret_status = DP_RMD_SendOfferIdRequest(&(req_params->evt_ref), &req_id);
                if(OK == ret_status)
                {
                    /* Update  g_fecm_req_params[index].rmd_req_id with the above received request id */
                    UTIL_DBG_PPD(("ActionSendFecmRequest(): After DP_RMD_SendOfferIdRequest(): req_id returned by rmd = %lu", req_id));
                    g_fecm_req_params[index].rmd_req_id = req_id;
                    g_fecm_req_params[index].fecm_request_inprogress = TRUE;
                }
                break;
            }
        }

        if(index >= MAX_FECM_REQUESTS)
        {
             UTIL_ERROR_DBG_PPD(("ActionSendFecmRequest(): No slots are free to proceed with Fecm request !!!"));
        } 
    }
    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : ActionProcessOfferResponse
 *
 *  Description   : This function is responsible for triggering the appropriate RMD API to
 *                  to process the response received for the ppd offer related queries.
 *
 *  Parameters    : payload :- [in] payload
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
static STATUS ActionProcessOfferResponse(void *payload)
{
    ULONG req_id = 0;
    UBYTE indx = 0;
    USHORT is_valid_response = 0;
    STATUS ret_status = OK;

    for(; indx < MAX_FECM_REQUESTS; indx++)
    {
        is_valid_response = DP_RMD_Is_Valid_Response(payload, g_fecm_req_params[indx].rmd_req_id);
        if(is_valid_response == 1)
        {
            break;
        }
    }
    if(indx < MAX_FECM_REQUESTS) //This means the response matches. Continue to process the response
    {
        DP_RMD_Handle_PPD_MetadataResponse(payload, g_fecm_req_params[indx].rmd_req_id,  &req_id);
        UTIL_DBG_PPD(("ActionProcessOfferResponse: req_id after DP_RMD_Handle_PPD_MetadataResponse() = %lu", req_id));
        if(0 != req_id)
        {
             UTIL_DBG_PPD(("ActionProcessOfferResponse: g_fecm_req_params[indx].rmd_req_id = %lu, req_id = %lu    updating  g_fecm_req_params[indx].rmd_req_id to req_id", g_fecm_req_params[indx].rmd_req_id, req_id));
            /* offer detail query to fetch the offer payload is fired. so update this new request handle to  g_fecm_req_params[indx].rmd_req_id */
             g_fecm_req_params[indx].rmd_req_id = req_id;
        }
    }
    else
    {
        /* This particular response is not valid. Free the corresponding req and response nodes.*/
        UTIL_DBG_PPD(("ActionProcessOfferResponse: response is not valid. Destroying the request and Response"));
        DP_RMD_Destroy_ReqAndResponse(payload);
    }

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : Util_OfferResponseRmd
 *  Description   : Called when CMDC response is received for offer related queries
 *
 *  Parameters    : payload - event payload form RMD
 *                : payload_size - size of event payload form RMD
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void Util_OfferResponseRmd(void *payload, int payload_size)
{
    UTIL_DBG_PPD(("Entered Util_OfferResponseRmd(): Posting UTIL_EV_PPD_OFFER_RESPONSES event to Utiltask."));
    (void)OSQEasyPost(payload, payload_size, UTIL_EV_QUEUE, OSGetTaskID(), UTIL_TASK, UTIL_EV_PPD_OFFER_RESPONSES);
}

/* Decode alphabet for Base64 */
static BYTE decodeTable[] =   { -1, -1, -1, 62, -1, -1, -1, 63, /* 28 .. 2F */
                                 52, 53, 54, 55, 56, 57, 58, 59, /* 30 .. 37 */
                                 60, 61, -1, -1, -1, -1, -1, -1, /* 38 .. 3F */
                                 -1,  0,  1,  2,  3,  4,  5,  6, /* 40 .. 47 */
                                  7,  8,  9, 10, 11, 12, 13, 14, /* 48 .. 4F */
                                  15, 16, 17, 18, 19, 20, 21, 22, /* 50 .. 57 */
                                  23, 24, 25, -1, -1, -1, -1, -1, /* 58 .. 5F */
                                  -1, 26, 27, 28, 29, 30, 31, 32, /* 60 .. 67 */
                                  33, 34, 35, 36, 37, 38, 39, 40, /* 68 .. 6F */
                                  41, 42, 43, 44, 45, 46, 47, 48, /* 70 .. 77 */
                                  49, 50, 51, -1, -1, -1, -1, -1 }; /* 78 .. 7F */


/******************************************************************************
 *
 *  Function Name : Util_Base64DecodeFecm
 *  Description   : Decode an array of BYTEs which contain base64 data and return the original
 *                  data as a BYTE[] array.
 *
 *  Parameters    : input        Source BYTE array.
 *                : length       Number of BYTEs in the source data to process.
 *                : output       A new BYTE array containing the original un-encoded data or 'null'.
 *                               if the output buffer couldn't be created.
 *                : decoded_size Number of valid bytes present in the output ouffer.
 *
 *  Changes       :
 *  Returns       : A new BYTE array containing the original un-encoded data or 'null'
 *                  if the output buffer couldn't be created.
 *
 *
 *****************************************************************************/
static void Util_Base64DecodeFecm(UBYTE * input, int length, BYTE * output, int * decoded_size)
{
    int i = 0;                            /* Input BYTE loop counter */
    int  ptr = 0;                          /* Output BYTE array index pointer */
    BYTE op = 0;                       /* buffer for output BYTE being formed */
    int  opb = 0;                          /* Number of bits valid in the output BYTE buffer */
    int outputSize = (length * 3 ) / 4;/* The size of the output data */
    int extraDecodeBytesLength = 0;
    BYTE index;
    BYTE decodeVal;
    BYTE *rc;

    if ( ( ( outputSize * 4 ) / 3 ) < length )  /* Make space for remaining BYTE not fully encoded */
    {
        outputSize+=1;
    }

    UTIL_DBG_PPD(("Util_Base64DecodeFecm(): length = %d, outputSize = %d", length, outputSize));
    rc = (BYTE *) malloc(outputSize);

    if ( (output != NULL) && (rc != NULL) )
    {
        for ( i = 0; i < length; i++ )
        {
            index = (BYTE) input[i];
            if ( ( index >= 40 ) && ( index < 128 ) )
            {
                decodeVal = decodeTable[ index - 40 ];
                UTIL_DBG_PPD(("Util_Base64DecodeFecm(): index = %d, decodeVal = %d", index, decodeVal));
                if ( decodeVal >= 0 )     /* An invalid bytes are ignored */
                {
                    switch( opb )
                    {
                        case 0:      /* No bits valid in output buffer, keep all 6 */
                        op = (BYTE)(decodeVal << 2);
                        opb = 6;
                        break;

                        case 2:      /* 2 bits valid in output buffer, use all 6 new bits to form output byte */
                        rc[ ptr++ ] = (BYTE)(op | decodeVal);
                        op = 0;
                        opb = 0;
                        break;

                        case 4:      /* 4 bits valid in output buffer, use 4 MSB's of input to generate output byte, keep last 2 bits */
                        rc[ ptr++ ] = (BYTE)(op | (decodeVal>>2) );
                        op = (BYTE)( (decodeVal & 0x03) << 6 );
                        opb = 2;
                        break;

                        case 6:      /* 6 bits valid in output buffer, use 2 MSB's of input to generate output byte, keep remaining 4 bits */
                        rc[ ptr++ ] = (BYTE)(op | (decodeVal>>4) );
                        op = (BYTE)( (decodeVal & 0x0F) << 4 );
                        opb = 4;
                        break;

                        default:
                        break;
                    }
                }
/********base64***decode*****starts********/
                else
                {
                    extraDecodeBytesLength++;
                    UTIL_DBG_PPD(("Util_Base64DecodeFecm(): extraDecodeBytesLength = %d", extraDecodeBytesLength));
                }

/********base64***decode******ends********/
            }
        }

        /* Finish any remaining partial byte by appending 0's from LSB */

        switch( opb )
        {
            case 0:          /* No outstanding bits of data */
                break;
            case 2:          /* Need 6 Zero-bits to finish */
                rc[ ptr++ ] = (BYTE)( op << 6 );
                break;
            case 4:
                rc[ ptr++ ] = (BYTE)( op << 4 );
                break;
            case 6:
                rc[ ptr++ ] = (BYTE)( op << 2 );
                break;
            default:
                break;
        }

/********base64***decode*****starts********/
        if(extraDecodeBytesLength!=0)
        {
            *decoded_size = outputSize-extraDecodeBytesLength;
            UTIL_DBG_PPD(("Util_Base64DecodeFecm(): outputSize-extraDecodeBytesLength = %d", (outputSize-extraDecodeBytesLength)));
            UTIL_DBG_PPD(("Util_Base64DecodeFecm(): decoded_size = %d", *decoded_size));
        }
        else
        {
            *decoded_size = outputSize;
            UTIL_DBG_PPD(("Util_Base64DecodeFecm(): outputSize = %d, decoded_size = %d", outputSize, *decoded_size));
        }

        memcpy(output, rc, *decoded_size);
/********base64***decode******ends********/

        free(rc);
        rc = NULL;
    }
}

/******************************************************************************
 *
 *  Function Name : Util_OfferPayloadRmd
 *  Description   : Called from RMD when offer payload is retrieved from CMDC
 *
 *  Parameters    : fecm_payload - fecm payload form RMD
 *                : payload_size - size of fecm payload
 *                : rmd_req_id- rmd request id correcsponding to this fecm payload
 *
 *  Changes       :
 *  Returns       :
 *
 *
 *****************************************************************************/
void Util_OfferPayloadRmd(UBYTE *fecm_payload, int payload_size, ULONG rmd_req_id)
{
    MEMORY_TAG memory_tag_fecm = NULL;
    UBYTE *fecm_ptr = NULL;

    RMD_RESPONSE_FECM fecm_response = {0, };
    UBYTE indx = 0;

    UTIL_DBG_PPD(("Entered Util_OfferPayloadRmd(): rmd_req_id = %lu, payload_size = %d", rmd_req_id, payload_size));

    if(NULL != fecm_payload)
    {
        for(; indx < MAX_FECM_REQUESTS; indx++)
        {
            if(rmd_req_id == g_fecm_req_params[indx].rmd_req_id)
            {
                memset(&fecm_response, 0, sizeof(fecm_response));

                /* Copy the fecm payload to CMI memory and notify casm */
                fecm_response.req_id =  g_fecm_req_params[indx].casm_req_id;
                if(OK == CMIMemoryRequest(&memory_tag_fecm, NO_DISCARD, MAX_FECM_DATA_LEN))
                {
                    if(OK == CMIMemoryLock(memory_tag_fecm, (void**)&fecm_ptr))
                    {
                        int decoded_fecm_size = 0;
                        BYTE decoded_fecm[MAX_FECM_DATA_LEN] = {0, };

                        /* Decode Base64 encoded FECM */
                        Util_Base64DecodeFecm(fecm_payload, payload_size, (BYTE *)&decoded_fecm, &decoded_fecm_size);
                        UTIL_DBG_PPD(("Util_OfferPayloadRmd(): decoded_fecm_size = %d", decoded_fecm_size));

                        memset(fecm_ptr, 0, MAX_FECM_DATA_LEN);
                        (void)memcpy(fecm_ptr, decoded_fecm, decoded_fecm_size);
                        fecm_response.fecm_payload_tag = memory_tag_fecm;

                        //CMIMemoryUnlock(memory_tag_fecm);//TODO:check whether this is needed ????

                        CaOfferPayloadRmd((void*)&fecm_response, sizeof(RMD_RESPONSE_FECM));

                        /* Reset the global variables */
                        UTIL_DBG_PPD(("Util_OfferPayloadRmd(): Offer payload is sent to casm for g_fecm_req_params[indx].casm_req_id = %lu,  g_fecm_req_params[indx].rmd_req_id = %lu, memory_tag_fecm = %p. Resetting g_fecm_req_params[indx].fecm_request_inprogress to FALSE", g_fecm_req_params[indx].casm_req_id, g_fecm_req_params[indx].rmd_req_id, memory_tag_fecm));

                        /* g_fecm_req_params[indx].in_use and other global variables(casm req_id, rmd_req_id etc) will be reset only when Disable Fecm request is called by casm */
                        g_fecm_req_params[indx].fecm_request_inprogress = FALSE;
                        break;
                    }
                    else
                    {
                        UTIL_ERROR_DBG_PPD(("Util_OfferPayloadRmd(): CMIMemoryLock failed. Cannot send fecm data to casm"));
                        CMIMemoryRelease(&memory_tag_fecm);
                    }
                }
                else
                {
                    UTIL_ERROR_DBG_PPD(("Util_OfferPayloadRmd(): CMIMemoryRequest failed. Cannot send fecm data to casm"));
                }
            }
        }
        if(indx >= MAX_FECM_REQUESTS)
        {
             UTIL_DBG_PPD(("Util_OfferPayloadRmd(): rmd_req_id is not matching with g_fecm_req_params[indx].rmd_req_id-s. Not sending fecm data to casm"));
        }
    }
}
#endif //IP_CMDC_LINEAR_OFFERS

/******************************************************************************
 *
 *  Function Name : ActionProcessSetHostByName
 *
 *  Description   : This function is responsible for setting host name to ip
 *                  aaddress mapping in the cache
 *
 *  Parameters    : payload :- [in]fqdn<-->ip address mapping
 *
 *  Changes       :
 *  Returns       : STATUS :- OK on success and NOT_OK on failure
 *
 ******************************************************************************/
STATUS ActionProcessSetHostByName(UTIL_PL_DNS_SET_HOST_NAME* payload)
{
    ASYNC_DNS_STATUS set_host_status = UTIL_DNS_NOT_OK;
    STATUS ret_status = NOT_OK;

    set_host_status = UtilSetHostByName(payload->name,payload->ip_addr);

    ret_status = ConvertUtilDNSStatus(set_host_status);

    return ret_status;
}
 /******************************************************************************
 *
 *  Function Name : gethostbynameAsync
 *
 *  Description   : This function is responsible for posting asynchronously
 *                        the DNS Request to resolve messages
 *
 *  Parameters    : async_dns_query :- contains clients callback function and handle to
 *                               be returned to client
 *                  name :- domain name to be resolved
 *
 *  Changes       :
 *  Returns       : SHORT :- 0 on success and -1 on failure
 *
 ******************************************************************************/
SHORT gethostbynameAsync(BYTE* name,ASYNC_DNS_QUERY* async_dns_query)
{
    UTIL_PL_DNS_RESOLVE_REQUEST send_payload;
    SHORT ret_status = -1; /*default of -1 for failure*/
    STATUS post_status = NOT_OK;
    BYTE* req_fqdn = NULL;

    UTIL_ADNS_DBG((CORE_SEVERITY_ENTRY,
                   INS_FILE_LINE,
                   "gethostbynameAsync",
                   "Entry. fqdn = %s",name));

    /*parameter checking*/
    if( (async_dns_query != NULL) && (name != NULL) )
    {
        /*do memory allocation for fqdn. */
        if(OK == CMIMemoryRequest(&send_payload.fqdn,
                                  NO_DISCARD,
                                  strlen((const char*)name)+1))
        {

            if(OK == CMIMemoryLock(send_payload.fqdn,(void**)&req_fqdn))
            {
                memset(req_fqdn,0x0,strlen((const char*)name)+1);
                strcpy( (char*)req_fqdn,(const char*)name );

                CMIMemoryUnlock(send_payload.fqdn);

                send_payload.dns_response_cb = async_dns_query->dns_resp_callback;

                g_dns_cb_handle++;
                if( INVALID_DNS_HANDLE == g_dns_cb_handle)
                {
                    g_dns_cb_handle = 0;
                }

                async_dns_query->dns_handle = send_payload.dns_cb_handle = g_dns_cb_handle;

                post_status = OSQEasyPost(&send_payload,
                                          sizeof(send_payload),
                                          UTIL_EV_QUEUE,
                                          OSGetTaskID(),
                                          UTIL_TASK,
                                          UTIL_EV_RESOLVE_DNS_REQUEST);


                if( OK == post_status  )
                {
                    ret_status = 0;
                }
                else
                {
                    /*since message was not posted, free memory here itself else
                                       it might lead to a memory leak*/
                    if(send_payload.fqdn != NULL)
                    {
                        UtilDNSDeleteFQDN(send_payload.fqdn);
                        send_payload.fqdn = NULL;
                    }

                    UTIL_ADNS_DBG((CORE_SEVERITY_CRITICAL,
                                   INS_FILE_LINE,
                                   "gethostbynameAsync",
                                   "Error in posting DNS Request"));
                }

            }
            else
            {
                    CMIMemoryRelease(&(send_payload.fqdn));
            }


        }
        else
        {
            UTIL_ADNS_DBG((CORE_SEVERITY_CRITICAL,
                           INS_FILE_LINE,
                           "gethostbynameAsync",
                           "Error in allocating memory for name"));

        }
    }

    UTIL_ADNS_DBG((CORE_SEVERITY_EXIT,
                   INS_FILE_LINE,
                   "gethostbynameAsync",
                   "Exit. ret_status = %d",ret_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : HttpGetHostByNameAsync
 *
 *  Description   : This function is responsible for posting asynchronously
 *                        the DNS Request to resolve messages
 *
 *  Parameters    : async_dns_query :- contains clients callback function and pointer to handle
 *                       to be returned to client
 *                  name :- domain name to be resolved
 *
 *  Changes       :
 *  Returns       : SHORT :- 0 on success and -1 on failure
 *
 ******************************************************************************/
SHORT HttpGetHostByNameAsync(BYTE* name,HTTP_ASYNC_DNS_QUERY* http_async_dns_query)
{
    UTIL_PL_DNS_RESOLVE_REQUEST send_payload;
    SHORT ret_status = -1; /*default of -1 for failure*/
    STATUS post_status = NOT_OK;
    BYTE* req_fqdn = NULL;

    UTIL_ADNS_DBG((CORE_SEVERITY_ENTRY,
                   INS_FILE_LINE,
                   "HttpGetHostByNameAsync",
                   "Entry. fqdn = %s",name));

    /*parameter checking*/
    if( (http_async_dns_query != NULL) && (name != NULL) )
    {
        /*do memory allocation for fqdn. */
        if(OK == CMIMemoryRequest(&send_payload.fqdn,
                                  NO_DISCARD,
                                  strlen((const char*)name)+1))
        {

            if(OK == CMIMemoryLock(send_payload.fqdn,(void**)&req_fqdn))
            {
                memset(req_fqdn,0x0,strlen((const char*)name)+1);
                strcpy( (char*)req_fqdn,(const char*)name );

                CMIMemoryUnlock(send_payload.fqdn);

                send_payload.dns_response_cb = http_async_dns_query->dns_resp_callback;

                g_dns_cb_handle++;
                if( INVALID_DNS_HANDLE == g_dns_cb_handle)
                {
                    g_dns_cb_handle = 0;
                }

                *(http_async_dns_query->dns_handle) = send_payload.dns_cb_handle = g_dns_cb_handle;

                post_status = OSQEasyPost(&send_payload,
                                          sizeof(send_payload),
                                          UTIL_EV_QUEUE,
                                          OSGetTaskID(),
                                          UTIL_TASK,
                                          UTIL_EV_RESOLVE_DNS_REQUEST);


                if( OK == post_status  )
                {
                    ret_status = 0;
                }
                else
                {
                    /*since message was not posted, free memory here itself else
                                       it might lead to a memory leak*/
                    if(send_payload.fqdn != NULL)
                    {
                        UtilDNSDeleteFQDN(send_payload.fqdn);
                        send_payload.fqdn = NULL;
                    }

                    UTIL_ADNS_DBG((CORE_SEVERITY_CRITICAL,
                                   INS_FILE_LINE,
                                   "HttpGetHostByNameAsync",
                                   "Error in posting DNS Request"));
                }

            }
            else
            {
                    CMIMemoryRelease(&(send_payload.fqdn));
            }


        }
        else
        {
            UTIL_ADNS_DBG((CORE_SEVERITY_CRITICAL,
                           INS_FILE_LINE,
                           "HttpGetHostByNameAsync",
                           "Error in allocating memory for name"));

        }
    }

    UTIL_ADNS_DBG((CORE_SEVERITY_EXIT,
                   INS_FILE_LINE,
                   "HttpGetHostByNameAsync",
                   "Exit. ret_status = %d",ret_status));

    return ret_status;
}



/******************************************************************************
 *
 *  Function Name : UtilDNSAddToCache
 *
 *  Description   : This function is responsible for adding entries to DNS cache
 *
 *  Parameters    : fqdn :- [in]domain name to be added to cache
 *                  host :- [in]host entry containing ip address to be added
                    bDottedDecimal :- [in]TRUE if fqdn is in dotted decimal
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS UtilDNSAddToCache(BYTE* fqdn , HOSTENT* p_host, BOOLEAN bDottedDecimal)
{
    UTIL_PL_DNS_ADD_TO_CACHE send_payload;
    STATUS post_staus = NOT_OK;
    ADD_TO_CACHE_RESP ret_pl;
    ULONG ret_ev = 0;
    STATUS ret_Status = NOT_OK;

    send_payload.fqdn = fqdn;
    send_payload.p_host = p_host;
    send_payload.bDottedDecimal = bDottedDecimal;

    /*ULive01255920-CLONE of 1138297: [PTM][STR] STB hang with Video Freeze seen for "Tune
	to ABR service  Rw 2X - play, Rw 4X - play, Rw  ...*/
    post_staus = OSQEasyPostSyncTimeout(&send_payload,
                                        sizeof(send_payload),
                                        UTIL_EV_QUEUE,
                                        OSGetTaskID(),
                                        UTIL_TASK,
                                        UTIL_EV_ADD_TO_DNS_CACHE,
                                        &ret_ev,
                                        &ret_pl,
                                        sizeof(ret_pl),
                                        OS_NO_TIMEOUT);

    if((OK == post_staus) && (OK == ret_pl.response_status))
    {
        ret_Status = OK;
    }

    UTIL_ADNS_DBG((CORE_SEVERITY_LOW_REPORT,
                   INS_FILE_LINE,
                   "UtilDNSAddToCache",
                   "post_status = %d response_status = %d ",post_staus,ret_pl.response_status));

    return ret_Status;
}


/******************************************************************************
 *
 *  Function Name : UtilDnsDeleteFromCache
 *
 *  Description   : Deletes dns entry from cache
 *
 *  Parameters    : fqdn :- [in]domain name to be deleted to cache
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void UtilDnsDeleteFromCache(UBYTE* fqdn)
{
    UTIL_PL_DEL_FROM_CACHE pl_load;
    DELETE_TO_CACHE_RESP ret_pl;
    ULONG ret_ev;

    pl_load.fqdn = fqdn;

    (void)OSQEasyPostSyncTimeout(&pl_load,
                                 sizeof(pl_load),
                                 UTIL_EV_QUEUE,
                                 OSGetTaskID(),
                                 UTIL_TASK,
                                 UTIL_EV_DELETE_FROM_CACHE,
                                 &ret_ev,
                                 &ret_pl,
                                 sizeof(ret_pl),
                                 0);

}


/******************************************************************************
 *
 *  Function Name : UtilDNSUpdateToCache
 *
 *  Description   : This function is responsible for adding entries to DNS cache
 *
 *  Parameters    : fqdn :- [in]domain name to be added to cache
 *                  host :- [in]host entry containing ip address to be added
                    bDottedDecimal :- [in]TRUE if fqdn is in dotted decimal
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS UtilDNSUpdateToCache(BYTE* fqdn , HOSTENT* p_host, BOOLEAN bDottedDecimal)
{
    UTIL_PL_DNS_ADD_TO_CACHE send_payload;
    STATUS post_staus = NOT_OK;
    ADD_TO_CACHE_RESP ret_pl;
    ULONG ret_ev = 0;
    STATUS ret_status = NOT_OK;

    send_payload.fqdn = fqdn;
    send_payload.p_host = p_host;
    send_payload.bDottedDecimal = bDottedDecimal;

    post_staus = OSQEasyPostSync(&send_payload,
                                 sizeof(send_payload),
                                 UTIL_EV_QUEUE,
                                 OSGetTaskID(),
                                 UTIL_TASK,
                                 UTIL_EV_UPDATE_TO_DNS_CACHE,
                                 &ret_ev,
                                 &ret_pl,
                                 sizeof(ret_pl));

    if((OK == post_staus) && (OK == ret_pl.response_status))
    {
        ret_status = OK;
    }

    UTIL_ADNS_DBG((CORE_SEVERITY_LOW_REPORT,
                   INS_FILE_LINE,
                   "UtilDNSUpdateToCache",
                   "post_status = %d response_status = %d ",post_staus,ret_pl.response_status));

    return ret_status;
}

/******************************************************************************
 *
 *  Function Name : UtilDNSFindInCache
 *
 *  Description   : This func  is responsible for finding entries in DNS cache
 *
 *  Parameters    : fqdn :- [in]domain name to be found in cache
 *                  host :- [out]host entry containing ip address
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS UtilDNSFindInCache(BYTE* fqdn , HOSTENT** p_host)
{
    UTIL_PL_DNS_FIND_IN_CACHE send_payload;
    STATUS post_status = NOT_OK;
    FIND_IN_CACHE_RESP ret_pl;
    ULONG ret_ev = 0;
    STATUS ret_status = NOT_OK;

    send_payload.fqdn = fqdn;
    send_payload.p_host = p_host;
    ret_pl.response_status = NOT_OK;

    post_status = OSQEasyPostSync(&send_payload,
                                  sizeof(send_payload),
                                  UTIL_EV_QUEUE,
                                  OSGetTaskID(),
                                  UTIL_TASK,
                                  UTIL_EV_FIND_IN_DNS_CACHE,
                                  &ret_ev,
                                  &ret_pl,
                                  sizeof(ret_pl));

    if((OK == post_status) && (OK == ret_pl.response_status))
    {
        ret_status = OK;
    }

    UTIL_ADNS_DBG((CORE_SEVERITY_CRITICAL,
                   INS_FILE_LINE,
                   "UtilDNSFindInCache",
                   "post_status = %d response_status = %d ",post_status,ret_pl.response_status));

    return ret_status;
}
/******************************************************************************
 *
 *  Function Name : UtilDNSSetHostByName
 *
 *  Description   : This function is responsible for setting host ip by name
 *
 *  Parameters    : name :- [in]domain name to be added to cache
 *                  ip_addr :- [in]ip addr of the ccorresponding domain name
 *
 *  Changes       :
 *  Returns       : STATUS : - OK on success and NOT_OK on failure
 *
 ******************************************************************************/
STATUS UtilDNSSetHostByName(BYTE* name , ULONG ip_addr)
{
    UTIL_PL_DNS_SET_HOST_NAME send_payload;
    STATUS ret_status = NOT_OK;
    SET_HOST_BY_NAME_RESP ret_pl;
    ULONG ret_ev = 0;

    send_payload.name = name;
    send_payload.ip_addr = ip_addr;

    if( (OK == OSQEasyPostSync(&send_payload,
                          sizeof(send_payload),
                          UTIL_EV_QUEUE,
                          OSGetTaskID(),
                          UTIL_TASK,
                          UTIL_EV_SET_HOST_BY_NAME,
                          &ret_ev,
                          &ret_pl,
                          sizeof(ret_pl)))
         &&
         (OK == ret_pl.response_status))
    {
        ret_status = OK;
    }
    else
    {
        UTIL_ADNS_DBG((CORE_SEVERITY_CRITICAL,
                       INS_FILE_LINE,
                       "UtilDNSSetHostByName",
                       "error while posting"));
    }

    return ret_status;

}
/******************************************************************************
 *
 *  Function Name : RequestDNSPollTimer
 *  Description   : Sets the poll timer running if not running already.
 *  Context       : Called in the context of the HTTP Task.
 *  Input Params  : none
 *  Output Params : none
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void RequestDNSPollTimer(ULONG ticks)
{
    LONG i = 0 ;
    ULONG timerId = 0;
    STATUS response_status = NOT_OK;

    if(FALSE == util_dns_poll_timer)
    {
        /*If there are any pending requests. please poll*/
        for(i =0 ; i < MAX_DNS_SESSIONS ; i++)
        {
            if( TRUE ==  dns_sessions[i].is_valid)
            {
                response_status = TimerSetTimerEx(&timerId,
                                                ticks,
                                                UTIL_EV_QUEUE,
                                                UTIL_TASK,
                                                UTIL_TASK,
                                                UTIL_EV_POLL_ON_DNS_SOCKETS);
                if(OK == response_status)
                {
                    util_dns_poll_timer = TRUE;
                }
                else
                {
                     UTIL_ADNS_DBG((CORE_SEVERITY_CRITICAL,
                                   INS_FILE_LINE,
                                   "RequestDNSPollTimer",
                                   "Error in posting request"));
                }
                break;
            }
        }
    }

    if(i >= MAX_DNS_SESSIONS)
    {
        UTIL_ADNS_DBG((CORE_SEVERITY_LOW_REPORT,
                       INS_FILE_LINE,
                       "RequestDNSPollTimer",
                       "No more pending DNS resolutions"));
    }
}
/******************************************************************************
 *
 *  Function Name : UtilDNSDeleteFQDN
 *
 *  Description   : This function is responsible for freeing the memory given
 *                  by caller of gethostbynameEx.Just a helper function.
 *
 *  Parameters    : fqdn_tag, memory to be freed
 *
 *  Changes       :
 *  Returns       : None void function
 *
 ******************************************************************************/

static void UtilDNSDeleteFQDN(MEMORY_TAG fqdn_tag)
{
    if(fqdn_tag != NULL)
    {
        CMIMemoryUnlock(fqdn_tag);
        CMIMemoryRelease(&(fqdn_tag));
        fqdn_tag = NULL;
    }
}
/******************************************************************************
 *
 *  Function Name : UtilDNSDeleteHost
 *
 *  Description   : This function is responsible for freeing the memory allocated for HOSTENT
 *
 *  Parameters    : host_tag:- memory to be freed
 *
 *  Changes       :
 *  Returns       : None void function
 *
 ******************************************************************************/

static void UtilDNSDeleteHost(MEMORY_TAG host_tag)
{
    if(host_tag != NULL)
    {
        CMIMemoryUnlock(host_tag);
        CMIMemoryRelease(&(host_tag));
        host_tag = NULL;
    }
}
#endif /*IP_STACK_USED*/


