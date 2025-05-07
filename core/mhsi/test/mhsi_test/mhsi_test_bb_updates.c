
/*****************************************************************************
 *	File name : mhsi_test_suite_def.c
 *	Purpose	  : This file contains suite definitions.
 *
 *
 *****************************************************************************/

/* ANSI */
#include "mhsi_test_bb_updates.h"


#define CMD_TO_STRING(cmd)   (f_test_mhsi_bb_command_handler[(cmd)].cmd_string)

#define CMD_SLEEP(time)       do{                                                                   \
                                    MHSI_CUNIT_LOG_INFO(("Sleeping for for %d seconds", (time)));   \
                                    (void)sleep((time));                                            \
                                }while(0);                                                          \

#define TEST_WaitForSem(a,b)   TEST_WaitForSem_D(#a, a, b)

#define Test_PostSem(a)        Test_PostSem_D(#a, a)



typedef MHSI_CUNIT_STATUS (*TEST_MHSI_BB_UPD_COMMAND_EXECUTE)(void *params);

typedef struct TEST_MHSI_BB_UPD_COMMAND_HANDLER_TYPE
{
    char *cmd_string;
    TEST_MHSI_BB_UPD_COMMAND_EXECUTE execute;
}TEST_MHSI_BB_UPD_COMMAND_HANDLER;

extern MHSI_CUNIT_STATUS ConfigAcquisition_TestcaseCfg(TEST_MHSI_OPEN_MODULE_BY_NAME open_module_by_name);

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_configure(void *params);
static MHSI_CUNIT_STATUS test_mhsi_bb_upd_start_mhsi(void *params);
static MHSI_CUNIT_STATUS test_mhsi_bb_upd_set_partition_available(void *params);
static MHSI_CUNIT_STATUS test_mhsi_bb_upd_set_partition_forced_unavailable(void *params);
static MHSI_CUNIT_STATUS test_mhsi_bb_upd_wait_for_disk_request(void *params);
static MHSI_CUNIT_STATUS test_mhsi_bb_upd_wait_for_disk_finished(void *params);
static MHSI_CUNIT_STATUS test_mhsi_bb_upd_set_num_seg_to_wait(void *params);
static MHSI_CUNIT_STATUS test_mhsi_bb_upd_wait_num_seg(void *params);

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_stop_mhsi(void *params);
static MHSI_CUNIT_STATUS test_mhsi_bb_upd_wait_service_acqu_complete(void *params);
static MHSI_CUNIT_STATUS test_mhsi_bb_upd_wait_acqu_complete(void *params);
static MHSI_CUNIT_STATUS test_mhsi_bb_upd_trigger_update(void *params);
static MHSI_CUNIT_STATUS test_mhsi_bb_upd_verify_schedule(void* params);

static TEST_MHSI_BB_UPD_COMMAND_HANDLER f_test_mhsi_bb_command_handler[] =
{
    {
        "TEST_MHSI_BB_UPD_STEP_CONFIGURE",
        test_mhsi_bb_upd_configure
    },
    {
        "TEST_MHSI_BB_UPD_STEP_START_MHSI",
        test_mhsi_bb_upd_start_mhsi
    },
    {
        "TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE",
        test_mhsi_bb_upd_set_partition_available
    },
    {
        "TEST_MHSI_BB_UPD_STEP_SET_PARTITION_FORCED_UNAVAILABLE",
        test_mhsi_bb_upd_set_partition_forced_unavailable
    },
    {
        "TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST",
        test_mhsi_bb_upd_wait_for_disk_request
    },
    {
        "TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED",
        test_mhsi_bb_upd_wait_for_disk_finished
    },
    {
        "TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE",
        test_mhsi_bb_upd_wait_service_acqu_complete
    },
    {
        "TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT",
        test_mhsi_bb_upd_set_num_seg_to_wait
    },
    {
        "TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG",
        test_mhsi_bb_upd_wait_num_seg
    },
    {
        "TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE",
        test_mhsi_bb_upd_wait_acqu_complete
    },
    {
        "TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE",
        test_mhsi_bb_upd_trigger_update
    },
    {
        "TEST_MHSI_BB_UPD_STEP_VERIFY_SCHEDULE",
        test_mhsi_bb_upd_verify_schedule
    },
    {
        "TEST_MHSI_BB_UPD_STEP_SLEEP",
        NULL//test_mhsi_bb_upd_sleep
    },
    {
        "TEST_MHSI_BB_UPD_STEP_STOP_MHSI",
        test_mhsi_bb_upd_stop_mhsi
    }
};


static sem_t           f_test_mhsi_bb_upd_acqu_complete;
static sem_t           f_test_mhsi_bb_upd_ext_info_available;
static sem_t           f_test_mhsi_bb_upd_disk_req_arrived;
static sem_t           f_test_mhsi_bb_upd_disk_fin_arrived;
static sem_t           f_test_mhsi_bb_upd_num_seg_requested;
static sem_t           f_test_mhsi_bb_upd_svc_db_requested;
static sem_t           f_test_mhsi_bb_upd_svc_acqu_complete;
static sem_t           f_test_mhsi_bb_upd_unblock_mock_cb;

static uint32_t        f_test_mhsi_bb_upd_sems_waited = 0U;
static uint32_t        f_test_mhsi_bb_upd_sems_posted = 0U;

static uint32_t        f_test_mhsi_bb_upd_num_seg_to_wait = 0U;
static uint32_t        f_test_mhsi_bb_upd_num_seg_arrived = 0U;
static uint32_t        f_test_mhsi_bb_upd_config_partition_index = 0U;

static bool f_test_mhsi_bb_upd_update_now = false;

