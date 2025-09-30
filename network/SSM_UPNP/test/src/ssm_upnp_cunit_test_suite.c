/*****************************************************************************
 *	File name : ssm_upnp_test_suite.c
 *	Purpose	  : This file contains function related to suites.
 *
 *
 *****************************************************************************/

/* ANSI */
#include <string.h>

/* C-Unit */
#include "CUnit.h"
#include "TestRun.h"

/* ssm_upnp test */
#include "ssm_upnp_test_internal.h"
#include "system_common.h"



/******************************************************************************
 *  Function Name : AddSsmUpnpTestSuite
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
bool AddSsmUpnpTestSuite(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to)
{
    bool                return_status 	= 	false;
    uint32_t            suite_loop;
    CU_ErrorCode        error = CUE_SUCCESS;

    SSM_UPNP_TEST_DBG_FN_ENTRY("AddSsmUpnpTestSuite");
    SSM_UPNP_TEST_DBG_INFO(("[ n_suites:suite_from:suite_to ]=[ %d:%d:%d ]", n_suites, suite_from, suite_to));

    for (suite_loop = suite_from; suite_loop <= suite_to; suite_loop++)
    {
        SSM_UPNP_TEST_DBG_INFO(("[ n_suites:suite_from:suite_to ]=[ %d:%d:%d ]", n_suites, suite_from, suite_to));
        switch(suite_loop)
        {
			case 1:
                    error = CUNIT_Ssm_Upnp_Suite1(suite_loop);
                    break;
            case 2:
                    error = CUNIT_Ssm_Upnp_Suite2(suite_loop);
                    break;
            case 3:
                    error = CUNIT_Ssm_Upnp_Suite3(suite_loop);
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

    SSM_UPNP_TEST_DBG_INFO(("ssm_upnp_BOOLean return_status:[%d]", return_status));
    SSM_UPNP_TEST_DBG_FN_EXIT(0);

    return (return_status);
}


