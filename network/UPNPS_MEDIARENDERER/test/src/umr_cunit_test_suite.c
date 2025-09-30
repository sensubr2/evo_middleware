/*****************************************************************************
 *	File name : umr_test_suite.c
 *	Purpose	  : This file contains function related to suites.
 *
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <string.h>

/* C-Unit */
#include "CUnit.h"
#include "TestRun.h"

/* umr test */
#include "umr_test_internal.h"
#include "system_common.h"



/******************************************************************************
 *  Function Name : AddUmrTestSuite
 *****************************************************************************/
 /*!
 *  \brief         This function will run suites and internally its
 *					respective testcase.
 *
 *  \param[in]     n_suites - total suites required. Parameter not used(for future use only)
 *  \param[in]     suite_from - to run suites from the suite specifed
 *  \param[in]     suite_to - to run suites till the number specified
 *  \return        BOOLEAN TRUE OR FALSE as a result of suite and testcase initilization.
 *
 *  \pre
 *
 *  \post
 *****************************************************************************/
bool AddUmrTestSuite(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to)
{
    bool                return_status 	= 	false;
    uint32_t            suite_loop;
    CU_ErrorCode        error;

    TEST_DBG_FN_ENTRY();
    TEST_DBG_INFO(("[ n_suites:suite_from:suite_to ]=[ %d:%d:%d ]", n_suites, suite_from, suite_to));

    for (suite_loop = suite_from; suite_loop <= suite_to; suite_loop++)
    {
        TEST_DBG_INFO(("[ n_suites:suite_from:suite_to ]=[ %d:%d:%d ]", n_suites, suite_from, suite_to));
        switch(suite_loop)
        {
            case 1:
                    error = CUNIT_UMR_Suite1(suite_loop);
                    break;

            default:
                    break;
        }


        if(error != CUE_SUCCESS)
        {
            return_status = false;
        }
        else
        {
            return_status = true;
        }
    }

    TEST_DBG_INFO(("umr_BOOLean return_status:[%d]", return_status));
    TEST_DBG_FN_EXIT();

    return (return_status);
}


