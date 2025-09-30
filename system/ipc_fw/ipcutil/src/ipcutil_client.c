/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS IPC Util Server
*  Task/Module Name    :
*  File Name           :  ipcutil_server.c
*  Author              :
*  Originated          :
*
*  Description         :
*
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:     $$Date:   Jan 29 2012 16:26:10  $
*
******************************************************************************/

/*****************************************************************************
 Includes
 ****************************************************************************/
#include <stdio.h>
#include <semaphore.h>
#include <errno.h>
#include <fcntl.h>


#include "memman_api.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "ipcutil_msg.h"
#include "ipcutil_memman.h"
#include "ipcutil_ctx.h"
#include "diag_log.h"
#include "ucos.h"
#include "ipcutil.h"
#include "ipcutil_priv.h"

/*****************************************************************************
 Defines
 ****************************************************************************/
#define ITC_EV_SERVER_REQUEST           (0x01)
#define ITC_EV_SERVER_NOTIFICATION      (0x02)
#define ITC_EV_SERVER_EXIT              (0x03)

#define MAX_IPC_CLIENT_SUPPORTED        (15) /* 4 */

#define IPCUTIL_CONFIG_FILENAME                     ("ipc.cfg")
#define IPCUTIL_CONNECTED_CLIENT_THREAD             ("IPCUTIL_CLIENT_THREAD")
/* Defines the name for the configuration section in the config file */
#define IPC_CLIENT_CONFIG_SECTION_CLT_MEMORY_POOL      ("IPC_CLIENT_MEMORY")

/* NOTE: pool name should be less then 64 characters */
#define IPC_CLIENT_MEMORY_POOL_DEFAULT_NAME            ("IPC_CLIENT_MEMORY_POOL")
#define IPC_CLIENT_MEMORY_POOL_DEFAULT_FLAGS           (0u)
#define IPC_CLIENT_MEMORY_POOL_DEFAULT_INITIAL_SIZE    (512u*1024u)
#define IPC_CLIENT_MEMORY_POOL_DEFAULT_CHUNK_SIZE      (128u*1024u)

/*****************************************************************************
 Structure and Enums
 ****************************************************************************/
typedef struct INTERNAL_CLIENT_INFO_
{
    IPCUTIL_RequestHandler  req_handler;
    IPCUTIL_EventListener   event_handler;
    IPC_ClientVersion       version;
    IPC_ConnectionHandle    conn_handle;
    SYSTEMITC_API_QUEUE     itc_queue;
    SYSTEMUTIL_THR_Thread_t thread;
} INTERNAL_CLIENT_INFO;

/*****************************************************************************
 Static Variables
 ****************************************************************************/
static uint32_t             f_stack_array[1];
static uint16_t             f_client_count = 0;
static INTERNAL_CLIENT_INFO f_client[MAX_IPC_CLIENT_SUPPORTED] = {{0}};
static SYSTEMUTIL_CTX_Context f_client_context;

/*****************************************************************************
 Static Function declaration
 ****************************************************************************/
static void * ClientThread(void *arg);
static SYSTEM_STATUS IPCClientStartClientThread(INTERNAL_CLIENT_INFO *client_info);
static INTERNAL_CLIENT_INFO *IPCClientGetClientInfoThruVersion(IPC_ClientVersion version);
static SYSTEM_STATUS IPCClientListener(IPC_MessageId id, uint8_t *pl, uint16_t pl_sz,SYSTEMUTIL_CTX_Context ctx);
static void IPCClientRequestHandler(INTERNAL_CLIENT_INFO *client_info, uint8_t *pl, uint32_t pl_len);
static void IPCClientNotificationHandler(INTERNAL_CLIENT_INFO *client_info, uint8_t *pl, uint32_t pl_len);
static void IPCClientStoreResultAndSwitchContext(uint8_t *pl, uint16_t pl_len);

static void *IPCClient_Malloc(uint32_t size);
static SYSTEM_STATUS IPCClient_Free(void *ptr);
static int IPCClient_PrintMsg(char *msg);
static int IPCClient_PrintErr(char *msg);

/*****************************************************************************
 External Variables
 ****************************************************************************/
/** @brief DIAG_LOG segment handle */
extern DIAG_LOG_uiSegmentId_t g_IPCUTIL_segment;

