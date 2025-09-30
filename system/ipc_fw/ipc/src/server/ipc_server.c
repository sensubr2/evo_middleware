/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/


/**********
  Includes
 **********/

#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>

#include <unistd.h>
#include <fcntl.h>
#include <semaphore.h>
#include <poll.h>
#include <pthread.h>

#include <systemconfig.h>

#include "diag_log.h"
#include "systemutil_thread.h"
#include "ipc_server.h"
#include "ipc_wrapper.h"

/********************
  Symbolic constants
 ********************/


#define HANDLE_ASSIGN_BASE      2U   /*!< @brief Base handle to be assigned to connections */

#define MAX_READ_DISCARDED_DATA 1024    /*!< @brief Largest amount of data that can be discarded by read_discard */

#define EVENT_LOOP_POLL_TIMEOUT 10000   /*!< @brief Period of time to poll fds before returning (in ms)*/

#define KILOBYTE 1024U

#define IPC_SERVER_DIAG_SEGMENT_NAME (const char*)"IPC_SERVER"


/*****************
  Global variables
 *****************/
static uint32_t f_IPC_SERVER_reference_count;
static SYSTEMUTIL_THR_Mutex_t f_IPC_SERVER_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
static DIAG_LOG_uiSegmentId_t g_IPC_SERVER_segment;

/******************
  Global functions
 ******************/


SYSTEM_STATUS IPC_SERVER_Init(void)
{
    SYSTEM_STATUS status = IPC_SERVER_STATUS_OK;

    DIAG_DECLARE_FUNCTION("IPC_SERVER_Init");

    g_IPC_SERVER_segment = g_IPC_SERVER_segment;

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_IPC_SERVER_mutex)))
    {
        /* Only initialise once */
        if (f_IPC_SERVER_reference_count == 0U)
        {
            /* Configure DIAG */
            if (DIAG_LOG_Init() != DIAG_LOG_STATUS_SUCCESS)
            {
                status = IPC_SERVER_STATUS_ERROR;
            }
            else if (DIAG_LOG_RegisterTraceSegment(IPC_SERVER_DIAG_SEGMENT_NAME, (uint32_t)strlen(IPC_SERVER_DIAG_SEGMENT_NAME) + 1U, NULL, &g_IPC_SERVER_segment) != DIAG_LOG_STATUS_SUCCESS)
            {
                status = IPC_SERVER_STATUS_ERROR;
            }
            else
            {
                (void)DIAG_LOG_FormatTraceSegment(g_IPC_SERVER_segment, "", "", "%p %t %f@%l");

                if (!SYSTEM_STATUS_IS_OK(IPC_WRAPPER_Init(true)))
                {
                    status = IPC_SERVER_STATUS_ERROR;
                }
            }
        }
        f_IPC_SERVER_reference_count++;
        (void)SYSTEMUTIL_THR_MutexUnlock(&f_IPC_SERVER_mutex);
    }

    DIAG_LOG_FN_EXIT(g_IPC_SERVER_segment, status);
    return status;
}

SYSTEM_STATUS IPC_SERVER_Create(uint8_t const *componentName,
                                IPC_ComponentVersion version,
                                IPC_SERVER_ControlListener callback,
                                uint32_t server_comp_name_index,
                                IPC_SERVER_Address *address,
                                IPC_SERVER_Handle *serverHandle)
{
    SYSTEM_STATUS status = IPC_SERVER_STATUS_OK;

    DIAG_DECLARE_FUNCTION("IPC_SERVER_Create");
    DIAG_LOG_FN_ENTRY(g_IPC_SERVER_segment);

    if (!SYSTEM_STATUS_IS_OK(IPC_WRAPPER_ServerCreate(componentName,
                                                      version,
                                                      callback,
                                                      server_comp_name_index,
                                                      address,
                                                      serverHandle)))
    {
        status = IPC_SERVER_STATUS_ERROR;
    }

    DIAG_LOG_FN_EXIT(g_IPC_SERVER_segment, status);
    return status;
}

