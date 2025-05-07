/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : systemtime_test_main.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      : Test cases related to STB time.
*
******************************************************************************/
#include <sys/stat.h>

#include <Automated.h>
#include <stdint.h>
#include "stdbool.h"
#include "system_common.h"
#include "systemtime.h"

/*===========================================================================*/
/**
 * \brief main
 *        Kicks off the CUnit tests.
 *        Calls the appropriate tests to run.
 *        Either one or multiple tests may be run.
 */
/*===========================================================================*/
int systemtime_test_main()
{
    CU_pSuite pSuite_systemtime_tests = NULL; /* Test Suite for SYSTEMTIME code */
    int ret;

    /* initialize the CUnit test registry */
    if (CU_initialize_registry() == CUE_SUCCESS)
    {
        pSuite_systemtime_tests = CU_add_suite("Tests for the SYSTEMTIME library",
                                               NULL,
                                               NULL);
        if (pSuite_systemtime_tests != NULL)
        {
            /* Add tests to the test suites */
            if((add_system_time_tests(pSuite_systemtime_tests) == SYSTEMTIME_STATUS_OK))
            {
                CU_set_output_filename("/NDS/bin/systemtime");

#ifdef CUNIT_USE_BASIC
    CU_basic_run_tests(); /* Run all tests using the automated interface */
#else /* CUNIT_USE_BASIC */

                CU_automated_run_tests();

                (void)CU_list_tests_to_file();
#endif
                CU_cleanup_registry();
            }
            else
            {
                CU_cleanup_registry();
            }
        }
        else
        {
           CU_cleanup_registry();
        }
    }

    ret = (int)CU_get_number_of_failures();

    return ret;
}