/*****************************************************************************
 Function definition
 ****************************************************************************/
static void * ClientThread(void *arg)
{
    SYSTEM_STATUS ipc_status = SYSTEMITC_OK;
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    uintptr_t event;
    size_t pl_sz;
    uint32_t ret_val = 0;
    IPCUtil_Conn_Message    *msg;
    INTERNAL_CLIENT_INFO *client_info = (INTERNAL_CLIENT_INFO*)arg;

    IPC_UTIL_DBG_DECLARE("ClientThread");

    while (ipc_status == SYSTEMITC_OK)
    {
        /* wait for event */
        IPC_UTIL_DBG_INFO(("ClientThread : Pending on ITC Queue"));
        ipc_status = SYSTEMITC_API_PendEvent(&client_info->itc_queue, SYSTEMITC_API_PEND_FOREVER);

        if (ipc_status == SYSTEMITC_OK)
        {
            /* Read event*/
            pl_sz = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            ipc_status = SYSTEMITC_API_ReadEvent(&client_info->itc_queue, &event, &pl[0], &pl_sz);

            if (ipc_status == SYSTEMITC_OK)
            {
                msg = (IPCUtil_Conn_Message*)pl;
                switch (event)
                {
                case ITC_EV_SERVER_REQUEST:
                    IPC_UTIL_DBG_INFO(("ClientThread::ITC_EV_SERVER_REQUEST:: Version:%d::conn_handle[%d]", client_info->version,client_info->conn_handle));
                    IPCClientRequestHandler(client_info, msg->msg_buff, msg->msg_length);
                    break;

                case ITC_EV_SERVER_NOTIFICATION:
                    IPC_UTIL_DBG_INFO(("ClientThread::ITC_EV_SERVER_NOTIFICATION:: Version:%d::conn_handle[%d]", client_info->version,client_info->conn_handle));
                    IPCClientNotificationHandler(client_info, msg->msg_buff, msg->msg_length);
                    break;

                case ITC_EV_SERVER_EXIT:
                    if (SYSTEMITC_API_DeleteEventQueue(&client_info->itc_queue) != SYSTEMITC_OK)
                    {
                        IPC_UTIL_DBG_ERROR(("IPCClient_Term SYSTEMITC_API_DeleteEventQueue() Failed"));
                    }
                    ipc_status = SYSTEMITC_NOT_OK;
                    break;
                }

                if(msg->msg_buff)
                {
                    msg->context->freeFn(msg->msg_buff);
                }
            }
            else
            {
                IPC_UTIL_DBG_ERROR(("ClientThread: Failed to read the event queue"));
            }
        }
        else
        {
            IPC_UTIL_DBG_ERROR(("ClientThread: Failed to pend on event queue"));
        }
    }

    SYSTEMUTIL_THR_Exit((void *)&ret_val);

    IPC_UTIL_DBG_ERROR(("ClientThread: Thread Q Failed, Exiting from Thread"));
    return 0;
}

static SYSTEM_STATUS IPCClientStartClientThread(INTERNAL_CLIENT_INFO *client_info)
{
    SYSTEM_STATUS status = IPC_CLIENT_STATUS_ERROR;

    IPC_UTIL_DBG_DECLARE("IPCClientStartClientThread");

    if (SYSTEMITC_API_CreateEventQueue(&client_info->itc_queue) != SYSTEMITC_OK)
    {
        IPC_UTIL_DBG_ERROR(("IPCClientStartClientThread SYSTEMITC_API_CreateEventQueue() Failed"));
    }

    /* Creating client thread for each client connected to server */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&(client_info->thread),
        IPCUTIL_CONFIG_FILENAME, IPCUTIL_CONNECTED_CLIENT_THREAD)))
    {
        IPC_UTIL_DBG_ERROR(("IPCClientStartClientThread: SYSTEMUTIL_THR_InitThreadParamFromConfigFile: Failed"));
        return status;
    }
    else
    {
        IPC_UTIL_DBG_INFO(("IPCClientStartClientThread: Task:%s, Priority:%d, StackSize:%d",
            IPCUTIL_CONNECTED_CLIENT_THREAD, client_info->thread.prio,
            client_info->thread.stacksize));
    }

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_SetDetachState(&client_info->thread,
        SYSTEMUTIL_THR_STATE_JOINABLE)))
    {
        IPC_UTIL_DBG_ERROR(("IPCClientStartClientThread: SYSTEMUTIL_THR_SetDetachState: Failed"));
        return status;
    }

    /* Dummy stack array, not used in ucos_wrap */
    client_info->thread.stackbase = (uint32_t *)&f_stack_array;

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Create(&client_info->thread, IPCUTIL_CONNECTED_CLIENT_THREAD,
        ClientThread, (void *)client_info, f_client_context)))
    {
        IPC_UTIL_DBG_ERROR(("IPCClientStartClientThread: SYSTEMUTIL_THR_Create: Failed"));
        return status;
    }
    else
    {
        status = IPC_CLIENT_STATUS_OK;
        IPC_UTIL_DBG_INFO(("IPCClientStartClientThread: Task:%s Created", IPCUTIL_CONNECTED_CLIENT_THREAD));
    }

    return status;
}

