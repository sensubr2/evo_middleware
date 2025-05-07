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
#define TEST_MHSI_DB_PATH                           ("/NDS/test/upc_db/partition/db/1/")
#define TEST_MHSI_DB_UPDATE_PATH                    ("/NDS/test/upc_db/partition/db/1.0-1-2/")
#define TEST_MHSI_DB_UPDATE2_PATH                   ("/NDS/test/upc_db/partition/db/1.0-2-3/")
/* PID value to configure before starting MH.SI */
#define TEST_MHSI_PID                               (141U)
/* Schedule depth to acquire */
#define TEST_MHSI_SCHEDULE_DEPTH                    (96U)

#define TEST_MHSI_RAM_SIZE_DEFAULT                  (302032U) /* Just enough to hold one segment */
#define TEST_MHSI_RAM_PATH                          ("/NDS/MHSI/")

#define TEST_MHSI_HDD_SIZE_DEFAULT                  (1185000)
#define TEST_MHSI_HDD_PATH                          ("/NDS/etc/")

#define TEST_MHSI_ACQ_MAX_SEG                       (255U)

#define TEST_MHSI_LANGUAGE_1                        ("dut")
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
/* Semaphore to signal segment deletion during schedule acquisition */
static sem_t                                     f_test_mhsi_schedule_deleted;
/* Semaphore to signal segment update during schedule acquisition */
static sem_t                                     f_test_mhsi_schedule_updated;
/* Semaphore to signal completion of schedule acquisition */
static sem_t                                     f_test_mhsi_schedule_completed;

/* A flag indicating when to trigger update */
static bool f_test_mhsi_update_now = false;

