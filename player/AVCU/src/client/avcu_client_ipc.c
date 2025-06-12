/*
  Copyright (c) NDS Limited 2015

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/* SYSTEM */
#include <ipc_tl_client.h>
#include <systemutil_tbx.h>

#ifdef AVCU_STANDALONE
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "avcu_wrapper.h"
#endif
#else
#include "diag_log.h"
#endif

/* AVCU */
#include "avcu_common.h"
#include "avcu_api.h"
#include "avcu_ipc_common.h"
#include "avcu_client_ipc.h"
#include "avcu.h" /* version string */

extern uint32_t gAvcuIpcSegmentId;

/* Client IPC handle */
static IPC_TL_Handle ipc_client_hdl =  IPC_TL_NULL_HANDLE;

/* Semaphore to synchronise the calling client and AVCU IPC client thread. For the API's, corresponding server API's will be
 * invoked through IPC from the calling client context (player) and the result will be received in the AVCU IPC client thread.
 * Client thread will be blocked untill the result using this semsphore. 
 */
static SYSTEMUTIL_SYNC_Sem_t	g_block_client_sem;

/* Semaphore to synchronise the message stored in global variable between the calling client thread and IPC thread */
static SYSTEMUTIL_SYNC_Sem_t   g_client_data_sem;

/* Structure the hold the sessionHandle and corresponding callback function */
typedef struct AVCU_IPC_CLIENT_INFO_Tag
{
    uint32_t sessionHandle; /* Session Handle */
    AVCU_API_SESSION_CB_FUNC callbackPtr; /* Pointer to event callback function */
    SYSTEMLOCATOR_Handle url;
}AVCU_IPC_CLIENT_INFO;

static AVCU_IPC_MESSAGE g_session_msg; /* Store the session message, shared between IPC and server thread */
static AVCU_IPC_CLIENT_INFO g_client_info[AVCU_IPC_MAX_CLIENTS]; /*Store the client information */

static SYSTEMUTIL_THR_Thread_t g_client_thread = SYSTEMUTIL_THR_INITIALIZER; /* Client thread */


/* Local function declarations */
static void *AVCU_CLIENT_Recv_Thread(void *data);
void AVCU_CLIENT_HandleMsg(uint8_t *msg, uint16_t msg_size);
void AVCU_CLIENT_InvokeCallbackFunc(AVCU_IPC_MESSAGE msg);
static SYSTEM_STATUS AVCU_CLIENT_StoreSessionDetails(uint32_t sessionHandle, AVCU_API_SESSION_CB_FUNC callback,
                                                     SYSTEMLOCATOR_Handle url_loc);
static SYSTEM_STATUS AVCU_CLIENT_RemoveSessionDetails(uint32_t sessionHandle);

/* AVCU client IPC initialisation function called from AVCU_API_Init */
SYSTEM_STATUS AVCU_CLIENT_IPC_Init(SYSTEMUTIL_CTX_Context avcu_client_sysutil_context)
{
    int fd = 0;
    SYSTEM_STATUS status;
    int i = 0;
    bool sem_client_created = false;
    bool sem_data_created = false;
    bool tbx_init_called = false;
    
    DIAG_DECLARE_FUNCTION("AVCU_CLIENT_IPC_Init");

    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU_CLIENT_IPC_Init called"));

    status = initIpcDiagSegments();
    STAT_CHECK_ABORT_REPORT_ERR(status, ("initIpcDiagSegments failed with status = 0x%x", status));

    status = SYSTEMUTIL_TBX_Init(); /* Needed for IPC_TL initialisation */
    STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_TBX_Init failed with status = 0x%x", status));
    tbx_init_called = true;

    status = IPC_TL_CLIENT_Init();
    STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_CLIENT_Init failed with status = 0x%x", status));

    status = IPC_TL_CLIENT_Open((uint8_t const *)AVCU_IPC_COMPONENT_NAME, &ipc_client_hdl, avcu_client_sysutil_context, &fd);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_CLIENT_Open failed with status = 0x%x", status));

    status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&g_client_thread, AVCU_CONFIG_FILE_NAME, "AVCU_CLIENT_THREAD");
    STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_THR_InitThreadParamFormConfigFile failed with status = 0x%x", status));

    status = AVCU_COMMON_CreateSem(&g_block_client_sem, 0);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_COMMON_CreateSem(g_block_client_sem) failed with status = 0x%x", status));

    sem_client_created = true;

    status = AVCU_COMMON_CreateSem(&g_client_data_sem, 1);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_COMMON_CreateSem(g_client_data_sem) failed with status = 0x%x", status));

    sem_data_created = true;

    status = SYSTEMUTIL_THR_Create(&g_client_thread, "AVCU_CLIENT_THREAD", AVCU_CLIENT_Recv_Thread, (void*)avcu_client_sysutil_context, avcu_client_sysutil_context);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_THR_Create failed with status = 0x%x", status));

    /* Initialise the client information array */
    for(i = 0; i < AVCU_IPC_MAX_CLIENTS; i++)
    {
        g_client_info[i].sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
    }

    DIAG_LOG_MIL(gAvcuIpcSegmentId, ("AVCU_CLIENT_IPC_Init Success!!!"));
    
   EXCEPTION_HANDLER;
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        if(ipc_client_hdl != IPC_TL_NULL_HANDLE)
        {
            (void)IPC_TL_CLIENT_Close(ipc_client_hdl);
            (void)IPC_TL_CLIENT_Term();
            if(sem_client_created == true)
            {
                (void)AVCU_COMMON_DestroySem(&g_block_client_sem);
            }
            if(sem_data_created == true)
            {
                (void)AVCU_COMMON_DestroySem(&g_client_data_sem);
            }
        }
        else
        {
            (void)IPC_TL_CLIENT_Term();
        }
        if(tbx_init_called == true)
        {
            (void)SYSTEMUTIL_TBX_Term();
        }
     }
   return status;
}

