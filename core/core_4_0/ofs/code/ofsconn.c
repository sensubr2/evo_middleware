/*****************************************************************************
*  Copyright (c) 2000  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OfsConn.c
*  Author              :    K.Cheung
*  Originated          :
*
*  Description         :    OFS Connection functions
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*  $Revision:   1.21  $$Author:   blands  $$Date:   Sep 15 2004 10:53:16  $
*
******************************************************************************/

#ifdef HTTPC_USED
/*lint -e652 -e612*/

/*ANSI includes */
#include <string.h>

/*General includes */
#include "type.h"
#include "ucos.h"

/*HDI Includes */

/*API includes */
#include "apitype.h"
#include "apievent.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "socket.h"   /* For NSS_SetSecurityMode() */
#include "apirtc.h"
#include "apixdbg.h"

/*Intermodule includes */
#include "coretask.h"
#include "ipevent.h"
#ifdef ENABLE_MULTIPLE_USB_DONGLES_SUPPORT
#include "usbdonglecnfg.h"
#endif

#ifdef HTTPC_USED
#include "ip_util.h" /* HTTPC/IP utility function prototypes and definitions */
#endif
#include "ofs.h"
#include "ofsevent.h"
#include "file.h"
#include "rtc.h"
#include "httpcevt.h"
#include "dsmevent.h"
#include "httpc.h"
#include "nss.h"
#include "coredbg.h"

/*Intramodule includes */
#include "ofs_int.h"
#include "ofserr.h"

#define BIT(n)  (1UL << n)    /* where 0 <= n <= 31 */

typedef struct
{
    OFSFNCLBK   SendClientEvent;
    BOOLEAN     enable_sgw_processing;
#ifndef ENABLE_IP_MPF_SUPPORT
    IP_IF_TYPE  preferred_interface;        /* Added to support Hybrid return path */
#endif /* ENABLE_IP_MPF_SUPPORT */
    ULONG       configured_if_mask;     /* Bit mask to represent the configured return paths */

} SESSION;

typedef struct
{
    IP_NETWK_IFACE *network_config;
    MEMORY_TAG proxy_tag;
    MEMORY_TAG user_agent_tag;
    BOOLEAN connected;
} OFS_APPL_CONFIG;

static SESSION api_session = { NULL };
SESSION ofs_sessions[MAX_NUM_CONCURRENT_OFS_SESSIONS];

static OFS_APPL_CONFIG appl_config = {NULL, NULL, NULL, FALSE};

#ifndef ENABLE_IP_MPF_SUPPORT
/* added to enable CQ9452 - Simple dial up API's */
static STATUS GetOfsApplicationPPPDetails(UBYTE* user_name, UBYTE* password);
static STATUS SetOfsApplicationPPPDetails(UBYTE* user_name, UBYTE* password);
static STATUS GetOfsApplicationPhoneNumDetails(UBYTE* phone_number);
static STATUS SetOfsApplicationPhoneNumDetails(UBYTE* phone_number);
static void AppConfigUserAgent(MEMORY_TAG user_agent_tag);
static STATUS MakeConnection(OFSFNCLBK client_id);
static void ResetApplicationConfig(void);

static IP_NETWK_IFACE network_config;

/* OFS return path interface control information */
typedef struct
{
    OS_EVENT    *session_sem;       /* Mutex to allow mutiple tasks to access the return path related info */
    ULONG       connected_if_mask;  /* Bit mask to represent the connectivity status of return paths */
    IP_IF_TYPE  running_interface;
    BOOLEAN     current_interface;
    UBYTE       running_connections;

}OFS_IP_IF_CONTROL;

OFS_IP_IF_CONTROL   ofs_ip_if_control;
#endif /* ENABLE_IP_MPF_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : OfsConnInit
 *  Description   : Initialises the ofs_conn.
 *
 *  Parameters    :
 *
 *  Changes       :
 ******************************************************************************/
void OfsConnInit(void)
{
#ifndef ENABLE_IP_MPF_SUPPORT
    ofs_ip_if_control.connected_if_mask     = 0xFFEF; /* On boot up Expect ethernet all the interfaces are considered as connected always*/
    ofs_ip_if_control.running_connections   = 0;
    ofs_ip_if_control.session_sem           = OSSemCreate(1);
    ofs_ip_if_control.running_interface     = IP_IF_INVALID;
#else
    /* Initialize global variables required for IP Multi Process Env. */
#endif /* ENABLE_IP_MPF_SUPPORT */
}


/*******************************************************************************
 *
 *  Function Name : OfsSessionsInit
 *  Description   : Initialises the ofs_session.
 *
 *  Parameters    :
 *
 *  Changes       :
 ******************************************************************************/
void OfsSessionsInit(void)
{
    UBYTE i = 0;

    for(i = 0; i < MAX_NUM_CONCURRENT_OFS_SESSIONS; i++)
    {
        ofs_sessions[i].SendClientEvent         = NULL;
        ofs_sessions[i].enable_sgw_processing   = TRUE;
#ifndef ENABLE_IP_MPF_SUPPORT
        ofs_sessions[i].preferred_interface     = IP_IF_INVALID;
#endif /* ENABLE_IP_MPF_SUPPORT */
    }
}

/*******************************************************************************
 *
 *  Function Name : GetFreeOfsSession
 *  Description   : Gets a free ofs session or existing session for this client.
 *
 *  Parameters    : OFSFNCLBK client_id
 *                  SESSION **ofs_session
 *
 *  Changes       :
 ******************************************************************************/
static STATUS GetFreeOfsSession(OFSFNCLBK client_id, SESSION **ofs_session)
{
    STATUS status = NOT_OK;
    UBYTE i = 0;

    if(client_id != NULL)
    {
        for(i = 0; i < MAX_NUM_CONCURRENT_OFS_SESSIONS; i++)
        {
            if(ofs_sessions[i].SendClientEvent == client_id)
            {
                *ofs_session = &ofs_sessions[i];
                status = OK;
                break;
            }
        }

        if (MAX_NUM_CONCURRENT_OFS_SESSIONS == i)
        {
            for(i = 0; i < MAX_NUM_CONCURRENT_OFS_SESSIONS; i++)
            {
                if(ofs_sessions[i].SendClientEvent == NULL)
                {
                   *ofs_session = &ofs_sessions[i];
                   status = OK;
                   break;
                }
                else if(i == (MAX_NUM_CONCURRENT_OFS_SESSIONS - 1))
                {
                    status = ERR_OFS_MAX_SESSIONS_EXCEEDED;
                }
            }
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                     "GetFreeOfsSession",
                     "ERROR - client id is NULL"));
    }

    if(OK == status)
    {
        OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "GetFreeOfsSession",
                     "SUCCESS - session created "));
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                     "GetFreeOfsSession",
                     "ERROR - status = %d ", status));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : FreeOfsSession
 *  Description   : Frees ofs session entry.
 *
 *  Parameters    : OFSFNCLBK client_id
 *
 *  Changes       :
 ******************************************************************************/
static void FreeOfsSession(OFSFNCLBK client_id)
{
    UBYTE i = 0;

    for(i = 0; i < MAX_NUM_CONCURRENT_OFS_SESSIONS; i++)
    {
        if(ofs_sessions[i].SendClientEvent == client_id)
        {
           ofs_sessions[i].SendClientEvent       = NULL;
#ifndef ENABLE_IP_MPF_SUPPORT
            ofs_sessions[i].preferred_interface  = IP_IF_INVALID;
            ofs_sessions[i].configured_if_mask   = 0;
#endif /* ENABLE_IP_MPF_SUPPORT */
           break;
        }
    }

    if(i >= MAX_NUM_CONCURRENT_OFS_SESSIONS)
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "FreeOfsSession",
                 "ERROR - OFS Session does not exists "));
    }
}


/*******************************************************************************
 *
 *  Function Name : OfsIsValidClient
 *  Description   : Checks the validity of the client i.e if it already exists.
 *  Parameters    : OFSFNCLBK OFSSendClientEvent
 *                  UBYTE *index
 *  Returns       : status
 *
 ******************************************************************************/