/* Wait on the specified semaphore for the specifed time period. */
static int Test_mhsi_LanguageChange_WaitForResponse(sem_t *p_sem,
                                                    int    timeout)
{
    struct timespec ts;
    int             rv = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_WaitForResponse"));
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

/* Itilize all internal semaphores */
static void Test_mhsi_LanguageChange_InitSems(void)
{
    bool success = false;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_InitSems"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (0 != sem_init(&f_test_mhsi_service_acq_updated, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_service_acq_updated"));
    }
    else if (0 != sem_init(&f_test_mhsi_schedule_updated, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_schedule_updated"));
    }
    else if (0 != sem_init(&f_test_mhsi_schedule_deleted, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_schedule_deleted"));
    }
    else if (0 != sem_init(&f_test_mhsi_schedule_completed, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_schedule_completed"));
    }
    else
    {
        success = true;
    }

    TEST_ASSERT_EQUAL(success, true);
}

/* Destroy semaphores used in unit tests */
static void Test_mhsi_LanguageChange_DestroySems(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_DestroySems"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    (void)sem_destroy(&f_test_mhsi_service_acq_updated);
    (void)sem_destroy(&f_test_mhsi_schedule_updated);
    (void)sem_destroy(&f_test_mhsi_schedule_deleted);
    (void)sem_destroy(&f_test_mhsi_schedule_completed);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Service acquisition info listener callback function */
static void Test_mhsi_LanguageChange_ServiceAcquisitionListener(
                MHSI_API_SERVICE_ACQUISITION_NOTIFICATION  service_acquisition_notification,
                MHSI_API_SERVICE_ACQUISITION_INFO         *p_service_acquisition_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_ServiceAcquisitionListener"));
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
static void Test_mhsi_LanguageChange_ScheduleInfoListener(
                MHSI_API_SCHEDULE_INFO_NOTIFICATION  schedule_info_notification,
                MHSI_API_SCHEDULE_INFO              *p_schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_ScheduleInfoListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_test_mhsi_schedule_status = schedule_info_notification;

    switch (schedule_info_notification)
    {
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED"));
            sem_post(&f_test_mhsi_schedule_updated);
            sleep(1U);
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED"));
            sem_post(&f_test_mhsi_schedule_deleted);
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED"));
            sem_post(&f_test_mhsi_schedule_completed);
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
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE"));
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

/* Listener used with module monitor to signal when update needs to be triggered */
static void Test_mhsi_LanguageChange_MonitorModuleListener(void *arg, uint32_t num_args)
{
    bool *update = (bool *) arg;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_MonitorModuleListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_CUNIT_LOG_INFO(("Asking permission to trigger update"));

    *update = false;

    if(true == f_test_mhsi_update_now)
    {
        *update = true;
        f_test_mhsi_update_now = false;

        MHSI_CUNIT_LOG_INFO(("######### TRIGGERING UPDATE"));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Register listeners used by the test suite cases */
static void Test_mhsi_LanguageChange_RegisterListeners(void)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_RegisterListeners"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Register for schedule info listener */
    mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                            Test_mhsi_LanguageChange_ScheduleInfoListener,
                            MHSI_API_SCHEDULE_INFO_TYPE_EVENT);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterScheduleInfoListener, for Event, mhsi_status:[0x%x]", mhsi_status));

    /* Register for service acquisition listener */
    mhsi_status = MHSI_API_RegisterServiceAcquisitionListener(Test_mhsi_LanguageChange_ServiceAcquisitionListener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterServiceAcquisitionListener, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(0u);
}

/* Unregister all listeners */
static void Test_mhsi_LanguageChange_UnregisterListeners(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_UnregisterListeners"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_API_UnRegisterScheduleInfoListener(Test_mhsi_LanguageChange_ScheduleInfoListener);
    MHSI_API_UnRegisterServiceAcquisitionListener(Test_mhsi_LanguageChange_ServiceAcquisitionListener);

    MHSI_CUNIT_LOG_FN_EXIT(0u);
}

/* Configure MH.SI acquisition parameters */
static void Test_mhsi_LanguageChange_ConfigureAcquisition(MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO* p_acquisition_info,
                                                          uint32_t                                   schedule_depth,
                                                          bool                                       is_second_partition_available)
{
    MHSI_API_STATUS             mhsi_status     = MHSI_API_STATUS_NOT_OK;
    MHSI_API_ACQUISITION_CONFIG acquisition_config_info;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_ConfigureAcquisition"));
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

    MHSI_CUNIT_LOG_FN_EXIT(0u);
}

/* Tell MHC mocks which events to send on session suspend/resume */
static MHSI_CUNIT_STATUS Test_mhsi_LanguageChange_SuspendResumeCfg(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG_PARAMS suspend_params;
    MOCK_MHC_API_SESSION_RESUMESESSION_CFG_PARAMS  resume_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_SuspendResumeCfg"));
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
    MHSI_CUNIT_LOG_FN_EXIT(0u);
    return status;
}

/* Configure directory.db monitor */
static void Test_mhsi_LanguageChange_ConfigureMonitorModule(char *p_update_path, uint32_t new_version)
{
    MOCK_MHC_API_MODULE_MM_PARAMS   mon_params;
    MOCK_MHC_STATUS                 status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_ConfigureMonitorModule"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    mon_params.num_ev_args = 1U;
    mon_params.tc_listener = Test_mhsi_LanguageChange_MonitorModuleListener;
    mon_params.num_updates = 1U;

    mon_params.file_details_cfg.file_count = 1U;
    strcpy(mon_params.file_details_cfg.src_storage_path, p_update_path);

    strcpy(mon_params.file_details_cfg.file_info[0].file_name,"directory.db");

    /* Important to keep the file_handle set to 0x100, because
       TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs() uses same value for directory.db
     */
    mon_params.file_details_cfg.file_info[0].file_handle = 0x100u;
    mon_params.file_details_cfg.file_info[0].version     = 0;
    mon_params.file_details_cfg.file_info[0].event_id    = MHC_API_EVENT_MODULE_OPENED;
    mon_params.file_details_cfg.file_info[0].delay_in_ms = 100000;

    mon_params.mm_ev_cfg[0].ret_val      = MHC_API_STATUS_OK;
    mon_params.mm_ev_cfg[0].ver_event_id = MHC_API_EVENT_MODULE_VERSION_CHANGED;
    mon_params.mm_ev_cfg[0].ver_no       = new_version;
    mon_params.mm_ev_cfg[0].delay_in_ms  = 10000;

    status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_MONITORMODULE_CFG, &mon_params, 0);
    if(status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, status:[0x%x]", status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_ERR(("MOCK_MHC_ConfigureApis, --ERR-- status:[0x%x]", status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Add MHSI service lineup */
static void Test_mhsi_LanguageChange_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_GetEvents"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);

    service_properties.lcn           = 0U;
    service_properties.service_flag  = 0U;
    service_properties.service_genre = 0U;
    service_properties.props.num_params = 0U;
    service_properties.props.params     = NULL;

    service_properties.service_reference.service_id = TEST_MHSI_SERVICE_ID;
    service_properties.service_reference.network_id = TEST_MHSI_NETWORK_ID;
    service_properties.service_reference.ts_id      = TEST_MHSI_TS_ID;

    MHSI_API_AddToServiceLineUp(1U, &service_properties);
    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);

    MHSI_CUNIT_LOG_FN_EXIT(0);
    return;
}

/* Check that event titles' have expected language */
static void Test_mhsi_LanguageChange_CheckEventsLanguage(SYSTEMLANG_ISO639 expected_language)
{
    MHSI_API_STATUS                         status             = MHSI_API_STATUS_NOT_OK;
    SYSTEM_STATUS                           system_status;
    MHSI_API_INPUT_EVENT_EX                 input_event;
    MHSI_API_OUTPUT_EVENT_EX                output_event;
    MHSI_API_SERVICE_REF                    service_reference  = {0u};
    MHSI_API_IN_PARAM_BAG_PARAMETER         in_param_bag[3u];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST  service_ref;
    uint32_t                                memory_chunk_value = 0u;
    uint16_t                                num_results        = 0u;
    MHSI_API_IN_PARAM_START_TIME            start_time_info    = {0u};
    MHSI_API_IN_PARAM_END_TIME              end_time_info      = {0u};
    uint32_t                                ii, jj;
    SYSTEMLANG_ISO639                       lang;
    SYSTEMLANG_ISO639_CODE                  lang_code = {{0u}};

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_CheckEventsLanguage"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    start_time_info.start_time                 = 0u;
    start_time_info.inclusive_start_time       = true;
    in_param_bag[0].param_type                 = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[0].operator                   = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    in_param_bag[0].element.aggr_data.pdata    = &start_time_info;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);

    end_time_info.end_time                     = 0xFFFFFFFFU;
    end_time_info.inclusive_end_time           = true;
    in_param_bag[1].param_type                 = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
    in_param_bag[1].operator                   = MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO;
    in_param_bag[1].element.aggr_data.pdata    = &end_time_info;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_END_TIME);

    service_reference.service_id    = TEST_MHSI_SERVICE_ID;
    service_reference.network_id    = TEST_MHSI_NETWORK_ID;
    service_reference.ts_id         = TEST_MHSI_TS_ID;
    service_ref.service_reference   = &service_reference;
    service_ref.num_of_service_refs = 1u;

    in_param_bag[2].param_type                 = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[2].operator                   = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[2].element.aggr_data.pdata    = &service_ref;
    in_param_bag[2].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    input_event.in_param_bag   = in_param_bag;
    input_event.num_of_params  = 3u;
    input_event.num_of_results = 10U;

    input_event.request_fields  = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE;

    output_event.event_results = NULL;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(10 * memory_chunk_value);
    input_event.memory_size = 10 * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    MHSI_CUNIT_LOG_INFO(("status = 0x%X, result_count = %d", status, num_results ));
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    input_event.num_of_results = 10;
    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    if(status == MHSI_API_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("result_count = %d", output_event.num_of_results ));

        for (ii = 0u; ii < output_event.num_of_results; ii++)
        {
            for (jj = 0u; jj < output_event.event_results[ii].num_of_result_params; jj++)
            {
                if ((output_event.event_results[ii].result_param_bag[jj].validity == MHSI_API_PARAMETER_VALIDITY_VALID) &&
                    (output_event.event_results[ii].result_param_bag[jj].result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE))
                {
                    TEST_ASSERT_EQUAL(output_event.event_results[ii].result_param_bag[jj].element.string_data.string_type, MHSI_API_STRING_TYPE_SYSTEMSTRING);

                    if (output_event.event_results[ii].result_param_bag[jj].element.string_data.string_type == MHSI_API_STRING_TYPE_SYSTEMSTRING)
                    {
                        system_status = SYSTEMSTRING_GetLanguage(output_event.event_results[ii].result_param_bag[jj].element.string_data.string_element.system_string, &lang);
                        TEST_ASSERT_EQUAL(system_status, SYSTEMSTRING_STATUS_OK);

                        if (system_status == SYSTEMSTRING_STATUS_OK)
                        {
                            TEST_ASSERT_EQUAL(lang, expected_language);


                            SYSTEMLANG_GetIso639Code(lang, &lang_code);
                            MHSI_CUNIT_LOG_INFO(("%d: %c%c%c", ii, lang_code.code[0], lang_code.code[1], lang_code.code[2] ));
                        }

                        SYSTEMSTRING_Destroy(output_event.event_results[ii].result_param_bag[jj].element.string_data.string_element.system_string);
                    }
                }
            }
        }
    }

    free(input_event.memory_chunk);

    MHSI_CUNIT_LOG_FN_EXIT(0);

    return;
}

/* Disable BinXML support for services for the duration of the test suite */
static void Test_mhsi_LanguageChange_TestCase_DisableServiceBinxmlSupport(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_TestCase_DisableServiceBinxmlSupport"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_Test_BB_RemoveSvcBinxmlSupport(MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG,
                                        MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Restore BinXML support for services */
static void Test_mhsi_LanguageChange_TestCase_EnableServiceBinxmlSupport(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_TestCase_EnableServiceBinxmlSupport"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_Test_BB_RestoreSvcBinxmlSupport();

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Test SI language change after initial acquisition was done */
static void Test_mhsi_LanguageChange_TestCase_ChangeAfterInitialAcquisition(void)
{
    MHSI_CUNIT_STATUS   mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status       = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status_lang  = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_TestCase_ChangeAfterInitialAcquisition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_LanguageChange_InitSems();
    Test_mhsi_LanguageChange_AddServiceLineup();
    Test_mhsi_LanguageChange_ConfigureAcquisition(&f_mhsi_dual_memory, TEST_MHSI_SCHEDULE_DEPTH, true);
    Test_mhsi_LanguageChange_RegisterListeners( );

    /* Reset internal test variables */
    f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
    f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

    mhsi_cunit_status = TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs(TEST_MHSI_DB_PATH, TEST_MHSI_LANGUAGE_1, TEST_MHSI_LANGUAGE_2);
    TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));

    if (MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
    {
        /* Start the MHSI component */
        mhsi_status = MHSI_API_Start(TEST_MHSI_LANGUAGE_1, MHSI_CUNIT_TEMP_XCONNECTION);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

        /* Wait for schedule acquisition to complete */
        Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_completed, 120U);

        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
        TEST_ASSERT_EQUAL(f_test_mhsi_service_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);
/*
        if (f_test_mhsi_schedule_status == MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED)
        {
            Test_mhsi_LanguageChange_CheckEventsLanguage(SYSTEMLANG_TO_NUMBER('d', 'u', 't'));
        }
*/
        /* Reset internal test variables */
        f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
        f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

        MHSI_CUNIT_LOG_INFO(("Calling SetSILanguage"));

        /* Change language */
        mhsi_status_lang = MHSI_API_SetSILanguage(TEST_MHSI_LANGUAGE_2);
        TEST_ASSERT_EQUAL(mhsi_status_lang, MHSI_API_STATUS_OK);

        if (mhsi_status_lang == MHSI_API_STATUS_OK)
        {
            Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_deleted, 40U);
            /* Wait for schedule update for the new language */
            Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_completed, 120U);
            TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
            /* Make sure service listener was not touched */
            TEST_ASSERT_EQUAL(f_test_mhsi_service_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END);

            if (f_test_mhsi_schedule_status == MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED)
            {
                Test_mhsi_LanguageChange_CheckEventsLanguage(SYSTEMLANG_TO_NUMBER('e', 'n', 'g'));
            }
        }

        mhsi_status_lang = MHSI_API_SetSILanguage("abc");
        TEST_ASSERT_EQUAL(mhsi_status_lang, MHSI_API_STATUS_OK);
    }

    Test_mhsi_LanguageChange_UnregisterListeners();

    /* Stop the MHSI component */
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    /* delay added after MHSI_API_Stop() so that enough time to cancel all the
     * request given to collect the files
     */
    sleep(30); /* 30sec delay */

    Test_mhsi_LanguageChange_DestroySems();
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Test SI language change during initial acquisition is done */
static void Test_mhsi_LanguageChange_TestCase_ChangeDuringInitialAcquisition(void)
{
    MHSI_CUNIT_STATUS   mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status       = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status_lang  = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_TestCase_ChangeDuringInitialAcquisition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_LanguageChange_InitSems();
    Test_mhsi_LanguageChange_AddServiceLineup();
    Test_mhsi_LanguageChange_ConfigureAcquisition(&f_mhsi_dual_memory, TEST_MHSI_SCHEDULE_DEPTH, true);
    Test_mhsi_LanguageChange_RegisterListeners();

    /* Reset internal test variables */
    f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
    f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

    mhsi_cunit_status = TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs(TEST_MHSI_DB_PATH, TEST_MHSI_LANGUAGE_1, TEST_MHSI_LANGUAGE_2);
    TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));

    if (MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
    {
        /* Start the MHSI component */
        mhsi_status = MHSI_API_Start(TEST_MHSI_LANGUAGE_1, MHSI_CUNIT_TEMP_XCONNECTION);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

        /* Wait for the very first update to schedule, not completion */
        Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_updated, 120U);

        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED);
        TEST_ASSERT_EQUAL(f_test_mhsi_service_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);

        /* Reset internal test variables */
        f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
        f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

        /* Change language while initial acquisition is still in progress */
        mhsi_status_lang = MHSI_API_SetSILanguage(TEST_MHSI_LANGUAGE_2);
        TEST_ASSERT_EQUAL(mhsi_status_lang, MHSI_API_STATUS_OK);

        /* Wait for schedule update for the new language */
        Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_completed, 120U);
        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

        if ((f_test_mhsi_schedule_status == MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED) &&
            (mhsi_status_lang == MHSI_API_STATUS_OK))
        {
            Test_mhsi_LanguageChange_CheckEventsLanguage(SYSTEMLANG_TO_NUMBER('e', 'n', 'g'));
        }
    }

    Test_mhsi_LanguageChange_UnregisterListeners();

    /* Stop the MHSI component */
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    /* delay added after MHSI_API_Stop() so that enough time to cancel all the
     * request given to collect the files
     */
    sleep(30); /* 30sec delay */

    Test_mhsi_LanguageChange_DestroySems();
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Test SI language change during update */
static void Test_mhsi_LanguageChange_TestCase_ChangeDuringUpdate(void)
{
    MHSI_CUNIT_STATUS   mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status       = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status_lang  = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_TestCase_ChangeDuringUpdate"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_LanguageChange_InitSems();
    Test_mhsi_LanguageChange_AddServiceLineup();
    Test_mhsi_LanguageChange_ConfigureAcquisition(&f_mhsi_dual_memory, TEST_MHSI_SCHEDULE_DEPTH, true);
    Test_mhsi_LanguageChange_RegisterListeners();

    /* Reset internal test variables */
    f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
    f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

    mhsi_cunit_status = TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs(TEST_MHSI_DB_PATH, TEST_MHSI_LANGUAGE_1, TEST_MHSI_LANGUAGE_2);
    TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));

    if (MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
    {
        Test_mhsi_LanguageChange_ConfigureMonitorModule(TEST_MHSI_DB_UPDATE_PATH, 101);

        /* Start the MHSI component */
        mhsi_status = MHSI_API_Start(TEST_MHSI_LANGUAGE_1, MHSI_CUNIT_TEMP_XCONNECTION);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

        /* Wait for schedule acquisition to complete */
        Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_completed, 120U);

        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
        TEST_ASSERT_EQUAL(f_test_mhsi_service_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);

        /* Reset internal test variables */
        f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
        f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

        (void)sleep(10u);
        MHSI_CUNIT_LOG_INFO(("Starting update test"));

        f_test_mhsi_update_now = true;

        mhsi_cunit_status = TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs(TEST_MHSI_DB_UPDATE_PATH, TEST_MHSI_LANGUAGE_1, TEST_MHSI_LANGUAGE_2);
        TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));

