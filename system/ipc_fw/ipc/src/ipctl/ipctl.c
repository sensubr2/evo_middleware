/*
Copyright (c) NDS Limited 2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

File :          ipctl.c
Description :

*/

#include <sys/mman.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>

#include "diag.h"
#include "diag_log.h"
#include "memman_api.h"
#include "shared_priv.h"
#include "ipc_tl_common.h"
#include "ipc_tl_client.h"
#include "ipc_tl_server.h"

/* Local structures and defines */
typedef struct
{
    uint16_t messageLen;
    uint8_t *message;
} local_message_t;

#define IPC_TL_DIAG    "IPC_TL"

#define IPC_TL_BUF_OUT_POST "_O"
#define IPC_TL_BUF_IN_POST  "_I"
#define IPC_TL_BUF_POST_LEN 3U

/* Global variables */
uint32_t f_ipctlInit = 0U;

MEMMAN_API_MemoryPoolHandle * f_ipctlPool = NULL;
SYSTEMUTIL_CTX_Context f_ipctlCtx;
SYSTEMUTIL_HDL_ClientID_t f_ipctlHDLClientId;
SYSTEMUTIL_THR_Mutex_t f_ipctlMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

DIAG_LOG_uiSegmentId_t g_ipctlDiagSegmentId;


/* Local function declarations */
IPCTL_PRIVATE SYSTEM_STATUS IPC_TL_Init(void);
IPCTL_PRIVATE SYSTEM_STATUS IPC_TL_Term(void);
IPCTL_PRIVATE void * IPC_TL_Alloc(uint32_t size);
IPCTL_PRIVATE SYSTEM_STATUS IPC_TL_Free(void * ptr);

/* Local function definitions */
IPCTL_PRIVATE SYSTEM_STATUS IPC_TL_Init(void)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;

    DIAG_DECLARE_FUNCTION("IPC_TL_Init");

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_ipctlMutex)))
    {
        if (0U == f_ipctlInit)
        {
            if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_Init()))
            {
                IPC_TL_LOG_ERROR(("DIAG_LOG_Init failed"));
            }
            else if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_RegisterTraceSegment(IPC_TL_DIAG,
                                                                        (uint32_t)strlen(IPC_TL_DIAG),
                                                                        NULL,
                                                                        &g_ipctlDiagSegmentId)))
            {
                IPC_TL_LOG_ERROR(("DIAG_LOG_RegisterTraceSegment failed"));
            }
            else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_CTX_ContextCreate(&f_ipctlCtx,
                                                                       IPC_TL_Alloc,
                                                                       IPC_TL_Free,
                                                                       IPC_TL_PrintMsg,
                                                                       IPC_TL_PrintError)))
            {
                IPC_TL_LOG_ERROR(("SYSTEMUTIL_CTX_ContextCreate failed"));
            }
            else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_TBX_MPOOL_Init()))
            {
                IPC_TL_LOG_ERROR(("SYSTEMUTIL_TBX_MPOOL_Init failed"));
            }
            else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_TBX_MPOOL_Create(f_ipctlCtx,
                                                                      &f_ipctlPool,
                                                                      IPC_TL_CFG_FILE,
                                                                      IPC_TL_POOL_PREFIX,
                                                                      true)))
            {
                IPC_TL_LOG_ERROR(("SYSTEMUTIL_TBX_MPOOL_Create failed"));
            }
            else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_Init()))
            {
                IPC_TL_LOG_ERROR(("SYSTEMUTIL_HDL_Init failed"));
            }
            else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_CreateClient(&f_ipctlHDLClientId, f_ipctlCtx)))
            {
                IPC_TL_LOG_ERROR(("SYSTEMUTIL_HDL_CreateClient failed"));
            }
            else
            {
                IPC_TL_LOG_INFO(("Initialised successfully"));
                l_status = IPC_TL_STATUS_OK;
                f_ipctlInit++;
            }
        }
        else
        {
            IPC_TL_LOG_INFO(("IPC_TL library already initialised"));
            l_status = IPC_TL_STATUS_OK;
            f_ipctlInit++;
        }

        /* Resource cleanup */
        if(l_status == IPC_TL_STATUS_FAIL)
        {
            if(f_ipctlHDLClientId != SYSTEMUTIL_INVALID_HANDLE)
            {
                (void)SYSTEMUTIL_HDL_DestroyClient(f_ipctlHDLClientId);
            }
            (void)SYSTEMUTIL_HDL_Term();

            if(f_ipctlPool != NULL)
            {
                (void)SYSTEMUTIL_TBX_MPOOL_Destroy(f_ipctlCtx, f_ipctlPool);
            }
            (void)SYSTEMUTIL_TBX_MPOOL_Term();

            (void)SYSTEMUTIL_CTX_ContextDestroy(f_ipctlCtx);

            if(g_ipctlDiagSegmentId != DIAG_LOG_INVALID_SEGMENTID)
            {
                (void)DIAG_LOG_UnregisterTraceSegment(g_ipctlDiagSegmentId);
                g_ipctlDiagSegmentId = DIAG_LOG_INVALID_SEGMENTID;
            }
            (void)DIAG_LOG_Term();
        }
        (void)SYSTEMUTIL_THR_MutexUnlock(&f_ipctlMutex);
    }
    else
    {
        IPC_TL_LOG_ERROR(("Unable to lock mutex"));
    }

    return l_status;
}

