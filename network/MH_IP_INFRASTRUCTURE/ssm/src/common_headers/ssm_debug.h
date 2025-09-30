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

#ifndef SSM_DEBUG_H
#define SSM_DEBUG_H

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include "diag_log.h"
#include "systemutil_xml.h"

/** @brief Client diagnostics segment id */
extern DIAG_LOG_uiSegmentId_t g_DiagClientSegId;

/** @brief Server diagnostics segment id */
extern DIAG_LOG_uiSegmentId_t g_DiagServerSegId;

/** @brief Common diagnostics segment id */
extern DIAG_LOG_uiSegmentId_t g_DiagCommonSegId;

/** @brief Test diagnostics segment id */
extern DIAG_LOG_uiSegmentId_t g_DiagTestSegId;

#ifdef DIAG_RELEASE

#define SSM_TEST_DBG_INFO(x)        do {/* no debug */} while (0)
#define SSM_TEST_DBG_WARN(x)        do {/* no debug */} while (0)
#define SSM_TEST_DBG_ERROR(x)       do {/* no debug */} while (0)
#define SSM_TEST_DBG_FATAL(x)       do {/* no debug */} while (0)
#define SSM_TEST_DBG_FN_ENTRY(x)    do {/* no debug */} while (0)
#define SSM_TEST_DBG_FN_EXIT(x)     do {/* no debug */} while (0)

#define SSM_COMMON_DBG_INFO(x)      do {/* no debug */} while (0)
#define SSM_COMMON_DBG_WARN(x)      do {/* no debug */} while (0)
#define SSM_COMMON_DBG_ERROR(x)     do {/* no debug */} while (0)
#define SSM_COMMON_DBG_FATAL(x)     do {/* no debug */} while (0)
#define SSM_COMMON_DBG_FN_ENTRY(x)  do {/* no debug */} while (0)
#define SSM_COMMON_DBG_FN_EXIT(x)   do {/* no debug */} while (0)

#define SSM_CLIENT_DBG_INFO(x)      do {/* no debug */} while (0)
#define SSM_CLIENT_DBG_WARN(x)      do {/* no debug */} while (0)
#define SSM_CLIENT_DBG_ERROR(x)     do {/* no debug */} while (0)
#define SSM_CLIENT_DBG_FATAL(x)     do {/* no debug */} while (0)
#define SSM_CLIENT_DBG_FN_ENTRY(x)  do {/* no debug */} while (0)
#define SSM_CLIENT_DBG_PARAMS(x)    do {/* no debug */} while (0)
#define SSM_CLIENT_DBG_RETURN(x)    do {/* no debug */} while (0)
#define SSM_CLIENT_DBG_FN_EXIT(x)   do {/* no debug */} while (0)

#define SSM_SERVER_DBG_INFO(x)      do {/* no debug */} while (0)
#define SSM_SERVER_DBG_WARN(x)      do {/* no debug */} while (0)
#define SSM_SERVER_DBG_ERROR(x)     do {/* no debug */} while (0)
#define SSM_SERVER_DBG_FATAL(x)     do {/* no debug */} while (0)
#define SSM_SERVER_DBG_FN_ENTRY(x)  do {/* no debug */} while (0)
#define SSM_SERVER_DBG_RETURN(x)    do {/* no debug */} while (0)
#define SSM_SERVER_DBG_FN_EXIT(x)   do {/* no debug */} while (0)

#else

#define SSM_TEST_DBG_INFO(x)        do {DIAG_LOG_INFO(g_DiagTestSegId,x);} while (0)
#define SSM_TEST_DBG_WARN(x)        do {DIAG_LOG_WARN(g_DiagTestSegId,x);} while (0)
#define SSM_TEST_DBG_ERROR(x)       do {DIAG_LOG_ERROR(g_DiagTestSegId,x);} while (0)
#define SSM_TEST_DBG_FATAL(x)       do {DIAG_LOG_FATAL(g_DiagTestSegId,x);} while (0)
#define SSM_TEST_DBG_FN_ENTRY(x)    DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_DiagTestSegId)
#define SSM_TEST_DBG_FN_EXIT(x)     do {DIAG_LOG_FN_EXIT(g_DiagTestSegId,x);} while (0)

#define SSM_COMMON_DBG_INFO(x)      do {DIAG_LOG_INFO(g_DiagCommonSegId,x);} while (0)
#define SSM_COMMON_DBG_WARN(x)      do {DIAG_LOG_WARN(g_DiagCommonSegId,x);} while (0)
#define SSM_COMMON_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_DiagCommonSegId,x);} while (0)
#define SSM_COMMON_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_DiagCommonSegId,x);} while (0)
#define SSM_COMMON_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_DiagCommonSegId)
#define SSM_COMMON_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_DiagCommonSegId,x);} while (0)

