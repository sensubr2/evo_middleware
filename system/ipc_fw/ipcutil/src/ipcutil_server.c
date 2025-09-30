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


#include "ipc_client.h"
#include "ipc_server.h"
#include "memman.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "ipcutil_msg.h"
#include "ipcutil_memman.h"
#include "ipcutil_ctx.h"
#include "ipcutil.h"
#include "ipcutil_priv.h"
#include "systemconfig.h"
#include "systemconfig_common.h"
#include "diag_log.h"
#include "ucos.h"

#ifdef MULTI_PROCESS_VGV_VGC_SYNC_NAMED_FIFO_SOLUTION
    /* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/*****************************************************************************
 Defines
 ****************************************************************************/
#define ITC_EV_CLIENT_REQUEST                       0x01
#define ITC_EV_CLIENT_NOTIFICATION                  0x02
#define ITC_EV_CLIENT_EXIT                          0x03

#define IPCUTIL_CONFIG_FILENAME                     ("ipc.cfg")
#define IPCUTIL_PROCESS_CONFIG_FILENAME             ("process.cfg")
#define IPCUTIL_CONNECTED_CLIENT_THREAD             ("IPCUTIL_CLIENT_THREAD")

#define MAX_IPC_SERVER_SUPPORTED                    5
#define MAX_IPC_CLIENTS                             (MAX_IPC_SERVER_SUPPORTED * \
                                                    MAX_IPC_INTERFACE_SUPPORTED * \
                                                    MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED)

/*****************************************************************************
 Structure and Enums
 ****************************************************************************/
#if 0

typedef struct CONNECTED_CLIENT_THREAD_
{
    SYSTEMITC_API_QUEUE     itc_queue;
    SYSTEMUTIL_THR_Thread_t thread;
} CONNECTED_CLIENT_THREAD;

typedef struct CONNECTED_CLIENT_INFO_
{
    uint8_t                     server_idx;
    uint8_t                     interface_idx;
    uint8_t                     client_idx;
    uint8_t                     interface_name[MAX_IPC_NAME_LENGTH];
    IPC_ClientVersion           version;
    IPC_ConnectionHandle        conn_handle;
    uint8_t                     thread_count;
    CONNECTED_CLIENT_THREAD     threads[MAX_IPC_CLIENT_ENTITIES+1];
} CONNECTED_CLIENT_INFO;

typedef struct SERVER_INTERFACE_INFO_
{
    uint8_t                 interface_name[MAX_IPC_NAME_LENGTH];
    CONNECTED_CLIENT_INFO   *client_info[MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED];
    IPCUTIL_RequestHandler  req_handler;
    IPCUTIL_EventListener   event_handler;
} SERVER_INTERFACE_INFO;

typedef struct INTERNAL_SERVER_INFO_
{
    IPC_SERVER_INFO         srv_info;
    IPC_SERVER_Address      ipc_address;
    IPC_SERVER_Handle       ipc_handle;
    SERVER_INTERFACE_INFO   srv_intf[MAX_IPC_INTERFACE_SUPPORTED];
    uint8_t                 intf_count;
} INTERNAL_SERVER_INFO;

#endif


/*****************************************************************************
 Static Function declaration
 ****************************************************************************/
static INTERNAL_SERVER_INFO  f_server[MAX_IPC_SERVER_SUPPORTED];
static uint16_t              f_server_count = 0;
static CONNECTED_CLIENT_INFO f_client[MAX_IPC_SERVER_SUPPORTED * MAX_IPC_INTERFACE_SUPPORTED * MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED] = {{0}};
static SYSTEMUTIL_CTX_Context f_server_context;

static void *IPCServer_Malloc(uint32_t size);
static SYSTEM_STATUS IPCServer_Free(void *ptr);
static int IPCServer_PrintMsg(char *msg);
static int IPCServer_PrintErr(char *msg);

static void *ClientThread(void *arg);
static SYSTEM_STATUS StartClientThread(CONNECTED_CLIENT_INFO *client_info, uint8_t  *clientthread_id);
static SYSTEM_STATUS ServerControlListener(IPC_SERVER_ControlEvent event,
    uint8_t *interfaceName, uint8_t  *clientthread_id, IPC_ClientVersion version, IPC_ConnectionHandle conn_handle);
SYSTEM_STATUS ServerListener(IPC_ConnectionHandle connectionHandle,
    IPC_MessageId msgId, uint8_t *message, uint16_t messageLen, SYSTEMUTIL_CTX_Context ctx);
static void ServerRequestHandler(CONNECTED_CLIENT_INFO *client_info, uint8_t *pl, uint32_t pl_sz);
static void ServerNotificationHandler(CONNECTED_CLIENT_INFO *client_info, uint8_t *pl, uint32_t pl_sz);
static void StoreResultAndSwitchContext(uint8_t *pl, uint32_t pl_sz);
static CONNECTED_CLIENT_INFO * UpdateClientInfo(uint8_t *interface_name,
    IPC_ClientVersion clientVersion, IPC_ConnectionHandle connectionHandle);
static CONNECTED_CLIENT_INFO *GetClientInfoThruConnHandle(IPC_ConnectionHandle conn_handle);

/*****************************************************************************
 External Variables
 ****************************************************************************/
/** @brief DIAG_LOG segment handle */
extern DIAG_LOG_uiSegmentId_t g_IPCUTIL_segment;

/*****************************************************************************
 Function definition
 ****************************************************************************/
