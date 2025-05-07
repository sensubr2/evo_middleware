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


/*------------------------------------------------------------------------------
 * MHSI_CUNIT_UpdateDBFiles,
 * Adding the new section to monitor the DB .
 *----------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_UpdateDBFiles(uint32_t suite_num)
{
	CU_ErrorCode	error_code;
	char			cunit_suite_no[10];

	static CU_TestInfo test_client[] = {
            { "[UpdateDBFiles]: Update during aquisition ongoing",
                        MHSI_CUNIT_TestCase_AddNewVersionDBSection },
            { "[UpdateDBFiles]: Update once aquisition completed",
                        MHSI_CUNIT_TestCase_UpdateOnceAquisitionDone },
			CU_TEST_INFO_NULL
								};

	static CU_SuiteInfo suite1[] = {
            { "[UpdateDBFiles]",
                SuiteInit_Init_Func,
                SuiteInit_CleanUp_Func,
                &test_client[0] },
			CU_SUITE_INFO_NULL
							};

	MHSI_CUNIT_LOG_DECLARE_FN(("[MHSI_CUNIT_UpdateDBFiles]"));
	MHSI_CUNIT_LOG_FN_ENTRY();
	MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


	error_code = CU_register_suites(suite1);
	MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
	MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

	MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
	MHSI_CUNIT_LOG_FN_EXIT(error_code);

	return (error_code);
}

/*------------------------------------------------------------------------------
 * MHSI_CUNIT_TestCase_AddNewVersionDBSection,
 * Adding the new section buffer to check the version change.
 *------------------------------------------------------------------------------
*/
void MHSI_CUNIT_TestCase_AddNewVersionDBSection(void)
{
	MHSI_API_STATUS		mhsi_status = MHSI_API_STATUS_NOT_OK;

	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_TestCase_AddNewVersionDBSection"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	mhsi_status = TEST_SUITE_API_UpdateNewDBFiles();

	if(mhsi_status == MHSI_API_STATUS_OK)
	{
		TEST_PASS("=== PASSED:AddNewVersionDBSection ===");
	}
	else
	{
        MHSI_CUNIT_LOG_INFO((
                "AddNewVersionDBSection Failed, --ERR-- mhsi_status:[0x%x]",
                mhsi_status));
		TEST_FAIL("=== FAILED:AddNewVersionDBSection===");
	}
}

/*------------------------------------------------------------------------------
 * MHSI_CUNIT_TestCase_UpdateOnceAquisitionDone,
 * Change language to English.
 *------------------------------------------------------------------------------
*/
void MHSI_CUNIT_TestCase_UpdateOnceAquisitionDone(void)
{
	MHSI_API_STATUS		mhsi_status = MHSI_API_STATUS_NOT_OK;

	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_TestCase_UpdateOnceAquisitionDone"));
	MHSI_CUNIT_LOG_FN_ENTRY();

	mhsi_status = TEST_SUITE_API_UpdateNewDBOnceAquisitionDone( );

	if(mhsi_status == MHSI_API_STATUS_OK)
	{
        TEST_PASS(
                "=== PASSED:MHSI_CUNIT_TestCase_UpdateOnceAquisitionDone ===");
	}
	else
	{
        MHSI_CUNIT_LOG_INFO((
                "MHSI_CUNIT_TestCase_UpdateOnceAquisitionDone Failed, "
                "--ERR-- mhsi_status:[0x%x]", mhsi_status));

		TEST_FAIL("=== FAILED:Update once aquisition completed===");
	}
}