IPCTL_PRIVATE SYSTEM_STATUS IPC_TL_Term(void)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_OK;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_Term");
    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_ipctlMutex)))
    {
        if (f_ipctlInit == 1U)
        {
            f_ipctlInit = 0U;

            IPC_TL_LOG_INFO(("Terminating IPC_TL as init count is now 0"));
            (void)SYSTEMUTIL_HDL_DestroyClient(f_ipctlHDLClientId);
            (void)SYSTEMUTIL_HDL_Term();
            (void)SYSTEMUTIL_TBX_MPOOL_Destroy(f_ipctlCtx, f_ipctlPool);
            (void)SYSTEMUTIL_CTX_ContextDestroy(f_ipctlCtx);
            (void)DIAG_LOG_UnregisterTraceSegment(g_ipctlDiagSegmentId);
            (void)DIAG_LOG_Term();
        }
        else
        {
            f_ipctlInit = (f_ipctlInit == 0U) ? 0U : (f_ipctlInit - 1U);
            IPC_TL_LOG_INFO(("Decrementing init count; new value %u", f_ipctlInit));
        }
        (void)SYSTEMUTIL_THR_MutexUnlock(&f_ipctlMutex);
    }
    else
    {
        IPC_TL_LOG_ERROR(("Unable to lock mutex"));
        l_status = IPC_TL_STATUS_FAIL;
    }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

IPCTL_PRIVATE void * IPC_TL_Alloc(uint32_t size)
{
    return MEMMAN_API_AllocStaticP(f_ipctlPool, size);
}

IPCTL_PRIVATE SYSTEM_STATUS IPC_TL_Free(void * ptr)
{
    return MEMMAN_API_FreeStaticP(f_ipctlPool, ptr);
}

int IPC_TL_PrintMsg(char * msg)
{
    DIAG_DECLARE_FUNCTION("IPC_TL_PrintMsg");

    msg = msg;
    IPC_TL_LOG_INFO((msg));
    return 0;
}

int IPC_TL_PrintError(char * msg)
{
    DIAG_DECLARE_FUNCTION("IPC_TL_PrintError");

    msg = msg;
    IPC_TL_LOG_ERROR((msg));
    return 0;
}

/**
 * @brief Initialise IPC_TL client interface.
 *
 * @retval #IPC_TL_STATUS_OK on success.
 * @retval #IPC_TL_STATUS_FAIL on failure.
 */
SYSTEM_STATUS IPC_TL_CLIENT_Init(void)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    IPC_TL_LOG_FN_ENTRY("IPC_TL_CLIENT_Init");

    l_status = IPC_TL_Init();

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
 * @brief Terminate IPC_TL client interface.
 *
 * @retval #IPC_TL_STATUS_OK on success.
 * @retval #IPC_TL_STATUS_FAIL on failure.
 */
