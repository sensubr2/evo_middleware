/*
Copyright (c) NDS Limited 2015

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

/* SYSTEM */
#include <ipc_tl_server.h>
#include <ipc_common.h>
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
#include "avcu_mem.h"
#include "avcu_api.h"
#include "avcu_server_ipc.h"
#include "avcu_ipc_common.h"
#include "avcu.h" /* version string */

#define AVCU_SVR_IPC_INVALID_IPC_ID 0u /* Invalid IPC client Id; */

/* Structure to store the clientId and corresponding sessionHandle */
typedef struct AVCU_SVR_CLIENT_INFO_Tag
{
     uint8_t clientId;
     uint32_t sessionHandle;
}AVCU_SVR_CLIENT_INFO;

static IPC_TL_Handle ipc_server_hdl = IPC_TL_NULL_HANDLE; /* AVCU server IPC handle */
static SYSTEMUTIL_CTX_Context g_avcu_svr_systemutil_ctx; /* AVCU server IPC thread context */
static SYSTEMUTIL_THR_Thread_t g_avcu_server_thread; /* AVCU server IPC thread */
static uint8_t *g_avcu_server_msg_data; /* Pointer to hold serialised server message that will be sent to client */

extern uint32_t gAvcuIpcSegmentId;

static AVCU_SVR_CLIENT_INFO g_svr_clientInfo[AVCU_IPC_MAX_CLIENTS]; /* Array to hold the client ids, currently only one client */
static SYSTEMUTIL_THR_Mutex_t g_svr_data_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* Local function declarations */
static void *AVCU_SVR_Recv_Thread(void *data); /* Thread to receive message from client */
static void AVCU_SVR_HandleMsg(IPC_ConnectionHandle clientId, const uint8_t *message, uint16_t msg_size);
void AVCU_SVR_SessionCallbackListener(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event);

static SYSTEM_STATUS AVCU_SVR_SendMsgToClient(IPC_ConnectionHandle clientId, AVCU_IPC_MESSAGE_TYPE msg_type, AVCU_IPC_MESSAGE replyMsg);


static SYSTEM_STATUS AVCU_SVR_RemoveClientId(uint8_t clientId);
static SYSTEM_STATUS AVCU_SVR_StoreClientId(uint8_t clientId);
static SYSTEM_STATUS AVCU_SVR_GetClientIdFromSessionHandle(uint32_t sessionHandle, uint8_t *clientId);
static SYSTEM_STATUS AVCU_SVR_StoreClientSessionHandle(uint8_t clientId, uint32_t sessionHandle);
static SYSTEM_STATUS AVCU_SVR_RemoveClientSessionHandle(uint32_t sessionHandle);
static bool AVCU_SVR_FindClientId(uint8_t clientId);

static SYSTEM_STATUS AVCU_SVR_MEM_Free(void *ptr);
static void *AVCU_SVR_MEM_Malloc(uint32_t size);
static int AVCU_SVR_PrintMsg(char *msg);
static int AVCU_SVR_PrintError(char *msg);

/* This function is called from AVCU_SVR_Init.
 * It is responsible for all the initialisation needed for server IPC communication 
 */
