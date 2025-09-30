/*
 * Copyright (c) Cisco Systems, Inc. 2013
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */
#include <stddef.h>
#include <stdint.h>
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

#include "vws.h"
#include "vwss_private.h"
#include "vwss_diag.h"
#include "vws_mem.h"

#include "vws_context.h"

/** VWS common SYSTEMUTIL context */
static SYSTEMUTIL_CTX_Context f_vws_ctx;

/** Mutex to protect reference count for context. */
static SYSTEMUTIL_THR_Mutex_t f_vws_ctx_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;

/** Count of number of callers who have requested the context. */
static int f_ctx_count = 0;

/** DIAG function passed to SYSTEMUTIL for info messages.
 *
 * @param[in] msg - Message to print
 *
 * @retval 0
 */
static int VWS_ctxInfo(char *msg)
{
    VWSS_DECLARE_FN();
    VWSS_LOG_INFO((msg));
    NOT_MODIFIED(msg);
    return 0;
}

/** DIAG function passed to SYSTEMUTIL for error messages.
 *
 * @param[in] msg - Error message to print
 *
 * @retval 0
 */
static int VWS_ctxError(char *msg)
{
    VWSS_DECLARE_FN();
    VWSS_LOG_ERROR((msg));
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
static void *VWS_ctxAlloc(uint32_t size)
{
    return VWS_alloc((size_t) size);
}

/** Free memory for SYSTEMUTIL.
 *
 * We have an extra version for one reasons:
 *
 *  - to allow MEMWATCH to work properly when we've macro'd the
 *    standard version.
 */
static SYSTEM_STATUS VWS_ctxFree(void *ptr)
{
    return VWS_free(ptr);
}

SYSTEM_STATUS VWS_ctxGet(SYSTEMUTIL_CTX_Context *ctx)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    VWSS_DECLARE_FN();

    if (ctx != NULL)
    {
        (void)SYSTEMUTIL_THR_MutexLock(&f_vws_ctx_mutex);
        if (f_ctx_count <= 0)
        {
            status = SYSTEMUTIL_CTX_ContextCreate(&f_vws_ctx,
                                                  VWS_ctxAlloc,
                                                  VWS_ctxFree,
                                                  VWS_ctxInfo,
                                                  VWS_ctxError);
            if (status == SYSTEMUTIL_STATUS_OK)
            {
                VWSS_LOG_INFO(("SYSTEMUTIL_CTX_ContextCreate Success(0x%x)",
                               status));
                f_ctx_count = 1;
                *ctx = f_vws_ctx;
                status = VWS_STATUS_OK;
            }
            else
            {
                VWSS_LOG_ERROR(("Failed to initialise SYSTEMUTIL context (0x%x)",
                               status));
                status = VWS_STATUS_FAILED;
            }
        }
        else
        {
            f_ctx_count++;
            *ctx = f_vws_ctx;
        }
        (void)SYSTEMUTIL_THR_MutexUnlock(&f_vws_ctx_mutex);
    }
    else
    {
        status = VWS_STATUS_FAILED;
    }

    return status;
}

void VWS_ctxRelease(void)
{
    VWSS_DECLARE_FN();

    (void)SYSTEMUTIL_THR_MutexLock(&f_vws_ctx_mutex);

    f_ctx_count--;

    if (f_ctx_count <= 0)
    {
        SYSTEM_STATUS status;

        status = SYSTEMUTIL_CTX_ContextDestroy(f_vws_ctx);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            VWSS_LOG_WARN(("Failed to destroy context (0x%x)",
                          status));
        }

        f_ctx_count = 0;
        f_vws_ctx = NULL;
    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&f_vws_ctx_mutex);

    return;
}
