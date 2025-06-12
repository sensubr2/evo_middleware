/*
  Copyright (c) NDS Limited 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/* TODO - declaration should go in header file */

/* Enable below to print memory used messages on most IPC messages */
/*#define AVCU_CDM_PERFORM_MEMPOOL_CHK */

/* SYSTEM */
#include <ipc_tl_server.h>
#include <ipc_common.h>
#include <systemutil_tbx.h>

#include "diag_log.h"

/* AVCU_CDM */
#include "avcu_cdm_common.h"
#include "avcu_cdm_mem.h"
#include "avcu_cdm_api.h"
#include "avcu_cdm_server_ipc.h"
#include "avcu_cdm_server.h"


/* AVCU CDM segment ID for DIAG */
extern uint32_t                 gAvcuCdmIpcSegmentId;
#define AVCU_CDM_DIAG_SEG_ID    gAvcuCdmIpcSegmentId


/* @brief DIAG output name for AVCU_CDM_IPC */
#define AVCU_CDM_IPC_S_DIAG_NAME "AVCU_CDM_IPC_S"

#define AVCU_CDM_SVR_IPC_INVALID_IPC_ID 0u /* Invalid IPC client Id; */

/* Structure to store the clientId and corresponding sessionHandle */
typedef struct AVCU_CDM_SVR_CLIENT_INFO_Tag
{
     uint8_t clientId;
     AVCU_CDM_API_INSTANCE_HANDLE instanceHandle[MAX_NUMBER_OF_CDM_INSTANCES];
}AVCU_CDM_SVR_CLIENT_INFO;

SYSTEMUTIL_CTX_Context g_avcu_cdm_svr_systemutil_ctx; /* AVCU CDM server context */

static IPC_TL_Handle ipc_server_hdl = IPC_TL_NULL_HANDLE; /* AVCU CDM server IPC handle */
static SYSTEMUTIL_THR_Thread_t g_avcu_cdm_server_thread; /* AVCU CDM server IPC thread */
static uint8_t *g_avcu_cdm_server_msg_data; /* Pointer to hold serialised server message that will be sent to client */
static uint32_t g_clientId = 0U;

static AVCU_CDM_SVR_CLIENT_INFO g_svr_clientInfo[AVCU_CDM_IPC_MAX_CLIENTS]; /* Array to hold the client ids, currently only one client */
static SYSTEMUTIL_THR_Mutex_t g_cdm_svr_data_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/* Local function declarations */
static void *AVCU_CDM_SVR_Recv_Thread(void *data); /* Thread to receive message from client */
static void AVCU_CDM_SVR_HandleMsg(IPC_ConnectionHandle clientId, const uint8_t *message, uint16_t msg_size);
static SYSTEM_STATUS AVCU_CDM_SVR_RemoveClientId(uint8_t clientId);
static SYSTEM_STATUS AVCU_CDM_SVR_StoreClientId(uint8_t clientId);
static SYSTEM_STATUS AVCU_CDM_SVR_RemoveInstanceHandle(AVCU_CDM_API_INSTANCE_HANDLE instanceHandle);
static SYSTEM_STATUS AVCU_CDM_SVR_StoreInstanceHandle(uint8_t clientId, AVCU_CDM_API_INSTANCE_HANDLE instanceHandle);
static SYSTEM_STATUS AVCU_CDM_SVR_GetClientIdByInstanceHandle(AVCU_CDM_API_INSTANCE_HANDLE instanceHandle, uint8_t *clientId);
static int AVCU_CDM_SVR_PrintMsg(char *msg);
static int AVCU_CDM_SVR_PrintError(char *msg);

extern MEMMAN_API_MemoryPoolHandle *avcu_cdm_server_memory_pool;    /* AVCU CDM server memory pool handle */

/* This function is called from AVCU_CDM_SVR_Init.
 * It is responsible for all the initialisation needed for server IPC communication
 */

uint32_t get_avcu_client_id (void)
{
    return g_clientId;
}