SYSTEM_STATUS IPC_TL_CLIENT_Term(void)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    IPC_TL_LOG_FN_ENTRY("IPC_TL_CLIENT_Term");

    l_status = IPC_TL_Term();

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
  * @brief Connect a client to a server
  * @param[in] componentName The unique name of the server to connect to
  * @param[out] clientHandle A handle to use to identify this component in
  * subsequent calls
  * @param[in] clientContext A SYSTEMUTIL context to be used for memory
  * allocation and free operations for this client.
  * @param[out] fd Unused in current implementation - reserved for future use.
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_CLIENT_Open(uint8_t const *componentName,
                                 IPC_TL_Handle *clientHandle,
                                 SYSTEMUTIL_CTX_Context clientContext,
                                 int * fd)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    local_queue_pair_t * l_pair = (local_queue_pair_t *)IPC_TL_Alloc(sizeof(local_queue_pair_t));

    IPC_TL_LOG_FN_ENTRY("IPC_TL_CLIENT_Open");
    IPC_TL_LOG_PARAMS(("componentName %s, clientHandle 0x%x, clientContext 0x%x, fd 0x%x",
                       (char *)componentName, clientHandle, clientContext, fd));

    fd = fd; /* Currently unused */

    /* Check if component name pointer is NULL */
    if(componentName == NULL)
    {
        IPC_TL_LOG_ERROR(("component name passed as NULL"));
    }
    /* Check if we were able to allocate memory successfully for the queue pair */
    else if (NULL != l_pair)
    {
        uint32_t l_nameLen = (uint32_t)strlen((char *)componentName) + IPC_TL_BUF_POST_LEN;
        char * l_name = (char *)IPC_TL_Alloc(l_nameLen);

        /* Check if memory allocation was successful */
        if (NULL != l_name)
        {
            /* Create server output queue */
            (void)snprintf(l_name, (size_t)l_nameLen, "%s%s", (char const *)componentName, IPC_TL_BUF_OUT_POST);
            l_pair->out.queue = IPC_TL_QUEUE_Open(l_name);

            /* Create server input queue */
            (void)snprintf(l_name, (size_t)l_nameLen, "%s%s", (char const *)componentName, IPC_TL_BUF_IN_POST);
            l_pair->in.queue = IPC_TL_QUEUE_Open(l_name);

            /* Free temporary name string */
            (void)strcpy(l_name, (const char*)componentName);
            l_pair->name = l_name;
            if ((NULL != l_pair->in.queue) && (NULL != l_pair->out.queue))
            {
                IPC_TL_Handle l_handle = IPC_TL_NULL_HANDLE;

                /* Buffer starts at an offset into the shared memory */
                l_pair->in.queue_buffer = (uint8_t *)&l_pair->in.queue[1];
                l_pair->out.queue_buffer = (uint8_t *)&l_pair->out.queue[1];
                l_pair->in.context = clientContext;
                l_pair->out.context = clientContext;

                if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_Create(f_ipctlHDLClientId,
                                                              (void *)l_pair,
                                                              (SYSTEMUTIL_HDL_Handle_t *)&l_handle)))
                {
                    IPC_TL_LOG_INFO(("Created handle 0x%x", l_handle));

                    /* Get our client ID and increment for next client */
                    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&l_pair->out.queue->mtx)))
                    {

                        l_pair->clientId = l_pair->out.queue->next_client_id++;
                        (void)SYSTEMUTIL_THR_MutexUnlock(&l_pair->out.queue->mtx);
                        IPC_TL_LOG_INFO(("Client Id is %u", l_pair->clientId));

                        /* Now send special connection event to the server process */
                        if (IPC_TL_STATUS_OK == IPC_TL_QUEUE_SendMsg(NULL,
                                                                     0U,
                                                                     &l_pair->in,
                                                                     l_pair->clientId,
                                                                     IPC_TL_CONNECTION_EVENT,
                                                                     false))
                        {
                            *clientHandle = l_handle;
                            l_status = IPC_TL_STATUS_OK;
                        }
                    }
                }
            }
            else
            {
                IPC_TL_LOG_ERROR(("Failed to open one of input / output queues for component name %s", componentName));
            }
        }
        else
        {
            IPC_TL_LOG_ERROR(("Memory allocation failed for l_name"));
        }

        /* Clean up the resources in case of error */
        if (IPC_TL_STATUS_OK != l_status)
        {
            IPC_TL_LOG_INFO(("Error occured. Cleanup the resources..."));
            if (NULL != l_pair)
            {
                if (NULL != l_pair->out.queue)
                {
                    IPC_TL_QUEUE_Close(l_pair->out.queue);
                }

                if (NULL != l_pair->in.queue)
                {
                    IPC_TL_QUEUE_Close(l_pair->in.queue);
                }

                (void)IPC_TL_Free(l_pair);
                (void)IPC_TL_Free(l_name);
            }
        }
    }
    else
    {
        IPC_TL_LOG_ERROR(("Memory allocation failed for client / server queue pair"));
    }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

