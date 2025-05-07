/*******************************************************************************
 *  File name : mhsi_test_suite_misc.c
 *  Purpose   : This file contains Miscellenous test cases not related to any
 *              Specific use case, general error handling test cases etc.
 *
 ******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>

/* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"

#include "apimhsi.h"
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_test_internal.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_log.h"
#include "mhsi_cc_iftoqc.h"
#include "dbengine_api.h"
#include "mhsi_qc_internal.h"

/* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "semaphore.h"

/* mock */
#include "mhc_mock_internal.h"
#include "mhc_mock_config.h"

/* helpers */
#include "mhsi_test_bb.h"

/* MH.SI database location */
#define TEST_MHSI_APP_ACQ_DB_PATH                   ("/NDS/test/upc_db/alternative/")
/* PID value to configure before starting MH.SI */
#define TEST_MHSI_PID                               (141U)
/* Schedule depth to acquire */
#define TEST_MHSI_SCHEDULE_DEPTH                    (168U)

#define TEST_MHSI_APP_ACQ_RAM_SIZE_DEFAULT          (20800U)
#define TEST_MHSI_APP_ACQ_RAM_PATH                  ("/NDS/MHSI/")
#define TEST_MHSI_APP_ACQ_MAX_SEG                   (255U)

/* Maximum delay for the MHC_API_EVENT_SESSION_AC_ACQUIRED event - means don't send it at all */
#define TEST_MHSI_MAX_DELAY                         (0xFFFFFFFFu)

/* MHSI storage info configured before acquisition starts */
static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_depth_info[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_APP_ACQ_RAM_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_APP_ACQ_RAM_PATH,
      TEST_MHSI_APP_ACQ_MAX_SEG
    }
};
static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_acquisition_info =
{
    1U,
    &f_mhsi_depth_info[0]
};

static MHSI_API_STATE f_test_mhsi_expected_state = MHSI_API_STATE_UNDEF;
/* Semaphore to verify state change notification */
static sem_t                                     f_test_mhsi_state_change_sem;

/* Last received service acquisition status */
static MHSI_API_SERVICE_ACQUISITION_NOTIFICATION f_test_mhsi_service_status;

/* Last received schedule acquisition status */
static MHSI_API_SCHEDULE_INFO_NOTIFICATION       f_test_mhsi_schedule_status;

/* Semaphore to signal completion of schedule acquisition */
static sem_t                                     f_test_mhsi_schedule_sem;

void Test_mhsi_Miscellaneous_StateChangeCallback(MHSI_API_STATE mhsi_api_state);
static MHSI_CUNIT_STATUS Test_mhsi_misc_ResumeCfg(MHC_API_STATUS mhc_expected_status);
static int Test_mhsi_Miscellaneous_WaitForResponse(sem_t *p_sem,
                                                 int    timeout);
static void Test_mhsi_Miscellaneous_ServiceAcquisitionListener(
                MHSI_API_SERVICE_ACQUISITION_NOTIFICATION  service_acquisition_notification,
                MHSI_API_SERVICE_ACQUISITION_INFO         *p_service_acquisition_info);

static void Test_mhsi_Miscellaneous_ScheduleInfoListener(
                MHSI_API_SCHEDULE_INFO_NOTIFICATION  schedule_info_notification,
                MHSI_API_SCHEDULE_INFO              *p_schedule_info);
static void Test_mhsi_Miscellaneous_ConfigureAcquisition(void);
/* static void Test_mhsi_Miscellaneous_CreateSessionCfg(uint32_t ac_acquire_delay); */
static void Test_mhsi_Miscellaneous_TestCase_DoTest(MHC_API_STATUS expected_mhc_status_on_resume, 
                                                    MHSI_API_STATE mhsi_expected_state);