SYSTEM_STATUS AVCU_CDM_SVR_IPC_Init(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    int fd = 0;
    int i = 0;
    int j = 0;
    int msg_size = 0;

    /* For cleanup if initialisation fails */
    enum
    {
        DONE_INIT_DIAGSEG,
        DONE_INIT_MUTEX,
        DONE_INIT_THREAD,
        DONE_INIT_SYSTBX,
        DONE_INIT_CONTEXT,
        DONE_INIT_TLSERVER,
        DONE_CREATE_TLSERVER,
        DONE_RD_THRPARAMS,
        DONE_CREATE_THREAD,
        DONE_MEM_ALLOC
    };
    uint32_t done_init_bmask = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SVR_IPC_Init");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_SVR_IPC_Init called"));


    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        initCdmIpcDiagSegments(AVCU_CDM_IPC_S_DIAG_NAME),
        done_init_bmask, DONE_INIT_DIAGSEG,
        ("initCdmIpcDiagSegments failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        AVCU_COMMON_MutexInit(&g_cdm_svr_data_mutex),
        done_init_bmask, DONE_INIT_MUTEX,
        ("AVCU_COMMON_MutexInit(g_cdm_svr_data_mutex) failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        SYSTEMUTIL_THR_Init(),
        done_init_bmask, DONE_INIT_THREAD,
        ("SYSTEMUTIL_THR_Init failed, status = 0x%x", status) );

    /* Needed for IPC_TL initialisation */
    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        SYSTEMUTIL_TBX_Init(),
        done_init_bmask, DONE_INIT_SYSTBX,
        ("SYSTEMUTIL_TBX_Init failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        SYSTEMUTIL_CTX_ContextCreate(&g_avcu_cdm_svr_systemutil_ctx, AVCU_CDM_SVR_MEM_Malloc, AVCU_CDM_SVR_MEM_Free, AVCU_CDM_SVR_PrintMsg, AVCU_CDM_SVR_PrintError),
        done_init_bmask, DONE_INIT_CONTEXT,
        ("SYSTEMUTIL_CTX_ContextCreate failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        IPC_TL_SERVER_Init(),
        done_init_bmask, DONE_INIT_TLSERVER,
        ("IPC_TL_SERVER_Init failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        IPC_TL_SERVER_Create((uint8_t const*)AVCU_CDM_IPC_COMPONENT_NAME,  &ipc_server_hdl, g_avcu_cdm_svr_systemutil_ctx, (uint8_t const*)AVCU_CDM_CONFIG_FILE_NAME, &fd),
        done_init_bmask, DONE_CREATE_TLSERVER,
        ("IPC_TL_SERVER_Create failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&g_avcu_cdm_server_thread, AVCU_CDM_CONFIG_FILE_NAME, "AVCU_CDM_SERVER_THREAD"),
        done_init_bmask, DONE_RD_THRPARAMS,
        ("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed, status = 0x%x", status) );

    STATUSCHK_EXECFN_SETPASSBIT_REPORT_ERR(status,
        SYSTEMUTIL_THR_Create(&g_avcu_cdm_server_thread, "AVCU_CDM_SERVER_THREAD", AVCU_CDM_SVR_Recv_Thread, NULL, g_avcu_cdm_svr_systemutil_ctx),
        done_init_bmask, DONE_CREATE_THREAD,
        ("SYSTEMUTIL_THR_Create failed, status = 0x%x", status) );

    if( SYSTEM_STATUS_IS_OK(status) )
    {

        /* Initialise the global structure */
        for(i = 0; i < AVCU_CDM_IPC_MAX_CLIENTS; i++)
        {
            g_svr_clientInfo[i].clientId = AVCU_CDM_SVR_IPC_INVALID_IPC_ID;

            for(j = 0; j < MAX_NUMBER_OF_CDM_INSTANCES; j++)
            {
                g_svr_clientInfo[i].instanceHandle[j] = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
            }
        }

        /* Allocate max memory needed for session meessage */
        msg_size = SYSTEMLOCATOR_MAX_SIZE_FILE + sizeof(AVCU_CDM_IPC_MESSAGE);  /* Includes the size of the message and serialised systemlocator size */
        g_avcu_cdm_server_msg_data = AVCU_CDM_MEM_malloc(msg_size); /* Allocate max memory needed for session meessage */
        if(g_avcu_cdm_server_msg_data )
        {
            /* malloc successful */
            SETBIT_IN_BMASK(done_init_bmask, DONE_MEM_ALLOC);

            status = AVCU_CDM_API_STATUS_OK;
        }
        else
        {
            DIAG_LOG_ERROR( AVCU_CDM_DIAG_SEG_ID, ("AVCU_CDM_MEM_malloc failed to allocate memory, size = 0x%x", msg_size));

            status = AVCU_CDM_API_STATUS_ERROR;
        }
    }

    if( !SYSTEM_STATUS_IS_OK(status) )
    {
        /* Cleanup on initialisation failure */
        TERM_IF_INITIALISED(done_init_bmask, DONE_CREATE_THREAD,
            IPC_TL_SERVER_SendToSelf(ipc_server_hdl, AVCU_CDM_IPC_EVENTID_THREAD_EXIT, NULL, 0));

        TERM_IF_INITIALISED(done_init_bmask, DONE_CREATE_THREAD,
            SYSTEMUTIL_THR_Join(&g_avcu_cdm_server_thread, NULL));

        TERM_IF_INITIALISED(done_init_bmask, DONE_MEM_ALLOC,
            AVCU_CDM_MEM_free(g_avcu_cdm_server_msg_data));
        g_avcu_cdm_server_msg_data = NULL;

        /* Cleanup not required for TERM_RD_THRPARAMS */

        TERM_IF_INITIALISED(done_init_bmask, DONE_CREATE_TLSERVER,
            IPC_TL_SERVER_Terminate(ipc_server_hdl));

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_TLSERVER,
            IPC_TL_SERVER_Term());
        ipc_server_hdl = IPC_TL_NULL_HANDLE;

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_CONTEXT,
            SYSTEMUTIL_CTX_ContextDestroy(g_avcu_cdm_svr_systemutil_ctx));

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_SYSTBX,
            SYSTEMUTIL_TBX_Term());

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_THREAD,
            SYSTEMUTIL_THR_Term());

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_MUTEX,
            AVCU_COMMON_MutexDestroy(&g_cdm_svr_data_mutex));

        TERM_IF_INITIALISED(done_init_bmask, DONE_INIT_DIAGSEG,
            termCdmIpcDiagSegments());

        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        DIAG_LOG_MIL(gAvcuCdmIpcSegmentId, ("AVCU_CDM_SVR_IPC_Init Completed"));

        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS AVCU_CDM_SVR_IPC_Term(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    int i = 0;
    int j = 0;

    /* for storing which termination routines failed, 0 means nothing failed */
    enum
    {
        TERM_MEM_ALLOC,
        TERM_CREATE_THREAD,
        TERM_RD_THRPARAMS,
        TERM_CREATE_TLSERVER,
        TERM_TLSERVER,
        TERM_CONTEXT,
        TERM_SYSTBX,
        TERM_THREAD,
        TERM_MUTEX,
        TERM_DIAGSEG
    };
    uint32_t err_term_bmask = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SVR_IPC_Term");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_SVR_IPC_Term called"));

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        IPC_TL_SERVER_SendToSelf(ipc_server_hdl, AVCU_CDM_IPC_EVENTID_THREAD_EXIT, NULL, 0),
        err_term_bmask, TERM_CREATE_THREAD,
        ("IPC_TL_SERVER_SendToSelf failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        SYSTEMUTIL_THR_Join(&g_avcu_cdm_server_thread, NULL),
        err_term_bmask, TERM_CREATE_THREAD,
        ("SYSTEMUTIL_THR_Join failed with status = 0x%x", status) );

    if(g_avcu_cdm_server_msg_data != NULL)
    {
        EXECFN_SETFAILBIT_REPORT_ERR(status,
            AVCU_CDM_MEM_free(g_avcu_cdm_server_msg_data),
            err_term_bmask, TERM_MEM_ALLOC,
            ("AVCU_CDM_MEM_free failed with status = 0x%x", status) );
        g_avcu_cdm_server_msg_data = NULL;
    }

    /* Cleanup not required for TERM_RD_THRPARAMS */

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        IPC_TL_SERVER_Terminate(ipc_server_hdl),
        err_term_bmask, TERM_CREATE_TLSERVER,
        ("IPC_TL_SERVER_Terminate failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        IPC_TL_SERVER_Term(),
        err_term_bmask, TERM_TLSERVER,
        ("IPC_TL_SERVER_Term failed with status = 0x%x", status) );
    ipc_server_hdl = IPC_TL_NULL_HANDLE;

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        SYSTEMUTIL_CTX_ContextDestroy(g_avcu_cdm_svr_systemutil_ctx),
        err_term_bmask, TERM_CONTEXT,
        ("SYSTEMUTIL_CTX_ContextDestroy failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        SYSTEMUTIL_TBX_Term(),
        err_term_bmask, TERM_SYSTBX,
        ("SYSTEMUTIL_TBX_Term failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        SYSTEMUTIL_THR_Term(),
        err_term_bmask, TERM_THREAD,
        ("SYSTEMUTIL_THR_Term failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        AVCU_COMMON_MutexDestroy(&g_cdm_svr_data_mutex),
        err_term_bmask, TERM_MUTEX,
        ("AVCU_COMMON_MutexDestroy(g_cdm_svr_data_mutex) failed with status = 0x%x", status) );

    EXECFN_SETFAILBIT_REPORT_ERR(status,
        termCdmIpcDiagSegments(),
        err_term_bmask, TERM_DIAGSEG,
        ("termCdmIpcDiagSegments failed with status = 0x%x", status) );

    /* Initialise the global structure */
    for(i = 0; i < AVCU_CDM_IPC_MAX_CLIENTS; i++)
    {
        g_svr_clientInfo[i].clientId = AVCU_CDM_SVR_IPC_INVALID_IPC_ID;

        for(j = 0; j < MAX_NUMBER_OF_CDM_INSTANCES; j++)
        {
            g_svr_clientInfo[i].instanceHandle[j] = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
        }
    }

    if(err_term_bmask)
    {
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        status = AVCU_CDM_API_STATUS_OK;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}

SYSTEMUTIL_CTX_Context AVCU_CDM_SVR_GetContext(void)
{
    return g_avcu_cdm_svr_systemutil_ctx;
}

/********************/
/* LOCAL FUNCTIONS */
/********************/

/* Called by sytemutil thread to allocate the memory required for AVCU CDM IPC server thread. */
SYSTEM_STATUS AVCU_CDM_SVR_MEM_Free(void *ptr)
{
    AVCU_CDM_MEM_free(ptr);
    return AVCU_CDM_API_STATUS_OK;
}

/* Called by sytemutil thread to free the memory allocated for the AVCU CDM IPC server thread using the above API */
void *AVCU_CDM_SVR_MEM_Malloc(uint32_t size)
{
    return AVCU_CDM_MEM_malloc(size);
}

void *AVCU_CDM_SVR_MEM_Calloc(uint32_t num_elements, uint32_t size_each_element)
{
    return AVCU_CDM_MEM_calloc(num_elements, size_each_element);
}

/* Called by systemutil thread  to print the message related to AVCU CDM IPC server thread */
static int AVCU_CDM_SVR_PrintMsg(char *msg)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SVR_PrintMsg");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_SVR_SYSTEMUTIL_PrintMsg::[%s]", msg));
    return 0;
}

