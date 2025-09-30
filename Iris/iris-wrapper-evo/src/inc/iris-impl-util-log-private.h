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
*  Project Name       : IRIS-IMPLPER-EVO
*  Task/Module Name   : IRIS-IMPLPER Utils
*  File Name          : iris-impl-util-log-private.h
*  Author             :
*  Originated         :
*
*  Description        : Interface implemented by IRIS-IMPLPER LOG.
*                       This is only intended to be used by iris-impl-util-log.h
*                       which provides convenience IRIS macros.
*
******************************************************************************/
#ifndef _IRIS_IMPL_LOG_PRV_H_
#define _IRIS_IMPL_LOG_PRV_H_

#ifndef FORCE_INCLUDE_IRIS_IMPLPER_LOG_PRIVATE
// #error "Please include 'iris-impl-util-log.h' and use 'IRIS_LOG_* macros !!"
#endif

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include <time.h>
#include <sys/prctl.h>      /* For prctl() */
#include <sys/types.h>
#include <unistd.h>
#include <sys/syscall.h>    /* For __NR_gettid used by GETTID() */
#include <stdio.h>
#include <unistd.h>

#ifdef IRIS_LOG_ENABLE_ASSERT
#include <assert.h>
#endif

#include "iris-impl-types.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_IMPL_LOG
 *
 *
 * @{
 */

/******************************************************************************
 *  Global/Static Variable                                                     *
 ******************************************************************************/

typedef uint32_t IRIS_IMPL_LOG_uiSegmentId_t;


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
/* Provide PRINTF based IRIS IMPL logging macros which will be used for IRIS IMPLPER debug logging*/


/** @brief Level of the traces */
typedef enum _IRIS_IMPL_CMN_eTraceLevel_t
{
    IRIS_IMPL_CMN_TRACE_NONE = 0x00000000UL,     /*!< brief Bit for marking no traces at all */
    IRIS_IMPL_CMN_TRACE_FATAL = 0x00000001UL,    /*!< brief Bit for marking trace messages that are fatal */
    IRIS_IMPL_CMN_TRACE_ERROR = 0x00000002UL,    /*!< brief Bit for marking trace messages that are errors */
    IRIS_IMPL_CMN_TRACE_INFO = 0x00000004UL,     /*!< brief Bit for marking trace messages that are informational */
    IRIS_IMPL_CMN_TRACE_FN_ENTRY = 0x00000008UL, /*!< brief Bit for marking trace messages that are function entry points */
    IRIS_IMPL_CMN_TRACE_FN_EXIT = 0x00000010UL,  /*!< brief Bit for marking trace messages that are function exit points */
    IRIS_IMPL_CMN_TRACE_EVENT = 0x00000020UL,    /*!< brief Bit for marking trace referring to events */
    IRIS_IMPL_CMN_TRACE_PARAMS = 0x00000040UL,   /*!< brief Bit for marking trace referring to parameter messages */
    IRIS_IMPL_CMN_TRACE_RETURN = 0x00000080UL,   /*!< brief Bit for marking trace messages detailing return values */
    IRIS_IMPL_CMN_TRACE_WARN = 0x00000100UL,     /*!< brief Bit for marking trace messages with a warning */
    IRIS_IMPL_CMN_TRACE_ASSERT = 0x00000200UL,   /*!< brief Bit for marking trace messages with an assert */
    IRIS_IMPL_CMN_TRACE_MILESTONE = 0x00000400UL,  /*!< brief Bit for marking trace messages that are milestones */
    IRIS_IMPL_CMN_TRACE_CB_ENTRY = 0x00000800UL,  /*!< brief Bit for marking trace messages that are callback entry */
    IRIS_IMPL_CMN_TRACE_CB_EXIT = 0x00001000UL,  /*!< brief Bit for marking trace messages that are callback exit */
    IRIS_IMPL_CMN_TRACE_API_ENTRY = 0x00002000UL,  /*!< brief Bit for marking trace messages that are api entry */
    IRIS_IMPL_CMN_TRACE_API_EXIT = 0x00004000UL,  /*!< brief Bit for marking trace messages that are api exit */
} IRIS_IMPL_CMN_eTraceLevel_t;


#define EXPAND_LOG(message...)    message
/*For debug build type all the DIAG MACROS are enabled*/
#define DIAG_FUNCTION_NAME                __func__

/** \brief Macro to get file name */
#define DIAG_FILE_NAME                    __FILE__

/** \brief Macro to get line number */
#define DIAG_LINE_NUMBER                  __LINE__

#define IRIS_IMPL_UTIL_DIAG_INFO(id)               id, DIAG_FILE_NAME, \
                                              DIAG_FUNCTION_NAME, DIAG_LINE_NUMBER

#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)

#define IRIS_IMPL_UTIL_LOG_DECLARE_FUNC(function)

/** \brief  Log for warning case. */
#define IRIS_IMPL_UTIL_LOG_WARN(id,message) \
{ \
    if(iris_impl_util_LOG_ValidTrace(id, IRIS_IMPL_CMN_TRACE_WARN)) \
    { \
       iris_impl_util_DIAGDebug(IRIS_IMPL_UTIL_DIAG_INFO(id),"WARN",EXPAND_LOG message);\
    } \
}

/** \brief  Log for milesone case. */
#define IRIS_IMPL_UTIL_LOG_MIL(id,message) \
{ \
    if(iris_impl_util_LOG_ValidTrace(id, IRIS_IMPL_CMN_TRACE_MILESTONE))\
    { \
       iris_impl_util_DIAGDebug(IRIS_IMPL_UTIL_DIAG_INFO(id),"MIL",EXPAND_LOG message);\
    } \
}

/** \brief  Log for error case. */
#define IRIS_IMPL_UTIL_LOG_ERROR(id,message) \
{ \
    if(iris_impl_util_LOG_ValidTrace(id, IRIS_IMPL_CMN_TRACE_ERROR))\
    { \
       iris_impl_util_DIAGDebug(IRIS_IMPL_UTIL_DIAG_INFO(id),"ERROR",EXPAND_LOG message); \
    } \
}

/** \brief  Log for FTL case. */
#define IRIS_IMPL_UTIL_LOG_FATAL(id,message) \
{ \
    if(iris_impl_util_LOG_ValidTrace(id, IRIS_IMPL_CMN_TRACE_FATAL))\
    { \
       iris_impl_util_DIAGDebug(IRIS_IMPL_UTIL_DIAG_INFO(id),"FATAL",EXPAND_LOG message);\
    } \
}

/** \brief
  * DIAG Assert :
  * Enable it only in Debug or release_dbg mode
  * Disable it in Release Mode
  * DIAG_ENABLE_ASSERT switch gets aded from makefile in debug mode default
  */
#ifdef IRIS_LOG_ENABLE_ASSERT
#define IRIS_IMPL_UTIL_LOG_ASSERT(id, expression)     assert(expression)
#else
#define IRIS_IMPL_UTIL_LOG_ASSERT(id, expression)
#endif

#else
#define IRIS_IMPL_UTIL_LOG_DECLARE_FUNC(function)
#define IRIS_IMPL_UTIL_LOG_WARN(id,message)
#define IRIS_IMPL_UTIL_LOG_MIL(id,message)
#define IRIS_IMPL_UTIL_LOG_ERROR(id,message)
#define IRIS_IMPL_UTIL_LOG_FATAL(id,message)
#define IRIS_IMPL_UTIL_LOG_ASSERT(id, expression)
#endif /* defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG) */


/** Enable below debug only for debug mode **/
#if defined(BUILD_TYPE_DEBUG)

#define IRIS_IMPL_UTIL_LOG_FN_ENTRY(id) \
{ \
    if(iris_impl_util_LOG_ValidTrace(id, IRIS_IMPL_CMN_TRACE_FN_ENTRY))\
    { \
       iris_impl_util_DIAGDebug(IRIS_IMPL_UTIL_DIAG_INFO(id),"ENTRY","Function Entry");\
    } \
}

#define IRIS_IMPL_UTIL_LOG_FN_EXIT(id, status) \
{ \
    if(iris_impl_util_LOG_ValidTrace(id, IRIS_IMPL_CMN_TRACE_FN_EXIT))\
    { \
       iris_impl_util_DIAGDebug(IRIS_IMPL_UTIL_DIAG_INFO(id),"EXIT",EXPAND_LOG("return_status = 0x%08x", status)); \
    } \
}

#define IRIS_IMPL_UTIL_LOG_CB_ENTRY(id) \
{ \
    if(iris_impl_util_LOG_ValidTrace(id, IRIS_IMPL_CMN_TRACE_CB_ENTRY))\
    { \
       iris_impl_util_DIAGDebug(IRIS_IMPL_UTIL_DIAG_INFO(id),"CBENTRY","CallBack Entry");\
    } \
}

#define IRIS_IMPL_UTIL_LOG_CB_EXIT(id,status) \
{ \
    if(iris_impl_util_LOG_ValidTrace(id, IRIS_IMPL_CMN_TRACE_CB_EXIT))\
    { \
       iris_impl_util_DIAGDebug(IRIS_IMPL_UTIL_DIAG_INFO(id),"CBEXIT",EXPAND_LOG("return_status = 0x%08x", status)); \
    } \
}

#define IRIS_IMPL_UTIL_LOG_PARAMS(id,message) \
{ \
    if(iris_impl_util_LOG_ValidTrace(id, IRIS_IMPL_CMN_TRACE_PARAMS))\
    { \
       iris_impl_util_DIAGDebug(IRIS_IMPL_UTIL_DIAG_INFO(id),"PARAMS",EXPAND_LOG message);\
    } \
}

#define IRIS_IMPL_UTIL_LOG_RETURN(id,message) \
{ \
    if(iris_impl_util_LOG_ValidTrace(id, IRIS_IMPL_CMN_TRACE_RETURN))\
    { \
       iris_impl_util_DIAGDebug(IRIS_IMPL_UTIL_DIAG_INFO(id),"RETURN",EXPAND_LOG message);\
    } \
}

#define IRIS_IMPL_UTIL_LOG_EVENT(id,message) \
{ \
    if(iris_impl_util_LOG_ValidTrace(id, IRIS_IMPL_CMN_TRACE_EVENT))\
    { \
       iris_impl_util_DIAGDebug(IRIS_IMPL_UTIL_DIAG_INFO(id),"EVENT",EXPAND_LOG message); \
    } \
}

#define IRIS_IMPL_UTIL_LOG_INFO(id,message) \
{ \
    if(iris_impl_util_LOG_ValidTrace(id, IRIS_IMPL_CMN_TRACE_INFO))\
    { \
       iris_impl_util_DIAGDebug(IRIS_IMPL_UTIL_DIAG_INFO(id),"INFO",EXPAND_LOG message);\
    } \
}
/** For other debug modes like Release,Release Probe **/
#else
#define IRIS_IMPL_UTIL_LOG_FN_ENTRY(id)
#define IRIS_IMPL_UTIL_LOG_FN_EXIT(id,status)
#define IRIS_IMPL_UTIL_LOG_CB_ENTRY(id)
#define IRIS_IMPL_UTIL_LOG_CB_EXIT(id,status)
#define IRIS_IMPL_UTIL_LOG_PARAMS(id,message)
#define IRIS_IMPL_UTIL_LOG_RETURN(id,message)
#define IRIS_IMPL_UTIL_LOG_EVENT(id,message)
#define IRIS_IMPL_UTIL_LOG_INFO(id,message)
#endif /* defined(BUILD_TYPE_DEBUG) */

/** \brief Assert if the value is equal to zero */
#define IRIS_IMPL_UTIL_LOG_ASSERT_TRUE(id, value)                                   IRIS_IMPL_UTIL_LOG_ASSERT((id), (value) != 0)
/** \brief Assert if the value is not equal to zero */
#define IRIS_IMPL_UTIL_LOG_ASSERT_FALSE(id, value)                                  IRIS_IMPL_UTIL_LOG_ASSERT((id), (value) == 0)
/** \brief Assert if both the values are not equal */
#define IRIS_IMPL_UTIL_LOG_ASSERT_EQUAL(id, actual, expected)                       IRIS_IMPL_UTIL_LOG_ASSERT((id), (actual) == (expected))
/** \brief Assert if both the values are equal */
#define IRIS_IMPL_UTIL_LOG_ASSERT_NOT_EQUAL(id, actual, expected)                   IRIS_IMPL_UTIL_LOG_ASSERT((id), (actual) != (expected))
/** \brief Assert if both the pointers are not equal */
#define IRIS_IMPL_UTIL_LOG_ASSERT_PTR_EQUAL(id, actual, expected)                   IRIS_IMPL_UTIL_LOG_ASSERT((id), (void *) (actual) == (void *) (expected))
/** \brief Assert if both the values are equal */
#define IRIS_IMPL_UTIL_LOG_ASSERT_PTR_NOT_EQUAL(id, actual, expected)               IRIS_IMPL_UTIL_LOG_ASSERT((id), (void *) (actual) != (void *) (expected))
/** \brief Assert if pointer is not NULL */
#define IRIS_IMPL_UTIL_LOG_ASSERT_PTR_NULL(id, value)                               IRIS_IMPL_UTIL_LOG_ASSERT_PTR_EQUAL((id), (void *) (value), NULL)
/** \brief Assert if pointer is NULL */
#define IRIS_IMPL_UTIL_LOG_ASSERT_PTR_NOT_NULL(id, value)                           IRIS_IMPL_UTIL_LOG_ASSERT_PTR_NOT_EQUAL((id), (void *) (value), NULL)
/** \brief Assert if strings are not equal */
#define IRIS_IMPL_UTIL_LOG_ASSERT_STRING_EQUAL(id, actual, expected)                IRIS_IMPL_UTIL_LOG_ASSERT((id), strcmp((const char *) (actual), (const char *) (expected)) == 0)
/** \brief Assert if strings are equal */
#define IRIS_IMPL_UTIL_LOG_ASSERT_STRING_NOT_EQUAL(id, actual, expected)            IRIS_IMPL_UTIL_LOG_ASSERT((id), strcmp((const char *) (actual), (const char *) (expected)) != 0)
/** \brief Assert if number of characters in both strings are not equal */
#define IRIS_IMPL_UTIL_LOG_ASSERT_NSTRING_EQUAL(id, actual, expected, count)        IRIS_IMPL_UTIL_LOG_ASSERT((id), strncmp((const char *) (actual), (const char *) (expected), (size_t) (count)) == 0)
/** \brief Assert if number of characters in both strings are equal */
#define IRIS_IMPL_UTIL_LOG_ASSERT_NSTRING_NOT_EQUAL(id, actual, expected, count)    IRIS_IMPL_UTIL_LOG_ASSERT((id), strncmp((const char *) (actual), (const char *) (expected), (size_t) (count)) != 0)


/******************************************************************************
 * EXPORTED FUNCTION PROTOTYPES                                               *
 ******************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_LOG_Init(void);
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_LOG_Term(void);
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_LOG_UnregisterTraceSegment(IRIS_IMPL_LOG_uiSegmentId_t uiSegmentId);
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_LOG_RegisterTraceSegment(const char *pSegmentName,
                                            uint32_t uiSegmentLength,
                                            IRIS_IMPL_LOG_uiSegmentId_t * puiSegmentId);
/******************************************************************************
 * MODULE INTERNAL FUNCTION PROTOTYPES                                        *
 ******************************************************************************/
bool iris_impl_util_LOG_ValidTrace( IRIS_IMPL_LOG_uiSegmentId_t uiSegmentId,
                          IRIS_IMPL_CMN_eTraceLevel_t eLevel);
void iris_impl_util_DIAGDebug(IRIS_IMPL_LOG_uiSegmentId_t uiSegmentId,char *file_name,
                      const char *func_name, uint32_t line,
                      const char* trace_level,const char *msg, ...);


/** @} IRIS_IMPL_LOG */

#ifdef __cplusplus
}
#endif


#endif /* #ifndef _IRIS_IMPL_LOG_PRV_H_ */