static INTERNAL_CLIENT_INFO *IPCClientGetClientInfoThruVersion(IPC_ClientVersion version)
{
    uint8_t idx = 0;

    IPC_UTIL_DBG_DECLARE("IPCClientGetClientInfoThruVersion");

    for (idx = 0; idx < MAX_IPC_CLIENT_SUPPORTED; idx++)
    {
        if (f_client[idx].version == version)
            break;
    }

    return (idx < MAX_IPC_CLIENT_SUPPORTED) ? &f_client[idx] : 0;
}

static SYSTEM_STATUS IPCClientListener(IPC_MessageId id, uint8_t *pl, uint16_t pl_sz,SYSTEMUTIL_CTX_Context ctx)
{
    IPC_UTIL_DBG_DECLARE("IPCClientListener");
    IPCUtil_Conn_Message    msg;

    switch (id)
    {
    case IPC_REQUEST:
    case IPC_NOTIFICATION:
    {
        SYSTEM_STATUS   status = 0;
        INTERNAL_CLIENT_INFO    *client = 0;
        IPC_ClientVersion   version = *((uint32_t*)(pl + BYTE_SHIFT_FOR_CLIENT_VERSION));

        IPC_UTIL_DBG_INFO(("IPCClient_Listener: msgId[0x%x], client_version:%d", id, version));
        client = IPCClientGetClientInfoThruVersion(version);

        if (!client)
        {
            IPC_UTIL_DBG_ERROR(("IPCClient_Listener: Client not found. Version:%d", version));
        }
        else
        {
            msg.msg_buff    = pl;
            msg.msg_length  = pl_sz;
            msg.context     = ctx;

            status = SYSTEMITC_API_PostEvent(&(client->itc_queue), (id == IPC_REQUEST) ?
                                                ITC_EV_SERVER_REQUEST : ITC_EV_SERVER_NOTIFICATION, &msg, sizeof(msg));

            IPC_UTIL_DBG_INFO(("IPCClient_Listener: SYSTEMITC_API_PostEvent: status:[0x%x], length:%d", status, pl_sz));
        }
    }
    break;

    case IPC_RESPONSE:
        IPCClientStoreResultAndSwitchContext(pl, pl_sz);
        ctx->freeFn(pl);
        break;

    default:
        break;
    }

    return 0;
}