static void Test_mhsi_Miscellaneous_TestCase_SuspendResume(void);
static void Test_mhsi_Miscellaneous_TestCase_SuspendFailedMHCResume(void);
static void Test_mhsi_Miscellaneous_TestCase_Term(void);
static int Suite_misc_CommonInitFunc(void);
static int Suite_misc_CommonCleanUpFunc(void);
CU_ErrorCode MHSI_CUNIT_Suite_Miscellaneous(uint32_t suite_num);


void Test_mhsi_Miscellaneous_StateChangeCallback(MHSI_API_STATE mhsi_api_state)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Miscellaneous_StateChangeCallback"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("mhsi_api_state:[%d], expected state: [%d]", mhsi_api_state, f_test_mhsi_expected_state));

    if (f_test_mhsi_expected_state == mhsi_api_state)
    {
        (void)sem_post(&f_test_mhsi_state_change_sem);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

static MHSI_CUNIT_STATUS Test_mhsi_misc_ResumeCfg(MHC_API_STATUS mhc_expected_status)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_SESSION_RESUMESESSION_CFG_PARAMS resume_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_misc_ResumeCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    resume_params.num_ev_args = 1U;
    resume_params.tc_listener = NULL;

    resume_params.rs_ev_cfg[0].ret_val = mhc_expected_status;
    resume_params.rs_ev_cfg[0].event_id = MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS;
    resume_params.rs_ev_cfg[0].delay_in_ms = 15U;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_SESSION_RESUMESESSION_CFG, &resume_params, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
    return status;
}
/* Wait on the specified semaphore for the specifed time period. */
static int Test_mhsi_Miscellaneous_WaitForResponse(sem_t *p_sem,
                                                 int    timeout)
{
    struct timespec ts;
    int             rv = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Miscellaneous_WaitForResponse"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
    {
        MHSI_CUNIT_LOG_ERR(("clock_gettime() FAILED"));
    }
    else
    {
        ts.tv_sec += timeout;
        if (sem_timedwait(p_sem, &ts) == 0)
        {
            rv = 0;
        }
        else
        {
            MHSI_CUNIT_LOG_ERR(("sem_timedwait() FAILED"));
        }
    }

    MHSI_CUNIT_LOG_FN_EXIT(rv);
    return rv;
}

/* Service acquisition info listener callback function */
static void Test_mhsi_Miscellaneous_ServiceAcquisitionListener(
                MHSI_API_SERVICE_ACQUISITION_NOTIFICATION  service_acquisition_notification,
                MHSI_API_SERVICE_ACQUISITION_INFO         *p_service_acquisition_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Miscellaneous_ServiceAcquisitionListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_test_mhsi_service_status = service_acquisition_notification;

    switch (service_acquisition_notification)
    {
        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_DELETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_DELETED"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_TIME_OUT:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_TIME_OUT"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_FAILED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_FAILED"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END"));
            break;

        default:
            MHSI_CUNIT_LOG_INFO(("default case"));
            break;
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

