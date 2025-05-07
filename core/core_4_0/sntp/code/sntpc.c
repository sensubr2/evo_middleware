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
*  Project Name         :
*  Task/Module Name     : SNTPClient
*  File Name            : sntpc.c
*  Author               : Arjun Kumar B.
*  Originated           : Febraury 11, 2008
*
*  Description          : Implements a SNTP client according to RFC 2030.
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

/* This prevents winsock header file to be included
   from windows.h */
#if _WINDOWS

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#endif

#endif /* _WINDOWS */

/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
#include "ucos.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "sntpc.h"
#include "sntpcpor.h"
#include "sntpcint.h"
#include "sockmsgq.h"
#include "api_cmm.h"
#include "mem_obj.h"
#include "nwtype.h"
#include "nwapi.h"

#define SNTPC_MSG_Q_SIZE (25)
#define SNTP_SERVER_INDEX_BOUNDARY 256
OS_EVENT * SNTPC_EV_QUEUE = NULL;

/*Maximum size of the hostname is 255 + 1 NUL Character*/

/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
USHORT SNTPCCloseDataSocket(void);
static BOOLEAN f_sntpc_initialised = FALSE;

static void *sntpc_msg_queue[SNTPC_MSG_Q_SIZE];
/*******************************************************************************
 *
 *  Function Name : UpdateSNTPCvariable
 *  Description   : Changes the Value of f_sntpc_initialised from SntpClientTask
 *  Parameters    : [IN] BOOLEAN
 *  Changes       :
 *  Returns       : none
 ******************************************************************************/
 #ifdef ENABLE_IPV6_SUPPORT
 void UpdateSNTPCvariable(BOOLEAN value)
 {
    f_sntpc_initialised = value;
 }
 #endif

/*******************************************************************************
 *
 *  Function Name : SNTPCCloseSockets
 *  Description   : Closes SNTP sockets.
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : SNTPC_STATUS_OK on success. SNTPC_STATUS_ERROR on failure.
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
USHORT SNTPCCloseSockets(void)
{
    USHORT post_status;;
    USHORT ret_val = NOT_OK;
    ULONG ret_ev;
    SNTPC_PL_SYNC_RETURN ret_pl = {NOT_OK};

    SNTPC_MSG(("-> SNTPCCloseSockets() - Entry"));

    /* Only if SNTPC task has been created, perform : (a)SNTPC task exit (b) Its socket closure  */
    if(TRUE == f_sntpc_initialised)
    {
        /* Post the Socket closure message. Refer SntpClientTask() -> ProcessSntpcControlMsg()
           for further, on how the message SNTPC_EV_CLOSE_SOCKETS gets processed */

        post_status = OSQEasyPostSync(NULL, 0, SNTPC_EV_QUEUE, 0, 0, SNTPC_EV_CLOSE_SOCKETS, &ret_ev, &ret_pl, sizeof(ret_pl));

        if(OS_NO_ERR == post_status)
        {
            ret_val = (USHORT)ret_pl.status;
        }
    }

    SNTPC_MSG(("<- SNTPCCloseSockets() - Exit. ret_val=%d", ret_val));

    return ret_val;
}

/*******************************************************************************
 *
 *  Function Name : ResetSntpcInitialisedFlag
 *  Description   : Reset f_sntpc_initialised
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 ******************************************************************************/
void ResetSntpcInitialisedFlag(void)
{
    f_sntpc_initialised = FALSE;
}


/*******************************************************************************
 *
 *  Function Name : SNTPCCloseDataSocket
 *  Description   : Closes SNTP data and queue sockets.
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : SNTPC_STATUS_OK on success. SNTPC_STATUS_ERROR on failure.
 ******************************************************************************/
/* ULive01282138:[Power Manager] Changes to support low power (<0.5W) in passive standby mode */
USHORT SNTPCCloseDataSocket(void)
{
    int status_code;
    USHORT ret_val = NOT_OK;

    /* FD monitoring is done by socket callback task, unregister the fd before closing it */
    (void)NWSocketCallbackUnRegister(sntpc_data.sntpc_data_fd);

    /* Close the data soclet */
    status_code = sal_closesocket(sntpc_data.sntpc_data_fd);

    SNTPC_MSG(("SNTPCCloseDataSocket() - Close data socket: fd = %d status_code=%d",
                                                sntpc_data.sntpc_data_fd, status_code));
    if(SAL_INVALID_SOCKET != status_code)
    {
        /* If the socket is closed, make sure the socket descriptor is made invalid,
           to avoid its misuse in the future somewhere else */
        sntpc_data.sntpc_data_fd = SAL_INVALID_SOCKET;
        ret_val = OK;
    }

    SNTPC_MSG(("<- SNTPCCloseDataSocket() - Exit. ret_val=%d",ret_val));

    return ret_val;
}


/*******************************************************************************
 *
 *  Function Name : SNTPCInitialize
 *  Description   : Initialises SNTP Client internal data structures
 *                  Creates the SNTPC task and sockets required.
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : SNTPC_STATUS_INIT_CREATE_SOCKET_FAILURE.
 *                  SNTPC_STATUS_INIT_CREATE_MSG_QUEUE_FAILURE.
 *                  SNTPC_STATUS_INIT_CREATE_TASK_FAILURE.
 *
 ******************************************************************************/