IPCUTIL_CLIENT_HANDLE IPCClient_Create(IPC_CLIENT_INFO *ipc_client_info)
{
    SYSTEM_STATUS           status = IPC_CLIENT_STATUS_OK;
    IPC_ComponentVersion    version;
    IPC_ConnectionHandle    conn_handle;
    IPCUTIL_CLIENT_HANDLE   ipc_client_handle = -1;
    INTERNAL_CLIENT_INFO    *client_info = 0;
    uint8_t                 srv_proc[128] = {0};
    uint8_t                 srv_proc_len = 0;
    uint8_t                 free_client_idx;
    uint8_t                 clientthread_infoname[4*MAX_IPC_NAME_LENGTH];
#ifdef MULTI_PROCESS_VGV_VGC_SYNC_NAMED_FIFO_SOLUTION
    int                     write_fifo_fd = -1; /*!< \brief File descriptor for write side of queue. */
    uint32_t                bytes_written = 0;
#else
    sem_t                   *sem;
#endif

    IPC_UTIL_DBG_DECLARE("IPCClient_Create");

    if (f_client_count >= MAX_IPC_CLIENT_SUPPORTED || !ipc_client_info || !ipc_client_info->req_handler
        || !ipc_client_info->event_handle)
    {
        status = IPC_CLIENT_STATUS_ERROR;
        goto Exit;
    }

    if (f_client_count == 0)
    {
        /* Client context will be created only once. */
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&f_client_context, IPCClient_Malloc,
            IPCClient_Free, IPCClient_PrintMsg, IPCClient_PrintErr)))
        {
            IPC_UTIL_DBG_ERROR(("IPCClient_Create: SYSTEMUTIL_CTX_ContextCreate: Failed"));
            status = IPC_CLIENT_STATUS_ERROR;
            goto Exit;
        }
    }

    /* Error condition is already checked in the begining */
    for (free_client_idx = 0; free_client_idx < MAX_IPC_CLIENT_SUPPORTED; free_client_idx++)
    {
        if (f_client[free_client_idx].conn_handle == 0)
        {
            client_info = &f_client[free_client_idx];
            break;
        }
    }

    if (free_client_idx >= MAX_IPC_CLIENT_SUPPORTED)
    {
        status = IPC_CLIENT_STATUS_ERROR;
        goto Exit;
    }

    IPC_UTIL_DBG_INFO(("IPCClient_Create Free Client Index:%d", free_client_idx));
    IPC_UTIL_DBG_INFO(("IPCClient_Create::interface_name[%s]\n",ipc_client_info->interface_name));

    strcpy((char *)srv_proc, (char *)ipc_client_info->server_process_name);
    srv_proc_len = strlen((char *)ipc_client_info->server_process_name);
    srv_proc[srv_proc_len] = '_';
    srv_proc[srv_proc_len + 1] =  ipc_client_info->server_comp_name_index;

    IPC_UTIL_DBG_INFO(("IPCClient_Create::server_comp_name_index[%d],server_process_name[%s]",ipc_client_info->server_comp_name_index,ipc_client_info->server_process_name));
    IPC_UTIL_DBG_INFO(("IPCClient_Create Server Process:%s", srv_proc));

    snprintf( (char *)clientthread_infoname, 4*MAX_IPC_NAME_LENGTH,
            "%s_%s_%s_IPCUTIL_CLIENT_THREAD", ipc_client_info->process_name,
            ipc_client_info->server_process_name, ipc_client_info->interface_name );

    if (IPC_CLIENT_Init() != IPC_CLIENT_STATUS_OK)
    {
        IPC_UTIL_DBG_ERROR(("IPCClient_Create IPC_CLIENT_Init() Failed"));
    }
    else if(IPC_CLIENT_Open(srv_proc, ipc_client_info->interface_name,
        clientthread_infoname, ipc_client_info->version, IPCClientListener,
        &conn_handle, &version) != IPC_CLIENT_STATUS_OK)
    {
        IPC_UTIL_DBG_ERROR(("IPCClient_Create IPC_CLIENT_Open() Failed"));
    }
    else
    {
        ipc_client_handle = (IPCUTIL_CLIENT_HANDLE)(&f_client[free_client_idx]);
        f_client[free_client_idx].req_handler = ipc_client_info->req_handler;
        f_client[free_client_idx].event_handler = ipc_client_info->event_handle;
        f_client[free_client_idx].version = ipc_client_info->version;
        f_client[free_client_idx].conn_handle = conn_handle;
        f_client_count++;
        if (IPCClientStartClientThread(client_info) != IPC_CLIENT_STATUS_OK)
        {
            IPC_UTIL_DBG_ERROR(("IPCClient_Create SYSTEMITC_API_CreateEventQueue() Failed"));
            status = IPC_CLIENT_STATUS_ERROR;
            goto Exit;
        }

        IPC_UTIL_DBG_INFO(("IPCClient_Create Initialized Successfully Conn Handle:%d", conn_handle));
        IPC_UTIL_DBG_INFO(("IPCClient_Create Initialized Successfully free_client_idx:%d", free_client_idx));
        IPC_UTIL_DBG_INFO(("IPCClient_Create Initialized Successfully f_client_count:%d", f_client_count));
        IPC_UTIL_DBG_INFO(("IPCClient_Create Initialized Successfully ipc_client_info->version:%d", ipc_client_info->version));
    }

