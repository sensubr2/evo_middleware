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
*  Project Name        :  NDS IPC Util context
*  Task/Module Name    :
*  File Name           :  ipcutil_ctx.c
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
/* General includes */
#include <stdio.h>
#include <stdlib.h>

#include <pthread.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <semaphore.h>
#include <unistd.h>

/* API includes */
/* Intermodule includes */
#include "systemutil_thread.h"
#include "ipcutil_msg.h"
#include "ipcutil.h"
#include "ipcutil_ctx.h"
#include "diag_log.h"

/*****************************************************************************
 Defines
 ****************************************************************************/

/*****************************************************************************
 static Variables
 ****************************************************************************/
static SYSTEMUTIL_THR_Mutex_t  f_mutex_ipc_ctx = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static IPCUtil_Context f_ipc_ctx[IPC_CONTEXT_MAX] = {{0},};

/*****************************************************************************
 External Variables
 ****************************************************************************/
/** @brief DIAG_LOG segment handle */
extern DIAG_LOG_uiSegmentId_t g_IPCUTIL_segment;

/*****************************************************************************
 Function definition
 ****************************************************************************/
void IPCUtil_InitIpcCtx(void)
{
    uint8_t ipc_ctx_idx = 0;

    for (ipc_ctx_idx = 0; ipc_ctx_idx < IPC_CONTEXT_MAX; ipc_ctx_idx++)
    {
        f_ipc_ctx[ipc_ctx_idx].id = IPC_INVALID_CTX;
    }
}

IPCUtil_Context * IPCUtil_GetFreeSyncIpcCtx(void)
{
    uint8_t ipc_ctx_idx = IPC_INVALID_CTX;
    SYSTEM_STATUS lock_stat = SYSTEMUTIL_STATUS_OK;

    IPC_UTIL_DBG_DECLARE("IPCUtil_GetFreeSyncIpcCtx");

    /* Lock Mutex */
    lock_stat = SYSTEMUTIL_THR_MutexLock(&f_mutex_ipc_ctx);
    if (!SYSTEM_STATUS_IS_OK(lock_stat))
    {
        IPC_UTIL_DBG_ERROR(("IPCUtil_GetFreeSyncIpcCtx: THR_MutexLock: Error"));
        goto Exit;
    }

    for (ipc_ctx_idx = 0; ipc_ctx_idx < IPC_CONTEXT_MAX &&
        f_ipc_ctx[ipc_ctx_idx].id != IPC_INVALID_CTX; ipc_ctx_idx++)
        ;

    if (ipc_ctx_idx == IPC_CONTEXT_MAX)
    {
        /* ERROR: No ipc context available */
        IPC_UTIL_DBG_ERROR(("IPCUtil_GetFreeSyncIpcCtx: No ipc context available"));
        ipc_ctx_idx = IPC_INVALID_CTX;
        goto Exit;
    }

    f_ipc_ctx[ipc_ctx_idx].id = ipc_ctx_idx;
    sem_init(&f_ipc_ctx[ipc_ctx_idx].sem, 0, 0);

    lock_stat = SYSTEMUTIL_THR_MutexUnlock(&f_mutex_ipc_ctx);
    if (!SYSTEM_STATUS_IS_OK(lock_stat))
    {
        /* ERROR: in unlocking mutex */
        IPC_UTIL_DBG_ERROR(("IPCUtil_GetFreeSyncIpcCtx: THR_MutexUnlock: Error"));
        f_ipc_ctx[ipc_ctx_idx].id = IPC_INVALID_CTX;
        ipc_ctx_idx = IPC_INVALID_CTX;
        goto Exit;
    }
    /* UnLock Mutex */

Exit:
    return (ipc_ctx_idx != IPC_INVALID_CTX) ? &f_ipc_ctx[ipc_ctx_idx] : 0;
}

IPCUtil_Context * IPCUtil_GetIpcCtx(uint8_t idx)
{
    return (idx != IPC_INVALID_CTX) ? &f_ipc_ctx[idx] : 0;
}

void IPCUtil_ReleaseSyncIpcCtx(IPCUtil_Context *ctx)
{
    SYSTEM_STATUS lock_stat = SYSTEMUTIL_STATUS_OK;

    IPC_UTIL_DBG_DECLARE("IPCUtil_ReleaseSyncIpcCtx");

    if (!ctx)
    {
        IPC_UTIL_DBG_ERROR(("IPCUtil_ReleaseSyncIpcCtx: NULL Parameter"));
        return;
    }

    /* Lock Mutex */
    lock_stat = SYSTEMUTIL_THR_MutexLock(&f_mutex_ipc_ctx);
    if (!SYSTEM_STATUS_IS_OK(lock_stat))
    {
        IPC_UTIL_DBG_ERROR(("IPCUtil_ReleaseSyncIpcCtx: THR_MutexLock Failed"));
        return;
    }

    ctx->id = IPC_INVALID_CTX;

    lock_stat = SYSTEMUTIL_THR_MutexUnlock(&f_mutex_ipc_ctx);
    if (!SYSTEM_STATUS_IS_OK(lock_stat))
    {
        IPC_UTIL_DBG_ERROR(("IPCUtil_ReleaseSyncIpcCtx: THR_MutexUnlock Failed"));
        return;
    }
    /* UnLock Mutex */
}

void IPCUtil_CheckAndReleaseIpcCtx(uint32_t conn_handle)
{
    uint8_t ipc_ctx_idx = IPC_INVALID_CTX;
    SYSTEM_STATUS lock_stat = SYSTEMUTIL_STATUS_OK;

    IPC_UTIL_DBG_DECLARE("IPCUtil_CheckAndReleaseIpcCtx");

    /* Lock Mutex */
    lock_stat = SYSTEMUTIL_THR_MutexLock(&f_mutex_ipc_ctx);
    if (!SYSTEM_STATUS_IS_OK(lock_stat))
    {
        IPC_UTIL_DBG_ERROR(("IPCUtil_CheckAndReleaseIpcCtx: THR_MutexLock: Error"));
        goto Exit;
    }

    for (ipc_ctx_idx = 0; ipc_ctx_idx < IPC_CONTEXT_MAX; ipc_ctx_idx++)
    {
        if(f_ipc_ctx[ipc_ctx_idx].conn_handle == conn_handle)
        {
            sem_post(&(f_ipc_ctx[ipc_ctx_idx].sem));
        }
    }

    lock_stat = SYSTEMUTIL_THR_MutexUnlock(&f_mutex_ipc_ctx);
    if (!SYSTEM_STATUS_IS_OK(lock_stat))
    {
        /* ERROR: in unlocking mutex */
        IPC_UTIL_DBG_ERROR(("IPCUtil_CheckAndReleaseIpcCtx: THR_MutexUnlock: Error"));
        goto Exit;
    }
    /* UnLock Mutex */

Exit:
    return;
}


