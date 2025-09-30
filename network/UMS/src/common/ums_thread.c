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
 */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "ums_common.h"

#include "ums_common_priv.h"
#include "ums_diag.h"
#include "ums_context.h"

#include "ums_thread.h"

/* UMS thread spawning functionality */

/** Copy of SYSTEMUTIL context */
static SYSTEMUTIL_CTX_Context f_ctx;

/** Count of threads running.
 *
 * -1 indicates thread library and context not initialised. This
 * should probably be protected by a mutex. */
static int f_thread_count = -1;

SYSTEM_STATUS UMS_ThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
                               const char               *thread_name,
                               void *(*start_routine)(void *args),
                               void                     *arg)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    UMS_DECLARE_FN();

    if (f_thread_count < 0)
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Init()))
        {
            UMS_LOG_ERROR(("Failed to initialise SYSTEMUTIL_THR!"));
            status = UMS_STATUS_FAILED;
        }
        else if (UMS_ctxGet(&f_ctx) != UMS_STATUS_OK)
        {
            status = UMS_STATUS_FAILED;
            (void) SYSTEMUTIL_THR_Term();
        }
        else
        {
            f_thread_count = 0;
        }
    }

    if (status == UMS_STATUS_OK)
    {
        if (SYSTEMUTIL_THR_InitThreadParamFromConfigFile(thread, "ums.cfg",
                                                         thread_name)
            != SYSTEMUTIL_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to initialise thread"));
            status = UMS_STATUS_FAILED;
        }
        else if (SYSTEMUTIL_THR_SetDetachState(thread,
                                               SYSTEMUTIL_THR_STATE_JOINABLE)
                != SYSTEMUTIL_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to set thread detach state"));
            status = UMS_STATUS_FAILED;
        }
        else if (SYSTEMUTIL_THR_Create(thread, thread_name, start_routine, arg,
                                       f_ctx)
                 != SYSTEMUTIL_STATUS_OK)
        {
            UMS_LOG_ERROR(("Failed to create thread"));
            status = UMS_STATUS_FAILED;
        }
        else
        {
            f_thread_count++;
        }
    }

    if ((status != UMS_STATUS_OK) && (f_thread_count == 0))
    {
        (void) SYSTEMUTIL_THR_Term();
        f_thread_count = -1;
    }

    return status;
}

SYSTEM_STATUS UMS_ThreadJoin(SYSTEMUTIL_THR_Thread_t *thread,
                             SYSTEM_STATUS *exit_val)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    void *exitv;

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Join(thread, &exitv)))
    {
        status = UMS_STATUS_FAILED;
    }

    *exit_val = *((SYSTEM_STATUS *) exitv);

    f_thread_count--;

    if (f_thread_count == 0)
    {
        f_thread_count = -1;

        UMS_ctxRelease();

        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Term()))
        {
            status = UMS_STATUS_FAILED;
        }
    }

    return status;
}
