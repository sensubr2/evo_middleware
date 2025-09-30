/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       : IRIS-IMPL
*  Task/Module Name   : IRIS-IMPL utils
*  File Name          : iris-impl-util-log.h
*  Author             :
*  Originated         :
*
*  Description        : Implements convenience IRIS macros over logging
*                       util to avoid specifying segment in each log line.
*
******************************************************************************/

#ifndef _IRIS_IMPL_LOG_H_
#define _IRIS_IMPL_LOG_H_

/**
* @addtogroup  IRIS_IMPL
*  @{
*/

/*****************************************************************************\
Include files
\*****************************************************************************/
#define FORCE_INCLUDE_IRIS_IMPL_LOG_PRIVATE
#include "iris-impl-util-log-private.h"
#undef FORCE_INCLUDE_IRIS_IMPL_LOG_PRIVATE

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
Definitions
\*****************************************************************************/
extern IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_IMPL_logging_id;

extern IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_MPL_TIME_logging_id;
extern IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_MPL_LIVE_logging_id;
extern IRIS_IMPL_LOG_uiSegmentId_t g_IRIS_MPL_DATA_logging_id;

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_LOG_DECLARE_FUNC(function)            IRIS_IMPL_UTIL_LOG_DECLARE_FUNC(function)
#define IRIS_LOG_FN_ENTRY(function)                IRIS_IMPL_UTIL_LOG_FN_ENTRY(IRIS_IMPL_LOG_ACTIVE_SEGID)
#define IRIS_LOG_FN_EXIT(status)                   IRIS_IMPL_UTIL_LOG_FN_EXIT(IRIS_IMPL_LOG_ACTIVE_SEGID, status)
#define IRIS_LOG_CB_ENTRY()                        IRIS_IMPL_UTIL_LOG_CB_ENTRY(IRIS_IMPL_LOG_ACTIVE_SEGID)
#define IRIS_LOG_CB_EXIT(status)                   IRIS_IMPL_UTIL_LOG_CB_EXIT(IRIS_IMPL_LOG_ACTIVE_SEGID, status)
#define IRIS_LOG_PARAMS(message)                   IRIS_IMPL_UTIL_LOG_PARAMS(IRIS_IMPL_LOG_ACTIVE_SEGID, message)
#define IRIS_LOG_RETURN(message)                   IRIS_IMPL_UTIL_LOG_RETURN(IRIS_IMPL_LOG_ACTIVE_SEGID, message)
#define IRIS_LOG_EVENT(message)                    IRIS_IMPL_UTIL_LOG_EVENT(IRIS_IMPL_LOG_ACTIVE_SEGID, message)
#define IRIS_LOG_INFO(message)                     IRIS_IMPL_UTIL_LOG_INFO(IRIS_IMPL_LOG_ACTIVE_SEGID, message)
#define IRIS_LOG_WARN(message)                     IRIS_IMPL_UTIL_LOG_WARN(IRIS_IMPL_LOG_ACTIVE_SEGID, message)
#define IRIS_LOG_MIL(message)                      IRIS_IMPL_UTIL_LOG_MIL(IRIS_IMPL_LOG_ACTIVE_SEGID, message)
#define IRIS_LOG_ERROR(message)                    IRIS_IMPL_UTIL_LOG_ERROR(IRIS_IMPL_LOG_ACTIVE_SEGID, message)
#define IRIS_LOG_FATAL(message)                    IRIS_IMPL_UTIL_LOG_FATAL(IRIS_IMPL_LOG_ACTIVE_SEGID, message)
#define IRIS_LOG_ASSERT_EQUAL(actual, expected)    IRIS_IMPL_UTIL_LOG_ASSERT_EQUAL(IRIS_IMPL_LOG_ACTIVE_SEGID, actual, expected)

#ifdef ENABLE_IRIS_IMPL_UTIL_VERBOSE_LOGGING
#define IRIS_LOG_VERBOSE(message)                  IRIS_LOG_INFO(message)
#else
#define IRIS_LOG_VERBOSE(message)
#endif

/*****************************************************************************\
Functions prototypes
\*****************************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* _IRIS_IMPL_LOG_H_ */


