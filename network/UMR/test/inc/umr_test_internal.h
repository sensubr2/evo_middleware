/*****************************************************************************
 * File name : UMR_test_internal.h
 * Purpose   : This file contains common declarations for MHSI Cunit.
 *
 *****************************************************************************/

#ifndef __INC_UMR_TEST_INTERNAL__
#define __INC_UMR_TEST_INTERNAL__

#include <stdint.h>
#include <stdbool.h>
/* ANSI */
#include "stdio.h"
#include "CUError.h"

/* Undef this macro if debugs are not required ! */
#define TEST_DBG
#ifdef TEST_DBG
#define TEST_DBG_FN_ENTRY(X)	printf("\n\nTEST_DBG: <M: %s F: %s L: %u> Entry", __FILE__, __FUNCTION__, __LINE__); printf X; printf(" ");
#define TEST_DBG_FN_EXIT(X)		printf("TEST_DBG: <M: %s F: %s L: %u> Exit\n", __FILE__, __FUNCTION__, __LINE__); printf X; printf("\n\n");
#define TEST_DBG_INFO(X)		printf("TEST_DBG: <M: %s F: %s L: %u> ", __FILE__, __FUNCTION__, __LINE__); printf X; printf("\n");
#define TEST_DBG_ERROR(X)		printf("TEST_DBG: <M: %s F: %s L: %u> ", __FILE__, __FUNCTION__, __LINE__); printf("-----ERR:"); printf X; printf("\n");
#else
#define TEST_DBG_FN_ENTRY(X)
#define TEST_DBG_FN_EXIT(X)
#define TEST_DBG_INFO(X)
#define TEST_DBG_ERROR(X)
#endif

#define CUNIT_UMR_SUITE_REGISTER(cunit_suite_no,suite_num) snprintf(cunit_suite_no, sizeof(cunit_suite_no), "suite%d", suite_num);


void UMR_Run_Tests(void);
void UMR_Set_Result_Format(uint8_t* test_suite_no);
void UMR_CUNIT_InitApplication(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to);
bool AddUmrTestSuite(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to);


/* suite declarations */
CU_ErrorCode CUNIT_UMR_Suite1(uint32_t suite_num);

void UMR_TEST_FRAMEWORK_Init(void);
void UMR_Test_Suite_UMR_Init(void);
void UMR_Test_Suite_UMR_Term(void);

void UMR_Test_Suite_Action_GetProtocolInfo(void);
void UMR_Test_Suite_Action_GetCurrentConnectionIDs(void);
void UMR_Test_Suite_Action_GetCurrentConnectionInfo(void);
void UMR_Test_Suite_Action_CM_Invalid_ActionName(void);

void AVT_testcase1(void);
void AVT_testcase2(void);
void AVT_test_GetCurrTranspActions(void);
void AVT_test_GetTransportSettings(void);
void AVT_test_GetDeviceCapabilities(void);
void AVT_test_GetPositionInfo(void);
void AVT_test_GetMediaInfo_Ext(void);
void AVT_test_GetMediaInfo(void);
void AVT_Test_GetTransportInfo(void);
void AVT_test_SetAVTransportURI_Live(void);
void AVT_test_SetAVTransportURI_Record(void);
void AVT_test_Stop(void);
void AVT_test_Play(void);
void AVT_test_Pause(void);
void AVT_test_Seek(void);
void UMR_Test_Parse_Start_Play_Desc_Live(void);
void UMR_Test_Parse_Play_Speed_Desc_RB(void);
void UMR_Test_Parse_Play_Speed_Desc_Record(void);
void UMR_Test_Parse_Play_Jump_Desc_RB(void);
void UMR_Test_Parse_Play_Stop_Desc_RB(void);
void UMR_Test_Parse_Play_Stop_Desc_Record(void);
void ResetPendingFlag(void);

void UMR_Test_Parse_Play_Jump_Desc_Record(void);

void UMR_Test_ControlAllServices(void);
void UMR_Test_ControlRCSService(void);
void UMR_Test_ControlAVTService(void);
void UMR_Test_ControlCMService(void);
void UMR_Test_DisableRCSServiceTwice(void);
void UMR_Test_DisableAVTServiceTwice(void);
void UMR_Test_DisableCMServiceTwice(void);
void UMR_Test_ControlOnlyAVTService(void);
void UMR_Test_DisableAVTCMServices(void);
void UMR_Test_EnableAVTCMServices(void);

#endif /*__INC_UMR_TEST_INTERNAL__*/

