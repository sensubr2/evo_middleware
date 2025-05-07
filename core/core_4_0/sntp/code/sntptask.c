/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :
*  Task/Module Name         : SNTPClient
*  File Name                : sntptask.c
*  Author                   : Arjun Kumar B.
*  Originated               : Febraury 11, 2008
*
*  Description              : Implements a SNTP client according to RFC 2030.
*
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.0  $$Author:   arjunb  $$Date:   Jan 04 2008 15:03:18  $
*
******************************************************************************/
#if _WINDOWS
#include <winsock2.h>
#endif /* _WINDOWS */

/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
#include "ucos.h"
#include <string.h>
#include <stdio.h>
#include "sntpc.h"
#include "sntpcpor.h"
#include "sntpcint.h"
#include "sockmsgq.h"
#include "api_cmm.h"
#include "mem_obj.h"
#include "nwtype.h"
#include "nwapi.h"

#ifdef  DISABLE_TRECK_DNS_CLIENT
#include <resolv.h>
#endif  /*  DISABLE_TRECK_DNS_CLIENT  */

SNTPC_GLOBAL_DATA sntpc_data = {0};
extern OS_EVENT * SNTPC_EV_QUEUE;
static SNTPC_SESSION_DATA sntpc_session_data[MAX_NUMBER_CUNCURRENT_SNTP_REQUESTS];
static BOOLEAN sntpc_time_updated = FALSE;

/* Not guarding this variable by DISABLE_TRECK_DNS_CLIENT, so that the same can be used
   for future enhancements without DISABLE_TRECK_DNS_CLIENT also */
static BOOLEAN f_is_sntpc_host_resolved = FALSE;


#ifndef TM_CB_RECV
#define  TM_CB_RECV 0x04
#endif

/* CQ 875334 */
#ifdef ENABLE_IPV6_SUPPORT
#define ADDRESS_BUFFER_SIZE 40
/* Maximum value of the buffer considering IPV6 address which is ((4 bytes * 8) + (7*(1":")) + NUL character)*/
extern SNTPC_CONFIG g_sntpc_config;
#endif

#ifndef SNTP_PACED_OUT_TIME_MONITORING_INTERVAL
#define SNTP_PACED_OUT_TIME_MONITORING_INTERVAL sntpc_data.sntpc_config.config.unicast.poll_interval
#endif

void Set_time_updated (BOOLEAN status);
BOOLEAN Get_time_updated (void);

SNTPC_STATUS ProcessSntpcMsgPLd(ULONG msg_ev, SNTPC_MSG_PLD *pld);

void SNTPSocketCallback(LONG socketDescriptor, UBYTE eventFlags);

/*******************************************************************************
 *
 *  Function Name : ProcessSntpcMsgPLd
 *  Description   : Invokes a function depending on the event registerd.
 *
 *  Parameters    : Input : SNTPC_MSG_PLD *msg
 *  Changes       :
 *  Returns       : SNTPC_STATUS_OK on success
 *                  -1 - Event registerd is invalied.
 *
 ******************************************************************************/