/* Schedule info listener callback function */
static void Test_mhsi_Miscellaneous_ScheduleInfoListener(
                MHSI_API_SCHEDULE_INFO_NOTIFICATION  schedule_info_notification,
                MHSI_API_SCHEDULE_INFO              *p_schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Miscellaneous_ScheduleInfoListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_test_mhsi_schedule_status = schedule_info_notification;

    switch (schedule_info_notification)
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
            sem_post(&f_test_mhsi_schedule_sem);
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED:
            MHSI_CUNIT_LOG_ERR(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE:
            MHSI_CUNIT_LOG_ERR(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END"));
            break;

        default:
            MHSI_CUNIT_LOG_INFO(("default case"));
            break;
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

/* Configure MH.SI acquisition parameters */
static void Test_mhsi_Miscellaneous_ConfigureAcquisition(void)
{
    MHSI_API_STATUS             mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_ACQUISITION_CONFIG acquisition_config_info;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Miscellaneous_ConfigureAcquisition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Reset internal test variables */
    f_test_mhsi_service_status        = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
    f_test_mhsi_schedule_status       = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

    /* Register for schedule info listener */
    mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                            Test_mhsi_Miscellaneous_ScheduleInfoListener,
                            MHSI_API_SCHEDULE_INFO_TYPE_EVENT);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterServiceAcquisitionListener, for Event, mhsi_status:[0x%x]", mhsi_status));

    /* Register for service acquisition listener */
    mhsi_status = MHSI_API_RegisterServiceAcquisitionListener(Test_mhsi_Miscellaneous_ServiceAcquisitionListener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterServiceAcquisitionListener, for Event, mhsi_status:[0x%x]", mhsi_status));

    /* Set Acquisition params. */
    acquisition_config_info.config_param_type     = MHSI_API_CONFIG_PARAM_TYPE_PID;
    acquisition_config_info.config_param_info.pid = TEST_MHSI_PID;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_MIN_SCHEDULE_DEPTH_HOURS;
    acquisition_config_info.config_param_info.max_schedule_depth_hours = TEST_MHSI_SCHEDULE_DEPTH;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_MAX_SCHEDULE_DEPTH_HOURS;
    acquisition_config_info.config_param_info.max_schedule_depth_hours = TEST_MHSI_SCHEDULE_DEPTH;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO;
    acquisition_config_info.config_param_info.schedule_acquisition_info = &f_mhsi_acquisition_info;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

/* Tell MHC which events to send on session creation */
#if 0 /* not being used */
static void Test_mhsi_Miscellaneous_CreateSessionCfg(uint32_t ac_acquire_delay)
{
    MOCK_MHC_STATUS                                 mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MOCK_MHC_API_SESSION_CREATESESSION_CFG_PARAMS   create_session_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Miscellaneous_CreateSessionCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    create_session_params.num_ret_args = 1;
    create_session_params.tc_listener  = NULL; /* currently not used */

    create_session_params.cs_ret_cfg[0].ret_val = MHC_API_STATUS_OK;

    if (TEST_MHSI_MAX_DELAY == ac_acquire_delay)
    {
        /* Instruct MHC to avoid sending any events at all */
        create_session_params.cs_ret_cfg[0].num_ev_args = 0;
    }
    else
    {
        /* Instruct MHC to send MHC_API_EVENT_SESSION_AC_ACQUIRED with the specified delay in seconds  */
        create_session_params.cs_ret_cfg[0].num_ev_args = 1;

        create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].event_id       = MHC_API_EVENT_SESSION_AC_ACQUIRED;
        create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].delay_in_ms    = ac_acquire_delay * 1000;
        create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].session_handle = 0;
        create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].payload        = NULL;
        create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].payload_length = 0;
    }

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_SESSION_CREATESESSION_CFG, &create_session_params, 0);

    TEST_ASSERT_EQUAL(mock_mhc_status, MOCK_MHC_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/* Common test case implementation */
static void Test_mhsi_Miscellaneous_TestCase_DoTest(MHC_API_STATUS expected_mhc_status_on_resume, 
                                                    MHSI_API_STATE mhsi_expected_state)
{
    MHSI_CUNIT_STATUS   mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status       = MHSI_API_STATUS_NOT_OK;
    int rv = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Miscellaneous_TestCase_DoTest"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_cunit_status = TEST_MHSI_BB_ConfigureMocks(TEST_MHSI_APP_ACQ_DB_PATH,
                                                    MHSI_CUNIT_LANGUAGE_PREF_1);
    TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigureMocks, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));

    if (MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
    {
        Test_mhsi_Miscellaneous_ConfigureAcquisition();

        /* Start the MHSI component */
        mhsi_status = MHSI_API_Start(MHSI_CUNIT_LANGUAGE_PREF_1, MHSI_CUNIT_TEMP_XCONNECTION);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

        /* Wait for schedule acquisition to complete */
        Test_mhsi_Miscellaneous_WaitForResponse(&f_test_mhsi_schedule_sem, 120U);

        /* Configure MHC Resume status */
        Test_mhsi_misc_ResumeCfg(expected_mhc_status_on_resume);

        /* suspend and resume - simulate signal loss and regain */
        MHSI_CUNIT_LOG_INFO(("Suspend MHSI"));
        mhsi_status = MHSI_API_Suspend();
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        (void)sleep(50);

        MHSI_CUNIT_LOG_INFO(("Resume MHSI"));
        f_test_mhsi_expected_state = mhsi_expected_state;
        mhsi_status = MHSI_API_Resume();
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        rv = Test_mhsi_Miscellaneous_WaitForResponse(&f_test_mhsi_state_change_sem, 30U);
        TEST_ASSERT_EQUAL(0,rv);
        f_test_mhsi_expected_state = MHSI_API_STATE_UNDEF;

    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Test normal applicaition container acquisition when no alarm should be triggered */
static void Test_mhsi_Miscellaneous_TestCase_SuspendResume(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Miscellaneous_TestCase_SuspendResume"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_Miscellaneous_TestCase_DoTest(MHC_API_STATUS_OK, MHSI_API_STATE_RUNNING);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Test timed out applicaition container acquisition when MHC cannot acquire application container */
static void Test_mhsi_Miscellaneous_TestCase_SuspendFailedMHCResume(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Miscellaneous_TestCase_SuspendFailedMHCResume"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Make sure app container is not acquired, so timeout event can be testsed */
    Test_mhsi_Miscellaneous_TestCase_DoTest(MHC_API_STATUS_NOT_OK, MHSI_API_STATE_RUNNING);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Stop MH.SI and clean-up */
static void Test_mhsi_Miscellaneous_TestCase_Term(void)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Miscellaneous_TestCase_Term"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_API_UnRegisterScheduleInfoListener(Test_mhsi_Miscellaneous_ScheduleInfoListener);
    MHSI_API_UnRegisterServiceAcquisitionListener(Test_mhsi_Miscellaneous_ServiceAcquisitionListener);

    /* Stop the MHSI component */
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    /* delay added after MHSI_API_Stop() so that enough time to cancel all the
     * request given to collect the files
     */
    sleep(30); /* 30sec delay */

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static int Suite_misc_CommonInitFunc(void)
{
    int retval = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite_misc_CommonInitFunc"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (0 != sem_init(&f_test_mhsi_state_change_sem, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED"));
    }
    else if (0 != sem_init(&f_test_mhsi_schedule_sem, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED"));
    }
    else
    {
        retval = 0U;
        mhsi_test_state_change_callback = Test_mhsi_Miscellaneous_StateChangeCallback;
        
    }

    MHSI_CUNIT_LOG_FN_EXIT(retval);

    return (retval);
}

static int Suite_misc_CommonCleanUpFunc(void)
{
    (void)sem_destroy(&f_test_mhsi_state_change_sem);
    (void)sem_destroy(&f_test_mhsi_schedule_sem);

    mhsi_test_state_change_callback = NULL;
    return 0;
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_Miscellaneous,
 * Miscellaneous tests.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_Miscellaneous(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[15];

    static CU_TestInfo test_client[] =
    {
        { "[Miscellaneous] Suspend-Resume",    Test_mhsi_Miscellaneous_TestCase_SuspendResume},
        { "[Miscellaneous] Term MHSI 1",                         Test_mhsi_Miscellaneous_TestCase_Term},
        { "[Miscellaneous] Suspend-Failed MHC Resume ", Test_mhsi_Miscellaneous_TestCase_SuspendFailedMHCResume},
        { "[Miscellaneous] Term MHSI 2",                         Test_mhsi_Miscellaneous_TestCase_Term},
        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_Miscellaneous", Suite_misc_CommonInitFunc, Suite_misc_CommonCleanUpFunc, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_Miscellaneous"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));

    error_code = CU_register_suites(suitequery);

    MHSI_CUNIT_LOG_INFO(("Calling Register"));
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);

    MHSI_CUNIT_LOG_INFO(("Formatting Result"));
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);


    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}

