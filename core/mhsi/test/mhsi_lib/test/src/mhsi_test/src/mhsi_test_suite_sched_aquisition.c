/*****************************************************************************
 *	File name : mhsi_test_suite_sched_aquisition.c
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
 * MHSI_CUNIT_ScheduleAquisition,
 * Start MHSI to aquiring the schedule.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_ScheduleAquisition(uint32_t suite_num)
{
	CU_ErrorCode	error_code;
	char			cunit_suite_no[10];

	static CU_TestInfo test_client[] = {
			{ "[Schedule Aquisition]: Start Aquisition", SuiteInit_TestCase_SwitchLanguageToEnglish },
			{ "[Schedule Aquisition]: Event Extraction", SuiteInit_TestCase_ExtractEventInfo },
			CU_TEST_INFO_NULL
								};

	static CU_SuiteInfo suite2[] = {
			{ "MHSI_CUNIT_ScheduleAquisition", SuiteInit_Init_Func, SuiteInit_CleanUp_Func, &test_client[0] },
			CU_SUITE_INFO_NULL
							};

	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_ScheduleAquisition"));
	MHSI_CUNIT_LOG_FN_ENTRY();
	MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


	error_code = CU_register_suites(suite2);
	MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
	MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

	MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
	MHSI_CUNIT_LOG_FN_EXIT(error_code);

	return (error_code);
}

/*------------------------------------------------------------------------------------
 * SuiteInit_TestCase_SwitchLanguageToEnglish,
 * Starting the collection.
 *------------------------------------------------------------------------------------
*/
void SuiteInit_TestCase_SwitchLanguageToEnglish(void)
{
	MHSI_API_STATUS		mhsi_status = MHSI_API_STATUS_NOT_OK;

	MHSI_CUNIT_LOG_DECLARE_FN(("SuiteInit_TestCase_SwitchLanguageToEnglish"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	mhsi_status = TEST_SUITE_API_SwitchLanguageToEnglish();

	if(mhsi_status == MHSI_API_STATUS_OK)
	{
		TEST_PASS("=== PASSED:S1_SwitchLanguageToEnglish_Init ===");
	}
	else
	{
		MHSI_CUNIT_LOG_INFO(("TEST_SUITE_API_SwitchLanguageToEnglish, --ERR-- mhsi_status:[0x%x]", mhsi_status));
		TEST_FAIL("=== FAILED:S1_TC_TEST_SUITE_API_SwitchLanguageToEnglish===");
	}
}

/*------------------------------------------------------------------------------------
 * SuiteInit_TestCase_ExtractEventInfo,
 * Extracting the Schedule Info.
 *------------------------------------------------------------------------------------ */

void SuiteInit_TestCase_ExtractEventInfo(void)
{
	MHSI_API_STATUS		mhsi_status = MHSI_API_STATUS_NOT_OK;

	MHSI_CUNIT_LOG_DECLARE_FN(("SuiteInit_TestCase_ExtractEventInfo"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	mhsi_status = TEST_SUITE_API_ExtractEventInfo();

	if(mhsi_status == MHSI_API_STATUS_OK)
	{
		TEST_PASS("=== PASSED:S1_API_ExtractEventInfo ===");
	}
	else
	{
		MHSI_CUNIT_LOG_INFO(("TEST_SUITE_API_ExtractEventInfo, --ERR-- mhsi_status:[0x%x][0x%x]", mhsi_status, MHSI_API_STATUS_OK ));
		TEST_FAIL("=== FAILED:S1_TC_TEST_SUITE_API_ExtractEventInfo ===");
	}
}

