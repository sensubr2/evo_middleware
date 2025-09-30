/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:


    Change History

    Date        Author      Description
    10/03/06    A. Bolt     Initial File
    27/04/06    N. Garbett  Enabled debug permanently to work with diagnostics

*************************************************************************/

#ifndef SSM_UPNP_TEST_DEBUG_H
#define SSM_UPNP_TEST_DEBUG_H

#include "diag_log.h"

/** @brief SSM UPNP test diagnostics segment id */
extern DIAG_LOG_uiSegmentId_t g_DiagSsmUpnpTestSegId;

#ifdef DIAG_RELEASE

#define SSM_UPNP_TEST_PRINTF(x) do {/* no debug */} while (0)

#define SSM_UPNP_TEST_DBG_INFO(x) do {/* no debug */} while (0)
#define SSM_UPNP_TEST_DBG_WARN(x) do {/* no debug */} while (0)
#define SSM_UPNP_TEST_DBG_ERROR(x) do {/* no debug */} while (0)
#define SSM_UPNP_TEST_DBG_FATAL(x) do {/* no debug */} while (0)
#define SSM_UPNP_TEST_DBG_FN_ENTRY(x) do {/* no debug */} while (0)
#define SSM_UPNP_TEST_DBG_FN_EXIT(x) do {/* no debug */} while (0)

#else

int SSM_UPNP_TEST_printf(const char* format, ...);

#define SSM_UPNP_TEST_PRINTF(x) do {SSM_UPNP_TEST_printf x;} while (0)

#define SSM_UPNP_TEST_DBG_INFO(x)         do {DIAG_LOG_INFO(g_DiagSsmUpnpTestSegId,x);} while (0)
#define SSM_UPNP_TEST_DBG_WARN(x)        do {DIAG_LOG_WARN(g_DiagSsmUpnpTestSegId,x);} while (0)
#define SSM_UPNP_TEST_DBG_ERROR(x)       do {DIAG_LOG_ERROR(g_DiagSsmUpnpTestSegId,x);} while (0)
#define SSM_UPNP_TEST_DBG_FATAL(x)       do {DIAG_LOG_FATAL(g_DiagSsmUpnpTestSegId,x);} while (0)
#define SSM_UPNP_TEST_DBG_FN_ENTRY(x)    DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_DiagSsmUpnpTestSegId)
#define SSM_UPNP_TEST_DBG_FN_EXIT(x)     do {DIAG_LOG_FN_EXIT(g_DiagSsmUpnpTestSegId,x);} while (0)

#endif


/** @brief Function to set upnp diagnostic segment id
    @param[in] segmentId
  */

void SSM_UPNP_TEST_SetTestDiagSegId(DIAG_LOG_uiSegmentId_t segmentId);

#endif /*SSM_UPNP_TEST_DEBUG_H*/