SNTPC_STATUS ProcessSntpcMsgPLd(ULONG msg_ev, SNTPC_MSG_PLD *pld)
{
    SNTPC_STATUS ret_status = SNTPC_STATUS_ERROR;

    switch(msg_ev)
    {
        case SNTPC_EV_START:
            ret_status = ProcessSNTPCEvStart(&(pld->start_pl));
            break;

        case SNTPC_EV_STOP:
            ret_status = ProcessSNTPCEvStop();
            break;

        case SNTPC_EV_ALARM_EXPIRED:
            ret_status = ProcessSNTPCEvAlarmExpired(pld->alarm_tag);
            break;

        case SNTPC_EV_GET_TIME:
            ret_status = ProcessSNTPCEvGetTime(pld);
            break;

        /* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
        case SNTPC_EV_CLOSE_SOCKETS:
            if(OK == SNTPCCloseDataSocket())
            {
                ResetSntpcInitialisedFlag();
                ret_status = SNTPC_STATUS_CLOSE_SOCKETS;
            }
            break;

        case SNTPC_EV_DATA_ARRIVED:
            ret_status = ProcessSntpcResponse(sntpc_data.sntpc_data_fd);
            break;

        default:
            break;
    }

    SNTPC_MSG(("ret_status 0x%x", ret_status));

    return ret_status;
}

/* ULive01937724*/
void SNTPSocketCallback(LONG socketDescriptor, UBYTE eventFlags)
{

    SNTPC_MSG_PLD *pl;
    SNTPC_MSG(("SNTP callback called : socket = %d\n",socketDescriptor));
    OSQPostPayload(SNTPC_EV_QUEUE,
                    (ULONG)SNTPC_EV_DATA_ARRIVED,
                    (void*)&pl,
                    sizeof(pl));

}

#ifdef ENABLE_LP64_SUPPORT
SNTPC_STATUS RegisterSocketCallback(int32_t sock)
#else
SNTPC_STATUS RegisterSocketCallback(LONG sock)
#endif /* ENABLE_LP64_SUPPORT */
{

    SNTPC_STATUS status = SNTPC_STATUS_OK;
    if((int)(NWSocketCallbackRegister (sock,(NW_SOCKET_CALLBACK_FN_PTR)SNTPSocketCallback, TM_CB_RECV)) != OK)
    {
        status = SNTPC_STATUS_ERROR;
    }
    return status;

}

#ifdef ENABLE_IPV6_SUPPORT
/*******************************************************************************
 *
 *  Function Name : CreateSntpcSocket
 *  Description   : Create socket for sntpc, do getaddrinfo to get family type
 *
 *  Parameters    : none
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS CreateSntpcSocket(void)
{
    BYTE hostname[SNTP_MAX_SERVER_ADDRESS_LEN + 1] = {0};
    BYTE port[SNTP_MAX_PORT_LEN] = {0};
    struct sal_addrinfo hint_info = {0};
    struct sal_addrinfo *res_info = NULL;
    LONG server_index = -1;
    USHORT ret_status = OK;

    /* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */

    /*875334 : For IPV6 implementation we need to know the family type before creating the socket
     *         So we use getaddrinfo. It is a blocking call,So we are doing it in SntpClienttask
     *         context so that we don't block SVMtask
     */
    do
    {

        hint_info.ai_family = SAL_AF_UNSPEC;
        hint_info.ai_protocol = SAL_IP_PROTOUDP;
        hint_info.ai_socktype = SAL_SOCK_DGRAM;

        if (SNTP_SERVER_MODE_UNICAST == g_sntpc_config.op_mode)
        {
            /*This by defalult returns 0 . May be implemented in future scope*/
            server_index = SelectBestSntpServer(g_sntpc_config.config.unicast.details, g_sntpc_config.config.unicast.num_servers, g_sntpc_config.config.unicast.server_selection_alg);

            sntpc_data.server_in_use = server_index;

            strncpy((SAL_PFCHAR)hostname,(SAL_PFCCHAR)g_sntpc_config.config.unicast.details[server_index].server_address,SNTP_MAX_SERVER_ADDRESS_LEN);

            hostname[SNTP_MAX_SERVER_ADDRESS_LEN]='\0';
            /*EdgeCase where the hostname is 255 characters */
        }
        else
        {
            SNTPC_MSG(("SntpClientTask() - Mode Not Supported"));
            UpdateSNTPCvariable(FALSE);

            ret_status = NOT_OK;
            break;
        }

        sprintf(port,"%d",SNTP_PORT);
        ret_status = sal_getaddrinfo((SAL_PFCCHAR)hostname,(SAL_PFCCHAR)port, &hint_info,&res_info);

        if (OK == ret_status)
        {
            sntpc_data.sntpc_data_fd = sal_socket(res_info->ai_family,
                                                  SAL_SOCK_DGRAM,
                                                  SAL_IP_PROTOUDP);

            if(SAL_INVALID_SOCKET == sntpc_data.sntpc_data_fd)
            {
                SNTPC_ERR(("SNTPCInitialize() - Unable to create SNTP socket "));
                UpdateSNTPCvariable(FALSE);

                ret_status = NOT_OK;
                break;
            }

            SNTPC_MSG(("SNTPCInitialize() - SNTP Client Socket created : fd = %d", sntpc_data.sntpc_data_fd));
        }
        else
        {
            SNTPC_MSG(("SNTPCInitialize() - Unable to resolve hostname and error is %d",ret_status));
            UpdateSNTPCvariable(FALSE);

            ret_status = NOT_OK;
            break;
        }
    }while(0);

    return ret_status;
}
#endif /* ENABLE_IPV6_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : SntpClientTask
 *  Description   : It is a thread which checks for messages and data on the
 *                  control queue and the data socket descriptor respectively
 *                  and processes them accordingly.
 *
 *  Parameters    : Input : void *pd
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void SntpClientTask(void *pd)
{
    OSMsg *msg = NULL;
    MEMORY_OBJECT *sntp_obj = NULL;
    SNTPC_MSG_PLD *pld = NULL;
    SNTPC_STATUS status = SNTPC_STATUS_ERROR;
    UBYTE err;
    SNTPC_PL_SYNC_RETURN ret_pl = {NOT_OK};

    while(1)
    {
        msg = OSQPend(SNTPC_EV_QUEUE, OS_NO_TIMEOUT, &err);

        if(msg)
        {
            sntp_obj = (MEMORY_OBJECT *)(msg->msg_pl);

            pld = (SNTPC_MSG_PLD *)(sntp_obj->ptr);

            status = ProcessSntpcMsgPLd(msg->msg_ev, pld);

            if(msg->mailbox)
            {
                if(SNTPC_STATUS_CLOSE_SOCKETS == status)
                {
                    ret_pl.status = OK;
                }

                (void)OSSyncResponse((void *)&ret_pl, (UBYTE)sizeof(ret_pl), (OS_EVENT *)msg->mailbox, 0, 0,
                                     (ULONG)SNTPC_EV_CLOSE_SOCKETS_RESPONSE, (USHORT)msg->mb_count);
            }

            /* SNTP object need to be deallocated for few events for which its allocated */
            switch(msg->msg_ev)
            {
                 case SNTPC_EV_START:
                 case SNTPC_EV_GET_TIME:
                 case SNTPC_EV_ALARM_EXPIRED:
                    ReleaseMemory(sntp_obj);
                    break;

                case SNTPC_EV_CLOSE_SOCKETS:
                case SNTPC_EV_DATA_ARRIVED:
                case SNTPC_EV_STOP:
                    break;

                default:
                    break;
            }
            OSFreeMsgBuffer(msg);

        }
    }
}


/*******************************************************************************
 *
 *  Function Name : ProcessSntpcResponse
 *  Description   : Extract time from the response and
 *                  notifies it to the callback function registerd.
 *
 *  Parameters    : Input : int data_fd
 *  Changes       :
 *  Returns       :     SNTPC_STATUS_OK on successfull receiving of the time.
 *                      SNTPC_STATUS_ERROR- if unable to receive the time.
 *
 ******************************************************************************/
/*CQ 875334 - [IPV6] Add IPV6 support to MHCORE*/
#ifdef ENABLE_LP64_SUPPORT
SNTPC_STATUS ProcessSntpcResponse(int32_t data_fd)
#else
SNTPC_STATUS ProcessSntpcResponse(LONG data_fd)
#endif /* ENABLE_LP64_SUPPORT */
#ifdef ENABLE_IPV6_SUPPORT
{
    LONG ret_val = 0, length;
    BYTE ip_address[ADDRESS_BUFFER_SIZE] = {0};
    SNTPC_SESSION_DATA * session_handle;
    SNTPC_STATUS status = SNTPC_STATUS_ERROR;
    SNTP_V4_HEADER_RFC_2030 packet;
    struct sal_sockaddr_storage server_details;
    struct sal_in6_addr v6_address;
    struct sal_in_addr v4_address;
    const char *return_p;

    length = sizeof(struct sal_sockaddr_storage);
    ret_val = sal_recvfrom(data_fd,
                           (char *)&packet,
                           sizeof(packet),
                           0,
                           (struct sal_sockaddr *)&server_details,
                           (SAL_PFINT)&length);

    SNTPC_MSG(("ProcessSntpcResponse() - Received data of %d bytes ",ret_val));

    if(ret_val > 0)
    {
        if (SAL_AF_INET6 == server_details.ss_family)
        {
            memcpy(&v6_address,&server_details.addr.ipv6.sin6_addr,sizeof(struct sal_in6_addr));
            return_p = sal_inet_ntop(SAL_AF_INET6,&v6_address,(SAL_PFCHAR)ip_address,ADDRESS_BUFFER_SIZE);
        }
        else
        {
            memcpy(&v4_address,&server_details.addr.ipv4.sin_addr,sizeof(struct sal_in_addr));
            return_p = sal_inet_ntop(SAL_AF_INET,&v4_address,(SAL_PFCHAR)ip_address,ADDRESS_BUFFER_SIZE);
        }

        SNTPC_MSG(("ProcessSntpcResponse() - Received responce of %d Bytes from Server %s ", ret_val, ip_address ));

        if ( (strcmp(ip_address, "\0")) && (NULL != return_p))
        {
            session_handle = GetSessionFromServerIp(ip_address);

            if(session_handle != NULL)
            {
                status = ExtractTimeFromSntpPacket(&packet, &(sntpc_data.current_time));

                (*session_handle->callback)(EV_SNTPC_TIME_UPDATE,
                                            (void *)&(sntpc_data.current_time),
                                            status);

                sntpc_cancel_alarm(session_handle->alarm_id);
                FreeSntpcSession(session_handle);
            }
            else
            {
                SNTPC_ERR(("ProcessSntpcResponse() - Unable to find the session_handle for the server"));
            }
        }
        else
        {
            SNTPC_WARN(("ProcessSntpcResponse() -Serverdetails are not provided by this protocol"));
        }

    }
    else
    {
        SNTPC_ERR(("ProcessSntpcResponse() -ERROR in receive data and the error is %d", sal_getlasterror()));
    }

    return status;
}
#else
{
    LONG ret_val = 0, length;
    BYTE *server_ip = 0, ip_address[16] = {0};
    SNTPC_SESSION_DATA * session_handle;
    SNTPC_STATUS status = SNTPC_STATUS_ERROR;
    SNTP_V4_HEADER_RFC_2030 packet;
    struct sal_in_addr in_server_details;
    struct sal_sockaddr_in sender_details;

    length = sizeof(struct sal_sockaddr);

    ret_val = sal_recvfrom(data_fd,
                           (char *)&packet,
                           sizeof(packet),
                           0,
                           (struct sal_sockaddr *)&sender_details,
                           (SAL_PFINT)&length);

    SNTPC_MSG(("ProcessSntpcResponse() - Received data of %d bytes ",ret_val));

    if(ret_val > 0)
    {
#if _WINDOWS
        in_server_details.sal_s_addr = sender_details.sin_addr;
#else
        in_server_details.s_addr = sender_details.sin_addr;
#endif /* _WINDOWS*/

        memcpy(&in_server_details, &sender_details.sin_addr, sizeof(in_server_details));

        server_ip = (BYTE*)sal_inet_ntoa(in_server_details);

        strcpy((char*)ip_address, (const char *)server_ip);

        SNTPC_MSG(("ProcessSntpcResponse() - Received responce of %d Bytes from Server %s ", ret_val, ip_address ));

        if(strcmp((const char*)ip_address, "\0"))
        {
            session_handle = GetSessionFromServerIp(ip_address);

            if(session_handle != NULL)
            {
                status = ExtractTimeFromSntpPacket(&packet, &(sntpc_data.current_time));

                (*session_handle->callback)(EV_SNTPC_TIME_UPDATE,
                                            (void *)&(sntpc_data.current_time),
                                            status);

                sntpc_cancel_alarm(session_handle->alarm_id);
                FreeSntpcSession(session_handle);
            }
            else
            {
                SNTPC_ERR(("ProcessSntpcResponse() - Unable to find the session_handle for the server"));
            }
        }
        else
        {
            SNTPC_WARN(("ProcessSntpcResponse() -Serverdetails are not provided by this protocol"));
        }

    }
    else
    {
        SNTPC_ERR(("ProcessSntpcResponse() -ERROR in receive data and the error is %d", sal_getlasterror()));
    }

    return status;
}
#endif




/*******************************************************************************
 *
 *  Function Name : ProcessSNTPCEvStart
 *  Description   : Starts the SNTP Client.
 *
 *  Parameters    : Input : SNTPC_PL_START *sntpc_config - Server details.
 *  Changes       :
 *  Returns       : SNTPC_STATUS_OK - on success.
 *                  SNTPC_STATUS_ERROR - on error.
 *
 ******************************************************************************/
SNTPC_STATUS ProcessSNTPCEvStart(SNTPC_PL_START  *sntpc_config)
{
#ifdef ENABLE_LP64_SUPPORT
    int32_t server_index = -1;
#else
    LONG server_index = -1;
#endif /* ENABLE_LP64_SUPPORT */
    SNTPC_STATUS status = SNTPC_STATUS_ERROR;
#ifdef ENABLE_LP64_SUPPORT
    int32_t delay = 0;
#else
    ULONG delay = 0;
#endif /* ENABLE_LP64_SUPPORT */

    if(sntpc_data.poll_alarm_tag != NULL)
    {
        SNTPC_ERR(("ProcessSNTPCEvStart() - Already running ..."));
    }
    else
    {
        switch(sntpc_config->sntpc_config.op_mode)
        {
            case SNTP_SERVER_MODE_UNICAST:
                SNTPC_MSG(("ProcessSNTPCEvStart() - Starting SNTPClient in unicast mode.."));

                sntpc_config->sntpc_config.config.unicast.server_selection_alg = SNTP_SSA_UNSPECIFIED;

                sntpc_data.sntpc_config = sntpc_config->sntpc_config;
                sntpc_data.listener_cb = sntpc_config->listener_cb;

                /* Default poll interval is 32 seconds */
                delay = ConvertPollIntervalToAlarmTicks(sntpc_config->sntpc_config.config.unicast.poll_interval);

                sntpc_data.poll_alarm_tag = sntpc_set_alarm(delay, IntSntpAlarmCallback);

                /* We update time internally once in 500 ms - from RTC task */
                sntpc_data.time_update_alarm = sntpc_set_alarm(NUM_OF_ALARM_TICKS_PER_500MS,
                                                               IntSntpAlarmCallback);

                server_index = SelectBestSntpServer(sntpc_config->sntpc_config.config.unicast.details, sntpc_config->sntpc_config.config.unicast.num_servers, sntpc_config->sntpc_config.config.unicast.server_selection_alg);

                sntpc_data.server_in_use = server_index;

                if(server_index >= 0)
                {
                    status = SNTPCGetTime(&(sntpc_data.current_time),
                                          &(sntpc_config->sntpc_config.config.unicast.details[server_index]),
                                          (SNTPC_TIME_LISTENER_CB)IntSntpTimeCallback);

                    if((SNTPC_STATUS_ASYNCHRONOUS == status) ||
                       (SNTPC_STATUS_OK == status))
                    {
                        status = SNTPC_STATUS_OK;

                        if(sntpc_data.listener_cb != NULL)
                            sntpc_data.listener_cb(EV_SNTPC_START_STATUS, NULL, SNTPC_STATUS_OK);
                    }
                    else
                    {
                        if(sntpc_data.listener_cb != NULL)
                            sntpc_data.listener_cb(EV_SNTPC_START_STATUS, NULL, SNTPC_STATUS_ERROR);

                        SNTPC_ERR(("ProcessSNTPCEvStart() - GetTime failed.."));
                    }
                }
                break;
            case SNTP_SERVER_MODE_ANYCAST:
            case SNTP_SERVER_MODE_MULTICAST:
            default:
                SNTPC_ERR(("ProcessSNTPCEvStart() - Invalid or unsupported mode"));
                break;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessSNTPCEvStop
 *  Description   : Stops the SNTP Client and clears the global data.
 *
 *  Parameters    : Input : none.
 *  Changes       :
 *  Returns       : SNTPC_STATUS_OK on success
 *                  -1 - on error
 *
 ******************************************************************************/
SNTPC_STATUS ProcessSNTPCEvStop(void)
{
    SNTPC_STATUS status = SNTPC_STATUS_ERROR;

    /* Check whether SNTP client has been started */
    if(sntpc_data.poll_alarm_tag != NULL)
    {
        sntpc_cancel_alarm(sntpc_data.poll_alarm_tag);
        sntpc_cancel_alarm(sntpc_data.time_update_alarm);

        sntpc_data.poll_alarm_tag = NULL;
        sntpc_data.time_update_alarm = NULL;

        if(sntpc_data.listener_cb != NULL)
            sntpc_data.listener_cb(EV_SNTPC_STOP_STATUS, NULL, SNTPC_STATUS_OK);

        sntpc_data.listener_cb = NULL;
        memset(&(sntpc_data.sntpc_config), 0, sizeof(sntpc_data.sntpc_config));

        memset(&(sntpc_data.current_time), 0 ,sizeof(sntpc_data.current_time));

        memset(&(sntpc_data.status), 0, sizeof(sntpc_data.status));

        sntpc_data.server_in_use = 0;

        status = SNTPC_STATUS_OK;
        SNTPC_MSG(("ProcessSNTPCEvStop - stoped SNTP Client"));
    }
    else
    {
        SNTPC_ERR(("SNTPCStop() - Client not yet started"));

        if(sntpc_data.listener_cb != NULL)
            sntpc_data.listener_cb(EV_SNTPC_STOP_STATUS, NULL, SNTPC_STATUS_CLIENT_NOT_STARTED);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessSNTPCEvGetTime
 *  Description   : Sends the SNTP request and registers an alarm.
 *  Parameters    : Input : SNTPC_MESSAGE *msg, message posted to the queue.
 *
 *  Changes       :
 *  Returns       :     SNTPC_STATUS_OK on success
 *                      SNTPC_STATUS_ERROR - if alarm cant be created.
 *
 ******************************************************************************/
SNTPC_STATUS ProcessSNTPCEvGetTime(SNTPC_MSG_PLD *msg)
{
    SNTPC_STATUS status = SNTPC_STATUS_OK;
    SNTPC_SESSION_DATA *session_handle;
    SNTP_V4_HEADER_RFC_2030 packet;
    void *alarm_info;
    static SNTP_SERVER_OPTIONAL_PARAMS default_values;

    session_handle = GrabSNTPSession();
    if(session_handle != NULL)
    {
        session_handle->in_use = TRUE;

        if('\0' == msg->get_time_pl.server_details.server_address[0])
        {
            SNTPC_ERR(("ProcessSNTPCEvGetTime() - Server address is NULL"));
            status = SNTPC_STATUS_ERROR;
        }

        session_handle->server_details = msg->get_time_pl.server_details;
        session_handle->callback = msg->get_time_pl.callback;

        if(TRUE == msg->get_time_pl.server_details.use_default_params)
        {
            default_values.sntp_version = SNTPC_DEFAULT_VERSION;
            default_values.sntp_server_port = SNTPC_DEFAULT_SERVER_PORT;
            default_values.sntp_client_port = SNTPC_DEFAULT_CLIENT_PORT;
            default_values.timeout = SNTPC_DEFAULT_TIMEOUT;
            default_values.retries = SNTPC_DEFAULT_RETRIES;
            msg->get_time_pl.server_details.server_params = default_values;
        }
        strcpy((char *)session_handle->server_details.server_address, (const char *)msg->get_time_pl.server_details.server_address);
        session_handle->server_details.server_params = msg->get_time_pl.server_details.server_params;
        session_handle->state = SNTPC_SESSION_STATE_REQUEST_SENT;

        CreateSntpPacket(session_handle, &packet);

        alarm_info = sntpc_set_alarm(msg->get_time_pl.server_details.server_params.timeout,
                                                    IntSntpAlarmCallback);
        if(NULL != alarm_info)
        {
            session_handle->alarm_id = alarm_info;
        }
        else
        {
            status = SNTPC_STATUS_ERROR;
        }
    }
    else
    {
        status = SNTPC_STATUS_ERROR;
    }

    return status;
}




/*******************************************************************************
 *
 *  Function Name : ProcessSNTPCEvAlarmExpired
 *  Description   : Handels the Timeout scenario.
 *
 *  Parameters    : Input :SNTPC_PL_TIMEOUT *payload, posted to the message queue.
 *
 *  Changes       :
 *  Returns       : SNTPC_STATUS_OK on success
 *                  SNTPC_STATUS_TIMEOUT- if timeout happens.
 *
 ******************************************************************************/
SNTPC_STATUS ProcessSNTPCEvAlarmExpired(void *tag)
{
    SNTPC_STATUS status = SNTPC_STATUS_OK;
    SNTPC_SESSION_DATA *session_data = 0;
    SNTP_V4_HEADER_RFC_2030 packet;
#ifdef ENABLE_LP64_SUPPORT
    int32_t server_index = -1, delay = 0;
#else
    LONG server_index = -1, delay = 0;
#endif /* ENABLE_LP64_SUPPORT */
    UBYTE err;

    if(tag == sntpc_data.poll_alarm_tag)
    {
        if(sntpc_data.status[sntpc_data.server_in_use] != SNTPC_ACTIVE)
        {
            SNTPC_MSG(("ProcessSNTPCEvAlarmExpired - select next server"));
            server_index = SelectBestSntpServer(sntpc_data.sntpc_config.config.unicast.details, sntpc_data.sntpc_config.config.unicast.num_servers, sntpc_data.sntpc_config.config.unicast.server_selection_alg);
            sntpc_data.server_in_use = server_index;
        }
        else
        {
            server_index = sntpc_data.server_in_use;
        }

        if(server_index >= 0)
        {
            /*Retrying SNTP in short intervals until time is acquired &pace out to monitor with longer intervals.*/
            BOOLEAN time_updated = Get_time_updated();
            if(time_updated){
                delay = ConvertPollIntervalToAlarmTicks(SNTP_PACED_OUT_TIME_MONITORING_INTERVAL);
            }else{
                delay = ConvertPollIntervalToAlarmTicks(sntpc_data.sntpc_config.config.unicast.poll_interval);
            }            
            SNTPC_MSG(("ProcessSNTPCEvAlarmExpired - Get time form next server"));
            sntpc_data.poll_alarm_tag = sntpc_set_alarm(delay, IntSntpAlarmCallback);
            SNTPCGetTime(&(sntpc_data.current_time),
                         &(sntpc_data.sntpc_config.config.unicast.details[server_index]),
                         (SNTPC_TIME_LISTENER_CB)IntSntpTimeCallback);
        }
    }
    else if(tag == sntpc_data.time_update_alarm)
    {
        SNTPC_MSG(("ProcessSNTPCEvAlarmExpired - Time is to be updated"));
        sntpc_sem_pend(sntpc_data.time_update_sem, 0, (int *)&err);

        sntpc_data.current_time.tm_sec += 0.5;

        sntpc_sem_post(sntpc_data.time_update_sem);

        /* We update time internally once in 500 ms - from RTC task */
        sntpc_data.time_update_alarm = sntpc_set_alarm(NUM_OF_ALARM_TICKS_PER_500MS,
                                                       IntSntpAlarmCallback);

        SNTPC_MSG(("ProcessSNTPCEvAlarmExpired - Time has updated"));

    }
    else
    {
        session_data = GetSessionFromAlarmId(tag);

        if(session_data != NULL)
        {
            SNTPC_MSG(("ProcessSNTPCEvAlarmExpired - Alarm has timedout "));

            sntpc_cancel_alarm(session_data->alarm_id);

            session_data->alarm_id = 0;

            if((--(session_data->server_details.server_params.retries)) > 0)
            {
                CreateSntpPacket((SNTPC_SESSION_DATA *)session_data, &packet);

                session_data->alarm_id = sntpc_set_alarm(session_data->server_details.server_params.timeout,
                                                        IntSntpAlarmCallback);

                SNTPC_MSG(("ProcessSNTPCEvAlarmExpired - retrying with another alarma =%d",session_data->alarm_id ));
            }
            else
            {
                /* Inform the user callback that response timed out */
                session_data->callback(EV_SNTPC_TIMED_OUT, (void *)&sntpc_data.current_time, SNTPC_STATUS_TIMEOUT);

                FreeSntpcSession(session_data);

                status = SNTPC_STATUS_TIMEOUT;

                SNTPC_ERR(("ProcessSNTPCEvAlarmExpired() - Retried and timedout "));
            }
        }
        else
        {
            SNTPC_ERR(("ProcessSNTPCEvAlarmExpired() - Unable to map alarm_id to session "));
        }
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : ProcessSntpcError
 *  Description   : Handles error scenarios...
 *
 *  Parameters    : none
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void ProcessSntpcError(void)
{
    SNTPC_MSG(("ProcessSntpError() Error receiving !!!"));
}
 /*****************************************************************************
 *Function Name : Set_time_updated
 *Description   : Sets the static variable time_updated to either TRUE or FALSE
 *
 *Parameter.....:.BOOLEAN
 *
 *Changes        :   
 *Returns        : void
 *
 ******************************************************************************/
void Set_time_updated (BOOLEAN status)
{
  sntpc_time_updated = status;
}
 /*****************************************************************************
 *Function Name : Get_time_updated
 *Description   : Gets the static variable time_updated  
 *
 *Parameter.....:...
 *
 *Changes        :   
 *Returns        : BOOLEAN
 *
 ******************************************************************************/

BOOLEAN Get_time_updated ()
{
  return sntpc_time_updated;
}


/*******************************************************************************
 *
 *  Function Name : IntSntpTimeCallback
 *  Description   : Once the timer expires the time will be notified to this.
 *
 *  Parameters    : Input : struct tm *curr_time, time from the server
 *                          SNTPC_STATUS status
 *                  Output: struct tm *time.
 *
 *  Changes       :
 *  Returns       : SNTPC_STATUS_OK on success
 *                  SNTPC_STATUS_ASYNCHRONOUS
 *
 ******************************************************************************/
SNTPC_STATUS IntSntpTimeCallback(ULONG event, struct tm *curr_time, SNTPC_STATUS status)
{
    if(status != SNTPC_STATUS_ERROR && curr_time != NULL)
    {
        UpdateInternalSntpTime(curr_time);

        if(sntpc_data.listener_cb != NULL)
            sntpc_data.listener_cb(event,(void *)curr_time,  status);
        if(status == SNTPC_STATUS_OK){
            Set_time_updated(TRUE);
        }
            
        /* Call the time callback registered */
        /* May need to use another semaphore */
    }
    else
    {
        SNTPC_MSG(("IntSntpTimeCallback() didnt got the time"));
        status = SNTPC_STATUS_TIMEOUT;
        sntpc_data.status[sntpc_data.server_in_use] = SNTPC_TIME_OUT;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : IntSntpAlarmCallback
 *  Description   : Timeout happend and this is notified to take care,
 *                  If timeout happens while waiting for the responce from the server
 *                  then checks with other server else it will notify
 *                  the time to the callback function registerd.
 *
 *  Parameters    : Input : void *tag, alarm handle.
 *
 *  Changes       :
 *  Returns       : void.
 *
******************************************************************************/
void IntSntpAlarmCallback(void *tag)
{
    SNTPC_MSG_PLD *pld = NULL;
    USHORT post_status;
    MEMORY_OBJECT sntp_obj;
    sntp_obj.size = sizeof(SNTPC_MSG_PLD);

    /* Removed the mem_status variable of type STATUS since redefinition
    error was coming for STATUS. This needs to be checked again */
    if (OK == RequestMemory(&sntp_obj))
    {
        pld = (SNTPC_MSG_PLD *)sntp_obj.ptr;

        pld->alarm_tag = tag;

        post_status = OSQPostPayload(SNTPC_EV_QUEUE,(ULONG)SNTPC_EV_ALARM_EXPIRED, (void*)&sntp_obj,sizeof(MEMORY_OBJECT));

        if(OS_NO_ERR != post_status)
        {
            SNTPC_ERR(("IntSntpAlarmCallback() - Message Post Failure"));
            ReleaseMemory(&sntp_obj);
        }
    }
    else
    {
        SNTPC_ERR(("IntSntpAlarmCallback() - Request Memory failed"));
    }
}

/*******************************************************************************
 *
 *  Function Name : GrabSNTPSession
 *  Description   : Identefies the free session
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       :     returns the base address of the free session.
 *
 ******************************************************************************/
SNTPC_SESSION_DATA *GrabSNTPSession(void)
{
    LONG i;
    SNTPC_SESSION_DATA *session_id = 0;

    for(i = 0; (i < MAX_NUMBER_CUNCURRENT_SNTP_REQUESTS); i++)
    {
        if(sntpc_session_data[i].in_use == FALSE)
        {
            break;
        }
    }

    if(i < MAX_NUMBER_CUNCURRENT_SNTP_REQUESTS)
    {
        session_id = &sntpc_session_data[i];
    }

    return session_id;
}

/*******************************************************************************
 *
 *  Function Name : FreeSntpcSession
 *  Description   : Frees the session depending on the handel received.
 *
 *  Parameters    : Input : SNTPC_SESSION_DATA * session_handle
 *
 *  Changes       :
 *  Returns       : void.
 *
 ******************************************************************************/
void FreeSntpcSession(SNTPC_SESSION_DATA * session_handle)
{
    if(NULL == session_handle)
    {
        SNTPC_ERR(("FreeSntpcSession() - Invalied argument %d", session_handle));
    }
    else
    {
        memset(session_handle, 0, sizeof(SNTPC_SESSION_DATA));
        session_handle->in_use = FALSE;
    }
}

/*******************************************************************************
 *
 *  Function Name : GetSessionFromServerIp
 *  Description   : Gets the session for the server given it's IP.
 *
 *  Parameters    : Input : char *server_ip
 *
 *  Changes       :
 *  Returns       : session on success
 *                  NULL - if error occurs.
 *
 ******************************************************************************/
SNTPC_SESSION_DATA* GetSessionFromServerIp(BYTE *server_ip)
#ifdef ENABLE_IPV6_SUPPORT
{
    LONG i;
    const char *p;
    SNTPC_SESSION_DATA *session_handle = NULL;
    BYTE server_address[ADDRESS_BUFFER_SIZE] = {0};
    USHORT family;

    for(i = 0; ((i < MAX_NUMBER_CUNCURRENT_SNTP_REQUESTS) && (sntpc_session_data[i].in_use == TRUE)); i++)
    {
        family = sntpc_session_data[i].resolved_addr.type;
        if (SAL_AF_INET6 == family)
        {
            p = sal_inet_ntop(SAL_AF_INET6,&(sntpc_session_data[i].resolved_addr.addr.v6_addr),(SAL_PFCHAR)server_address,ADDRESS_BUFFER_SIZE);
        }
        else
        {
            p = sal_inet_ntop(SAL_AF_INET,&(sntpc_session_data[i].resolved_addr.addr.v4_addr),(SAL_PFCHAR)server_address,ADDRESS_BUFFER_SIZE);
        }
        if ( (NULL!= p) && (0 == strncmp((SAL_PFCHAR)server_ip,(SAL_PFCCHAR)server_address,ADDRESS_BUFFER_SIZE)) )
        {
            session_handle = &sntpc_session_data[i];
            break;
        }
    }
    return session_handle;
}
#else
{
    LONG i;
    char *p;
    SNTPC_SESSION_DATA *session_handle = NULL;
    struct sal_in_addr in_server_addr;
    struct sal_hostentext *server_details;

    for(i = 0; ((i < MAX_NUMBER_CUNCURRENT_SNTP_REQUESTS) && (sntpc_session_data[i].in_use == TRUE)); i++)
    {
        if(NULL != (server_details = sal_gethostbyname(sntpc_session_data[i].server_details.server_address)))
        {
            memcpy(&in_server_addr, &(server_details->ip_addr.s_un.s_addr), sizeof(in_server_addr));
            p = sal_inet_ntoa(in_server_addr);
            if( 0 == strcmp((const char *)p, (const char*)server_ip))
            {
                session_handle = &sntpc_session_data[i];
                break;
            }
        }
    }

    return session_handle;
}
#endif
/*******************************************************************************
 *
 *  Function Name : GetSessionFromAlarmId
 *  Description   : Gets the session from the alarm handler.
 *
 *  Parameters    : Input : void *alarm_id
 *
 *  Changes       :
 *  Returns       : session on success
 *                  NULL - if error occurs.
 *
 ******************************************************************************/
SNTPC_SESSION_DATA *GetSessionFromAlarmId(void *alarm_id)
{
    LONG i;
    SNTPC_SESSION_DATA *session_handle = NULL;

    for(i=0; ((i < MAX_NUMBER_CUNCURRENT_SNTP_REQUESTS) && (sntpc_session_data[i].in_use == TRUE)); i++)
    {
        if(alarm_id == sntpc_session_data[i].alarm_id)
        {
            session_handle = &sntpc_session_data[i];
            break;
        }
    }
    return session_handle;
}

/*******************************************************************************
 *
 *  Function Name : ExtractTimeFromSntpPacket
 *  Description   : Extract the time from the responce received from the server.
 *
 *  Parameters    : Input : SNTP_V4_HEADER_RFC_2030 *packet, responce from the server.
 *                  Output: struct tm *t
 *
 *  Changes       :
 *  Returns       :     SNTPC_STATUS_OK on success
 *
 ******************************************************************************/
SNTPC_STATUS ExtractTimeFromSntpPacket(SNTP_V4_HEADER_RFC_2030 *packet, struct tm *t)
{
    ULONG perfect_time;
    struct tm local_time;
    struct tm *tt;
    time_t t2;
    SNTPC_STATUS status = SNTPC_STATUS_OK;
    packet->transmit_timestamp_0 = sal_ntohl(packet->transmit_timestamp_0);
    packet->root_delay = sal_ntohl(packet->root_delay);
    packet->root_dispersion = sal_ntohl(packet->root_dispersion);
    perfect_time = packet->transmit_timestamp_0 + (packet->root_dispersion>>16) + ((packet->root_delay>>16));

    t2 = (LONG)(perfect_time - SECONDS_SINCE_1900_TO_1970);
    tt = gmtime(&t2);

    local_time = *tt;

    memcpy(t, gmtime(&t2), sizeof(struct tm));

    if(t != NULL)
    {
        SNTPC_MSG(("\n ExtractTimeFromSntpPacket() -TIME IN YYYY:MM:DD - HH:MM:SS is  %4d:%2d:%2d - %2d:%2d:%2d \n ", (1900 + (t->tm_year)), t->tm_mon + 1, t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec));
    }
    else
    {
        status = SNTPC_STATUS_ERROR;
    }

    return  status;
}

/*******************************************************************************
 *
 *  Function Name : CreateSntpPacket
 *  Description   : Initialises the packet to be sent( i.e request)
 *
 *  Parameters    : Input : SNTPC_SESSION_DATA *payload, request info
 *                  Output: SNTP_V4_HEADER_RFC_2030 *packet, responce is received into
 *
 *  Changes       :
 *  Returns       :     SNTPC_STATUS_OK on success
 *                      SNTPC_STATUS_ASYNCHRONOUS - Control message is posted to the SNTP Queue.
 *
 ******************************************************************************/
SNTPC_STATUS CreateSntpPacket(SNTPC_SESSION_DATA *payload, SNTP_V4_HEADER_RFC_2030 *packet)
#ifdef ENABLE_IPV6_SUPPORT
{
    LONG ret_val;
    UBYTE li_vn_mode = 0;
    SNTPC_STATUS status = SNTPC_STATUS_ERROR;
    struct sal_addrinfo hint_info = {0};
    struct sal_addrinfo *res_info = NULL;
    USHORT ret_status = 0;

    BYTE port[SNTP_MAX_PORT_LEN] = {0};
    memset(packet, 0, sizeof(SNTP_V4_HEADER_RFC_2030));

    switch(payload->server_details.server_params.sntp_version)
    {
        case SNTP_V_3:
            li_vn_mode = 3; /* FIX ME !!!! */
            break;
        case SNTP_V_4:
            li_vn_mode = 4;
            break;
        default:
            break;
    }

    /* FIX ME !!! */
    li_vn_mode = ((UBYTE)(li_vn_mode << 3)) | 0x03; /* BY default Unicast mode */
    packet->li_vn_mode = li_vn_mode;
    packet->transmit_timestamp_0 = SECONDS_SINCE_1900_TO_1970; /* Some default value for the time being. */

    hint_info.ai_family = SAL_AF_UNSPEC;
    hint_info.ai_socktype = SAL_SOCK_DGRAM;

    sprintf(port,"%d",SNTP_PORT);
    ret_status = sal_getaddrinfo((SAL_PFCCHAR)payload->server_details.server_address,(SAL_PFCCHAR)port,&hint_info,&res_info);

    if(0 == ret_status)
    {
        /* As we send the request using UDP,we just send to the first address which the hostname
         * resolves
         * The address is cached so that when we check for the appropriate sntp session we dont need to resolve the
         * hostname again
         */
        payload->resolved_addr.type = res_info->ai_family;
        if (SAL_AF_INET6 == res_info->ai_family)
        {
            memcpy(&(payload->resolved_addr.addr.v6_addr),&(((SAL_PSOCKADDR_IN6)(res_info->ai_addr))->sin6_addr),res_info->ai_addrlen);
        }
        else
        {
            memcpy(&(payload->resolved_addr.addr.v4_addr),&(((SAL_PSOCKADDR_IN)(res_info->ai_addr))->sin_addr),res_info->ai_addrlen);
        }

        ret_val = sal_sendto(sntpc_data.sntpc_data_fd,
                             (BYTE *)packet,
                             sizeof(SNTP_V4_HEADER_RFC_2030),
                             0,
                             (SAL_PCSOCKADDR)res_info->ai_addr,
                             res_info->ai_addrlen);
        if(ret_val < 1)
        {
            SNTPC_ERR(("CreateSntpPacket() Sendto error is %d \n", sal_getlasterror()));
        }
        else
        {
            SNTPC_MSG(("CreateSntpPacket() - Sent %d bytes to the server ", ret_val));
            status = SNTPC_STATUS_OK;
        }
    }
    else
    {
        SNTPC_ERR(("CreateSntpPacket() - Unable to resolve server name!!!"));
    }

    return status;
}
#else
{
    LONG ret_val;
    UBYTE li_vn_mode = 0;
    SNTPC_STATUS status = SNTPC_STATUS_ERROR;
    struct sal_sockaddr_in server_address;
    struct sal_hostentext *server_details;
    memset(packet, 0, sizeof(SNTP_V4_HEADER_RFC_2030));

    switch(payload->server_details.server_params.sntp_version)
    {
        case SNTP_V_3:
            li_vn_mode = 3; /* FIX ME !!!! */
            break;
        case SNTP_V_4:
            li_vn_mode = 4;
            break;
        default:
            break;
    }

    /* FIX ME !!! */
    li_vn_mode = ((UBYTE)(li_vn_mode << 3)) | 0x03; /* BY default Unicast mode */
    packet->li_vn_mode = li_vn_mode;
    packet->transmit_timestamp_0 = SECONDS_SINCE_1900_TO_1970; /* Some default value for the time being. */
    server_address.sin_family = SAL_AF_INET;

    /* For Linux based gethostbyname() invoking of res_init() will ensure that 
       gethostbyname() will use the latest file of /etc/resolv.conf for address resolution */
#ifdef  DISABLE_TRECK_DNS_CLIENT
    if (FALSE == f_is_sntpc_host_resolved)
    {
        ret_val = res_init();
        SNTPC_MSG(("CreateSntpPacket() return value of res_init is %d ", ret_val));
    }
#endif  /*  DISABLE_TRECK_DNS_CLIENT  */

    server_details = sal_gethostbyname(payload->server_details.server_address);
    if(NULL != server_details )
    {
        f_is_sntpc_host_resolved = TRUE;
        memcpy(&(server_address.sin_addr),&(server_details->ip_addr.s_un), sizeof(server_address.sin_addr));
        server_address.sin_port = sal_htons((USHORT)123);

        ret_val = sal_sendto(sntpc_data.sntpc_data_fd,
                             (const char *)packet,
                             sizeof(SNTP_V4_HEADER_RFC_2030),
                             0,
                             (SAL_PCSOCKADDR)&server_address,
                             sizeof(server_address));
        if(ret_val < 1)
        {
            SNTPC_ERR(("CreateSntpPacket() Sendto error is %d \n", sal_getlasterror()));
        }
        else
        {
            SNTPC_MSG(("CreateSntpPacket() - Sent %d bytes to the server ", ret_val));
            status = SNTPC_STATUS_OK;
        }
    }
    else
    {
        f_is_sntpc_host_resolved = FALSE;
        SNTPC_ERR(("CreateSntpPacket() - Unable to resolve server name!!!"));
    }

    return status;
}
#endif
/*******************************************************************************
 *
 *  Function Name : SelectBestSntpServer
 *  Description   : Selects the best server among the given depending on the parameters
 *                  like network delya and load on the server.
 *
 *  Parameters    : Input : GENERIC_SNTP_SERVER_DETAILS *server_details list of servers
 *
 *
 *  Changes       :
 *  Returns       :     index of the best server among the given list.
 *
 ******************************************************************************/
LONG SelectBestSntpServer(GENERIC_SNTP_SERVER_DETAILS *server_details,
                                 UBYTE num_of_servers,
                                 SNTP_SERVER_SELECTION_ALGORITHM ssa)
{
    /* Currently we don't select the server, based on any algorithm.
       So, choosing the first server in the order supplied */
    return (LONG)0;
}

/*******************************************************************************
 *
 *  Function Name : UpdateInternalSntpTime
 *  Description   : Updates the global time with the the time it receives
 *                  from the server.

 *  Parameters    : Input : struct tm *curr_time, time received from the server.
 *
 *  Changes       :
 *  Returns       : void.
 *
 ******************************************************************************/
void UpdateInternalSntpTime(struct tm *curr_time)
{
    UBYTE err;

    sntpc_sem_pend(sntpc_data.time_update_sem,  0, (int *)&err);

    sntpc_data.current_time = *curr_time;

    sntpc_sem_post(sntpc_data.time_update_sem);

    SNTPC_MSG(("\n UpdateInternalSntpTime() - TIME IS YYYY:MM:DD - HH:MM:SS is  %4d:%2d:%2d - %2d:%2d:%2d \n ",
                        (1900 + (sntpc_data.current_time.tm_year)),
                        sntpc_data.current_time.tm_mon + 1,
                        sntpc_data.current_time.tm_mday,
                        sntpc_data.current_time.tm_hour,
                        sntpc_data.current_time.tm_min,
                        sntpc_data.current_time.tm_sec));
}

/*******************************************************************************
 *
 *  Function Name : GetInternalSntpTime
 *  Description   : Gets the most recently updated SNTP time.

 *  Parameters    : Input : struct tm *curr_time, time received from the server.
 *
 *  Changes       :
 *  Returns       : void.
 *
 ******************************************************************************/
void GetInternalSntpTime(struct tm *curr_time)
{
    UBYTE err;

    sntpc_sem_pend(sntpc_data.time_update_sem,  0, (int *)&err);

    *curr_time = sntpc_data.current_time;

    sntpc_sem_post(sntpc_data.time_update_sem);

    SNTPC_MSG(("\n GetInternalSntpTime()- TIME IS YYYY:MM:DD - HH:MM:SS is  %4d:%2d:%2d - %2d:%2d:%2d \n ",
                        (1900 + (sntpc_data.current_time.tm_year)),
                        sntpc_data.current_time.tm_mon + 1,
                        sntpc_data.current_time.tm_mday,
                        sntpc_data.current_time.tm_hour,
                        sntpc_data.current_time.tm_min,
                        sntpc_data.current_time.tm_sec));
}

/*******************************************************************************
 *
 *  Function Name : ConvertPollIntervalToAlarmTicks
 *  Description   : Converts the poll interval in seconds to the
 *                  to alarm ticks, 1 tick having a resolution of 20 ms.
 *
 *  Parameters    : Input : SNTP_SERVER_POLL_INTERVAL
 *  Changes       :
 *  Returns       : Alarm Ticks.
 *
 ******************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
uint32_t ConvertPollIntervalToAlarmTicks(SNTP_SERVER_POLL_INTERVAL interval_in_sec)
{
    uint32_t delay;

#else
ULONG ConvertPollIntervalToAlarmTicks(SNTP_SERVER_POLL_INTERVAL interval_in_sec)
{
    ULONG delay;
#endif /* ENABLE_LP64_SUPPORT */

    /* Convert seconds into alarm ticks.
       1 Alarm Tick = 20 ms
    */
    switch(interval_in_sec)
    {
        case _8_SECONDS:
            delay = (8 * 50);
            break;
        case _16_SECONDS:
            delay = (16 * 50);
            break;
        case _32_SECONDS:
            delay = (32 * 50);
            break;
        case _64_SECONDS:
            delay = (64 * 50);
            break;
        case _128_SECONDS:
            delay = (128 * 50);
            break;
        case _10_MINUTES:
            delay = (10 * 3000);
            break;
        default:
            delay = (32 * 50); /* 32 seconds is considered the default delay */
            break;
    }

    return delay;
}


