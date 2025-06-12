#include "avcu_test_common.h"
#include "avcu_test_suites.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include "diag.h"
#include "diag_log.h"
#include <CUnit.h>

AVCU_TEST_DEFINE_LOGGING_ID

static void avcuTest_addAllSuites(void);
static bool run_legacy = true;

int avcuTestMain (int argc, char* argv[]) {
    int noOfTestFail = 0;

    DIAG_DECLARE_FUNCTION("avcuTestMain");
    if (CU_initialize_registry() != CUE_SUCCESS) return -1;

    if((argc > 1) && (strcmp(argv[1], "NO_LEGACY") == 0))
    {
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Not running legacy test, only running server and client tests"));
        run_legacy = false;
    }


    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Adding all Suites"));
    avcuTest_addAllSuites();

    /* Run all tests using the automated interface */
    CU_set_output_filename("/NDS/avcu_server_tests");
    CU_automated_run_tests();

    noOfTestFail = CU_get_number_of_tests_failed();/* get number of failed tests BEFORE cleaning the registry */
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("\n"));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("************************************************************\n"));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("*********** AVCU TEST(S) FAILED %d out of %d ****************\n", noOfTestFail, CU_get_number_of_tests_run()));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("************************************************************\n"));

    CU_cleanup_registry();
    return noOfTestFail;
}
/*===========================================================================*/
static void avcuTest_addAllSuites(void)
{
    /* register tests suites */

    /* Init AVCU */
    AVCU_TEST_addSuite_0("AVCU Init", 1, 0);

    /* ??? */
    AVCU_TEST_addSuite_1("AVCU Session", -1 /* All tests */);

    AVCU_TEST_addSuite_2("AVCU Client", -1);

    AVCU_TEST_addSuite_3("AVCU EOS", -1);

    AVCU_TEST_addSuite_4("AVCU SEEK", -1);

    AVCU_TEST_addSuite_cdm("CDMTest", -1);

    /* Term AVCU */
    AVCU_TEST_addSuite_0("AVCU Term", 1, 1);

    if(run_legacy)
    {
        AVCU_TEST_addSuite_legacy("LegacyTest", -1);
    }

    return;
}
