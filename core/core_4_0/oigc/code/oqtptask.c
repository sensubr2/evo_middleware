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
*  Task/Module Name    : OIG Client (OIGC)
*  File Name           : oqtptask.c
*  Author              : Prathima K
*  Originated          :
*
*  Description         :OQTP TASK Module Implementation
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifdef OQTP_USED
/*Ansi includes*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apioig.h"
#include "api_cmm.h"
#include "apiprov.h"
#include "apirtc.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "rtc.h"
#include "oqtpc.h"
#include "strlib.h"
#include "coredbg.h"
#include "coresock.h"
#include "oqtpport.h"
#include "oqtpint.h"
#ifdef POWER_MGR_SUPPORT
#include "power_mgr_interface.h"
#include "power_mgr_internal.h"
#endif

#ifdef OCT_USED
#include "provmgr.h"
#include "oct_nq.h"
#endif

/* defines */
#define OQTP_PORT   (3700)

#define MAX_DOMAIN_NAME_LENGTH  (60)

/* Data types */
extern OS_EVENT *OQTP_EV_QUEUE;
extern USHORT f_concurrent_oqtp_requests;

extern BOOLEAN g_oqtp_poll_timer_running;
extern int g_oqtp_socket_desc;

/*********** Funtion Prototype *****************/
void ActionQqtpDataPollTimerExpired(void);
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS ActionQqtpCloseSockets(void);

void ActionSendOqtpRequest(OQTP_PL_SEND_REQUEST_DATA * payload);

void ActionOqtpRequestTimeOut(void *payload);

STATUS ActionOqtpCancelRequest(USHORT *request_id);

STATUS GetServerDomainName(UBYTE *server_name, UBYTE *server_domain_name, USHORT *port_no);

/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static void RegisterOqtpCbWithPowerMgr(void);
#ifdef POWER_MGR_SUPPORT
static STATUS OqtpPowerMgrCB(POWER_STATES power_state);
#endif
static void OqtpCloseAllSockets(void);

/* External Function Prototypes */
extern int tfUnRegisterSocketCB(int sockDescr, int flags);
extern void ResetOqtpSessionDetails(USHORT request_id);


/*******************************************************************************
 *
 *  Function Name : OQTPTask
 *  Description   : OQTP task for communication with OIG server.
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void OqtpTask (void *pdata)
{
    OSMsg *msg;
    UBYTE err;
    OQTP_PL_SYNC_RETURN sync_return;

    /* synchronise all tasks */
    OSSemPend(task_sync_sem, 0, &err);

    InitialiseOqtpSessionDetails();

	/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
    RegisterOqtpCbWithPowerMgr();

    /* post to next task */
    OSSemPost(task_sync_sem);

    /* loop around in task */
    for (;;)
    {
        /* get a message from the queue */
        msg = OSQPend(OQTP_EV_QUEUE, 0, &err);

        /* check for NULL msg */
        if (msg != NULL)
        {
            switch (msg->msg_ev)
            {
                case OQTP_EV_SEND_OIG_REQUEST:
                ActionSendOqtpRequest(msg->msg_pl);
                break;

                case OQTP_EV_REQUEST_TIMEOUT:
                ActionOqtpRequestTimeOut(msg->msg_pl);
                break;


                case OQTP_EV_CANCEL_REQUEST:
                sync_return.status = ActionOqtpCancelRequest((USHORT *)msg->msg_pl);
                break;

                case OQTP_EV_POLL_TIMER:
                ActionQqtpDataPollTimerExpired();
                break;

				/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
                case OQTP_EV_CLOSE_SOCKETS:
                sync_return.status = ActionQqtpCloseSockets();
                break;

                default:
                break;
            }

        }
        if(msg->mailbox)
		{
            OSSyncResponse(&sync_return, sizeof(sync_return), msg->mailbox, OQTP_TASK, 0, OQTP_EV_SYNC_RETURN, msg->mb_count);
        }
        OSFreeMsgBuffer(msg);
    }
}


/******************************************************************
 * Function Name : RegisterOqtpCbWithPowerMgr

 * Description   : This function registers with Power manger for standby notification.

 * Parameters    : NONE

 * Returns       : NONE
*******************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static void RegisterOqtpCbWithPowerMgr(void)
{
#ifdef POWER_MGR_SUPPORT
    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "-> RegisterOqtpCbWithPowerMgr",
            "Entry"));

    /* Register with Power manger for standby notification */
    if (OK != PowerManager_CoreInternalRegisterCallback(POWER_MGR_INTERNAL_OQTP, OqtpPowerMgrCB))
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "RegisterOqtpCbWithPowerMgr",
                "PowerManager_CoreInternalRegisterCallback failed !!!"));
    }
    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "<- RegisterOqtpCbWithPowerMgr",
            "Exit"));