SYSTEM_STATUS AVCU_SVR_IPC_Init(void)
{
    SYSTEM_STATUS status;
    int fd = 0;
    int i = 0;
    int msg_size = 0;

    DIAG_DECLARE_FUNCTION("AVCU_SVR_IPC_Init");

    DIAG_LOG_INFO(gAvcuSegmentId, ("AVCU_SVR_IPC_Init called"));

    status = initIpcDiagSegments();
    STAT_CHECK_ABORT_REPORT_ERR(status, ("initIpcDiagSegments failed with status = 0x%x", status));

    status = SYSTEMUTIL_THR_Init();
    STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_THR_Init failed with status = 0x%x", status));

    status = SYSTEMUTIL_TBX_Init(); /* Needed for IPC_TL_Server_Init */
    STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_TBX_Init failed with status = 0x%x", status));
	
    status = SYSTEMUTIL_CTX_ContextCreate(&g_avcu_svr_systemutil_ctx, AVCU_SVR_MEM_Malloc, AVCU_SVR_MEM_Free, AVCU_SVR_PrintMsg, AVCU_SVR_PrintError);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_CTX_ContextCreate failed with status = 0x%x", status));

    status = IPC_TL_SERVER_Init();
    STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_SERVER_Init failed with status = 0x%x", status));

    status = IPC_TL_SERVER_Create((uint8_t const*)AVCU_IPC_COMPONENT_NAME,  &ipc_server_hdl, g_avcu_svr_systemutil_ctx, (uint8_t const*)AVCU_CONFIG_FILE_NAME, &fd);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_SERVER_Create failed with status = 0x%x", status));

    status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&g_avcu_server_thread, AVCU_CONFIG_FILE_NAME, "AVCU_SERVER_THREAD");
    STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed with status = 0x%x", status));

    status = SYSTEMUTIL_THR_Create(&g_avcu_server_thread, "AVCU_SERVER_THREAD", AVCU_SVR_Recv_Thread, NULL, g_avcu_svr_systemutil_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_THR_create failed with status = 0x%x", status));

    /* Initialise the global structure */
    for(i = 0; i < AVCU_IPC_MAX_CLIENTS; i++)
    {
       g_svr_clientInfo[i].clientId = AVCU_SVR_IPC_INVALID_IPC_ID;
       g_svr_clientInfo[i].sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
    }
    msg_size = SYSTEMLOCATOR_MAX_SIZE_FILE + sizeof(AVCU_IPC_MESSAGE);  /* Includes the size of the message and serialised systemlocator size */
    g_avcu_server_msg_data = AVCU_MEM_malloc(msg_size); /* Allocate max memory needed for session meessage */
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_MEM_malloc failed to allocate memory, size = 0x%x", msg_size));

    DIAG_LOG_MIL(gAvcuIpcSegmentId, ("AVCU_SVR_IPC_Init Completed"));
   	
    EXCEPTION_HANDLER;
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        if(g_avcu_server_msg_data != NULL)
        {
            AVCU_MEM_free(g_avcu_server_msg_data);
            g_avcu_server_msg_data = NULL;
        }
        if(ipc_server_hdl != IPC_TL_NULL_HANDLE)
        {
            (void)IPC_TL_SERVER_Terminate(ipc_server_hdl);
            (void)IPC_TL_SERVER_Term();
            (void)SYSTEMUTIL_CTX_ContextDestroy(g_avcu_svr_systemutil_ctx);
        }
        (void)SYSTEMUTIL_TBX_Term();
        (void)SYSTEMUTIL_THR_Term();
    }
    else
    {
        status = AVCU_API_STATUS_OK;
    }    
    return status;
}
		
/* This function is called from AVCU_API_Term as a result of AVCU server shutdown. */
SYSTEM_STATUS AVCU_SVR_IPC_Term(void)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_FAILURE;

    DIAG_DECLARE_FUNCTION("AVCU_SVR_IPC_Term");

    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU_SVR_IPC_Term called"));

    status = IPC_TL_SERVER_SendToSelf(ipc_server_hdl, AVCU_IPC_EVENTID_THREAD_EXIT, NULL, 0);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_SERVER_SendToSelf failed with status = 0x%x", status));
    
    status = SYSTEMUTIL_THR_Join(&g_avcu_server_thread, NULL);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_THR_Join failed with status = 0x%x", status));

    if(g_avcu_server_msg_data != NULL)
    {
        AVCU_MEM_free(g_avcu_server_msg_data);
        g_avcu_server_msg_data = NULL;
    }

    status = IPC_TL_SERVER_Terminate(ipc_server_hdl);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_SERVER_Terminate failed with status = 0x%x", status));
    
    ipc_server_hdl = IPC_TL_NULL_HANDLE;
    status = IPC_TL_SERVER_Term();
    STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_SERVER_Term failed with status = 0x%x", status));

    status = SYSTEMUTIL_CTX_ContextDestroy(g_avcu_svr_systemutil_ctx);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_CTX_ContextDestroy failed with status = 0x%x", status));

    status = SYSTEMUTIL_TBX_Term();
    STAT_CHECK_ABORT_REPORT_ERR(status, ("SYSTEMUTIL_TBX_Term failed with status = 0x%x", status));
    status = SYSTEMUTIL_THR_Term();	
 
    DIAG_LOG_MIL(gAvcuIpcSegmentId, ("AVCU_SVR_IPC_Term completed"));

    EXCEPTION_HANDLER;
    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = AVCU_API_STATUS_OK;
    }
    return status;
}

