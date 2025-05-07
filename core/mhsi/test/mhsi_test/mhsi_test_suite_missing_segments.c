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

extern bool g_segment_timed_out;
extern bool g_schedule_failed;
extern sem_t mhsi_cunit_sem;


/******************************************************************************/
static int SuiteMissingSegments_Init_Func(void)
/******************************************************************************/
{
    return (SuiteCommonInitFunc());
}

/******************************************************************************/
static int SuiteMissingSegments_CleanUp_Func(void)
/******************************************************************************/
{
    return (SuiteCommonCleanUpFunc());
}

/*------------------------------------------------------------------------------------
* SuiteQuery_TestCase_GetEventInfo,
* Get the event name by calling MHSI_API_GetEventInformation()
*------------------------------------------------------------------------------------
*/
void SuiteMissingSegments_TestCase_FirstSegment_EventMissing(void)
{

    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS                     status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS                   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;


    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_TestCase_FirstSegment_EventMissing"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    /* Configure Mock MHC APIs */
    mhsi_cunit_status = SuiteMissingSegments_FirstSegmentCfg_TC1();
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {

        /* Register Schedule Info Listener and Do MHSI Satrt */
        mhsi_status = Test_MHSISchInfoListDefaultConfigAndStart(MHSI_CUNIT_LANGUAGE_PREF_1);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Tes_MHSISchInfoListAndStart, mhsi_status:[0x%x]", mhsi_status));


        if(mhsi_status == MHSI_API_STATUS_OK)
        {
            status = MHSI_API_STATUS_OK;
            /* Semaphore pend until post(post is done on MHSI_STOPPED Notification) */
            sem_wait (&mhsi_cunit_sem);
        }
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("Common_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }


    if(g_segment_timed_out == true && g_schedule_failed == true)
    {
        TEST_PASS("=== PASSED: TIME OUT notification recieved===");

    }
    else
    {
        TEST_FAIL("=== FAILED: TIME OUT notification not recieved ===");

    }

    g_segment_timed_out = false;
    g_schedule_failed = false;
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));
    sleep(25);


 }

void SuiteMissingSegments_TestCase_FirstSegment_StringMissing(void)
{

    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS                     status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS                   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;


    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_TestCase_FirstSegment_StringMissing"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    /* Configure Mock MHC APIs */
    mhsi_cunit_status = SuiteMissingSegments_FirstSegmentCfg_TC2();
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {

        /* Register Schedule Info Listener and Do MHSI Satrt */
        mhsi_status = Test_MHSISchInfoListDefaultConfigAndStart(MHSI_CUNIT_LANGUAGE_PREF_1);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Tes_MHSISchInfoListAndStart, mhsi_status:[0x%x]", mhsi_status));


        if(mhsi_status == MHSI_API_STATUS_OK)
        {
            status = MHSI_API_STATUS_OK;
            /* Semaphore pend until post(post is done on MHSI_STOPPED Notification) */
            sem_wait (&mhsi_cunit_sem);
        }


    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("Common_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }

    if(g_segment_timed_out == true && g_schedule_failed == true)
    {
        TEST_PASS("=== PASSED: TIME OUT notification recieved===");

    }
    else
    {
        TEST_FAIL("=== FAILED: TIME OUT notification not recieved ===");
    }

    g_segment_timed_out = false;
    g_schedule_failed = false;
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));
    sleep(25);
}