#endif
}

#ifdef POWER_MGR_SUPPORT
/******************************************************************
 * Function Name : OqtpPowerMgrCB
 *
 * Description   : This callback is registered with power manager for standby notifications.
 *
 *  Parameters    : power_state
 *
 * Returns       : OK if successful socket closure. Else NOT_OK.
*******************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS OqtpPowerMgrCB(POWER_STATES power_state)
{
    STATUS status = OK;

    OIG_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"-> OqtpPowerMgrCB","Entry"));

    if ((STANDBY_TO_SHUTDOWN == power_state) || (STANDBY_TO_SUSPEND == power_state))
    {
        ULONG return_event;
        OQTP_PL_SYNC_RETURN return_payload;

        status = OSQEasyPostSyncTimeout(NULL,
                                            0,
                                            OQTP_EV_QUEUE,
                                            OSGetTaskID(),
                                            OQTP_TASK,
                                            OQTP_EV_CLOSE_SOCKETS,
                                            &return_event,
                                            &return_payload,
                                            sizeof(OQTP_PL_SYNC_RETURN),
                                            OS_NO_TIMEOUT);

        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,"OqtpPowerMgrCB","Sync post status=%d",status));

        if(status == OK)
        {
            status = return_payload.status;
        }
    }

    OIG_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"<- OqtpPowerMgrCB","Exit ret_status=%d",status));

    return(status);
}
#endif


/******************************************************************
 * Function Name : ActionQqtpCloseSockets

 * Description   : This function gets called when the passive standby event is received.
                        Closing of OQTP sockets is one of the responsibilities.

 * Parameters    : NONE

 * Returns       : NONE
*******************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static STATUS ActionQqtpCloseSockets(void)
{
    OIG_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"-> ActionQqtpCloseSockets","Entry"));

    /* Close OQTP sockets */
    OqtpCloseAllSockets();

    OIG_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,"<- ActionQqtpCloseSockets","Exit"));

    return OK;
}


/******************************************************************
 * Function Name : ActionQqtpDataPollTimerExpired

 * Description   : This function gets called when the timer get expired
                   1. It does the select on the listening socket
                   2. If data is available on socket then goes and reads the
                       data
                   3. Once the read is complete, it goes and checks for any pending
                       session. If pending session is there, then resets the
                       poll timer again so that next read has to be done for that
                       session(may be session which is waiting for response or session
                       with partial data waiting for complete response).
                       If no pending session then poll timer will not be set.

 * Parameters    : NONE

 * Returns       : NONE
*******************************************************************/
void ActionQqtpDataPollTimerExpired(void)
{
    fd_set fd_read;
    int result;
    timeval select_timeout  = {0, 0}; /* secs, usecs */
    int last_err;

     OIG_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "ActionQqtpDataPollTimerExpired",
                    "socket_desc : %d ", g_oqtp_socket_desc));

    FD_ZERO(&fd_read);

    FD_SET(g_oqtp_socket_desc, &fd_read);

    g_oqtp_poll_timer_running = FALSE;

    result = select(g_oqtp_socket_desc + 1, &fd_read, (PFDSET)0, (PFDSET)0, &select_timeout);

    if (result < 0)
    {
        last_err = IpGetLastError();

        OIG_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "ActionQqtpDataPollTimerExpired",
                    "SOCKET ERROR!! select() result = %d get_last_Error: %d",
                    result, last_err));
    }
    else
    {
        if(FD_ISSET(g_oqtp_socket_desc, &fd_read))
        {
            OqtpRecvFile(g_oqtp_socket_desc);
        }
    }
    CheckPendingSessionAndStartPollTimer();
}

 /*******************************************************************************
 *
 *  Function Name : ActionSendOqtpRequest
 *  Description   : Sends the request to OIG server
 *  Parameters    : payload
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void ActionSendOqtpRequest(OQTP_PL_SEND_REQUEST_DATA * payload)
{
    UBYTE *p_request;
    UBYTE *p_server_name;
    UBYTE  p_domain_name[MAX_DOMAIN_NAME_LENGTH];
    PFHOSTENT host_entry;
    struct sockaddr_in remote_addr;
    USHORT port_no;
    USHORT status = OQTP_INTERNAL_ERROR;

    if(payload != NULL)
    {
        if(OqtpMemoryLock(payload->request_tag, (void**)&p_request) == OK)
        {
            if(OqtpMemoryLock(payload->url_tag, (void * *)&p_server_name) == OK)
            {
                OqtpSetTimeoutAndRetry(payload->server.server_info.oqtp_config.timeout,
                               payload->server.server_info.oqtp_config.retries,
                               payload->request_id);

                status = GetServerDomainName(p_server_name, p_domain_name, &port_no);

                if(status == OK)
                {
                    host_entry = gethostbyname((PFCHAR)p_domain_name);

                    if(host_entry)
                    {
                        remote_addr.sin_addr = host_entry->ip_addr.s_un.s_addr;

                        remote_addr.sin_family = AF_INET;

                        remote_addr.sin_port = htons(port_no);

                        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionSendOqtpRequest", "remote_addr: 0x%x Port_no: 0x%x",
                                                                     remote_addr.sin_addr, remote_addr.sin_port));

                        status = OqtpCreateSocket();

                        if(status == OK)
                        {
                            status = OqtpSendRequestData(p_request, payload->request_len,
                                                        (struct sockaddr *)&remote_addr,
                                                        (BYTE *)payload->response_buffer,
                                                         payload->response_len,
                                                         TM_TYPE_BINARY,
                                                         payload->request_id);

                        }

                    }
                    else
                    {
                        status = OQTP_NAME_RESOLUTION_FAILED;
                        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionSendOqtpRequest", "Name resolution failed"));
                    }
                }
                OqtpMemoryUnLock(payload->url_tag);
            }
            OqtpMemoryUnLock(payload->request_tag);
        }
    }
    else
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionSendOqtpRequest", "Request Payload is NULL"));
    }

    if(status != OK)
    {
        /* Send oqtp response status to Application */
        OqtpSendResponseStatus(status, payload->request_id, 0);
    }
}

 /*******************************************************************************
 *  Function Name : ActionOqtpRequestTimeOut
 *  Description   : Timeout Occured, resend the request to OIG
                    if max retries has not reached.
                    If max retries has reached, notify the application
                    with status as OIG_RECV_TIMEDOUT.
 *  Parameters    : payload - has timer_id
 *  Changes       : None
 *  Returns       : NONE
 *
 ******************************************************************************/