/* This function takes care of sending the messge to client and serialises the message if necessary. */
static SYSTEM_STATUS AVCU_SVR_SendMsgToClient(IPC_ConnectionHandle clientId, AVCU_IPC_MESSAGE_TYPE msg_type, AVCU_IPC_MESSAGE reply_msg)
{
    uint32_t size = 0;
    AVCU_IPC_MESSAGE *msg = (AVCU_IPC_MESSAGE*)g_avcu_server_msg_data;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    SYSTEM_STATUS tmp_status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_SRV_HandleMsg");
    DIAG_LOG_FN_ENTRY(gAvcuIpcSegmentId);

    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU_SVR_SendMsgToClient called for client id = 0x%x, msg_type = 0x%x, sessionHandle = 0x%x", 
                                                       clientId, msg_type, reply_msg.sessionHandle));
    
    /* This can be called from IPC thread context as well as AVCU server context (MSM), so lock it before accessing global g_avcu_server_msg_data */
    tmp_status = SYSTEMUTIL_THR_MutexLock(&g_svr_data_mutex);
    if(!SYSTEM_STATUS_IS_OK(tmp_status))
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("SYSTEMUTIL_THR_MutexLock(g_svr_data_mutex) failed with status = 0x%x", tmp_status));
    }

    *msg = reply_msg;
    msg->type = msg_type;
    msg->sessionHandle = reply_msg.sessionHandle;

    if((SYSTEM_STATUS_IS_OK(reply_msg.status)) && (msg_type == AVCU_IPC_MSG_CREATE_SESSION_REPLY))
    {
       size = AVCU_IPC_MAX_URI_SIZE;
       status = SYSTEMLOCATOR_Serialize(reply_msg.sessionData.sessionInfo.url, (uint8_t*const)&(msg->sessionData.sessionInfo.url), &size);
       if(!SYSTEM_STATUS_IS_OK(status))
       {
           DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("SYSTEMLOCATOR_Serialize failed with status = 0x%x", status));
           reply_msg.status = status;
       }
    }
    size = size + sizeof(AVCU_IPC_MESSAGE);
    status = IPC_TL_SERVER_Send(ipc_server_hdl, clientId, AVCU_IPC_EVENTID_SESSION_MSG, g_avcu_server_msg_data, size);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_SERVER_Send failed with status = 0x%x", status));

    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU_SVR_SendMsgToClient completed for clientId = 0x%x, msg_type = 0x%x, sessionHandle = 0x%x", 
                                                          clientId, msg_type, reply_msg.sessionHandle));
 
    tmp_status = SYSTEMUTIL_THR_MutexUnlock(&g_svr_data_mutex);
    if(!SYSTEM_STATUS_IS_OK(tmp_status))
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("SYSTEMUTIL_THR_MutexLock(g_svr_data_mutex) failed with status = 0x%x", tmp_status));
    }

    EXCEPTION_HANDLER;
    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = AVCU_API_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(gAvcuIpcSegmentId, status);
    return status;
}

/********************/
/* LOCAL FUNCTIONS */
/********************/
/* Called by sytemutil thread to allocate the memory required for AVCU IPC server thread. */
static SYSTEM_STATUS AVCU_SVR_MEM_Free(void *ptr)
{
    AVCU_MEM_free(ptr);
    return AVCU_API_STATUS_OK;
}

/* Called by sytemutil thread to free the memory allocated for the AVCU IPC server thread using the above API */
static void *AVCU_SVR_MEM_Malloc(uint32_t size)
{
    return AVCU_MEM_malloc(size);
}

/* Called by systemutil thread  to print the message related to AVCU IPC server thread */
static int AVCU_SVR_PrintMsg(char *msg)
{
    DIAG_DECLARE_FUNCTION("AVCU_SVR_PrintMsg");

    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU_SVR_SYSTEMUTIL_PrintMsg::[%s]", msg));
    return 0;
}

