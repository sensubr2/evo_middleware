/*****************************************************************************
 *  Copyright (c) 2002 : NDS
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS . without
 *  whose prior written permission its contents must not be published, adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :    Core Phase 3.5
 *  Task/Module Name    :    httpc
 *  File Name           :    httpsm.c
 *  Author              :    R.Mckee
 *  Creation Date       :    20/11/2002
 *
 *  Description         :    Performs the actions of the socket session state
 *                           machine during an HTTP transaction.
 *                           Functions within this module are called in
 *                           the context of the HTTPC Task.
 *
 ******************************************************************************
 *
 *  Modification History
 *  --------------------
 *  Issue    Author   Date     Time     Comment
 *
 *  $Revision:   1.7  $$Author:   SudiptoR  $$Date:   Jan 22 2007 18:55:08  $
 *
 ******************************************************************************/
#include "type.h"
#include "apitype.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"
#include "http_resp_internal.h"
#include "process_data.h"
#include "httpsm.h"
#include "httpresponseprocessor.h"
#include "httpresponseprocessor_int.h"
#include "ip_stack_type.h"

/*Latest Arm compilers version >=6, inline specifier allowed on function declarations only.
  For resolving linker errors removed inline at function definition.*/
#if (__GNUC__ >= 6)
#undef INLINE
#define INLINE 
#endif

BOOLEAN IsSecureSocketPresent(void);

extern void CreateLinuxSocketGroupObject(SOCKET_GROUP_OBJECT **socket_group_obj);
extern void DestroyLinuxSocketGroupObject(SOCKET_GROUP_OBJECT *socket_group_obj);
extern void CreateTreckSocketGroupObject(SOCKET_GROUP_OBJECT **socket_group_obj);
extern void DestroyTreckSocketGroupObject(SOCKET_GROUP_OBJECT *socket_group_obj);


extern IP_STACK_TYPE g_ip_stack_type;

static HTTP_SESSION_STATE_HANDLER http_session_state_handler []=
{
   HandleDisconnectedState,             /* DISCONNECTED */
   SendRequest,                         /* SENDING_REQUEST */
   ReadResponseData,                    /* AWAITING_RESPONSE */
   HandleObjectLengthKnownState,        /* OBJECT_LENGTH_KNOWN */
   ReadResponseToMemory,                /* READING_OBJECT */
   ReadChunkDataToHttpInternalMemory,   /* READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY*/
   ReadChunkDataToClientMemory,         /* READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY */
   HandleObjectLengthAcquiredState,     /* OBJECT_LENGTH_ACQUIRED */
   HandleIdleState                      /* IDLE */

};

void SendRequest (SOCKET_GROUP_OBJECT *sock_group_obj,
                       HTTP_SESSION *HttpSession,
                       USHORT *num_sockets_processed)
{
    SOCKET_OBJECT *socket_obj;
    SOCKET_CONNECTION_STATUS ConnectionStatus;

    socket_obj = &(HttpSession->http_socket_object.socket_obj);

    if (socket_obj->IsThisSocketWritable(sock_group_obj, socket_obj))
    {

        ConnectionStatus = socket_obj->GetSocketConnectionStatus(socket_obj);

        if(ConnectionStatus == CONNECTED)
        {
            ResetIdleTimer(HttpSession);
            HttpSession->http_socket_object.sock_connect_in_progress = FALSE;
            (*num_sockets_processed)++;
            SendHttpData(HttpSession);
        }
        else if(ConnectionStatus == CONNECTION_IN_PROGRESS)
        {
            /* Do Nothing*/
        }
        else if (ConnectionStatus == CONNECTION_REFUSED)
        {
            ResetIdleTimer(HttpSession);
            SendResultAndDispatchNextRequest(HttpSession,HTT_SOCKET_CONNECTION_ERROR);
        }
        else
        {
            ResetIdleTimer(HttpSession);
            SessionFailed(HttpSession,HTTPC_SOCKET_ERROR);
        }

    }
}


void ReadResponseData (SOCKET_GROUP_OBJECT *sock_group_obj,
        HTTP_SESSION *HttpSession,
        USHORT *num_sockets_processed)
{
    SOCKET_OBJECT *socket_obj = &(HttpSession->http_socket_object.socket_obj);

    if (socket_obj->IsThisSocketReadable(sock_group_obj, socket_obj))
    {
        ResetIdleTimer(HttpSession);
        ReadResponseFromSocket (HttpSession);
        (*num_sockets_processed)++;
    }
}

INLINE BOOLEAN IsSocketIdleTimerValid(HTTP_SOCKET_OBJECT *http_socket_object)
{
    return ((http_socket_object->socket_idle_timer > 1)? TRUE : FALSE);
}