#if 0
        /* Wait for schedule segment deletion */
        rv = Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_deleted, 60u);
        TEST_ASSERT_EQUAL(rv, 0);
#endif
        MHSI_CUNIT_LOG_INFO(("Sleeping for 15"));
        (void)sleep(15u);

        /* Change language while update is still in progress */
        mhsi_status_lang = MHSI_API_SetSILanguage(TEST_MHSI_LANGUAGE_2);
        TEST_ASSERT_EQUAL(mhsi_status_lang, MHSI_API_STATUS_OK);

        /* Wait for schedule acquisition to complete */
        Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_completed, 120u);

        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

        if ((f_test_mhsi_schedule_status == MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED) &&
            (mhsi_status_lang == MHSI_API_STATUS_OK))
        {
            Test_mhsi_LanguageChange_CheckEventsLanguage(SYSTEMLANG_TO_NUMBER('e', 'n', 'g'));
        }
    }

    Test_mhsi_LanguageChange_UnregisterListeners();

    /* Stop the MHSI component */
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    /* delay added after MHSI_API_Stop() so that enough time to cancel all the
     * request given to collect the files
     */
    sleep(30); /* 30sec delay */

    Test_mhsi_LanguageChange_DestroySems();
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Test SI language change during update over update */
static void Test_mhsi_LanguageChange_TestCase_ChangeDuringUpdateOverUpdate(void)
{
    MHSI_CUNIT_STATUS   mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status       = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status_lang  = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_TestCase_ChangeDuringUpdateOverUpdate"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_LanguageChange_InitSems();
    Test_mhsi_LanguageChange_AddServiceLineup();
    Test_mhsi_LanguageChange_ConfigureAcquisition(&f_mhsi_dual_memory, TEST_MHSI_SCHEDULE_DEPTH, true);
    Test_mhsi_LanguageChange_RegisterListeners();

    /* Reset internal test variables */
    f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
    f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

    mhsi_cunit_status = TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs(TEST_MHSI_DB_PATH, TEST_MHSI_LANGUAGE_1, TEST_MHSI_LANGUAGE_2);
    TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));

    if (MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
    {
        Test_mhsi_LanguageChange_ConfigureMonitorModule(TEST_MHSI_DB_UPDATE_PATH, 101);

        /* Start the MHSI component */
        mhsi_status = MHSI_API_Start(TEST_MHSI_LANGUAGE_1, MHSI_CUNIT_TEMP_XCONNECTION);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

        /* Wait for schedule acquisition to complete */
        Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_completed, 120U);

        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
        TEST_ASSERT_EQUAL(f_test_mhsi_service_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);

        /* Reset internal test variables */
        f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
        f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

        (void)sleep(10u);
        MHSI_CUNIT_LOG_INFO(("Starting update test"));

        /* Start update */
        f_test_mhsi_update_now = true;

        mhsi_cunit_status = TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs(TEST_MHSI_DB_UPDATE_PATH, TEST_MHSI_LANGUAGE_1, TEST_MHSI_LANGUAGE_2);
        TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));

        Test_mhsi_LanguageChange_ConfigureMonitorModule(TEST_MHSI_DB_UPDATE2_PATH, 201);
