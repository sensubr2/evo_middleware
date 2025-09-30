/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_cmdc_log.h
 *  \brief On Demand Database Manager module for CMDC-C.
 *
 *  DIAG module for DBO CMDC Component
 *  \author Nagarjuna Emani
 *  \see dbo_cmdc_log.h
 *
 */
#ifndef _DBO_CMDC_LOG_H_
#define _DBO_CMDC_LOG_H_


/**
 * extern variables
 */
extern DIAG_LOG_uiSegmentId_t g_dbo_cmdc_logging_id;


/**
 * define variables
 */
#define DBO_CMDC_UNUSED_VARIABLE(x)  ((void)x)


#ifndef DBO_CMDC_DEBUG_LEVEL
#define DBO_CMDC_DEBUG_LEVEL    (0)
#endif


/** Trouble in getting logs with CMCF DIAG? Enable following macro
 * ENABLE_DBO_CMDC_LOGS_WITHOUT_DIAG along with DBO_CMDC_DEBUG_LEVEL
 * for the desired log level.
 */
#ifdef ENABLE_DBO_CMDC_LOGS_WITHOUT_DIAG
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


#if (DBO_CMDC_DEBUG_LEVEL > 0) || defined(DBO_CMDC_FUNCTION_PROFILING)
#ifdef DBO_CMDC_FUNCTION_PROFILING

#define DBO_CMDC_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function); \
                uint32_t DBO_CMDC_FP_Entry_Time = DP_API_GetMilliSeconds(); \
                uint32_t DBO_CMDC_FP_Exit_Time = 0;

#else /* !DBO_CMDC_FUNCTION_PROFILING */

#define DBO_CMDC_DECLARE_FUNCTION(function) DIAG_DECLARE_FUNCTION(function)

#endif /* DBO_CMDC_FUNCTION_PROFILING */
#else
#define DBO_CMDC_DECLARE_FUNCTION(function)
#endif


#if DBO_CMDC_DEBUG_LEVEL >= 11
#define DBO_CMDC_LOG_PARAMS(message) \
            DIAG_LOG_PARAMS(g_dbo_cmdc_logging_id, message)
#else
#define DBO_CMDC_LOG_PARAMS(message)
#endif


#if DBO_CMDC_DEBUG_LEVEL >= 10
#define DBO_CMDC_LOG(message) \
           DIAG_LOG_RETURN(g_dbo_cmdc_logging_id, message)
#else
#define DBO_CMDC_LOG(message)
#endif


#if DBO_CMDC_DEBUG_LEVEL >= 9
#define DBO_CMDC_LOG_FN_ENTRY() \
            DIAG_LOG_FN_ENTRY(g_dbo_cmdc_logging_id)
#else
#define DBO_CMDC_LOG_FN_ENTRY()
#endif


#if (DBO_CMDC_DEBUG_LEVEL >= 8) || defined(DBO_CMDC_FUNCTION_PROFILING)
#ifdef DBO_CMDC_FUNCTION_PROFILING

#define DBO_CMDC_LOG_FN_EXIT(status) \
                DBO_CMDC_FP_Exit_Time = DP_API_GetMilliSeconds(); \
                DBO_CMDC_LOG_FATAL(("FUNCTION_PROFILE Total execution time: %d milliseconds [Entry: %u Exit: %u]", \
                    DBO_CMDC_FP_Exit_Time - DBO_CMDC_FP_Entry_Time, DBO_CMDC_FP_Entry_Time, DBO_CMDC_FP_Exit_Time)); \
                DIAG_LOG_FN_EXIT(g_dbo_cmdc_logging_id, status)

#else

#define DBO_CMDC_LOG_FN_EXIT(status) \
            DIAG_LOG_FN_EXIT(g_dbo_cmdc_logging_id, status)

#endif
#else
#define DBO_CMDC_LOG_FN_EXIT(status)
#endif


#if DBO_CMDC_DEBUG_LEVEL >= 7
#define DBO_CMDC_LOG_EVENT(message)  \
            DIAG_LOG_EVENT(g_dbo_cmdc_logging_id, message)
#else
#define DBO_CMDC_LOG_EVENT(message)
#endif


#if DBO_CMDC_DEBUG_LEVEL >= 6
#define DBO_CMDC_LOG_INFO3(message) \
            DIAG_LOG_INFO(g_dbo_cmdc_logging_id, message)
#else
#define DBO_CMDC_LOG_INFO3(message)
#endif


#if DBO_CMDC_DEBUG_LEVEL >= 5
#define DBO_CMDC_LOG_INFO2(message) \
            DIAG_LOG_INFO(g_dbo_cmdc_logging_id, message)
#else
#define DBO_CMDC_LOG_INFO2(message)
#endif


#if DBO_CMDC_DEBUG_LEVEL >= 4
#define DBO_CMDC_LOG_INFO1(message) \
            DIAG_LOG_INFO(g_dbo_cmdc_logging_id, message)
#else
#define DBO_CMDC_LOG_INFO1(message)
#endif


#if DBO_CMDC_DEBUG_LEVEL >= 3
#define DBO_CMDC_LOG_WARN(message) \
            DIAG_LOG_WARN(g_dbo_cmdc_logging_id, message)
#define DBO_CMDC_LOG_MIL(message) \
           DIAG_LOG_MIL(g_dbo_cmdc_logging_id, message)
#else
#define DBO_CMDC_LOG_WARN(message)
#endif


#if DBO_CMDC_DEBUG_LEVEL >= 2
#define DBO_CMDC_LOG_ERROR(message) \
           DIAG_LOG_ERROR(g_dbo_cmdc_logging_id, message)
#define DBO_CMDC_LOG_MIL(message) \
           DIAG_LOG_MIL(g_dbo_cmdc_logging_id, message)
#else
#define DBO_CMDC_LOG_ERROR(message)
#define DBO_CMDC_LOG_MIL(message)
#endif


#if DBO_CMDC_DEBUG_LEVEL >= 1
#define DBO_CMDC_LOG_FATAL(message) \
           DIAG_LOG_FATAL(g_dbo_cmdc_logging_id, message)
#else
#define DBO_CMDC_LOG_FATAL(message)
#endif


/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_RegisterWithDiag
 *  Description   : This function initializes DIAG module, and registers DBO
 *                  CMDC module as one component to DIAG.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if registeration with DIAG succesful.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_CMDC_RegisterWithDiag(void);

/*******************************************************************************
 *
 *  Function Name : DBO_CMDC_UnregisterWithDiag
 *  Description   : This function deregisters DBO CMDC module from DIAG, and
 *                  terminates the DIAG module interface.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if deregisteration with DIAG succesful.
 *                  DP_API_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_CMDC_UnregisterWithDiag(void);

#endif /* _DBO_CMDC_LOG_H_ */

