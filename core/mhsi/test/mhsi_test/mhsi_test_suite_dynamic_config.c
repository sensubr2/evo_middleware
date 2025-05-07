/*******************************************************************************
 *  File name : mhsi_test_suite_language_change.c
 *  Purpose   : This file contains test cases for testing SI language change
 *              after initial acquisition, during initial acquisition, during
 *              update, etc.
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
#define TEST_MHSI_DB_PATH                           ("/NDS/test/upc_db/alternative/")
/* PID value to configure before starting MH.SI */
#define TEST_MHSI_PID                               (141U)
/* Schedule depth to acquire */
#define TEST_MHSI_SCHEDULE_DEPTH                    (96U)

#define TEST_MHSI_RAM_SIZE_DEFAULT                  (120U) /* Just enough to hold basic files and one segment */
#define TEST_MHSI_RAM_PATH                          ("/NDS/MHSI/")

#define TEST_MHSI_HDD_SIZE_DEFAULT                  (62U) /* Just enough to hold all other files */
#define TEST_MHSI_HDD_PATH                          ("/NDS/etc/")

#define TEST_MHSI_ACQ_MAX_SEG                       (255U)


#define TEST_MHSI_LANGUAGE_1                        ("dan")
#define TEST_MHSI_LANGUAGE_2                        ("eng")

#define TEST_MHSI_SERVICE_ID                        (4331u)
#define TEST_MHSI_NETWORK_ID                        (1u)
#define TEST_MHSI_TS_ID                             (1u)

/* Time (in seconds) to wait before resuming MH.SI after it was suspended */
#define TEST_MHSI_SUSPEND_TIMEOUT                   (50U)


/* Configuration with two partitions */
static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_dual_storage[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_RAM_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_RAM_PATH,
      1U
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_HDD_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_HDD_PATH,
      TEST_MHSI_ACQ_MAX_SEG
    }
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_dual_memory =
{
    2U,
    &f_mhsi_dual_storage[0]
};

/* Configuration with single partition */
static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_single_storage[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_RAM_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_RAM_PATH,
      1U
    }
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_single_memory =
{
    1U,
    &f_mhsi_single_storage[0]
};

/* Last received service acquisition status */
static MHSI_API_SERVICE_ACQUISITION_NOTIFICATION f_test_mhsi_service_status;
/* Last received schedule acquisition status */
static MHSI_API_SCHEDULE_INFO_NOTIFICATION       f_test_mhsi_schedule_status;
/* Semaphore to signal update in service acquisition  */
static sem_t                                     f_test_mhsi_service_acq_updated;
/* Semaphore to signal completion of schedule acquisition */
static sem_t                                     f_test_mhsi_schedule_sem;