/*CQ 875334 - [IPV6] Add IPV6 support to MHCORE*/
SNTPC_STATUS SNTPCInitialize(void)
{
    SNTPC_STATUS status = SNTPC_STATUS_OK;
    LONG ret_val = -1;

    /* The do .. while(0) construct is for avoiding
       multiple nestings of if(status) checks */
    do
    {
        /* To avoid multiple initializations */
        if(sntpc_data.time_update_sem != NULL)
        {
            SNTPC_MSG(("SNTPCInitialize() - Already initialised"));
            break;
        }

        sntpc_data.time_update_sem = sntpc_create_sem(1);

        /*
         * sntpc_data_fd will be created in SntpClientTask for IPV6 Implementation as it requires the use
         * of getaddrinfo which is a blocking call, thus avoiding the blocking of SVM task
         */

#ifdef ENABLE_IPV6_SUPPORT
        if(OK != CreateSntpcSocket())
        {
            status = SNTPC_STATUS_INIT_CREATE_SOCKET_FAILURE;

            SNTPC_ERR(("SNTPCInitialize() - Unable to create SNTP socket for IPv6"));
            break;      
        }
#else /* !ENABLE_IPV6_SUPPORT */
        sntpc_data.sntpc_data_fd = sal_socket(SAL_AF_INET,
                                              SAL_SOCK_DGRAM,
                                              SAL_IP_PROTOUDP);

        if(SAL_INVALID_SOCKET == sntpc_data.sntpc_data_fd)
        {
            status = SNTPC_STATUS_INIT_CREATE_SOCKET_FAILURE;

            SNTPC_ERR(("SNTPCInitialize() - Unable to create SNTP socket ret = %d ", ret_val));
            break;
        }
#endif /* ENABLE_IPV6_SUPPORT */

        SNTPC_MSG(("SNTPCInitialize() - SNTP Client Socket created : fd = %d", sntpc_data.sntpc_data_fd));

        SNTPC_EV_QUEUE = OSQCreate(sntpc_msg_queue, SNTPC_MSG_Q_SIZE);
        if(NULL == SNTPC_EV_QUEUE)
        {
            status = SNTPC_STATUS_INIT_CREATE_MSG_QUEUE_FAILURE;

            SNTPC_ERR(("SNTPCInitialize() - Unable to create OSQCreate = %d ", status));        
            break;
        }

        SNTPC_MSG(("SNTPCInitialize() - SNTPCInitialize OSQCreate  "));

        ret_val = sntpc_create_task(SntpClientTask);

        if(-1 == ret_val)
        {
            status = SNTPC_STATUS_INIT_CREATE_TASK_FAILURE;

            SNTPC_ERR(("SNTPCInitialize() - Unable to create task Ret = %d ", ret_val));
            break;
        }

        /* ULive01937724*/
        if(SNTPC_STATUS_OK == RegisterSocketCallback(sntpc_data.sntpc_data_fd))
        {
            f_sntpc_initialised = TRUE;
            SNTPC_MSG(("SNTPCInitialize() - SNTP Client Task successfully initialized "));          
        }
        else
        {

            status = SNTPC_STATUS_INIT_CREATE_SOCKET_FAILURE;
            SNTPC_ERR(("SNTPCInitialize() - Failed at RegisterSocketCallback() "));
            break;
        }
    }while(0);

    return status;
}
/*******************************************************************************
 *
 *  Function Name : SNTPCGetTime
 *  Description   : Gets the Time from the server and notifies
 *                  to the callback function registerd.
 *
 *  Parameters    : Input : GENERIC_SNTP_SERVER_DETAILS *server_details,
 *                          SNTPC_TIME_LISTENER_CB callback.
 *                  Output: struct tm *time.
 *
 *  Changes       :
 *  Returns       : SNTPC_STATUS_OK on success
 *                  SNTPC_STATUS_ASYNCHRONOUS
 *
 ******************************************************************************/