#if 0
        /* Wait for schedule segment deletion */
        rv = Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_deleted, 60u);
        TEST_ASSERT_EQUAL(rv, 0);
#endif
        /* Reset internal test variables */
        f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
        f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

        MHSI_CUNIT_LOG_INFO(("Starting second update test"));
        (void)sleep(10u);

        f_test_mhsi_update_now = true;
        mhsi_cunit_status = TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs(TEST_MHSI_DB_UPDATE2_PATH, TEST_MHSI_LANGUAGE_1, TEST_MHSI_LANGUAGE_2);
        TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
#if 0
        /* Wait for schedule segment deletion */
        rv = Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_deleted, 60u);
        TEST_ASSERT_EQUAL(rv, 0);
#endif

        MHSI_CUNIT_LOG_INFO(("Sleeping for 15"));
        (void)sleep(15u);

        /* Change language while update is still in progress */
        mhsi_status_lang = MHSI_API_SetSILanguage(TEST_MHSI_LANGUAGE_2);
        TEST_ASSERT_EQUAL(mhsi_status_lang, MHSI_API_STATUS_OK);

        /* Wait for schedule acquisition to complete */
        Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_completed, 120u);

        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

        if ((f_test_mhsi_schedule_status == MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED) &&
            (mhsi_status_lang == MHSI_API_STATUS_OK))
        {
            Test_mhsi_LanguageChange_CheckEventsLanguage(SYSTEMLANG_TO_NUMBER('e', 'n', 'g'));
        }
    }

    Test_mhsi_LanguageChange_UnregisterListeners();

    /* Stop the MHSI component */
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    /* delay added after MHSI_API_Stop() so that enough time to cancel all the
     * request given to collect the files
     */
    sleep(30); /* 30sec delay */

    Test_mhsi_LanguageChange_DestroySems();
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Test SI language during MHSI is suspended */
static void Test_mhsi_LanguageChange_TestCase_ChangeDuringSuspend(void)
{
    MHSI_CUNIT_STATUS   mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status       = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status_lang  = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_TestCase_ChangeAfterInitialAcquisition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_LanguageChange_InitSems();
    Test_mhsi_LanguageChange_AddServiceLineup();
    Test_mhsi_LanguageChange_ConfigureAcquisition(&f_mhsi_dual_memory, TEST_MHSI_SCHEDULE_DEPTH, true);
    Test_mhsi_LanguageChange_SuspendResumeCfg();
    Test_mhsi_LanguageChange_RegisterListeners();

    /* Reset internal test variables */
    f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
    f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

    mhsi_cunit_status = TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs(TEST_MHSI_DB_PATH, TEST_MHSI_LANGUAGE_1, TEST_MHSI_LANGUAGE_2);
    TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));

    if (MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
    {
        /* Start the MHSI component */
        mhsi_status = MHSI_API_Start(TEST_MHSI_LANGUAGE_1, MHSI_CUNIT_TEMP_XCONNECTION);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

        /* Wait for service acquisition to complete - DB is broken, so this will not work */
        /* Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_service_acq_updated, 60U); */

        /* Wait for schedule acquisition to complete */
        Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_completed, 120U);

        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
        TEST_ASSERT_EQUAL(f_test_mhsi_service_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);

 /*       if (f_test_mhsi_schedule_status == MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED)
        {
            Test_mhsi_LanguageChange_CheckEventsLanguage(SYSTEMLANG_TO_NUMBER('d', 'u', 't'));
        }
*/
        /* Suspend, change language and resume */
        MHSI_CUNIT_LOG_INFO(("Suspend MHSI"));
        mhsi_status = MHSI_API_Suspend();
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        (void)sleep(TEST_MHSI_SUSPEND_TIMEOUT);

        /* Reset internal test variables */
        f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
        f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

        /* Change language */
        mhsi_status_lang = MHSI_API_SetSILanguage(TEST_MHSI_LANGUAGE_2);
        TEST_ASSERT_EQUAL(mhsi_status_lang, MHSI_API_STATUS_OK);

        MHSI_CUNIT_LOG_INFO(("Resume MHSI"));
        mhsi_status = MHSI_API_Resume();
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        if (mhsi_status_lang == MHSI_API_STATUS_OK)
        {
            /* Wait for schedule update for the new language */
            Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_completed, 120U);
            TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
            /* Make sure service listener was not touched */
            TEST_ASSERT_EQUAL(f_test_mhsi_service_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END);

            if (f_test_mhsi_schedule_status == MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED)
            {
                Test_mhsi_LanguageChange_CheckEventsLanguage(SYSTEMLANG_TO_NUMBER('e', 'n', 'g'));
            }
        }
    }

    Test_mhsi_LanguageChange_UnregisterListeners();

    /* Stop the MHSI component */
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    /* delay added after MHSI_API_Stop() so that enough time to cancel all the
     * request given to collect the files
     */
    sleep(30); /* 30sec delay */

    Test_mhsi_LanguageChange_DestroySems();
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/* Test SI language during MHSI is suspended and also re-configured */
static void Test_mhsi_LanguageChange_TestCase_ChangeDuringSuspendAndConfigure(void)
{
    MHSI_CUNIT_STATUS   mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status       = MHSI_API_STATUS_NOT_OK;
    MHSI_API_STATUS     mhsi_status_lang  = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_LanguageChange_TestCase_ChangeDuringSuspendAndConfigure"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_LanguageChange_InitSems();
    Test_mhsi_LanguageChange_AddServiceLineup();

    /* Configure just for service acuisition */
    Test_mhsi_LanguageChange_ConfigureAcquisition(&f_mhsi_single_memory, 0u, false);

    Test_mhsi_LanguageChange_SuspendResumeCfg();
    Test_mhsi_LanguageChange_RegisterListeners();

    /* Reset internal test variables */
    f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
    f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

    mhsi_cunit_status = TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs(TEST_MHSI_DB_PATH, TEST_MHSI_LANGUAGE_1, TEST_MHSI_LANGUAGE_2);
    TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_MHSI_BB_ConfigureMocks, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));

    if (MHSI_CUNIT_STATUS_OK == mhsi_cunit_status)
    {
        /* Start the MHSI component */
        mhsi_status = MHSI_API_Start(TEST_MHSI_LANGUAGE_1, MHSI_CUNIT_TEMP_XCONNECTION);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

        /* Wait for service acquisition to complete */
        Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_service_acq_updated, 60U);
        TEST_ASSERT_EQUAL(f_test_mhsi_service_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);

        Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_completed, 120U);
        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

        /* Suspend, configure for schedule acquisition and resume */
        MHSI_CUNIT_LOG_INFO(("Suspend MHSI"));
        mhsi_status = MHSI_API_Suspend();
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        (void)sleep(TEST_MHSI_SUSPEND_TIMEOUT);

        /* Reset internal test variables */
        f_test_mhsi_service_status  = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END;
        f_test_mhsi_schedule_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END;

        /* Configure for schedule acquisition */
        Test_mhsi_LanguageChange_ConfigureAcquisition(&f_mhsi_dual_memory, TEST_MHSI_SCHEDULE_DEPTH, true);

        /* Change language */
        mhsi_status_lang = MHSI_API_SetSILanguage(TEST_MHSI_LANGUAGE_2);
        TEST_ASSERT_EQUAL(mhsi_status_lang, MHSI_API_STATUS_OK);

        MHSI_CUNIT_LOG_INFO(("Resume MHSI"));
        mhsi_status = MHSI_API_Resume();
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        /* Wait for schedule acquisition to complete */
        Test_mhsi_LanguageChange_WaitForResponse(&f_test_mhsi_schedule_completed, 120U);
        TEST_ASSERT_EQUAL(f_test_mhsi_schedule_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

        /* Make sure service listener was not touched */
        TEST_ASSERT_EQUAL(f_test_mhsi_service_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_END);
    }

    Test_mhsi_LanguageChange_UnregisterListeners();

    /* Stop the MHSI component */
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    /* delay added after MHSI_API_Stop() so that enough time to cancel all the
     * request given to collect the files
     */
    sleep(30); /* 30sec delay */

    Test_mhsi_LanguageChange_DestroySems();
    MHSI_CUNIT_LOG_FN_EXIT(0);
}


