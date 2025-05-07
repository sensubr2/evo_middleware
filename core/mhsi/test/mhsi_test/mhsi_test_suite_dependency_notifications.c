/*****************************************************************************
 *	File name : mhsi_test_suite_dependency_notifications.c
 *	Purpose	  : This file contains suite definitions for tests to
 *              verify arrival of dependency notifications.
 *
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <semaphore.h>
#include <time.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"

/* mhsi */
/* MHSI API Includes  */
#include "apimhsi.h"

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"

#include "mhsi_qc_iftocc.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_depth_decider.h"
#include "mhsi_log.h"

/* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* mock */
#include "mhc_mock_internal.h"
#include "mhc_mock_config.h"

/* mhsi test */
#include "mhsi_test_internal.h"


/******************************** macros **********************************/
#define TEST_MHSI_DEPNDCY_NOTFCN_MIN_DEPTH                 (24U)

#define TEST_MHSI_DEPNDCY_NOTFCN_DEFAULT_DEPTH             (168U)
#define TEST_MHSI_DEPNDCY_NOTFCN_SCHEDULE_START_TIME (1325700000U)
#define TEST_MHSI_DEPNDCY_NOTFCN_SCHEDULE_END_TIME   (TEST_MHSI_DEPNDCY_NOTFCN_SCHEDULE_START_TIME + (TEST_MHSI_DEPNDCY_NOTFCN_DEFAULT_DEPTH * 3600U))

#define TEST_MHSI_DEPNDCY_NOTFCN_NUM_SEGMENTS              (4U)

#define TEST_MHSI_DEPNDCY_NOTFCN_NUM_FILES                 (14U)
#define TEST_MHSI_DEPNDCY_NOTFCN_SRC_FILE_PATH             ("/NDS/test/upc_db/config_acqu/")
#define TEST_MHSI_DEPNDCY_NOTFCN_DIR_DB_PATH               ("/NDS/test/upc_db/config_acqu/directory.db")


#define TEST_MHSI_DEPNDCY_NOTFCN_TIMEOUT                   (60U)

#define TEST_MHSI_DEPNDCY_NOTFCN_SVC_ID                    (102U)
#define TEST_MHSI_DEPNDCY_NOTFCN_TS_ID                     (65501U)
#define TEST_MHSI_DEPNDCY_NOTFCN_NET_ID                    (1U)

#define TEST_MHSI_DEPNDCY_NOTFCN_SIZE_DEFAULT              (20800U)

#define TEST_MHSI_DEPNDCY_NOTFCN_RAM_PATH                  ("/NDS/MHSI/")
#define TEST_MHSI_DEPNDCY_NOTFCN_HDD_PATH                  ("/NDS/etc/")
#define TEST_MHSI_DEPENDCY_NOTCFN_MAX_RAM_SEG              (1U)
#define TEST_MHSI_DEPENDCY_NOTCFN_MAX_HDD_SEG              (255U)

#define TEST_MHSI_DEPNDCY_NOTFCN_APPLICATION_PID           (141U)

#define TEST_MHSI_DEPNDCY_NOTFCN_MAX_RESULTS_REQD          (30U)


static void Test_MHSI_DepndcyNotfcn_ScheduleInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                                         MHSI_API_SCHEDULE_INFO* schedule_info);

static void Test_MHSI_DepndcyNotfcn_ServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                    MHSI_API_SERVICE_ACQUISITION_INFO *svc_acquisition_info);

/******************************** file scope variables **********************************/

static sem_t           f_test_mhsi_depndcy_notfcn_sem;
static sem_t           f_test_mhsi_depndcy_notfcn_sem_2;
static MHSI_API_SCHEDULE_INFO_NOTIFICATION f_test_mhsi_depndcy_notfcn_status;
static bool f_test_mhsi_depndcy_notfcn_wait_for_seg_update = false;
static bool f_test_mhsi_depndcy_notfcn_no_binxml = false;
static bool f_test_mhsi_depndcy_notfcn_delayed_binxml = false;