STATUS OfsIsValidClient(OFSFNCLBK OFSSendClientEvent, UBYTE *indx)
{
    UBYTE i = 0;
    STATUS status = ERR_OFS_INVALID_CLIENT_ID;

    indx = indx; /*To remove Lint warning 715*/
    if ((OFSSendClientEvent != NULL) && (indx != NULL))
    {
        for(i = 0; i < MAX_NUM_CONCURRENT_OFS_SESSIONS; i++)
        {
            if(ofs_sessions[i].SendClientEvent == OFSSendClientEvent)
            {
               status = OK;
               *indx = i;
               break;
            }
        }

        if(ERR_OFS_INVALID_CLIENT_ID == status)
        {
            OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "OfsIsValidClient",
                     "ERROR - OFS Session does not exists "));
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsSetClientSpecificProp
 *  Description   : Sets the client specific property
 *  Paramters     : OFS_CLIENT_PROPERTY *client_property
 *                  OFSFNCLBK SendClientEv
 *  Returns       : status
 *
 ******************************************************************************/
STATUS OfsSetClientSpecificProp(OFS_CLIENT_PROPERTY *client_property, OFSFNCLBK SendClientEv)
{
    STATUS status = ERR_OFS_INVALID_CLIENT_ID;
    UBYTE indx = 0;

    status = OfsIsValidClient(SendClientEv, &indx);

    if(OK == status)
    {
        switch(client_property->type)
        {
            case OFS_CLIENT_PROPERTY_TYPE_SGW:
                ofs_sessions[indx].enable_sgw_processing = client_property->property.sgw.do_sgw_processing;
                break;

            default:
                status = NOT_OK;
                break;
        }
    }

    if(OK != status)
    {
        OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "OfsSetClientSpecificProp",
                     "ERROR - occured while setting client prop "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OFSGetClientSpecificProp
 *  Description   : Gets the property as requested by the client
 *  Parameters    : OFS_CLIENT_PROPERTY_TYPE type
 *                  BOOLEAN *sgw_processing
 *                  OFSFNCLBK SendClientEv
 * Returns        : status
 ******************************************************************************/
STATUS OFSGetClientSpecificProp(OFS_CLIENT_PROPERTY_TYPE type, BOOLEAN *sgw_processing, OFSFNCLBK SendClientEv)
{
    STATUS status = ERR_OFS_INVALID_CLIENT_ID;
    UBYTE indx = 0;

    if (SendClientEv != NULL)
    {
        status = OfsIsValidClient(SendClientEv, &indx);
    }

    if(status == OK)
    {
        switch(type)
        {
            case OFS_CLIENT_PROPERTY_TYPE_SGW:
                if (sgw_processing != NULL)
                {
                    *sgw_processing = ofs_sessions[indx].enable_sgw_processing;
                    status = OK;
                }
                else
                {
                    status = ERROR;
                }
            break;

            default:
                status = NOT_OK;
            break;
        }
    }

    if(OK != status)
    {
         OFS_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "OFSGetClientSpecificProp",
                     "ERROR - occured while getting client prop "));
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OFSConfigReturnPath
 *  Description   : This function configures return path and seizes HTTP
 *                  resource for exclusive use of client identified by
 *                  OFSSendClientEvent.
 *
 *  Parameters    : if_config   pointer to configuration data (a union of
 *                              different types to cater for the different
 *                              interface types)
 *                  OFSSendClientEvent  callback function for returning events
 *                      and event payloads to client. OFSSendClientEvent
 *                      subsequently also used to identify client
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OFSConfigReturnPath(IP_NETWK_IFACE *if_config, OFSFNCLBK OFSSendClientEvent)
{
    STATUS status = ERR_OFS_UNSPECIFIED;

#ifndef ENABLE_IP_MPF_SUPPORT
    OFS_PL_CONFIG_RETURN_PATH payload;
    ULONG return_event;
    OFS_PL_SYNC_RETURN return_payload;

    payload.if_config = if_config;
    payload.OFSSendClientEvent = OFSSendClientEvent;
    /* payload.session_tag = *session_tag; */

    /* CQ774907:
     * Configured SYNC post function to work in blocking mode. So, the calling
     * clients (FLM/EPGE) will be blocked at this function, till the SYNC function
     * returns Success / Failure status. Earlier this function has max of 1 sec
     * time-out value. These changes are added to minimize the UN-SPECIFIED
     * error message display at the User Interface(EPG). */

    status = OSQEasyPostSyncTimeout(&payload,
                                    sizeof(payload),
                                    OFS_EV_QUEUE,
                                    OSGetTaskID(),
                                    OFS_TASK,
                                    OFS_EV_CONFIG_RETURN_PATH,
                                    &return_event,
                                    &return_payload,
                                    sizeof(return_payload),
                                    0);

    if(OK == status)
    {
        status = return_payload.status;
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OFSConfigReturnPath",
                 "Returning Un-Specified error...[Sync post status:%d - Internal error:%d]",
                 status, return_payload.status));

        /* Update UN-SPECIFIED error status to Clients */
        status = ERR_OFS_UNSPECIFIED;
    }
#else
    //TODO: Proper implementation using NCM APIs.
#endif /* ENABLE_IP_MPF_SUPPORT */

    return status;
}

/****************************************************************************
 *
 *  Function Name : OfsRegisterClient
 *  Description      : This allows a client to register itself with the OFS and Http.
 *
 *  Parameters      : OFSFNCLBK OFSSendClientEvent
 *  Changes          :
 *  Returns           : STATUS           OK if successful
 *
 ******************************************************************************/
/* Refer CR 898856 */
STATUS OfsRegisterClient (OFSFNCLBK OFSSendClientEvent)
{
    STATUS status                     = ERR_OFS_UNSPECIFIED;

    OFS_PL_CLIENT_ID pl_client_id     = {0};
    OFS_PL_SYNC_RETURN return_payload = {0};
    ULONG return_event                = 0;

    if(NULL != OFSSendClientEvent)
    {
        pl_client_id.OFSSendClientEvent = OFSSendClientEvent;

        /*
            CQ 2378457: PDL Asset information is going blank right
            after boot up.
        */
        if (OK == OSQEasyPostSyncTimeout (&pl_client_id,
                    sizeof(pl_client_id),
                    OFS_EV_QUEUE,
                    OSGetTaskID(),
                    OFS_TASK,
                    OFS_EV_REGISTER_CLIENT,
                    &return_event,
                    &return_payload,
                    sizeof(return_payload),
                    0))
        {
            status = return_payload.status;
        }
        else
        {
         OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "OfsRegisterClient",
                "post fail - status = %d ", status));
        }
    }

    OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "OfsRegisterClient",
                "status = %d ", status));

    return status;
}

/****************************************************************************
 *
 *  Function Name : OfsRegisterNetworkCallback
 *  Description      : This allows a client to register its callback with the OFS for network connectivity.
 *                         Both the availability and the unavailability of the network will be notified
 *                         to the client with this callback.
 *
 *  Parameters      : IP_IF_TYPE ifType, OFSFNCLBK OFSSendClientEvent
 *  Changes          :
 *  Returns           : STATUS
 *
 ******************************************************************************/
/* Refer CR 898856 */
STATUS OfsRegisterNetworkCallback (IP_IF_TYPE ifType, OFSFNCLBK OFSSendClientEvent)
{
    STATUS status                       = ERR_OFS_UNSPECIFIED;

#ifndef ENABLE_IP_MPF_SUPPORT
    OFS_PL_NETWK_CLIENT_ID pl_client_id = {0};
    OFS_PL_SYNC_RETURN return_payload   = {0};
    ULONG return_event                  = 0;

    if(NULL != OFSSendClientEvent)
    {
        pl_client_id.OFSSendClientEvent = OFSSendClientEvent;
        pl_client_id.if_type= ifType;

        if (OK == OSQEasyPostSync (&pl_client_id,
                    sizeof(pl_client_id),
                    OFS_EV_QUEUE,
                    OSGetTaskID(),
                    OFS_TASK,
                    OFS_EV_REGISTER_NETWORK_STATUS,
                    &return_event,
                    &return_payload,
                    sizeof(return_payload)))
        {
            status = return_payload.status;
        }
        else
        {
         OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "OfsRegisterNetworkCallback",
                "post fail - status = %d ", status));
        }
    }
#else
    //TODO: Need to support for IP Multi Process Env.
#endif /* ENABLE_IP_MPF_SUPPORT */

    OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                "OfsRegisterNetworkCallback",
                "status = %d ", status));

    return status;
}


/*******************************************************************************
 *  Function Name : OfsApiActionRegisterClient
 *  Description    : Handler for OFS_EV_REGISTER_CLIENT event posted by
 *                       APIOfsRegisterClient.
 *
 *  Parameters    : payload having the client callback, mailbox &
 *                       mailbox_count
 *
 *  Changes       : current_session
 *  Returns        : void but reponds via mailbox to APIOfsRegisterClient
 ******************************************************************************/
/* Refer CR 898856 */
void OfsApiActionRegisterClient(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_CLIENT_ID *pl              = payload;
    SESSION *ofs_session_entry        = NULL;
    OFS_PL_SYNC_RETURN return_payload = {ERR_OFS_UNSPECIFIED};

    /* Get an ofs session entry or an existing one for this client */
    return_payload.status = GetFreeOfsSession(pl->OFSSendClientEvent, &ofs_session_entry);

    if(OK == return_payload.status)
    {
        ofs_session_entry->SendClientEvent = pl->OFSSendClientEvent;

        /* Get an HTTP connection entry or an existing one for this client */
        return_payload.status = HTTRegisterClient((HTTPFNCLBK)ofs_session_entry->SendClientEvent);

        if(OK != return_payload.status)
        {
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                      "OfsApiActionRegisterClient",
                      "ERROR - HTTRegisterClient() returns status = %d ", return_payload.status));

            /* If fetching an http connection entry fails, free the ofs session as it is no more required */
            FreeOfsSession(ofs_session_entry->SendClientEvent);
        }
    }
    else
    {
        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                    " OfsApiActionRegisterClient",
                    " ERROR - GetFreeOfsSession() returns status = %d ", return_payload.status));
    }
    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
            0, OFS_EV_SYNC_RETURN, mailbox_count);

}


/*******************************************************************************
 *  Function Name : OfsGetCurrentNetworkStatus
 *  Description    : Fetches the current network status.
 *
 *  Parameters    : IP_IF_TYPE ifType
 *                       OFSFNCLBK OFSSendClientEvent
 *
 *  Changes       :
 *  Returns        : none
 ******************************************************************************/
/* Refer CR 898856 */
void OfsGetCurrentNetworkStatus (IP_IF_TYPE ifType, OFSFNCLBK OFSSendClientEvent)
{
#ifndef ENABLE_IP_MPF_SUPPORT
    if (NULL != OFSSendClientEvent)
    {
        OFS_PL_NETWK_CLIENT_ID pl = {0};

        pl.if_type = ifType;
        pl.OFSSendClientEvent = OFSSendClientEvent;

        if (OK != OSQEasyPost(&pl,
                    sizeof(OFS_PL_NETWK_CLIENT_ID),
                    OFS_EV_QUEUE,
                    OSGetTaskID(),
                    OFS_TASK,
                    OFS_EV_GET_NETWORK_STATUS))
        {
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                              "OfsGetCurrentNetworkStatus",
                              "OSQEasyPost error "));
        }
    }
#else
    //TODO: Need to support for IP Multi Process Env.
#endif /* ENABLE_IP_MPF_SUPPORT */
}


/*******************************************************************************
 *
 *  Function Name : OfsActionServerConfigStatus
 *  Description   : Send HTTP proxy server configuration status event to client
 *                  task
 *
 *  Input Params  : payload containing configuration status
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/

void OfsActionServerConfigStatus(OFS_PL_HTTP_SERVER_CONFIG_STATUS *payload)
{
    OFS_SEND_CLIENT_EVENT send_event;
    PL_OFS_SERVER_CONFIG_STATUS ofs_payload;

    send_event.send_event_type = FN_CALLBACK;
    send_event.send_event.client_callback_fn = (OFSFNCLBK)payload->client_id;

    ofs_payload.server_status = payload->server_status;

    OfsSendEventToClient(&send_event, EV_OFS_SERVER_CONFIG_STATUS,
        &ofs_payload, sizeof(PL_OFS_SERVER_CONFIG_STATUS));
}


/*******************************************************************************
 *
 *  Function Name : OFSConfigServer
 *  Description   : inform HTTP of its proxy server configuration
 *
 *  Parameters    : proxy_config  pointer to structure holding the proxy server
 *                                name (or dotted-decimal address) and port
 *                                number
 *                  client_id     callback function for sending client bound
 *                                data and status info - in this context used
 *                                purely for identification.
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OFSConfigServer(PROXY_SERVER *proxy_config, OFSFNCLBK client_id)
{
    STATUS status = ERR_OFS_INVALID_SESSION;

    if (client_id != NULL)
    {
        status = HTTConfigServer((HTTPFNCLBK)client_id, proxy_config);
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : AppConfigServer
 *  Description   : Send HTTP proxy server configuration to HTTP module
 *
 *  Input Params  : proxy_tag
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
static void AppConfigServer(MEMORY_TAG proxy_tag)
{
    PROXY_SERVER *p_proxy;

    if (proxy_tag)
    {
        if (CMIMemoryLock(proxy_tag, (void**)&p_proxy) == OK)
        {
            HTTConfigServer((HTTPFNCLBK)OfsApplCallbackFn, p_proxy);
            CMIMemoryUnlock(proxy_tag);
        }
    }
    else
    {
        /* setting proxy server to unused */
        HTTConfigServer((HTTPFNCLBK)OfsApplCallbackFn, NULL);
    }
}


