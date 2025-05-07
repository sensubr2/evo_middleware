/*****************************************************************************
 *  File name : mhsi_test_common_interface.c
 *  Purpose   : This file contains common functions related suites
 *              and testcases.
 *
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <string.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemalarm.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "memman.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemstring.h"

/* mhsi */
#include "apimhsi.h"
#include "mhsi_log.h"
#include "mhsi_internal.h"

/* C-Init */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* mhsi_test */

#include "mhsi_test_internal.h"

/* MHC include */
#include "apimhc.h"
#include "mcm_common.h"
#include "system_common.h"
#include "sfm_api.h"
#include "sfm_api_session.h"
#include "sfm_api_mpeg.h"
#include "mock_test.h"

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIStateChangeCallback
 *
 * Brief         : This is a function pointer to be registered with MHSI to
 *                  update the state of MHSI to middleware. Based on the current
 *                  state action will be taken. and semaphore will be release
 *                  here for synchronization on successfull operation.
 *
 * Param[in]     : mhsi_api_state - This is MHSI_API_STATE, for the successfull
 *                  operations semaphore will be released.
 * Post          : MHSI Component state will be changed appropriately.
 *------------------------------------------------------------------------------------
 */
void Test_MHSIStateChangeCallback(MHSI_API_STATE mhsi_api_state)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIStateChangeCallback"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("mhsi_api_state:[%d]", mhsi_api_state));


    switch(mhsi_api_state)
    {
        case MHSI_API_STATE_STOPPED:
        {
            MHSI_CUNIT_LOG_INFO(("MHSI_API_STATE_STOPPED"));
            TEST_SUITE_API_StateChangedToStop( );
        }
            break;

        case MHSI_API_STATE_SUSPENDED:
        {
            MHSI_CUNIT_LOG_INFO(("MHSI_API_STATE_SUSPENDED"));
        }
            break;

        case MHSI_API_STATE_RUNNING:
        {
            MHSI_CUNIT_LOG_INFO(("MHSI_API_STATE_RUNNING"));
        }
            break;

        default:
        {
            MHSI_CUNIT_LOG_INFO(("DEFAULT CASE"));
        }
            break;
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}


void Test_MHSIScheduleUpdateTypeListener(MHSI_API_SCHEDULE_UPDATE_TYPE_NOTIFICATION update_type_notification)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIScheduleInfoListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (update_type_notification == MHSI_API_SCHEDULE_UPDATE_TYPE_NOTIFICATION_FULL_UPDATE)
    {
        MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_UPDATE_TYPE_NOTIFICATION_FULL_UPDATE"));
    }
    else if (update_type_notification == MHSI_API_SCHEDULE_UPDATE_TYPE_NOTIFICATION_PARTIAL_UPDATE)
    {
        MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_UPDATE_TYPE_NOTIFICATION_PARTIAL_UPDATE"));
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("Update Tye Not Valid"));
    }
    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIScheduleInfoListener
 *
 * Brief         : the schedule info listener, listener will be called when the
 *                  schedule info is getting changed.
 *------------------------------------------------------------------------------------
 */
void Test_MHSIScheduleInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                    MHSI_API_SCHEDULE_INFO* schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIScheduleInfoListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(schedule_info_notification)
    {
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END"));
            break;

        default:
            MHSI_CUNIT_LOG_INFO(("DEFAULT CASE"));
            break;
    }

	TEST_SUITE_API_UpdateScheduleInfo( schedule_info, schedule_info_notification );

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIServiceAcquisitionListener
 *
 * Brief         : the service acquisition info listener, listener will be called when the
 *                  service DB is getting changed.
 *------------------------------------------------------------------------------------*/