SYSTEM_STATUS IPCServer_Init(IPC_SERVER_INFO *ipc_srv_info, IPCUTIL_SERVER_HANDLE *serverhandle)
{
    IPC_SERVER_Address      ipc_address;
    IPC_SERVER_Handle       ipc_handle;
    IPC_UTIL_DBG_DECLARE("IPCServer_Init");

    if (f_server_count >= MAX_IPC_SERVER_SUPPORTED || !ipc_srv_info ||
        !ipc_srv_info->listener || !serverhandle)
    {
        IPC_UTIL_DBG_ERROR(("IPCServer_Init: Invalid Parameter"));
        return IPC_SERVER_STATUS_ERROR;
    }

    if (!f_server_count)
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&f_server_context, IPCServer_Malloc,
        IPCServer_Free, IPCServer_PrintMsg, IPCServer_PrintErr)))
        {
            IPC_UTIL_DBG_ERROR(("IPCServer_Init: SYSTEMUTIL_CTX_ContextCreate: Failed"));
            return IPC_SERVER_STATUS_ERROR;
        }
    }

    IPC_UTIL_DBG_INFO(("IPCServer_Init:: comp_name:%s,ipc_srv_info->server_comp_name_index[%d]",ipc_srv_info->comp_name,ipc_srv_info->server_comp_name_index));

    if (IPC_SERVER_Init() != IPC_SERVER_STATUS_OK)
    {
        IPC_UTIL_DBG_ERROR(("IPCServer_Init IPC_SERVER_Init() Failed"));
        return IPC_SERVER_STATUS_ERROR;
    }
    else if(IPC_SERVER_Create(ipc_srv_info->comp_name, ipc_srv_info->version,
        ServerControlListener,ipc_srv_info->server_comp_name_index, &ipc_address, &ipc_handle) != IPC_SERVER_STATUS_OK)
    {
        IPC_UTIL_DBG_ERROR(("IPCServer_Init IPC_SERVER_Create() Failed"));
        return IPC_SERVER_STATUS_ERROR;
    }
    else
    {
        *serverhandle = (IPCUTIL_SERVER_HANDLE)(&f_server[f_server_count]);
        f_server[f_server_count].srv_info    = *ipc_srv_info;
        f_server[f_server_count].ipc_address = ipc_address;
        f_server[f_server_count].ipc_handle  = ipc_handle;
        f_server_count++;
        IPC_UTIL_DBG_INFO(("IPCServer_Init: Initialized Successfully"));
    }
    return IPC_SERVER_STATUS_OK;
}

SYSTEM_STATUS IPCServer_RegisterInterface(IPCUTIL_SERVER_HANDLE h, IPC_INTERFACE_INFO *intf_info)
{
    SYSTEM_STATUS   status = IPC_SERVER_STATUS_ERROR;
    INTERNAL_SERVER_INFO *srv_info = (INTERNAL_SERVER_INFO *)h;

    IPC_UTIL_DBG_DECLARE("IPCServer_RegisterInterface");

    if (!srv_info || !intf_info->name || !intf_info->req_handler || !intf_info->event_handle)
        goto Exit;

    if (srv_info->intf_count >= MAX_IPC_INTERFACE_SUPPORTED)
        goto Exit;

    if (IPC_SERVER_AddInterface(srv_info->ipc_handle, (const uint8_t*)intf_info->name,
        ServerListener) != IPC_SERVER_STATUS_OK)
    {
        IPC_UTIL_DBG_ERROR(("IPCServer_RegisterInterface IPC_SERVER_AddInterface() Failed"));
    }
    else
    {
        status = IPC_SERVER_STATUS_OK;
        /*TODO: Allocate memory for interface_name and copy */
        strcpy((char *)srv_info->srv_intf[srv_info->intf_count].interface_name, (const char *)intf_info->name);
        srv_info->srv_intf[srv_info->intf_count].req_handler = intf_info->req_handler;
        srv_info->srv_intf[srv_info->intf_count].event_handler = intf_info->event_handle;

        srv_info->intf_count++;
        IPC_UTIL_DBG_INFO(("IPCServer_RegisterInterface: successful: intf_count:%d",
            srv_info->intf_count));
    }

Exit:
    return status;
}