/* Wait on the specified semaphore for the specifed time period. */
static int Test_mhsi_DynamicConfig_WaitForResponse(sem_t *p_sem,
                                                   int    timeout)
{
    struct timespec ts;
    int             rv = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_DynamicConfig_WaitForResponse"));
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
static void Test_mhsi_DynamicConfig_ServiceAcquisitionListener(
                MHSI_API_SERVICE_ACQUISITION_NOTIFICATION  service_acquisition_notification,
                MHSI_API_SERVICE_ACQUISITION_INFO         *p_service_acquisition_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_DynamicConfig_ServiceAcquisitionListener"));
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
static void Test_mhsi_DynamicConfig_ScheduleInfoListener(
                MHSI_API_SCHEDULE_INFO_NOTIFICATION  schedule_info_notification,
                MHSI_API_SCHEDULE_INFO              *p_schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_DynamicConfig_ScheduleInfoListener"));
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

/* Register listeners used by the test suite cases */
static void Test_mhsi_DynamicConfig_RegisterListeners(void)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_DynamicConfig_RegisterListeners"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Register for schedule info listener */
    mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                            Test_mhsi_DynamicConfig_ScheduleInfoListener,
                            MHSI_API_SCHEDULE_INFO_TYPE_EVENT);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterScheduleInfoListener, for Event, mhsi_status:[0x%x]", mhsi_status));

    /* Register for service acquisition listener */
    mhsi_status = MHSI_API_RegisterServiceAcquisitionListener(Test_mhsi_DynamicConfig_ServiceAcquisitionListener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterServiceAcquisitionListener, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(0u);
}

/* Unregister all listeners */
static void Test_mhsi_DynamicConfig_UnregisterListeners(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_DynamicConfig_UnregisterListeners"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_API_UnRegisterScheduleInfoListener(Test_mhsi_DynamicConfig_ScheduleInfoListener);
    MHSI_API_UnRegisterServiceAcquisitionListener(Test_mhsi_DynamicConfig_ServiceAcquisitionListener);

    MHSI_CUNIT_LOG_FN_EXIT(0u);
}

/* Configure MH.SI acquisition parameters */
static void Test_mhsi_DynamicConfig_ConfigureAcquisition(MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO* p_acquisition_info,
                                                         uint32_t                                   schedule_depth,
                                                         bool                                       is_second_partition_available)
{
    MHSI_API_STATUS                                 mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_ACQUISITION_CONFIG                     acquisition_config_info;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_DynamicConfig_ConfigureAcquisition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Set Acquisition params. */
    acquisition_config_info.config_param_type     = MHSI_API_CONFIG_PARAM_TYPE_PID;
    acquisition_config_info.config_param_info.pid = TEST_MHSI_PID;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_MIN_SCHEDULE_DEPTH_HOURS;
    acquisition_config_info.config_param_info.min_schedule_depth_hours = schedule_depth;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_MAX_SCHEDULE_DEPTH_HOURS;
    acquisition_config_info.config_param_info.max_schedule_depth_hours = schedule_depth;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO;
    acquisition_config_info.config_param_info.schedule_acquisition_info = p_acquisition_info;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    if (is_second_partition_available)
    {
        mhsi_status = MHSI_API_SetPartitionState(1u, MHSI_API_PARTITION_STATE_AVAILABLE);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_SetPartitionState, mhsi_status:[0x%x]", mhsi_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

/* Tell MHC mocks which events to send on session suspend/resume */
static MHSI_CUNIT_STATUS Test_mhsi_DynamicConfig_SuspendResumeCfg(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG_PARAMS suspend_params;
    MOCK_MHC_API_SESSION_RESUMESESSION_CFG_PARAMS  resume_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_DynamicConfig_SuspendResumeCfg"));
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

    resume_params.num_ev_args = 1u;
    resume_params.tc_listener = NULL;

    resume_params.rs_ev_cfg[0].ret_val     = MHC_API_STATUS_OK;
    resume_params.rs_ev_cfg[0].event_id    = MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS;
    resume_params.rs_ev_cfg[0].delay_in_ms = 1u;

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


/* Test MHSI configuration change for schedule acquisition during suspend/update */
static void Test_mhsi_DynamicConfig_TestCase_ScheduleAcquisitionConfigDuringSuspend(void)
{
    MHSI_CUNIT_STATUS   mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status       = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_DynamicConfig_TestCase_ScheduleAcquisitionConfigDuringSuspend"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Reset internal test variables */
    f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
    f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

    Test_mhsi_DynamicConfig_RegisterListeners();

    mhsi_cunit_status = TEST_MHSI_BB_ConfigureMocks(TEST_MHSI_DB_PATH, TEST_MHSI_LANGUAGE_1);
    TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigureMocks, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));

    if (MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
    {
        /* Configure just for service acquisition */
        Test_mhsi_DynamicConfig_ConfigureAcquisition(&f_mhsi_single_memory, 0u, false);
        Test_mhsi_DynamicConfig_SuspendResumeCfg();

        /* Start the MHSI component */
        mhsi_status = MHSI_API_Start(TEST_MHSI_LANGUAGE_1, MHSI_CUNIT_TEMP_XCONNECTION);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

        /* Wait for service acquisition to complete */
        Test_mhsi_DynamicConfig_WaitForResponse(&f_test_mhsi_service_acq_updated, 60U);
        TEST_ASSERT_EQUAL(f_test_mhsi_service_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);

        Test_mhsi_DynamicConfig_WaitForResponse(&f_test_mhsi_schedule_sem, 120U);
        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

        /* Suspend, configure for schedule acquisition and resume */
        MHSI_CUNIT_LOG_INFO(("Suspend MHSI"));
        mhsi_status = MHSI_API_Suspend();
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        (void)sleep(TEST_MHSI_SUSPEND_TIMEOUT);

        /* Configure for schedule acquisition */
        Test_mhsi_DynamicConfig_ConfigureAcquisition(&f_mhsi_dual_memory, TEST_MHSI_SCHEDULE_DEPTH, true);

        mhsi_status = MHSI_API_SetPartitionState(1u, MHSI_API_PARTITION_STATE_AVAILABLE);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        /* Reset internal test variables */
        f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
        f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

        MHSI_CUNIT_LOG_INFO(("Resume MHSI"));
        mhsi_status = MHSI_API_Resume();
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        /* Wait for schedule acquisition to complete */
        Test_mhsi_DynamicConfig_WaitForResponse(&f_test_mhsi_schedule_sem, 120U);
        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

        /* Make sure service listener was not touched */
        TEST_ASSERT_EQUAL(f_test_mhsi_service_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END);
    }

    Test_mhsi_DynamicConfig_UnregisterListeners();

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

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_DynamicConfig,
 * Get dynamic configuration test cases.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_DynamicConfig(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[15];

    static CU_TestInfo test_client[] =
    {
        { "[Dynamic Config] Configure schedule after service acquisition",
          Test_mhsi_DynamicConfig_TestCase_ScheduleAcquisitionConfigDuringSuspend },
        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_DynamicConfig", SuiteCommonInitFunc, SuiteCommonCleanUpFunc, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_DynamicConfig"));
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