void Test_MHSIServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                    MHSI_API_SERVICE_ACQUISITION_INFO *svc_acquisition_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIServiceAcquisitionListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(service_acquisition_notification)
    {
        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED"));
            MHSI_CUNIT_LOG_INFO(("Version Number: 0x%x", svc_acquisition_info->version_number));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_FAILED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_FAILED"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_DELETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_DELETED"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_TIME_OUT:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_TIME_OUT"));
            break;

        default:
            MHSI_CUNIT_LOG_INFO(("DEFAULT CASE"));
            break;
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

/*------------------------------------------------------------------------------------
 * Function Name : Suite1_TestcaseInitCfg
 *
 * Brief         : This function configures the mhc mock APIs.
 *
 * Param[in]     :
 *
 * Post          : mch mock APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Suite1_TestcaseInitCfg()
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite1_TestcaseInitCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);
}

/*------------------------------------------------------------------------------------
 * Function Name : Suite1_TestcaseTermCfg
 *
 * Brief         : This function configures the mhc mock APIs.
 *
 * Param[in]     :
 *
 * Post          : mch mock APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Suite1_TestcaseTermCfg(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite1_TestcaseTermCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIRunLevelRequestAndInit
 *
 * Brief         : This function sets the Run Level of MHSI and Initialises MHSI.
 *
 * Param[in]     : NONE
 *
 * Post          : MHSI will be initialised
 *------------------------------------------------------------------------------------
*/
MHSI_API_STATUS Test_MHSIRunLevelRequestAndInit()
{
    MHSI_API_STATUS     mhsi_status = MHSI_API_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIRunLevelRequestAndInit"));
    MHSI_CUNIT_LOG_FN_ENTRY();

	mhsi_status = MHC_MOCK_SECTION_InitializeSectionList();
	TEST_ASSERT_EQUAL(mhsi_status, MHC_API_STATUS_OK);

/* {{{ MHC and SFM Initialization */
	mhsi_status = MHC_RunLevelRequest(MHC_RUN_LEVEL_INITIALISE, 0);
	TEST_ASSERT_EQUAL(mhsi_status, MHC_API_STATUS_OK);

	mhsi_status = MHC_MOCK_SFM_THREAD_Init ( );
	TEST_ASSERT_EQUAL(mhsi_status, MHC_INT_STATUS_OK);

	mhsi_status = MHC_RunLevelRequest(MHC_RUN_LEVEL_PREPARE, 0);
	TEST_ASSERT_EQUAL(mhsi_status, MHC_API_STATUS_OK);

	mhsi_status = MHC_RunLevelRequest(MHC_RUN_LEVEL_ACTIVE, 0);
	TEST_ASSERT_EQUAL(mhsi_status, MHC_API_STATUS_OK);
/* }}} */

/* {{{ MHSI Initialization */
	mhsi_status = MHSI_API_RunLevelRequest ( MHSI_API_RUN_LEVEL_INITIALISE , NULL );
	TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
	MHSI_CUNIT_LOG_INFO(("MHSI_API_RunLevelRequest, init, mhsi_status:[0x%x]", mhsi_status));

	mhsi_status = MHSI_API_ConfigureAcquisitionInfo(NULL);
	TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_UNINTIALIZED);

	mhsi_status = MHSI_API_RunLevelRequest(MHSI_API_RUN_LEVEL_PREPARE, 0);
	TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
	MHSI_CUNIT_LOG_INFO(("MHSI_API_RunLevelRequest, prepare, mhsi_status:[0x%x]", mhsi_status));

	mhsi_status = MHSI_API_ConfigureAcquisitionInfo(NULL);
	TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_UNINTIALIZED);

	mhsi_status = MHSI_API_RunLevelRequest(MHSI_API_RUN_LEVEL_ACTIVE, 0);
	TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
	MHSI_CUNIT_LOG_INFO(("MHSI_API_RunLevelRequest, active, mhsi_status:[0x%x]", mhsi_status));

	mhsi_status = MHSI_API_Init(Test_MHSIStateChangeCallback);
	TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
	MHSI_CUNIT_LOG_INFO(("MHSI_API_Init, mhsi_status:[0x%x]", mhsi_status));
/* }}} */

/* {{{ MHSI CALLBACK Initialization */
    mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                                Test_MHSIScheduleInfoListener,
                                MHSI_API_SCHEDULE_INFO_TYPE_EVENT);

    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));


    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    mhsi_status = MHSI_API_RegisterServiceAcquisitionListener(
                            Test_MHSIServiceAcquisitionListener );
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterServiceAcquisitionListener, mhsi_status:[0x%x]", mhsi_status));

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
/* }}} */
    mhsi_status = MHSI_API_RegisterScheduleUpdateTypeListener(
                            Test_MHSIScheduleUpdateTypeListener);

    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterScheduleUpdateTypeListener, mhsi_status:[0x%x]", mhsi_status));

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

/* {{{ Service Lineup */
    mhsi_status = TEST_SUITE_API_ServiceLineup( );

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
/* }}} */
    MHSI_CUNIT_LOG_FN_EXIT(mhsi_status);

    return(mhsi_status);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIRunLevelShutdown
 *
 * Brief         : This function sets the Run Level of MHSI and Initialises MHSI.
 *
 * Param[in]     : NONE
 *
 * Post          : MHSI will be initialised
 *------------------------------------------------------------------------------------
*/
MHSI_API_STATUS Test_MHSIRunLevelShutdown(void)
{
    MHSI_API_STATUS     mhsi_status = MHSI_API_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIRunLevelShutdown"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_CUNIT_LOG_FN_EXIT(mhsi_status);

    return(mhsi_status);
}