/* Called from AVCU_API_Term as a result of AVCU client shutdown. */
SYSTEM_STATUS AVCU_CLIENT_IPC_Term(void)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_CLIENT_IPC_Term");

    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU_CLIENT_IPC_Term called"));
   
    status = IPC_TL_CLIENT_Send(ipc_client_hdl, AVCU_IPC_EVENTID_DISCONNECT_REQUEST, NULL, 0);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_CLIENT_SendToSelf failed with status = 0x%x", status));

    status = SYSTEMUTIL_THR_Join(&g_client_thread, NULL);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_THR_Join failed with status = 0x%x", status));

    status = IPC_TL_CLIENT_Close(ipc_client_hdl);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_CLIENT_Close failed with status = 0x%x", status));

    ipc_client_hdl  =  IPC_TL_NULL_HANDLE;
    status = IPC_TL_CLIENT_Term();
    STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_CLIENT_Term failed with status = 0x%x", status));

    status = SYSTEMUTIL_TBX_Term();
    STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_TBX_Term failed with status = 0x%x", status));

    status = AVCU_COMMON_DestroySem(&g_block_client_sem);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_COMMON_DestroySem(g_block_client_sem) failed with status = 0x%x", status));

    status = AVCU_COMMON_DestroySem(&g_client_data_sem);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_COMMON_DestroySem(g_client_data_sem) failed with status = 0x%x", status));

    DIAG_LOG_MIL(gAvcuIpcSegmentId, ("AVCU_CLIENT_IPC_Term completed"));

    EXCEPTION_HANDLER;
    return status;
}

/* AVCU Client thread responsible for processing the request from server. */
static void *AVCU_CLIENT_Recv_Thread(void *data)
{
    uint32_t eventId = 0u;
    uint8_t* message = NULL;
    uint16_t msg_size = 0U;
    bool running = true;
    SYSTEMUTIL_CTX_Context context = (SYSTEMUTIL_CTX_Context)data;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
  
    DIAG_DECLARE_FUNCTION("AVCU_CLIENT_Recv_Thread");
    DIAG_LOG_FN_ENTRY(gAvcuIpcSegmentId);
    
    DIAG_LOG_MIL(gAvcuIpcSegmentId, ("Client thread up and running!"));
    while(running)
    {
        message = NULL;
        /* Wait for the message from server */
        status = IPC_TL_CLIENT_Receive(ipc_client_hdl, IPC_TL_WAIT_FOREVER, &message, &msg_size, &eventId);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_CLIENT_Receive failed with status = 0x%x", status));
        DIAG_LOG_INFO(gAvcuIpcSegmentId, ("Client received event id = 0x%x", eventId));
        switch(eventId)
        {
            case AVCU_IPC_EVENTID_THREAD_EXIT:
                status = AVCU_COMMON_ReleaseSem(&g_block_client_sem);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_COMMON_ReleaseSem failed with status = 0x%x", status));
                running = false;
                break;
            case AVCU_IPC_EVENTID_SESSION_MSG:
                AVCU_CLIENT_HandleMsg(message, msg_size);
                break;
            default:
                DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("Client received unexpected message type = 0x%x", eventId));
                break;
        }
        if(message != NULL)
        {
            context->freeFn(message);
        }
    }
   EXCEPTION_HANDLER;
   DIAG_LOG_FN_EXIT(gAvcuIpcSegmentId, status);
   return NULL;
 }

