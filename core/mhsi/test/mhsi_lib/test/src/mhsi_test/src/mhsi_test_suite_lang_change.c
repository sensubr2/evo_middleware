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
 * MHSI_CUNIT_SuiteLanguageChange,
 * Suit init for Language changes .
 *----------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_SuiteLanguageChange(uint32_t suite_num)
{
    CU_ErrorCode    error_code;
    char            cunit_suite_no[10];

    static CU_TestInfo test_client[] = {
            { "[SuiteLanguageChange]: "
                "Language Changed to Hindi after Initial Schedule Completed",
                MHSI_CUNIT_TestCase_SwitchLanguage },

            { "[SuiteLanguageChange]: "
              "Language changed to Hindi while initial acquisition for Lang"
              " English ongoing",
                MHSI_CUNIT_TestCase_ImmediateLanguageChange },
            CU_TEST_INFO_NULL
                                };

    static CU_SuiteInfo suite1[] = {
            { "SuiteLanguageChange",
                SuiteInit_Init_Func,
                SuiteInit_CleanUp_Func,
                &test_client[0] },
            CU_SUITE_INFO_NULL
                            };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_SuiteLanguageChange"));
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
 * MHSI_CUNIT_TestCase_SwitchLanguage,
 * Starting the collection.
 *------------------------------------------------------------------------------
*/
void MHSI_CUNIT_TestCase_SwitchLanguage(void)
{
    MHSI_API_STATUS     mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_TestCase_SwitchLanguage"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_status = TEST_SUITE_API_ChangeLanguageFromSuitLangSwitch("hin");

    if(mhsi_status == MHSI_API_STATUS_OK)
    {
        TEST_PASS("=== PASSED:SuiteLanguageChange ===");
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MHSI_CUNIT_LANG_CHANGE Failed,"
                    " --ERR-- mhsi_status:[0x%x]", mhsi_status));
        TEST_FAIL("=== FAILED:SuiteLanguageChange===");
    }
}

/*------------------------------------------------------------------------------
 * MHSI_CUNIT_TestCase_ImmediateLanguageChange,
 * Starting the collection.
 *------------------------------------------------------------------------------
*/
void MHSI_CUNIT_TestCase_ImmediateLanguageChange(void)
{
    MHSI_API_STATUS     mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_TestCase_ImmediateLanguageChange"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_status = TEST_SUITE_API_SwitchLanguageOnFirstSegmentUpdate("hin");

    if(mhsi_status == MHSI_API_STATUS_OK)
    {
        TEST_PASS("=== PASSED:ImmediateLanguageChange ===");
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("ImmediateLanguageChange Failed,"
                " --ERR-- mhsi_status:[0x%x]", mhsi_status));
        TEST_FAIL("=== FAILED:ImmediateLanguageChange===");
    }
}
