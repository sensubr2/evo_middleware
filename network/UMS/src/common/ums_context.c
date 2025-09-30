/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        ums_context.c
 * Description : UMS SYSTEMUTIL_CTX wrapper
 */
#include <stddef.h>
#include <stdint.h>
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "ums_common.h"

#include "ums_common_priv.h"
#include "ums_diag.h"
#include "ums_mem.h"

#include "ums_context.h"

/** UMS common SYSTEMUTIL context */
static SYSTEMUTIL_CTX_Context f_ums_ctx;

/** Mutex to protect reference count for context. */
static SYSTEMUTIL_THR_Mutex_t f_ums_ctx_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/** Count of number of callers who have requested the context. */
static int f_ctx_count = 0;

/** DIAG function passed to SYSTEMUTIL for info messages.
 *
 * @param[in] msg - Message to print
 *
 * @retval 0
 */
static int UMS_ctxInfo(char *msg)
{
    UMS_DECLARE_FN();
    UMS_LOG_INFO((msg));
    NOT_MODIFIED(msg);
    return 0;
}

/** DIAG function passed to SYSTEMUTIL for error messages.
 *
 * @param[in] msg - Error message to print
 *
 * @retval 0
 */
static int UMS_ctxError(char *msg)
{
    UMS_DECLARE_FN();
    UMS_LOG_ERROR((msg));
    NOT_MODIFIED(msg);
    return 0;
}

/** Allocate memory for SYSTEMUTIL.
 *
 * We have an extra version for two reasons:
 *
 *  - to avoid pointer coercion when passing the allocation function
 *    to #SYSTEMUTIL_CTX_ContextCreate.
 *
 *    We really want to keep our size_t version of alloc, because this
 *    should make our life easier when dealing with Lint warnings.
 *
 *  - to allow MEMWATCH to work properly when we've macro'd the
 *    standard version.
 */
static void *UMS_ctxAlloc(uint32_t size)
{
    return UMS_SYS_alloc((size_t) size);
}

/** Free memory for SYSTEMUTIL.
 *
 * We have an extra version for one reasons:
 *
 *  - to allow MEMWATCH to work properly when we've macro'd the
 *    standard version.
 */
static SYSTEM_STATUS UMS_ctxFree(void *ptr)
{
    return UMS_SYS_free(ptr);
}

SYSTEM_STATUS UMS_ctxGet(SYSTEMUTIL_CTX_Context *ctx)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    UMS_DECLARE_FN();

    if (ctx != NULL)
    {
        (void)SYSTEMUTIL_THR_MutexLock(&f_ums_ctx_mutex);
        if (f_ctx_count <= 0)
        {
            status = SYSTEMUTIL_CTX_ContextCreate(&f_ums_ctx,
                                                  UMS_ctxAlloc,
                                                  UMS_ctxFree,
                                                  UMS_ctxInfo,
                                                  UMS_ctxError);
            if (status == SYSTEMUTIL_STATUS_OK)
            {
                f_ctx_count = 1;
                *ctx = f_ums_ctx;
                status = UMS_STATUS_OK;
            }
            else
            {
                UMS_LOG_ERROR(("Failed to initialise SYSTEMUTIL context (0x%x)",
                               status));
                status = UMS_STATUS_FAILED;
            }
        }
        else
        {
            f_ctx_count++;
            *ctx = f_ums_ctx;
        }
        (void)SYSTEMUTIL_THR_MutexUnlock(&f_ums_ctx_mutex);
    }
    else
    {
        status = UMS_STATUS_FAILED;
    }

    return status;
}

void UMS_ctxRelease(void)
{
    UMS_DECLARE_FN();

    (void)SYSTEMUTIL_THR_MutexLock(&f_ums_ctx_mutex);

    f_ctx_count--;

    if (f_ctx_count <= 0)
    {
        SYSTEM_STATUS status;

        status = SYSTEMUTIL_CTX_ContextDestroy(f_ums_ctx);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            UMS_LOG_WARN(("Failed to destroy context (0x%x)",
                          status));
        }

        f_ctx_count = 0;
        f_ums_ctx = NULL;
    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_ums_ctx_mutex);

    return;
}