/* Deserialises the message from server, if needed and takes action based on the message type. */
void AVCU_CLIENT_HandleMsg(uint8_t *msg, uint16_t msg_size)
{
    AVCU_IPC_MESSAGE *session_msg = (AVCU_IPC_MESSAGE*)msg;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    SYSTEM_STATUS sem_status = AVCU_API_STATUS_OK;
    SYSTEMLOCATOR_Handle url_locator;
    uint32_t url_size = 0;

    DIAG_DECLARE_FUNCTION("AVCU_CLIENT_HandleMsg");
    DIAG_LOG_FN_ENTRY(gAvcuIpcSegmentId);

    sem_status =  AVCU_COMMON_AcquireSem(&g_client_data_sem, AVCU_COMMON_SEM_TIMEOUT_INVALID);
    if(!SYSTEM_STATUS_IS_OK(sem_status))
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("AVCU_COMMON_AcquireSem(g_client_data_sem) failed with status = 0x%x", status));
    }

    /* Copy into the global variable so that it can be accessed from the client thread as well */
    g_session_msg = *session_msg;

    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("client received session message type = 0x%x from server", g_session_msg.type));

    switch(g_session_msg.type)
    {
        case AVCU_IPC_MSG_CREATE_SESSION_REPLY:
             if(SYSTEM_STATUS_IS_OK(g_session_msg.status))
             {
                 status = SYSTEMLOCATOR_DeSerialize((uint8_t *)&(session_msg->sessionData.sessionInfo.url), &url_locator, &url_size);
                 if(!SYSTEM_STATUS_IS_OK(status))
                 {
                     DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("SYSTEMLOCATOR_DeSerialize failed with status = 0x%x", status));
                     g_session_msg.status = status;
                     g_session_msg.sessionData.sessionInfo.url = SYSTEMLOCATOR_ILLEGAL_HANDLE;
                 }
                 else
                 {
                     g_session_msg.sessionData.sessionInfo.url = url_locator;
                 }
             }
            /* Release the semaphore and this will unblock the client thread waiting for the result */
            status = AVCU_COMMON_ReleaseSem(&g_block_client_sem);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_COMMON_ReleaseSem(g_block_client_sem) failed with status = 0x%x", status));
            break;
        case AVCU_IPC_MSG_FLUSH_AUDIO_REPLY:
        case AVCU_IPC_MSG_DESTROY_SESSION_REPLY:
        case AVCU_IPC_MSG_SESSION_SEND_SAMPLES_REPLY:
		  case AVCU_IPC_MSG_UPDATE_STREAM_INFO_REPLY:	
            status = AVCU_COMMON_ReleaseSem(&g_block_client_sem);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_COMMON_ReleaseSem(g_block_client_sem) failed with status = 0x%x", status));
            break;
        case AVCU_IPC_MSG_SESSION_EVENT:
            AVCU_CLIENT_InvokeCallbackFunc(g_session_msg);
            break;
        default:
            DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("Unexpected session message from server, message type = 0x%x", g_session_msg.type));
            status = AVCU_COMMON_ReleaseSem(&g_client_data_sem);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("AVCU_COMMON_ReleaseSem(g_client_data_sem) failed with status = 0x%x", status));
            } 
            break;
    }
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT(gAvcuIpcSegmentId, status);
    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("Client IPC completed handling message type = 0x%x, status = 0x%x", g_session_msg.type, status));
    return;
}

/* This function will be invoked for AVCU client IPC thread when
 * server sends session events. This invokes the client callback
 * function with the passed events. Client registered the callback 
 * function as part of Create Session API.
 */
void AVCU_CLIENT_InvokeCallbackFunc(AVCU_IPC_MESSAGE msg)
{
    int i;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_CLIENT_InvokeCallbackFunc");
    DIAG_LOG_FN_ENTRY(gAvcuIpcSegmentId);

    for(i = 0; i < AVCU_IPC_MAX_CLIENTS; i++)
    {
        if(g_client_info[i].sessionHandle == msg.sessionHandle)
        {
            DIAG_LOG_INFO(gAvcuIpcSegmentId, ("Invoking the callback associated with Session Handle = 0x%x, event = 0x%x", msg.sessionHandle, msg.sessionData.sessionEvent));
            g_client_info[i].callbackPtr(msg.sessionHandle, msg.sessionData.sessionEvent);
            break;
        }
    }

    status = AVCU_COMMON_ReleaseSem(&g_client_data_sem);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("AVCU_COMMON_ReleaseSem(g_client_data_sem) failed with status = 0x%x", status));
    }

    if(i == AVCU_IPC_MAX_CLIENTS)         
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("ERROR: Client associated with session handle not found"));
    }
    DIAG_LOG_FN_EXIT(gAvcuIpcSegmentId, status);
}


