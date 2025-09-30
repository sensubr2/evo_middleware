#ifndef NCM_LOG_H_
#define NCM_LOG_H_
/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

#include <diag_log.h>
#include <diag_common.h>
#include <diag_config.h>

/* The NCM DIAG logging ID */
extern DIAG_LOG_uiSegmentId_t NCM_DiagID;

/* The NCM logging levels */
#define NCM_LOG_NONE ( 0x0000U)
#define NCM_LOG_ERR  					 ( (uint32_t)DIAG_CMN_TRACE_FATAL      | \
                                 (uint32_t)DIAG_CMN_TRACE_ERROR      | \
                                 (uint32_t)DIAG_CMN_TRACE_WARN     )
#define NCM_LOG_ALL  					 ( (uint32_t)DIAG_CMN_TRACE_FATAL      | \
                                 (uint32_t)DIAG_CMN_TRACE_ERROR      | \
                                 (uint32_t)DIAG_CMN_TRACE_INFO       | \
                                 (uint32_t)DIAG_CMN_TRACE_WARN       | \
                                 (uint32_t)DIAG_CMN_TRACE_FN_ENTRY   | \
                                 (uint32_t)DIAG_CMN_TRACE_FN_EXIT    | \
                                 (uint32_t)DIAG_CMN_TRACE_EVENT      | \
                                 (uint32_t)DIAG_CMN_TRACE_PARAMS     | \
                                 (uint32_t)DIAG_CMN_TRACE_RETURN   )

/* The NCM logging macros */

#ifdef NCM_PRINTF
    #define NCM_LOG_DECLARE_FUNCTION(STR)  DIAG_DECLARE_FUNCTION(STR)
    #define NCM_LOG_FN_ENTRY(STR)          DIAG_DECLARE_FUNCTION(STR); \
                                           printf("|-> %s\n", pFunctionName); fflush(NULL)
    #define NCM_LOG_FN_EXIT(STAT)          printf("<-| %s\n", pFunctionName); fflush(NULL)
    #define NCM_LOG_FATAL(STR)             printf("FATAL ");printf STR; printf("\n"); fflush(NULL)
    #define NCM_LOG_ERROR(STR)             printf("ERROR ");printf STR; printf("\n"); fflush(NULL)
    #define NCM_LOG_EVENT(STR)             printf("EVENT ");printf STR; printf("\n"); fflush(NULL)
    #define NCM_LOG_INFO(STR)              printf("INFO ");printf STR; printf("\n"); fflush(NULL)
    #define NCM_LOG_WARN(STR)              printf("WARN ");printf STR; printf("\n"); fflush(NULL)
    #define NCM_LOG_PARAMS(STR)            printf STR; printf("\n"); fflush(NULL)
    #define NCM_LOG_MILESTONE(STR)         printf("MIL ");printf STR; printf("\n"); fflush(NULL)
    #define NCM_LOG_RETURN(STR)            printf STR; printf("\n"); fflush(NULL)

#else
    #define NCM_LOG_DECLARE_FUNCTION(STR)  DIAG_DECLARE_FUNCTION(STR)
    #define NCM_LOG_FN_ENTRY(STR)          DIAG_DECLARE_FUNCTION(STR); \
                                        DIAG_LOG_FN_ENTRY(NCM_DiagID)
    #define NCM_LOG_FN_EXIT(STAT)          DIAG_LOG_FN_EXIT(NCM_DiagID, STAT)
    #define NCM_LOG_INFO(STR)              DIAG_LOG_INFO(NCM_DiagID ,STR)
    #define NCM_LOG_FATAL(STR)             DIAG_LOG_FATAL(NCM_DiagID ,STR)
    #define NCM_LOG_ERROR(STR)             DIAG_LOG_ERROR(NCM_DiagID ,STR)
    #define NCM_LOG_EVENT(STR)             DIAG_LOG_EVENT(NCM_DiagID ,STR)
    #define NCM_LOG_WARN(STR)              DIAG_LOG_WARN(NCM_DiagID ,STR)
    #define NCM_LOG_PARAMS(STR)            DIAG_LOG_PARAMS(NCM_DiagID ,STR)
    #define NCM_LOG_MILESTONE(STR)         DIAG_LOG_MIL(NCM_DiagID ,STR)
    #define NCM_LOG_RETURN(STR)            DIAG_LOG_RETURN(NCM_DiagID ,STR)
#endif

#ifdef NCM_DEBUG_MEMORY
    #define NCM_LOG_MEMORY_INFO(STR)              DIAG_LOG_INFO(NCM_DiagID ,STR)
    #define NCM_LOG_MEMORY_FATAL(STR)             DIAG_LOG_FATAL(NCM_DiagID ,STR)
#else
    #define NCM_LOG_MEMORY_INFO(STR)
    #define NCM_LOG_MEMORY_FATAL(STR)
#endif

/* Size of the buffer for error message */
#define NCM_STRERROR_R_BUFFER_SIZE (64U)

#endif /*  */