SYSTEM_STATUS IPCServer_SendSyncMsg(IPC_CONNECTED_CLIENT *client, IPCUtil_Message *ipc_msg)
{
    UBYTE threadPrio;
    uint32_t status = 0;
    IPCUtil_Context *ctx;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)ipc_msg;
    CONNECTED_CLIENT_INFO *client_info;

    IPC_UTIL_DBG_DECLARE("IPCServer_SendSyncMsg");

    if ( !client || !msg )
    {
        IPC_UTIL_DBG_ERROR(("IPCServer_SendSyncMsg: Invalid Params"));
        return -1;
    }
    else
    {
        client_info = (CONNECTED_CLIENT_INFO *)client->client_handle;

        ctx = IPCUtil_GetFreeSyncIpcCtx();

        if (ctx == 0)
        {
            IPC_UTIL_DBG_ERROR(("IPCServer_SendSyncMsg: Wrong Context"));
            return -1;
        }
        IPC_UTIL_DBG_INFO(("IPCServer_SendSyncMsg: "));
        ctx->conn_handle = client_info->conn_handle;
        ctx->out_buff = msg->out_buff;
        ctx->out_size = &msg->out_size;
        *((uint32_t *)((uint8_t *)msg->msg_id + BYTE_SHIFT_FOR_CLIENT_VERSION)) = client->version;
        *((uint8_t *)msg->msg_id + BYTE_SHIFT_FOR_CONTEXT_ID) = ctx->id;

        threadPrio = OSGetTaskID();
        *((uint32_t *)((uint8_t *)msg->msg_id + BYTE_SHIFT_FOR_CALLER_THREAD_ID)) = threadPrio; /* get the caller task priority */

        IPC_UTIL_DBG_INFO(("IPCServer_SendSyncMsg: MsgId:0x%x, Ctx Id:%d, Client Version:%d",
            *msg->msg_id, ctx->id, client->version));

#ifdef PRINT_MSG
        {
            uint8_t ind = 0;
            uint8_t *buff;

            buff = (uint8_t *)msg->msg_id;
            IPC_UTIL_DBG_INFO(("IPCServer: Message size: [%d]", (msg->filled_byte + EXTRA_MSG_SIZE)));

            while (ind < (msg->filled_byte + EXTRA_MSG_SIZE))
            {
                IPC_UTIL_DBG_INFO(("\nbuff[%d][%d]", ind, buff[ind++] ));
            }
        }
#endif

        IPC_UTIL_DBG_INFO(("IPCServer_SendSyncMsg: Conn Handle:%d", client_info->conn_handle));
        status = IPC_SERVER_Send(client_info->conn_handle, IPC_REQUEST, (const uint8_t *)msg->msg_id,
            (msg->filled_byte + EXTRA_MSG_SIZE));

        if( status == IPC_SERVER_STATUS_OK )
        {
            sem_wait(&ctx->sem);
            /* Got Response from Client Process */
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

SYSTEM_STATUS IPCServer_SendMsg(IPC_CONNECTED_CLIENT *client, IPCUtil_Message *ipc_msg)
{
    UBYTE threadPrio;
    CONNECTED_CLIENT_INFO *client_info;
    IPCUtil_Int_Message *msg = (IPCUtil_Int_Message *)ipc_msg;

    IPC_UTIL_DBG_DECLARE("IPCServer_SendMsg");

    if ( !client || !msg )
    {
        IPC_UTIL_DBG_ERROR(("IPCServer_SendMsg: Invalid Params"));
        return -1;
    }
    else
    {
        client_info = (CONNECTED_CLIENT_INFO *)client->client_handle;

        *((uint32_t *)((uint8_t *)msg->msg_id + BYTE_SHIFT_FOR_CLIENT_VERSION)) = client->version;
        *((uint8_t *)msg->msg_id + BYTE_SHIFT_FOR_CONTEXT_ID) = 0;

        threadPrio = OSGetTaskID();
        *((uint32_t *)((uint8_t *)msg->msg_id + BYTE_SHIFT_FOR_CALLER_THREAD_ID)) = threadPrio; /* get the caller task priority */

#ifdef PRINT_MSG
        {
            uint8_t ind = 0;
            uint8_t *buff;

            buff = (uint8_t *)msg->msg_id;
            IPC_UTIL_DBG_INFO(("Message size: [%d]", (msg->filled_byte + EXTRA_MSG_SIZE)));

            while (ind < (msg->filled_byte + EXTRA_MSG_SIZE))
            {
                IPC_UTIL_DBG_INFO(("\nbuff[%d]:[%d]", ind, buff[ind++]));
            }
        }
#endif

        IPC_SERVER_Send(client_info->conn_handle, IPC_NOTIFICATION, (const uint8_t *)msg->msg_id,
            (msg->filled_byte + EXTRA_MSG_SIZE));
    }

    return 0;
}

SYSTEM_STATUS IPCServer_Term(IPCUTIL_SERVER_HANDLE h)
{
    uint8_t srv_idx = 0;
    SYSTEM_STATUS status = IPC_SERVER_STATUS_OK;
    INTERNAL_SERVER_INFO *srv_handle = (INTERNAL_SERVER_INFO *)h;

    IPC_UTIL_DBG_DECLARE("IPCServer_Term");

    if (srv_handle)
    {
        IPC_UTIL_DBG_INFO(("IPCServer_Term: Terminating Requested IPC Server."));
        status = IPC_SERVER_Terminate(srv_handle->ipc_handle);
        memset((void *)srv_handle, 0, sizeof(INTERNAL_SERVER_INFO));

        for (srv_idx = 0; srv_idx < MAX_IPC_SERVER_SUPPORTED; srv_idx++)
        {
            if (f_server[srv_idx].ipc_handle)
                break;
        }

        if (srv_idx == MAX_IPC_SERVER_SUPPORTED)
        {
            IPC_UTIL_DBG_INFO(("IPCServer_Term: Terminating IPC SERVER. Final Termination"));
            status = IPC_SERVER_Term();
        }
        f_server_count--;
    }
    else
    {
        IPC_UTIL_DBG_ERROR(("IPCServer_Term: Invalid arguments"));
        status = IPC_SERVER_STATUS_ERROR;
    }

    return status;
}

SYSTEM_STATUS IPCServer_SelfClientConnectionClose(IPC_CONNECTED_CLIENT *client)
{
    CONNECTED_CLIENT_INFO *client_info;

    SYSTEM_STATUS status = IPC_SERVER_STATUS_OK;

    IPC_UTIL_DBG_DECLARE("IPCServer_SelfClientConnectionClose");


    if(client)
    {
        client_info = (CONNECTED_CLIENT_INFO *)client->client_handle;
        if(client_info->conn_handle)
        {
            IPC_SERVER_CloseClientConnection(client_info->conn_handle);
            IPC_UTIL_DBG_INFO(("IPCServer_SelfClientConnectionClose: IPC_SERVER_ControlEventConnectionDestroyed "));
        }
        else
        {
            IPC_UTIL_DBG_ERROR(("IPCServer_SelfClientConnectionClose: Invalid Connection handle"));
            status = IPC_SERVER_STATUS_ERROR;
        }
    }
    else
    {
        IPC_UTIL_DBG_ERROR(("IPCServer_SelfClientConnectionClose: Invalid arguments"));
        status = IPC_SERVER_STATUS_ERROR;
    }

    return status;
}

static void * ClientThread(void *arg)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    
    uint8_t pl[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    
    uintptr_t *args_list = (uintptr_t *)arg;
    uintptr_t threadidx = *(args_list);
    size_t pl_sz;
    uintptr_t event;
    uint32_t ret_val = 0;
    IPCUtil_Conn_Message    *msg;

    CONNECTED_CLIENT_INFO *client_info = (CONNECTED_CLIENT_INFO *)*(++args_list);

    IPC_UTIL_DBG_DECLARE("ClientThread");

    IPCServer_Free(arg);

    while (status == SYSTEMITC_OK)
    {
        /* wait for event */
        IPC_UTIL_DBG_INFO(("ClientThread : Pending on ITC Queue"));
        status = SYSTEMITC_API_PendEvent(&client_info->threads[threadidx].itc_queue, SYSTEMITC_API_PEND_FOREVER);

        if (status == SYSTEMITC_OK)
        {
            /* Read event*/
            pl_sz = (uint32_t)SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&client_info->threads[threadidx].itc_queue, &event, &pl[0], &pl_sz);

            if (status == SYSTEMITC_OK)
            {
                msg = (IPCUtil_Conn_Message*)pl;
                switch (event)
                {
                case ITC_EV_CLIENT_REQUEST:
                    ServerRequestHandler(client_info, msg->msg_buff, msg->msg_length);
                    break;

                case ITC_EV_CLIENT_NOTIFICATION:
                    ServerNotificationHandler(client_info, msg->msg_buff, msg->msg_length);
                    break;
                case ITC_EV_CLIENT_EXIT:
                    if (SYSTEMITC_API_DeleteEventQueue(&(client_info->threads[threadidx].itc_queue)) != SYSTEMITC_OK)
                    {
                        IPC_UTIL_DBG_ERROR(("IPCClient_Term SYSTEMITC_API_DeleteEventQueue() Failed"));
                    }
                    status = SYSTEMITC_NOT_OK;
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

    return 0;
}

static SYSTEM_STATUS StartClientThread(CONNECTED_CLIENT_INFO *client_info, uint8_t  *clientthread_id)
{
    SYSTEM_STATUS status = -1;
    SYSTEMCONFIG_HANDLE cfg_file;
    char                key[4*MAX_IPC_NAME_LENGTH];
    uint32_t            thread_count;
    uint32_t            count;
    uintptr_t            *thread_args;
    uint32_t            stacksize;
    uint32_t            prio;

    IPC_UTIL_DBG_DECLARE("StartClientThread");

    /* Read the No of thread to be created for this interface connection */
    status = SYSTEMCONFIG_OpenFile(IPCUTIL_PROCESS_CONFIG_FILENAME, &cfg_file);
    if( SYSTEMCONFIG_STATUS_OK != status)
    {
        IPC_UTIL_DBG_ERROR(("Can't Open %s process configuration file ", IPCUTIL_PROCESS_CONFIG_FILENAME));
        return status;
    }

    /* Get stacksize from config file */
    snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_COUNT", clientthread_id);
    status = SYSTEMCONFIG_GetIntegerValue( cfg_file, "IPCUTIL_CLIENT_THREAD_CONFIG",
        key, &thread_count);

    if (SYSTEMCONFIG_STATUS_OK != status)
    {
        IPC_UTIL_DBG_ERROR(("Can't Read the No of threads to be created for this client connection"));
        thread_count = 0;
    }

    if(thread_count > MAX_IPC_CLIENT_ENTITIES )
    {
        IPC_UTIL_DBG_ERROR(("StartClientThread: No of threads configured is greater than allocated size"));
        thread_count = MAX_IPC_CLIENT_ENTITIES;
    }

    count = 0;

    while(count < (thread_count+1))
    {
        if (SYSTEMITC_API_CreateEventQueue(&client_info->threads[count].itc_queue) != SYSTEMITC_OK)
        {
            IPC_UTIL_DBG_ERROR(("StartClientThread: SYSTEMITC_API_CreateEventQueue() Failed"));
            /* TODO: What to do here */
            status = SYSTEMUTIL_STATUS_FAILED;
            break;
        }

        if(count == thread_count)
        {
            /* Get stacksize from config file */
            strcpy(key, "IPCUTIL_CLIENT_THREAD_STACKSIZE");
        }
        else
        {
        /* Get stacksize from config file */
        snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_%d_STACKSIZE", clientthread_id, count);
        }
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file, "IPCUTIL_CLIENT_THREAD_CONFIG",
            key, &stacksize);

        if ((SYSTEMCONFIG_STATUS_OK == status) &&
            (stacksize >= SYSTEMUTIL_THR_STACK_SIZE_DEFAULT))
        {
            client_info->threads[count].thread.stacksize = stacksize;
        }
        else
        {
            /* Failed to read from config file or Given stack size is Invalid.
             * Set default stack size */
            client_info->threads[count].thread.stacksize = SYSTEMUTIL_THR_STACK_SIZE_DEFAULT;
        }

        if(count == thread_count)
        {
            /* Get stacksize from config file */
            strcpy(key, "IPCUTIL_CLIENT_THREAD_PRIO");
        }
        else
        {

        /* Get priority from config file */
        snprintf(key, 4*MAX_IPC_NAME_LENGTH, "%s_%d_PRIO", clientthread_id, count);
        }
        status = SYSTEMCONFIG_GetIntegerValue(cfg_file, "IPCUTIL_CLIENT_THREAD_CONFIG",
            key, &prio);
        if ((SYSTEMCONFIG_STATUS_OK == status) && (prio <= SYSTEMUTIL_THR_PRIORITY_MAX))
        {
            /* If user's priority is valid */
            client_info->threads[count].thread.prio = prio;
        }
        else
        {
            IPC_UTIL_DBG_ERROR(("StartClientThread: Priority read Failed"));
            status = SYSTEMUTIL_STATUS_FAILED;
            break;
        }

        IPC_UTIL_DBG_INFO(("StartClientThread: Task:%s, Priority:%d, StackSize:%d",
            clientthread_id, client_info->threads[count].thread.prio,
            client_info->threads[count].thread.stacksize));

        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_SetDetachState(&client_info->threads[count].thread,
            SYSTEMUTIL_THR_STATE_JOINABLE)))
        {
            IPC_UTIL_DBG_ERROR(("StartClientThread: SYSTEMUTIL_THR_SetDetachState: Failed"));
            status = SYSTEMUTIL_STATUS_FAILED;
            break;
        }

        /* Arguments for client thread, used to differentiate */
        thread_args = (uintptr_t*)IPCServer_Malloc(2*sizeof(uintptr_t));
        if (thread_args)
        {
            /* Argument 1 indicate in which index queue to be referred by this client thread */
            /* Argument 2 indicates the client handler */
            thread_args[0] = count;
            thread_args[1] = (uintptr_t)client_info;
            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Create(&client_info->threads[count].thread,
                IPCUTIL_CONNECTED_CLIENT_THREAD, ClientThread, (void *)thread_args, f_server_context)))
            {
                IPCServer_Free(thread_args);
                IPC_UTIL_DBG_ERROR(("StartClientThread: SYSTEMUTIL_THR_Create: Failed"));
                status = SYSTEMUTIL_STATUS_FAILED;
                break;
            }
            else
            {
                IPC_UTIL_DBG_INFO(("StartClientThread: Task:%s Created", IPCUTIL_CONNECTED_CLIENT_THREAD));
            }
        }
        count++;
    }

    client_info->thread_count =  count;
    IPC_UTIL_DBG_INFO(("StartClientThread: %d Tasks are Created", client_info->thread_count));

    (void)SYSTEMCONFIG_CloseFile(cfg_file);

    return status;
}

