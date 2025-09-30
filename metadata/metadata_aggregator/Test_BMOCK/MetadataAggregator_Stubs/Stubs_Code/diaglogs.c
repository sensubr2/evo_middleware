/*
author :- srinivasa raghavan.
stub for diaglogs. when required just add as printf here.
*/
#include "diag_log.h"

SYSTEM_STATUS DIAG_LOG_RegisterTraceSegment (
                        const char * pSegmentName,
                        uint32_t uiSegmentLength,
                        DIAG_CMN_tRPCTable_t * ptRPCTable,
                        DIAG_LOG_uiSegmentId_t * SegmentId )
{
    return DIAG_LOG_STATUS_SUCCESS;
}

SYSTEM_STATUS DIAG_LOG_Init(void)
{
    return (DIAG_LOG_STATUS_SUCCESS);
}

SYSTEM_STATUS DIAG_LOG_Term(void)
{
    return (DIAG_LOG_STATUS_SUCCESS);
}

SYSTEM_STATUS DIAG_LOG_UnregisterTraceSegment(DIAG_LOG_uiSegmentId_t uiSegmentId)
{
    return (DIAG_LOG_STATUS_SUCCESS);
}