/* Called by systemutil thread to print the error messages related to AVCU IPC server thread */
static int AVCU_SVR_PrintError(char *msg)
{
    DIAG_DECLARE_FUNCTION("AVCU_SVR_PrintError");

    DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("AVCU_SVR_SYSTEMUTIL_PrintError::[%s]", msg));
    return 0;
}

/* This is the starting point of AVCU IPC server thread.
 * It waits for the message from client and process it accordingly.
 */
static void *AVCU_SVR_Recv_Thread(void *data)
{
    uint32_t eventId = 0u;
    uint8_t* message = NULL;
    uint16_t msg_size = 0U;
    uint8_t clientId = 0U;
    bool running = true;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_SVR_Recv_Thread");
    DIAG_LOG_FN_ENTRY(gAvcuIpcSegmentId);

    DIAG_LOG_MIL(gAvcuIpcSegmentId, ("AVCU_SERVER_Recv_Thread is up and running"));
    while(running)
    {
        message = NULL;
        /* Wait for the message from client */
        status = IPC_TL_SERVER_Receive(ipc_server_hdl, IPC_TL_WAIT_FOREVER, &clientId, &message, &msg_size, &eventId);
        STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_SERVER_Receive failed with status = 0x%x", status));
        DIAG_LOG_INFO(gAvcuIpcSegmentId, ("Server received message = 0x%x", eventId));
        switch(eventId)
        {
            case  IPC_TL_CONNECTION_EVENT:
                status = AVCU_SVR_StoreClientId(clientId);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("AVCU_SVR_StoreClientId failed with status = 0x%x", status));
                }
                break;
            case IPC_TL_DISCONNECTION_EVENT:
                status = AVCU_SVR_RemoveClientId(clientId);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(gAvcuIpcSegmentId, ("AVCU_SVR_RemoveClientId failed with status = 0x%x", status));
                }
                break;
            case AVCU_IPC_EVENTID_THREAD_EXIT:
                DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU_SERVER_Recv_Thread is exiting"));
                running = false;
                break;
            case AVCU_IPC_EVENTID_DISCONNECT_REQUEST:
                status = AVCU_SVR_RemoveClientId(clientId);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(gAvcuIpcSegmentId, ("AVCU_SVR_RemoveClientId failed with status = 0x%x", status));
                }
                status = IPC_TL_SERVER_Send(ipc_server_hdl, clientId, AVCU_IPC_EVENTID_THREAD_EXIT, NULL, 0);
                STAT_CHECK_ABORT_REPORT_ERR(status, ("IPC_TL_SERVER_Send(AVCU_IPC_EVENTID_THREAD_EXIT) failed with status = 0x%x", status));
                break;
            case AVCU_IPC_EVENTID_SESSION_MSG:
                AVCU_SVR_HandleMsg(clientId, message, msg_size);
                break;
            default:
                DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU SERVER received message with unknown event id [0x%x]", eventId));
                break;
        }
        if(message != NULL)
        {
            g_avcu_svr_systemutil_ctx->freeFn(message);
        }
     }
     DIAG_LOG_MIL(gAvcuIpcSegmentId, ("Exiting the thread"));
     EXCEPTION_HANDLER;
     SYSTEMUTIL_THR_Exit(NULL);
     DIAG_LOG_FN_EXIT(gAvcuIpcSegmentId, status);
     return NULL;
}