/*******************************************************************************
 *
 *  Function Name : OfsApiActionConfigProxyServer
 *  Description   : Handler for OFS_API_EV_CONFIG_PROXY_SERVER event posted by
 *                  APIOfsConfigProxyServer.
 *
 *  Input Params  : proxy_tag
 *  Output Params : nil
 *  Changes       : appl_config, current_session
 *  Returns       : nil
 *
 ******************************************************************************/
void OfsApiActionConfigProxyServer(MEMORY_TAG *proxy_tag)
{
    if (appl_config.proxy_tag)
    {
        /* release memory from previous configuration - if any */
        CMIMemoryRelease(&appl_config.proxy_tag);
    }
    /* retain memory tag of proxy configuration */
    appl_config.proxy_tag = *proxy_tag;

    /* are we currently in an application client session */
    if (    (api_session.SendClientEvent == OfsApplCallbackFn)
        ||  (api_session.SendClientEvent == NULL)   )
    {
        api_session.SendClientEvent = OfsApplCallbackFn;
        /* then configure underlying HTTP module immediately */
        AppConfigServer(appl_config.proxy_tag);
    }
    /*
     * otherwise don't do it now but wait to configure
     * in ResetApplicationConfig()
     */
}


/*******************************************************************************
 *
 *  Function Name : OFSConfigUserAgent
 *  Description   : inform HTTP the name of the User Agent (Browser)
 *
 *  Parameters    : user_agent  string name of Browser
 *                  client_id     callback function for sending client bound
 *                                data and status info - in this context used
 *                                purely for identification.
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS OFSConfigUserAgent(const UBYTE *user_agent, OFSFNCLBK client_id)
{
    STATUS status = ERR_OFS_INVALID_SESSION;

    if (client_id != NULL)
    {
        status = HTTConfigUserAgent((HTTPFNCLBK)client_id, user_agent);
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : AppConfigUserAgent
 *  Description   : Send HTTP user agent configuration to HTTP module
 *
 *  Input Params  : user_agent_tag
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
static void AppConfigUserAgent(MEMORY_TAG user_agent_tag)
{
    UBYTE *p_user_agent;

    if (user_agent_tag)
    {
        if (CMIMemoryLock(user_agent_tag, (void**)&p_user_agent) == OK)
        {
            HTTConfigUserAgent((HTTPFNCLBK)OfsApplCallbackFn, p_user_agent);
            CMIMemoryUnlock(user_agent_tag);
        }
    }
    else
    {
        /*
         * forcibly set null user agent string to
         * overwrite setting that could be peristing
         * from previous session
         */
        HTTConfigUserAgent((HTTPFNCLBK)OfsApplCallbackFn, (UBYTE *)"\0");
    }
}


/*******************************************************************************
 *
 *  Function Name : OfsApiActionConfigUserAgent
 *  Description   : Handler for OFS_API_EV_CONFIG_USER_AGENT event posted by
 *                  APIOfsConfigUserAgent.
 *
 *  Input Params  : user_agent_tag
 *  Output Params : nil
 *  Changes       : appl_config, current_session
 *  Returns       : nil
 *
 ******************************************************************************/
void OfsApiActionConfigUserAgent(MEMORY_TAG *user_agent_tag)
{
    if (appl_config.user_agent_tag)
    {
        /* release memory from previous configuration - if any */
        CMIMemoryRelease(&appl_config.user_agent_tag);
    }

    appl_config.user_agent_tag = *user_agent_tag;;

    /* are we currently in an application client session */
    if (    (api_session.SendClientEvent == OfsApplCallbackFn)
        ||  (api_session.SendClientEvent == NULL)   )
    {
        api_session.SendClientEvent = OfsApplCallbackFn;
        /* then configure underlying HTTP module immediately */
        AppConfigUserAgent(appl_config.user_agent_tag);
    }
    /*
     * otherwise don't do it now but wait to configure
     * in ResetApplicationConfig()
     */
}


/*******************************************************************************
 *
 *  Function Name : OfsGetAppConfiguredUserAgent

 *  Description   : To Get the User-Agent set by the application.
 *
 *  out Params    : MEMORY_TAG *user_agent_tag
 *  Returns       : nil
 *
 ******************************************************************************/
void OfsGetAppConfiguredUserAgent(MEMORY_TAG * user_agent_tag)
{
    if(appl_config.user_agent_tag != NULL)
    {
        *user_agent_tag = appl_config.user_agent_tag;
    }
}


/*******************************************************************************
 *
 *  Function Name : OFSMakeConnection
 *  Description   : request to establish an alternative network connection
 *
 *  Parameters    : nil
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OFSMakeConnection(OFSFNCLBK client_id)
{
    STATUS      status = ERR_OFS_UNSPECIFIED;

#ifndef ENABLE_IP_MPF_SUPPORT
    UBYTE   os_err;
    IP_IF_TYPE  if_type;
    SESSION *client_session;

    OSSemPend(ofs_ip_if_control.session_sem, OS_NO_TIMEOUT, &os_err);

    if (GetFreeOfsSession(client_id, &client_session) == OK)
    {
        if_type = client_session->preferred_interface;
        client_session->preferred_interface = IP_IF_INVALID;
    }
    else
    {
        if_type = IP_IF_INVALID;

        OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                 "OFSMakeConnection",
                 "ERROR - GetFreeOfsSession() failed "));
    }

    OSSemPost(ofs_ip_if_control.session_sem);

    if (if_type != IP_IF_INVALID)
    {
        status = OFSMakeConnectionEx(if_type, client_id);
    }
    else
    {
        status  = ERR_OFS_SCHEME_NOT_AVAILABLE;

        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "OFSMakeConnection",
                 "ERROR - if_type == IP_IF_INVALID "));
    }
#else
    //TODO: Need to support for IP Multi Process Env using NCM APIs.
#endif /* ENABLE_IP_MPF_SUPPORT */
    return status;
}

/*******************************************************************************
 *
 *  Function Name : OFSGetInterfaceAvailability
 *  Description   : to query the access and connectivity of return path interfaces
 *
 *  Parameters    : if_type, OFSSendClientEvent
 *
 *  Changes       : available, accessible
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OFSGetInterfaceAvailability(
                IP_IF_TYPE  if_type,
                OFSFNCLBK   OFSSendClientEvent,
                BOOLEAN     *available,
                ULONG       *accessible)
{
    STATUS                      status = NOT_OK;

#ifndef ENABLE_IP_MPF_SUPPORT
    ULONG                       return_event;
    OFS_PL_SYNC_RETURN          return_payload;
    OFS_PL_IF_ACCESS_STATUS     access;
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
    PNP_NETWORK_DEVICE_INFO     *pnp_nw_dev_info = NULL;
#endif /*ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT*/

    if (available != NULL)
    {
        *available  = FALSE; /* Initialize as not available */
        switch (if_type)
        {
            case IP_IF_ETHERNET:
#if defined (HTTPC_USED) && !defined(CORE_CONFIG_NO_ETHERNET_INTERFACE)
                *available  = TRUE;
#elif ENABLE_JUNGO_USB_ECM_SUPPORT
                *available  = TRUE;
#else
                *available  = FALSE;
#endif
                break;

            case IP_IF_EXT_PSTN:
            case IP_IF_INT_PSTN:
            case IP_IF_RS232:
                *available  = TRUE;
                break;
            case IP_IF_ETHERNET_OVER_USB_CDC:   /* CQ 1115232 - Added USB ACM device support */
#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_JUNGO_USB_SUPPORT)
                if((OK == PnPNetworkDevice_GetInfoBySubDevType(&pnp_nw_dev_info, PNP_SUB_DEV_TYPE_USB_CDC_GSM_ECM)) ||
                   (OK == PnPNetworkDevice_GetInfoBySubDevType(&pnp_nw_dev_info, PNP_SUB_DEV_TYPE_USB_CDC_CDMA_ACM)))
                {
                    *available = TRUE;
                }
#endif /*ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_JUNGO_USB_SUPPORT*/
                break;
            default:
                break;
        }


        if ((accessible != NULL) && (*available  == TRUE))
        {
            access.if_type              = if_type;
            access.OFSSendClientEvent   = OFSSendClientEvent;

            if (OSQEasyPostSync(&access, sizeof(access), OFS_EV_QUEUE,
                OSGetTaskID(), OFS_TASK, OFS_EV_IF_ACCESS_STATUS, &return_event, &return_payload,
                sizeof(return_payload)) == OK )
            {
                *accessible     = return_payload.status;
                status = OK;
            }
        }
        else if((accessible != NULL) && (*available  == FALSE))
        {
            *accessible   =  OFS_IF_NOT_CONNECTED;
            status = OK;
        }
        else
        {
            status = OK;
        }
    }
#else
    //TODO: Need to support for IP Multi Process Env using NCM APIs.
#endif /* ENABLE_IP_MPF_SUPPORT */
    return status;
}
/*******************************************************************************
 *
 *  Function Name : OFSMakeConnectionEx
 *  Description   : request to establish a network connection with a specified return path
 *
 *  Parameters    : if_type, OFSSendClientEvent
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OFSMakeConnectionEx(IP_IF_TYPE if_type, OFSFNCLBK OFSSendClientEvent)
{
    STATUS status = ERR_OFS_UNSPECIFIED;

#ifndef ENABLE_IP_MPF_SUPPORT
    ULONG                       return_event;
    OFS_PL_SYNC_RETURN          return_payload;
    OFS_PL_MAKE_CONNECTION_EX   connection;

    connection.if_type              = if_type;
    connection.OFSSendClientEvent   = OFSSendClientEvent;

    if (OSQEasyPostSync(&connection, sizeof(connection), OFS_EV_QUEUE,
        OSGetTaskID(), OFS_TASK, OFS_EV_MAKE_CONNECTION_EX, &return_event, &return_payload,
        sizeof(return_payload)) == OK )
    {
        status = return_payload.status;
    }
#else
    //TODO: Need to support for IP Multi Process Env using NCM APIs.
#endif /* ENABLE_IP_MPF_SUPPORT */

    return status;
}


/*******************************************************************************
 *
 *  Function Name : OFSMakeConnection
 *  Description   : request to establish an alternative network connection
 *
 *  Parameters    : nil
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS MakeConnection(OFSFNCLBK client_id)
{
    STATUS status = ERR_OFS_INVALID_SESSION;

#ifndef ENABLE_IP_MPF_SUPPORT
    if (client_id != NULL)
    {
        status = HTTConnectLink((HTTPFNCLBK)client_id);
    }
    else
    {
        status = ERR_OFS_INVALID_SESSION;
    }
#else
    //TODO: Need to support for IP Multi Process Env using NCM APIs.
#endif /* ENABLE_IP_MPF_SUPPORT */

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OFSMakeConnection
 *  Description   : request to establish an alternative network connection
 *
 *  Parameters    : nil
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
static STATUS MakeConnectionEx(IP_IF_TYPE if_type, OFSFNCLBK client_id)
{
    STATUS status = ERR_OFS_INVALID_SESSION;

#ifndef ENABLE_IP_MPF_SUPPORT
    if (client_id != NULL)
    {
        status = HTTConnectLinkEx((HTTPFNCLBK)client_id, if_type);
    }
    else
    {
        status = ERR_OFS_INVALID_SESSION;

        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "MakeConnectionEx",
                 "ERROR - client_id == NULL, if_type = %u ", if_type));
    }