static SYSTEM_STATUS ServerControlListener(IPC_SERVER_ControlEvent event,
    uint8_t *interfaceName, uint8_t  *clientthread_id, IPC_ClientVersion clientVersion, IPC_ConnectionHandle connectionHandle)
{
    uint32_t                count;
    SYSTEM_STATUS           status = SYSTEMUTIL_STATUS_OK;
    CONNECTED_CLIENT_INFO   *client_info = 0;
    IPC_CONNECTED_CLIENT    client = {0};
    IPCUtil_Conn_Message    msg;

    /*Named FIFO solution can be used as an alternative POSIX based synchronozation mechanism for some 
     specific targets where semaphores causes issues, need to enable MULTI_PROCESS_VGV_VGC_SYNC_NAMED_FIFO_SOLUTION in respective defines.mk.
     In NewCo project, issue is seen in tool chain with uclibc version : uClibc-0.9.32*/

#ifdef MULTI_PROCESS_VGV_VGC_SYNC_NAMED_FIFO_SOLUTION
    int                     read_fifo_fd = -1;  /*!< \brief File descriptor for read side of queue. */
    int                     ret = 0;
    uint8_t                 read_buff[MAX_FIFO_SAMPLE_PAYLOAD_LENGTH] = {0};
    uint32_t                rd = -1;
    int str_operation_ret_status = EOK;
#else
    sem_t                   *sem;
#endif

    IPC_UTIL_DBG_DECLARE("ServerControlListener");

    IPC_UTIL_DBG_INFO(("****************** ServerControlListener: *********************"));

    switch (event)
    {
    case IPC_SERVER_ControlEventConnectionCreated:
        IPC_UTIL_DBG_INFO(("ServerControlListener::interfaceName[%s]",interfaceName));

        client_info = UpdateClientInfo(interfaceName, clientVersion, connectionHandle);
        IPC_UTIL_DBG_INFO(("ServerControlListener::StartClientThread: Connection thread config name %s", clientthread_id ));
        StartClientThread(client_info, clientthread_id);
        IPC_UTIL_DBG_INFO(("ServerControlListener: IPC_SERVER_ControlEventConnectionCreated"));
        break;

    case IPC_SERVER_ControlEventConnectionDestroyed:
        client_info = GetClientInfoThruConnHandle(connectionHandle);

        /* Release the ctx semaphore, if any sync request wait */
        IPCUtil_CheckAndReleaseIpcCtx(client_info->conn_handle);

        /* Destroy client thread and release resource */
        for(count=0; count < client_info->thread_count; count++)
        {
            msg.msg_buff    = NULL;
            msg.msg_length  = 0;
            msg.context     = NULL;

            status = SYSTEMITC_API_PostEvent(&(client_info->threads[count].itc_queue), ITC_EV_CLIENT_EXIT,
                &msg, sizeof(msg));

            IPC_UTIL_DBG_INFO(("ServerListener: SYSTEMITC_API_PostEvent: status:[0x%x]", status));
        }

        IPC_UTIL_DBG_INFO(("ServerControlListener: IPC_SERVER_ControlEventConnectionDestroyed "));
        break;

    case IPC_SERVER_ControlEventUNDEF:
        IPC_UTIL_DBG_ERROR(("ServerControlListener: IPC_SERVER_ControlEventUNDEF"));
        break;

    default:
        IPC_UTIL_DBG_INFO(("ServerControlListener: Default"));
        break;
    }

    client.client_handle = (void *)client_info;
    strcpy((char *)client.interface_name, (const char *)interfaceName);
    client.version = client_info->version;

    if (f_server[client_info->server_idx].srv_info.listener)
    {
        IPC_UTIL_DBG_INFO(("ServerControlListener: srv_info.listener Defined"));
        if((strcmp((char *)interfaceName,(char *)"VGV_VGC_IPCUTIL_INTERFACE") == 0) && (event == IPC_SERVER_ControlEventConnectionCreated))
        {
#ifdef MULTI_PROCESS_VGV_VGC_SYNC_NAMED_FIFO_SOLUTION
            ret = mkfifo(VGV_VGC_SYNC_FIFO, (mode_t)0777);
            if (( ret == -1) && ( errno != EEXIST))
            {
                IPC_UTIL_DBG_INFO(("ServerControlListener: Named Fifo creation failed!!!!!!"));
                return SYSTEMUTIL_STATUS_FAILED;
            }
            else
            {
                IPC_UTIL_DBG_INFO(("ServerControlListener: Named Fifo created Successfully"));
            }

            read_fifo_fd = open( VGV_VGC_SYNC_FIFO, (int)((unsigned int)O_RDONLY ) );
            if (read_fifo_fd == -1)
            {
                IPC_UTIL_DBG_INFO(("ServerControlListener: Named Read Fifo open failed"));
                return SYSTEMUTIL_STATUS_FAILED;
            }
            else
            {
                IPC_UTIL_DBG_INFO(("ServerControlListener: Named Read Fifo openned Successfully : read_fifo_fd[%d]",read_fifo_fd));
            }
            IPC_UTIL_DBG_INFO(("ServerControlListener: Read from fifo and block until written from client"));
            rd = (uint32_t)read(read_fifo_fd,(char *)read_buff,sizeof(read_buff));
            if(ERR_IS_OK(strcmp_s((char *)read_buff, MAX_FIFO_SAMPLE_PAYLOAD_LENGTH,
            (const char *) VGV_VGC_SYNC_FIFO_SAMPLE_PAYLOAD, &str_operation_ret_status)) && (!str_operation_ret_status))
            {
                IPC_UTIL_DBG_INFO(("ServerControlListener: Read from Fifo : read_buff [%s]",read_buff));
            }
            else
            {
                IPC_UTIL_DBG_INFO(("ServerControlListener: Read from Fifo Improper"));
                close(read_fifo_fd);
                unlink(VGV_VGC_SYNC_FIFO);
                return SYSTEMUTIL_STATUS_FAILED;
            }
            close(read_fifo_fd);
            unlink(VGV_VGC_SYNC_FIFO);
#else
            sem = sem_open(VGV_VGC_SYNC_SEMAPHORE, O_CREAT, 0777, 0);
            if(sem == SEM_FAILED)
            {
                IPC_UTIL_DBG_ERROR(("ServerControlListener::sem_open SEM_FAILED::errno[%d],errno_str[%s]",errno,strerror(errno)));
            }
            else
            {
                if(sem_wait(sem) < 0)
                {
                    IPC_UTIL_DBG_ERROR(("ServerControlListener::sem_wait ::errno[%d],errno_str[%s]",errno,strerror(errno)));
                }
                if(sem_close(sem) < 0)
                {
                    IPC_UTIL_DBG_ERROR(("ServerControlListener::sem_close ::errno[%d],errno_str[%s]",errno,strerror(errno)));
                }
            }
            IPC_UTIL_DBG_INFO(("ServerControlListener:: exicuted VGV_VGC_SYNC_SEMAPHORE"));
#endif /*MULTI_PROCESS_VGV_VGC_SYNC_NAMED_FIFO_SOLUTION*/

        }

        f_server[client_info->server_idx].srv_info.listener(event, &client);

        if(event == IPC_SERVER_ControlEventConnectionDestroyed)
        {
            client_info->conn_handle = 0;
        }
    }
    else
    {
        IPC_UTIL_DBG_ERROR(("ServerControlListener: srv_info.listener is NULL"));
    }

    return status;
}

