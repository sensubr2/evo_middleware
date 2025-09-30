/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef ATM_TEST_DEBUG_H
#define ATM_TEST_DEBUG_H

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "nds/xstd.h"
#include "diag_log.h" 

#ifdef __cplusplus
extern          "C" {
#endif

/*****************************************************************************\
\Definitions
\*****************************************************************************/

/*!< \brief Name of the ATM TEST component */
#define ATM_TEST_NAME				    "ATM_TEST"
#define	ATM_TEST_DEFINE_LOGGING_ID		extern uint32_t ATM_TEST_LoggingId;

#define ATM_TEST_LOG_REPORT_0(fmt)									DIAG_LOG_INFO(ATM_TEST_LoggingId, (fmt))
#define ATM_TEST_LOG_REPORT_1(fmt,p1)								DIAG_LOG_INFO(ATM_TEST_LoggingId, (fmt,p1))
#define ATM_TEST_LOG_REPORT_2(fmt,p1,p2)							DIAG_LOG_INFO(ATM_TEST_LoggingId, (fmt,p1,p2))
#define ATM_TEST_LOG_REPORT_3(fmt,p1,p2,p3)							DIAG_LOG_INFO(ATM_TEST_LoggingId, (fmt,p1,p2,p3))
#define ATM_TEST_LOG_REPORT_4(fmt,p1,p2,p3,p4)						DIAG_LOG_INFO(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4))
#define ATM_TEST_LOG_REPORT_5(fmt,p1,p2,p3,p4,p5)					DIAG_LOG_INFO(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ATM_TEST_LOG_REPORT_6(fmt,p1,p2,p3,p4,p5,p6)				DIAG_LOG_INFO(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ATM_TEST_LOG_REPORT_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_INFO(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ATM_TEST_LOG_REPORT_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_INFO(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ATM_TEST_LOG_REPORT_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)		DIAG_LOG_INFO(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ATM_TEST_LOG_REPORT_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_INFO(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define ATM_TEST_LOG_WARNING_0(fmt)									DIAG_LOG_WARN(ATM_TEST_LoggingId, (fmt))
#define ATM_TEST_LOG_WARNING_1(fmt,p1)								DIAG_LOG_WARN(ATM_TEST_LoggingId, (fmt,p1))
#define ATM_TEST_LOG_WARNING_2(fmt,p1,p2)							DIAG_LOG_WARN(ATM_TEST_LoggingId, (fmt,p1,p2))
#define ATM_TEST_LOG_WARNING_3(fmt,p1,p2,p3)						DIAG_LOG_WARN(ATM_TEST_LoggingId, (fmt,p1,p2,p3))
#define ATM_TEST_LOG_WARNING_4(fmt,p1,p2,p3,p4)						DIAG_LOG_WARN(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4))
#define ATM_TEST_LOG_WARNING_5(fmt,p1,p2,p3,p4,p5)					DIAG_LOG_WARN(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ATM_TEST_LOG_WARNING_6(fmt,p1,p2,p3,p4,p5,p6)				DIAG_LOG_WARN(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ATM_TEST_LOG_WARNING_7(fmt,p1,p2,p3,p4,p5,p6,p7)			DIAG_LOG_WARN(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ATM_TEST_LOG_WARNING_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_WARN(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ATM_TEST_LOG_WARNING_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)		DIAG_LOG_WARN(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ATM_TEST_LOG_WARNING_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_WARN(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define ATM_TEST_LOG_ERROR_0(fmt)									DIAG_LOG_ERROR(ATM_TEST_LoggingId, (fmt))
#define ATM_TEST_LOG_ERROR_1(fmt,p1)								DIAG_LOG_ERROR(ATM_TEST_LoggingId, (fmt,p1))
#define ATM_TEST_LOG_ERROR_2(fmt,p1,p2)								DIAG_LOG_ERROR(ATM_TEST_LoggingId, (fmt,p1,p2))
#define ATM_TEST_LOG_ERROR_3(fmt,p1,p2,p3)							DIAG_LOG_ERROR(ATM_TEST_LoggingId, (fmt,p1,p2,p3))
#define ATM_TEST_LOG_ERROR_4(fmt,p1,p2,p3,p4)						DIAG_LOG_ERROR(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4))
#define ATM_TEST_LOG_ERROR_5(fmt,p1,p2,p3,p4,p5)					DIAG_LOG_ERROR(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ATM_TEST_LOG_ERROR_6(fmt,p1,p2,p3,p4,p5,p6)					DIAG_LOG_ERROR(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ATM_TEST_LOG_ERROR_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_ERROR(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ATM_TEST_LOG_ERROR_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)			DIAG_LOG_ERROR(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ATM_TEST_LOG_ERROR_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)		DIAG_LOG_ERROR(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ATM_TEST_LOG_ERROR_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)	DIAG_LOG_ERROR(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define ATM_TEST_LOG_MIL_0(fmt)										DIAG_LOG_MIL(ATM_TEST_LoggingId, (fmt))
#define ATM_TEST_LOG_MIL_1(fmt,p1)									DIAG_LOG_MIL(ATM_TEST_LoggingId, (fmt,p1))
#define ATM_TEST_LOG_MIL_2(fmt,p1,p2)								DIAG_LOG_MIL(ATM_TEST_LoggingId, (fmt,p1,p2))
#define ATM_TEST_LOG_MIL_3(fmt,p1,p2,p3)							DIAG_LOG_MIL(ATM_TEST_LoggingId, (fmt,p1,p2,p3))
#define ATM_TEST_LOG_MIL_4(fmt,p1,p2,p3,p4)							DIAG_LOG_MIL(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4))
#define ATM_TEST_LOG_MIL_5(fmt,p1,p2,p3,p4,p5)						DIAG_LOG_MIL(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5))
#define ATM_TEST_LOG_MIL_6(fmt,p1,p2,p3,p4,p5,p6)					DIAG_LOG_MIL(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6))
#define ATM_TEST_LOG_MIL_7(fmt,p1,p2,p3,p4,p5,p6,p7)				DIAG_LOG_MIL(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7))
#define ATM_TEST_LOG_MIL_8(fmt,p1,p2,p3,p4,p5,p6,p7,p8)				DIAG_LOG_MIL(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8))
#define ATM_TEST_LOG_MIL_9(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9)			DIAG_LOG_MIL(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9))
#define ATM_TEST_LOG_MIL_10(fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)		DIAG_LOG_MIL(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10))

#define	ATM_TEST_LOG_FATAL_0(fmt)									DIAG_LOG_FATAL(ATM_TEST_LoggingId, (fmt))
#define	ATM_TEST_LOG_FATAL_4(fmt,p1,p2,p3,p4)						DIAG_LOG_FATAL(ATM_TEST_LoggingId, (fmt,p1,p2,p3,p4))

#define ATM_TEST_LOG_FN_ENTRY()				DIAG_LOG_INFO(ATM_TEST_LoggingId, ("Enter"))
#define ATM_TEST_LOG_FN_EXIT(num_val) 		ATM_TEST_LOG_REPORT_1("Exit [return: %d]", num_val)

#define ATM_TEST_PRINT_CALL(extCall) ATM_TEST_LOG_REPORT_0("EXTERNAL CALL: " #extCall " was called")

#ifdef ATM_CONFIG_DEBUG_ON
/*lint -save -e960 */
#define ATM_TEST_DEBUG_DEFINE_FUNC(func)	 char *__DIAG_FUNCTION = #func;
//#define ATM_TEST_DEBUG_DEFINE_TICK_TIME()	 struct timespec tDiagTickTime[2] = {{0,0},{0,0}};

#define ATM_TEST_CU_CHECK(expression) \
    do { \
	CU_ASSERT(expression); \
	if (!(expression)) { \
	    ATM_TEST_LOG_ERROR_1("**** ATM_TEST_CU_CHECK: %s failed", #expression); \
	} \
    } while(0)

/*lint -e960 order of evaluation is not important */
#define ATM_TEST_CU_CHECK_P(p1,p2) \
    do { \
	CU_ASSERT((p1) == (p2)); \
	if (!((p1) == (p2))) { \
	    ATM_TEST_LOG_ERROR_6("***** ATM_TEST_CU_CHECK_P %s != %s (%d/0x%X != %d/0x%X)", #p1, #p2, (int)(p1), (int)(p1), (int)(p2), (int)(p2)); \
	} \
    } while(0)
/*lint +e960 order of evaluation is not important */    

#else	/* ATM_CONFIG_DEBUG_ON */
#define ATM_TEST_DEBUG_DEFINE_FUNC(func)

#define ATM_TEST_CU_CHECK(expression)		CU_ASSERT(expression)
#define ATM_TEST_CU_CHECK_P(p1,p2)			CU_ASSERT(((p1) == (p2)))


#endif	 /* ATM_CONFIG_DEBUG_ON */

#ifdef __cplusplus
}
#endif

#endif /* ATM_TEST_DEBUG_H */