void SuiteMissingSegments_TestCase_ThirdSegment_EventMissing(void)
{

    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS                     status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS                   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;


    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_TestCase_ThirdSegment_EventMissing"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    /* Configure Mock MHC APIs */
    mhsi_cunit_status = SuiteMissingSegments_ThirdSegmentCfg_TC1();
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {

        /* Register Schedule Info Listener and Do MHSI Satrt */
        mhsi_status = Test_MHSISchInfoListDefaultConfigAndStart(MHSI_CUNIT_LANGUAGE_PREF_1);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Tes_MHSISchInfoListAndStart, mhsi_status:[0x%x]", mhsi_status));


        if(mhsi_status == MHSI_API_STATUS_OK)
        {
            status = MHSI_API_STATUS_OK;
            /* Semaphore pend until post(post is done on MHSI_STOPPED Notification) */
            sem_wait (&mhsi_cunit_sem);
        }


    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("Common_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }

    if(g_segment_timed_out == true && g_schedule_failed == true)
    {
        TEST_PASS("=== PASSED: TIME OUT notification recieved===");

    }
    else
    {
        TEST_FAIL("=== FAILED: TIME OUT notification not recieved ===");
    }
    g_segment_timed_out = false;
    g_schedule_failed = false;
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));
    sleep(25);

 }

void SuiteMissingSegments_TestCase_ThirdSegment_StringMissing(void)
{

    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS                     status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS                   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;


    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_TestCase_ThirdSegment_StringMissing"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    /* Configure Mock MHC APIs */
    mhsi_cunit_status = SuiteMissingSegments_ThirdSegmentCfg_TC2();
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {

        /* Register Schedule Info Listener and Do MHSI Satrt */
        mhsi_status = Test_MHSISchInfoListDefaultConfigAndStart(MHSI_CUNIT_LANGUAGE_PREF_1);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Tes_MHSISchInfoListAndStart, mhsi_status:[0x%x]", mhsi_status));


        if(mhsi_status == MHSI_API_STATUS_OK)
        {
            status = MHSI_API_STATUS_OK;
            /* Semaphore pend until post(post is done on MHSI_STOPPED Notification) */
            sem_wait (&mhsi_cunit_sem);
        }


    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("Common_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }

    if(g_segment_timed_out == true && g_schedule_failed == true)
    {
        TEST_PASS("=== PASSED: TIME OUT notification recieved===");

    }
    else
    {
        TEST_FAIL("=== FAILED: TIME OUT notification not recieved ===");
    }
    g_segment_timed_out = false;
    g_schedule_failed = false;
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));
    sleep(25);


 }

void SuiteMissingSegments_TestCase_LastSegment_EventMissing(void)
{

    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS                     status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS                   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;


    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_TestCase_LastSegment_EventMissing"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    /* Configure Mock MHC APIs */
    mhsi_cunit_status = SuiteMissingSegments_LastSegmentCfg_TC1();
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {

        /* Register Schedule Info Listener and Do MHSI Satrt */
        mhsi_status = Test_MHSISchInfoListDefaultConfigAndStart(MHSI_CUNIT_LANGUAGE_PREF_1);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Tes_MHSISchInfoListAndStart, mhsi_status:[0x%x]", mhsi_status));


        if(mhsi_status == MHSI_API_STATUS_OK)
        {
            status = MHSI_API_STATUS_OK;
            /* Semaphore pend until post(post is done on MHSI_STOPPED Notification) */
            sem_wait (&mhsi_cunit_sem);
        }


    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("Common_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }

    if(g_segment_timed_out == true && g_schedule_failed == true)
    {
        TEST_PASS("=== PASSED: TIME OUT notification recieved===");

    }
    else
    {
        TEST_FAIL("=== FAILED: TIME OUT notification not recieved ===");
    }
    g_segment_timed_out = false;
    g_schedule_failed = false;
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));
    sleep(25);



 }

void SuiteMissingSegments_TestCase_LastSegment_StringMissing(void)
{

    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS                     status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS                   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;


    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_TestCase_LastSegment_StringMissing"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    /* Configure Mock MHC APIs */
    mhsi_cunit_status = SuiteMissingSegments_LastSegmentCfg_TC2();
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {

        /* Register Schedule Info Listener and Do MHSI Satrt */
        mhsi_status = Test_MHSISchInfoListDefaultConfigAndStart(MHSI_CUNIT_LANGUAGE_PREF_1);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Tes_MHSISchInfoListAndStart, mhsi_status:[0x%x]", mhsi_status));


        if(mhsi_status == MHSI_API_STATUS_OK)
        {
            status = MHSI_API_STATUS_OK;
            /* Semaphore pend until post(post is done on MHSI_STOPPED Notification) */
            sem_wait (&mhsi_cunit_sem);
        }


    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("Common_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }

    if(g_segment_timed_out == true && g_schedule_failed == true)
    {
        TEST_PASS("=== PASSED: TIME OUT notification recieved===");

    }
    else
    {
        TEST_FAIL("=== FAILED: TIME OUT notification not recieved ===");
    }
    g_segment_timed_out = false;
    g_schedule_failed = false;
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));
    sleep(25);


 }