SYSTEM_STATUS ServerListener(IPC_ConnectionHandle connectionHandle,
    IPC_MessageId msgId, uint8_t *message, uint16_t messageLen, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEM_STATUS   status = 0;
    uint32_t        threadprio;
    uint32_t        count = 0;
    BOOLEAN         ismsgsent;
    IPCUtil_Conn_Message    msg;

    IPC_UTIL_DBG_DECLARE("ServerListener");
    IPC_UTIL_DBG_INFO(("ServerListener: msgId[0x%x]", msgId));

    switch (msgId)
    {
    case IPC_REQUEST:
    case IPC_NOTIFICATION:
    {
        CONNECTED_CLIENT_INFO *client_info = 0;

        client_info = GetClientInfoThruConnHandle(connectionHandle);
        if(client_info)
        {
            msg.msg_buff    = message;
            msg.msg_length  = messageLen;
            msg.context     = ctx;

            threadprio = *((uint32_t*)(message + BYTE_SHIFT_FOR_CALLER_THREAD_ID));

            IPC_UTIL_DBG_INFO(("No of Client Thread:%d  ClientThreadPrio:%x", client_info->thread_count, threadprio));
            ismsgsent = FALSE;
            for(count = 0; count < client_info->thread_count - 1; count++ )
            {
                if( client_info->threads[count].thread.prio == threadprio )
                {
                    IPC_UTIL_DBG_INFO(("To be served on this %d priority caller thread", threadprio));

                    status = SYSTEMITC_API_PostEvent(&(client_info->threads[count].itc_queue), (msgId == IPC_REQUEST) ?
                                                            ITC_EV_CLIENT_REQUEST : ITC_EV_CLIENT_NOTIFICATION, &msg, sizeof(msg));

                    IPC_UTIL_DBG_INFO(("ServerListener: SYSTEMITC_API_PostEvent: status:[0x%x]", status));
                    ismsgsent = TRUE;
                    break;
                }
                else
                {
                    IPC_UTIL_DBG_INFO(("Client Priority:%d  ClientThreadPrio:%d", client_info->threads[count].thread.prio, threadprio));
                }
            }

            if(ismsgsent == FALSE)
            {
                IPC_UTIL_DBG_INFO(("ServerListener: Message sent to default task"));
                status = SYSTEMITC_API_PostEvent(&(client_info->threads[client_info->thread_count-1].itc_queue), (msgId == IPC_REQUEST) ?
                                                        ITC_EV_CLIENT_REQUEST : ITC_EV_CLIENT_NOTIFICATION, &msg, sizeof(msg));

                IPC_UTIL_DBG_INFO(("ServerListener: SYSTEMITC_API_PostEvent: status:[0x%x]", status));
                ismsgsent = TRUE;
            }
        }
        else
        {
            /* Client is not available....Discard the message */
            ctx->freeFn(message);
        }
    }
    break;

    case IPC_RESPONSE:
        StoreResultAndSwitchContext(message, messageLen);
        ctx->freeFn(message);
        break;

    default:
        break;
    }

    return 0;
}