MHSI_API_SCHEDULE_INFO_NOTIFICATION f_test_mhsi_bb_upd_acqu_status = 0;
MHSI_API_SERVICE_ACQUISITION_NOTIFICATION f_test_mhsi_bb_upd_scv_acqu_status = 0;

static uint32_t                            f_test_mhsi_bb_upd_file_info_indx;
static uint32_t                            f_test_bb_upd_dir_db_hdl = 0x1000U;
static MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS f_test_mhsi_bb_upd_open_mod_byname_param;

/*
static MHSI_API_SERVICE_REF f_test_mhsi_updates_service_ref =
{
    TEST_MHSI_UPDATES_SVC_ID,
    TEST_MHSI_UPDATES_TS_ID,
    TEST_MHSI_UPDATES_NET_ID
};
*/
/****************************** prototypes *************************************/


/*********************************************************************************
 *                            Private Functions                                  *
 *********************************************************************************/

static int TEST_WaitForSem_D(char *      sem_name,
                           sem_t      *p_sem,
                           int         timeout)
{
    struct timespec ts;
    int             rv = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_WaitForSem_D"));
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
            f_test_mhsi_bb_upd_sems_waited++;
            rv = 0;
            MHSI_CUNIT_LOG_INFO(("waited for %s", sem_name));
        }
        else
        {
            MHSI_CUNIT_LOG_ERR(("sem_timedwait() FAILED for %s", sem_name));
            TEST_ASSERT_EQUAL(0, 1);
        }
    }
    MHSI_CUNIT_LOG_FN_EXIT(rv);

    return rv;
}

static void Test_PostSem_D(char *sem_name, sem_t *semaphore_to_post)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_PostSem_D"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    (void)sem_post(semaphore_to_post);
    f_test_mhsi_bb_upd_sems_posted++;
    MHSI_CUNIT_LOG_INFO(("posted sem %s", sem_name));
}

