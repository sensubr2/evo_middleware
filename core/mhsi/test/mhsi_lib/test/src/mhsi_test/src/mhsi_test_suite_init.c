/*****************************************************************************
 *	File name : mhsi_test_suite_def.c
 *	Purpose	  : This file contains suite definitions.
 *
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <string.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "dbengine_api.h"
#include "systemstring.h"

/* mhsi */
#include "apimhsi.h"

/* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* mhsi test */
#include "mhsi_test_internal.h"


/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_SuiteInit,
 * Initialize MHSI Run Levels and MHSI Component.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_SuiteInit(uint32_t suite_num)
{
	CU_ErrorCode	error_code;
	char			cunit_suite_no[10];

	static CU_TestInfo test_client[] = {
			{ "[SuiteInit]: Initialize MHSI Run Levels and MHSI Component",	SuiteInit_TestCase_Init },
			CU_TEST_INFO_NULL
								};

	static CU_SuiteInfo suite1[] = {
			{ "CUNIT_MHSI_SuiteInit", SuiteInit_Init_Func, SuiteInit_CleanUp_Func, &test_client[0] },
			CU_SUITE_INFO_NULL
							};

	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_SuiteInit"));
	MHSI_CUNIT_LOG_FN_ENTRY();
	MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


	error_code = CU_register_suites(suite1);
	MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
	MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

	MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
	MHSI_CUNIT_LOG_FN_EXIT(error_code);

	return (error_code);
}


/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_SuiteInit,
 * Terminate MHSI Run Levels and MHSI Component.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_SuiteTerm(uint32_t suite_num)
{
	CU_ErrorCode	error_code;
	char			cunit_suite_no[10];

	static CU_TestInfo test_client[] = {
			{ "[SuiteInit]: Terminate MHSI Run Levels and MHSI Component",	SuiteInit_TestCase_Term },
			CU_TEST_INFO_NULL
								};

	static CU_SuiteInfo suite1[] = {
			{ "CUNIT_MHSI_SuiteTerm", SuiteInit_Init_Func, SuiteInit_CleanUp_Func, &test_client[0] },
			CU_SUITE_INFO_NULL
							};

	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_SuiteTerm"));
	MHSI_CUNIT_LOG_FN_ENTRY();
	MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


	error_code = CU_register_suites(suite1);
	MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
	MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

	MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
	MHSI_CUNIT_LOG_FN_EXIT(error_code);

	return (error_code);
}


/*------------------------------------------------------------------------------------
 * SuiteInit_TestCase_Init,
 * Initislizing the MHSI Run Levels and MHSI Component
 *------------------------------------------------------------------------------------
*/
void SuiteInit_TestCase_Init(void)
{
	MHSI_API_STATUS		mhsi_status = MHSI_API_STATUS_NOT_OK;

	MHSI_CUNIT_LOG_DECLARE_FN(("SuiteInit_TestCase_Init"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	/* set Run levels of MHSI and Initialise MHSI */
	mhsi_status = Test_MHSIRunLevelRequestAndInit();

	if(mhsi_status == MHSI_API_STATUS_OK)
	{
		TEST_PASS("=== PASSED:S1_TC_Init ===");
	}
	else
	{
		MHSI_CUNIT_LOG_INFO(("Test_MHSIRunLevelRequestAndInit, --ERR-- mhsi_status:[0x%x]", mhsi_status));
		TEST_FAIL("=== FAILED:S1_TC_Test_MHSIRunLevelRequestAndInit ===");
	}
}

/*------------------------------------------------------------------------------------
 * SuiteInit_TestCase_Term,
 * Initislizing the MHSI Run Levels and MHSI Component
 *------------------------------------------------------------------------------------
*/
void SuiteInit_TestCase_Term(void)
{
	MHSI_API_STATUS		mhsi_status = MHSI_API_STATUS_NOT_OK;
	MHSI_CUNIT_STATUS	mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;

	MHSI_CUNIT_LOG_DECLARE_FN(("SuiteInit_TestCase_Term"));
	MHSI_CUNIT_LOG_FN_ENTRY();

}

int SuiteInit_Init_Func(void)
{
	return (SuiteCommonInitFunc());
}

int SuiteInit_CleanUp_Func(void)
{
	return (SuiteCommonCleanUpFunc());
}


/*------------------------------------------------------------------------------------
 * SuiteInit_TestCase_ServiceLineup,
 * Building the service lists.
 *------------------------------------------------------------------------------------
*/
void SuiteInit_TestCase_ServiceLineup(void)
{
	MHSI_API_STATUS		mhsi_status = MHSI_API_STATUS_NOT_OK;

	MHSI_CUNIT_LOG_DECLARE_FN(("SuiteInit_TestCase_ServiceLineup"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	mhsi_status = TEST_SUITE_API_ServiceLineup();

	if(mhsi_status == MHSI_API_STATUS_OK)
	{
		TEST_PASS("=== PASSED:S1_SERVICE_LINEUP_Init ===");
	}
	else
	{
		MHSI_CUNIT_LOG_INFO(("TEST_SUITE_API_ServiceLineup, --ERR-- mhsi_status:[0x%x]", mhsi_status));
		TEST_FAIL("=== FAILED:S1_TC_TEST_SUITE_API_ServiceLineup===");
	}
}

