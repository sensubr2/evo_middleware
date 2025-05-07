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
#if 0
                error = MHSI_CUNIT_SuiteQuery(suite_loop);
#elif 0
                error = MHSI_CUINT_SuiteMissingSegments(suite_loop);
#elif 0
                error = MHSI_CUNIT_Suite4_SinglePath(suite_loop);
#endif
            }
            break;

            case 3:
                sleep(5);

                /*
                    Do not change the order of the tests.
                    Any new test suites can be added in between
                    MHSI_CUNIT_Suite_UpdatesAndPartition and MHSI_CUNIT_Suite_ServiceInformation.
                */

                /******************* Interface validation suites ********************/

      //            error |= MHSI_CUNIT_Suite_AppContainerAcquisitionAlaram(suite_loop);

                /******************* XSI service key related suites ********************/

     //             error |= MHSI_CUNIT_Suite_XsiServiceKey(suite_loop);

                /******************* Service info suites ********************/

      //            error |= MHSI_CUNIT_SuiteRel_Search_AlternateEvents(suite_loop);

                    error |= MHSI_CUNIT_Suite_ShowEventList(suite_loop);
      //+           error |= MHSI_CUNIT_Suite_DepndcyNotfcn(suite_loop);

      //            error |= MHSI_CUNIT_Suite_ServiceList(suite_loop);

      //            error |= MHSI_CUNIT_Suite_Test_SercviceGroupList(suite_loop);

                /******************* Event info suites ********************/

      //            error |= MHSI_CUNIT_Suite_PartialEventList(suite_loop);

                    error |= MHSI_CUNIT_Suite4_DualPath(suite_loop);    /* this and the below suite are mutually exclusive*/

      //            error |= MHSI_CUNIT_SuiteRelSearch(suite_loop);

      //            error |= MHSI_CUNIT_Suite_Test_PriceInfo(suite_loop);

                /******************* Update suites ********************/

      //            error |= MHSI_CUNIT_Suite_LanguageChange(suite_loop);

      //            error |= MHSI_CUNIT_Suite_DynamicConfig(suite_loop);

       //           error |= MHSI_CUNIT_Suite_PartialUpdates(suite_loop);


                /******************* Search suites ********************/

     //+            error |= MHSI_CUNIT_Suite_RelSearch_AZ(suite_loop); /* takes a long time to run.
                                                                      /* should be run in case any changes affect search */

     //             error |= MHSI_CUNIT_Suite_RelSearch_AZAdult(suite_loop);

     //             error |= MHSI_CUNIT_Suite_Miscellaneous(suite_loop);


                /******************* Deprecated suites ********************/

      //            error |= MHSI_CUNIT_Suite_ServiceInformation(suite_loop);

      //            error |= MHSI_CUNIT_Suite_UpdatesAndPartition(suite_loop);

      //            error |= MHSI_CUNIT_Suite_Partition(suite_loop);

      //            error |= MHSI_CUNIT_Suite_ConfigAcqusition(suite_loop);

      //            error |= MHSI_CUNIT_Suite_SeriesInfo(suite_loop);

      //+           error |= MHSI_CUNIT_Suite_TestBBUpd(suite_loop);

                /****************** Termination Suite *****************/
                error |= MHSI_CUNIT_SuiteTerm(suite_loop);
                (void)sleep(5);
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