#else
    //TODO: Need to support for IP Multi Process Env using NCM APIs.
#endif /* ENABLE_IP_MPF_SUPPORT */

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                 "MakeConnectionEx",
                 "MakeConnectionEx(client 0x%X, if_type %u)-> %u ",
                 client_id,
                 if_type,
                 status));

    return status;
}

/****************************************************************************
 *
 *  Function Name : OFSSetSecurityMode
 *  Description   : API for SSF to pass the security mode and its associated
 *                  data to the verifier.  This is used by the Remote iChannel.
 *
 *                  See CQ16009.
 *
 *  Parameters    : UBYTE *security_blob
 *
 *  Changes       : Nothing
 *
 *  Returns       : STATUS
 *
 ******************************************************************************/
#ifndef IOFS_NEW_INTERFACE  /* if verifier is not using new iOFS interface */
STATUS OFSSetSecurityMode(UBYTE *security_blob)
{
    STATUS status = (STATUS) NSS_SetSecurityMode(security_blob);

    return status;
}
#else
STATUS OFSSetSecurityMode(UBYTE *security_blob, OFSFNCLBK client_id)
{
    STATUS status = ERR_OFS_INVALID_SESSION;

    if ((api_session.SendClientEvent == NULL) && (client_id == OfsApplCallbackFn))
    {
        /*
            If this is the app calling ad hoc when no session is active, allow
            the app to grab the session, even though it doesnt really hold it.
        */
        api_session.SendClientEvent = OfsApplCallbackFn;
    }

    if (api_session.SendClientEvent == client_id)
    {
        /*
            Client wishing to set this currently has the session
            From the API we pass in OfsApplCallbackFn, and from
            SS&F we use a normal client_id.
        */
        status = (STATUS) NSS_SetSecurityMode(security_blob);
    }

    return status;
}
#endif


/*******************************************************************************
 *
 *  Function Name : OFSCloseConnection
 *  Description   : request to close the alternative network connection
 *
 *  Parameters    : nil
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OFSCloseConnection(OFSFNCLBK client_id)
{
    STATUS status = ERR_OFS_UNSPECIFIED;

#ifndef ENABLE_IP_MPF_SUPPORT
    ULONG return_event;
    OFS_PL_SYNC_RETURN return_payload;

    if (OSQEasyPostSync(&client_id, sizeof(client_id), OFS_EV_QUEUE,
        OSGetTaskID(), OFS_TASK, OFS_EV_CLOSE_CONNECTION, &return_event, &return_payload,
        sizeof(return_payload)) == OK )
    {
        status = return_payload.status;
    }
#else
    //TODO: Need to support for IP Multi Process Env using NCM APIs.
#endif /* ENABLE_IP_MPF_SUPPORT */

    return status;
}


/*******************************************************************************
 *
 *  Function Name : OFSPost
 *  Description   :
 *
 *  Parameters    : if_config   pointer to configuration data (a union of
 *                              different types to cater for the different
 *                              interface types)
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS OFSPost(const UBYTE *object_name, ULONG data_size, const UBYTE *p_data,
    OBJ_TAG *p_object_tag, OFSFNCLBK SendClientEv)
{
    STATUS status = ERR_OFS_UNSPECIFIED;
    size_t len;
    MEMORY_TAG name_tag = NULL;
    MEMORY_TAG incData_tag = NULL;
    UBYTE *p_name;
    UBYTE *p_incData;
    OFS_PL_POST_OBJECT payload;

    if (SendClientEv != NULL)
    {
        /* find the length of the name string */
        len = strlen((char*)object_name);

        /* if len of string not too long*/
        if (len <= MAX_PATH_LEN)
        {
            status = ERR_OFS_NO_INTERNAL_RESOURCE;
            if(CMIMemoryRequest(&name_tag, 0, len + 1) == OK)
            {
                if (CMIMemoryLock(name_tag, (void**)&p_name) == OK)
                {
                    if(CMIMemoryRequest(&incData_tag, 0, (size_t)data_size) == OK)
                    {
                        if(CMIMemoryLock(incData_tag, (void**)&p_incData) == OK)
                        {
                            /* Copy the object_name to a dynamic buffer for passing to OFS task */
                            strcpy((char *)p_name, (char *)object_name);         /* copy name */
                            memcpy(p_incData, p_data, (size_t)data_size);        /* copy data */

                            /* find free object tag (NB. this updates the APP's variable thru' ptr) */

                            if ( FindFreeObjectTag(p_object_tag) == OK)
                            {
                                payload.object_name_tag = name_tag;
                                payload.object_tag = *p_object_tag;
                                payload.data_size = data_size;
                                payload.data_tag = incData_tag;
                                payload.send_event.send_event_type = FN_CALLBACK;
                                payload.send_event.send_event.client_callback_fn = SendClientEv;

                                /* Post request to OFS task to actually open the object */
                                /* This event is processed by OfsActionPostObject() */
                                if ( OSQEasyPost(&payload,
                                        sizeof(OFS_PL_POST_OBJECT),
                                        OFS_EV_QUEUE,
                                        DUMMY_TASK,
                                        OFS_TASK,
                                        OFS_EV_POST_OBJECT) == OK )
                                {
                                    status = OK;
                                }
                            }
                        }
                        else
                        {
                            CMIMemoryRelease(&incData_tag);
                        }
                    }
                }
                else
                {
                    CMIMemoryRelease(&name_tag);
                }
            }
        }

        if ( status != OK )
        {
            if ( name_tag )
            {
              CMIMemoryRelease(&name_tag);
            }
            if ( incData_tag )
            {
              CMIMemoryRelease(&incData_tag);
            }

            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                  "OFSPost",
                  "ERROR - status = %d ", status));
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OFSPostEx
 *  Description   :
 *
 *  Parameters    : if_config   pointer to configuration data (a union of
 *                              different types to cater for the different
 *                              interface types)
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS OFSPostEx(const UBYTE *object_name,
                 ULONG data_size,
                 const UBYTE *p_data,
                 OBJ_TAG object_tag,
                 OFSFNCLBK SendClientEv)
{
    STATUS status = ERR_OFS_UNSPECIFIED;
    size_t len;
    MEMORY_TAG name_tag = NULL;
    MEMORY_TAG incData_tag = NULL;
    UBYTE *p_name;
    UBYTE *p_incData;
    OFS_PL_POST_OBJECT payload;
    USHORT indx;

    status = OfsObjTagToIndex(object_tag, &indx);

    if ((status == OK) && (SendClientEv != NULL))
    {
        /* find the length of the name string */
        len = strlen((char*)object_name);

        /* if len of string not too long*/
        if (len <= MAX_PATH_LEN)
        {
            status = ERR_OFS_NO_INTERNAL_RESOURCE;
            if(CMIMemoryRequest(&name_tag, 0, len + 1) == OK)
            {
                if (CMIMemoryLock(name_tag, (void**)&p_name) == OK)
                {
                    if(CMIMemoryRequest(&incData_tag, 0, (size_t)data_size) == OK)
                    {
                        if(CMIMemoryLock(incData_tag, (void**)&p_incData) == OK)
                        {
                            /* Copy the object_name to a dynamic buffer for passing to OFS task */
                            strcpy((char *)p_name, (char *)object_name);         /* copy name */
                            memcpy(p_incData, p_data, (size_t)data_size);        /* copy data */

                            /* find free object tag (NB. this updates the APP's variable thru' ptr) */
                            payload.object_name_tag = name_tag;
                            payload.object_tag = object_tag;
                            payload.data_size = data_size;
                            payload.data_tag = incData_tag;
                            payload.send_event.send_event_type = FN_CALLBACK;
                            payload.send_event.send_event.client_callback_fn = SendClientEv;

                            /* Post request to OFS task to actually open the object */
                            /* This event is processed by OfsActionPostObject() */
                            if ( OSQEasyPost(&payload,
                                 sizeof(OFS_PL_POST_OBJECT),
                                 OFS_EV_QUEUE,
                                 DUMMY_TASK,
                                 OFS_TASK,
                                 OFS_EV_POST_OBJECT) == OK )
                            {
                                status = OK;
                            }

                        }
                        else
                        {
                            CMIMemoryRelease(&incData_tag);
                        }
                    }
                }
                else
                {
                    CMIMemoryRelease(&name_tag);
                }
            }
        }

        if ( status != OK )
        {
            if ( name_tag )
            {
              CMIMemoryRelease(&name_tag);
            }
            if ( incData_tag )
            {
              CMIMemoryRelease(&incData_tag);
            }
            OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                  "OFSPostEx",
                  "ERROR - status = %d ", status));
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : OfsApiActionPostData
 *  Description   : Handler for OFS_API_EV_POST_DATA event posted by
 *                  APIOfsPostData.
 *
 *  Input Params  : UCOS OSSyncResponse payload, mailbox and mailbox_count
 *                  arguments
 *  Output Params : nil
 *  Changes       : nil
 *  Returns       : void but reponds via mailbox to OFSConfigReturnPath
 *
 ******************************************************************************/
void OfsApiActionPostData(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_API_POST_DATA *post_data = payload;
    OFS_PL_SYNC_RETURN return_payload;

    return_payload.status = OFSPost(post_data->object_name, post_data->post_data_size,
        post_data->post_data, post_data->object_tag, OfsApplCallbackFn);

    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
            0, OFS_EV_SYNC_RETURN, mailbox_count);
}


/*******************************************************************************
 *
 *  Function Name : OFSSetConnectionType
 *  Description   :
 *
 *
 *  Returns       :
 *
 ******************************************************************************/
STATUS OFSSetConnectionType(IP_IF_TYPE if_type, OFSFNCLBK OFSSendClientEvent)
{
    STATUS  ret_status = ERR_OFS_INVALID_SESSION;

#ifndef ENABLE_IP_MPF_SUPPORT
    UBYTE   os_err;
    SESSION *client_session;

    if (OFSSendClientEvent != NULL)
    {
        OSSemPend(ofs_ip_if_control.session_sem, OS_NO_TIMEOUT, &os_err);

        if (GetFreeOfsSession(OFSSendClientEvent, &client_session) == OK)
        {
            client_session->preferred_interface = if_type;
            ret_status   = OK;
        }
        else
        {
            ret_status   = ERR_OFS_INVALID_SESSION;

            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                  "OFSSetConnectionType",
                  "ERROR - GetFreeOfsSession() failed "));
        }

        OSSemPost(ofs_ip_if_control.session_sem);
    }
    else
    {
        ret_status   = ERR_OFS_INVALID_SESSION;

        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                  "OFSSetConnectionType",
                  "ERROR - OFSSendClientEvent == NULL "));
    }