/* Called by systemutil thread to print the error messages related to AVCU CDM IPC server thread */
static int AVCU_CDM_SVR_PrintError(char *msg)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SVR_PrintError");

    AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_SYSTEMUTIL_PrintError::[%s]", msg));
    return 0;
}

/* This is the starting point of AVCU CDM IPC server thread.
 * It waits for the message from client and process it accordingly.
 */
static void *AVCU_CDM_SVR_Recv_Thread(void *data)
{
    uint32_t eventId = 0u;
    uint8_t* message = NULL;
    uint16_t msg_size = 0U;
    uint8_t clientId = 0U;
    bool running = true;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SVR_Recv_Thread");

    DIAG_LOG_MIL(gAvcuCdmIpcSegmentId, ("AVCU_CDM_SVR_Recv_Thread is up and running"));
    while(running)
    {
        message = NULL;
        /* Wait for the message from client */
        DIAG_LOG_MIL(gAvcuCdmIpcSegmentId, ("AVCU_CDM_SVR_Recv_Thread: Server: Waiting for new message"));

        status = IPC_TL_SERVER_Receive(ipc_server_hdl, IPC_TL_WAIT_FOREVER, &clientId, &message, &msg_size, &eventId);
        STAT_CHECK_ABORT_REPORT_ERR_CDM(status, ("IPC_TL_SERVER_Receive failed with status = 0x%x", status));
        AVCU_CDM_DIAG_LOG_INFO(("Server received message = 0x%x, sz: %d", eventId, msg_size));
        switch(eventId)
        {
            case  IPC_TL_CONNECTION_EVENT:
                AVCU_CDM_DIAG_LOG_INFO(("IPC_TL_CONNECTION_EVENT: clientId: %d", clientId));
                status = AVCU_CDM_SVR_StoreClientId(clientId);
                g_clientId = (uint32_t) clientId;
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_StoreClientId failed (%d) with status = 0x%x", clientId, status));
                }
                break;
            case IPC_TL_DISCONNECTION_EVENT:
                AVCU_CDM_DIAG_LOG_INFO(("IPC_TL_DISCONNECTION_EVENT: clientId: %d", clientId));
                status = AVCU_CDM_SVR_RemoveClientId(clientId);
                g_clientId = 0U;
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(gAvcuCdmIpcSegmentId, ("AVCU_CDM_SVR_RemoveClientId (%d) failed with status = 0x%x", clientId, status));
                }
                break;
            case AVCU_CDM_IPC_EVENTID_THREAD_EXIT:
                AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_IPC_EVENTID_THREAD_EXIT: clientId: %d", clientId));
                AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_SERVER_Recv_Thread is exiting. clientId: %d", clientId));
                running = false;
                break;
            case AVCU_CDM_IPC_EVENTID_DISCONNECT_REQUEST:
                AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_IPC_EVENTID_DISCONNECT_REQUEST: clientId: %d", clientId));
                status = AVCU_CDM_SVR_RemoveClientId(clientId);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    DIAG_LOG_WARN(gAvcuCdmIpcSegmentId, ("AVCU_CDM_SVR_RemoveClientId (%d) failed with status = 0x%x", clientId, status));
                }
                status = IPC_TL_SERVER_Send(ipc_server_hdl, clientId, AVCU_CDM_IPC_EVENTID_THREAD_EXIT, NULL, 0);
                STAT_CHECK_ABORT_REPORT_ERR_CDM(status, ("IPC_TL_SERVER_Send(AVCU_CDM_IPC_EVENTID_THREAD_EXIT) failed with status = 0x%x", status));
                break;
            case AVCU_CDM_IPC_EVENTID_SESSION_MSG:
                AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_IPC_EVENTID_SESSION_MSG: clientId: %d", clientId));
                if(message == NULL)
                {
                    DIAG_LOG_ERROR(gAvcuCdmIpcSegmentId, ("AVCU_CDM_IPC_EVENTID_SESSION_MSG failed as message is NULL"));

                    status = AVCU_CDM_API_STATUS_ERROR;
                }
                else
                {
                    AVCU_CDM_SVR_HandleMsg(clientId, message, msg_size);
                }
                break;
            default:
                AVCU_CDM_DIAG_LOG_INFO(("AVCU CDM SERVER received message with unknown event id [0x%x], clientId: %d", eventId, clientId));
                break;
        }
        if(message != NULL)
        {
            g_avcu_cdm_svr_systemutil_ctx->freeFn(message);
        }
     }
     DIAG_LOG_MIL(gAvcuCdmIpcSegmentId, ("Exiting the thread"));
     EXCEPTION_HANDLER;
     SYSTEMUTIL_THR_Exit(NULL);

     AVCU_CDM_DIAG_LOG_FN_EXIT(status);
     return NULL;
}

