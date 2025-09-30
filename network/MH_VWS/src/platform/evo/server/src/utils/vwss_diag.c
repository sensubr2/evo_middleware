/*
 * Copyright (c) NDS Limited 2012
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
 * File :        vwss_diag.c
 * Description : VWSS diagnostic wrappers.
 *
 * This file maintains the DIAG handles used by the component, and
 * exports functions that allow the rest of the component to call DIAG
 * without knowing the handles.
 */
#include <stddef.h>
#include "system_common.h"
#include "diag_log.h"

#include "vws.h"
#include "vwss_private.h"

#include "vwss_diag.h"

/* The segment IDs need to be global because the DIAG macros have to
 * expand in the calling functions to work */

/* The main one. */
DIAG_LOG_uiSegmentId_t g_vwss_dg_seg_id;

/* For detailed work on VWSS properties and objects. */
DIAG_LOG_uiSegmentId_t g_vwss_prop_dg_seg_id;

/** Number of times we've been initialised.
 *
 * This is to track initialisation by client and server (when in the
 * same process). The client code ensures it should only initialise us
 * once. */
static int f_init_count = 0;

/******************************************************************************
 * Initialise diagnostics
 ******************************************************************************/
SYSTEM_STATUS VWSS_InitialiseDiagnostics(void)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;

    if (f_init_count == 0)
    {
        /* Ensure the DIAG client library is initialised */
        if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_Init()))
        {
            status = VWS_STATUS_FAILED;
        }
        else if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_RegisterTraceSegment(
                                                       "VWSS",
                                                       sizeof("VWSS") - 1u,
                                                       NULL,
                                                       &g_vwss_dg_seg_id)))
        {
            status = VWS_STATUS_FAILED;

            (void) DIAG_LOG_Term();
        }
        else if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_RegisterTraceSegment(
                                                       "VWSS_PROP",
                                                       sizeof("VWSS_PROP") - 1u,
                                                       NULL,
                                                       &g_vwss_prop_dg_seg_id)))
        {
            VWSS_DECLARE_FN();

            status = VWS_STATUS_FAILED;

            DIAG_LOG_ERROR(g_vwss_dg_seg_id,
                           ("Registration of \"VWSS_PROP\" segment failed"));

            (void) DIAG_LOG_UnregisterTraceSegment(g_vwss_dg_seg_id);

            (void) DIAG_LOG_Term();
        }
        else
        {
            /* Initialise other segments. Note that if any segment
             * fails, you should unregister all of them. */
        }
    }

    if (status == VWS_STATUS_OK)
    {
        f_init_count++;
    }

    return status;
}

SYSTEM_STATUS VWSS_UninitialiseDiagnostics(void)
{
    SYSTEM_STATUS status = VWS_STATUS_OK;
    SYSTEM_STATUS fstat;

    if (f_init_count == 1)
    {
        fstat = DIAG_LOG_UnregisterTraceSegment(g_vwss_dg_seg_id);

        if ((fstat != DIAG_LOG_STATUS_SUCCESS) &&
            (fstat != DIAG_LOG_STATUS_QUERY_FAILURE))
        {
            status = VWS_STATUS_FAILED;
        }

        fstat = DIAG_LOG_UnregisterTraceSegment(g_vwss_prop_dg_seg_id);

        if ((fstat != DIAG_LOG_STATUS_SUCCESS) &&
            (fstat != DIAG_LOG_STATUS_QUERY_FAILURE))
        {
            status = VWS_STATUS_FAILED;
        }

        /* Uninitialise other segments */

        /* Kill diagnostics */
        if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_Term()))
        {
            status = VWS_STATUS_FAILED;
        }
    }

    /* Even on a failed uninit., we've attempted to clear up everything,
     * so we still need to decrement. */
    if (f_init_count != 0)
    {
        f_init_count--;
    }

    return status;
}