#else
    //TODO: Need to support for IP Multi Process Env using NCM APIs.
#endif /* ENABLE_IP_MPF_SUPPORT */

    return ret_status;
}


/****************************************************************************
 *
 *  Function Name : OFSGetCommLinkState
 *  Description   : API to allow to query for a communication link state
 *                        Specifes, if connected or not connected or error
 *
 *  Parameters    : COMM_LINK_IF_TYPE comm_link_type
 *                          UBYTE if_device_no
 *                          COMM_LINK_STATE * comm_link_state
 *
 *  Returns       : NOT_OK - Cant give the state
 *                       OK - State of communication link returned
                          ILLEGAL_PARAMETER - Invalid Arguments passed.
                          STATUS_NOT_HANDLED - Not handled as of now.
 *
 ******************************************************************************/
STATUS OFSGetCommLinkState(COMM_LINK_IF_TYPE comm_link_type,
                             UBYTE if_device_no,
                             COMM_LINK_STATE * comm_link_state)              /* SKK */
{
    STATUS ret_status = ILLEGAL_PARAMETER;

#ifndef ENABLE_IP_MPF_SUPPORT
    if_device_no = if_device_no; /*To remove Lint warning 715*/
    if(NULL != comm_link_state)
    {
        switch(comm_link_type)
        {
            case COMM_LINK_IF_ETHERNET:
            {
#ifdef TRECK_USED
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                if(0 == GetEthernetInterfaceStatus(IP_IF_ETHERNET)) /*(function redundant- not called from anywhere) still for compilation assuming ETHERNET always for EWC impln phase 1*/
#else
                if(0 == GetEthernetInterfaceStatus())
#endif
                {
                    *comm_link_state = COMM_LINK_NOT_CONNECTED;
                    ret_status = OK;
                }
                else
                {
                    *comm_link_state = COMM_LINK_CONNECTED;
                    ret_status = OK;
                }
#else
                ret_status = ILLEGAL_FEATURE;
#endif
            }
            break;

            case COMM_LINK_IF_RS232:
            case COMM_LINK_IF_CABLE:
            case COMM_LINK_IF_EXT_PSTN:
            case COMM_LINK_IF_INT_PSTN:
            {
                ret_status = STATUS_NOT_HANDLED;
            }
            break;

            default:
                ret_status = NOT_OK;
                break;
        }
    }
#else
    //TODO: Need to support for IP Multi Process Env using NCM APIs.
#endif /* ENABLE_IP_MPF_SUPPORT */

    return ret_status;
}

#ifndef ENABLE_IP_MPF_SUPPORT
/*******************************************************************************
 *
 *  Function Name    : OfsApiActionSetRemoteLoginDetails
 *  Description         :  only ever called in the context of the application
 *
 *  Parameters  :
 *
 *  Changes     :
 *                      If the interface supports it - sets the user_name and password of the ofs copy
 *                      of the ip interface config -appl_config.network_config
 *                      and then calls HTTConfigRetrunPath() to re-set the actual ip interface in the HTTP task
 *                      If a client has the session then the local copy is changed now, and the actual HTTP task owned
 *                      interface is re-configured when the session is reported as released in OfsActionHttpCommLinkReport()
 *
 *  Returns       :
 *                          RETURN_PATH_NOT_CONFIGURED
 *                          RETURN_PATH_CONNECTED
 *                          PPP_NOT_SUPPORTED
 *                          OK
 *
 ******************************************************************************/

void OfsApiActionSetRemoteLoginDetails(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_SET_REMOTE_LOGIN_DETAILS *ppp_payload = payload;
    OFS_PL_SYNC_RETURN return_payload;

    STATUS status;
    UBYTE old_user_name[PAP_USER_NAME_MAXSIZE];
    UBYTE old_password[PAP_USER_PASSWORD_MAXSIZE];
    UBYTE* new_user_name;
    UBYTE* new_password;

    new_user_name = ppp_payload->user_name;
    new_password = ppp_payload->password;

    status = RETURN_PATH_NOT_CONFIGURED;

    /* check that the application has control of the session and that the IP interface has already been set */
    /* should we set the local app data even if an OFS client has control */
    /* app data at HTTP level will be set when client closes? */
    if (api_session.SendClientEvent == OfsApplCallbackFn)  /* && appl_config.network_config != NULL  */
    {                                                                                        /* won't happen if already == ApplCallBackfn */

        { /* check connection is configured but not running*/
            if ((status = GetOfsApplicationPPPDetails(old_user_name, old_password)) == OK)
            {
                if ((status = SetOfsApplicationPPPDetails(new_user_name, new_password)) == OK)
                {
                    if ((status = HTTConfigReturnPath((HTTPFNCLBK)OfsApplCallbackFn, appl_config.network_config)) != OK)
                    {
                        /* failed to post event so reset to original values */
                        status = RETURN_PATH_NOT_CONFIGURED;
                        SetOfsApplicationPPPDetails(old_user_name, old_password);
                    }
                }
            } /*END if ((status = GetOfsAppl... */
        }
    }/*end if(current_session...*/
    else
    {
        /* if a client has control of the session - set the local PPP details now */
        /* they will get set in the HTTP task when the client release's control back to the app */
        if (api_session.SendClientEvent != NULL)
        {
            status = SetOfsApplicationPPPDetails(new_user_name, new_password);
        }
    }

    return_payload.status = status;

    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
        0, OFS_EV_SYNC_RETURN, mailbox_count);
}


/*******************************************************************************
 *
 *  Function Name   :     OfsApiActionSetRemotePhoneNumber()
 *  Description        :     only ever called in the context of the application
 *
 *  Parameters    :
 *
 *  Changes       :
 *                          If the interface supports it - sets the phone_number of the ofs copy
 *                          of the ip interface config -appl_config.network_config
 *                          and then calls HTTConfigRetrunPath() to re-set the actual ip interface in the HTTP task
 *                          If a client has the session then the local copy is changed now, and the actual HTTP task owned
 *                          interface is re-configured when the session is reported as released in OfsActionHttpCommLinkReport()
 *  Returns       :
 *                          RETURN_PATH_NOT_CONFIGURED
 *                          RETURN_PATH_CONNECTED
 *                          PPP_NOT_SUPPORTED
 *                          OK
 *
 ******************************************************************************/

void OfsApiActionSetRemotePhoneNumber(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_SET_REMOTE_PHONE_NUMBER*phone_num_payload = payload;
    OFS_PL_SYNC_RETURN return_payload;

    STATUS status;
    UBYTE old_phone_number[PSTN_MODEM_DIAL_STRING_MAXSIZE];
    UBYTE* new_phone_number;

    new_phone_number = phone_num_payload->phone_number;

    status = RETURN_PATH_NOT_CONFIGURED;

    /* check that the application has control of the session and that the IP interface has already been set */
    /* should we set the local app data even if an OFS client has control */
    /* app data at HTTP level will be set when client closes? */
    if (api_session.SendClientEvent == OfsApplCallbackFn) /* && appl_config.network_config != NULL  */
    {                                                                                       /* won't happen if already == ApplCallBackfn */

       {    /* check connection is configured but not running*/
            if ((status = GetOfsApplicationPhoneNumDetails(old_phone_number)) == OK)
            {
                if ((status = SetOfsApplicationPhoneNumDetails(new_phone_number)) == OK)
                {
                    if ((status = HTTConfigReturnPath((HTTPFNCLBK)OfsApplCallbackFn, appl_config.network_config)) != OK)
                    {
                        /* failed to post event so reset to original values */
                        status = RETURN_PATH_NOT_CONFIGURED;
                        SetOfsApplicationPhoneNumDetails(old_phone_number);
                    }
                }
            } /*END if ((status = GetOfsAppl... */
        }
    }/*end if(current_session...*/
    else
    {
        /* if a client has control of the session - set the local PPP details now */
        /* they will get set in the HTTP task when the client release's control back to the app */
        if (api_session.SendClientEvent != NULL)
        {
            status = SetOfsApplicationPhoneNumDetails(new_phone_number);
        }
    }

    return_payload.status = status;

    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
        0, OFS_EV_SYNC_RETURN, mailbox_count);
}


/*******************************************************************************
 *
 *  Function Name : GetOfsApplicationPPPDetails
 *  Description   :   get local (OFS) IP interface PPP Details if supported
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *                      RETURN_PATH_NOT_CONFIGURED
 *                      PPP_NOT_SUPPORTED
 *                      OK
 *
 ******************************************************************************/

