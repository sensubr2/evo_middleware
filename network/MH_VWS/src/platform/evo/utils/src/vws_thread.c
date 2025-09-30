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
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"

#include "vws.h"
#include "vwss_private.h"
#include "vwss_diag.h"
#include "vws_context.h"

#include "vws_thread.h"

/* VWSS thread spawning functionality */

/** Copy of SYSTEMUTIL context */
static SYSTEMUTIL_CTX_Context f_ctx;

/** Count of threads running.
 *
 * -1 indicates thread library and context not initialised. This
 * should probably be protected by a mutex. */
static int f_thread_count = -1;

SYSTEM_STATUS VWS_ThreadCreate(SYSTEMUTIL_THR_Thread_t  *thread,
                               const char               *thread_name,
                               void *(*start_routine)(void *args),
                               void                     *arg)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    VWSS_DECLARE_FN();

    if (f_thread_count < 0)
    {
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Init()))
        {
            VWSS_LOG_ERROR(("Failed to initialise SYSTEMUTIL_THR!"));
            status = VWS_STATUS_FAILED;
        }
        else if (VWS_ctxGet(&f_ctx) != VWS_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Failed to get VWS_ctx!"));
            status = VWS_STATUS_FAILED;
            (void) SYSTEMUTIL_THR_Term();
        }
        else
        {
            f_thread_count = 0;
        }
    }

    if (status == VWS_STATUS_OK)
    {
        if (SYSTEMUTIL_THR_SetDetachState(thread,
                                               SYSTEMUTIL_THR_STATE_JOINABLE)
                != SYSTEMUTIL_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Failed to set thread detach state"));
            status = VWS_STATUS_FAILED;
        }
        else if (SYSTEMUTIL_THR_Create(thread, thread_name, start_routine, arg,
                                       f_ctx)
                 != SYSTEMUTIL_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Failed to create thread"));
            status = VWS_STATUS_FAILED;
        }
        else
        {
            f_thread_count++;
        }
    }

    if ((status != VWS_STATUS_OK) && (f_thread_count == 0))
    {
        VWS_ctxRelease();
        f_ctx = NULL;
        (void) SYSTEMUTIL_THR_Term();
        f_thread_count = -1;
    }

    return status;
}

SYSTEM_STATUS VWS_ThreadJoin(SYSTEMUTIL_THR_Thread_t *thread,
                             SYSTEM_STATUS *exit_val)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    SYSTEM_STATUS st;
    void *exitv;

    VWSS_DECLARE_FN();

    st = SYSTEMUTIL_THR_Join(thread, &exitv);
    if (!SYSTEM_STATUS_IS_OK(st))
    {
        VWSS_LOG_ERROR(("Thread join failed (0x%08x)", st));
        status = VWS_STATUS_FAILED;
    }
    else
    {
        *exit_val = *((SYSTEM_STATUS *) exitv);
    }

    f_thread_count--;

    if (f_thread_count == 0)
    {
        f_thread_count = -1;

        VWS_ctxRelease();

        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Term()))
        {
            status = VWS_STATUS_FAILED;
        }
    }

    return status;
}
