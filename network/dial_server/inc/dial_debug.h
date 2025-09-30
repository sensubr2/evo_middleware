#ifndef DIAL_DEBUG_H
#define DIAL_DEBUG_H

#include "diag_log.h"

/** @brief DIAL diagnostics segment id */
extern DIAG_LOG_uiSegmentId_t g_DialDiagSegId;

/** @brief DIAL test diagnostics segment id */
extern DIAG_LOG_uiSegmentId_t g_DialDiagExtraSegId;

#ifdef DIAG_RELEASE

#define DIAL_DBG_PARAM(x) do {/* no debug */} while (0)
#define DIAL_DBG_INFO(x) do {/* no debug */} while (0)
#define DIAL_DBG_WARN(x) do {/* no debug */} while (0)
#define DIAL_DBG_ERROR(x) do {/* no debug */} while (0)
#define DIAL_DBG_FATAL(x) do {/* no debug */} while (0)
#define DIAL_DBG_FN_ENTRY(x) do {/* no debug */} while (0)
#define DIAL_DBG_RETURN(x) do {/* no debug */} while (0)
#define DIAL_DBG_FN_EXIT(x) do {/* no debug */} while (0)
#define DIAL_DBG_MIL(x) do {/* no debug */} while (0)

#define DIAL_EXTRA_DBG_PARAM(x) do {/* no debug */} while (0)
#define DIAL_EXTRA_DBG_INFO(x) do {/* no debug */} while (0)
#define DIAL_EXTRA_DBG_WARN(x) do {/* no debug */} while (0)
#define DIAL_EXTRA_DBG_ERROR(x) do {/* no debug */} while (0)
#define DIAL_EXTRA_DBG_FATAL(x) do {/* no debug */} while (0)
#define DIAL_EXTRA_DBG_FN_ENTRY(x) do {/* no debug */} while (0)
#define DIAL_EXTRA_DBG_RETURN(x) do {/* no debug */} while (0)
#define DIAL_EXTRA_DBG_FN_EXIT(x) do {/* no debug */} while (0)
#define DIAL_EXTRA_DBG_MIL(x) do {/* no debug */} while (0)

#else

#define DIAL_DBG_PARAM(x)       do {DIAG_LOG_PARAMS(g_DialDiagSegId,x);} while (0)
#define DIAL_DBG_INFO(x)        do {DIAG_LOG_INFO(g_DialDiagSegId,x);} while (0)
#define DIAL_DBG_WARN(x)        do {DIAG_LOG_WARN(g_DialDiagSegId,x);} while (0)
#define DIAL_DBG_ERROR(x)       do {DIAG_LOG_ERROR(g_DialDiagSegId,x);} while (0)
#define DIAL_DBG_FATAL(x)       do {DIAG_LOG_FATAL(g_DialDiagSegId,x);} while (0)
#define DIAL_DBG_FN_ENTRY(x)    DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_DialDiagSegId)
#define DIAL_DBG_RETURN(x)      do {DIAG_LOG_RETURN(g_DialDiagSegId,x);} while (0)
#define DIAL_DBG_FN_EXIT(x)     do {DIAG_LOG_FN_EXIT(g_DialDiagSegId,x);} while (0)
#define DIAL_DBG_MIL(x)         do {DIAG_LOG_MIL(g_DialDiagSegId,x);} while (0)

#define DIAL_EXTRA_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(g_DialDiagExtraSegId,x);} while (0)
#define DIAL_EXTRA_DBG_INFO(x)      do {DIAG_LOG_INFO(g_DialDiagExtraSegId,x);} while (0)
#define DIAL_EXTRA_DBG_WARN(x)      do {DIAG_LOG_WARN(g_DialDiagExtraSegId,x);} while (0)
#define DIAL_EXTRA_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_DialDiagExtraSegId,x);} while (0)
#define DIAL_EXTRA_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_DialDiagExtraSegId,x);} while (0)
#define DIAL_EXTRA_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_DialDiagExtraSegId)
#define DIAL_EXTRA_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_DialDiagExtraSegId,x);} while (0)
#define DIAL_EXTRA_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_DialDiagExtraSegId,x);} while (0)
#define DIAL_EXTRA_DBG_MIL(x)       do {DIAG_LOG_MIL(g_DialDiagExtraSegId,x);} while (0)

#endif

/*****************************************/


/** @brief Function to set Dial diagnostic segment id
    @param[in] segmentId
  */

void DIAL_SetDialDiagSegId(DIAG_LOG_uiSegmentId_t segmentId);

/** @brief Function to set Dial extra diagnostic segment id
    @param[in] segmentId
  */

void DIAL_SetDialDiagExtraSegId(DIAG_LOG_uiSegmentId_t segmentId);

#endif /* DIAL_DEBUG_H */

