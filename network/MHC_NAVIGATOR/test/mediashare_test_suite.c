/*****************************************************************************
 *  File name : mediashare_test_suite.c
 *  Purpose   : This file contains function related to suites.
 *
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <string.h>

/* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "TestRun.h"

/* mediashare test */
#include "mediashare_test_internal.h"



/******************************************************************************
 *  Function Name : AddDLNATestSuite
 *****************************************************************************/
/*!
 *  \brief         This function will run suites and internally its
 *                  respective testcase.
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
PARAMBAG_BOOL AddMediashareTestSuite(PARAMBAG_ULONG n_suites, PARAMBAG_ULONG suite_from, PARAMBAG_ULONG suite_to)
{
    PARAMBAG_BOOL       return_status   =   PARAMBAG_FALSE;
    PARAMBAG_ULONG      suite_loop;
    CU_ErrorCode        error;

    TEST_DBG_FN_ENTRY();
    TEST_DBG_INFO(("[ n_suites:suite_from:suite_to ]=[ %d:%d:%d ]", n_suites, suite_from, suite_to));

    for (suite_loop = suite_from; suite_loop <= suite_to; suite_loop++)
    {
        TEST_DBG_INFO(("[ n_suites:suite_from:suite_to ]=[ %d:%d:%d ]", n_suites, suite_from, suite_to));
        switch(suite_loop)
        {
            case 1:
                error = CUNIT_Mediashare_Suite1(suite_loop);
                break;
            case 2:
                error = CUNIT_Mediashare_Suite2(suite_loop);
                break;
            default:
                break;
        }


        if(error != CUE_SUCCESS)
        {
            return_status = PARAMBAG_FALSE;
        }
        else
        {
            return_status = PARAMBAG_TRUE;
        }
    }

    TEST_DBG_INFO(("Mediashare_BOOLean return_status:[%d]", return_status));
    TEST_DBG_FN_EXIT();

    return (return_status);
}