void SuiteMissingSegments_TestCase_GroupDBMissing(void)
{

    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS                     status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS                   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;


    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_TestCase_GroupDBMissing"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    /* Configure Mock MHC APIs */
    mhsi_cunit_status = SuiteMissingSegments_GroupDBCfg();
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {

        /* Register Schedule Info Listener and Do MHSI Satrt */
        mhsi_status = Test_MHSISchInfoListDefaultConfigAndStart(MHSI_CUNIT_LANGUAGE_PREF_1);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Tes_MHSISchInfoListAndStart, mhsi_status:[0x%x]", mhsi_status));


        if(mhsi_status == MHSI_API_STATUS_OK)
        {
            status = MHSI_API_STATUS_OK;
            /* Semaphore pend until post(post is done on MHSI_STOPPED Notification) */
            sem_wait (&mhsi_cunit_sem);
        }


    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("Common_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }

    if(g_segment_timed_out == true && g_schedule_failed == true)
    {
        TEST_PASS("=== PASSED: TIME OUT notification recieved===");

    }
    else
    {
        TEST_FAIL("=== FAILED: TIME OUT notification not recieved ===");
    }
    g_segment_timed_out = false;
    g_schedule_failed = false;
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));
    sleep(25);


 }


/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite1,
 * Initialize MHSI Run Levels and MHSI Component.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUINT_SuiteMissingSegments(uint32_t suite_num)
{
	CU_ErrorCode	error_code;
	char			cunit_suite_no[10];

	static CU_TestInfo test_client[] =
	{
		{ "[SuiteMissingSegments]Test Case 1: First segment, event file timed out: ",SuiteMissingSegments_TestCase_FirstSegment_EventMissing},
        { "[SuiteMissingSegments]Test Case 2: First segment, string file timed out: ",SuiteMissingSegments_TestCase_FirstSegment_StringMissing},
        { "[SuiteMissingSegments]Test Case 3: Third segment, event file timed out: ",SuiteMissingSegments_TestCase_ThirdSegment_EventMissing},
        { "[SuiteMissingSegments]Test Case 4: Third segment, string file timed out: ",SuiteMissingSegments_TestCase_ThirdSegment_StringMissing},
        { "[SuiteMissingSegments]Test Case 5: Last segment, event file timed out: ",SuiteMissingSegments_TestCase_LastSegment_EventMissing},
        { "[SuiteMissingSegments]Test Case 6: Last segment, string file timed out: ",SuiteMissingSegments_TestCase_LastSegment_StringMissing},
        { "[SuiteMissingSegments]Test Case 7: group.db timed out: ",SuiteMissingSegments_TestCase_GroupDBMissing},

        CU_TEST_INFO_NULL
	};

	static CU_SuiteInfo suitemissingseg[] =
	{
			{ "CUNIT_MHSI_SuiteMissingSegments", SuiteMissingSegments_Init_Func, SuiteMissingSegments_CleanUp_Func, &test_client[0] },
			CU_SUITE_INFO_NULL
	};

	MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUINT_SuiteMissingSegments"));
	MHSI_CUNIT_LOG_FN_ENTRY();
	MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));

	error_code = CU_register_suites(suitemissingseg);
	MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
	MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

	MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
	MHSI_CUNIT_LOG_FN_EXIT(error_code);

	return (error_code);
}