/** @brief Close a client connection.
  * @param[in] clientHandle The handle of the client to close
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_CLIENT_Close(IPC_TL_Handle clientHandle)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    local_queue_pair_t * l_pair = NULL;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_CLIENT_Close");
    IPC_TL_LOG_PARAMS(("clientHandle 0x%x", clientHandle));

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject((SYSTEMUTIL_HDL_Handle_t)clientHandle,
                                                     (void **)&l_pair)))
    {
        /* First send disconnection event to server */
        if (IPC_TL_STATUS_OK != IPC_TL_QUEUE_SendMsg(NULL,
                                                     0U,
                                                     &l_pair->in,
                                                     l_pair->clientId,
                                                     IPC_TL_DISCONNECTION_EVENT,
                                                     false))
        {
            IPC_TL_LOG_ERROR(("Failed to send disconnection event to the server"));
        }

        /* Regardless of success close the clients queues */
        IPC_TL_QUEUE_Close(l_pair->out.queue);
        IPC_TL_QUEUE_Close(l_pair->in.queue);
        (void)IPC_TL_Free(l_pair->name);
        (void)IPC_TL_Free(l_pair);
        (void)SYSTEMUTIL_HDL_Destroy(clientHandle);
        l_status = IPC_TL_STATUS_OK;
    }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
  * @brief Receives a message from a server. This is a synchronous call.
  * @param[in] clientHandle The handle of the client to receive the message
  * @param[in] timeout The length of time in milliseconds to wait before timing
  * out. Use #IPC_TL_WAIT_FOREVER to wait indefinitely.
  * @param[out] message Will be populated with the incoming message. The memory
  * for the message is allocated using the SYSTEMUTIL context provided to
  * IPC_TL_CLIENT_Open and must be freed by the client.
  * @param[out] msg_size Size of the message received.
  * @param[out] eventId A unique identifier for this message
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  * @retval #IPC_TL_STATUS_TIMEOUT on timeout.
  */
SYSTEM_STATUS IPC_TL_CLIENT_Receive(IPC_TL_Handle clientHandle,
                                    uint32_t timeout,
                                    uint8_t **message,
                                    uint16_t *msg_size,
                                    uint32_t *eventId)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    local_queue_pair_t * l_pair = NULL;
    uint8_t dummy;
    bool from_self;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_CLIENT_Receive");
    IPC_TL_LOG_PARAMS(("clientHandle 0x%x, timeout %u, message 0x%x, msg_size 0x%x, eventId 0x%x",
                       clientHandle, timeout, message, msg_size, eventId));

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject((SYSTEMUTIL_HDL_Handle_t)clientHandle,
                                                     (void **)&l_pair)))
    {
        IPC_TL_LOG_INFO(("IPC_TL_CLIENT_Receive: name = %s, expected clientId = %d", l_pair->name, l_pair->clientId));
        l_status = IPC_TL_QUEUE_ReadMsg(message, &l_pair->out, msg_size, l_pair->clientId, &dummy, eventId, &from_self, timeout);
        if ((IPC_TL_STATUS_OK == l_status) &&
            (true == from_self))
        {
            local_message_t l_message;

            memcpy(&l_message, *message, sizeof(local_message_t));
            IPC_TL_CTX_FREE_WRAPPER(l_pair->out.context, *message);
            *message = l_message.message;
            *msg_size = l_message.messageLen;

        }
    }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