Exit:
    if (status == IPC_CLIENT_STATUS_ERROR)
        ipc_client_handle = -1;
    if((strcmp((char *)ipc_client_info->interface_name,(char *)"VGV_VGC_IPCUTIL_INTERFACE") == 0) && (ipc_client_handle != -1))
    {
#ifdef MULTI_PROCESS_VGV_VGC_SYNC_NAMED_FIFO_SOLUTION
        write_fifo_fd = open( VGV_VGC_SYNC_FIFO, (int)((unsigned int)O_WRONLY | (unsigned int)O_NONBLOCK) );
        if (write_fifo_fd == -1)
        {
            IPC_UTIL_DBG_INFO(("IPCClient_Create: Named Write Fifo open failed"));
            return IPC_SERVER_STATUS_ERROR;
        }
        else
        {
            IPC_UTIL_DBG_INFO(("IPCClient_Create: Named Write Fifo openned Successfully: write_fifo_fd[%d]",write_fifo_fd));
        }

        bytes_written = write(write_fifo_fd, (char *)VGV_VGC_SYNC_FIFO_SAMPLE_PAYLOAD, MAX_FIFO_SAMPLE_PAYLOAD_LENGTH);

        if (bytes_written == -1)
        {
            if (errno == EINTR)
            {
                bytes_written = 0;
                IPC_UTIL_DBG_INFO(("IPCClient_Create: Write to named fifo failed : bytes_written == 0"));
            }
            else
            {
                IPC_UTIL_DBG_INFO(("IPCClient_Create: Write to named fifo failed "));
            }
            close(write_fifo_fd);
            return IPC_SERVER_STATUS_ERROR;
        }
        else
        {
            IPC_UTIL_DBG_INFO(("IPCClient_Create: Writing into named fifo success : bytes_written [%d]",bytes_written));
        }
        close(write_fifo_fd);
#else
        IPC_UTIL_DBG_INFO(("IPCClient_Create::exicuting VGV_VGC_SYNC_SEMAPHORE"));

        sem = sem_open(VGV_VGC_SYNC_SEMAPHORE, O_CREAT, 0777, 0);
        if(sem == SEM_FAILED)
        {
            IPC_UTIL_DBG_ERROR(("IPCClient_Create::sem_open SEM_FAILED::errno[%d],errno_str[%s]",errno,strerror(errno)));
        }
        else
        {
            if(sem_post(sem) < 0)
            {
                IPC_UTIL_DBG_ERROR(("IPCClient_Create::sem_post ::errno[%d],errno_str[%s]",errno,strerror(errno)));
            }
            if(sem_close(sem) < 0)
            {
                IPC_UTIL_DBG_ERROR(("IPCClient_Create::sem_close ::errno[%d],errno_str[%s]",errno,strerror(errno)));
            }
        }
        IPC_UTIL_DBG_INFO(("IPCClient_Create:: exicuted VGV_VGC_SYNC_SEMAPHORE"));
#endif /*MULTI_PROCESS_VGV_VGC_SYNC_NAMED_FIFO_SOLUTION*/
    }
    return ipc_client_handle;
}