static STATUS GetOfsApplicationPPPDetails(UBYTE* user_name, UBYTE* password)
{
    STATUS status = RETURN_PATH_NOT_CONFIGURED;

    switch(appl_config.network_config->ifType)
    {
        case IP_IF_INT_PSTN:
            strcpy((char*)user_name, (char*)appl_config.network_config->un_cfg.i_pstn.ppp.user_name);
            strcpy((char*)password, (char*)appl_config.network_config->un_cfg.i_pstn.ppp.user_password);
            status = OK;
            break;

        case IP_IF_EXT_PSTN:
            strcpy((char*)user_name, (char*)appl_config.network_config->un_cfg.x_pstn.ppp.user_name);
            strcpy((char*)password, (char*)appl_config.network_config->un_cfg.x_pstn.ppp.user_password);
            status = OK;
            break;

        case IP_IF_RS232:
            strcpy((char*)user_name, (char*)appl_config.network_config->un_cfg.rs232.ppp.user_name);
            strcpy((char*)password, (char*)appl_config.network_config->un_cfg.rs232.ppp.user_password);
            status = OK;
            break;

        case IP_IF_CABLE:
            status = PPP_NOT_SUPPORTED; /* PPP not supported by Cable IP Interface */
            break;

        default:
            status = ERROR;
        break;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : SetOfsApplicationPPPDetails
 *  Description   :   set local (OFS) IP interface PPP Details if supported
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *                      RETURN_PATH_NOT_CONFIGURED
 *                      PPP_NOT_SUPPORTED
 *                      OK
 *
 ******************************************************************************/

static STATUS SetOfsApplicationPPPDetails(UBYTE* user_name, UBYTE* password)
{
    STATUS status = RETURN_PATH_NOT_CONFIGURED;
    char *password_pointer = NULL;

    switch(appl_config.network_config->ifType)
    {
        case IP_IF_INT_PSTN:
            strcpy((char*)appl_config.network_config->un_cfg.i_pstn.ppp.user_name, (char*)user_name);
            password_pointer = (char*)appl_config.network_config->un_cfg.i_pstn.ppp.user_password;
            status = OK;
            break;

        case IP_IF_EXT_PSTN:
            strcpy((char*)appl_config.network_config->un_cfg.x_pstn.ppp.user_name, (char*)user_name);
            password_pointer = (char*)appl_config.network_config->un_cfg.x_pstn.ppp.user_password;
            status = OK;
            break;

        case IP_IF_RS232:
            strcpy((char*)appl_config.network_config->un_cfg.rs232.ppp.user_name, (char*)user_name);
            password_pointer = (char*)appl_config.network_config->un_cfg.rs232.ppp.user_password;
            status = OK;
            break;

        case IP_IF_CABLE:
            status = PPP_NOT_SUPPORTED; /* PPP not supported by Cable IP Interface */
            break;

        default:
            status = ERROR;
            break;
    }

    if ((status == OK) && (password_pointer != NULL))
    {
        /* if password is NULL then application is requesting use of NDS_CHAP, so set password */
        /* to all zeros, otherwise copy in password string */
        if (password == NULL)
        {
            memset (password_pointer, 0x00, PAP_USER_PASSWORD_MAXSIZE);
        }
        else
        {
            strcpy (password_pointer, (char *)password);
        }
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : GetOfsApplicationPhoneNumDetails
 *  Description   :   get local (OFS) IP interface Phone Number if supported
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *                      RETURN_PATH_NOT_CONFIGURED
 *                      PHONE_NUMBER_NOT_SUPPORTED
 *                      OK
 *
 ******************************************************************************/

static STATUS GetOfsApplicationPhoneNumDetails(UBYTE* phone_number)
{
    STATUS status = RETURN_PATH_NOT_CONFIGURED;

    switch(appl_config.network_config->ifType)
    {
        case IP_IF_INT_PSTN:
            strcpy((char*)phone_number, (char*)appl_config.network_config->un_cfg.i_pstn.remote_dial_num);
            status = OK;
            break;

        case IP_IF_EXT_PSTN:
            strcpy((char*)phone_number, (char*)appl_config.network_config->un_cfg.x_pstn.remote_dial_num);
            status = OK;
            break;

        case IP_IF_RS232:
        case IP_IF_CABLE:
            status = PHONE_NUMBER_NOT_SUPPORTED; /* phone number not supported by Interface */
            break;

        default:
            status = ERROR;
            break;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : SetOfsApplicationPhoneNumDetails
 *  Description   :   set local (OFS) IP interface phone number if supported
 *
 *  Parameters    :
 *
 *  Changes       :
 *  Returns       :
 *                      RETURN_PATH_NOT_CONFIGURED
 *                      PHONE_NUMBER_NOT_SUPPORTED
 *                      OK
 *
 ******************************************************************************/

static STATUS SetOfsApplicationPhoneNumDetails(UBYTE* phone_number)
{
    STATUS status = RETURN_PATH_NOT_CONFIGURED;
    switch(appl_config.network_config->ifType)
    {
        case IP_IF_INT_PSTN:
            strcpy((char*)appl_config.network_config->un_cfg.i_pstn.remote_dial_num, (char*)phone_number);
            status = OK;
            break;

        case IP_IF_EXT_PSTN:
            strcpy((char*)appl_config.network_config->un_cfg.x_pstn.remote_dial_num, (char*)phone_number);
            status = OK;
            break;

        case IP_IF_RS232:
        case IP_IF_CABLE:
            status = PHONE_NUMBER_NOT_SUPPORTED; /* phone number not supported by IP Interface */
            break;

        default:
            status = ERROR;
            break;
    }

    return status;
}


/*******************************************************************************
 *  Function Name : OfsActionConfigReturnPath
 *  Description   : Handler for OFS_EV_CONFIG_RETURN_PATH event posted by
 *                  OFSConfigReturnPath.
 *
 *  Parameters    : UCOS OSSyncResponse handler arguments payload, mailbox &
 *                  mailbox_count
 *
 *  Changes       : current_session
 *  Returns       : void but reponds via mailbox to OFSConfigReturnPath
 ******************************************************************************/
void OfsActionConfigReturnPath(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_CONFIG_RETURN_PATH *configuration = payload;
    OFS_PL_SYNC_RETURN return_payload;
    SESSION *free_session = NULL;
    STATUS status = NOT_OK;

    if (configuration->OFSSendClientEvent != NULL)
    {
        status = GetFreeOfsSession(configuration->OFSSendClientEvent, (SESSION **)&free_session);

        if(OK == status)
        {
            free_session->SendClientEvent = configuration->OFSSendClientEvent;

            return_payload.status = HTTConfigReturnPath((HTTPFNCLBK)free_session->SendClientEvent, configuration->if_config);

            if(return_payload.status == OK)
            {
                free_session->configured_if_mask |= BIT((int)configuration->if_config->ifType);
            }
            else
            {
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                          "OfsActionConfigReturnPath",
                          "ERROR - HTTConfigReturnPath() returns status = %d ", return_payload.status));

                FreeOfsSession(free_session->SendClientEvent);
            }
        }
        else
        {
            return_payload.status = status;

            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                     "OfsActionConfigReturnPath",
                     "ERROR - GetFreeOfsSession() returns status = %d", status));
        }
    }
    else
    {
        return_payload.status = ERR_OFS_INVALID_SESSION;
    }

    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
        0, OFS_EV_SYNC_RETURN, mailbox_count);
}

/*******************************************************************************
 *  Function Name : OfsApiActionRegisterNetworkCallback
 *  Description    : Handler for OFS_EV_REGISTER_NETWORK_STATUS event posted by
 *                       APIOfsRegisterNetworkStatus.
 *
 *  Parameters    : payload having the client callback,
 *                       mailbox & mailbox_count
 *
 *  Changes       : current_session
 *  Returns        : void but reponds via mailbox to APIOfsRegisterNetworkStatus
 ******************************************************************************/
/* Refer CR 898856 */
void OfsApiActionRegisterNetworkCallback(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_NETWK_CLIENT_ID *pl          = payload;
    SESSION *ofs_session_slot           = NULL;
    OFS_PL_SYNC_RETURN return_payload   = {ERR_OFS_UNSPECIFIED};

    /* Get a free ofs session slot or an existing one for this client */
    return_payload.status = GetFreeOfsSession(pl->OFSSendClientEvent, &ofs_session_slot);

    if (OK == return_payload.status)
    {
        ofs_session_slot->SendClientEvent = pl->OFSSendClientEvent;
    }

    /* Get current network connection status, and inform the same to the client */
    OfsGetCurrentNetworkStatus(pl->if_type, pl->OFSSendClientEvent);

    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
        0, OFS_EV_SYNC_RETURN, mailbox_count);
}

/*******************************************************************************
 *  Function Name : OfsApiActionGetNetworkStatus
 *  Description    : Handler for OFS_EV_GET_NETWORK_STATUS event posted by
 *                       OfsGetInitialNetworkStatus.
 *
 *  Parameters    : payload having the client callback and if_type.
 *
 *  Changes       :
 *  Returns        : none
 ******************************************************************************/
/* Refer CR 898856 */
void OfsApiActionGetNetworkStatus(void *payload)
{
    OFS_PL_NETWK_CLIENT_ID *netwk_pl = payload;
    PL_OFS_COMM_LINK_STATUS comm_pl  = {MODEM_ERROR};

    /* Check if the bit mask for the requested ip interface is set or not.
           And set the connection status(conx_state) accordingly to either
           MODEM_IS_CONNECTED or MODEM_NOT_CONNECTED */
    if ((ofs_ip_if_control.connected_if_mask) & (BIT((int)netwk_pl->if_type)))
    {
        comm_pl.conx_state = MODEM_IS_CONNECTED;
    }
    else
    {
        comm_pl.conx_state = MODEM_NOT_CONNECTED;
    }

    OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                          "OfsApiActionGetNetworkStatus",
                          "comm_pl.conx_state = %d ", comm_pl.conx_state));

    /* Inform about the connection status to the client via its callback */
    (netwk_pl->OFSSendClientEvent)(EV_OFS_COMM_LINK_STATUS, &comm_pl, sizeof(PL_OFS_COMM_LINK_STATUS));

}

/*******************************************************************************
 *  Function Name : OfsActionConfigReturnPath
 *  Description   : Handler for OFS_API_EV_CONFIG_RETURN_PATH event posted by
 *                  APIOfsConfigReturnPath.
 *
 *  Parameters    : UCOS OSSyncResponse handler arguments payload, mailbox &
 *                  mailbox_count
 *
 *  Changes       : network_config, appl_config, current_session
 *  Returns       : void but reponds via mailbox to OFSConfigReturnPath
 ******************************************************************************/
void OfsApiActionConfigReturnPath(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_CONFIG_RETURN_PATH *configuration = payload;
    OFS_PL_SYNC_RETURN return_payload = {OK};
    SESSION *free_session = NULL;
    STATUS status = NOT_OK;

        /* deref payload pointer */
    network_config = *configuration->if_config;
    appl_config.network_config = &network_config;

    if ((api_session.SendClientEvent == OfsApplCallbackFn) /* app re-config */
        ||  (api_session.SendClientEvent == NULL))

    {
        api_session.SendClientEvent = OfsApplCallbackFn;

        status = GetFreeOfsSession(api_session.SendClientEvent, (SESSION **)&free_session);

        if(OK == status)
        {
            free_session->SendClientEvent = api_session.SendClientEvent;

            /*
             * will not seize session until connection established with
             * APIOfsEstablishConnection(), but where we can we will configure
             * return path with the desired settings
             */
            return_payload.status = HTTConfigReturnPath((HTTPFNCLBK)free_session->SendClientEvent, configuration->if_config);

            if(return_payload.status == OK)
            {
                free_session->configured_if_mask |= BIT((int)configuration->if_config->ifType);
            }
            else
            {
                OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                          "OfsApiActionConfigReturnPath",
                          "ERROR - HTTConfigReturnPath() returns status = %d ", return_payload.status));

                FreeOfsSession(free_session->SendClientEvent);
            }
        }
        else
        {
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                     "OfsApiActionConfigReturnPath",
                     "ERROR - GetFreeOfsSession() returns status = %d ", status));
        }
    }
    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
        0, OFS_EV_SYNC_RETURN, mailbox_count);
}


/*******************************************************************************
 *
 *  Function Name : OfsActionHttpRtnPathStatus
 *  Description   : Send HTTP Return Path Status Event to client task
 *
 *  Input Params  : payload containing configuration status
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
void OfsActionHttpRtnPathStatus(OFS_PL_HTTP_RTNPATH_CONFIG_STATUS *payload)
{
    OFS_SEND_CLIENT_EVENT send_event;
    PL_OFS_RTNPATH_CONFIG_STATUS ofs_payload;

    send_event.send_event_type = FN_CALLBACK;
    send_event.send_event.client_callback_fn = (OFSFNCLBK)payload->client_id;

    ofs_payload.rtnpath_status = payload->rtnpath_status;

    OfsSendEventToClient(&send_event, EV_OFS_RTNPATH_CONFIG_STATUS,
        &ofs_payload, sizeof(PL_OFS_RTNPATH_CONFIG_STATUS));
}

/*******************************************************************************
 *
 *  Function Name : OfsActionMakeConnection
 *  Description   : Handler for OFS_EV_MAKE_CONNECTION event posted by
 *                  OFSMakeConnection.
 *
 *  Input Params  : *client_id    callback function for sending client bound
 *                                data and status info - in this context used
 *                                purely for identification.
 *                  UCOS OSSyncResponse mailbox and mailbox_count arguments
 *  Output Params : nil
 *  Changes       : nil
 *  Returns       : void but reponds via mailbox to OFSConfigReturnPath
 *
 ******************************************************************************/