/** @brief Sends a message to the server. This is a synchronous call.
  * @param[in] clientHandle The client from which to send the message.
  * @param[in] eventId A unique identifier for this message.
  * @param[in] message The message to send
  * @param[in] messageLen The length of the message
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_CLIENT_Send(IPC_TL_Handle clientHandle,
                                 uint32_t eventId,
                                 uint8_t *message,
                                 uint16_t messageLen)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    local_queue_pair_t *l_pair = NULL;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_CLIENT_Send");
    IPC_TL_LOG_PARAMS(("clientHandle 0x%x, eventId %u, message 0x%x, messageLen %u",
                       clientHandle, eventId, message, messageLen));

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject((SYSTEMUTIL_HDL_Handle_t)clientHandle,
                                                      (void **)&l_pair)))
     {
        l_status = IPC_TL_QUEUE_SendMsg(message, messageLen, &l_pair->in, l_pair->clientId, (uint32_t)eventId, false);
     }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

/** @brief Sends a message back to this client. This is a synchronous call.
  * @param[in] clientHandle The client from which to send (and too which to send) the message
  * @param[in] eventId A unique identifier for this message.
  * @param[in] message The message to send.
  * @param[in] messageLen The length of the message.
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_CLIENT_SendToSelf(IPC_TL_Handle clientHandle,
                                       uint32_t eventId,
                                       uint8_t *message,
                                       uint16_t messageLen)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    local_queue_pair_t * l_pair = NULL;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_CLIENT_SendToSelf");
    IPC_TL_LOG_PARAMS(("clientHandle 0x%x, eventId %u, message 0x%x, messageLen %u",
                       clientHandle, eventId, message, messageLen));

    message = message;

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject((SYSTEMUTIL_HDL_Handle_t)clientHandle,
                                                     (void **)&l_pair)))
    {
        local_message_t l_message;

        l_message.messageLen = messageLen;

        if (messageLen > 0U)
        {
            l_message.message = (uint8_t *)IPC_TL_CTX_MALLOC_WRAPPER(l_pair->in.context, (uint32_t)messageLen);

            if (NULL != l_message.message)
            {
                memcpy(l_message.message, message, (size_t)messageLen);
            }
        }
        else
        {
            l_message.message = NULL;
        }

        if ((0U == messageLen) || (NULL != l_message.message))
        {
            l_status = IPC_TL_QUEUE_SendMsg((uint8_t *)&l_message, (uint16_t)sizeof(local_message_t), &l_pair->out, l_pair->clientId, (uint32_t)eventId, true);

            if ((IPC_TL_STATUS_OK != l_status) && (messageLen != 0U))
            {
                (void)IPC_TL_CTX_FREE_WRAPPER(l_pair->out.context, l_message.message);
            }
        }
    }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
 * @brief Initialise IPC_TL server interface.
 *
 * @retval #IPC_TL_STATUS_OK on success.
 * @retval #IPC_TL_STATUS_FAIL on failure.
 */
SYSTEM_STATUS IPC_TL_SERVER_Init(void)
{
    return IPC_TL_Init();
}

/**
 * @brief Terminate the IPC_TL server interface.
 *
 * @retval #IPC_TL_STATUS_OK on success.
 * @retval #IPC_TL_STATUS_FAIL on failure.
 */
SYSTEM_STATUS IPC_TL_SERVER_Term(void)
{
    return IPC_TL_Term();
}