/* Handle the message related to AVCU session */
static void AVCU_SVR_HandleMsg(IPC_ConnectionHandle clientId, const uint8_t* message, uint16_t msg_size)
{
    AVCU_IPC_MESSAGE session_msg = *(AVCU_IPC_MESSAGE*)message;
    AVCU_IPC_MESSAGE reply_msg;
    AVCU_API_SESSION_SAMPLE_INFO sampleInfo;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("AVCU_SRV_HandleMsg");
    DIAG_LOG_FN_ENTRY(gAvcuIpcSegmentId);

    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU_SVR_HandleMsg called for client Id = 0x%x and msg_type = 0x%x", clientId, session_msg.type));

    switch(session_msg.type)
    {
        case AVCU_IPC_MSG_CREATE_SESSION:
            /*Before calling server side CreateSession make sure that clientId is stored */
            if(AVCU_SVR_FindClientId(clientId))
            {
                    AVCU_API_SESSION_CB_FUNC callback = NULL;

                    if (session_msg.sessionData.sessionCreateInfo.cbListener_set)
                    {
                        callback = AVCU_SVR_SessionCallbackListener;
                    }
                    else
                    {
                        // For ABR sessions we need to deserialize the systemlocator in session_msg and put it in to session info
                        uint32_t url_size;
                        if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_DeSerialize((uint8_t *) session_msg.sessionData.sessionCreateInfo.uri_of_manifest,
                                        &reply_msg.sessionData.sessionInfo.url,
                                        &url_size)))
                        {
                            DIAG_LOG_FATAL(gAvcuIpcSegmentId, ("DeSerialize of URI failed"));
                        }
                    }

                    reply_msg.sessionData.sessionInfo.isSecure = session_msg.sessionData.sessionCreateInfo.isSecure;

                    /* Call the server create session API and send the reply back to client */
                    reply_msg.status = AVCU_API_CreateSession(session_msg.sessionData.sessionCreateInfo.sourceType,
                            callback,
                            session_msg.sessionData.sessionCreateInfo.numStreams,
                            session_msg.sessionData.sessionCreateInfo.streamInfo,
                            &(reply_msg.sessionData.sessionInfo));

                    /* If success, store the client session handle against the client id */
                    if(SYSTEM_STATUS_IS_OK(reply_msg.status))
                    {  
                        reply_msg.sessionHandle = reply_msg.sessionData.sessionInfo.sessionHandle;
                        reply_msg.status = AVCU_SVR_StoreClientSessionHandle(clientId, reply_msg.sessionData.sessionInfo.sessionHandle);
                        if(!SYSTEM_STATUS_IS_OK(reply_msg.status))
                        {
                            DIAG_LOG_FATAL(gAvcuIpcSegmentId, ("AVCU_SVR_StoreClientSessionHandle failed with status = 0x%x", reply_msg.status));
                        }
                    }
            }
            else
            {
                reply_msg.status = AVCU_API_STATUS_FAILURE;
            }
            /* Send the response back to client */
            AVCU_SVR_SendMsgToClient(clientId, AVCU_IPC_MSG_CREATE_SESSION_REPLY, reply_msg);
            DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU server sent CreateSession reply back to client id= 0x%x and session Handle = 0x%x", clientId, reply_msg.sessionHandle));
            break;

        case AVCU_IPC_MSG_DESTROY_SESSION:
            /* Call the server destroy session API and send the reponse back to client */
            reply_msg.status = AVCU_API_DestroySession(session_msg.sessionHandle);
            reply_msg.sessionHandle = session_msg.sessionHandle;
            /* If sucess, remove the session handle stored aganist the client id */
            if(SYSTEM_STATUS_IS_OK(reply_msg.status))
            {
                status = AVCU_SVR_RemoveClientSessionHandle(session_msg.sessionHandle);
                 if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("AVCU_SVR_RemoveClientSessionHandle failed with status = 0x%x", status));
                }
            }

            AVCU_SVR_SendMsgToClient(clientId, AVCU_IPC_MSG_DESTROY_SESSION_REPLY, reply_msg);
            DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU server sent DestroySession reply back to client id = 0x%x", clientId));
            break;

        case AVCU_IPC_MSG_FLUSH_AUDIO:
            reply_msg.status = AVCU_API_AudioInvalidate(session_msg.sessionHandle,&(session_msg.sessionData.sessionFlushInfo));
            reply_msg.sessionHandle = session_msg.sessionHandle;
            AVCU_SVR_SendMsgToClient(clientId, AVCU_IPC_MSG_FLUSH_AUDIO_REPLY, reply_msg);
            DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU server sent AVCU_API_AudioInvalidate reply back to client id = 0x%x", clientId));
            break;
        case AVCU_IPC_MSG_SESSION_SEND_SAMPLES:
            sampleInfo = session_msg.sessionData.sessionSampleInfo;
            reply_msg.status = AVCU_API_SessionSendSamples(session_msg.sessionHandle, sampleInfo.numSamples, sampleInfo.requestId, sampleInfo.stream_status);
            reply_msg.sessionHandle = session_msg.sessionHandle;
            AVCU_SVR_SendMsgToClient(clientId, AVCU_IPC_MSG_SESSION_SEND_SAMPLES_REPLY, reply_msg);
            DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU server sent SessionSendSamples reply back to client id = 0x%x", clientId));
            break;
		case AVCU_IPC_MSG_UPDATE_STREAM_INFO:
 			  reply_msg.status = AVCU_API_UpdateStreamInfo( session_msg.sessionHandle, 
																			session_msg.sessionData.sessionCreateInfo.numStreams,
																			session_msg.sessionData.sessionCreateInfo.streamInfo );
			  reply_msg.sessionHandle = session_msg.sessionHandle;
			  AVCU_SVR_SendMsgToClient(clientId, AVCU_IPC_MSG_UPDATE_STREAM_INFO_REPLY, reply_msg);
			  DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU server sent UpdateStreamInfo reply back to client id = 0x%x", clientId));
			  break;
        default:
            DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("Server received unexpected message type = 0x%x", session_msg.type));
            break;
     }
     DIAG_LOG_FN_EXIT(gAvcuIpcSegmentId, reply_msg.status);
}