/* Store the session handle and its callback function in global client information array */
SYSTEM_STATUS AVCU_CLIENT_StoreSessionDetails(uint32_t sessionHandle, AVCU_API_SESSION_CB_FUNC callback,
                                              SYSTEMLOCATOR_Handle url_loc)
{
    int i;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_CLIENT_StoreSessionDetails");

    for(i = 0; i < AVCU_IPC_MAX_CLIENTS; i++)
    {
        if(g_client_info[i].sessionHandle == AVCU_API_SESSION_HANDLE_ILLEGAL)
        {
            g_client_info[i].sessionHandle = sessionHandle;
            g_client_info[i].callbackPtr = callback;
            g_client_info[i].url = url_loc;
            DIAG_LOG_INFO(gAvcuIpcSegmentId, ("Storing sessionHandle = 0x%x, callbackPtr = 0x%x at array position = 0x%x", sessionHandle, callback, i));
            break;
        }
    }
    if(i == AVCU_IPC_MAX_CLIENTS)         
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("ERROR: MAX clients reached"));
        status = AVCU_API_STATUS_FAILURE;
    }

    return status;
}

/* Remove session handle and callback from global client information array, called when client closes/destroys the session. */
SYSTEM_STATUS AVCU_CLIENT_RemoveSessionDetails(uint32_t sessionHandle)
{
    int i;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_CLIENT_RemoveSessionDetails");

    for(i = 0; i < AVCU_IPC_MAX_CLIENTS; i++)
    {
        if(g_client_info[i].sessionHandle == sessionHandle)
        {
            g_client_info[i].sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
            g_client_info[i].callbackPtr = NULL;
            if (g_client_info[i].url != SYSTEMLOCATOR_ILLEGAL_HANDLE)
            {
                (void) SYSTEMLOCATOR_Delete(g_client_info[i].url);
                g_client_info[i].url = SYSTEMLOCATOR_ILLEGAL_HANDLE;
            }
            DIAG_LOG_INFO(gAvcuIpcSegmentId, ("Removing sessionHandle = 0x%x from array position = 0x%x", sessionHandle, i));
            break;
        }
    }
    if(i == AVCU_IPC_MAX_CLIENTS)
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("ERROR: Clients with sessionHandle[0x%x] not found\n"));
        status = AVCU_API_STATUS_FAILURE;
    }

    return status;
}

/* Sends message to server. Since all the messages are synchronous
 * waits for the message to complete. */
SYSTEM_STATUS AVCU_CLIENT_SendMsgToServer(AVCU_IPC_MESSAGE *msg, AVCU_API_SESSION_CB_FUNC cbListener)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    AVCU_IPC_MESSAGE tmp_msg;
   
    DIAG_DECLARE_FUNCTION("AVCU_CLIENT_SendMsgToServer");
    DIAG_LOG_FN_ENTRY(gAvcuIpcSegmentId);

    /* Validate message type */
    if( (msg->type != AVCU_IPC_MSG_CREATE_SESSION) && (msg->type != AVCU_IPC_MSG_DESTROY_SESSION) && \
	 	  (msg->type != AVCU_IPC_MSG_SESSION_SEND_SAMPLES) && (msg->type != AVCU_IPC_MSG_UPDATE_STREAM_INFO)&& (msg->type != AVCU_IPC_MSG_FLUSH_AUDIO))
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("ERROR: Unexcepted message type[0x%x], not sending to server", msg->type));
        RAISE_ABORT;
    }
    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("Sending the message[0x%x] to server", msg->type));
    status = IPC_TL_CLIENT_Send(ipc_client_hdl, AVCU_IPC_EVENTID_SESSION_MSG,  (uint8_t*)msg, sizeof(AVCU_IPC_MESSAGE));
    STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_CLIENT_Send failed with status = 0x%x", status));
    /* Wait for the reply from server */
    status = AVCU_COMMON_AcquireSem(&g_block_client_sem, AVCU_COMMON_SEM_TIMEOUT_INVALID); 
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_COMMON_AcquireSem failed with status = 0x%x", status));
    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("Received reply from server"));

    tmp_msg = g_session_msg;

    /* Release the data semaphore as message copied locally */
    status = AVCU_COMMON_ReleaseSem(&g_client_data_sem);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("AVCU_COMMON_ReleaseSem(g_client_data_sem) failed with status = 0x%x", status));
    }

    status = tmp_msg.status;
    if(SYSTEM_STATUS_IS_OK(status))
    {
        if(msg->type == AVCU_IPC_MSG_CREATE_SESSION)
        {
            status = AVCU_CLIENT_StoreSessionDetails(tmp_msg.sessionHandle, cbListener, tmp_msg.sessionData.sessionInfo.url);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CLIENT_StoreSessionDetails failed with status = 0x%x", status));
            *msg = tmp_msg;
        }
        if(msg->type == AVCU_IPC_MSG_DESTROY_SESSION)
        {
            status = AVCU_CLIENT_RemoveSessionDetails(tmp_msg.sessionHandle);
            STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_CLIENT_RemoveSessionDetails failed with status = 0x%x", status));
        }
    }

    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT(gAvcuIpcSegmentId, status);
    return status;
}   
  