/**
  * @brief Create a server instance
  * @param[in] componentName A unique name to identify this server instance.
  * Note that within the STB there can only ever be one server instance with
  * this name.
  * @param[out] serverHandle A handle to identify this server in all subsequent
  * operations.
  * @param[in] serverContext A SYSTEMUTIL context to be used for memory allocation
  * and free operations for this server.
  * @param[in] componentConfig The name of the configuration file that
  * contains "IPC_TL_SERVER_BUF_SIZE" property used to configure the server.
  * @param[out] fd Unused in current implementation - reserved for future use.
  *
  * @retval IPC_TL_STATUS_OK on success.
  * @retval IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_SERVER_Create(uint8_t const *componentName,
                                   IPC_TL_Handle *serverHandle,
                                   SYSTEMUTIL_CTX_Context serverContext,
                                   uint8_t const *componentConfig,
                                   int * fd)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    SYSTEMCONFIG_HANDLE l_configHandle = SYSTEMCONFIG_HANDLE_INVALID;
    local_queue_pair_t * l_pair = (local_queue_pair_t *)IPC_TL_Alloc(sizeof(local_queue_pair_t));
    uint32_t l_bufSize = 0U;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_SERVER_Create");
    IPC_TL_LOG_PARAMS(("componentName: %s, serverHandle 0x%x, serverContext 0x%x, componentConfig %s, fd 0x%x",
                       (char *)componentName, serverHandle, serverContext, (char *)componentConfig, fd));

    fd = fd; /* Currently unused */

    if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_OpenFile((char const *)componentConfig, &l_configHandle)))
    {
        IPC_TL_LOG_ERROR(("Failed to open configuration file"));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(l_configHandle, IPC_TL_CONFIG_SECTION, IPC_TL_CONFIG_PROP, &l_bufSize)))
    {
        IPC_TL_LOG_ERROR(("Failed to read buffer size from configuration file"));
    }
    else if (NULL != l_pair)
    {
        uint32_t l_compLen = (uint32_t)strlen((char *)componentName);
        uint32_t l_nameLen = l_compLen + IPC_TL_BUF_POST_LEN;
        char * l_name = (char *)IPC_TL_Alloc(l_nameLen);

        if (NULL != l_name)
        {
            /* Create server output queue */
            (void)snprintf(l_name, (size_t)l_nameLen, "%s%s", (char const *)componentName, IPC_TL_BUF_OUT_POST);
            l_pair->out.queue = IPC_TL_QUEUE_Create(l_name, (uint16_t)l_bufSize);

            /* Create server input queue */
            (void)snprintf(l_name, (size_t)l_nameLen, "%s%s", (char const *)componentName, IPC_TL_BUF_IN_POST);
            l_pair->in.queue = IPC_TL_QUEUE_Create(l_name, (uint16_t)l_bufSize);

            /* Store component name string for use in IPC_TL_SERVER_Destroy() */
            l_pair->name = l_name;
            l_name[l_compLen] = '\0';

            if ((NULL != l_pair->in.queue) && (NULL != l_pair->out.queue))
            {
                IPC_TL_Handle l_handle = IPC_TL_NULL_HANDLE;

                /* Buffer starts at an offset into the shared memory */
                l_pair->in.queue_buffer = (uint8_t *)&l_pair->in.queue[1];
                l_pair->out.queue_buffer = (uint8_t *)&l_pair->out.queue[1];
                l_pair->in.context = serverContext;
                l_pair->out.context = serverContext;
                if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_Create(f_ipctlHDLClientId,
                                                              (void *)l_pair,
                                                              (SYSTEMUTIL_HDL_Handle_t *)&l_handle)))
                {
                    IPC_TL_LOG_INFO(("Created handle 0x%x", l_handle));
                    *serverHandle = l_handle;
                    l_status = IPC_TL_STATUS_OK;
                }
                else
                {
                    IPC_TL_LOG_ERROR(("Failed to create server handle"));
                }
            }
            else
            {
                IPC_TL_LOG_ERROR(("Failed to create queues"));
            }
        }
        else
        {
            IPC_TL_LOG_ERROR(("Failed to allocate memory for name"));
        }

        if (IPC_TL_STATUS_OK != l_status)
        {
            IPC_TL_LOG_INFO(("Free memory on failure "));
            /* Free memory on failure */
            if (NULL != l_name)
            {
                if (NULL != l_pair->out.queue)
                {
                    (void)strncpy(&l_name[l_compLen], IPC_TL_BUF_OUT_POST, sizeof(IPC_TL_BUF_OUT_POST));
                    IPC_TL_QUEUE_Destroy(l_pair->name, l_pair->out.queue);
                }

                if (NULL != l_pair->in.queue)
                {
                    (void)strncpy(&l_name[l_compLen], IPC_TL_BUF_IN_POST, sizeof(IPC_TL_BUF_IN_POST));
                    IPC_TL_QUEUE_Destroy(l_pair->name, l_pair->in.queue);
                }
            }

            if (NULL != l_pair->name)
            {
                (void)IPC_TL_Free(l_name);
            }

            (void)IPC_TL_Free(l_pair);
        }
    }
    else
    {
        IPC_TL_LOG_ERROR(("Failed to allocate memory for server queue pair"));
    }

    if (l_configHandle != SYSTEMCONFIG_HANDLE_INVALID)
    {
        (void)SYSTEMCONFIG_CloseFile(l_configHandle);
    }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
  * @brief Sends a message to a client. This is a synchronous call.
  * @param[in] serverHandle The server from which to send the message.
  * @param[in] clientNumber The client to which to send the message.
  * @param[in] eventId A unique identifier for this message.
  * @param[in] message The message to send.
  * @param[in] messageLen The length of the message.
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_SERVER_Send(IPC_TL_Handle serverHandle,
                                 uint8_t clientNumber,
                                 uint32_t eventId,
                                 uint8_t *message,
                                 uint16_t messageLen)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    local_queue_pair_t * l_pair = NULL;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_SERVER_Send");
    IPC_TL_LOG_PARAMS(("serverHandle 0x%x, clientNumber %u, eventID %u, message 0x%x, messageLen %u",
                       serverHandle, clientNumber, eventId, message, messageLen));

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject((SYSTEMUTIL_HDL_Handle_t)serverHandle,
                                                     (void **)&l_pair)))
    {
        l_status = IPC_TL_QUEUE_SendMsg(message, messageLen, &l_pair->out, clientNumber, eventId, false);
    }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
  * @brief Receives a message from a client. This is a synchronous call.
  * @param[in] serverHandle The handle of the server for which to receive a message
  * @param[in] timeout The length of time in milliseconds to wait before timing
  * out. Use #IPC_TL_WAIT_FOREVER to wait indefinitely.
  * @param[out] clientNumber A unique number that can be used to identify the
  * client from which this message was received (a value of 0xFF indicates a
  * 'sendToSelf' message from this server).
  * @param[out] message Will be populated with the incoming message. The memory
  * for the message is allocated using the SYSTEMUTIL context provided to
  * IPC_TL_SERVER_Create and must be freed by the client.
  * @param[out] msg_size Size of the message received
  * @param[out] eventId A unique identified for this message
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_SERVER_Receive(IPC_TL_Handle serverHandle,
                                    uint32_t timeout,
                                    uint8_t *clientNumber,
                                    uint8_t **message,
                                    uint16_t *msg_size,
                                    uint32_t *eventId)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    local_queue_pair_t * l_pair = NULL;
    bool from_self;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_SERVER_Receive");
    IPC_TL_LOG_PARAMS(("serverHandle 0x%x, timeout %u, clientNumber 0x%x, message 0x%x, msg_size 0x%x, eventId 0x%x",
                       serverHandle, timeout, clientNumber, message, msg_size, eventId));

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject((SYSTEMUTIL_HDL_Handle_t)serverHandle,
                                                     (void **)&l_pair)))
    {

        IPC_TL_LOG_INFO(("IPC_TL_SERVER_Receive: name = %s, expected clientId = %d", l_pair->name, l_pair->clientId));
        /* TODO:- handle failure to read i.e. timeout etc */
        l_status = IPC_TL_QUEUE_ReadMsg(message, &l_pair->in, msg_size, 0U, clientNumber, eventId, &from_self, timeout);

        if((IPC_TL_STATUS_OK == l_status) &&
           (true == from_self))
        {
            local_message_t l_message;

            memcpy(&l_message, *message, sizeof(local_message_t));
            IPC_TL_CTX_FREE_WRAPPER(l_pair->out.context, *message);
            *message = l_message.message;
            *msg_size = l_message.messageLen;

        }
    }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
 * @brief Sends a message back to this servers own queue. This is a synchronous call.
 * @param serverHandle The server from which to send this message (and to which
 * to send it).
 * @param[in] eventId A unique identifier for this message.
 * @param[in] message The message to send.
 * @param[in] messageLen The length of the message.
 * @return
 */