BOOLEAN IsIdleTimerValid (HTTP_SESSION *HttpSession)
{
    return IsSocketIdleTimerValid(&(HttpSession->http_socket_object));
}
INLINE void IncrementSocketIdleTimer(HTTP_SOCKET_OBJECT *http_socket_object)
{
    http_socket_object->socket_idle_timer++;
}
void IncrementIdleTimer (HTTP_SESSION *HttpSession)
{
    IncrementSocketIdleTimer(&(HttpSession->http_socket_object));
}
INLINE void ResetSocketIdleTimer(HTTP_SOCKET_OBJECT *http_socket_object)
{
    http_socket_object->socket_idle_timer = 0;
}
INLINE void ResetIdleTimer (HTTP_SESSION *HttpSession)
{
    ResetSocketIdleTimer(&(HttpSession->http_socket_object));
}

void ReadDataToOFSMemory (HTTP_SESSION *HttpSession)
{
    AcquireDataToOFSMemory(HttpSession);
}

void ReadDataToClientMemory(HTTP_SESSION *HttpSession)
{
    if(HttpSession->resp_buff_obj.client_buffer != NULL)
    {
         AcquireDataToClientMemory(HttpSession);
    }
}

void ReadResponseToMemory (SOCKET_GROUP_OBJECT *sock_group_obj,
        HTTP_SESSION *HttpSession,
        USHORT *num_sockets_processed)
{
    SOCKET_OBJECT *socket_obj = &(HttpSession->http_socket_object.socket_obj);
    if(socket_obj->IsThisSocketReadable(sock_group_obj, socket_obj))
    {
        ResetIdleTimer(HttpSession);
        (*num_sockets_processed)++;
        HttpSession->acq_params.ReadDataToMemory(HttpSession);
    }
}

void ReadChunkDataToHttpInternalMemory (SOCKET_GROUP_OBJECT *sock_group_obj,
        HTTP_SESSION *HttpSession,
        USHORT *num_sockets_processed)
{
    SOCKET_OBJECT *socket_obj = &(HttpSession->http_socket_object.socket_obj);
    STATUS status = OK;

    if(socket_obj->IsThisSocketReadable(sock_group_obj, socket_obj))
    {
        ResetIdleTimer(HttpSession);
        (*num_sockets_processed)++;
        status = HandleFullMemAllotedAquisition(HttpSession);
        if(status != OK && status != BUFFER_EXHAUSTED  && status != BREAK_NOW)
        {
            ResetIdleTimer(HttpSession); 
            SessionFailed(HttpSession,status);
        }
    }
}

void ReadChunkDataToClientMemory (SOCKET_GROUP_OBJECT *sock_group_obj,
        HTTP_SESSION *HttpSession,
        USHORT *num_sockets_processed)
{
    SOCKET_OBJECT *socket_obj = &(HttpSession->http_socket_object.socket_obj);
    STATUS status = OK;
    
    if(socket_obj->IsThisSocketReadable(sock_group_obj, socket_obj))
    {
        ResetIdleTimer(HttpSession);
        (*num_sockets_processed)++;
        
        if (HttpSession->resp_buff_obj.client_buffer != NULL)
        {
            status = HandleChunkedMemoryAquisition(HttpSession);

            if(status != OK && status != BUFFER_EXHAUSTED)
            {
                ResetIdleTimer(HttpSession);           
                SessionFailed(HttpSession,status);
            }
        }
    }
}


STRATEGY_RET_STATUS GetMaxOfAllSocketFD_Stratergy(HTTP_SESSION *HttpSession, void* strategy_pload)
{
    MAX_SOCK_FD_PAYLOAD * strategy_input_pload = (MAX_SOCK_FD_PAYLOAD*)strategy_pload;

    GetMaxOfAllSocketFD_Handler(strategy_input_pload->sock_group_obj,
            strategy_input_pload->current_priority,
            strategy_input_pload->ret_status,HttpSession);

    return CONTINUE;

}
void GetMaxOfAllSocketFD_Handler(SOCKET_GROUP_OBJECT *sock_group_obj,
        HTTP_DOWNLOAD_PRIORITY current_priority,
        HANDLE_STATUS  *status,HTTP_SESSION *HttpSession)
{
    SOCKET_OBJECT *socket_obj = NULL;

    if(current_priority == HttpSession->http_socket_object.download_priority)
    {
        socket_obj = &(HttpSession->http_socket_object.socket_obj);
        switch (HttpSession->state)
        {
            case SENDING_REQUEST:
                socket_obj->SetThisSocketInFDSet(sock_group_obj, socket_obj, WRITE_FD);
                *status = HANDLED;
                break;

            case AWAITING_RESPONSE:
            case READING_CHUNKED_OBJECT_TO_HTTP_INT_MEMORY:
            case READING_CHUNKED_OBJECT_TO_CLIENT_MEMORY:
            case READING_OBJECT:
                socket_obj->SetThisSocketInFDSet(sock_group_obj, socket_obj, READ_FD);
                *status = HANDLED;
                break;

            default:
                break;
        }
    }
}


void GetMaxOfAllSocketFD (SOCKET_GROUP_OBJECT *sock_group_obj,
        HANDLE_STATUS *status,
        HTTP_DOWNLOAD_PRIORITY current_priority)
{
    MAX_SOCK_FD_PAYLOAD pload_max_sock_fd;

    pload_max_sock_fd.current_priority  = current_priority;
    pload_max_sock_fd.ret_status        = status;
    pload_max_sock_fd.sock_group_obj    = sock_group_obj;

    IterateThroughSocketSessionsTo(GetMaxOfAllSocketFD_Stratergy,(void*)&pload_max_sock_fd);

}

