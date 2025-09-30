/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
   
\*****************************************************************************/

#ifndef ASM_TEST_DEBUG_H
#define ASM_TEST_DEBUG_H


/* This files defines ASM debug macros */
/*****************************************************************************\
\Include files
\*****************************************************************************/

#include "nds/xstd.h"
#include "system_common.h"
#include "diag_log.h"
#include "diag_config.h"


#ifdef __cplusplus
extern          "C" {
#endif

/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define ASM_TEST_TRACE_ALL ( \
					          (uint32_t)DIAG_CMN_TRACE_ASSERT | \
					          (uint32_t)DIAG_CMN_TRACE_FATAL | \
                    (uint32_t)DIAG_CMN_TRACE_ERROR | \
                    (uint32_t)DIAG_CMN_TRACE_WARN | \
                    (uint32_t)DIAG_CMN_TRACE_INFO  | \
                    (uint32_t)DIAG_CMN_TRACE_FN_ENTRY | \
                    (uint32_t)DIAG_CMN_TRACE_FN_EXIT  | \
                    (uint32_t)DIAG_CMN_TRACE_EVENT    | \
                    (uint32_t)DIAG_CMN_TRACE_PARAMS   | \
                    (uint32_t)DIAG_CMN_TRACE_RETURN   )

#define ASM_TEST_NAME					"ASM_TEST"   /*!< \brief Name of the ASM component */

#define	ASM_TEST_DECLARE_LOGGING_ID		uint32_t ASM_TEST_LoggingId;
#define	ASM_TEST_DEFINE_LOGGING_ID		extern uint32_t ASM_TEST_LoggingId;
#define	ASM_TEST_REGISTER_LOGGING_ID()	\
	DIAG_LOG_RegisterTraceSegment(ASM_TEST_NAME, (uint32_t)strlen(ASM_TEST_NAME), NULL, (DIAG_LOG_uiSegmentId_t*)&ASM_TEST_LoggingId)
#define	ASM_TEST_SET_TRACE_SETTINGS()	\
	DIAG_LOG_SetTraceSettings(ASM_TEST_LoggingId, ASM_TEST_TRACE_ALL)



#define ASM_TEST_LOG_FN_ENTRY()			 DIAG_LOG_FN_ENTRY(ASM_TEST_LoggingId)
#define ASM_TEST_LOG_FN_EXIT(message) DIAG_LOG_FN_EXIT(ASM_TEST_LoggingId, message)
#define ASM_TEST_LOG_RETURN(message)  DIAG_LOG_RETURN(ASM_TEST_LoggingId, message)

#define ASM_TEST_LOG_HIGH_REPORT_0(fmt)									DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt))
#define ASM_TEST_LOG_HIGH_REPORT_1(fmt,p1)								DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1))
#define ASM_TEST_LOG_HIGH_REPORT_2(fmt,p1,p2)							DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2))
#define ASM_TEST_LOG_HIGH_REPORT_3(fmt,p1,p2,p3)							DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3))
#define ASM_TEST_LOG_HIGH_REPORT_4(fmt,p1,p2,p3,p4)						DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4))
#define ASM_TEST_LOG_HIGH_REPORT_5(fmt,p1,p2,p3,p4,p5)					DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ASM_TEST_LOG_HIGH_REPORT_6(fmt,p1,p2,p3,p4,p5,p6)				DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ASM_TEST_LOG_HIGH_REPORT_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ASM_TEST_LOG_HIGH_REPORT_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ASM_TEST_LOG_HIGH_REPORT_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)		DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ASM_TEST_LOG_HIGH_REPORT_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define ASM_TEST_LOG_LOW_REPORT_0(fmt)									DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt))
#define ASM_TEST_LOG_LOW_REPORT_1(fmt,p1)								DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1))
#define ASM_TEST_LOG_LOW_REPORT_2(fmt,p1,p2)								DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2))
#define ASM_TEST_LOG_LOW_REPORT_3(fmt,p1,p2,p3)							DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3))
#define ASM_TEST_LOG_LOW_REPORT_4(fmt,p1,p2,p3,p4)						DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4))
#define ASM_TEST_LOG_LOW_REPORT_5(fmt,p1,p2,p3,p4,p5)					DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ASM_TEST_LOG_LOW_REPORT_6(fmt,p1,p2,p3,p4,p5,p6)					DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ASM_TEST_LOG_LOW_REPORT_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ASM_TEST_LOG_LOW_REPORT_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ASM_TEST_LOG_LOW_REPORT_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)		DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ASM_TEST_LOG_LOW_REPORT_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_INFO(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define ASM_TEST_LOG_WARNING_0(fmt)									DIAG_LOG_WARN(ASM_TEST_LoggingId, (fmt))
#define ASM_TEST_LOG_WARNING_1(fmt,p1)								DIAG_LOG_WARN(ASM_TEST_LoggingId, (fmt,p1))
#define ASM_TEST_LOG_WARNING_2(fmt,p1,p2)							DIAG_LOG_WARN(ASM_TEST_LoggingId, (fmt,p1,p2))
#define ASM_TEST_LOG_WARNING_3(fmt,p1,p2,p3)							DIAG_LOG_WARN(ASM_TEST_LoggingId, (fmt,p1,p2,p3))
#define ASM_TEST_LOG_WARNING_4(fmt,p1,p2,p3,p4)						DIAG_LOG_WARN(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4))
#define ASM_TEST_LOG_WARNING_5(fmt,p1,p2,p3,p4,p5)					DIAG_LOG_WARN(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ASM_TEST_LOG_WARNING_6(fmt,p1,p2,p3,p4,p5,p6)				DIAG_LOG_WARN(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ASM_TEST_LOG_WARNING_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_WARN(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ASM_TEST_LOG_WARNING_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_WARN(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ASM_TEST_LOG_WARNING_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)		DIAG_LOG_WARN(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ASM_TEST_LOG_WARNING_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_WARN(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define ASM_TEST_LOG_ERROR_0(fmt)									DIAG_LOG_ERROR(ASM_TEST_LoggingId, (fmt))
#define ASM_TEST_LOG_ERROR_1(fmt,p1)									DIAG_LOG_ERROR(ASM_TEST_LoggingId, (fmt,p1))
#define ASM_TEST_LOG_ERROR_2(fmt,p1,p2)								DIAG_LOG_ERROR(ASM_TEST_LoggingId, (fmt,p1,p2))
#define ASM_TEST_LOG_ERROR_3(fmt,p1,p2,p3)							DIAG_LOG_ERROR(ASM_TEST_LoggingId, (fmt,p1,p2,p3))
#define ASM_TEST_LOG_ERROR_4(fmt,p1,p2,p3,p4)						DIAG_LOG_ERROR(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4))
#define ASM_TEST_LOG_ERROR_5(fmt,p1,p2,p3,p4,p5)						DIAG_LOG_ERROR(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ASM_TEST_LOG_ERROR_6(fmt,p1,p2,p3,p4,p5,p6)					DIAG_LOG_ERROR(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ASM_TEST_LOG_ERROR_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_ERROR(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ASM_TEST_LOG_ERROR_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_ERROR(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ASM_TEST_LOG_ERROR_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)			DIAG_LOG_ERROR(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ASM_TEST_LOG_ERROR_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_ERROR(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define ASM_TEST_LOG_FATAL_0(fmt)									DIAG_LOG_FATAL(ASM_TEST_LoggingId, (fmt))
#define ASM_TEST_LOG_FATAL_1(fmt,p1)									DIAG_LOG_FATAL(ASM_TEST_LoggingId, (fmt,p1))
#define ASM_TEST_LOG_FATAL_2(fmt,p1,p2)								DIAG_LOG_FATAL(ASM_TEST_LoggingId, (fmt,p1,p2))
#define ASM_TEST_LOG_FATAL_3(fmt,p1,p2,p3)							DIAG_LOG_FATAL(ASM_TEST_LoggingId, (fmt,p1,p2,p3))
#define ASM_TEST_LOG_FATAL_4(fmt,p1,p2,p3,p4)						DIAG_LOG_FATAL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4))
#define ASM_TEST_LOG_FATAL_5(fmt,p1,p2,p3,p4,p5)						DIAG_LOG_FATAL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ASM_TEST_LOG_FATAL_6(fmt,p1,p2,p3,p4,p5,p6)					DIAG_LOG_FATAL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ASM_TEST_LOG_FATAL_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_FATAL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ASM_TEST_LOG_FATAL_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_FATAL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ASM_TEST_LOG_FATAL_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)			DIAG_LOG_FATAL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ASM_TEST_LOG_FATAL_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_FATAL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define ASM_TEST_LOG_MIL_0(fmt)									DIAG_LOG_MIL(ASM_TEST_LoggingId, (fmt))
#define ASM_TEST_LOG_MIL_1(fmt,p1)									DIAG_LOG_MIL(ASM_TEST_LoggingId, (fmt,p1))
#define ASM_TEST_LOG_MIL_2(fmt,p1,p2)								DIAG_LOG_MIL(ASM_TEST_LoggingId, (fmt,p1,p2))
#define ASM_TEST_LOG_MIL_3(fmt,p1,p2,p3)							DIAG_LOG_MIL(ASM_TEST_LoggingId, (fmt,p1,p2,p3))
#define ASM_TEST_LOG_MIL_4(fmt,p1,p2,p3,p4)						DIAG_LOG_MIL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4))
#define ASM_TEST_LOG_MIL_5(fmt,p1,p2,p3,p4,p5)						DIAG_LOG_MIL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ASM_TEST_LOG_MIL_6(fmt,p1,p2,p3,p4,p5,p6)					DIAG_LOG_MIL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ASM_TEST_LOG_MIL_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_MIL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ASM_TEST_LOG_MIL_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_MIL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ASM_TEST_LOG_MIL_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)			DIAG_LOG_MIL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ASM_TEST_LOG_MIL_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_MIL(ASM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

/*****************************************************************************/
#ifdef __cplusplus
}
#endif

#endif /* ASM_TEST_DEBUG_H */