SYSTEM_STATUS IPC_TL_SERVER_SendToSelf(IPC_TL_Handle serverHandle,
                                       uint32_t eventId,
                                       uint8_t *message,
                                       uint16_t messageLen)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    local_queue_pair_t * l_pair = NULL;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_SERVER_SendToSelf");
    IPC_TL_LOG_PARAMS(("serverHandle 0x%x, eventID %u, message 0x%x, messageLen %u",
                       serverHandle, eventId, message, messageLen));

    message = message;

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject((SYSTEMUTIL_HDL_Handle_t)serverHandle,
                                                     (void **)&l_pair)))
    {
        local_message_t l_message;

        l_message.messageLen = messageLen;

        if (messageLen > 0U)
        {
            l_message.message = (uint8_t *)IPC_TL_CTX_MALLOC_WRAPPER(l_pair->in.context, (uint32_t)messageLen);

            if (NULL != l_message.message)
            {
                memcpy(l_message.message, message, (size_t)messageLen);
            }
        }
        else
        {
            l_message.message = NULL;
        }

        if ((0U == messageLen) || (NULL != l_message.message))
        {

            l_status = IPC_TL_QUEUE_SendMsg((uint8_t *)&l_message, (uint16_t)sizeof(local_message_t), &l_pair->in, (uint8_t)IPC_TL_SERVER_ID_SELF, eventId, true);

            if ((IPC_TL_STATUS_OK != l_status) && (NULL != l_message.message))
            {
                (void)IPC_TL_CTX_FREE_WRAPPER(l_pair->in.context, l_message.message);
            }
        }
    }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