/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_LanguageChange,
 * Get SI language change test cases.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_LanguageChange(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[15];

    static CU_TestInfo test_client[] =
    {
        { "[Lang. Change] Disable Service BinXML Support",
          Test_mhsi_LanguageChange_TestCase_DisableServiceBinxmlSupport     },

        { "[Lang. Change] Language Change after initial acq.",
          Test_mhsi_LanguageChange_TestCase_ChangeAfterInitialAcquisition   },
        { "[Lang. Change] Language Change during initial acq.",
          Test_mhsi_LanguageChange_TestCase_ChangeDuringInitialAcquisition  },
        { "[Lang. Change] Language Change during suspend",
          Test_mhsi_LanguageChange_TestCase_ChangeDuringSuspend             },
        { "[Lang. Change] Language Change during suspend and configure",
          Test_mhsi_LanguageChange_TestCase_ChangeDuringSuspendAndConfigure },
        { "[Lang. Change] Language Change during update",
          Test_mhsi_LanguageChange_TestCase_ChangeDuringUpdate              },
        { "[Lang. Change] Language Change during update over update",
          Test_mhsi_LanguageChange_TestCase_ChangeDuringUpdateOverUpdate    },



        { "[Lang. Change] Enable Service BinXML Support",
          Test_mhsi_LanguageChange_TestCase_EnableServiceBinxmlSupport      },
        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_LanguageChange", SuiteCommonInitFunc, SuiteCommonCleanUpFunc, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_LanguageChange"));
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