void ActionOqtpRequestTimeOut(void *payload)
{
    EV_PL_TIMER_TIMEOUT *timeout_pld = payload;
    OQTP_SESSION_DETAILS *session = NULL;
    ULONG response_len = 0;
    USHORT request_status = 0;
    struct sockaddr_in *server_addr = NULL;
#ifdef OCT_USED
    OCT_SERVER_STATE oig_server_status;
#endif

    session = GetOqtpSessionDetailsByTimerId(timeout_pld->TimerId);

    if(session != NULL)
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionOqtpRequestTimeOut",
                 "Timed Out for the request - oqtp_req_id: %d client_req_id: %d Timer_id: %d ",
                  session->oqtp_req_id, session->request_id, session->timer_id));

        session->timer_id = INVALID_TIMER_ID;

        if(OqtpGetIPStatus() != OK)
        {
            request_status = OQTP_NETWORK_CONNECTIVITY_LOST;
        }
        else if(session->num_of_retries == session->retry)
        {
            request_status = OQTP_TIMEOUT;

            server_addr = (struct sockaddr_in *)GetOQTPServerIPDetailsByRequestID(session->oqtp_req_id);
#ifdef OCT_USED
            oig_server_status = OCT_SERVER_DOWN;
            DVBSI_UpdateServerAccessInfo(OQTP_SERVER_PROTOCOL, OCT_SERVER_STATUS, (void *)&oig_server_status, (void *)server_addr);
#endif

            OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionOqtpRequestTimeOut", "ERR!!! - Max Retries Tried"));
        }
        else if (session->num_of_retries < session->retry)
        {
            if(ClearBufferAndResetOqtpConnEntries(session->oqtp_req_id) == OK)
            {
                request_status = OqtpRetrySend(session->oqtp_req_id);

                if(request_status == OK)
                {
                    session->num_of_retries++;
                }
                else
                {
                    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionOqtpRequestTimeOut", "ERR!!! - RetrySend Failed - Socket Error"));
                }
            }
            else
            {
                request_status = OQTP_TIMEOUT;
            }
        }

        if((request_status == OQTP_TIMEOUT) || (request_status == OQTP_ESOCK)
            || (request_status == OQTP_NETWORK_CONNECTIVITY_LOST) ||
               (request_status == OQTP_INTERNAL_ERROR))
        {
            if(f_concurrent_oqtp_requests > 0)
            {
                /* decrement concurrent oqtp requests counter */
                f_concurrent_oqtp_requests--;
            }



            /*remov entry from list */
            RemoveOqtpRequestFromList(session->oqtp_req_id);

            /* Send oqtp response status to Application */
            OqtpSendResponseStatus(request_status, session->oqtp_req_id, response_len);
        }
    }
    else
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionOqtpRequestTimeOut", "ERR!!!  Failed to get request id"));
    }
}

 /*******************************************************************************
 *
 *  Function Name : ActionOqtpCancelRequest
 *  Description   : Cancels the oqtp request
 *  Parameters    : request_id - to identify the request_id
 *  Changes       : None
 *  Returns       : STATUS - OK or NOT_OK
 *
 ******************************************************************************/