BOOLEAN IsSecureSocketPresent(void)
{
    HTTP_SESSION        *HttpSession = NULL;
    UBYTE               session_entry = 0;
    BOOLEAN             status = FALSE;

    for (session_entry = 0; session_entry < MAX_HTTP_SESSIONS; session_entry++)
    {
        HttpSession = &f_session_list[session_entry];
        if(IsHttpSecureUsed(HttpSession))
        {
            status = TRUE;
            break;
        }
    }

    return status;
}

BOOLEAN IsAnySocketReadyForReadWrite (SOCKET_GROUP_OBJECT *sock_group_obj,
        HANDLE_STATUS *handle_status,
        HTTP_DOWNLOAD_PRIORITY current_priority)
{

        GetMaxOfAllSocketFD(sock_group_obj, handle_status,  current_priority);
        
        if(sock_group_obj->IsAnySocketReadyForIO(sock_group_obj))
            return TRUE;
        else
            return FALSE;
}


void CreateSocketGroupObject(SOCKET_GROUP_OBJECT **sock_group_obj)
{

#ifdef CDI
    if(g_ip_stack_type == LinuxIPStack)
        CreateLinuxSocketGroupObject(sock_group_obj);
#ifdef CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE
    else if(g_ip_stack_type == TreckIPStack)
        CreateTreckSocketGroupObject(sock_group_obj);
#endif

#else
    if(g_ip_stack_type == TreckIPStack)
        CreateTreckSocketGroupObject(sock_group_obj);
#endif

}

void DestroySocketGroupObject(SOCKET_GROUP_OBJECT *sock_group_obj)
{

#ifdef CDI
    if(g_ip_stack_type == LinuxIPStack)
        DestroyLinuxSocketGroupObject(sock_group_obj);

#ifdef CORE_CONFIG_AMS_VIA_AVAILABLE_INTERFACE
    else if(g_ip_stack_type == TreckIPStack)
        DestroyTreckSocketGroupObject(sock_group_obj);
#endif

#else
    if(g_ip_stack_type == TreckIPStack)
        DestroyTreckSocketGroupObject(sock_group_obj);
#endif


}


/* CQ 982743 - HTTP prioritization required for Streaming and Background data */
/******************************************************************************
 *
 *  Function Name : ProcessPriorityData
 *
 *  Description   : Sockets are examined for their readiness for reading or
 *                  writing according to the SOCKET SESSION state and priority
 *                  Actions are performed dependent on this state and priority
 *                :
 *  Input Params  : current_priority
 *
 *  Output Params : none
 *  Returns       : HANDLE_STATUS
 *                  NOT_HANDLED :- If there is no psession associated with this
 *                          priority.
 *                  HANDLED :- If there was a / multiple psession with this
 *                      priority and we did a send / recieve for the same.
 *                  HANDLED_DIFFERED :- If there was a / multiple psession
 *                  with this priority and we were not able to process the
 *                  same.
 ******************************************************************************/
HANDLE_STATUS ProcessPriorityData(HTTP_DOWNLOAD_PRIORITY current_priority,
                                       BOOLEAN read_small_chunks)
{
    HANDLE_STATUS           handle_status = NOT_HANDLED;
    HTTP_SESSION            *HttpSession = NULL;
    UBYTE                   session_entry = 0;
    USHORT                  number_of_socket_processed= 0;
    SOCKET_GROUP_OBJECT     *sock_group_obj = NULL;
    HTTP_SESSION_STATE_HANDLER http_sess_handle  = NULL;

    CreateSocketGroupObject(&sock_group_obj);

    if(IsAnySocketReadyForReadWrite(sock_group_obj, &handle_status, current_priority))
    {
        /* test read and write socket descriptors */
        for (session_entry = 0; session_entry < MAX_HTTP_SESSIONS; session_entry++)
        {
            HttpSession = &f_session_list[session_entry];

            if(HttpSession->http_socket_object.download_priority == current_priority)
            {
                HttpSession->http_socket_object.read_small_chunks = read_small_chunks;
                http_sess_handle = http_session_state_handler[HttpSession->state] ;
                http_sess_handle(sock_group_obj, HttpSession, &number_of_socket_processed);
                HttpSession->http_socket_object.read_small_chunks = FALSE; /*reset back to FALSE to read large chunks of data */
            }
        }
    }

    DestroySocketGroupObject(sock_group_obj);

    /*If we are not able to process this priority socket, then better to return as differed.
      so that alteast next priority will be process with lower threshold.*/
    if((number_of_socket_processed == 0)&& (handle_status == HANDLED))
    {
        handle_status= HANDLING_DIFFERED;
    }
    return handle_status;
}

void DummyStateHandler (SOCKET_GROUP_OBJECT *sock_group_obj,
        HTTP_SESSION *HttpSession,
        USHORT *num_sockets_processed)
{
    return ;
}



