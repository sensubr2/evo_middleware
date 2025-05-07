/*****************************************************************************
 *	File name : mhsi_test_suite_def.c
 *	Purpose	  : This file contains suite definitions.
 *
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <string.h>
#include <unistd.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "systemstring.h"

/* mhsi */
#include "apimhsi.h"

/* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* mhsi test */
#include "mhsi_test_internal.h"

/* Variable to keep tarck of the number of complete notification */
uint8_t g_schedule_info_complete_count;

/* Variable to initialize the expected complete notfication count after which the
 MHSI_API_STOP() can be called. this will be used for update related test cases,
 where we have to decide whether update has to happen before we get the complete
 notfication for the first set of DB files  or after getting the complete notification
*/
uint8_t g_complete_notification_count_init;

bool g_event_name_matched;


/******************************************************************************/
static int SuiteQuery_Init_Func(void)
/******************************************************************************/
{
    return (SuiteCommonInitFunc());
}

/******************************************************************************/
static int SuiteQuery_CleanUp_Func(void)
/******************************************************************************/
{
    return (SuiteCommonCleanUpFunc());
}

/*------------------------------------------------------------------------------------
* SuiteQuery_TestCase_GetEventInfo,
* Get the event name by calling MHSI_API_GetEventInformation()
*------------------------------------------------------------------------------------
*/
void SuiteQuery_TestCase_GetEventInfo()
{

    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS                     status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS                   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;


    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteQuery_TestCase_GetEventInfo"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    g_schedule_info_complete_count = 0;

    g_complete_notification_count_init = 1;


    /* Configure Mock MHC APIs */
    mhsi_cunit_status = Common_TestcaseCfg();
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {

        /* Register Schedule Info Listener and Do MHSI Satrt */
        mhsi_status = Test_MHSISchInfoListDefaultConfigAndStart(MHSI_CUNIT_LANGUAGE_PREF_1);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Tes_MHSISchInfoListAndStart, mhsi_status:[0x%x]", mhsi_status));


        if(mhsi_status == MHSI_API_STATUS_OK)
        {
            status = MHSI_API_STATUS_OK;
        }

        /* delay added after MHSI_API_Start() so that enough time for data collection */
        sleep(30); /* 30sec delay */
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("Common_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }

    if(g_event_name_matched == true)
    {
        TEST_PASS("=== PASSED: Get Event Information ===");
        g_event_name_matched = false;
    }
    else
    {
        TEST_FAIL("=== FAILED: Get Event Information ===");
    }


 }


/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite1,
 * Initialize MHSI Run Levels and MHSI Component.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_SuiteQuery(uint32_t suite_num)
{
	CU_ErrorCode	error_code;
	char			cunit_suite_no[10];

	static CU_TestInfo test_client[] =
	{
		{ "[SuiteQuery]GetEventInfo: ",SuiteQuery_TestCase_GetEventInfo},
		CU_TEST_INFO_NULL
	};

	static CU_SuiteInfo suitequery[] =
	{
			{ "CUNIT_MHSI_SuiteQuery", SuiteQuery_Init_Func, SuiteQuery_CleanUp_Func, &test_client[0] },
			CU_SUITE_INFO_NULL
	};

	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_SuiteQuery"));
	MHSI_CUNIT_LOG_FN_ENTRY();
	MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


	error_code = CU_register_suites(suitequery);
	MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
	MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

	MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
	MHSI_CUNIT_LOG_FN_EXIT(error_code);

	return (error_code);
}