/* This function takes care of sending the messge to client and serialises the message if necessary. */
SYSTEM_STATUS AVCU_CDM_SVR_SendMsgToClient(IPC_ConnectionHandle clientId, AVCU_CDM_IPC_MESSAGE_TO_CLI_TYPE msg_type, AVCU_CDM_IPC_MESSAGE *reply_msg, uint32_t reply_msg_sz)
{
    AVCU_CDM_IPC_MESSAGE *msg = reply_msg;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    SYSTEM_STATUS status_ipc = IPC_TL_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SVR_SendMsgToClient");

    msg->type.msgToClient_type = msg_type;

    AVCU_CDM_IpcDbgMsgToCli(msg, "Sending TO_CLI");

    status_ipc = IPC_TL_SERVER_Send(ipc_server_hdl, clientId, AVCU_CDM_IPC_EVENTID_SESSION_MSG, (uint8_t *) msg, reply_msg_sz);
    STAT_CHECK_REPORT_ERR_CDM(status_ipc, ("IPC_TL_SERVER_Send failed with status_ipc = 0x%x", status_ipc));

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_SVR_SendMsgToClient completed for clientId = %d, msg_type = %d reply_msg cdmInstance/cdmDecrypterHandle: 0x%x", clientId, msg_type, msg->payload.cdmInstance));

    if(!SYSTEM_STATUS_IS_OK(status_ipc))
    {
        status = AVCU_CDM_API_STATUS_OS_FAILURE;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS AVCU_CDM_SVR_SendInstanceNotification(AVCU_CDM_API_INSTANCE_HANDLE instance_handle, AVCU_CDM_IPC_MESSAGE_TO_CLI_TYPE msg_type, AVCU_CDM_IPC_MESSAGE *msg, uint32_t msg_size)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    SYSTEM_STATUS status_ipc = IPC_TL_STATUS_OK;
    uint8_t clientId = 0u;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SVR_SendInstanceNotification");

    if (AVCU_CDM_API_STATUS_OK != AVCU_CDM_SVR_GetClientIdByInstanceHandle(instance_handle, &clientId))
    {
        AVCU_CDM_DIAG_LOG_ERROR(("Failed to find IPC connection handle by given CDM instance handle, instance_handle = %u", instance_handle));

        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        msg->type.msgToClient_type = msg_type;

        status_ipc = IPC_TL_SERVER_Send(ipc_server_hdl, clientId, AVCU_CDM_IPC_EVENTID_SESSION_MSG, (uint8_t *) msg, msg_size);
        STAT_CHECK_REPORT_ERR_CDM(status_ipc, ("IPC_TL_SERVER_Send failed with status_ipc = 0x%x", status_ipc));

        if(SYSTEM_STATUS_IS_OK(status_ipc))
        {
            AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_SVR_SendInstanceNotification completed for clientId = %d, msg_type = %d reply_msg cdmInstance/cdmDecrypterHandle: 0x%x", clientId, msg_type, msg->payload.cdmInstance));
        }
        else
        {
            status = AVCU_CDM_API_STATUS_OS_FAILURE;
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/* Handle the message related to AVCU CDM session */
static void AVCU_CDM_SVR_HandleMsg(IPC_ConnectionHandle clientId, const uint8_t* message, uint16_t msg_size)
{
    SYSTEM_STATUS                   status = AVCU_CDM_API_STATUS_ERROR;
    AVCU_CDM_IPC_MESSAGE            *session_msg = (AVCU_CDM_IPC_MESSAGE*)message;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SRV_HandleMsg");

    AVCU_CDM_DIAG_LOG_INFO(("AVCU_CDM_SVR_HandleMsg called for client Id = %d and msg_type = 0x%x", clientId, session_msg->type.msgToServer_type));

    AVCU_CDM_IpcDbgMsgToSvr(session_msg, "Rx FRM_CLI");
    AVCU_CDM_CHK_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    session_msg->clientId = clientId;

    switch(session_msg->type.msgToServer_type)
    {
        case AVCU_CDM_IPC_MSG_TO_SVR_CREATE_CDM_INSTANCE:
        {
            AVCU_CDM_IPC_MESSAGE reply_msg={0};

            reply_msg.status = AVCU_CDM_Server_CreateInstance(session_msg->payload.createInstance.avcuSessionHandle,
                                                              session_msg->payload.createInstance.cdmInstanceCallback,
                                                              &reply_msg.payload.cdmInstance);

            if(AVCU_CDM_API_STATUS_OK != reply_msg.status)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Create CDM instance failed.\n"));
            }
            else
            {
                reply_msg.status = AVCU_CDM_SVR_StoreInstanceHandle(clientId, reply_msg.payload.cdmInstance);
            }

            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_SVR_SendMsgToClient(clientId, AVCU_CDM_IPC_MSG_TO_CLI_CREATE_CDM_INSTANCE, &reply_msg, sizeof(AVCU_CDM_IPC_MESSAGE)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_SendMsgToClient failed.\n"));
            }

            status = reply_msg.status;

            break;
        }
        case AVCU_CDM_IPC_MSG_TO_SVR_DESTROY_CDM_INSTANCE:
        {
            AVCU_CDM_IPC_MESSAGE reply_msg={0};

            reply_msg.status = AVCU_CDM_Server_DestroyInstance(session_msg->payload.cdmInstance);

            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_SVR_SendMsgToClient(clientId, AVCU_CDM_IPC_MSG_TO_CLI_DESTROY_CDM_INSTANCE, &reply_msg, sizeof(AVCU_CDM_IPC_MESSAGE)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_SendMsgToClient failed.\n"));
            }
            else
            {
                reply_msg.status = AVCU_CDM_SVR_RemoveInstanceHandle(session_msg->payload.cdmInstance);

                AVCU_CDM_DIAG_LOG_INFO(("AVCU CDM server sent DestroySession reply back to client id = 0x%x, status=0x%x",
                                        clientId, reply_msg.status));
            }

            status = reply_msg.status;

            break;
        }
        case AVCU_CDM_IPC_MSG_TO_SVR_CREATE_DECRYPTER_INSTANCE:
        {
            AVCU_CDM_IPC_MESSAGE reply_msg={0};
            reply_msg.status = AVCU_CDM_API_STATUS_ERROR;

            /* Note: Init order is important. Should be same on both Client and Server */
            if(      AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcExtractVarData(    /* mediaKeySytemBuff - first item in buffer */
                                                                        &session_msg->payload.createDecrypterInfo.mediaKeySytemBuff,
                                                                        &session_msg->payload.createDecrypterInfo.vszMem) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve Media key from IPC"));
            }
            else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcExtractVarData( /* initDataBuff     - second item in buffer */
                                                                        &session_msg->payload.createDecrypterInfo.initDataBuff,
                                                                        &session_msg->payload.createDecrypterInfo.vszMem) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve InitData from IPC"));
            }
            else if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcExtractVarData( /* appDataBuff      - third item in buffer */
                                                                        &session_msg->payload.createDecrypterInfo.appDataBuff,
                                                                        &session_msg->payload.createDecrypterInfo.vszMem) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve AppData from IPC"));
            }
            else
            {

                reply_msg.status = AVCU_CDM_Server_CreateDecrypterInstance( session_msg->payload.cdmInstance,
                        (const uint8_t *)session_msg,
                        msg_size,
                        &reply_msg.payload.cdmDecrypterHandle);
            }

            if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_SVR_SendMsgToClient(clientId, AVCU_CDM_IPC_MSG_TO_CLI_CREATE_DECRYPTER_INSTANCE, &reply_msg, sizeof(AVCU_CDM_IPC_MESSAGE)))
            {
                AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_SendMsgToClient failed.\n"));
            }
            else
            {
                AVCU_CDM_DIAG_LOG_INFO(("AVCU CDM server sent create decrypter reply back to client id = 0x%x, status=0x%x",
                                        clientId, reply_msg.status));
            }

            status = reply_msg.status;

            break;
        }
        case AVCU_CDM_IPC_MSG_TO_SVR_GENERATE_KEY:
            AVCU_CDM_Server_GenerateKey( (const uint8_t *)session_msg, msg_size);
            status = AVCU_CDM_API_STATUS_OK;
            break;

        case AVCU_CDM_IPC_MSG_TO_SVR_PROVISION_RESPONSE_UPDATE:
            /* provisionDataBuff */
            if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcExtractVarData(
                                                                    &session_msg->payload.provisionResponseUpdateInfo.provisionDataBuff,
                                                                    &session_msg->payload.provisionResponseUpdateInfo.vszMem) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve MediaKeyUpdate data from IPC"));
            }
            else
            {
                AVCU_CDM_Server_ProvisionResponseUpdate( (const uint8_t *)session_msg, msg_size);
                status = AVCU_CDM_API_STATUS_OK;
            }
            break;

        case AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_UPDATE:
            /* licenseDataBuff */
            if( AVCU_CDM_API_STATUS_OK != AVCU_CDM_IpcExtractVarData(
                                                                    &session_msg->payload.mediaKeyUpdateInfo.licenseDataBuff,
                                                                    &session_msg->payload.mediaKeyUpdateInfo.vszMem) )
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Failed to retrieve MediaKeyUpdate data from IPC"));
            }
            else
            {
                AVCU_CDM_Server_MediaKeyUpdate( (const uint8_t *)session_msg, msg_size);
                status = AVCU_CDM_API_STATUS_OK;
            }
            break;

        case AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_CLOSE:
            AVCU_CDM_Server_MediaKeyClose( (const uint8_t *)session_msg, msg_size);
            status = AVCU_CDM_API_STATUS_OK;
            break;

        case AVCU_CDM_IPC_MSG_TO_SVR_MEDIA_KEY_REMOVE:
            AVCU_CDM_Server_MediaKeyRemove( (const uint8_t *)session_msg, msg_size);
            status = AVCU_CDM_API_STATUS_OK;
            break;

        case AVCU_CDM_IPC_MSG_TO_SVR_SET_AVCU_SESSION:
            {
                AVCU_CDM_IPC_MESSAGE reply_msg={0};

                reply_msg.status = AVCU_CDM_API_SetAVCUSession(session_msg->payload.setAvcuSession.cdmInstance, session_msg->payload.setAvcuSession.avcuSessionHandle);

                if(AVCU_CDM_API_STATUS_OK != reply_msg.status)
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("Set AVCU Session failed"));
                }

                status = reply_msg.status;

                if(AVCU_CDM_API_STATUS_OK != AVCU_CDM_SVR_SendMsgToClient(clientId, AVCU_CDM_IPC_MSG_TO_CLI_SET_AVCU_SESSION, &reply_msg, sizeof(AVCU_CDM_IPC_MESSAGE)))
                {
                    AVCU_CDM_DIAG_LOG_ERROR(("AVCU_CDM_SVR_SendMsgToClient failed"));
                }
            }
            break;

        case AVCU_CDM_IPC_MSG_TO_SVR_SECURE_STOP_SERVICE:
            AVCU_CDM_Server_HandleSecureStop_Services( (const uint8_t *)session_msg, msg_size);
            status = AVCU_CDM_API_STATUS_OK;
            break;

        case AVCU_CDM_IPC_MSG_TO_SVR_REGISTER_CDM_SESSION_CALLBACK:
            status = AVCU_CDM_API_RegisterSessionCallback(session_msg->payload.registerCDMSessionInfo.cdmInstanceHandle, 
                                                                        (void *)session_msg->payload.registerCDMSessionInfo.userData, 
                                                                        session_msg->payload.registerCDMSessionInfo.cdmSessionCallback);

            if(AVCU_CDM_API_STATUS_OK != status)
            {
                AVCU_CDM_DIAG_LOG_ERROR(("Set CDM Session callback failed"));
            }
            break;

        default:
            AVCU_CDM_DIAG_LOG_ERROR(("Server received unexpected message type = 0x%x", session_msg->type.msgToServer_type));
            break;
     }

     AVCU_CDM_CHK_MEMPOOL_TERM(avcu_cdm_server_memory_pool, 1);

     AVCU_CDM_DIAG_LOG_FN_EXIT(status);
     return;
}


