/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 *
 * File :        ums_diag.c
 * Description : UMS diagnostic wrappers.
 *
 * This file maintains the DIAG handles used by the component, and
 * exports functions that allow the rest of the component to call DIAG
 * without knowing the handles.
 */
#include <stddef.h>
#include "system_common.h"
#include "diag_log.h"

#include "ums_common.h"

#include "ums_diag.h"

/* The segment IDs need to be global because the DIAG macros have to
 * expand in the calling functions to work */
DIAG_LOG_uiSegmentId_t g_ums_dg_seg_id;

/** Number of times we've been initialised.
 *
 * This is to track initialisation by client and server (when in the
 * same process). The client code ensures it should only initialise us
 * once. */
static int f_init_count = 0;

#define SESS "UMS"

/******************************************************************************
 * Initialise diagnostics
 ******************************************************************************/
SYSTEM_STATUS UMS_InitialiseDiagnostics(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;

    if (f_init_count < 1)
    {
        /* Ensure the DIAG client library is initialised */
        if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_Init()))
        {
            status = UMS_STATUS_FAILED;
        }
        else if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_RegisterTraceSegment(
                                                       SESS,
                                                       sizeof(SESS) - 1u,
                                                       NULL,
                                                       &g_ums_dg_seg_id)))
        {
            status = UMS_STATUS_FAILED;
            (void) DIAG_LOG_Term();
        }
        else /* Initialise other segments. Note that if any segment
              * fails, you should unregister all of them. */
        {

        }
    }

    if (status == UMS_STATUS_OK)
    {
        f_init_count++;
    }

    return status;
}

SYSTEM_STATUS UMS_UninitialiseDiagnostics(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    SYSTEM_STATUS fstat;

    if (f_init_count <= 1)
    {
        fstat = DIAG_LOG_UnregisterTraceSegment(g_ums_dg_seg_id);

        if ((fstat != DIAG_LOG_STATUS_SUCCESS) &&
            (fstat != DIAG_LOG_STATUS_QUERY_FAILURE))
        {
            status = UMS_STATUS_FAILED;
        }

        /* Uninitialise other segments */

        /* Kill diagnostics */
        if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_Term()))
        {
            status = UMS_STATUS_FAILED;
        }
    }

    /* Even on a failed uninit, we've attemted to clear up everything,
     * so unconditionally decrement. */
    f_init_count--;

    return status;
}

