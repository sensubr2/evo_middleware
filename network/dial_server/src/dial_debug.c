#include "diag_log.h"
#include "dial_debug.h"

/** @brief DIAL diagnostics segment id */
DIAG_LOG_uiSegmentId_t g_DialDiagSegId = 0U;

/** @brief DIAL diagnostics segment id */
DIAG_LOG_uiSegmentId_t g_DialDiagExtraSegId = 0U;

void DIAL_SetDialDiagSegId(DIAG_LOG_uiSegmentId_t segmentId)
{
    g_DialDiagSegId = segmentId;
}

void DIAL_SetDialDiagExtraSegId(DIAG_LOG_uiSegmentId_t segmentId)
{
    g_DialDiagExtraSegId = segmentId;
}
