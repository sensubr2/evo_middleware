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

#ifndef SSM_UPNP_DEBUG_PRIVATE_H
#define SSM_UPNP_DEBUG_PRIVATE_H

#include "diag_log.h"
#include "ssm_upnp_device.h"

/** @brief SSM UPNP diagnostics segment id */
extern DIAG_LOG_uiSegmentId_t g_DiagSsmUpnpSegId;

/** @brief SSM UPNP test diagnostics segment id */
extern DIAG_LOG_uiSegmentId_t g_DiagSsmUpnpExtraSegId;

#ifdef DIAG_RELEASE

#define SSM_UPNP_DBG_PARAM(x) do {/* no debug */} while (0)
#define SSM_UPNP_DBG_INFO(x) do {/* no debug */} while (0)
#define SSM_UPNP_DBG_WARN(x) do {/* no debug */} while (0)
#define SSM_UPNP_DBG_ERROR(x) do {/* no debug */} while (0)
#define SSM_UPNP_DBG_FATAL(x) do {/* no debug */} while (0)
#define SSM_UPNP_DBG_FN_ENTRY(x) do {/* no debug */} while (0)
#define SSM_UPNP_DBG_RETURN(x) do {/* no debug */} while (0)
#define SSM_UPNP_DBG_FN_EXIT(x) do {/* no debug */} while (0)
#define SSM_UPNP_DBG_MIL(x) do {/* no debug */} while (0)

#define SSM_UPNP_EXTRA_DBG_PARAM(x) do {/* no debug */} while (0)
#define SSM_UPNP_EXTRA_DBG_INFO(x) do {/* no debug */} while (0)
#define SSM_UPNP_EXTRA_DBG_WARN(x) do {/* no debug */} while (0)
#define SSM_UPNP_EXTRA_DBG_ERROR(x) do {/* no debug */} while (0)
#define SSM_UPNP_EXTRA_DBG_FATAL(x) do {/* no debug */} while (0)
#define SSM_UPNP_EXTRA_DBG_FN_ENTRY(x) do {/* no debug */} while (0)
#define SSM_UPNP_EXTRA_DBG_RETURN(x) do {/* no debug */} while (0)
#define SSM_UPNP_EXTRA_DBG_FN_EXIT(x) do {/* no debug */} while (0)
#define SSM_UPNP_EXTRA_DBG_MIL(x) do {/* no debug */} while (0)

#else

#define SSM_UPNP_DBG_PARAM(x)       do {DIAG_LOG_PARAMS(g_DiagSsmUpnpSegId,x);} while (0)
#define SSM_UPNP_DBG_INFO(x)        do {DIAG_LOG_INFO(g_DiagSsmUpnpSegId,x);} while (0)
#define SSM_UPNP_DBG_WARN(x)        do {DIAG_LOG_WARN(g_DiagSsmUpnpSegId,x);} while (0)
#define SSM_UPNP_DBG_ERROR(x)       do {DIAG_LOG_ERROR(g_DiagSsmUpnpSegId,x);} while (0)
#define SSM_UPNP_DBG_FATAL(x)       do {DIAG_LOG_FATAL(g_DiagSsmUpnpSegId,x);} while (0)
#define SSM_UPNP_DBG_FN_ENTRY(x)    DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_DiagSsmUpnpSegId)
#define SSM_UPNP_DBG_RETURN(x)      do {DIAG_LOG_RETURN(g_DiagSsmUpnpSegId,x);} while (0)
#define SSM_UPNP_DBG_FN_EXIT(x)     do {DIAG_LOG_FN_EXIT(g_DiagSsmUpnpSegId,x);} while (0)
#define SSM_UPNP_DBG_MIL(x)         do {DIAG_LOG_MIL(g_DiagSsmUpnpSegId,x);} while (0)

#define SSM_UPNP_EXTRA_DBG_PARAM(x)     do {DIAG_LOG_PARAMS(g_DiagSsmUpnpExtraSegId,x);} while (0)
#define SSM_UPNP_EXTRA_DBG_INFO(x)      do {DIAG_LOG_INFO(g_DiagSsmUpnpExtraSegId,x);} while (0)
#define SSM_UPNP_EXTRA_DBG_WARN(x)      do {DIAG_LOG_WARN(g_DiagSsmUpnpExtraSegId,x);} while (0)
#define SSM_UPNP_EXTRA_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_DiagSsmUpnpExtraSegId,x);} while (0)
#define SSM_UPNP_EXTRA_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_DiagSsmUpnpExtraSegId,x);} while (0)
#define SSM_UPNP_EXTRA_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_DiagSsmUpnpExtraSegId)
#define SSM_UPNP_EXTRA_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_DiagSsmUpnpExtraSegId,x);} while (0)
#define SSM_UPNP_EXTRA_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_DiagSsmUpnpExtraSegId,x);} while (0)
#define SSM_UPNP_EXTRA_DBG_MIL(x)       do {DIAG_LOG_MIL(g_DiagSsmUpnpExtraSegId,x);} while (0)

#endif

typedef struct SSM_ptrint_tag
{
    union
    {
        uint32_t val;
        void*    ptr;
    }cvt;
} SSM_ptrint;
extern void*    SSM_UPNP_INT_TO_PTR( uint32_t val);
extern uint32_t SSM_UPNP_PTR_TO_INT( void* ptr);
extern int      SSM_UPNP_GETERRNO( void );
extern void     SSM_UPNP_CLEARERRNO( void );

#ifdef SSM_COMPONENT_TEST_PRINT
extern void SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT( const char * format,
                                               SYSTEMUTIL_XML_Document_t doc);
#else
    #define SSM_UPNP_COMPONENT_TEST_PRINT_DOCUMENT(x,y)
#endif

/*****************************************/


/** @brief Function to set upnp diagnostic segment id
    @param[in] segmentId
  */

void SSM_UPNP_SetUpnpDiagSegId(DIAG_LOG_uiSegmentId_t segmentId);

/** @brief Function to set upnp extra diagnostic segment id
    @param[in] segmentId
  */

void SSM_UPNP_SetUpnpDiagExtraSegId(DIAG_LOG_uiSegmentId_t segmentId);

#endif /* SSM_UPNP_DEBUG_PRIVATE_H */