STATUS ActionOqtpCancelRequest(USHORT *request_id)
{
    OQTP_SESSION_DETAILS *session = NULL;
    USHORT status = NOT_OK;
    USHORT oqtp_req_id;

    OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Actioncanceloqtprequest", " for request_id;%d", *request_id));

    if(GetOqtpReqIdByClientReqId(*request_id, &oqtp_req_id) == OK)
    {
        session = GetOqtpSessionDetailsByOqtpReqId(oqtp_req_id);

        if(session != NULL)
        {
            if(session->timer_id != INVALID_TIMER_ID)
            {
                (void)TimerClearTimerEx(OQTP_TASK, session->timer_id);
                session->timer_id = INVALID_TIMER_ID;
            }

            if(f_concurrent_oqtp_requests > 0)
            {
                /* decrement concurrent oqtp requests counter */
                f_concurrent_oqtp_requests--;
            }

            if((session->request_tag != NULL) && (session->url_tag != NULL))
            {
                status = OqtpMemoryRelease(&session->request_tag);
                status = OqtpMemoryRelease(&session->url_tag);
            }

            /*Remove entry from list (oqtpconnheadptr)*/
            RemoveOqtpRequestFromList(session->oqtp_req_id);

            /* Reset oqtp session details */
            ResetOqtpSessionDetails(session->oqtp_req_id);
        }
        else
        {
            OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "Actioncanceloqtprequest", "Failed!! Request doesnt Exists: request_id;%d", *request_id));
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetServerDomainName
 *  Description   : Extract server domain name excluding the path from server name
 *
 *  Parameters    : server_name - Full Name of server including root path
 *                           Eg. oig.dbsvod:1340/SI/
 *                           server_domain_name - A fully qualified domain name
 *                           Eg. oig.dbsvod
 *  Changes       :
 *
 *  Returns       : OK or ERROR
 *
 ******************************************************************************/
STATUS GetServerDomainName(UBYTE *server_name, UBYTE *server_domain_name, USHORT *port_no)
{
    STATUS status = OK;
    UBYTE *p_str, *copy_str;

    if(server_name && server_domain_name)
    {
        if((p_str = (UBYTE *) (strstrci((const char *)server_name,"//"))) != (UBYTE *)NULL)
        {
            p_str += 2;
        }
        else
        {
            p_str = server_name;
        }
        copy_str = server_domain_name;


        if(*p_str == '/')
        {
            p_str++;
        }

        while((*p_str) && (*p_str != ':') && (*p_str != '/'))
        {
        *copy_str++ = *p_str++;
        }
        *copy_str = '\0';

        /* Store the port */
        if(p_str == NULL)
        {
            *port_no = OQTP_PORT;
        }
        else
        {
            p_str++;
            *port_no = (USHORT)atoi((char*)p_str);
        }

        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "GetServerDomainName", "server_name: %s server_domain_name : %s port_no: %d",
                                                     server_name, server_domain_name, *port_no));
    }
    else
    {
        status = NOT_OK;
    }
    return status;
}


/*******************************************************************************
 *
 *  Function Name : OqtpCloseAllSockets
 *  Description   : Closes all the sockets used by oqtp.
 *
 *  Parameters    :None
 *
 *  Returns       : None
 *
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
static void OqtpCloseAllSockets(void)
{
    OIG_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "-> OqtpCloseAllSockets", "Entry"));

    /* Close any valid socket if present */
    if (INVALID_SOCKET != g_oqtp_socket_desc)
    {
        OIG_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "OqtpCloseAllSockets", "socket_desc : %d ", g_oqtp_socket_desc));

        OqtpCloseSocket(g_oqtp_socket_desc);

        /* Make the socket invalid, to avoid any misuse of it somewhere else further */
        g_oqtp_socket_desc = INVALID_SOCKET;
    }

    OIG_MSG((CORE_SEVERITY_WARNING, INS_FILE_LINE, "<- OqtpCloseAllSockets", "Exit"));
}

#else
static char dummy = 0;
#endif