/* This function is invoked by server when it needs to send events back to client. This
 * is registered with server as part of Create Session API
 */
void AVCU_SVR_SessionCallbackListener(uint32_t sessionHandle, AVCU_API_SESSION_EVENT event)
{
    AVCU_IPC_MESSAGE msg;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    uint8_t clientId = 0;

    DIAG_DECLARE_FUNCTION("AVCU_SRV_SessionCallbackListener");
    DIAG_LOG_FN_ENTRY(gAvcuIpcSegmentId);

    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("SessionCallbackListener called for sessionHandle = 0x%x, event = 0x%x", sessionHandle, event));
    /*Get the client id corresponding to the session handle */
    status = AVCU_SVR_GetClientIdFromSessionHandle(sessionHandle, &clientId);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_SVR_GetClientIdFromSessionHandle failed with status = 0x%x", status));

    msg.sessionHandle = sessionHandle;
    msg.sessionData.sessionEvent = event;
    /* Send the event to client */
    status = AVCU_SVR_SendMsgToClient(clientId, AVCU_IPC_MSG_SESSION_EVENT, msg);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("AVCU_SVR_SendMsgToClient failed with status = 0x%x", status));

    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("AVCU server sent event = 0x%x to client id = 0x%x and sessionHandle = 0x%x", event, clientId, sessionHandle));
    EXCEPTION_HANDLER;
    DIAG_LOG_FN_EXIT(gAvcuIpcSegmentId, status);
    return;
}    

/* Stores the client id in the global variable */
static SYSTEM_STATUS AVCU_SVR_StoreClientId(uint8_t clientId)
{
    int i;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;
    bool clientExists = false;

    DIAG_DECLARE_FUNCTION("AVCU_SVR_StoreClientId");

    for(i = 0; (i < AVCU_IPC_MAX_CLIENTS) && (clientExists == false); i++)
    {
        if(g_svr_clientInfo[i].clientId == clientId)
        {
            DIAG_LOG_WARN(gAvcuIpcSegmentId, ("ClientId already exists at position = 0x%x, so not storing once more", i));
            clientExists = true;
        }
        else if(g_svr_clientInfo[i].clientId == AVCU_SVR_IPC_INVALID_IPC_ID)
        {
            g_svr_clientInfo[i].clientId = clientId;
            DIAG_LOG_INFO(gAvcuIpcSegmentId, ("Client Id = 0x%x stored in global variable at position = 0x%x", clientId, i));
            break;
        }
    }
    if(i == AVCU_IPC_MAX_CLIENTS)
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("ERROR: Reached MAX IPC client registration.\n"));
        status = AVCU_API_STATUS_FAILURE;
    }

    return status;
}

