/*
Copyright (c) NDS Limited 2008

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <pthread.h>

#include <system_common.h>

#include "ipc_client.h"
#include "ipc_wrapper.h"
#include "diag_log.h"
#include "memman_api.h"
#include "systemutil_thread.h"

/*!< @brief The longest interface name allowed (names are not null-terminated) */
#define IPC_MAX_INTERFACE_NAME_LENGTH (IPC_TRANSPORT_MAX_PACKET_SIZE - EST_REQ_HDR_SIZE)

#define IPC_CLIENT_DIAG_SEGMENT_NAME    (const char*)"IPC_CLIENT"

#define KILOBYTE                        (1024U)


/** @brief DIAG_LOG segment handle */
DIAG_LOG_uiSegmentId_t g_IPC_CLIENT_segment;

/** @brief MEMMAN_API pool handle */
MEMMAN_API_MemoryPoolHandle * g_IPC_CLIENT_mempool;

static uint32_t f_referenceCount = 0U;
static SYSTEMUTIL_THR_Mutex_t f_initMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;

/* static pthread_mutexattr_t f_IPC_CLIENT_openMutex_attr; */


SYSTEM_STATUS IPC_CLIENT_Init(void)
{
    SYSTEM_STATUS status = IPC_CLIENT_STATUS_ERROR;

    DIAG_DECLARE_FUNCTION("IPC_CLIENT_Init");

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_initMutex)))
    {
        if(f_referenceCount == 0U)
        {
            /* Configure DIAG */
            if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
            {
                if (DIAG_LOG_RegisterTraceSegment(IPC_CLIENT_DIAG_SEGMENT_NAME, (uint32_t)strlen(IPC_CLIENT_DIAG_SEGMENT_NAME)+1U,
                                                  NULL, &g_IPC_CLIENT_segment) == DIAG_LOG_STATUS_SUCCESS)
                {
                    (void)DIAG_LOG_FormatTraceSegment(g_IPC_CLIENT_segment, "", "", "%p %t %f@%l");

                    if(SYSTEM_STATUS_IS_OK(IPC_WRAPPER_Init(false)))
                    {
                        status = IPC_CLIENT_STATUS_OK;
                    }
                }
            }
        }
        else
        {
            status = IPC_CLIENT_STATUS_OK;
        }

        f_referenceCount++;
        (void)SYSTEMUTIL_THR_MutexUnlock(&f_initMutex);
    }

    return status;
}

SYSTEM_STATUS IPC_CLIENT_Term(void)
{
    SYSTEM_STATUS status = IPC_CLIENT_STATUS_ERROR;

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_initMutex)))
    {
        status = IPC_CLIENT_STATUS_OK;
        if(f_referenceCount == 0U)
        {
            /*Diag logging commented out to prevet calls when client/server is not initialized*/
            /*DIAG_LOG_ERROR(g_IPC_CLIENT_segment, ("Init / Term calls unbalanced"));*/ /* diag closed by now */
            status = IPC_CLIENT_STATUS_ERROR;
        }
        else
        {
            f_referenceCount--;

            if (f_referenceCount == 0U)
            {
                if(!SYSTEM_STATUS_IS_OK(IPC_WRAPPER_Term(false)))
                {
                    status = IPC_CLIENT_STATUS_ERROR;
                }
                else if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_Term()))
                {
                    status = IPC_CLIENT_STATUS_ERROR;
                }
                else
                {
                    /* Nothing to do here */
                }
            }
        }

        (void)SYSTEMUTIL_THR_MutexUnlock(&f_initMutex);
    }

    return status;
}

SYSTEM_STATUS IPC_CLIENT_Open(uint8_t *ipcAddress,
                              uint8_t *interfaceName,
                              uint8_t *connthreadinfoname,
                              IPC_ClientVersion clientVersion,
                              IPC_CLIENT_Listener callback,
                              IPC_ConnectionHandle *handle,
                              IPC_ComponentVersion *componentVersion)
{
    SYSTEM_STATUS status = IPC_CLIENT_STATUS_OK;

    DIAG_DECLARE_FUNCTION("IPC_CLIENT_Open");
    DIAG_LOG_FN_ENTRY(g_IPC_CLIENT_segment);
    DIAG_LOG_PARAMS(g_IPC_CLIENT_segment,
                    ("ipcAddress %s interfaceName %s clientVersion %u callback 0x%x handle 0x%x componentVersion 0x%x",
                    ipcAddress,
                    interfaceName,
                    clientVersion,
                    callback,
                    handle,
                    componentVersion));

    if (!SYSTEM_STATUS_IS_OK(IPC_WRAPPER_ClientOpen(ipcAddress,
                                                    interfaceName,
                                                    connthreadinfoname,
                                                    clientVersion,
                                                    callback,
                                                    handle,
                                                    componentVersion)))
    {
        status = IPC_CLIENT_STATUS_ERROR;
    }

    DIAG_LOG_FN_EXIT(g_IPC_CLIENT_segment, status);
    return status;
}


SYSTEM_STATUS IPC_CLIENT_Send(IPC_ConnectionHandle handle,
                              IPC_MessageId msgId,
                              uint8_t *message,
                              uint16_t messageLen)
{
    SYSTEM_STATUS status = IPC_CLIENT_STATUS_ERROR;

    DIAG_DECLARE_FUNCTION("IPC_CLIENT_Send");
    DIAG_LOG_FN_ENTRY(g_IPC_CLIENT_segment);
    DIAG_LOG_PARAMS(g_IPC_CLIENT_segment,
                    ("handle %u msgId %u message 0x%x messageLen %u",
                    handle,
                    msgId,
                    message,
                    messageLen));

    if(handle == IPC_HANDLE_INVALID)
    {
        DIAG_LOG_ERROR(g_IPC_CLIENT_segment, ("Invalid IPC handle"));
    }
    else if((message == NULL) && (messageLen != 0U))
    {
        DIAG_LOG_ERROR(g_IPC_CLIENT_segment, ("NULL message pointer"));
    }
    else if (!SYSTEM_STATUS_IS_OK(IPC_WRAPPER_ClientSend(handle,
                                                    msgId,
                                                    message,
                                                    messageLen)))
    {
        DIAG_LOG_ERROR(g_IPC_CLIENT_segment, ("IPC_WRAPPER_ClientSend returned error"));
    }
    else
    {
        DIAG_LOG_INFO(g_IPC_CLIENT_segment,("IPC_WRAPPER_ClientSend returned successfully"));
        status = IPC_CLIENT_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_IPC_CLIENT_segment, status);
    return status;
}

SYSTEM_STATUS IPC_CLIENT_Close(IPC_ConnectionHandle handle)
{
    SYSTEM_STATUS status = IPC_CLIENT_STATUS_OK;

    DIAG_DECLARE_FUNCTION("IPC_CLIENT_Close");
    DIAG_LOG_FN_ENTRY(g_IPC_CLIENT_segment);
    DIAG_LOG_PARAMS(g_IPC_CLIENT_segment,
                    ("handle %u",
                    handle));

    if (!SYSTEM_STATUS_IS_OK(IPC_WRAPPER_ClientClose(handle)))
    {
        status = IPC_CLIENT_STATUS_ERROR;
    }

    DIAG_LOG_FN_EXIT(g_IPC_CLIENT_segment, status);
    return status;
}
