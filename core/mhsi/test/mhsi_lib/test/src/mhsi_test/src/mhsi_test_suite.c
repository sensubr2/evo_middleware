/*****************************************************************************
 *	File name : mhsi_test_suite.c
 *	Purpose	  : This file contains function related to suites.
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

/* mhsi and mhc */
#include "apimhsi.h"
#include "apimhc.h"

/* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "TestRun.h"

/* mhsi test */
#include "mhsi_test_internal.h"


/******************************************************************************
 *  Function Name : MHSI_CUNIT_AddTestSuite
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
bool MHSI_CUNIT_AddTestSuite(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to)
{
    bool            return_status = false;
    uint32_t        suite_loop;
    CU_ErrorCode    error = CUE_SUCCESS;


    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_AddTestSuite"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("[ n_suites:suite_from:suite_to ]=[ %d:%d:%d ]",
                            n_suites, suite_from, suite_to));

    for (suite_loop = suite_from; suite_loop <= suite_to; suite_loop++)
    {
        MHSI_CUNIT_LOG_INFO(("[ n_suites:suite_loop:suite_to ]=[ %d:%d:%d ]",
                            n_suites, suite_loop, suite_to));
        switch(suite_loop)
        {
            case 1:
            {
                error = MHSI_CUNIT_SuiteInit(suite_loop);
            }
            break;

            case 2:
            {
                error = MHSI_CUNIT_ScheduleAquisition( suite_loop );
            }
            break;

            case 3:
            {
                //error = MHSI_CUNIT_SuiteLanguageChange( suite_loop );
            }
                break;

            case 4:
            {
                //error = MHSI_CUNIT_UpdateDBFiles( suite_loop );
            }
                break;
            case 5:
            {
                error = MHSI_CUNIT_UpdateNewScheuleFiles( suite_loop );
            }
            break;
            default:
            {
                MHSI_CUNIT_LOG_INFO(("default case"));
            }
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

    MHSI_CUNIT_LOG_INFO(("boolean return_status:[%d]", return_status));
    MHSI_CUNIT_LOG_FN_EXIT(return_status);

    return (return_status);
}


/* mhsi_test_suite.c */