static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_depndcy_notfcn_dual_storage[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_DEPNDCY_NOTFCN_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_DEPNDCY_NOTFCN_RAM_PATH,
      TEST_MHSI_DEPENDCY_NOTCFN_MAX_RAM_SEG,
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_DEPNDCY_NOTFCN_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_DEPNDCY_NOTFCN_HDD_PATH,
      TEST_MHSI_DEPENDCY_NOTCFN_MAX_RAM_SEG,
    }
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_depndcy_notfcn_dual_memory =
{
    2U,
    &f_mhsi_depndcy_notfcn_dual_storage[0]
};

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_DEPNDCY_NOTFCN_dual_path =
{
    TEST_MHSI_DEPNDCY_NOTFCN_APPLICATION_PID,
    TEST_MHSI_DEPNDCY_NOTFCN_DEFAULT_DEPTH,
    TEST_MHSI_DEPNDCY_NOTFCN_MIN_DEPTH,
    &f_mhsi_depndcy_notfcn_dual_memory
};

static TEST_MHSI_START_PARAMS  f_mhsi_depndcy_notfcn_start_params =
{
    Test_MHSI_DepndcyNotfcn_ScheduleInfoListener,
    &f_mhsi_test_DEPNDCY_NOTFCN_dual_path,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    Test_MHSI_DepndcyNotfcn_ServiceAcquisitionListener
};


typedef MHSI_API_STATUS (*TEST_DEPNDCY_NOTFCN_CALLBACK)(void);

/*********************************************************************************
 *                            Private Functions                                  *
 *********************************************************************************/

static int TEST_WaitForResponse(sem_t      *p_sem,
                                int         timeout)
{
    struct timespec ts;
    int             rv = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_WaitForResponse"));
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

static MHSI_CUNIT_STATUS Test_mhsi_DepndcyNotfcn_OpenModuleByName(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_DepndcyNotfcn_OpenModuleByName"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL; /* currently not used */

    open_mod_byname_param.file_details_cfg.file_count = TEST_MHSI_DEPNDCY_NOTFCN_NUM_FILES;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path, TEST_MHSI_DEPNDCY_NOTFCN_SRC_FILE_PATH);

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"eng-strings-segment1.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"events-segment0.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"group.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"binxml-content-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;
    if(true == f_test_mhsi_depndcy_notfcn_no_binxml)
    {
        open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_ACQUISITION_FAILED;
    }

    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 5;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;
    if(true == f_test_mhsi_depndcy_notfcn_delayed_binxml)
    {
       open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
       open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 30U * 1000U;
    }

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-group-v00003.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment2.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"eng-strings-segment3.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"events-segment2.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment3.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = 0;


    open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
    return(status);
}


/*------------------------------------------------------------------------------
 * Test_MHSI_DepndcyNotfcn_PerformCycle
 * While shcedule is being acquired, query for events and verify that partial results are give.
 *------------------------------------------------------------------------------
 */
