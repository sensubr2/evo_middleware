/*
   Copyright (c) NDS Limited Now part of Cisco: 2013

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */
#include "aggregator_debug.h"
#include "magtype.h"

DIAG_LOG_uiSegmentId_t g_aggr_seg_id = 0;

#define MAG_DIAG_NAME  "AGGR"

/** Initialises the diagnostics
 *
 *
 *  @retval #MAG_STATUS_OK
 *  @retval #MAG_STATUS_ERR
 */
MAG_STATUS Mag_Diag_Init()
{
    MAG_STATUS status = MAG_STATUS_OK;

    /* Ensure the DIAG client library is initialised */
    if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_Init()))
    {
        status = MAG_STATUS_ERR;
    }
    else if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_RegisterTraceSegment(
                                                   MAG_DIAG_NAME,
                                                   strlen(MAG_DIAG_NAME),
                                                   NULL,
                                                   &g_aggr_seg_id)))
    {
        status = MAG_STATUS_ERR;
        (void) DIAG_LOG_Term();
    }
    else
    {

    }
    return status;
}

/** Terminates the diagnostics
 *
 *
 *  @retval #MAG_STATUS_OK
 *  @retval #MAG_STATUS_ERR
 */
MAG_STATUS Mag_Diag_Term()
{
    MAG_STATUS status = MAG_STATUS_OK;

    if(g_aggr_seg_id)
    {
        if (!SYSTEM_STATUS_IS_OK(DIAG_LOG_UnregisterTraceSegment(g_aggr_seg_id)))
        {
            status = MAG_STATUS_ERR;
        }
        (void) DIAG_LOG_Term();
        g_aggr_seg_id = 0;
    }

    return status;
}

