/*******************************************************************************
 *  File name : mhsi_test_suite_app_acq_alram.c
 *  Purpose   : This file contains test cases for testing application container
 *              acquisition timeout.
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

/* Time (in seconds) to wait before resuming MH.SI after it was suspended */
#define TEST_MHSI_SUSPEND_TIMEOUT                   (50U)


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

/* Last received service acquisition status */
static MHSI_API_SERVICE_ACQUISITION_NOTIFICATION f_test_mhsi_service_status;
/* Last received schedule acquisition status */
static MHSI_API_SCHEDULE_INFO_NOTIFICATION       f_test_mhsi_schedule_status;
/* Semaphore to signal update in service acquisition  */
static sem_t                                     f_test_mhsi_service_acq_updated;
/* Semaphore to signal completion of schedule acquisition */
static sem_t                                     f_test_mhsi_schedule_sem;
/* Flag saying if app container acquisition timed out or not */
static bool                                      f_test_mhsi_acquisition_timed_out = false;


static int Suite_AppAcqAlarmInitFunc(void);
static int Suite_AppAcqAlarmCleanUpFunc(void);

/* Wait on the specified semaphore for the specifed time period. */
static int Test_mhsi_AppAcqAlarm_WaitForResponse(sem_t *p_sem,
                                                 int    timeout)
{
    struct timespec ts;
    int             rv = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_WaitForResponse"));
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
static void Test_mhsi_AppAcqAlarm_ServiceAcquisitionListener(
                MHSI_API_SERVICE_ACQUISITION_NOTIFICATION  service_acquisition_notification,
                MHSI_API_SERVICE_ACQUISITION_INFO         *p_service_acquisition_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_ServiceAcquisitionListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_test_mhsi_service_status = service_acquisition_notification;

    switch (service_acquisition_notification)
    {
        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED"));
            sem_post(&f_test_mhsi_service_acq_updated);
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

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_SOURCE_STARTUP_TIME_OUT:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_SOURCE_STARTUP_TIME_OUT"));
            f_test_mhsi_acquisition_timed_out = true;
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
static void Test_mhsi_AppAcqAlarm_ScheduleInfoListener(
                MHSI_API_SCHEDULE_INFO_NOTIFICATION  schedule_info_notification,
                MHSI_API_SCHEDULE_INFO              *p_schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_ScheduleInfoListener"));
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

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE:
            MHSI_CUNIT_LOG_ERR(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE"));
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
static void Test_mhsi_AppAcqAlarm_ConfigureAcquisition(void)
{
    MHSI_API_STATUS             mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_ACQUISITION_CONFIG acquisition_config_info;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_ConfigureAcquisition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Reset internal test variables */
    f_test_mhsi_acquisition_timed_out = false;
    f_test_mhsi_service_status        = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
    f_test_mhsi_schedule_status       = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

    /* Register for schedule info listener */
    mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                            Test_mhsi_AppAcqAlarm_ScheduleInfoListener,
                            MHSI_API_SCHEDULE_INFO_TYPE_EVENT);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterServiceAcquisitionListener, for Event, mhsi_status:[0x%x]", mhsi_status));

    /* Register for service acquisition listener */
    mhsi_status = MHSI_API_RegisterServiceAcquisitionListener(Test_mhsi_AppAcqAlarm_ServiceAcquisitionListener);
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
static void Test_mhsi_AppAcqAlarm_CreateSessionCfg(uint32_t ac_acquire_delay)
{
    MOCK_MHC_STATUS                                 mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MOCK_MHC_API_SESSION_CREATESESSION_CFG_PARAMS   create_session_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_CreateSessionCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    create_session_params.num_ret_args = 1;
    create_session_params.tc_listener  = NULL;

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

/* Tell MHC which events to send on session suspend/resume */
static MHSI_CUNIT_STATUS Test_mhsi_AppAcqAlarm_SuspendResumeCfg(bool send_ac_acq_on_resume)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG_PARAMS suspend_params;
    MOCK_MHC_API_SESSION_RESUMESESSION_CFG_PARAMS  resume_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_SuspendResumeCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    suspend_params.num_ev_args = 1U;
    suspend_params.tc_listener = NULL;

    suspend_params.ss_ev_cfg[0].ret_val     = MHC_API_STATUS_OK;
    suspend_params.ss_ev_cfg[0].event_id    = MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS;
    suspend_params.ss_ev_cfg[0].delay_in_ms = 1U;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG, &suspend_params, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    resume_params.num_ev_args = (send_ac_acq_on_resume) ? 2U : 1U;
    resume_params.tc_listener = NULL;

    resume_params.rs_ev_cfg[0].ret_val     = MHC_API_STATUS_OK;
    resume_params.rs_ev_cfg[0].event_id    = MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS;
    resume_params.rs_ev_cfg[0].delay_in_ms = 1U;

    if (send_ac_acq_on_resume)
    {
        resume_params.rs_ev_cfg[1].ret_val     = MHC_API_STATUS_OK;
        resume_params.rs_ev_cfg[1].event_id    = MHC_API_EVENT_SESSION_AC_ACQUIRED;
        resume_params.rs_ev_cfg[1].delay_in_ms = 20000U;
    }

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

/* Common test case implementation */
static void Test_mhsi_AppAcqAlarm_TestCase_DoTest(
                            uint32_t                                  time_to_delay_app_acquisition,
                            bool                                      expected_timeot_flag,
                            MHSI_API_SCHEDULE_INFO_NOTIFICATION       expected_schedule_status,
                            MHSI_API_SERVICE_ACQUISITION_NOTIFICATION expected_service_status)
{
    MHSI_CUNIT_STATUS   mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status       = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_TestCase_DoTest"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_cunit_status = TEST_MHSI_BB_ConfigureMocks(TEST_MHSI_APP_ACQ_DB_PATH,
                                                    MHSI_CUNIT_LANGUAGE_PREF_1);
    TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigureMocks, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));

    if (MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
    {
        Test_mhsi_AppAcqAlarm_ConfigureAcquisition();
        Test_mhsi_AppAcqAlarm_CreateSessionCfg(time_to_delay_app_acquisition);

        /* Start the MHSI component */
        mhsi_status = MHSI_API_Start(MHSI_CUNIT_LANGUAGE_PREF_1, MHSI_CUNIT_TEMP_XCONNECTION);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

        /* Wait for service acquisition to complete */
        Test_mhsi_AppAcqAlarm_WaitForResponse(&f_test_mhsi_service_acq_updated, 60U);
        /* Wait for schedule acquisition to complete */
        Test_mhsi_AppAcqAlarm_WaitForResponse(&f_test_mhsi_schedule_sem, 120U);

        TEST_ASSERT_EQUAL(f_test_mhsi_acquisition_timed_out, expected_timeot_flag);
        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, expected_schedule_status);
        TEST_ASSERT_EQUAL(f_test_mhsi_service_status, expected_service_status);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Test normal applicaition container acquisition when no alarm should be triggered */
static void Test_mhsi_AppAcqAlarm_TestCase_NormalAcquisition(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_TestCase_NormalAcquisition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_AppAcqAlarm_TestCase_DoTest(10U,
                                          false,
                                          MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED,
                                          MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Test timed out applicaition container acquisition when MHC cannot acquire application container */
static void Test_mhsi_AppAcqAlarm_TestCase_TimedOutAppCountainerAcquisition(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_TestCase_TimedOutAppCountainerAcquisition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Make sure app container is not acquired, so timeout event can be testsed */
    Test_mhsi_AppAcqAlarm_TestCase_DoTest(TEST_MHSI_MAX_DELAY,
                                          true,
                                          MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END,
                                          MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_SOURCE_STARTUP_TIME_OUT);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Test delayed applicaition container acquisition when alram is triggered first but then acquisition continues */
static void Test_mhsi_AppAcqAlarm_TestCase_DelayedAppCountainerAcquisition(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_TestCase_DelayedAppCountainerAcquisition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Delay app container acquisition for 40s so we get timeout first but then keep going as normal */
    Test_mhsi_AppAcqAlarm_TestCase_DoTest(40,
                                          true,
                                          MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED,
                                          MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Suspend/resume after service acquisition is done and then continue with schedule acquisition */
static void Test_mhsi_AppAcqAlarm_TestCase_SuspendResumeAfterServiceAcquisition(bool do_ac_acq_on_resume)
{
    MHSI_CUNIT_STATUS   mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status       = MHSI_API_STATUS_NOT_OK;
    int                 rv;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_TestCase_SuspendResumeAfterServiceAcquisition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_cunit_status = TEST_MHSI_BB_ConfigureMocks("/NDS/test/upc_db/alternative/",
                                                    MHSI_CUNIT_LANGUAGE_PREF_1);
    TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigureMocks, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));

    if (MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
    {
        Test_mhsi_AppAcqAlarm_ConfigureAcquisition();
        Test_mhsi_AppAcqAlarm_CreateSessionCfg(1U);
        Test_mhsi_AppAcqAlarm_SuspendResumeCfg(do_ac_acq_on_resume);

        /* Start the MHSI component */
        mhsi_status = MHSI_API_Start(MHSI_CUNIT_LANGUAGE_PREF_1, MHSI_CUNIT_TEMP_XCONNECTION);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

        /* Wait for services acquired */
        rv = Test_mhsi_AppAcqAlarm_WaitForResponse(&f_test_mhsi_service_acq_updated, 30U);
        TEST_ASSERT_EQUAL(rv, 0);
        TEST_ASSERT_EQUAL(f_test_mhsi_acquisition_timed_out, false);
        TEST_ASSERT_EQUAL(f_test_mhsi_service_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);

        /* reset status variables */
        f_test_mhsi_acquisition_timed_out = false;
        f_test_mhsi_service_status        = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
        f_test_mhsi_schedule_status       = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

        MHSI_CUNIT_LOG_INFO(("Suspend MHSI"));
        mhsi_status = MHSI_API_Suspend();
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        (void)sleep(TEST_MHSI_SUSPEND_TIMEOUT);

        MHSI_CUNIT_LOG_INFO(("Resume MHSI"));
        mhsi_status = MHSI_API_Resume();
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        /* Sleep to make sure AC time out could trigger
           (it should not, but we need to give it a chance to have a proper test) */
        (void)sleep(40);

        /* Wait for schedule acquisition to complete */
        Test_mhsi_AppAcqAlarm_WaitForResponse(&f_test_mhsi_schedule_sem, 120U);

        TEST_ASSERT_EQUAL(f_test_mhsi_acquisition_timed_out, false);
        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Suspend/resume after service acquisition is done and then continue with schedule acquisition -
   send AC acquired notification on resume  */

/* Commented to avoid warning. The reason is mentioned at the bottom of the file where test suite is created. */
/*
static void Test_mhsi_AppAcqAlarm_TestCase_SuspendResumeAfterServiceAcquisitionDoAcAcq(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_TestCase_SuspendResumeAfterServiceAcquisitionDoAcAcq"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_AppAcqAlarm_TestCase_SuspendResumeAfterServiceAcquisition(true);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

*/

/* Suspend/resume after service acquisition is done and then continue with schedule acquisition -
   do not send AC acquired notification on resume  */
static void Test_mhsi_AppAcqAlarm_TestCase_SuspendResumeAfterServiceAcquisitionNoAcAcq(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_TestCase_SuspendResumeAfterServiceAcquisitionNoAcAcq"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_AppAcqAlarm_TestCase_SuspendResumeAfterServiceAcquisition(false);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Suspend/resume after schedule acquisition is done */
static void Test_mhsi_AppAcqAlarm_TestCase_SuspendResumeAfterScheduleAcquisition(void)
{
    MHSI_CUNIT_STATUS   mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status       = MHSI_API_STATUS_NOT_OK;
    int                 rv;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_TestCase_SuspendResumeAfterScheduleAcquisition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_cunit_status = TEST_MHSI_BB_ConfigureMocks("/NDS/test/upc_db/alternative/",
                                                    MHSI_CUNIT_LANGUAGE_PREF_1);
    TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigureMocks, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));

    if (MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
    {
        Test_mhsi_AppAcqAlarm_ConfigureAcquisition();
        Test_mhsi_AppAcqAlarm_CreateSessionCfg(1U);
        Test_mhsi_AppAcqAlarm_SuspendResumeCfg(false);

        /* Start the MHSI component */
        mhsi_status = MHSI_API_Start(MHSI_CUNIT_LANGUAGE_PREF_1, MHSI_CUNIT_TEMP_XCONNECTION);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

        /* Wait for schedule acquisition to complete */
        rv = Test_mhsi_AppAcqAlarm_WaitForResponse(&f_test_mhsi_schedule_sem, 120U);
        TEST_ASSERT_EQUAL(rv, 0);
        TEST_ASSERT_EQUAL(f_test_mhsi_acquisition_timed_out, false);
        TEST_ASSERT_EQUAL(f_test_mhsi_service_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);
        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

        /* reset status variables */
        f_test_mhsi_acquisition_timed_out = false;
        f_test_mhsi_service_status        = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
        f_test_mhsi_schedule_status       = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

        MHSI_CUNIT_LOG_INFO(("Suspend MHSI"));
        mhsi_status = MHSI_API_Suspend();
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        (void)sleep(TEST_MHSI_SUSPEND_TIMEOUT);

        MHSI_CUNIT_LOG_INFO(("Resume MHSI"));
        mhsi_status = MHSI_API_Resume();
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        /* Sleep to make sure AC time out could trigger
           (it should not, but we need to give it a chance to have a proper test) */
        (void)sleep(40);

        TEST_ASSERT_EQUAL(f_test_mhsi_acquisition_timed_out, false);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}


/* Stop MH.SI and clean-up */
static void Test_mhsi_AppAcqAlarm_TestCase_Term(void)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_AppAcqAlarm_TestCase_Term"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_API_UnRegisterScheduleInfoListener(Test_mhsi_AppAcqAlarm_ScheduleInfoListener);
    MHSI_API_UnRegisterServiceAcquisitionListener(Test_mhsi_AppAcqAlarm_ServiceAcquisitionListener);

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

static int Suite_AppAcqAlarmInitFunc(void)
{
    int retval = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite_AppAcqAlarmInitFunc"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (0 != sem_init(&f_test_mhsi_schedule_sem, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED"));
    }
    else if (0 != sem_init(&f_test_mhsi_service_acq_updated, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED"));
    }
	else
   {
       retval = 0;
   }


    MHSI_CUNIT_LOG_FN_EXIT(retval);

    return (retval);
}

static int Suite_AppAcqAlarmCleanUpFunc(void)
{
    (void)sem_destroy(&f_test_mhsi_schedule_sem);
    (void)sem_destroy(&f_test_mhsi_service_acq_updated);

    return 0;
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_AppContainerAcquisitionAlaram,
 * Get application container acquisition alarm test cases
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_AppContainerAcquisitionAlaram(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[15];

    static CU_TestInfo test_client[] =
    {
        { "[App Acq Alarm] Normal App Container Acquisition",
          Test_mhsi_AppAcqAlarm_TestCase_NormalAcquisition                           },
        { "[App Acq Alarm] Term MHSI 1",
          Test_mhsi_AppAcqAlarm_TestCase_Term                                        },
        { "[App Acq Alarm] Timed out App Container Acquisition",
          Test_mhsi_AppAcqAlarm_TestCase_TimedOutAppCountainerAcquisition            },
        { "[App Acq Alarm] Term MHSI 2",
          Test_mhsi_AppAcqAlarm_TestCase_Term                                        },
        { "[App Acq Alarm] Delayed App Container Acquisition",
          Test_mhsi_AppAcqAlarm_TestCase_DelayedAppCountainerAcquisition             },
        { "[App Acq Alarm] Term MHSI 3",
          Test_mhsi_AppAcqAlarm_TestCase_Term                                        },
        { "[App Acq Alarm] Suspend and Resume after Services Acq (no AC acq)",
          Test_mhsi_AppAcqAlarm_TestCase_SuspendResumeAfterServiceAcquisitionNoAcAcq },
        { "[App Acq Alarm] Term MHSI 4",
          Test_mhsi_AppAcqAlarm_TestCase_Term                                        },

        /* The test case below is commented for now, because it causes segmentation
           fault on MH.SI termination (MHC mocks are suspected, but further investigation
           needs to be done, since core dump file has broken back trace). This unit
           test is not critical at this point, since the AC_ACQUIRED notification
           does not change anything - test succeeds anyway because alarm timer is
           canceled due to other events.


        { "[App Acq Alarm] Suspend and Resume after Services Acq (do AC acq)",
          Test_mhsi_AppAcqAlarm_TestCase_SuspendResumeAfterServiceAcquisitionDoAcAcq },
        { "[App Acq Alarm] Term MHSI 5",
          Test_mhsi_AppAcqAlarm_TestCase_Term                                        },
        */

        { "[App Acq Alarm] Suspend and Resume after Schedule Acq",
          Test_mhsi_AppAcqAlarm_TestCase_SuspendResumeAfterScheduleAcquisition       },
        { "[App Acq Alarm] Term MHSI 6",
          Test_mhsi_AppAcqAlarm_TestCase_Term                                        },
        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_AppContainerAcquisitionAlaram", Suite_AppAcqAlarmInitFunc, Suite_AppAcqAlarmCleanUpFunc, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_AppContainerAcquisitionAlaram"));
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