/** @brief Terminate a server instance.
  *
  * @param[in] serverHandle The handle of the server to terminate.
  *
  * @retval #IPC_TL_STATUS_OK on success.
  * @retval #IPC_TL_STATUS_FAIL on failure.
  */
SYSTEM_STATUS IPC_TL_SERVER_Terminate(IPC_TL_Handle serverHandle)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    local_queue_pair_t * l_pair = NULL;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_SERVER_Terminate");
    IPC_TL_LOG_PARAMS(("serverHandle 0x%x", serverHandle));

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject((SYSTEMUTIL_HDL_Handle_t)serverHandle,
                                                     (void **)&l_pair)))
    {
        uint32_t compLen = strlen(l_pair->name);

        /* Delete output queue */
        (void)strncpy(&l_pair->name[compLen], IPC_TL_BUF_OUT_POST, sizeof(IPC_TL_BUF_OUT_POST));
        IPC_TL_QUEUE_Destroy(l_pair->name, l_pair->out.queue);

        /* Delete input queue */
        (void)strncpy(&l_pair->name[compLen], IPC_TL_BUF_IN_POST, sizeof(IPC_TL_BUF_IN_POST));
        IPC_TL_QUEUE_Destroy(l_pair->name, l_pair->in.queue);

        /* Free IPC_TL object data */
        (void)IPC_TL_Free(l_pair->name);
        (void)IPC_TL_Free(l_pair);

        (void)SYSTEMUTIL_HDL_Destroy(serverHandle);
        l_status = IPC_TL_STATUS_OK;
    }
    else
    {
        IPC_TL_LOG_ERROR(("Unable to get SYSTEMUTIL object for this queue"));
    }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS IPC_TL_SERVER_Flush( IPC_TL_Handle serverHandle,
                                   uint8_t  clientNumber)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    local_queue_pair_t * l_pair = NULL;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_SERVER_Flush");
    IPC_TL_LOG_PARAMS(("serverHandle 0x%x, clientNumber 0x%x",serverHandle, clientNumber));

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject((SYSTEMUTIL_HDL_Handle_t)serverHandle,
                                                     (void **)&l_pair)))
    {
        IPC_TL_LOG_INFO(("IPC_TL_SERVER_Flush: name = %s, expected clientId = %d",
            l_pair->name, l_pair->clientId));

        IPC_TL_QUEUE_Flush(&l_pair->out, clientNumber);
        IPC_TL_QUEUE_Flush(&l_pair->in, clientNumber);
    }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEMUTIL_CTX_Context IPC_TL_getContext(void)
{
    return f_ipctlCtx;
}