void OfsActionMakeConnection(OFSFNCLBK *client_id, OS_EVENT *mailbox,
    USHORT mailbox_count)
{
    OFS_PL_SYNC_RETURN return_payload;

    return_payload.status = MakeConnection(*client_id);
    if (return_payload.status == OK)
    {
        ++ofs_ip_if_control.running_connections;
    }
    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
        0, OFS_EV_SYNC_RETURN, mailbox_count);
}


/*******************************************************************************
 *
 *  Function Name : OfsApiActionEstablishConnection
 *  Description   : Handler for OFS_API_EV_MAKE_CONNECTION event posted by
 *                  APIOfsEstablishConnection.
 *
 *  Input Params  : UCOS OSSyncResponse payload, mailbox and mailbox_count
 *                  arguments
 *  Output Params : nil
 *  Changes       : nil
 *  Returns       : void but reponds via mailbox to OFSConfigReturnPath
 *
 ******************************************************************************/
void OfsApiActionEstablishConnection(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_SYNC_RETURN return_payload = {ERR_OFS_UNSPECIFIED};
    OFSFNCLBK client;

    payload = payload; /*To remove Lint warning 715*/
    /*
     * the application client does not seize a session until attempting to connect
     * - this differs from other (intra-core clients) in that a session is seized
     * at return path configuration i.e. OFSConfigReturnPath().
     */
    /* test availability of underlying resource */
    client = api_session.SendClientEvent;

    if ( (client == NULL) || (client == OfsApplCallbackFn) )
    {
        /* sieze session for application client */
        api_session.SendClientEvent = OfsApplCallbackFn;
        appl_config.connected = TRUE;

        if ((return_payload.status = MakeConnection(OfsApplCallbackFn)) != OK)
        {
            /* clean up by releasing session if required */
            api_session.SendClientEvent = client;
        }
    }

    if (return_payload.status == OK)
    {
        ++ofs_ip_if_control.running_connections;
    }
    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
        0, OFS_EV_SYNC_RETURN, mailbox_count);
}

/*******************************************************************************
 *
 *  Function Name : OfsApiActionEstablishConnectionEx
 *  Description   :
 *
 *
 *  Input Params  :
 *
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void OfsApiActionEstablishConnectionEx(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_SYNC_RETURN return_payload = {ERR_OFS_UNSPECIFIED};
    OFSFNCLBK client;
    OFS_PL_ESTABLISH_CONNECTION_EX  *conn   = (OFS_PL_ESTABLISH_CONNECTION_EX *)payload;

    /*
     * the application client does not seize a session until attempting to connect
     * - this differs from other (intra-core clients) in that a session is seized
     * at return path configuration i.e. OFSConfigReturnPath().
     */
    /* test availability of underlying resource */
    client = api_session.SendClientEvent;

    if ( (client == NULL) || (client == OfsApplCallbackFn) )
    {
        /* sieze session for application client */
        api_session.SendClientEvent = OfsApplCallbackFn;
        appl_config.connected = TRUE;

        if ((return_payload.status = MakeConnectionEx(conn->if_type,OfsApplCallbackFn)) != OK)
        {
            /* clean up by releasing session if required */
            api_session.SendClientEvent = client;
        }
    }

    if (return_payload.status == OK)
    {
        ++ofs_ip_if_control.running_connections;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
             "OfsApiActionEstablishConnectionEx",
             "OfsApiActionEstablishConnectionEx(client 0x%X, if_type %u)-> %u ",
             OfsApplCallbackFn,
             conn->if_type,
             return_payload.status));

    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
        0, OFS_EV_SYNC_RETURN, mailbox_count);
}
/*******************************************************************************
 *
 *  Function Name : OfsActionMakeConnectionEx
 *  Description   : Handler for OFS_EV_MAKE_CONNECTION_EX event posted by
 *                  OFSMakeConnectionEx.
 *
 *  Input Params  : *client_id    callback function for sending client bound
 *                                data and status info - in this context used
 *                                purely for identification.
 *                  UCOS OSSyncResponse mailbox and mailbox_count arguments
 *  Output Params : nil
 *  Changes       : nil
 *  Returns       : void but reponds via mailbox to OFSConfigReturnPath
 *
 ******************************************************************************/
void OfsActionMakeConnectionEx(OFS_PL_MAKE_CONNECTION_EX *connection, OS_EVENT *mailbox,
    USHORT mailbox_count)
{
    OFS_PL_SYNC_RETURN return_payload;

    return_payload.status = MakeConnectionEx(connection->if_type, connection->OFSSendClientEvent);

    if (return_payload.status == OK)
    {
        ++ofs_ip_if_control.running_connections;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
             "OfsActionMakeConnectionEx",
             "OfsActionMakeConnectionEx(client 0x%X, if_type %u)-> %u ",
             connection->OFSSendClientEvent,
             connection->if_type,
             return_payload.status));


    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
        0, OFS_EV_SYNC_RETURN, mailbox_count);
}



/*******************************************************************************
 *
 *  Function Name : ResetApplicationConfig
 *  Description   : Reset application configuration of return path, proxy
 *                  server and user identity agent
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : HTTP module
 *  Returns       : void
 *
 ******************************************************************************/