/* Stores the client id in the global variable */
static SYSTEM_STATUS AVCU_CDM_SVR_StoreClientId(uint8_t clientId)
{
    int i;
    int free_index = AVCU_CDM_IPC_MAX_CLIENTS;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SVR_StoreClientId");

    for(i = 0; i < AVCU_CDM_IPC_MAX_CLIENTS; i++)
    {
        if(g_svr_clientInfo[i].clientId == clientId)
        {
            break;
        }
        else if(g_svr_clientInfo[i].clientId == AVCU_CDM_SVR_IPC_INVALID_IPC_ID)
        {
            if(free_index == AVCU_CDM_IPC_MAX_CLIENTS)
            {
                /* we will store client id here, but continue searching in case we find the client id already stored in the array */
                free_index = i;
            }
        }
    }

    if(i < AVCU_CDM_IPC_MAX_CLIENTS)
    {
        DIAG_LOG_WARN(gAvcuCdmIpcSegmentId, ("ClientId %d already exists at position %d, so not storing once more", clientId, i));
    }
    else if(free_index == AVCU_CDM_IPC_MAX_CLIENTS)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("ERROR: Reached MAX IPC client registration (%d)", AVCU_CDM_IPC_MAX_CLIENTS));
        status = AVCU_CDM_API_STATUS_ERROR;
    }
    else
    {
        /* client id not found in the existing store, so storing it */
        g_svr_clientInfo[free_index].clientId = clientId;
        AVCU_CDM_DIAG_LOG_INFO(("Client Id %d stored in global variable at position %d", clientId, free_index));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/* Removes the client id from the global variable */
static SYSTEM_STATUS AVCU_CDM_SVR_RemoveClientId(uint8_t clientId)
{
    int i, j;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SVR_RemoveClientId");

    for(i = 0; i < AVCU_CDM_IPC_MAX_CLIENTS; i++)
    {
        if(g_svr_clientInfo[i].clientId == clientId)
        {
            g_svr_clientInfo[i].clientId = AVCU_CDM_SVR_IPC_INVALID_IPC_ID;

            for(j = 0; j < MAX_NUMBER_OF_CDM_INSTANCES; j++)
            {
                g_svr_clientInfo[i].instanceHandle[j] = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
            }

            AVCU_CDM_DIAG_LOG_INFO(("Client id: %d removed from global variable at position = 0x%x", clientId, i));
            break;
        }
    }
    if(i == AVCU_CDM_IPC_MAX_CLIENTS)
    {
        AVCU_CDM_DIAG_LOG_WARN(("WARN: Client Id: %d not found", clientId));
        status = AVCU_CDM_API_STATUS_ERROR;
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AVCU_CDM_SVR_GetClientIdByInstanceHandle(AVCU_CDM_API_INSTANCE_HANDLE instanceHandle, uint8_t *clientId)
{
    int i,j;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SVR_GetClientIdByInstanceHandle");

    for(i = 0; i < AVCU_CDM_IPC_MAX_CLIENTS; i++)
    {
        for(j = 0; j < MAX_NUMBER_OF_CDM_INSTANCES; j++)
        {
            if (g_svr_clientInfo[i].instanceHandle[j] == instanceHandle)
            {
                *clientId = g_svr_clientInfo[i].clientId;

                status = AVCU_CDM_API_STATUS_OK;
            }
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AVCU_CDM_SVR_StoreInstanceHandle(uint8_t clientId, AVCU_CDM_API_INSTANCE_HANDLE instanceHandle)
{
    int i, j;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SVR_StoreInstanceHandle");

    for(i = 0; i < AVCU_CDM_IPC_MAX_CLIENTS; i++)
    {
        if(g_svr_clientInfo[i].clientId == clientId)
        {
            break;
        }
    }

    if (i < AVCU_CDM_IPC_MAX_CLIENTS)
    {
        /* Find free entry to store given instance handle. */
        for(j = 0; j < MAX_NUMBER_OF_CDM_INSTANCES; j++)
        {
            if (g_svr_clientInfo[i].instanceHandle[j] == AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL)
            {
                g_svr_clientInfo[i].instanceHandle[j] = instanceHandle;

                status = AVCU_CDM_API_STATUS_OK;

                break;
            }
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AVCU_CDM_SVR_RemoveInstanceHandle(AVCU_CDM_API_INSTANCE_HANDLE instanceHandle)
{
    int i, j;
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_ERROR;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_SVR_RemoveInstanceHandle");

    for(i = 0; i < AVCU_CDM_IPC_MAX_CLIENTS; i++)
    {
        for(j = 0; j < MAX_NUMBER_OF_CDM_INSTANCES; j++)
        {
            if (g_svr_clientInfo[i].instanceHandle[j] == instanceHandle)
            {
                g_svr_clientInfo[i].instanceHandle[j] = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;

                status = AVCU_CDM_API_STATUS_OK;

                break;
            }
        }
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}