#define SSM_CLIENT_DBG_INFO(x)      do {DIAG_LOG_INFO(g_DiagClientSegId,x);} while (0)
#define SSM_CLIENT_DBG_WARN(x)      do {DIAG_LOG_WARN(g_DiagClientSegId,x);} while (0)
#define SSM_CLIENT_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_DiagClientSegId,x);} while (0)
#define SSM_CLIENT_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_DiagClientSegId,x);} while (0)
#define SSM_CLIENT_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_DiagClientSegId)
#define SSM_CLIENT_DBG_PARAMS(x)    do {DIAG_LOG_PARAMS(g_DiagClientSegId,x);} while (0)
#define SSM_CLIENT_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_DiagClientSegId,x);} while (0)
#define SSM_CLIENT_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_DiagClientSegId,x);} while (0)

#define SSM_SERVER_DBG_INFO(x)      do {DIAG_LOG_INFO(g_DiagServerSegId,x);} while (0)
#define SSM_SERVER_DBG_WARN(x)      do {DIAG_LOG_WARN(g_DiagServerSegId,x);} while (0)
#define SSM_SERVER_DBG_ERROR(x)     do {DIAG_LOG_ERROR(g_DiagServerSegId,x);} while (0)
#define SSM_SERVER_DBG_FATAL(x)     do {DIAG_LOG_FATAL(g_DiagServerSegId,x);} while (0)
#define SSM_SERVER_DBG_FN_ENTRY(x)  DIAG_DECLARE_FUNCTION(x); DIAG_LOG_FN_ENTRY(g_DiagServerSegId)
#define SSM_SERVER_DBG_RETURN(x)    do {DIAG_LOG_RETURN(g_DiagServerSegId,x);} while (0)
#define SSM_SERVER_DBG_FN_EXIT(x)   do {DIAG_LOG_FN_EXIT(g_DiagServerSegId,x);} while (0)

#endif

typedef struct SSM_ptrint_tag
{
    union
    {
        uint32_t val;
        void*    ptr;
    }cvt;
} SSM_ptrint;
extern void*    SSM_INT_TO_PTR( uint32_t val);
extern uint32_t SSM_PTR_TO_INT( void* ptr);
extern int      SSM_GETERRNO( void );
extern void     SSM_CLEARERRNO( void );

#ifdef SSM_COMPONENT_TEST_PRINT
extern void SSM_COMPONENT_TEST_PRINT_DOCUMENT( char * format,
                                               SYSTEMUTIL_XML_Document_t doc);
#else
    #define SSM_COMPONENT_TEST_PRINT_DOCUMENT(x,y)
#endif

/*****************************************/

/** @brief Function to set client diagnostic segment id
    @param[in] segmentId
  */
void SSM_DEBUG_SetClientDiagSegId(DIAG_LOG_uiSegmentId_t segmentId);

/** @brief Function to check if client diagnostic segment id is valid
    @return true or false
  */
bool SSM_DEBUG_IsClientDiagSegIdValid(void);

/** @brief Function to set server diagnostic segment id
    @param[in] segmentId
  */
void SSM_DEBUG_SetServerDiagSegId(DIAG_LOG_uiSegmentId_t segmentId);

/** @brief Function to check if server diagnostic segment id is valid
    @return true or false
  */
bool SSM_DEBUG_IsServerDiagSegIdValid(void);

/** @brief Function to set common diagnostic segment id
    @param[in] segmentId
  */
void SSM_DEBUG_SetCommonDiagSegId(DIAG_LOG_uiSegmentId_t segmentId);

/** @brief Function to check if common diagnostic segment id is valid
    @return true or false
  */
bool SSM_DEBUG_IsCommonDiagSegIdValid(void);

/** @brief Function to set upnp diagnostic segment id
    @param[in] segmentId
  */
/** @brief Function to set test diagnostic segment id
    @param[in] segmentId
  */
void SSM_DEBUG_SetTestDiagSegId(DIAG_LOG_uiSegmentId_t segmentId);

/** @brief Function to check if test diagnostic segment id is valid
    @return true or false
  */
bool SSM_DEBUG_IsTestDiagSegIdValid(void);

/** @brief Retrives client diagnostics segment id
  * @return Diagnostics segment id
  */
DIAG_LOG_uiSegmentId_t SSM_DEBUG_GetClientDiagSegmentId(void);

/** @brief Retrives server diagnostics segment id
  * @return Diagnostics segment id
  */
DIAG_LOG_uiSegmentId_t SSM_DEBUG_GetServerDiagSegmentId(void);

/** @brief Retrives common diagnostics segment id
  * @return Diagnostics segment id
  */
DIAG_LOG_uiSegmentId_t SSM_DEBUG_GetCommonDiagSegmentId(void);

/** @brief Retrives test diagnostics segment id
  * @return Diagnostics segment id
  */
DIAG_LOG_uiSegmentId_t SSM_DEBUG_GetTestDiagSegmentId(void);

#endif /* SSM_DEBUG_H */
