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
*  Project Name        :  NDS IPC Util
*  Task/Module Name    :
*  File Name           :  ipcutil.c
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

#include "diag_log.h"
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

/*****************************************************************************
 Defines
 ****************************************************************************/
#define IPCUTIL_DIAG_SEGMENT_NAME    (const char*)"IPCUTIL"

/*****************************************************************************
 Global Variables
 ****************************************************************************/
/** @brief DIAG_LOG segment handle */
DIAG_LOG_uiSegmentId_t g_IPCUTIL_segment;

/*****************************************************************************
 Function definition
 ****************************************************************************/
SYSTEM_STATUS IPCUtil_Init(uint8_t *process_name)
{
    SYSTEM_STATUS status = IPCUTIL_STATUS_ERROR;
    uint8_t memory_pool_name[IPCUTIL_MEMMAN_MAX_POOL_NAME_LENGTH] = {0};

    IPC_UTIL_DBG_DECLARE("IPCUtil_Init");

    if (DIAG_LOG_Init() == DIAG_LOG_STATUS_SUCCESS)
    {
        if (DIAG_LOG_RegisterTraceSegment(IPCUTIL_DIAG_SEGMENT_NAME, (uint32_t)strlen(IPCUTIL_DIAG_SEGMENT_NAME)+1U,
            NULL, &g_IPCUTIL_segment) == DIAG_LOG_STATUS_SUCCESS)
        {
            (void)DIAG_LOG_FormatTraceSegment(g_IPCUTIL_segment, "", "", "%p %t %f@%l");
        }
    }

    sprintf((char *)memory_pool_name, "%s_MEMORY_POOL", process_name);

    IPC_UTIL_DBG_INFO(("IPCUtil_Init Mem pool Name: %s", memory_pool_name));

    IPCUtil_InitIpcCtx();

    if (SYSTEMUTIL_THR_Init() != SYSTEMUTIL_STATUS_OK)
    {
        IPC_UTIL_DBG_ERROR(("IPCUtil_Init SYSTEMUTIL_THR_Init() Failed"));
    }

    if (SYSTEMUTIL_THR_SetProcessName((const char *)process_name,
        strlen((char *)process_name)) != SYSTEMUTIL_STATUS_OK)
    {
        IPC_UTIL_DBG_ERROR(("IPCUtil_Init SYSTEMUTIL_THR_SetProcessName() Failed"));
    }

    IPC_UTIL_DBG_INFO(("IPCUtil_Init Before : MEMMAN_API_Init()"));

    if (MEMMAN_API_Init() != MEMMAN_API_STATUS_OK)
    {
        IPC_UTIL_DBG_ERROR(("IPCUtil_Init MEMMAN_API_Init() Failed"));
    }

    IPC_UTIL_DBG_INFO(("IPCUtil_Init Before : SYSTEMITC_API_Init()"));
    if (SYSTEMITC_API_Init() != SYSTEMITC_OK)
    {
        IPC_UTIL_DBG_ERROR(("IPCUtil_Init SYSTEMITC_API_Init() Failed"));
    }

    IPC_UTIL_DBG_INFO(("IPCUtil_Init Before : IPCUtil_MEMMAN_InitMemoryPool()"));
    if (IPCUtil_MEMMAN_InitMemoryPool((const char *)memory_pool_name,
        IPCUTIL_MEMORY_POOL_DEFAULT_NAME, IPCUTIL_MEMORY_POOL_DEFAULT_INITIAL_SIZE,
        IPCUTIL_MEMORY_POOL_DEFAULT_CHUNK_SIZE) != MEMMAN_API_STATUS_OK)
    {
        IPC_UTIL_DBG_ERROR(("IPCUtil_Init IPCUtil_MEMMAN_InitMemoryPool() Failed"));
    }
    else
    {
        IPC_UTIL_DBG_INFO(("IPCUtil_Init: PreRequisite Init done"));
        status = IPCUTIL_STATUS_OK;
    }

    IPC_UTIL_DBG_FN_EXIT(status);

    return status;
}