static void ResetApplicationConfig(void)
{
    SESSION *ofs_session;
    if (appl_config.network_config)
    {
        api_session.SendClientEvent = OfsApplCallbackFn;

        if (GetFreeOfsSession(api_session.SendClientEvent, &ofs_session) == OK)
        {
#if (defined(HTTPC_USED) && !defined(CORE_CONFIG_NO_ETHERNET_INTERFACE)) || defined(ENABLE_JUNGO_USB_ECM_SUPPORT)
            ofs_session->configured_if_mask  |= BIT((int)IP_IF_ETHERNET);
#endif /*ETHERNET_USED*/

            ofs_session->configured_if_mask  |= BIT((int)appl_config.network_config->ifType);

            HTTConfigReturnPath((HTTPFNCLBK)OfsApplCallbackFn, appl_config.network_config);
            AppConfigServer(appl_config.proxy_tag);
            AppConfigUserAgent(appl_config.user_agent_tag);

            OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                     "ResetApplicationConfig",
                     "OFS.Conn ResetApplicationConfig succeed "));
        }
        else
        {
            OFS_MSG((CORE_SEVERITY_FATAL, INS_FILE_LINE,
                     "ResetApplicationConfig",
                     "ERROR - ResetApplicationConfig Failed "));
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : OfsSendEventToAllClients
 *  Description   : Send the event to all OFS clients currently in use
 *
 *  Parameters    : ULONG event
 *                  void *payload
 *                  UBYTE payload_size
 *  Returns       : status
 *
 ******************************************************************************/
STATUS OfsSendEventToAllClients(ULONG event, void *payload, UBYTE payload_size)
{
    STATUS status = ERR_OFS_UNSPECIFIED;
    OFS_SEND_CLIENT_EVENT send_event;
    OFSFNCLBK callback = NULL;
    UBYTE i;

    /* Inform the API session and the internal OFS sessions */
    for(i = 0; i < (MAX_NUM_CONCURRENT_OFS_SESSIONS + 1); i++)
    {
        if(MAX_NUM_CONCURRENT_OFS_SESSIONS == i)
        {
            callback = api_session.SendClientEvent;
        }
        else
        {
            callback = ofs_sessions[i].SendClientEvent;
        }

        if(callback != NULL)
        {
            send_event.send_event_type = FN_CALLBACK;
            send_event.send_event.client_callback_fn = callback;

            /* If we have an event queue to post the event on */
            if (send_event.send_event_type == EV_QUEUE)
            {
                if (send_event.send_event.client_ev_queue)
                {
                    status = OSQEasyPost(payload, payload_size, send_event.send_event.client_ev_queue,
                        OFS_TASK, DUMMY_TASK, event);
                }
            }
            else /* send_event->send_event_type == FN_CALLBACK */
            {
                if (send_event.send_event.client_callback_fn)
                {
                    send_event.send_event.client_callback_fn(event, payload, payload_size);
                    status = OK;
                }
            }
        }
    }

    if (status != OK)
    {
      OfsError(OFS_POST_TO_CLIENT_FAILURE);
      status = ERR_OFS_UNSPECIFIED;
    }

    return (status);
}

/*******************************************************************************
 *
 *  Function Name : OfsActionHttpCommLinkReport
 *  Description   : Send HTTP Communication Link Report Event to the client
 *                  task
 *
 *  Input Params  : payload  containing modem status
 *  Output Params : nil
 *  Changes       :
 *  Returns       : nil
 *
 ******************************************************************************/
#ifndef IOFS_NEW_INTERFACE  /* if verifier is not using new iOFS interface */
void OfsActionHttpCommLinkReport(OFS_PL_HTTP_COMM_LINK_STATUS *payload)
{
    OFS_SEND_CLIENT_EVENT send_event;
    PL_OFS_COMM_LINK_STATUS app_payload;

    /* filter MODEM_DISCONNECT_ERROR and MODEM_CONNECT_ERROR from OFS_PL_HTTP_COMM_LINK_STATUS states */
    app_payload.conx_state = payload->modem_status > MODEM_ERROR ? MODEM_ERROR : payload->modem_status;
    send_event.send_event_type = FN_CALLBACK;
    send_event.send_event.client_callback_fn = api_session.SendClientEvent;

    if (payload->modem_status == MODEM_IS_CONNECTED)
    {
        ofs_ip_if_control.running_interface = payload->ip_iface;
    }
    if(payload->client_id == NULL)
    {
        /* This means a change in communication link - like pluggin out
           of Ethernet cable. So, inform all OFS clients */
        if (ofs_ip_if_control.running_interface == payload->ip_iface)
        {
            OfsSendEventToAllClients(EV_OFS_COMM_LINK_STATUS, &app_payload, sizeof(PL_OFS_COMM_LINK_STATUS));

        }

        if (payload->ip_iface == IP_IF_ETHERNET
#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT
            || payload->ip_iface == IP_IF_EXT_PSTN
#endif
        )
        {
            if (payload->modem_status == MODEM_IS_CONNECTED)
            {
                ofs_ip_if_control.connected_if_mask |= BIT((int)payload->ip_iface);
            }
            else
            {
                ofs_ip_if_control.connected_if_mask &= (~(BIT((int)payload->ip_iface)));
            }
        }
    }
    else
    {
        send_event.send_event.client_callback_fn = payload->client_id;

        OfsSendEventToClient(&send_event, EV_OFS_COMM_LINK_STATUS, &app_payload, sizeof(PL_OFS_COMM_LINK_STATUS));
    }


    if ((payload->modem_status == MODEM_NOT_CONNECTED) ||
         (payload->modem_status == MODEM_DISCONNECT_ERROR))
    {
        if (payload->ip_iface != IP_IF_ETHERNET)
        {
            ofs_ip_if_control.running_interface = IP_IF_INVALID;
        }
        if (api_session.SendClientEvent == OfsApplCallbackFn)
        {
            appl_config.connected = FALSE;
        }
        else
        {
           /* make HTTP OFS resource available to other clients */
           api_session.SendClientEvent = NULL;
           /*
            * need to re-establish application's return path configuration, proxy
            * settings and user agent identity here
            */
        }
        ResetApplicationConfig();

    }
}
#else

void OfsActionHttpCommLinkReport(OFS_PL_HTTP_COMM_LINK_STATUS *payload)
{
    OFS_SEND_CLIENT_EVENT send_event;
    PL_OFS_COMM_LINK_STATUS app_payload;
    PL_IOFS_COMM_LINK_STATUS ver_payload; /* Internal OFS interface payload used by Verifier */

    /* filter MODEM_DISCONNECT_ERROR and MODEM_CONNECT_ERROR from OFS_PL_HTTP_COMM_LINK_STATUS states */
    app_payload.conx_state = (MODEM_CONNECTION)((ULONG)payload->modem_status > (ULONG)MODEM_ERROR ? (ULONG)MODEM_ERROR : (ULONG)payload->modem_status);
    send_event.send_event_type = FN_CALLBACK;

    if(payload->client_id == NULL)
    {
        /* This means a change in communication link - like pluggin out
           of Ethernet cable. So, inform all OFS clients */
           OfsSendEventToAllClients(EV_OFS_COMM_LINK_STATUS, &app_payload, sizeof(PL_OFS_COMM_LINK_STATUS));

        if (payload->ip_iface == IP_IF_ETHERNET
#ifdef ENABLE_JUNGO_USB_ACM_SUPPORT
            || payload->ip_iface == IP_IF_EXT_PSTN
#endif
        )
        {
            if ((ULONG)payload->modem_status == (ULONG)MODEM_IS_CONNECTED)
            {
                ofs_ip_if_control.connected_if_mask |= BIT((int)payload->ip_iface);
            }
            else
            {
                ofs_ip_if_control.connected_if_mask &= (~(BIT((int)payload->ip_iface)));
            }
        }

    }
    else
    {
        send_event.send_event.client_callback_fn = payload->client_id;
        ver_payload.conx_state = (MODEM_CONNECTION)payload->modem_status;
        ver_payload.fault = payload->fault;
        ver_payload.error_code = payload->error_code;
        OfsSendEventToClient(&send_event, EV_OFS_COMM_LINK_STATUS, &ver_payload, sizeof(PL_IOFS_COMM_LINK_STATUS));

        if ((ULONG)payload->modem_status == (ULONG)MODEM_IS_CONNECTED)
        {
            ofs_ip_if_control.running_interface = payload->ip_iface;
        }
    }

    if (((ULONG)payload->modem_status == (ULONG)MODEM_NOT_CONNECTED) ||
        (payload->fault == FAULT_DISCONNECTING) ||
        (payload->fault == FAULT_LINK_DROPPED) ||
        (payload->modem_status == MODEM_DISCONNECT_ERROR))
    {
        ofs_ip_if_control.running_interface = IP_IF_INVALID;

        if (api_session.SendClientEvent == OfsApplCallbackFn)
        {
            appl_config.connected = FALSE;
        }
        else
        {
           /* make HTTP OFS resource available to other clients */
           api_session.SendClientEvent = NULL;
           /*
            * need to re-establish application's return path configuration, proxy
            * settings and user agent identity here
            */
           ResetApplicationConfig();
        }
    }
}
#endif

/*******************************************************************************
 *
 *  Function Name : OfsActionCloseConnection
 *  Description   : Handler for OFS_EV_CLOSE_CONNECTION and
 *                  OFS_API_EV_CLOSE_CONNECTION event posted by
 *                  OFSCloseConnection and APIOfsCloseConnection.
 *
 *  Input Params  : UCOS OSSyncResponse payload, mailbox and mailbox_count
 *                  arguments
 *  Output Params : nil
 *  Changes       : nil
 *  Returns       : void but reponds via mailbox to OFSConfigReturnPath
 *
 ******************************************************************************/
void OfsActionCloseConnection(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_SYNC_RETURN return_payload;
    OFSFNCLBK client_id = *(OFSFNCLBK *)payload;
    UBYTE               client_session;

    if (client_id == NULL && (OfsIsValidClient(client_id, &client_session)!= OK))
    {
        return_payload.status = ERR_OFS_INVALID_SESSION;

        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                  "OfsActionCloseConnection",
                  "ERROR - return_payload.status = ERR_OFS_INVALID_SESSION "));
    }
    else
    {
        return_payload.status = HTTDisconnectLink((HTTPFNCLBK)client_id);
        OfsFreeAllHttpObjCacheHeadersForClient(client_id);
        FreeOfsSession(client_id);
    }

    if (return_payload.status == OK && ofs_ip_if_control.running_connections)
    {
        --ofs_ip_if_control.running_connections;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
             "OfsActionCloseConnection",
             "OfsActionCloseConnection(client 0x%X)-> %u ",
             client_id,
             return_payload.status));

    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
            0, OFS_EV_SYNC_RETURN, mailbox_count);
}


/*******************************************************************************
 *
 *  Function Name : OfsApiActionCloseConnection
 *  Description   : Handler for OFS_API_EV_CLOSE_CONNECTION event posted by
 *                  APIOfsCloseConnection.
 *
 *  Input Params  : UCOS OSSyncResponse payload, mailbox and mailbox_count
 *                  arguments
 *  Output Params : nil
 *  Changes       : nil
 *  Returns       : void but reponds via mailbox to OFSConfigReturnPath
 *
 ******************************************************************************/
void OfsApiActionCloseConnection(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_SYNC_RETURN return_payload;
    OFSFNCLBK client_id = *(OFSFNCLBK *)payload;
    UBYTE               client_session;

    if (client_id == NULL && (OfsIsValidClient(client_id, &client_session)!= OK))
    {
        return_payload.status = ERR_OFS_INVALID_SESSION;

        OFS_MSG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                  "OfsApiActionCloseConnection",
                  "ERROR - return_payload.status = ERR_OFS_INVALID_SESSION "));
    }
    else
    {
        return_payload.status = HTTDisconnectLink((HTTPFNCLBK)client_id);
        OfsFreeAllHttpObjCacheHeadersForClient(client_id);
    }

    if (return_payload.status == OK && ofs_ip_if_control.running_connections)
    {
        --ofs_ip_if_control.running_connections;
    }

    OFS_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
             "OfsApiActionCloseConnection",
             "OfsApiActionCloseConnection(client 0x%X)-> %u ",
             client_id,
             return_payload.status));

    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
            0, OFS_EV_SYNC_RETURN, mailbox_count);
}

/*******************************************************************************
 *
 *  Function Name : OFSGetReturnPathStatus
 *  Description   : General purpose function to return operating status of IP
 *                  connection of a particular client identified by client id
 *
 *  Returns       : OK
 *
 ******************************************************************************/
STATUS OFSGetReturnPathStatus(OFSFNCLBK client_id, OPER_STATUS *ip_if_status)
{
    /* initialise IP_IF_INFO return struct to all zero */
    IP_IF_INFO ip_if_info = {0, IP_IF_RS232, IP_IF_UNKNOWN};
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    IP_IF_TYPE if_type = IP_IF_ETHERNET;
    OPER_STATUS op_status_eth,op_status_wifi;
#endif

    *ip_if_status = IP_IF_UNKNOWN;
    if (client_id != NULL)
    {
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        IpIfaceInfo(&ip_if_info, if_type);
    op_status_eth = ip_if_info.operStatus;

    if_type = IP_IF_WIFI;
        IpIfaceInfo(&ip_if_info, if_type);
    op_status_wifi = ip_if_info.operStatus;

    if( op_status_eth == IP_IF_UP || op_status_wifi == IP_IF_UP)
    {
        *ip_if_status = IP_IF_UP;
    } else {
        *ip_if_status = op_status_eth;
    }
#else
        IpIfaceInfo(&ip_if_info);
    *ip_if_status = ip_if_info.operStatus;
#endif
    }

    return OK;
}

void OfsActionInferfaceAccessStatus(void *payload, OS_EVENT *mailbox, USHORT mailbox_count)
{
    OFS_PL_SYNC_RETURN      return_payload;
    OFS_PL_IF_ACCESS_STATUS *access = (OFS_PL_IF_ACCESS_STATUS *)payload;
    UBYTE                   client_session;

    if (OfsIsValidClient(access->OFSSendClientEvent, &client_session) == OK)
    {
        if((ofs_ip_if_control.connected_if_mask & BIT((int)access->if_type))==0)
        {
            return_payload.status   = OFS_IF_NOT_CONNECTED;
        }
        else
        {
            if (ofs_sessions[client_session].configured_if_mask & (BIT((int)access->if_type)))
            {
                return_payload.status   = OFS_IF_AVAILABLE;
            }
            else
            {
                return_payload.status   = OFS_IF_NOT_CONFIGURED;
            }

            switch(access->if_type)
            {
                case IP_IF_ETHERNET:
                    if (ofs_ip_if_control.running_interface != IP_IF_ETHERNET &&
                         ofs_ip_if_control.running_interface != IP_IF_INVALID)
                    {
                        return_payload.status   = OFS_IF_IN_USE;
                    }
                    break;

                case IP_IF_EXT_PSTN:
                case IP_IF_INT_PSTN:
                default:
                    if (ofs_ip_if_control.running_connections > 0)
                    {
                        return_payload.status   = OFS_IF_IN_USE;
                    }
                    break;
            }
        }
    }
    else
    {
        return_payload.status   = OFS_IF_NOT_CONFIGURED;
    }

    OSSyncResponse(&return_payload, sizeof(return_payload), mailbox, OFS_TASK,
        0, OFS_EV_SYNC_RETURN, mailbox_count);
}
#endif /* ENABLE_IP_MPF_SUPPORT */

#ifdef POWER_MGR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : OpenNetwork
 *  Description   : Re configures the Network Interface
 *
 *
 *  Returns       : None
 *
 ******************************************************************************/
void OpenNetwork(void)
{
    ResetApplicationConfig();
}
#endif /*POWER_MGR_SUPPORT*/

#else
static char dummy; /*for ST20 compiler*/
#endif /*HTTPC_USED*/