static void Test_mhsi_bb_upd_InitSems(void)
{
    bool failed = true;
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_bb_upd_InitSems"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_test_mhsi_bb_upd_sems_posted = 0U;
    f_test_mhsi_bb_upd_sems_waited = 0U;

    if (0 != sem_init(&f_test_mhsi_bb_upd_acqu_complete, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_updates_complete"));
    }
    else if (0 != sem_init(&f_test_mhsi_bb_upd_ext_info_available, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_extended_info"));
    }
    else if (0 != sem_init(&f_test_mhsi_bb_upd_disk_req_arrived, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_config_disk_req_sem"));
    }
    else if (0 != sem_init(&f_test_mhsi_bb_upd_disk_fin_arrived, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_expected_num_files"));
    }
    else if (0 != sem_init(&f_test_mhsi_bb_upd_num_seg_requested, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_dir_db_requested_sem"));
    }
    else if (0 != sem_init(&f_test_mhsi_bb_upd_svc_db_requested, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_unblock_callback"));
    }
    else if (0 != sem_init(&f_test_mhsi_bb_upd_svc_acqu_complete, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_unblock_callback"));
    }
    else if (0 != sem_init(&f_test_mhsi_bb_upd_unblock_mock_cb, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_unblock_callback"));
    }
    else
    {
        failed = false;
    }

    TEST_ASSERT_EQUAL(failed, false);
}

static void Test_mhsi_bb_upd_DestroySems(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_bb_upd_DestroySems"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(f_test_mhsi_bb_upd_sems_posted != f_test_mhsi_bb_upd_sems_waited)
    {
        MHSI_CUNIT_LOG_ERR(("sems_posted %d != %d sems_waited",
                           f_test_mhsi_bb_upd_sems_posted, f_test_mhsi_bb_upd_sems_waited));
    }

    (void)sem_destroy(&f_test_mhsi_bb_upd_acqu_complete);
    (void)sem_destroy(&f_test_mhsi_bb_upd_ext_info_available);
    (void)sem_destroy(&f_test_mhsi_bb_upd_disk_req_arrived);
    (void)sem_destroy(&f_test_mhsi_bb_upd_disk_fin_arrived);
    (void)sem_destroy(&f_test_mhsi_bb_upd_num_seg_requested);
    (void)sem_destroy(&f_test_mhsi_bb_upd_svc_db_requested);
    (void)sem_destroy(&f_test_mhsi_bb_upd_svc_acqu_complete);
    (void)sem_destroy(&f_test_mhsi_bb_upd_unblock_mock_cb);


    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_mhsi_bb_upd_DiskReqListner(uint32_t  partition_indx, MHSI_API_PARTITION_USAGE   usage)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_bb_upd_DiskReqListner"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(usage)
    {
        case MHSI_API_PARTITION_USAGE_REQUEST:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_DISK_USAGE_REQUEST has arrived for partition index %d", partition_indx));
            f_test_mhsi_bb_upd_config_partition_index = partition_indx;
            Test_PostSem(&f_test_mhsi_bb_upd_disk_req_arrived);
            (void)sleep(1U);
        break;

        case MHSI_API_PARTITION_USAGE_FINISHED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_PARTITION_USAGE_FINISHED has arrived for partition index %d", partition_indx));
            f_test_mhsi_bb_upd_config_partition_index = partition_indx;
            Test_PostSem(&f_test_mhsi_bb_upd_disk_fin_arrived);
            (void)sleep(1U);
        break;

        default:
            MHSI_CUNIT_LOG_INFO(("default case"));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_mhsi_bb_upd_ScheduleInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                              MHSI_API_SCHEDULE_INFO* schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_bb_upd_ScheduleInfoListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(schedule_info_notification)
    {
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED"));
            f_test_mhsi_bb_upd_acqu_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED;

            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE"));
            f_test_mhsi_bb_upd_acqu_status = schedule_info_notification;
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED"));
            f_test_mhsi_bb_upd_acqu_status = schedule_info_notification;
            if(1)
            {
                Test_PostSem(&f_test_mhsi_bb_upd_acqu_complete);
            }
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

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_UPDATE_TYPE:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_UPDATE_TYPE - %s Update",
                                  (schedule_info->schedule_info.update_type == MHSI_API_NOTIFICATION_UPDATE_TYPE_FULL)?"Full":"Partial"));
            break;

        default:
            MHSI_CUNIT_LOG_INFO(("default case"));
            break;
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_mhsi_BB_ServiceAcquisitionListener
 *
 * Brief         : the schedule info listener, listener will be called when the
 *                  schedule info is getting changed.
 *------------------------------------------------------------------------------------
 */
static void Test_mhsi_bb_upd_ServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                                     MHSI_API_SERVICE_ACQUISITION_INFO *svc_acquisition_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_bb_upd_ServiceAcquisitionListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(service_acquisition_notification)
    {
        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED"));
            MHSI_CUNIT_LOG_INFO(("Version Number: 0x%x", svc_acquisition_info->version_number));
            f_test_mhsi_bb_upd_scv_acqu_status = service_acquisition_notification;
            (void)Test_PostSem(&f_test_mhsi_bb_upd_svc_acqu_complete);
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

        default:
            MHSI_CUNIT_LOG_INFO(("default case"));
            break;
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

static void Test_mhsi_bb_upd_OMBNListener(void * arg, uint32_t num_args)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_bb_upd_OMBNListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (arg != NULL)
    {
        MHSI_CUNIT_LOG_INFO(("Received file '%s'. %u segments received previously, expecting %u segments in total",
                             (char *)arg, f_test_mhsi_bb_upd_num_seg_arrived, f_test_mhsi_bb_upd_num_seg_to_wait));

        if((NULL != strstr((char *)arg,"events-segment")) &&
           (0U != f_test_mhsi_bb_upd_num_seg_to_wait))
        {
            f_test_mhsi_bb_upd_num_seg_arrived++;
            if(f_test_mhsi_bb_upd_num_seg_to_wait == f_test_mhsi_bb_upd_num_seg_arrived)
            {
                MHSI_CUNIT_LOG_INFO(("Received %u files, expected file : %u",
                                     f_test_mhsi_bb_upd_num_seg_arrived,
                                     f_test_mhsi_bb_upd_num_seg_to_wait));
                Test_PostSem(&f_test_mhsi_bb_upd_num_seg_requested);
                (void)sleep(1U);
                TEST_WaitForSem(&f_test_mhsi_bb_upd_unblock_mock_cb, 5U);
            }
        }
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_mhsi_bb_upd_MonitorModuleListener(void * arg, uint32_t num_args)
{
    bool *update = (bool *) arg;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_bb_upd_MonitorModuleListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_CUNIT_LOG_INFO(("Asking permission to trigger update"));

    *update = false;

    if(true == f_test_mhsi_bb_upd_update_now)
    {
        *update = true;
        f_test_mhsi_bb_upd_update_now = false;
        f_test_mhsi_bb_upd_num_seg_arrived = 0U;

        MHSI_CUNIT_LOG_INFO(("######### TRIGGERING UPDATE"));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}


static MHSI_CUNIT_STATUS test_mhsi_bb_upd_OMBN(void)
{
    MOCK_MHC_STATUS mock_mhc_status;
    MHSI_CUNIT_STATUS mhsi_status = MHSI_CUNIT_STATUS_OK;
    MHSI_CUNIT_LOG_DECLARE_FN(("test_mhsi_bb_upd_OMBN"));

    /* configure open mod by name */
    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &f_test_mhsi_bb_upd_open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        mhsi_status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    return mhsi_status;
}

static void Test_mhsi_bb_upd_DirDBCb(MHSI_QC_DIRECTORY_DB_INFO *directory_db_info)
{
    SYSTEMTIME_CLOCK_CALENDAR clock_cal;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_mhsi_bb_upd_DirDBCb");
    MHSI_CUNIT_LOG_FN_ENTRY();

    strcpy(f_test_mhsi_bb_upd_open_mod_byname_param.file_details_cfg.file_info[f_test_mhsi_bb_upd_file_info_indx].file_name,
           directory_db_info->filename);
    f_test_mhsi_bb_upd_open_mod_byname_param.file_details_cfg.file_info[f_test_mhsi_bb_upd_file_info_indx].file_handle = f_test_mhsi_bb_upd_file_info_indx + f_test_bb_upd_dir_db_hdl;
    f_test_mhsi_bb_upd_open_mod_byname_param.file_details_cfg.file_info[f_test_mhsi_bb_upd_file_info_indx].version = 0;
    f_test_mhsi_bb_upd_open_mod_byname_param.file_details_cfg.file_info[f_test_mhsi_bb_upd_file_info_indx].event_id = MHC_API_EVENT_MODULE_OPENED;
    f_test_mhsi_bb_upd_open_mod_byname_param.file_details_cfg.file_info[f_test_mhsi_bb_upd_file_info_indx].delay_in_ms = 0;

    if(NULL != strstr(directory_db_info->filename,"events-segment0"))
    {
        if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(directory_db_info->start_date_time,
                                                                             &clock_cal))
        {
            MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_ConvertTimeDateToClockCalendar() FAILED"));
        }
        else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_SetTime(&clock_cal,
                                                           0))
        {
            MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_SetTime() FAILED"));
        }
    }

    f_test_mhsi_bb_upd_file_info_indx++;
}

static void Test_mhsi_bb_upd_ConfigureMockEx(char *files_path,
                                             char *languages,
                                             char *updates_path,
                                             MOCK_MHC_TC_LISTENER obmn_listener,
                                             MOCK_MHC_TC_LISTENER monitor_listener)
{
    char dir_db_name[255];
    MHSI_INT_STATUS mhsi_status;
    MHSI_CUNIT_STATUS status;
    MHSI_QC_IFTOCC_DIR_CRITERIA request_criteria;
    MOCK_MHC_API_MODULE_MM_PARAMS   mon_params;

    int ii = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_BB_ConfigureMocks");
    MHSI_CUNIT_LOG_FN_ENTRY();


    MHSI_CUNIT_LOG_INFO(("files path = %s", files_path));
    MHSI_CUNIT_LOG_INFO(("languages = %s", languages));

    strcpy(dir_db_name,files_path);
    strcat(dir_db_name,"directory.db");


    f_test_mhsi_bb_upd_open_mod_byname_param.num_ret_args = 1;
    f_test_mhsi_bb_upd_open_mod_byname_param.tc_listener = obmn_listener; /* currently not used */

    strcpy(f_test_mhsi_bb_upd_open_mod_byname_param.file_details_cfg.src_storage_path, files_path);

    strcpy(f_test_mhsi_bb_upd_open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    f_test_mhsi_bb_upd_open_mod_byname_param.file_details_cfg.file_info[0].file_handle = f_test_bb_upd_dir_db_hdl;
    f_test_mhsi_bb_upd_open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    f_test_mhsi_bb_upd_open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    f_test_mhsi_bb_upd_open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    f_test_mhsi_bb_upd_file_info_indx = 1U;



    /* use qc dir db parser to open dir db */
    /* get all files for lang independent and add to list */
    request_criteria.directory_db_name = dir_db_name;
    request_criteria.request_type = MHSI_QC_DIR_REQUEST_TYPE_GET_RECORDS_FOR_LANG;
    request_criteria.element.language = NULL;
    request_criteria.directory_db_callback = Test_mhsi_bb_upd_DirDBCb;

    mhsi_status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_INT_STATUS_OK);

    /* get files for multiple languages*/
    while(ii < strlen(languages))
    {
        /* get all files for lang dependant and add the list */
        request_criteria.element.language = &(languages[ii]);
        request_criteria.directory_db_callback = Test_mhsi_bb_upd_DirDBCb;
        MHSI_CUNIT_LOG_INFO(("Getting Dir records for lang = %c%c%c",
                            languages[ii],
                            languages[ii+1],
                            languages[ii+2]));

        mhsi_status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_INT_STATUS_OK);

        ii += 3;
    }

    f_test_mhsi_bb_upd_open_mod_byname_param.file_details_cfg.file_count = f_test_mhsi_bb_upd_file_info_indx;

    f_test_mhsi_bb_upd_open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    f_test_mhsi_bb_upd_open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    f_test_mhsi_bb_upd_open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    f_test_mhsi_bb_upd_open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    f_test_mhsi_bb_upd_open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    f_test_mhsi_bb_upd_open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    MHSI_CUNIT_LOG_INFO(("Adding total of %d files to OBMN",f_test_mhsi_bb_upd_file_info_indx));

    status = ConfigAcquisition_TestcaseCfg(test_mhsi_bb_upd_OMBN);


    if(status != MHSI_CUNIT_STATUS_OK)
    {
        MHSI_CUNIT_LOG_ERR(("ConfigAcquisition_TestcaseCfg FAILED"));
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
    }
    else
    {
        if(NULL != updates_path)
        {
            MHSI_CUNIT_LOG_INFO(("Configuring for MonitorModule()"));
                /* Configure MonitorEx*/
            mon_params.num_ev_args = 1U;
            mon_params.tc_listener = monitor_listener;
            mon_params.num_updates = 1U;

            mon_params.file_details_cfg.file_count = 1U;
            strcpy(mon_params.file_details_cfg.src_storage_path, updates_path);

            strcpy(mon_params.file_details_cfg.file_info[0].file_name,"directory.db");
            mon_params.file_details_cfg.file_info[0].file_handle = f_test_bb_upd_dir_db_hdl;

            mon_params.file_details_cfg.file_info[0].version = 0;
            mon_params.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
            mon_params.file_details_cfg.file_info[0].delay_in_ms = 100000;

            mon_params.mm_ev_cfg[0].ret_val = MHC_API_STATUS_OK;
            mon_params.mm_ev_cfg[0].ver_event_id = MHC_API_EVENT_MODULE_VERSION_CHANGED;
            mon_params.mm_ev_cfg[0].ver_no = 101;
            mon_params.mm_ev_cfg[0].delay_in_ms = 10000;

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
        }

    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_configure(void *params)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_OK;
    MHSI_API_ACQUISITION_CONFIG acquisition_config_info;
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE *config = (TEST_MHSI_BB_UPD_PARAM_CONFIGURE*)params;
    MHSI_CUNIT_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN(("test_mhsi_bb_upd_configure"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    /* Register for schedule info listener(for Event type) */
    mhsi_status |= MHSI_API_RegisterScheduleInfoListener(
                                        Test_mhsi_bb_upd_ScheduleInfoListener,
                                        (MHSI_API_SCHEDULE_INFO_TYPE_EVENT|MHSI_API_SCHEDULE_INFO_TYPE_UPDATE_TYPE));
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    /* Register for service acquisition listener */
    mhsi_status |= MHSI_API_RegisterServiceAcquisitionListener(Test_mhsi_bb_upd_ServiceAcquisitionListener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    /* Set Acquisition params. */
    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_PID;
    acquisition_config_info.config_param_info.pid = config->acqu_config->pid;
    mhsi_status |= MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_MIN_SCHEDULE_DEPTH_HOURS;
    acquisition_config_info.config_param_info.max_schedule_depth_hours = config->acqu_config->min_depth_hours;
    mhsi_status |= MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_MAX_SCHEDULE_DEPTH_HOURS;
    acquisition_config_info.config_param_info.max_schedule_depth_hours = config->acqu_config->max_depth_hours;
    mhsi_status |= MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));


    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO;
    acquisition_config_info.config_param_info.schedule_acquisition_info = config->acqu_config->sched_acqu_info;
    mhsi_status |= MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    status = (mhsi_status == MHSI_API_STATUS_OK)? MHSI_CUNIT_STATUS_OK: MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_start_mhsi(void *params)
{
    MHSI_API_STATUS mhsi_status;
    MHSI_CUNIT_STATUS status;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI *start_config = (TEST_MHSI_BB_UPD_PARAM_START_MHSI*)params;

    MHSI_CUNIT_LOG_DECLARE_FN("test_mhsi_bb_upd_start_mhsi");
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_bb_upd_ConfigureMockEx(start_config->dbs_path,
                                     start_config->langs,
                                     start_config->upd_path,
                                     Test_mhsi_bb_upd_OMBNListener,
                                     Test_mhsi_bb_upd_MonitorModuleListener);

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_mhsi_bb_upd_DiskReqListner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    mhsi_status |= MHSI_API_Start(start_config->langs, MHSI_CUNIT_TEMP_XCONNECTION);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    status = (mhsi_status == MHSI_API_STATUS_OK)? MHSI_CUNIT_STATUS_OK: MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_set_partition_available(void *params)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;
    MHSI_API_STATUS mhsi_status;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE *cfg = (TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE*)params;

    MHSI_CUNIT_LOG_DECLARE_FN("test_mhsi_bb_upd_set_partition_available");
    MHSI_CUNIT_LOG_FN_ENTRY();

        /* Disk available for FTC*/
    mhsi_status = MHSI_API_SetPartitionState(cfg->partition_indx,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    status = (mhsi_status == MHSI_API_STATUS_OK)? MHSI_CUNIT_STATUS_OK: MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_set_partition_forced_unavailable(void *params)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;
    MHSI_API_STATUS mhsi_status;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_FORCED_UNAVAILABLE *cfg = (TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_FORCED_UNAVAILABLE*)params;

    MHSI_CUNIT_LOG_DECLARE_FN("test_mhsi_bb_upd_set_partition_forced_unavailable");
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_status = MHSI_API_SetPartitionState(cfg->partition_indx,
                                             MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    status = (mhsi_status == MHSI_API_STATUS_OK)? MHSI_CUNIT_STATUS_OK: MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_wait_for_disk_request(void *params)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST *req = (TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST*)params;

    MHSI_CUNIT_LOG_DECLARE_FN("test_mhsi_bb_upd_wait_for_disk_request");
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(-1 == TEST_WaitForSem(&f_test_mhsi_bb_upd_disk_req_arrived, 60U))
    {
        status = MHSI_CUNIT_STATUS_NOT_OK;
    }

    TEST_ASSERT_EQUAL(f_test_mhsi_bb_upd_config_partition_index, req->partition_indx);

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_wait_for_disk_finished(void *params)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED *fin = (TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED*)params;

    MHSI_CUNIT_LOG_DECLARE_FN("test_mhsi_bb_upd_wait_for_disk_finished");
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(-1 == TEST_WaitForSem(&f_test_mhsi_bb_upd_disk_fin_arrived, 100U))
    {
        status = MHSI_CUNIT_STATUS_NOT_OK;
    }

    TEST_ASSERT_EQUAL(f_test_mhsi_bb_upd_config_partition_index, fin->partition_indx);

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_wait_service_acqu_complete(void *params)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN("test_mhsi_bb_upd_wait_service_acqu_complete");
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(-1 == TEST_WaitForSem(&f_test_mhsi_bb_upd_svc_acqu_complete, 100U))
    {
        status = MHSI_CUNIT_STATUS_NOT_OK;
    }
    TEST_ASSERT_EQUAL(f_test_mhsi_bb_upd_scv_acqu_status,
                      MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_set_num_seg_to_wait(void *params)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT *num_seg = (TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT*)params;

    MHSI_CUNIT_LOG_DECLARE_FN("test_mhsi_bb_upd_set_num_seg_to_wait");
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_test_mhsi_bb_upd_num_seg_to_wait = num_seg->num_seg_to_wait;
    f_test_mhsi_bb_upd_num_seg_arrived = 0U;

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_wait_num_seg(void *params)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN("test_mhsi_bb_upd_wait_num_seg");
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(-1 == TEST_WaitForSem(&f_test_mhsi_bb_upd_num_seg_requested, 60U))
    {
        status = MHSI_CUNIT_STATUS_NOT_OK;
    }
    TEST_ASSERT_EQUAL(f_test_mhsi_bb_upd_num_seg_to_wait,
                      f_test_mhsi_bb_upd_num_seg_arrived);

    f_test_mhsi_bb_upd_num_seg_to_wait = 0U;
    f_test_mhsi_bb_upd_num_seg_arrived = 0U;

    Test_PostSem(&f_test_mhsi_bb_upd_unblock_mock_cb);

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_wait_acqu_complete(void *params)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN("test_mhsi_bb_upd_wait_acqu_complete");
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(-1 == TEST_WaitForSem(&f_test_mhsi_bb_upd_acqu_complete, 100U))
    {
        status = MHSI_CUNIT_STATUS_NOT_OK;
    }

    TEST_ASSERT_EQUAL(f_test_mhsi_bb_upd_acqu_status,
                      MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_trigger_update(void *params)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE *trig = (TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE*)params;

    MHSI_CUNIT_LOG_DECLARE_FN("test_mhsi_bb_upd_trigger_update");
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_test_mhsi_bb_upd_update_now = true;

    Test_mhsi_bb_upd_ConfigureMockEx(trig->dbs_path,
                                     trig->langs,
                                     trig->upd_path,
                                     Test_mhsi_bb_upd_OMBNListener,
                                     Test_mhsi_bb_upd_MonitorModuleListener);

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

static MHSI_CUNIT_STATUS test_mhsi_bb_upd_verify_schedule(void* params)
{
    TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE* verif = (TEST_MHSI_BB_UPD_PARAM_VERIFY_SCHEDULE*)params;

    MHSI_CUNIT_LOG_DECLARE_FN("test_mhsi_bb_upd_verify_schedule");
    MHSI_CUNIT_LOG_FN_ENTRY();

    verif->verify_schedule();

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_CUNIT_STATUS_OK);
    return MHSI_CUNIT_STATUS_OK;
}

MHSI_CUNIT_STATUS test_mhsi_bb_upd_stop_mhsi(void* params)
{
    MHSI_API_STATUS mhsi_status;
    MHSI_CUNIT_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN("test_mhsi_bb_upd_stop_mhsi");
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(20);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_mhsi_bb_upd_DiskReqListner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    mhsi_status |= MHSI_API_UnRegisterScheduleInfoListener(Test_mhsi_bb_upd_ScheduleInfoListener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status |= MHSI_API_UnRegisterServiceAcquisitionListener(Test_mhsi_bb_upd_ServiceAcquisitionListener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterServiceAcquisitionListener, mhsi_status:[0x%x]", mhsi_status));

    status = (mhsi_status != MHSI_API_STATUS_OK) ? MHSI_CUNIT_STATUS_NOT_OK: MHSI_CUNIT_STATUS_OK;

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

MHSI_CUNIT_STATUS TEST_MHSI_BB_UPD_StartSequence(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_BB_UPD_StartSequence");
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_bb_upd_InitSems();

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

MHSI_CUNIT_STATUS TEST_MHSI_BB_UPD_EndSequence(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_BB_UPD_EndSequence");
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_bb_upd_DestroySems();

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

MHSI_CUNIT_STATUS TEST_MHSI_BB_UPD_ReportErrors(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_BB_UPD_ReportErrors");
    MHSI_CUNIT_LOG_FN_ENTRY();


    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

MHSI_CUNIT_STATUS TEST_MHSI_BB_UPD_PerformCommands(TEST_MHSI_BB_UPD_COMMAND_LIST *command_list)
{
    int ii;
    MHSI_CUNIT_STATUS status;
    TEST_MHSI_BB_UPD_COMMAND command;
    TEST_MHSI_BB_UPD_STEP step;

    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_BB_StartAcquisition");
    MHSI_CUNIT_LOG_FN_ENTRY();


    MHSI_CUNIT_LOG_INFO(("********************* STARTING %d COMMANDS EXECUTION *********************",
                         command_list->num_commands));


    for(ii = 0U; ii < command_list->num_commands; ii++)
    {
        step = command_list->commands[ii].step;
        command = command_list->commands[ii];

        MHSI_CUNIT_LOG_INFO(("################### EXECUTING COMMAND %d = %s", ii, CMD_TO_STRING(step)));

        CMD_SLEEP(command.sleep_time);

        status = f_test_mhsi_bb_command_handler[step].execute(command.params);
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_ERR(("XXXXXXXXXXXXXXXXXX FAILED AT COMMAND %d = %s",ii, CMD_TO_STRING(step)));
            break;
        }
        else
        {
            MHSI_CUNIT_LOG_INFO(("################### SUCCESS AT COMMAND %d = %s",ii, CMD_TO_STRING(step)));
        }
    }
    MHSI_CUNIT_LOG_FN_EXIT(status);

    return status;
}

#if 0

    static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_bb_dual_storage[] =
    {
        {
            MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
            MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
            TEST_MHSI_BB_RAM_SIZE_DEFAULT,
            (uint8_t*)TEST_MHSI_BB_RAM_PATH,
            1U,
        },
        {
            MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC,
            MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
            TEST_MHSI_BB_RAM_SIZE_DEFAULT * 10U,
            (uint8_t*)TEST_MHSI_BB_DISK_PATH,
            TEST_MHSI_BB_NUM_SEGMENTS_IN_PARTITION,
        }
    };

    static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_bb_dual_memory =
    {
        2U,
        &f_mhsi_bb_dual_storage
    };

    static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_bb_dual_path =
    {
        TEST_MHSI_BB_APPLICATION_PID,
        96,
        96,
        &f_mhsi_bb_dual_memory
    };

static void Test_MHSI_PU_FullUpdate(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_FullUpdate");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_bb_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = "/NDS/test/upc_db/show/";
    strt_param.langs = "eng";
    strt_param.upd_path = "/NDS/test/upc_db/show/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;


    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = "/NDS/test/upc_db/show/";
    trig.langs = "eng";
    trig.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }

    TEST_MHSI_BB_UPD_EndSequence();
}

/* Disk available throughout partial update. Partial Update after FTC */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_partial_updates */
/* Test case Nos: 1 */
static void Test_MHSI_PU(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;


    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_bb_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = "/NDS/test/upc_db/partial_update/1/";
    strt_param.langs = "eng";
    strt_param.upd_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;


    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    trig.langs = "eng";
    trig.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

/*
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;
*/
    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }


    TEST_MHSI_BB_UPD_EndSequence();
}


/* Disk available throughout partial update. Partial Update during FTC */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_partial_updates */
/* Test case Nos: 2 */
static void Test_MHSI_PU_DFTC(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_DFTC");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_bb_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = "/NDS/test/upc_db/partial_update/1/";
    strt_param.langs = "eng";
    strt_param.upd_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;


    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    trig.langs = "eng";
    trig.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;


    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }

    TEST_MHSI_BB_UPD_EndSequence();
}

/* Disk down during partial update and again arrives later */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_partial_updates */
/* Test cases Nos: 3, 5 */
static void Test_MHSI_PU_NDDPUAL(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_NDDPUAL");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_bb_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = "/NDS/test/upc_db/partial_update/1/";
    strt_param.langs = "eng";
    strt_param.upd_path = "/NDS/test/upc_db/partial_update/1.0-1-2/"; /*0-1-2 means partial update on seg 0,1,2*/
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    trig.langs = "eng";
    trig.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;


    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;


    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_FORCED_UNAVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;


/******************************** need to verify events here ************************/
    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 20U;   /* important: sleep for 20 sec before setting */
    commands[ii].params = (void*)&part_avai;
    ii++;

/******************** update code will send a 'disk_finished' even if disk was not available
********************* throughout the update. maybe a bug. so will have to do this step.*/
    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }


    TEST_MHSI_BB_UPD_EndSequence();
}

/* no disk when partial update starts and arrives later */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_partial_updates */
/* Test cases Nos: 4, 5 */
static void Test_MHSI_PU_NDSPUAL(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_NDSPUAL");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_bb_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    strt_param.dbs_path = "/NDS/test/upc_db/partial_update/1/";
    strt_param.langs = "eng";
    strt_param.upd_path = "/NDS/test/upc_db/partial_update/1.0-1-2/"; /*0-1-2 means partial update on seg 0,1,2*/
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

/*
    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;
*/
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    trig.langs = "eng";
    trig.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

/*============================ don't wait again since the first disk request hasn't been replied to yet!
    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;
*/

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


/************************** no further events will arrive until partition is made available ********/
/************************** so wait for a few sec and verify ram updates ************/

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 20U;
    commands[ii].params = (void*)&part_avai;
    ii++;

/******************** update code will send a 'disk_finished' even if disk was not available
********************* throughout the update. maybe a bug. so will have to do this step.*/
    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }

    TEST_MHSI_BB_UPD_EndSequence();
}


/* Disk available throughout partial update. FTC -> Partial Update during Partial Update */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_partial_updates */
/* Test case Nos: 7 */
static void Test_MHSI_PU_UPUP(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig2;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_UPUP");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_bb_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = "/NDS/test/upc_db/partial_update/1/";
    strt_param.langs = "eng";
    strt_param.upd_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    trig.langs = "eng";
    trig.upd_path = "/NDS/test/upc_db/partial_update/1.0-2-3/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig2.dbs_path = "/NDS/test/upc_db/partial_update/1.0-2-3/";
    trig2.langs = "eng";
    trig2.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig2;
    ii++;


    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }


    TEST_MHSI_BB_UPD_EndSequence();
}

/* Disk not available after FTC. FTC -> Disk Down -> Partial Update during Partial Update */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_partial_updates */
/* Test case Nos: 6, 8 */
static void Test_MHSI_PU_UPUP_ND(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig2;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_UPUP");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_bb_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = "/NDS/test/upc_db/partial_update/1/";
    strt_param.langs = "eng";
    strt_param.upd_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_FORCED_UNAVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    trig.dbs_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    trig.langs = "eng";
    trig.upd_path = "/NDS/test/upc_db/partial_update/1.0-2-3/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig2.dbs_path = "/NDS/test/upc_db/partial_update/1.0-2-3/";
    trig2.langs = "eng";
    trig2.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig2;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 20;
    commands[ii].params = (void*)&part_avai;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }

    TEST_MHSI_BB_UPD_EndSequence();
}

/* Disk available throughout partial update. FTC -> Full Update During Partial Update */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_update_during_update */
/* Test case Nos: 3 */
static void Test_MHSI_PU_UPUP_FUDPU(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig2;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_UPUP_FUDPU");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_bb_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = "/NDS/test/upc_db/partial_update/1/";
    strt_param.langs = "eng";
    strt_param.upd_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    trig.langs = "eng";
    trig.upd_path = "/NDS/test/upc_db/partial_update/2/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig2.dbs_path = "/NDS/test/upc_db/partial_update/2/";
    trig2.langs = "eng";
    trig2.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig2;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }


    TEST_MHSI_BB_UPD_EndSequence();
}


/* Disk not available after FTC. FTC -> Disk down -> Full Update During Partial Update */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_update_during_update */
/* Test case Nos: 6 */
static void Test_MHSI_PU_UPUP_FUDPU_ND(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig2;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_UPUP_FUDPU_ND");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_bb_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = "/NDS/test/upc_db/partial_update/1/";
    strt_param.langs = "eng";
    strt_param.upd_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_FORCED_UNAVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig.dbs_path = "/NDS/test/upc_db/partial_update/1.0-1-2/";
    trig.langs = "eng";
    trig.upd_path = "/NDS/test/upc_db/partial_update/2/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    trig2.dbs_path = "/NDS/test/upc_db/partial_update/2/";
    trig2.langs = "eng";
    trig2.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig2;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }

    TEST_MHSI_BB_UPD_EndSequence();
}

/* Disk available throughout. FTC -> Partial Update During Full Update */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_update_during_update */
/* Test case Nos: 1 */
static void Test_MHSI_PU_UPUP_PUDFU(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig2;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_UPUP_PUDFU");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_bb_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = "/NDS/test/upc_db/partial_update/1/";
    strt_param.langs = "eng";
    strt_param.upd_path = "/NDS/test/upc_db/partial_update/2/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    trig.dbs_path = "/NDS/test/upc_db/partial_update/2/";
    trig.langs = "eng";
    trig.upd_path = "/NDS/test/upc_db/partial_update/2.0-1-2/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    trig2.dbs_path = "/NDS/test/upc_db/partial_update/2.0-1-2/";
    trig2.langs = "eng";
    trig2.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig2;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;


    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }


    TEST_MHSI_BB_UPD_EndSequence();
}


/* Disk not available for updates. FTC -> Disk down -> Partial Update During Full Update */
/* http://marvin/wiki/MHSI_FB_CanalD_WPCQ1808740_Dynamic_Confuguration_and_Language_Change#Test_cases_for_update_during_update */
/* Test case Nos: 4 */
static void Test_MHSI_PU_UPUP_PUDFU_ND(void)
{
    int ii = 0;
    TEST_MHSI_BB_UPD_COMMAND_LIST command_list;
    TEST_MHSI_BB_UPD_COMMAND commands[30];
    TEST_MHSI_BB_UPD_PARAM_CONFIGURE cfg_param;
    TEST_MHSI_BB_UPD_PARAM_START_MHSI strt_param;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_REQUEST disk_req;
    TEST_MHSI_BB_UPD_PARAM_SET_PARTITION_AVAILABLE part_avai;
    TEST_MHSI_BB_UPD_PARAM_WAIT_FOR_DISK_FINISHED disk_fin;
    TEST_MHSI_BB_UPD_PARAM_SET_NUM_SEG_TO_WAIT num_seg;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig;
    TEST_MHSI_BB_UPD_PARAM_TRIGGER_UPDATE trig2;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_MHSI_PU_UPUP_PUDFU_ND");
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_MHSI_BB_UPD_StartSequence();

    cfg_param.preferred_si_language = "eng";
    cfg_param.acqu_config = &f_mhsi_test_bb_dual_path;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_CONFIGURE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&cfg_param;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    strt_param.dbs_path = "/NDS/test/upc_db/partial_update/1/";
    strt_param.langs = "eng";
    strt_param.upd_path = "/NDS/test/upc_db/partial_update/2/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_START_MHSI;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&strt_param;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_FORCED_UNAVAILABLE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&part_avai;
    ii++;

    trig.dbs_path = "/NDS/test/upc_db/partial_update/2/";
    trig.langs = "eng";
    trig.upd_path = "/NDS/test/upc_db/partial_update/2.0-1-2/";
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;

    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;

    num_seg.num_seg_to_wait = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_NUM_SEG_TO_WAIT;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&num_seg;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_NUM_SEG;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    trig2.dbs_path = "/NDS/test/upc_db/partial_update/2.0-1-2/";
    trig2.langs = "eng";
    trig2.upd_path = NULL;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_TRIGGER_UPDATE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&trig2;
    ii++;

    part_avai.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_SET_PARTITION_AVAILABLE;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)&part_avai;
    ii++;

    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_SERVICE_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;

    disk_req.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_REQUEST;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_req;
    ii++;


    disk_fin.partition_indx = 1U;
    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_FOR_DISK_FINISHED;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)&disk_fin;
    ii++;


    commands[ii].step = TEST_MHSI_BB_UPD_STEP_WAIT_ACQU_COMPLETE;
    commands[ii].sleep_time = 0;
    commands[ii].params = (void*)NULL;
    ii++;


    commands[ii].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
    commands[ii].sleep_time = 10;
    commands[ii].params = (void*)NULL;
    ii++;

    command_list.num_commands = ii;
    command_list.commands = commands;

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_UPD_PerformCommands(&command_list))
    {
        TEST_ASSERT_EQUAL(MHSI_CUNIT_STATUS_OK, MHSI_CUNIT_STATUS_NOT_OK);
        MHSI_CUNIT_LOG_ERR(("###################  STOP MHSI SO THAT OTHER TESTS CAN PROCEED #################"));
        commands[0].step = TEST_MHSI_BB_UPD_STEP_STOP_MHSI;
        commands[0].sleep_time = 10;
        commands[0].params = (void*)NULL;

        command_list.num_commands = 1;
        command_list.commands = commands;

        (void)TEST_MHSI_BB_UPD_PerformCommands(&command_list);
    }

    TEST_MHSI_BB_UPD_EndSequence();
}


/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_ShowEventList,
 * Tests for retreiving event list using show_id
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_PartialUpdates(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[10];

    static CU_TestInfo test_client[] =
    {
        { "[Partial Updates]Partial Upd after FTC",                         Test_MHSI_PU},
        { "[Partial Updates]Partial Upd during FTC",                        Test_MHSI_PU_DFTC},
        { "[Partial Updates]Disk down and up during Partial Upd",           Test_MHSI_PU_NDDPUAL},
        { "[Partial Updates]Disk down during FTC - up during Partial Upd",  Test_MHSI_PU_NDSPUAL},
        { "[Partial Updates]Partial update - Update during Update",         Test_MHSI_PU_UPUP},
        { "[Partial Updates]Partial update - Update during Update - No disk",  Test_MHSI_PU_UPUP_ND},
        { "[Partial Updates]Full update During Partial Update",             Test_MHSI_PU_UPUP_FUDPU},
        { "[Partial Updates]Full update During Partial Update - No Disk",   Test_MHSI_PU_UPUP_FUDPU_ND},
        { "[Partial Updates]Partial Update during Full Update",             Test_MHSI_PU_UPUP_PUDFU},
        { "[Partial Updates]Partial Update during Full Update - No Disk",   Test_MHSI_PU_UPUP_PUDFU_ND},

        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_PartialUpdates", TEST_MHSI_PU_Init, TEST_MHSI_PU_Term, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_PartialUpdates"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitequery);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}
#endif