/* Removes the client id from the global variable */
static SYSTEM_STATUS AVCU_SVR_RemoveClientId(uint8_t clientId)
{
    int i;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_SVR_RemoveClientId");

    for(i = 0; i < AVCU_IPC_MAX_CLIENTS; i++)
    {
        if(g_svr_clientInfo[i].clientId == clientId)
        {
            g_svr_clientInfo[i].clientId = AVCU_SVR_IPC_INVALID_IPC_ID;
            g_svr_clientInfo[i].sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
            DIAG_LOG_INFO(gAvcuIpcSegmentId, ("Client id = 0x%x removed from global variable at position = 0x%x", clientId, i));
            break;
        }
    }
    if(i == AVCU_IPC_MAX_CLIENTS)
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("ERROR: Client Id[%d] not found.\n", clientId));
        status = AVCU_API_STATUS_FAILURE;
    }

    return status;
}

/* Stores the session handle corresponding to the client id. */
static SYSTEM_STATUS AVCU_SVR_StoreClientSessionHandle(uint8_t clientId, uint32_t sessionHandle)
{
    int i;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_SVR_StoreClientSessionHandle");

    for(i = 0; i < AVCU_IPC_MAX_CLIENTS; i++)
    {
        if(g_svr_clientInfo[i].clientId == clientId)
        {
            g_svr_clientInfo[i].sessionHandle = sessionHandle;
            DIAG_LOG_INFO(gAvcuIpcSegmentId, ("Storing the sessionHandle = 0x%x aganist client Id = 0x%x in global variable at position = 0x%x",
                                                            sessionHandle, clientId, i));
            break;
        }
    }
    if(i == AVCU_IPC_MAX_CLIENTS)
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("ERROR: Client Id [0x%x] not found.\n", clientId));
        status = AVCU_API_STATUS_FAILURE;
    }

    return status;
}

/* Removes the session handle corresponding to the client */
static SYSTEM_STATUS AVCU_SVR_RemoveClientSessionHandle(uint32_t sessionHandle)
{
    int i;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_SVR_RemoveClientId");

    for(i = 0; i < AVCU_IPC_MAX_CLIENTS; i++)
    {
        if(g_svr_clientInfo[i].sessionHandle == sessionHandle)
        {
            g_svr_clientInfo[i].sessionHandle = AVCU_API_SESSION_HANDLE_ILLEGAL;
            DIAG_LOG_INFO(gAvcuIpcSegmentId, ("Removing the sessionHandle = 0x%x from clientId = 0x%x in global variable at position = 0x%x",
                                                              sessionHandle, g_svr_clientInfo[i].clientId, i));
            break;
        }
    }
    if(i == AVCU_IPC_MAX_CLIENTS)
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("ERROR: sessionHandle [0x%x] not found", sessionHandle));
        status = AVCU_API_STATUS_FAILURE;
    }

    return status;
}
 
/* Returns the client id corresponding to the session handle. */
static SYSTEM_STATUS AVCU_SVR_GetClientIdFromSessionHandle(uint32_t sessionHandle, uint8_t *clientId)
{
    int i;
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AVCU_SVR_GetClientIdFromSessionHandle");

    for(i = 0; i < AVCU_IPC_MAX_CLIENTS; i++)
    {
        if(g_svr_clientInfo[i].sessionHandle == sessionHandle)
        {
            *clientId = g_svr_clientInfo[i].clientId;
            DIAG_LOG_INFO(gAvcuIpcSegmentId, ("Found client Id = 0x%x corresponding to session handle = 0x%x", *clientId, sessionHandle));
            break;
        }
    }
    if(i == AVCU_IPC_MAX_CLIENTS)
    {
        DIAG_LOG_ERROR(gAvcuIpcSegmentId, ("ERROR: Client Id not found for session handle = 0x%x.\n", sessionHandle));
        status = AVCU_API_STATUS_FAILURE;
    }

    return status;
}

/* Retrun true if client Id is found, false otherwise */
static bool AVCU_SVR_FindClientId(uint8_t clientId)
{
    int i;
    bool found = false;

    DIAG_DECLARE_FUNCTION("AVCU_SVR_FindClientId");

    for(i = 0; i < AVCU_IPC_MAX_CLIENTS; i++)
    {
        if(g_svr_clientInfo[i].clientId == clientId)
        {
            found = true;
            break;
        }
    }
    DIAG_LOG_INFO(gAvcuIpcSegmentId, ("ClientId found = 0x%x", found));
    return found;
}   

