/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file rmd_log.h
 *  \brief Logging for Rich MetaData.
 *
 *  Interfaces for DIAG logging for RMD component
 *  \author Nagarjuna Emani
 *
 */
#ifndef _RMD_LOG_H_
#define _RMD_LOG_H_


/**
 * extern variables
 */
extern DIAG_LOG_uiSegmentId_t g_rmd_logging_id;


#ifndef RMD_DEBUG_LEVEL
#define RMD_DEBUG_LEVEL     (0)
#endif


/** Trouble in getting logs with CMCF DIAG? Enable following macro
 * ENABLE_RMD_LOGS_WITHOUT_DIAG along with RMD_DEBUG_LEVEL
 * for the desired log level.
 */
#ifdef ENABLE_RMD_LOGS_WITHOUT_DIAG
#undef DIAG_LOG_FN_ENTRY
#undef DIAG_LOG_FN_EXIT
#undef DIAG_LOG_INFO
#undef DIAG_LOG_MIL
#undef DIAG_LOG_WARN
#undef DIAG_LOG_ERROR
#undef DIAG_LOG_FATAL
#undef DIAG_LOG_PARAMS
#define DIAG_LOG_FN_ENTRY(DIAG_ID)  printf("[ENTRY]F:%s L:%ld\n", __FUNCTION__, __LINE__)
#define DIAG_LOG_FN_EXIT(DIAG_ID, STATUS)   printf("[EXIT]F:%s L:%ld exited with status = 0x%X\n", __FUNCTION__, __LINE__, STATUS)
#define DIAG_LOG_INFO(DIAG_ID, MSG) printf("[INFO]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_MIL(DIAG_ID, MSG) printf("[MIL]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_WARN(DIAG_ID, MSG) printf("[WARN]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_ERROR(DIAG_ID, MSG) printf("[ERROR]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_FATAL(DIAG_ID, MSG) printf("[FATAL]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#define DIAG_LOG_PARAMS(DIAG_ID, MSG) printf("[PARAMS]F:%s L:%ld- ", __FUNCTION__, __LINE__); printf MSG; printf("\n")
#endif


#if (RMD_DEBUG_LEVEL > 0) || defined(RMD_FUNCTION_PROFILING)
#ifdef RMD_FUNCTION_PROFILING

#define RMD_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function); \
                uint32_t RMD_FP_Entry_Time = DP_API_GetMilliSeconds(); \
                uint32_t RMD_FP_Exit_Time = 0;

#else /* !RMD_FUNCTION_PROFILING */

#define RMD_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function)

#endif /* RMD_FUNCTION_PROFILING */
#else
#define RMD_DECLARE_FUNCTION(function)
#endif


#if RMD_DEBUG_LEVEL >= 11
#define RMD_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(g_rmd_logging_id, message)
#else
#define RMD_LOG_PARAMS(message)
#endif


#if RMD_DEBUG_LEVEL >= 10
#define RMD_LOG(message) \
           DIAG_LOG_RETURN(g_rmd_logging_id, message)
#else
#define RMD_LOG(message)
#endif


#if RMD_DEBUG_LEVEL >= 9
#define RMD_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(g_rmd_logging_id)
#else
#define RMD_LOG_FN_ENTRY()
#endif


#if (RMD_DEBUG_LEVEL >= 8) || defined(RMD_FUNCTION_PROFILING)
#ifdef RMD_FUNCTION_PROFILING

#define RMD_LOG_FN_EXIT(status) \
                RMD_FP_Exit_Time = DP_API_GetMilliSeconds(); \
                RMD_LOG_FATAL(("FUNCTION_PROFILE Total execution time: %d milliseconds [Entry: %u Exit: %u]", \
                    RMD_FP_Exit_Time - RMD_FP_Entry_Time, RMD_FP_Entry_Time, RMD_FP_Exit_Time)); \
                DIAG_LOG_FN_EXIT(g_rmd_logging_id, status)

#else

#define RMD_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(g_rmd_logging_id, status)

#endif
#else
#define RMD_LOG_FN_EXIT(status)
#endif


#if RMD_DEBUG_LEVEL >= 7
#define RMD_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(g_rmd_logging_id, message)
#else
#define RMD_LOG_EVENT(message)
#endif


#if RMD_DEBUG_LEVEL >= 6
#define RMD_LOG_INFO3(message) \
            DIAG_LOG_INFO(g_rmd_logging_id, message)
#else
#define RMD_LOG_INFO3(message)
#endif


#if RMD_DEBUG_LEVEL >= 5
#define RMD_LOG_INFO2(message) \
            DIAG_LOG_INFO(g_rmd_logging_id, message)
#else
#define RMD_LOG_INFO2(message)
#endif


#if RMD_DEBUG_LEVEL >= 4
#define RMD_LOG_INFO1(message) \
            DIAG_LOG_INFO(g_rmd_logging_id, message)
#else
#define RMD_LOG_INFO1(message)
#endif


#if RMD_DEBUG_LEVEL >= 3
#define RMD_LOG_WARN(message) \
            DIAG_LOG_WARN(g_rmd_logging_id, message)
#define RMD_LOG_MIL(message) \
           DIAG_LOG_MIL(g_rmd_logging_id, message)
#else
#define RMD_LOG_WARN(message)
#endif


#if RMD_DEBUG_LEVEL >= 2
#define RMD_LOG_ERROR(message) \
           DIAG_LOG_ERROR(g_rmd_logging_id, message)
#define RMD_LOG_MIL(message) \
           DIAG_LOG_MIL(g_rmd_logging_id, message)
#else
#define RMD_LOG_ERROR(message)
#define RMD_LOG_MIL(message)
#endif


#if RMD_DEBUG_LEVEL >= 1
#define RMD_LOG_FATAL(message) \
           DIAG_LOG_FATAL(g_rmd_logging_id, message)
#else
#define RMD_LOG_FATAL(message)
#endif

#endif /* _RMD_LOG_H_ */

