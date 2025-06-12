/*
Copyright (c) NDS Limited 2015

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifdef AVCU_STANDALONE
#ifdef NDS_BUILD_SYSTEM_FUSION
#include "avcu_wrapper.h"
#endif
#else
#include "diag_log.h"
#endif

#include <ipc_common.h>

/* AVCU */
#include "avcu_common.h"
#include "avcu_ipc_common.h"

uint32_t gAvcuIpcSegmentId;

/* init DIAG segments for AVCU IPC*/
SYSTEM_STATUS initIpcDiagSegments(void)
{
    SYSTEM_STATUS status = AVCU_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("initIpcDiagSegments");

    status = DIAG_LOG_RegisterTraceSegment(
                 "AVCU_IPC", strlen("AVCU_IPC"),
                 NULL /* Irrelevant an RPC table */, &gAvcuIpcSegmentId);
    STAT_CHECK_ABORT_REPORT_ERR(status, ("failed to register AVCU Client trace segment, status=%#x", status));

    EXCEPTION_HANDLER;
    return status;
}