SYSTEM_STATUS IPCClient_SendSyncMsg(IPCUTIL_CLIENT_HANDLE h, IPCUtil_Message *ipc_msg)
{
    UBYTE ThreadPrio;
    uint32_t status = -1;
    IPCUtil_Context *ctx;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)ipc_msg;
    INTERNAL_CLIENT_INFO *client_info = (INTERNAL_CLIENT_INFO *)h;

    IPC_UTIL_DBG_DECLARE("IPCClient_SendSyncMsg");

    if ( !client_info || !msg )
    {
        IPC_UTIL_DBG_ERROR(("IPCClient_SendSyncMsg: Invalid Params"));
        return -1;
    }
    else
    {
        ctx = IPCUtil_GetFreeSyncIpcCtx();

        if (ctx == 0)
        {
            IPC_UTIL_DBG_ERROR(("IPCClient_SendSyncMsg: Wrong Context"));
            return -1;
        }

        ctx->out_buff = msg->out_buff;
        ctx->out_size = &msg->out_size;
        *((uint32_t *)((uint8_t *)msg->msg_id + BYTE_SHIFT_FOR_CLIENT_VERSION)) = client_info->version;
        *((uint8_t *)msg->msg_id + BYTE_SHIFT_FOR_CONTEXT_ID) = ctx->id;

        ThreadPrio = OSGetTaskID();
        IPC_UTIL_DBG_INFO(("IPCClient_SendSyncMsg calling Context priority %d", ThreadPrio));
        *((uint32_t *)((uint8_t *)msg->msg_id + BYTE_SHIFT_FOR_CALLER_THREAD_ID)) = ThreadPrio; /* get the caller task priority */

#ifdef PRINT_MSG
        {
            uint8_t ind = 0;
            uint8_t *buff;

            buff = (uint8_t *)msg->msg_id;
            IPC_UTIL_DBG_INFO(("Message size: [%d]", (msg->filled_byte + sizeof(uint32_t)+ sizeof(uint8_t))));

            while (ind < (msg->filled_byte + sizeof(uint32_t)+ sizeof(uint8_t)))
            {
                IPC_UTIL_DBG_INFO(("\nbuff[%d][%d]", ind, buff[ind++]));
            }
        }
#endif

        status = IPC_CLIENT_Send(client_info->conn_handle, IPC_REQUEST, (uint8_t *)msg->msg_id,
                (msg->filled_byte + EXTRA_MSG_SIZE));

        if( status == IPC_CLIENT_STATUS_OK )
        {
            sem_wait(&ctx->sem);
            /* Got Response from Server Process */
            status = ctx->ret_status;
        }
        else
        {
            IPC_UTIL_DBG_ERROR(("IPC_SERVER_Send: Failed"));
            status = -1;
        }

        IPCUtil_ReleaseSyncIpcCtx(ctx);
    }

    return status;
}

SYSTEM_STATUS IPCClient_SendMsg(IPCUTIL_CLIENT_HANDLE h, IPCUtil_Message *ipc_msg)
{
    UBYTE ThreadPrio;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)ipc_msg;
    INTERNAL_CLIENT_INFO *client_info = (INTERNAL_CLIENT_INFO *)h;

    IPC_UTIL_DBG_DECLARE("IPCClient_SendMsg");

    if ( !client_info || !msg )
    {
        IPC_UTIL_DBG_ERROR(("IPCClient_SendMsg: Invalid Params"));
        return -1;
    }
    else
    {
        *((uint32_t *)((uint8_t *)msg->msg_id + BYTE_SHIFT_FOR_CLIENT_VERSION)) = client_info->version;
        *((uint8_t *)msg->msg_id + BYTE_SHIFT_FOR_CONTEXT_ID) = 0;

        ThreadPrio = OSGetTaskID();
        *((uint32_t *)((uint8_t *)msg->msg_id + BYTE_SHIFT_FOR_CALLER_THREAD_ID)) = ThreadPrio; /* get the caller task priority */

#ifdef PRINT_MSG
        {
            uint8_t ind = 0;
            uint8_t *buff;

            buff = (uint8_t *)msg->msg_id;
            IPC_UTIL_DBG_INFO(("Message size: [%d]", (msg->filled_byte + sizeof(uint32_t)+ sizeof(uint8_t))));

            while (ind < (msg->filled_byte + sizeof(uint32_t)+ sizeof(uint8_t)))
            {
                IPC_UTIL_DBG_INFO(("\nbuff[%d]:[%d]", ind, buff[ind++]));
            }
        }
#endif

        IPC_CLIENT_Send(client_info->conn_handle, IPC_NOTIFICATION, (uint8_t *)msg->msg_id,
            (msg->filled_byte + EXTRA_MSG_SIZE));
    }

    return 0;
}