SYSTEM_STATUS IPC_SERVER_AddInterface(IPC_SERVER_Handle serverHandle,
                                      const uint8_t *interfaceName,
                                      IPC_SERVER_InterfaceListener callback)
{
    SYSTEM_STATUS status = IPC_SERVER_STATUS_OK;

    DIAG_DECLARE_FUNCTION("IPC_SERVER_AddInterface");
    DIAG_LOG_FN_ENTRY(g_IPC_SERVER_segment);

    if (!SYSTEM_STATUS_IS_OK(IPC_WRAPPER_ServerAddInterface(serverHandle,
                                                            interfaceName,
                                                            callback)))
    {
        status = IPC_SERVER_STATUS_ERROR;
    }

    DIAG_LOG_FN_EXIT(g_IPC_SERVER_segment, status);
    return status;
}

SYSTEM_STATUS IPC_SERVER_Send(IPC_ConnectionHandle conHandle,
                              IPC_MessageId msgId,
                              const uint8_t *message,
                              uint16_t bytesLength)
{
    SYSTEM_STATUS status = IPC_SERVER_STATUS_OK;

    DIAG_DECLARE_FUNCTION("IPC_SERVER_Send");
    DIAG_LOG_FN_ENTRY(g_IPC_SERVER_segment);

    if (!SYSTEM_STATUS_IS_OK(IPC_WRAPPER_ServerSend(conHandle,
                                                    msgId,
                                                    message,
                                                    bytesLength)))
    {
        status = IPC_SERVER_STATUS_ERROR;
    }

    DIAG_LOG_FN_EXIT(g_IPC_SERVER_segment, status);
    return status;
}

SYSTEM_STATUS IPC_SERVER_Term(void)
{
    SYSTEM_STATUS status = IPC_SERVER_STATUS_OK;

    DIAG_DECLARE_FUNCTION("IPC_SERVER_Term");
    DIAG_LOG_FN_ENTRY(g_IPC_SERVER_segment);


    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexLock(&f_IPC_SERVER_mutex)))
    {
        if (f_IPC_SERVER_reference_count == 1U)
        {
            if (!SYSTEM_STATUS_IS_OK(IPC_WRAPPER_Term(true)))
            {
                status = IPC_SERVER_STATUS_ERROR;
            }

            (void)DIAG_LOG_UnregisterTraceSegment(g_IPC_SERVER_segment);
            (void)DIAG_LOG_Term();
        }

        f_IPC_SERVER_reference_count = (f_IPC_SERVER_reference_count == 0U) ? 0U : (f_IPC_SERVER_reference_count - 1U);
        (void)SYSTEMUTIL_THR_MutexUnlock(&f_IPC_SERVER_mutex);
    }

    return status;
}

SYSTEM_STATUS IPC_SERVER_Terminate(IPC_SERVER_Handle serverHandle)
{
    SYSTEM_STATUS status = IPC_SERVER_STATUS_OK;

    DIAG_DECLARE_FUNCTION("IPC_SERVER_Terminate");
    DIAG_LOG_FN_ENTRY(g_IPC_SERVER_segment);

    if (!SYSTEM_STATUS_IS_OK(IPC_WRAPPER_ServerTerminate(serverHandle)))
    {
        status = IPC_SERVER_STATUS_ERROR;
    }

    DIAG_LOG_FN_EXIT(g_IPC_SERVER_segment, status);
    return status;
}

SYSTEM_STATUS IPC_SERVER_CloseClientConnection(IPC_ConnectionHandle conHandle)
{
    SYSTEM_STATUS status = IPC_SERVER_STATUS_OK;

    DIAG_DECLARE_FUNCTION("IPC_SERVER_CloseClientConnection");
    DIAG_LOG_FN_ENTRY(g_IPC_SERVER_segment);

    if (!SYSTEM_STATUS_IS_OK(IPC_WRAPPER_ServerCloseClientConnection(conHandle)))
    {
        status = IPC_SERVER_STATUS_ERROR;
    }

    DIAG_LOG_FN_EXIT(g_IPC_SERVER_segment, status);
    return status;
}

