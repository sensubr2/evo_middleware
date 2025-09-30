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
*  Project Name        :  IRIS-IMPL
*  Task/Module Name    :  test
*  File Name           :  iris-impl-test-suite.h
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/

#ifndef _IRIS_IMPL_TEST_SUITE_H_
#define _IRIS_IMPL_TEST_SUITE_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include <stdbool.h>

#include "Automated.h"

#include "iris-impl-test-log.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/



/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
#define STRINGIZER(identifier)      #identifier
#define ARRAY_SIZE(array)           sizeof(array)/sizeof(array[0])

#define TEST_EVENT_WAIT_TIMEOUT_MS  (2000u)

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/
CU_ErrorCode IRIS_IMPL_TEST_AddSuiteWithTests(
                                CU_SuiteInfo *p_suite_info,
                                const char* pTestNameFilter,
                                CU_TestInfo *pSuiteTests, uint32_t numSuiteTests);
void IRIS_IMPL_TEST_SleepMilli(uint32_t sleep_time_ms);
bool TEST_IsDebuggerAttached(void);

CU_ErrorCode IRIS_IMPL_Suite01_InitTerm(CU_SuiteInfo *p_suite_info,
                                       const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite02_Logger(CU_SuiteInfo *p_suite_info,
                                       const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite03_LiveEvents(CU_SuiteInfo *p_suite_info,
                                         const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite04_MemUtil( CU_SuiteInfo *p_suite_info,
                                       const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite05_IrisMplTime(CU_SuiteInfo *p_suite_info,
                                        const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite05_ThreadUtil(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite_PtsUtils(CU_SuiteInfo *p_suite_info,
                                    const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite_CircularBuffer(CU_SuiteInfo *p_suite_info,
                                           const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite_Watchdog(CU_SuiteInfo *p_suite_info,
                                    const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite_SwtspTspush(CU_SuiteInfo *p_suite_info,
                                        const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite_MplDataSection(CU_SuiteInfo *p_suite_info,
                                        const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite_NITUpdate(CU_SuiteInfo *p_suite_info,
                                        const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite_IrisMplProbe(CU_SuiteInfo *p_suite_info,
                                          const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite_ScdXcon(CU_SuiteInfo *p_suite_info,
                                    const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite_ScdSimple(CU_SuiteInfo *p_suite_info,
                                    const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_testsuite_Storage(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_testsuite_SysInfo(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_testsuite_ExtFS(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_testsuite_nwm(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_testsuite_xml_parser(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_testsuite_http(CU_SuiteInfo *p_suite_info,
                                      const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_Suite_TenantIdVerification(CU_SuiteInfo *p_suite_info,
                                      const char* pTestNameFilter);
CU_ErrorCode IRIS_IMPL_testsuite_FFS(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter);
#ifdef __cplusplus
}
#endif


#endif /* #ifndef _IRIS_IMPL_TEST_SUITE_H_ */