SYSTEM_STATUS IPCClient_Term(IPCUTIL_CLIENT_HANDLE h)
{
    uint8_t                 free_client_idx;
    SYSTEM_STATUS status = IPC_CLIENT_STATUS_OK;
    uint8_t err_count    = 0U;
    INTERNAL_CLIENT_INFO *client_info = (INTERNAL_CLIENT_INFO *)h;
    IPCUtil_Conn_Message    msg;

    IPC_UTIL_DBG_DECLARE("IPCClient_Term");

    if( client_info )
    {
        IPC_CLIENT_Close(client_info->conn_handle);

        IPC_UTIL_DBG_INFO(("IPCClient_Term: Requested to terminate connection with IPC Server."));


        IPC_UTIL_DBG_INFO(("IPCClient_Term: Before Client Close, total: f_client_count:%d", f_client_count));
        f_client_count--;
        status = IPC_CLIENT_Term();
        if (IPC_CLIENT_STATUS_OK != status)
        {
            err_count++;
        }

        msg.msg_buff    = NULL;
        msg.msg_length  = 0;
        msg.context     = NULL;

        status = SYSTEMITC_API_PostEvent(&client_info->itc_queue, ITC_EV_SERVER_EXIT, &msg, sizeof(msg));
        if (SYSTEMITC_OK != status)
        {
            err_count++;
        }
        IPC_UTIL_DBG_INFO(("IPCClient_Term: SYSTEMITC_API_PostEvent: status:[0x%x]", status));

        for (free_client_idx = 0; free_client_idx < MAX_IPC_CLIENT_SUPPORTED; free_client_idx++)
        {
            if (f_client[free_client_idx].conn_handle == client_info->conn_handle)
            {
                f_client[free_client_idx].conn_handle = 0;
                break;
            }
        }
    }
    else
    {
        IPC_UTIL_DBG_ERROR(("IPCClient_Term: Invalid handler"));
        err_count++;
    }

    status = (0 == err_count) ? IPC_CLIENT_STATUS_OK : IPC_CLIENT_STATUS_ERROR;
    IPC_UTIL_DBG_FN_EXIT(status);
    return status;
}

static void IPCClientRequestHandler(INTERNAL_CLIENT_INFO *client_info, uint8_t *pl, uint32_t pl_sz)
{
#ifdef PRINT_MSG
    uint8_t idx = 0;
#endif

    uint8_t ctx_id = 0;
    uint32_t msg_id = 0;
    IPCUtil_Int_Message msg;
    SYSTEM_STATUS status = IPC_CLIENT_STATUS_ERROR;

    IPC_UTIL_DBG_DECLARE("IPCClientRequestHandler");

    IPC_UTIL_DBG_INFO(("IPCClientRequestHandler pl_sz:%d", pl_sz));

    memset(&msg, 0x00, sizeof(IPCUtil_Int_Message));
#ifdef PRINT_MSG
    IPC_UTIL_DBG_INFO(("IPCClient: Message size: [%d]", pl_sz));
    while (idx < pl_sz)
    {
        IPC_UTIL_DBG_INFO(("\npl[%d]=[%d]", idx, pl[idx++]));
    }
#endif

    msg_id = *((uint32_t *)pl);
    ctx_id = *((uint8_t *)pl + BYTE_SHIFT_FOR_CONTEXT_ID);
    pl += EXTRA_MSG_SIZE;
    pl_sz -= EXTRA_MSG_SIZE;

    IPC_UTIL_DBG_INFO(("IPCClientRequestHandler: msg_id:%d, ctx:%d", msg_id, ctx_id));
    if (client_info->req_handler)
    {
        status = client_info->req_handler(msg_id, pl, pl_sz, (IPCUtil_Message *)&msg);
    }
    else
    {
        IPC_UTIL_DBG_ERROR(("IPCClientRequestHandler: Request Handler is not specified."));
    }

    /* If message is not allocated, allocate a dummy message inside for free the sync request block in request side */
    if(msg.msg_id == NULL)
        IPCUtil_AllocateMessage((IPCUtil_Message *)&msg, 0, 0);

        *((uint32_t *)((uint8_t *)(msg.msg_id) + BYTE_SHIFT_FOR_CLIENT_VERSION)) = client_info->version;
        *((uint8_t *)(msg.msg_id) + BYTE_SHIFT_FOR_CONTEXT_ID) = ctx_id;

#ifdef PRINT_MSG
        for (idx = 0, pl = msg.msg_id; idx < (msg.filled_byte + EXTRA_MSG_SIZE); idx++)
        {
            IPC_UTIL_DBG_INFO(("\npl[%d]=[%d]", idx, pl[idx]));
        }
        IPC_UTIL_DBG_INFO(("\n filled Bytes:%d\n", msg.filled_byte));
#endif

        IPC_CLIENT_Send(client_info->conn_handle, IPC_RESPONSE, (uint8_t *)msg.msg_id,
            (uint16_t)msg.filled_byte + EXTRA_MSG_SIZE);

    IPCUtil_FreeMessage((IPCUtil_Message *)&msg);

   return;
}

