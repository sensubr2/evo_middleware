#ifndef NWC_LOG_H_
#define NWC_LOG_H_
/**
 ******************************************************************
 *
 * Copyright (c) CISCO Video Technology 2016-2017
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * CISCO Video Technology and may not be used except in accordance
 * with the termsof the licence that you have entered into with CISCO
 * Video Technology. Use of this material without an express licence
 * from CISCO Video Technology shall be an infringement of copyright
 * and any other intellectual property rights that may be incorporated
 * with this material.
 *
 ******************************************************************
 */

#include <diag_log.h>
#include <diag_common.h>
#include <diag_config.h>

/* The NWC DIAG logging ID */
extern DIAG_LOG_uiSegmentId_t NWC_DiagID;

/* The NWC logging levels */
#define NWC_LOG_NONE ( 0x0000U)
#define NWC_LOG_ERR  					 ( (uint32_t)DIAG_CMN_TRACE_FATAL      | \
                                 (uint32_t)DIAG_CMN_TRACE_ERROR      | \
                                 (uint32_t)DIAG_CMN_TRACE_WARN     )
#define NWC_LOG_ALL  					 ( (uint32_t)DIAG_CMN_TRACE_FATAL      | \
                                 (uint32_t)DIAG_CMN_TRACE_ERROR      | \
                                 (uint32_t)DIAG_CMN_TRACE_INFO       | \
                                 (uint32_t)DIAG_CMN_TRACE_WARN       | \
                                 (uint32_t)DIAG_CMN_TRACE_FN_ENTRY   | \
                                 (uint32_t)DIAG_CMN_TRACE_FN_EXIT    | \
                                 (uint32_t)DIAG_CMN_TRACE_EVENT      | \
                                 (uint32_t)DIAG_CMN_TRACE_PARAMS     | \
                                 (uint32_t)DIAG_CMN_TRACE_RETURN   )

/* The NWC logging macros */

#ifdef NWC_PRINTF
    #define NWC_LOG_DECLARE_FUNCTION(STR)  DIAG_DECLARE_FUNCTION(STR)
    #define NWC_LOG_FN_ENTRY(STR)          DIAG_DECLARE_FUNCTION(STR); \
                                           printf("|-> %s\n", pFunctionName); fflush(NULL)
    #define NWC_LOG_FN_EXIT(STAT)          printf("<-| %s\n", pFunctionName); fflush(NULL)
    #define NWC_LOG_FATAL(STR)             printf("FATAL ");printf STR; printf("\n"); fflush(NULL)
    #define NWC_LOG_ERROR(STR)             printf("ERROR ");printf STR; printf("\n"); fflush(NULL)
    #define NWC_LOG_EVENT(STR)             printf("EVENT ");printf STR; printf("\n"); fflush(NULL)
    #define NWC_LOG_INFO(STR)              printf("INFO ");printf STR; printf("\n"); fflush(NULL)
    #define NWC_LOG_WARN(STR)              printf("WARN ");printf STR; printf("\n"); fflush(NULL)
    #define NWC_LOG_PARAMS(STR)            printf STR; printf("\n"); fflush(NULL)
    #define NWC_LOG_MILESTONE(STR)         printf("MIL ");printf STR; printf("\n"); fflush(NULL)
    #define NWC_LOG_RETURN(STR)            printf STR; printf("\n"); fflush(NULL)

#else
    #define NWC_LOG_DECLARE_FUNCTION(STR)  DIAG_DECLARE_FUNCTION(STR)
    #define NWC_LOG_FN_ENTRY(STR)          DIAG_DECLARE_FUNCTION(STR); \
                                        DIAG_LOG_FN_ENTRY(NWC_DiagID)
    #define NWC_LOG_FN_EXIT(STAT)          DIAG_LOG_FN_EXIT(NWC_DiagID, STAT)
    #define NWC_LOG_INFO(STR)              DIAG_LOG_INFO(NWC_DiagID ,STR)
    #define NWC_LOG_FATAL(STR)             DIAG_LOG_FATAL(NWC_DiagID ,STR)
    #define NWC_LOG_ERROR(STR)             DIAG_LOG_ERROR(NWC_DiagID ,STR)
    #define NWC_LOG_EVENT(STR)             DIAG_LOG_EVENT(NWC_DiagID ,STR)
    #define NWC_LOG_WARN(STR)              DIAG_LOG_WARN(NWC_DiagID ,STR)
    #define NWC_LOG_PARAMS(STR)            DIAG_LOG_PARAMS(NWC_DiagID ,STR)
    #define NWC_LOG_MILESTONE(STR)         DIAG_LOG_MIL(NWC_DiagID ,STR)
    #define NWC_LOG_RETURN(STR)            DIAG_LOG_RETURN(NWC_DiagID ,STR)
#endif

#ifdef NWC_DEBUG_MEMORY
    #define NWC_LOG_MEMORY_INFO(STR)              DIAG_LOG_INFO(NWC_DiagID ,STR)
    #define NWC_LOG_MEMORY_FATAL(STR)             DIAG_LOG_FATAL(NWC_DiagID ,STR)
#else
    #define NWC_LOG_MEMORY_INFO(STR)
    #define NWC_LOG_MEMORY_FATAL(STR)
#endif
/* Size of the buffer for error message */
#define NWC_STRERROR_R_BUFFER_SIZE (64U)
#endif /*  */


