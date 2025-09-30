/*****************************************************************************
 *. File name : umr_test.c
 *. Purpose   : This file contains DLNA Cunit  related functions and
 *              registering for Cunit.
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <string.h>

/* C-Unit */
#include "CUnit.h"
#include "TestRun.h"

/* UMR test */
#include "umr_test_internal.h"


#define CU_AUTOMATED						(1) /* for CUNIT automation for xml report */
#define TEST_UMR_NUM_SUITES			(0)	/* currently not used, for future use */
#define TEST_UMR_SUITE_FROM			(1) /* suite start */
#define TEST_UMR_SUITE_TO			    (1) /* suite end */

    /*void main()
    {
            UMR_CUNIT_InitApplication(TEST_UMR_NUM_SUITES,TEST_UMR_SUITE_FROM,TEST_UMR_SUITE_TO);
    }*/


/******************************************************************************
 *  Function Name : UMR_Set_Result_Format
 *****************************************************************************/
 /*!
 *  \brief        : To ouput to the file in case of automated and
 *					in basic  to set  the mode.
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
void UMR_Set_Result_Format(uint8_t * test_suite_no)
{
    uint8_t cunit_results_file[50];
    uint16_t time_get;

#ifdef CU_AUTOMATED
    snprintf(cunit_results_file, sizeof(cunit_results_file), "/NDS/bin/%s", test_suite_no);
    CU_set_output_filename(cunit_results_file);
#else if CU_BASIC
    CU_basic_set_mode( CU_BRM_VERBOSE );
#endif
}

/******************************************************************************
 *  Function Name : Umr_Run_Tests
 *****************************************************************************/
 /*!
 *  \brief        : To run testcase and output the result in the form of file
 *					or console for either automated or basic
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
void Umr_Run_Tests()
{
#ifdef CU_AUTOMATED
    CU_automated_run_tests();       /* runs the registered suites and tests */
    (void) CU_list_tests_to_file(); /* generates the test list XML file */
#else if CU_BASIC
    CU_basic_run_tests();
#endif
}

/* NOTE: This funtion needs to be triggered for the UMR C-Unit testing. */
void umr_testases_init(void)
{
    printf("umr_testases_init: entry\n");
    UMR_CUNIT_InitApplication(1, 1, 1);
}

/******************************************************************************
 *  Function Name : UMR_CUNIT_InitApplication
 *****************************************************************************/
 /*!
 *  \brief     	This would  Register the cunit and intialise the suites and
 *				internally its respective testcase.Finally makes a call for
 *				running all testcase.
 *
 *  \param[in]
 *  \param[in]
 *
 *  \return
 *
 *****************************************************************************/
void UMR_CUNIT_InitApplication(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to)
{
	TEST_DBG_FN_ENTRY();
    printf("UMR_CUNIT_InitApplication: entry\n");

    if (CUE_SUCCESS != CU_initialize_registry())
    {
        printf("UMR_CUNIT_InitApplication: CU_initialize_registry: error\n");
    	TEST_DBG_ERROR(("Failed to initialise CUnit registry"));
    }
    else if (true!= AddUmrTestSuite(n_suites, suite_from, suite_to))
    {
        printf("UMR_CUNIT_InitApplication: Failed to initialise CUnit suites\n");
    	TEST_DBG_ERROR(("Failed to initialise CUnit suites"));
    }
    else
    {
        printf("UMR_CUNIT_InitApplication: Umr_Run_Tests\n");
        Umr_Run_Tests();

        if (false== CU_get_number_of_tests_failed())
        {
            printf("UMR_CUNIT_InitApplication: CU_get_number_of_tests_failed - false\n");
        	/*TEST_DBG_INFO(("----------------- CI_CHECKPOINT TESTS PASSED BY CUNIT -----------------"));*/
        }
        else
        {
            printf("UMR_CUNIT_InitApplication: CU_get_number_of_tests_failed - true\n");
        	/*TEST_DBG_INFO(("----------------- CI_CHECKPOINT TESTS FAILED BY CUNIT -----------------"));*/
        }

		TEST_DBG_INFO(("\n"));
		TEST_DBG_INFO(("------------------------- UMR API's CUNIT RESULTS -------------------------"));
		TEST_DBG_INFO(("		Number of suites run:-------[ %d ]", CU_get_number_of_suites_run()));
		TEST_DBG_INFO(("		Number of suites failed:----[ %d ]", CU_get_number_of_suites_failed()));
		TEST_DBG_INFO(("		Number of tests run:--------[ %d ]", CU_get_number_of_tests_run()));
		TEST_DBG_INFO(("		Number of tests failed:-----[ %d ]", CU_get_number_of_tests_failed()));
		TEST_DBG_INFO(("		Number of Asserts:----------[ %d ]", CU_get_number_of_asserts()));
		TEST_DBG_INFO(("		Number of AssertsFailed:----[ %d ]", CU_get_number_of_failures()));
		TEST_DBG_INFO(("		Number of FailureRecords:---[ %d ]", CU_get_number_of_failure_records()));
		TEST_DBG_INFO(("-------------------------------------------------------------------------------\n"));


		/* The active test registry is freed, including all stored suites and
		 * associated tests. The most recent stored test results are also cleared.
		 */
        CU_cleanup_registry();
    }

    printf("UMR_CUNIT_InitApplication: exit\n");

    TEST_DBG_FN_EXIT();
}