static void IPCClientNotificationHandler(INTERNAL_CLIENT_INFO *client_info, uint8_t *pl, uint32_t pl_sz)
{
#ifdef PRINT_MSG
    uint8_t idx = 0;
#endif
    uint32_t msg_id = 0;

    IPC_UTIL_DBG_DECLARE("IPCClientNotificationHandler");

    IPC_UTIL_DBG_INFO(("IPCClientNotificationHandler pl_sz:%d", pl_sz));

#ifdef PRINT_MSG
    while (idx < pl_sz)
    {
        IPC_UTIL_DBG_INFO(("\npl[%d]=[%d]", idx, pl[idx++]));
    }
#endif

    msg_id = *((uint32_t *)pl);
    pl += EXTRA_MSG_SIZE;
    pl_sz -= EXTRA_MSG_SIZE;

    IPC_UTIL_DBG_INFO(("IPCClientNotificationHandler: msg_id:%d", msg_id));

    if (client_info->event_handler)
    {
        client_info->event_handler(msg_id, pl, pl_sz);
    }
    else
    {
        IPC_UTIL_DBG_ERROR(("IPCClientNotificationHandler: Event Handler is not specified."));
    }
}

static void IPCClientStoreResultAndSwitchContext(uint8_t *pl, uint16_t pl_sz)
{
    uint32_t msg_id = 0;
    uint8_t ctx_idx = 0;
    IPCUtil_Context *ctx = NULL;

    IPC_UTIL_DBG_DECLARE("IPCClientStoreResultAndSwitchContext");

    msg_id = *((uint32_t *)pl);
    ctx_idx = *((uint8_t *)pl + BYTE_SHIFT_FOR_CONTEXT_ID);
    pl += EXTRA_MSG_SIZE;
    pl_sz -= EXTRA_MSG_SIZE;

    ctx = IPCUtil_GetIpcCtx(ctx_idx);

    IPC_UTIL_DBG_INFO(("IPCClientStoreResultAndSwitchContext: pl_len[%d] ctx_idx:%d msg_id:%d ctx->out_buff:%u",
        pl_sz, ctx_idx, msg_id, ctx->out_buff));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &ctx->ret_status);
    pl_sz -= (uint16_t)sizeof(uint32_t);

    IPC_UTIL_DBG_INFO(("IPCClientStoreResultAndSwitchContext: ctx->ret_status:%d", ctx->ret_status));

    if (ctx->out_buff != NULL)
    {
        IPC_UTIL_DBG_INFO(("IPCClientStoreResultAndSwitchContext: ctx->outsize:%d", *(ctx->out_size)));
        if (*(ctx->out_size) >= pl_sz)
        {
            memcpy((void *)ctx->out_buff, (void *)pl, pl_sz);
            *(ctx->out_size) = pl_sz;
            IPC_UTIL_DBG_INFO(("IPCClientStoreResultAndSwitchContext: Copy Done"));
        }
        else
        {
            ctx->ret_status = -1;
            IPC_UTIL_DBG_ERROR(("IPCClientStoreResultAndSwitchContext: Buffer is not enough to hold payload"));
        }
    }

    sem_post(&(ctx->sem));
}

static void *IPCClient_Malloc(uint32_t size)
{
    IPC_UTIL_DBG_DECLARE("IPCClient_Malloc");

    IPC_UTIL_DBG_INFO(("IPCClient_Malloc:%d\n", size));
    return malloc(size);
}

static SYSTEM_STATUS IPCClient_Free(void *ptr)
{
    IPC_UTIL_DBG_DECLARE("IPCClient_Free");

    if (ptr)
        free(ptr);

    return 0;
}

static int IPCClient_PrintMsg(char *msg)
{
    IPC_UTIL_DBG_DECLARE("IPCClient_PrintMsg");

    msg = msg;
    IPC_UTIL_DBG_INFO(("IPCClient_PrintMsg %s", msg));
    return 0;
}

static int IPCClient_PrintErr(char *msg)
{
    IPC_UTIL_DBG_DECLARE("IPCClient_PrintErr");

    msg = msg;
    IPC_UTIL_DBG_ERROR(("IPCClient_PrintErr %s", msg));
    return 0;
}