static void ServerRequestHandler(CONNECTED_CLIENT_INFO *client_info, uint8_t *pl, uint32_t pl_sz)
{
#ifdef PRINT_MSG
    uint8_t idx = 0;
#endif
    uint32_t msg_id = 0;
    uint8_t ctx_id= 0;
    IPCUtil_Int_Message msg;
    IPCUTIL_RequestHandler req_handler;
    SYSTEM_STATUS status = IPC_SERVER_STATUS_ERROR;

    IPC_UTIL_DBG_DECLARE("ServerRequestHandler");

    IPC_UTIL_DBG_INFO(("ServerRequestHandler pl_sz:%d", pl_sz));

    memset(&msg, 0x00, sizeof(IPCUtil_Int_Message));

#ifdef PRINT_MSG
    while (idx < pl_sz)
    {
        IPC_UTIL_DBG_INFO(("\npl[%d]=[%d]", idx, pl[idx++]));
    }
#endif

    msg_id = *((uint32_t *)pl);
    ctx_id = *((uint8_t *)pl + BYTE_SHIFT_FOR_CONTEXT_ID);
    pl += EXTRA_MSG_SIZE;
    pl_sz -= EXTRA_MSG_SIZE;

    IPC_UTIL_DBG_INFO(("ServerRequestHandler: msg_id:%d, ctx_id:%d", msg_id, ctx_id));

    req_handler = f_server[client_info->server_idx].srv_intf[client_info->interface_idx].req_handler;
    if (req_handler)
    {
        status = req_handler(msg_id, pl, pl_sz, (IPCUtil_Message *)&msg);
    }
    else
    {
        IPC_UTIL_DBG_ERROR(("ServerRequestHandler: Request Handler is not specified."));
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

        IPC_SERVER_Send(client_info->conn_handle, IPC_RESPONSE, (const uint8_t *)msg.msg_id,
            (uint16_t)msg.filled_byte + EXTRA_MSG_SIZE);

    IPCUtil_FreeMessage((IPCUtil_Message *)&msg);

    return;
}

static void ServerNotificationHandler(CONNECTED_CLIENT_INFO *client_info, uint8_t *pl, uint32_t pl_sz)
{
#ifdef PRINT_MSG
    uint8_t idx = 0;
#endif
    uint32_t msg_id = 0;
    IPCUTIL_EventListener event_handler;

    IPC_UTIL_DBG_DECLARE("ServerNotificationHandler");

    IPC_UTIL_DBG_INFO(("ServerNotificationHandler pl_sz:%d", pl_sz));

#ifdef PRINT_MSG
    while (idx < pl_sz)
    {
        IPC_UTIL_DBG_INFO(("\npl[%d]=[%d]", idx, pl[idx++]));
    }
#endif

    msg_id = *((uint32_t *)pl);
    pl += EXTRA_MSG_SIZE;
    pl_sz -= EXTRA_MSG_SIZE;

    IPC_UTIL_DBG_INFO(("ServerNotificationHandler: msg_id:%d", msg_id));

    event_handler = f_server[client_info->server_idx].srv_intf[client_info->interface_idx].event_handler;
    if (event_handler)
    {
        event_handler(msg_id, pl, pl_sz);
    }
    else
    {
        IPC_UTIL_DBG_ERROR(("ServerNotificationHandler: Event Handler is not specified."));
    }
}

static void StoreResultAndSwitchContext(uint8_t *pl, uint32_t pl_sz)
{
    uint32_t msg_id = 0;
    uint8_t ctx_idx = 0;
    IPCUtil_Context *ctx = NULL;

    IPC_UTIL_DBG_DECLARE("StoreResultAndSwitchContext");

    msg_id = *((uint32_t *)pl);
    ctx_idx = *((uint8_t *)pl + BYTE_SHIFT_FOR_CONTEXT_ID);
    pl += EXTRA_MSG_SIZE;
    pl_sz -= EXTRA_MSG_SIZE;

    ctx = IPCUtil_GetIpcCtx(ctx_idx);

    IPC_UTIL_DBG_INFO(("StoreResultAndSwitchContext: pl_sz[%d] ctx_idx:%d msg_id:%d ctx->out_buff:%u",
        pl_sz, ctx_idx, msg_id, ctx->out_buff));

    pl = (uint8_t *)IPCUtil_DeserializeUint32(pl, &ctx->ret_status);
    pl_sz -=
(uint16_t)sizeof(uint32_t);

    IPC_UTIL_DBG_INFO(("StoreResultAndSwitchContext: ctx->ret_status:%d", ctx->ret_status));

    if (ctx->out_buff != NULL)
    {
        IPC_UTIL_DBG_INFO(("StoreResultAndSwitchContext: ctx->outsize:%d", *(ctx->out_size)));
        if (*(ctx->out_size) >= pl_sz)
        {
            memcpy((void *)ctx->out_buff, (void *)pl, pl_sz);
            *(ctx->out_size) = pl_sz;
            IPC_UTIL_DBG_INFO(("StoreResultAndSwitchContext: Copy Done"));
        }
        else
        {
            ctx->ret_status = -1;
            IPC_UTIL_DBG_ERROR(("StoreResultAndSwitchContext: Buffer is not enough to hold payload"));
        }
    }

    sem_post(&(ctx->sem));
}

static CONNECTED_CLIENT_INFO * UpdateClientInfo(uint8_t *interface_name,
    IPC_ClientVersion version, IPC_ConnectionHandle conn_handle)
{
    uint8_t srv_idx = 0, intf_idx = 0, client_idx = 0;
    CONNECTED_CLIENT_INFO *client_info = 0;

    IPC_UTIL_DBG_DECLARE("UpdateClientInfo");

    IPC_UTIL_DBG_INFO(("UpdateClientInfo: interface_name:%s", interface_name));

    for (srv_idx = 0; srv_idx < MAX_IPC_SERVER_SUPPORTED; srv_idx++)
    {
        for (intf_idx = 0; intf_idx < MAX_IPC_INTERFACE_SUPPORTED; intf_idx++)
        {
            if (strcmp((char *)interface_name,
                (char *)f_server[srv_idx].srv_intf[intf_idx].interface_name) == 0)
            {
                for (client_idx = 0; client_idx < MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED; client_idx++)
                {
                    client_info = &f_client[(srv_idx * MAX_IPC_SERVER_SUPPORTED * MAX_IPC_INTERFACE_SUPPORTED)
                        + (intf_idx * MAX_IPC_INTERFACE_SUPPORTED) + client_idx];

                    if (client_info->conn_handle == 0)
                    {
                        IPC_UTIL_DBG_INFO(("UpdateClientInfo: SrvIdx:%d, IntfIdx:%d, ClientIdx:%d",
                            srv_idx, intf_idx, client_idx));
                        client_info->server_idx = srv_idx;
                        client_info->interface_idx = intf_idx;
                        client_info->client_idx = client_idx;

                        /* To break the loops */
                        client_idx = MAX_IPC_CLIENT_PER_INTERFACE_SUPPORTED;
                    }
                    else
                    {
                        client_info = 0;
                    }
                }

                /* To break the loops */
                srv_idx = MAX_IPC_SERVER_SUPPORTED;
                intf_idx = MAX_IPC_INTERFACE_SUPPORTED;
            }
        }
    }

    IPC_UTIL_DBG_INFO(("UpdateClientInfo: Conn Handle:%d", conn_handle));
    if (client_info)
    {
        if (conn_handle)
        {
            client_info->conn_handle = conn_handle;
            client_info->version = version;
            strcpy((char *)client_info->interface_name, (char *)interface_name);
            f_server[client_info->server_idx].srv_intf[client_info->interface_idx].
                client_info[client_info->client_idx] = client_info;
        }
        else
        {
            f_server[client_info->server_idx].srv_intf[client_info->interface_idx].
                client_info[client_info->client_idx] = 0;
            memset((void *)client_info, 0, sizeof(CONNECTED_CLIENT_INFO));
        }
    }

    return client_info;
}

static CONNECTED_CLIENT_INFO *GetClientInfoThruConnHandle(IPC_ConnectionHandle conn_handle)
{
    CONNECTED_CLIENT_INFO *client_info = 0;
    uint8_t client_idx;
    uint8_t max_clients  = MAX_IPC_CLIENTS;

    IPC_UTIL_DBG_DECLARE("GetClientInfoThruConnHandle");

    for (client_idx = 0; client_idx < max_clients; client_idx++)
    {
        if (f_client[client_idx].conn_handle == conn_handle)
        {
            client_info = &f_client[client_idx];
            break;
        }
    }

    return client_info;
}

static void *IPCServer_Malloc(uint32_t size)
{
    IPC_UTIL_DBG_DECLARE("IPCServer_Malloc");

    IPC_UTIL_DBG_INFO(("IPCServer_Malloc:%d\n", size));
    return malloc(size);
}

static SYSTEM_STATUS IPCServer_Free(void *ptr)
{
    IPC_UTIL_DBG_DECLARE("IPCServer_Free");

    if (ptr)
        free(ptr);

    return 0;
}

static int IPCServer_PrintMsg(char *msg)
{
    IPC_UTIL_DBG_DECLARE("IPCServer_PrintMsg");

    msg = msg;
    IPC_UTIL_DBG_INFO(("IPCServer_PrintMsg %s", msg));
    return 0;
}

static int IPCServer_PrintErr(char *msg)
{
    IPC_UTIL_DBG_DECLARE("IPCServer_PrintErr");

    msg = msg;
    IPC_UTIL_DBG_ERROR(("IPCServer_PrintErr %s", msg));
    return 0;
}