static MHSI_API_STATUS Test_MHSI_DepndcyNotfcn_PerformCycle(TEST_MHSI_OPEN_MODULE_BY_NAME  test_open_mod_by_name,
                                                            TEST_MHSI_START_PARAMS        *test_start_params,
                                                            TEST_DEPNDCY_NOTFCN_CALLBACK   test_callback)
{

    MHSI_API_STATUS     mhsi_status = MHSI_API_STATUS_OK;
    MHSI_CUNIT_STATUS   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_DepndcyNotfcn_PerformCycle"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Configure Mock MHC APIs */
    mhsi_cunit_status = ConfigAcquisition_TestcaseCfg(test_open_mod_by_name);
    TEST_ASSERT_EQUAL(mhsi_cunit_status, MHSI_CUNIT_STATUS_OK);

    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {
        /* Register Schedule Info Listener, configure acquisition parameters and Do MHSI Satrt */
        mhsi_status |= Test_MHSI_SchInfoListConfigAndStart(test_start_params);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    }

    if(NULL != test_callback)
    {
        mhsi_status |= test_callback();
        TEST_ASSERT_EQUAL(MHSI_API_STATUS_OK, mhsi_status);
    }

    mhsi_status |= MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_DEPNDCY_NOTFCN_TIMEOUT/2U);

    mhsi_status |= MHSI_API_UnRegisterScheduleInfoListener(test_start_params->schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(mhsi_status);

    return mhsi_status;
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSI_DepndcyNotfcn_ServiceAcquisitionListener
 *
 * Brief         : the service acquisition listener, listener will be called when the
 *                  schedule info is getting changed.
 *------------------------------------------------------------------------------------
 */
static void Test_MHSI_DepndcyNotfcn_ServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                    MHSI_API_SERVICE_ACQUISITION_INFO *svc_acquisition_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_DepndcyNotfcn_ServiceAcquisitionListener"));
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
            MHSI_CUNIT_LOG_INFO(("default case"));
            break;
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSI_DepndcyNotfcn_ScheduleInfoListener
 *
 * Brief         : the schedule info listener, listener will be called when the
 *                  schedule info is getting changed.
 *------------------------------------------------------------------------------------
 */
static void Test_MHSI_DepndcyNotfcn_ScheduleInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                    MHSI_API_SCHEDULE_INFO* schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_DepndcyNotfcn_ScheduleInfoListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(schedule_info_notification)
    {
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED"));
            if(true == f_test_mhsi_depndcy_notfcn_wait_for_seg_update)
            {
                f_test_mhsi_depndcy_notfcn_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED;
                sem_post(&f_test_mhsi_depndcy_notfcn_sem);
                sem_wait(&f_test_mhsi_depndcy_notfcn_sem_2);
            }
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE"));
            f_test_mhsi_depndcy_notfcn_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE;
            sem_post(&f_test_mhsi_depndcy_notfcn_sem);
            sem_wait(&f_test_mhsi_depndcy_notfcn_sem_2);
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED"));
            f_test_mhsi_depndcy_notfcn_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED;
            sem_post(&f_test_mhsi_depndcy_notfcn_sem);
            sem_wait(&f_test_mhsi_depndcy_notfcn_sem_2);
            break;

        default:
            MHSI_CUNIT_LOG_INFO(("default case"));
            break;
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

/*
* @brief verify that expected notifications arrive in proper order.
*/
static MHSI_API_STATUS test_DependcyNotfcn_VerifyAllArriveInOrder(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite_DepndcyNotfcn_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* wait for segment update */
    f_test_mhsi_depndcy_notfcn_wait_for_seg_update = true;

    if(0 != TEST_WaitForResponse(&f_test_mhsi_depndcy_notfcn_sem,
                                 TEST_MHSI_DEPNDCY_NOTFCN_TIMEOUT))
    {
        TEST_ASSERT_EQUAL(0,1);
        status |= MHSI_API_STATUS_NOT_OK;
    }
    else
    {
        TEST_ASSERT_EQUAL(f_test_mhsi_depndcy_notfcn_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED);
        f_test_mhsi_depndcy_notfcn_wait_for_seg_update = false;
        sem_post(&f_test_mhsi_depndcy_notfcn_sem_2);

    }

    if(false == f_test_mhsi_depndcy_notfcn_no_binxml)
    {
        /* wait for extended info */
        if(0 != TEST_WaitForResponse(&f_test_mhsi_depndcy_notfcn_sem,
                                     TEST_MHSI_DEPNDCY_NOTFCN_TIMEOUT))
        {
            TEST_ASSERT_EQUAL(0,1);
            status |= MHSI_API_STATUS_NOT_OK;
        }
        else
        {
            TEST_ASSERT_EQUAL(f_test_mhsi_depndcy_notfcn_status,
                              MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE);
            sem_post(&f_test_mhsi_depndcy_notfcn_sem_2);
        }

        /* wait for schedule complete */
        if(0 != TEST_WaitForResponse(&f_test_mhsi_depndcy_notfcn_sem,
                                 TEST_MHSI_DEPNDCY_NOTFCN_TIMEOUT))
        {
            TEST_ASSERT_EQUAL(0,1);
            status |= MHSI_API_STATUS_NOT_OK;
        }
        else
        {
            TEST_ASSERT_EQUAL(f_test_mhsi_depndcy_notfcn_status,
                              MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
            sem_post(&f_test_mhsi_depndcy_notfcn_sem_2);
        }
    }
    else
    {
        if(-1 != TEST_WaitForResponse(&f_test_mhsi_depndcy_notfcn_sem,
                                     TEST_MHSI_DEPNDCY_NOTFCN_TIMEOUT))
        {
            TEST_ASSERT_EQUAL(-1,0);
            status |= MHSI_API_STATUS_NOT_OK;
        }
    }

    MHSI_CUNIT_LOG_FN_EXIT(status);

    return (status);
}

/*
* @brief verify that all expected notifications arrive in proper order.
*/
static void Test_MHSI_DepndcyNotfcn_VerifyExtendedInfoArrives(void)
{
    MHSI_API_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_DepndcyNotfcn_VerifyExtendedInfoArrives"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_test_mhsi_depndcy_notfcn_delayed_binxml = false;
    f_test_mhsi_depndcy_notfcn_no_binxml = false;
    status = Test_MHSI_DepndcyNotfcn_PerformCycle(Test_mhsi_DepndcyNotfcn_OpenModuleByName,
                                                  &f_mhsi_depndcy_notfcn_start_params,
                                                  test_DependcyNotfcn_VerifyAllArriveInOrder);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*
* @brief Verify that all expected notifications arrive in proper order
*        inspite of delayed acquisition of binxml.
*/
static void Test_MHSI_DepndcyNotfcn_VerifyExtendedInfoArrives_DelayedBinxml(void)
{
    MHSI_API_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_DepndcyNotfcn_VerifyExtendedInfoArrives_DelayedBinxml"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_test_mhsi_depndcy_notfcn_delayed_binxml = true;
    f_test_mhsi_depndcy_notfcn_no_binxml = false;

    status = Test_MHSI_DepndcyNotfcn_PerformCycle(Test_mhsi_DepndcyNotfcn_OpenModuleByName,
                                                  &f_mhsi_depndcy_notfcn_start_params,
                                                  test_DependcyNotfcn_VerifyAllArriveInOrder);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*
* @brief Verify that only segment update notification is received
*        due to no binxml.
*/
static void Test_MHSI_DepndcyNotfcn_VerifyNoExtendedInfo_NoBinxml(void)
{
    MHSI_API_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_DepndcyNotfcn_VerifyNoExtendedInfo_NoBinxml"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_test_mhsi_depndcy_notfcn_delayed_binxml = false;
    f_test_mhsi_depndcy_notfcn_no_binxml = true;

    status = Test_MHSI_DepndcyNotfcn_PerformCycle(Test_mhsi_DepndcyNotfcn_OpenModuleByName,
                                                  &f_mhsi_depndcy_notfcn_start_params,
                                                  test_DependcyNotfcn_VerifyAllArriveInOrder);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static int Suite_DepndcyNotfcn_Init(void)
/******************************************************************************/
{
    int retval = -1;
    SYSTEMTIME_CLOCK_CALENDAR clock_cal;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite_DepndcyNotfcn_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (0 != sem_init(&f_test_mhsi_depndcy_notfcn_sem, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED"));
    }
    else if (0 != sem_init(&f_test_mhsi_depndcy_notfcn_sem_2, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED"));
    }
    else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(TEST_MHSI_DEPNDCY_NOTFCN_SCHEDULE_START_TIME,
                                                                              &clock_cal))
    {
        MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_ConvertTimeDateToClockCalendar() FAILED"));
    }
    else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_SetTime(&clock_cal,
                                                       0))
    {
        MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_SetTime() FAILED"));
    }
    else
    {
        retval = 0U;
    }

    MHSI_CUNIT_LOG_FN_EXIT(retval);

    return (retval);
}

/******************************************************************************/
static int Suite_DepndcyNotfcn_CleanUp(void)
/******************************************************************************/
{
    (void)sem_destroy(&f_test_mhsi_depndcy_notfcn_sem);
    (void)sem_destroy(&f_test_mhsi_depndcy_notfcn_sem_2);

    return 0;
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_DepndcyNotfcn,
 * Initialize MHSI Run Levels and MHSI Component.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_DepndcyNotfcn(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[10];

    static CU_TestInfo test_client[] =
    {
        { "[DepndcyNotfcn]Verify all notifications arrive in order",       Test_MHSI_DepndcyNotfcn_VerifyExtendedInfoArrives},
        { "[DepndcyNotfcn]Verify all notifications arrive in order - delayed binxml",    Test_MHSI_DepndcyNotfcn_VerifyExtendedInfoArrives_DelayedBinxml},
        { "[DepndcyNotfcn]Verify extended info doesn't arrive - no binxml",    Test_MHSI_DepndcyNotfcn_VerifyNoExtendedInfo_NoBinxml},
        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_DepndcyNotfcn", Suite_DepndcyNotfcn_Init, Suite_DepndcyNotfcn_CleanUp, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_DepndcyNotfcn"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitequery);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}