SNTPC_STATUS SNTPCGetTime(struct tm *local_time,
                          GENERIC_SNTP_SERVER_DETAILS *server_details,
                          SNTPC_TIME_LISTENER_CB callback)
{
    SNTPC_STATUS status = SNTPC_STATUS_ERROR;
    SNTPC_MSG_PLD *payload = NULL;
    MEMORY_OBJECT sntp_obj = {0};

    /* The do .. while(0) construct is for avoiding
       multiple nestings of if(status) checks */
    do
    {
        if(FALSE == f_sntpc_initialised)
        {
            SNTPC_ERR(("SNTPCGetTime() - f_sntpc_initialised is false[%d]", f_sntpc_initialised));        
            break;
        }

        if(NULL == local_time)
        {
            SNTPC_ERR(("SNTPCGetTime() - local_time arg is invalid"));        
            status = SNTPC_STATUS_INVALID_ARGUMENT;            
            break;        
        }
        
        if((NULL == server_details) || (NULL == callback))       
        {
            if(NULL == sntpc_data.poll_alarm_tag)
            {
                SNTPC_ERR(("SNTPCGetTime() - SNTPCStart is not yet invoked"));
                break;
            }

            GetInternalSntpTime(local_time);

            status = SNTPC_STATUS_OK;
            break;
        }

        sntp_obj.size = sizeof(SNTPC_MSG_PLD);

        if(OK == RequestMemory(&sntp_obj))
        {
            payload = (SNTPC_MSG_PLD *)sntp_obj.ptr;

            payload->get_time_pl.callback = callback;
            payload->get_time_pl.server_details = *server_details;
            payload->get_time_pl.mode = SNTP_SERVER_MODE_UNICAST;

            /* ULive01937724*/
            if(OS_NO_ERR == OSQPostPayload(SNTPC_EV_QUEUE,(ULONG)SNTPC_EV_GET_TIME,
                                           (void*)&sntp_obj, sizeof(MEMORY_OBJECT)))
            {
                status = SNTPC_STATUS_ASYNCHRONOUS;
                break;
            }
            else
            {          
                ReleaseMemory(&sntp_obj);
                status = SNTPC_STATUS_MSG_POST_FAILURE;                                             
                break;
            }
        }
    }while(0);
    
    return status;
}

/*******************************************************************************
 *
 *  Function Name : SNTPCStart
 *  Description   : Configures the SNTP Server as specified in the parameter.
 *
 *  Parameters    : Input :  SNTPC_CONFIG *sntpc_config,
 *                           SNTPC_TIME_LISTENER_CB listener_cb.
 *  Changes       :
 *  Returns       : SNTPC_STATUS_ERROR if the argument sntpc_config is NULL.
 *                  SNTPC_STATUS_ASYNCHRONOUS - if we got the time.
 *
 ******************************************************************************/
SNTPC_STATUS SNTPCStart( SNTPC_CONFIG *sntpc_config, SNTPC_TIME_LISTENER_CB listener_cb)
{
    SNTPC_STATUS status = SNTPC_STATUS_ERROR;
    SNTPC_MSG_PLD *payload = NULL;
    MEMORY_OBJECT sntp_obj = {0};


    /* The do .. while(0) construct is for avoiding
       multiple nestings of if(status) checks */
    do
    {
        if(FALSE == f_sntpc_initialised)
        {
            SNTPC_ERR(("SNTPCGetTime() - f_sntpc_initialised is false[%d]", f_sntpc_initialised));        
            break;
        }

        if(NULL == sntpc_config)
        {
            SNTPC_ERR(("SNTPCStart() - Config is NULL"));
            status = SNTPC_STATUS_INVALID_ARGUMENT;            
            break;
        }

        if(NULL == listener_cb)
        {
            SNTPC_ERR(("SNTPCStart() - Listener CB is NULL"));
            status = SNTPC_STATUS_INVALID_ARGUMENT;            
            break;
        }

        if(sntpc_data.poll_alarm_tag != NULL)
        {
            SNTPC_ERR(("SNTPCStart() - Already in progress "));
            status = SNTPC_STATUS_INVALID_ARGUMENT;            
            break;
        }
        /* ULive01937724*/

        sntp_obj.size = sizeof(SNTPC_MSG_PLD);
      
        if(OK == RequestMemory(&sntp_obj))
        {
            payload = (SNTPC_MSG_PLD *)sntp_obj.ptr;

            payload->start_pl.sntpc_config = *sntpc_config;
            payload->start_pl.listener_cb = listener_cb;

            if(OS_NO_ERR != OSQPostPayload(SNTPC_EV_QUEUE,
                                           (ULONG)SNTPC_EV_START,
                                           (void*)&sntp_obj, sizeof(MEMORY_OBJECT)))
            {
                ReleaseMemory(&sntp_obj);
                status = SNTPC_STATUS_MSG_POST_FAILURE;
                break;
            }
            else
            {
                status = SNTPC_STATUS_ASYNCHRONOUS;
                break;            
            }
        }
    }while(0);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SNTPCStop
 *  Description   : Stops the SNTP client if SNTP Client has been started.
 *                  Also clears the global sntpc data structures.
 *
 *  Parameters    : none.
 *  Changes       :
 *  Returns       : SNTPC_STATUS_OK
 *                  SNTPC_STATUS_ERROR.
 *                  SNTPC_STATUS_MSG_POST_FAILURE
 ******************************************************************************/
SNTPC_STATUS SNTPCStop(void)
{
    SNTPC_STATUS status = SNTPC_STATUS_MSG_POST_FAILURE;
    USHORT post_status;

    post_status = OSQPostPayload(SNTPC_EV_QUEUE,(ULONG)SNTPC_EV_STOP, NULL, 0);
    if(OS_NO_ERR == post_status)
    {
        SNTPC_MSG(("SNTPCStop() - Message posted successfully "));
        status = SNTPC_STATUS_ASYNCHRONOUS;
    }
    else
    {
        SNTPC_ERR(("SNTPCStop() - Message post error [%d]", post_status));
    }

    return status;
}

