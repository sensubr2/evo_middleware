/*****************************************************************************
 *	File name : mhsi_test_suite_bb.c
 *	Purpose	  : This file contains suite definitions for test cases which extract partial event lists.
 *
 *
 *****************************************************************************/


#include "mhsi_test_bb.h"



#define TEST_MHSI_BB_DEFAULT_DEPTH (168U)
#define TEST_MHSI_BB_TIMEOUT       (120U)
#define TEST_BB_DIR_DB_HANDLE      (0x100U)


#define TEST_MHSI_BB_RAM_SIZE_DEFAULT          (20800U)
#define TEST_MHSI_BB_RAM_PATH                  ("/NDS/MHSI/")
#define TEST_MHSI_BB_APPLICATION_PID           (141U)
#define TEST_MHSI_BB_NUM_SEGMENTS_IN_PARTITION (255U)

/********************************   extern variables   **********************************/
extern MEMMAN_API_MemoryPoolHandle* g_mhsi_mem_pool;

/********************************    local variables   **********************************/
static MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS f_test_bb_open_mod_byname_param;
static uint32_t                            f_test_mhsi_bb_file_info_indx;
static char                                f_test_mhsi_bb_lang[10];
static MHSI_API_SCHEDULE_INFO_LISTENER     f_test_bb_sched_listener;
static MHSI_API_SERVICE_ACQUISITION_LISTENER f_test_bb_svc_listener;

static sem_t                               f_test_mhsi_bb_acqu_sem;
static MHSI_API_SCHEDULE_INFO_NOTIFICATION f_test_mhsi_bb_acqu_status;
static MHSI_API_SCHEDULE_INFO_NOTIFICATION f_test_mhsi_bb_svc_acqu_status;
static MHSI_CFG_ALL_INFO                   f_test_mhsi_bb_cfg_params;

static uint32_t                            f_test_mhsi_bb_mem_free_size = 0U;

static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_bb_dual_storage =
{
    MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
    MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
    TEST_MHSI_BB_RAM_SIZE_DEFAULT,
    (uint8_t*)TEST_MHSI_BB_RAM_PATH,
    TEST_MHSI_BB_NUM_SEGMENTS_IN_PARTITION,
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_bb_dual_memory =
{
    1U,
    &f_mhsi_bb_dual_storage
};

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_bb_dual_path =
{
    TEST_MHSI_BB_APPLICATION_PID,
    TEST_MHSI_BB_DEFAULT_DEPTH,
    TEST_MHSI_BB_DEFAULT_DEPTH,
    &f_mhsi_bb_dual_memory
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_test_mhsi_bb_override_acqu_info;
static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_test_mhsi_bb_override_depth_info;
static TEST_MHSI_ACQUISITION_CONFIG f_test_mhsi_bb_override_config_info;
bool f_test_mhsi_bb_is_override_config = false;

extern MHSI_CUNIT_STATUS ConfigAcquisition_TestcaseCfg(TEST_MHSI_OPEN_MODULE_BY_NAME open_module_by_name);


static MHSI_CUNIT_STATUS test_mhsi_bb_OMBN(void)
{
    MOCK_MHC_STATUS mock_mhc_status;
    MHSI_CUNIT_STATUS mhsi_status = MHSI_CUNIT_STATUS_OK;
    MHSI_CUNIT_LOG_DECLARE_FN(("test_mhsi_bb_OMBN"));

    /* configure open mod by name */
    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &f_test_bb_open_mod_byname_param, 0);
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
/*------------------------------------------------------------------------------------
 * Function Name : Test_mhsi_BB_ScheduleInfoListener
 *
 * Brief         : the schedule info listener, listener will be called when the
 *                  schedule info is getting changed.
 *------------------------------------------------------------------------------------
 */
static void Test_mhsi_BB_ScheduleInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                              MHSI_API_SCHEDULE_INFO* schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_BB_ScheduleInfoListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(schedule_info_notification)
    {
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED"));
            f_test_mhsi_bb_acqu_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED;

            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED"));
            f_test_mhsi_bb_acqu_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED;
            sem_post(&f_test_mhsi_bb_acqu_sem);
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

/*------------------------------------------------------------------------------------
 * Function Name : Test_mhsi_BB_ServiceAcquisitionListener
 *
 * Brief         : the schedule info listener, listener will be called when the
 *                  schedule info is getting changed.
 *------------------------------------------------------------------------------------
 */
static void Test_mhsi_BB_ServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                                     MHSI_API_SERVICE_ACQUISITION_INFO *svc_acquisition_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_BB_ServiceAcquisitionListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(service_acquisition_notification)
    {
        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED"));
            MHSI_CUNIT_LOG_INFO(("Version Number: 0x%x", svc_acquisition_info->version_number));

                f_test_mhsi_bb_svc_acqu_status = MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED;
                (void)sem_post(&f_test_mhsi_bb_acqu_sem);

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


static void Test_mhsi_bb_DirDBCb(MHSI_QC_DIRECTORY_DB_INFO *directory_db_info)
{
    SYSTEMTIME_CLOCK_CALENDAR clock_cal;

    MHSI_CUNIT_LOG_DECLARE_FN("Test_mhsi_bb_DirDBCb");
    MHSI_CUNIT_LOG_FN_ENTRY();

    strcpy(f_test_bb_open_mod_byname_param.file_details_cfg.file_info[f_test_mhsi_bb_file_info_indx].file_name,
           directory_db_info->filename);
    f_test_bb_open_mod_byname_param.file_details_cfg.file_info[f_test_mhsi_bb_file_info_indx].file_handle = f_test_mhsi_bb_file_info_indx + TEST_BB_DIR_DB_HANDLE;
    f_test_bb_open_mod_byname_param.file_details_cfg.file_info[f_test_mhsi_bb_file_info_indx].version     = 0;
    f_test_bb_open_mod_byname_param.file_details_cfg.file_info[f_test_mhsi_bb_file_info_indx].event_id    = MHC_API_EVENT_MODULE_OPENED;
    f_test_bb_open_mod_byname_param.file_details_cfg.file_info[f_test_mhsi_bb_file_info_indx].delay_in_ms = 0;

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

    f_test_mhsi_bb_file_info_indx++;
}

/*******************************************************************************
* Function Name: TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs
*******************************************************************************/
/*!
* @brief    Configure mocks for acquisition (with 2 languages).
*
* @param[in] p_files_pat h     The path from where Mock MHC has to pick files.
* @param[in] p_language1       The first preferred language.
* @param[in] p_language2       The second preferred language.
*
*******************************************************************************/
MHSI_CUNIT_STATUS TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs(
                                    char *p_files_path,
                                    char *p_language1,
                                    char *p_language2)
{
    char                        dir_db_name[255];
    MHSI_INT_STATUS             mhsi_status;
    MHSI_CUNIT_STATUS           status;
    MHSI_QC_IFTOCC_DIR_CRITERIA request_criteria;

    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_BB_ConfigurOpenModuleByName_2Langs");
    MHSI_CUNIT_LOG_FN_ENTRY();

    strcpy(dir_db_name, p_files_path);
    strcat(dir_db_name, "/directory.db");

    f_test_bb_open_mod_byname_param.num_ret_args = 1;
    f_test_bb_open_mod_byname_param.tc_listener  = NULL; /* currently not used */

    strcpy(f_test_bb_open_mod_byname_param.file_details_cfg.src_storage_path, p_files_path);

    strcpy(f_test_bb_open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    f_test_bb_open_mod_byname_param.file_details_cfg.file_info[0].file_handle = TEST_BB_DIR_DB_HANDLE;
    f_test_bb_open_mod_byname_param.file_details_cfg.file_info[0].version     = 0;
    f_test_bb_open_mod_byname_param.file_details_cfg.file_info[0].event_id    = MHC_API_EVENT_MODULE_OPENED;
    f_test_bb_open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    f_test_mhsi_bb_file_info_indx = 1U;

    /* use qc dir db parser to open dir db */
    /* get all files for lang independent and add to list */
    request_criteria.directory_db_name      = dir_db_name;
    request_criteria.request_type           = MHSI_QC_DIR_REQUEST_TYPE_GET_RECORDS_FOR_LANG;
    request_criteria.element.language       = NULL;
    request_criteria.directory_db_callback  = Test_mhsi_bb_DirDBCb;

    mhsi_status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_INT_STATUS_OK);

    /* get all files for the first language */
    request_criteria.element.language = p_language1;
    request_criteria.directory_db_callback = Test_mhsi_bb_DirDBCb;

    mhsi_status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_INT_STATUS_OK);

    /* get all files for the second language */
    request_criteria.element.language = p_language2;
    request_criteria.directory_db_callback = Test_mhsi_bb_DirDBCb;

    mhsi_status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_INT_STATUS_OK);


    f_test_bb_open_mod_byname_param.file_details_cfg.file_count = f_test_mhsi_bb_file_info_indx;

    f_test_bb_open_mod_byname_param.ombn_ret_cfg[0].ret_val     = MHC_API_STATUS_OK;
    f_test_bb_open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    f_test_bb_open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id       = MHC_API_EVENT_MODULE_OPENED;
    f_test_bb_open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms    = 5;
    f_test_bb_open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload        = NULL;
    f_test_bb_open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mhsi_status = ConfigAcquisition_TestcaseCfg(test_mhsi_bb_OMBN);

    status = (mhsi_status != MHSI_CUNIT_STATUS_OK) ? MHSI_CUNIT_STATUS_NOT_OK : MHSI_CUNIT_STATUS_OK;

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: TEST_MHSI_BB_ConfigureMocks
*******************************************************************************/
/*!
* @brief    Configure mocks for acquisition.
*
* @param[in] files_path     The path from where Mock MHC has to pick files.
* @param[in] language       The preferred language.
*
*******************************************************************************/
MHSI_CUNIT_STATUS TEST_MHSI_BB_ConfigureMocks(char *files_path,
                                 char *language)
{
    char dir_db_name[255];
    MHSI_INT_STATUS mhsi_status;
    MHSI_CUNIT_STATUS status;
    MHSI_QC_IFTOCC_DIR_CRITERIA request_criteria;

    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_BB_ConfigureMocks");
    MHSI_CUNIT_LOG_FN_ENTRY();


    strcpy(dir_db_name,files_path);
    strcat(dir_db_name,"/directory.db");


    MHSI_CUNIT_LOG_INFO(("dir_db_name: %s",dir_db_name));

    strcpy(f_test_mhsi_bb_lang,language);



    f_test_bb_open_mod_byname_param.num_ret_args = 1;
    f_test_bb_open_mod_byname_param.tc_listener = NULL; /* currently not used */

    strcpy(f_test_bb_open_mod_byname_param.file_details_cfg.src_storage_path, files_path);

    strcpy(f_test_bb_open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    f_test_bb_open_mod_byname_param.file_details_cfg.file_info[0].file_handle = TEST_BB_DIR_DB_HANDLE;
    f_test_bb_open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    f_test_bb_open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    f_test_bb_open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    f_test_mhsi_bb_file_info_indx = 1U;



    /* use qc dir db parser to open dir db */
    /* get all files for lang independent and add to list */
    request_criteria.directory_db_name = dir_db_name;
    request_criteria.request_type = MHSI_QC_DIR_REQUEST_TYPE_GET_RECORDS_FOR_LANG;
    request_criteria.element.language = NULL;
    request_criteria.directory_db_callback = Test_mhsi_bb_DirDBCb;

    mhsi_status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_INT_STATUS_OK);


    /* get all files for lang dependant and add the list */
    request_criteria.element.language = language;
    request_criteria.directory_db_callback = Test_mhsi_bb_DirDBCb;

    mhsi_status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_INT_STATUS_OK);



    f_test_bb_open_mod_byname_param.file_details_cfg.file_count = f_test_mhsi_bb_file_info_indx;

    f_test_bb_open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    f_test_bb_open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    f_test_bb_open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    f_test_bb_open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    f_test_bb_open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    f_test_bb_open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;


    mhsi_status = ConfigAcquisition_TestcaseCfg(test_mhsi_bb_OMBN);

    status = (mhsi_status != MHSI_CUNIT_STATUS_OK) ? MHSI_CUNIT_STATUS_NOT_OK : MHSI_CUNIT_STATUS_OK;

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: TEST_MHSI_BB_StopAcquisition
*******************************************************************************/
/*!
* @brief     Stop files acquisition.
*
* @retval    Returns the status of the request as MHSI_CUNIT_INT_STATUS.
*            possible values are
*            MHSI_CUNIT_STATUS_OK - Request executed successfully.
*            MHSI_CUNIT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
MHSI_CUNIT_STATUS TEST_MHSI_BB_StopAcquisition(void)
{
    MHSI_API_STATUS mhsi_status;
    MHSI_CUNIT_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_BB_StopAcquisition");
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_BB_TIMEOUT);

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_test_bb_sched_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    status = (mhsi_status != MHSI_API_STATUS_OK) ? MHSI_CUNIT_STATUS_NOT_OK: MHSI_CUNIT_STATUS_OK;

    mhsi_status = MHSI_API_UnRegisterServiceAcquisitionListener(f_test_bb_svc_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterServiceAcquisitionListener, mhsi_status:[0x%x]", mhsi_status));

    status |= (mhsi_status != MHSI_API_STATUS_OK) ? MHSI_CUNIT_STATUS_NOT_OK: MHSI_CUNIT_STATUS_OK;

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: TEST_MHSI_BB_StartAcquisition
*******************************************************************************/
/*!
* @brief     Configure MHSI and start acquisition.
*
* @param[in] acqu_type          Type of acquisition
* @param[in] override_listener  Schedule info listener to override if required.
*                               Uses default listener if NULL.
*
* @retval    Returns the status of the request as MHSI_CUINT_STATUS.
*            possible values are
*            MHSI_CUNIT_STATUS_OK - Request executed successfully.
*            MHSI_CUNIT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
MHSI_CUNIT_STATUS TEST_MHSI_BB_StartAcquisition(MHSI_TEST_BB_ACQU_TYPE acqu_type,
                                                MHSI_API_SCHEDULE_INFO_LISTENER override_listener)
{
    uint32_t max_depth;
    uint32_t min_depth;
    TEST_MHSI_START_PARAMS start_params;
    MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO acqu_info;
    MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO depth_info;
    TEST_MHSI_ACQUISITION_CONFIG config;
    MHSI_API_STATUS mhsi_status;
    MHSI_CUNIT_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_BB_StartAcquisition");
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(f_test_mhsi_bb_is_override_config == true)
    {
        acqu_info = f_test_mhsi_bb_override_acqu_info;
        depth_info = f_test_mhsi_bb_override_depth_info;
        config = f_test_mhsi_bb_override_config_info;

        f_test_mhsi_bb_is_override_config = false;
    }
    else
    {
        acqu_info = f_mhsi_bb_dual_memory;
        depth_info = f_mhsi_bb_dual_storage;
        config = f_mhsi_test_bb_dual_path;
    }

    acqu_info.schedule_depth_info = &depth_info;
    config.sched_acqu_info = &acqu_info;

    max_depth = TEST_MHSI_BB_DEFAULT_DEPTH;
    min_depth = TEST_MHSI_BB_DEFAULT_DEPTH;

    if(MHSI_TEST_BB_ACQU_TYPE_SERVICE == acqu_type)
    {
        max_depth = 0U;
        min_depth = 0U;
    }

    config.sched_acqu_info = &acqu_info;
    config.max_depth_hours = max_depth;
    config.min_depth_hours = min_depth;
    config.pid = TEST_MHSI_BB_APPLICATION_PID;

    start_params.acqu_config = &config;
    start_params.preferred_si_language = f_test_mhsi_bb_lang;
    start_params.schedule_info_listener = (NULL != override_listener) ? override_listener : Test_mhsi_BB_ScheduleInfoListener;
    start_params.svc_acquisition_listener = Test_mhsi_BB_ServiceAcquisitionListener;

    mhsi_status = Test_MHSI_SchInfoListConfigAndStart(&start_params);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    f_test_bb_sched_listener = start_params.schedule_info_listener;
    f_test_bb_svc_listener = start_params.svc_acquisition_listener;

    if(MHSI_API_STATUS_OK == mhsi_status)
    {
        if(-1 != TEST_MHSI_BB_WaitForResponse(&f_test_mhsi_bb_acqu_sem,
                                              TEST_MHSI_BB_TIMEOUT))
        {
            TEST_ASSERT_EQUAL(f_test_mhsi_bb_svc_acqu_status, MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED);
        }
        else
        {
            mhsi_status = MHSI_API_STATUS_NOT_OK;
        }

        if(NULL == override_listener)
        {
            if(-1 != TEST_MHSI_BB_WaitForResponse(&f_test_mhsi_bb_acqu_sem,
                                                  TEST_MHSI_BB_TIMEOUT))
            {
                TEST_ASSERT_EQUAL(f_test_mhsi_bb_acqu_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
            }
            else
            {
                mhsi_status = MHSI_API_STATUS_NOT_OK;
            }
        }
    }

    status = (mhsi_status != MHSI_API_STATUS_OK) ? MHSI_CUNIT_STATUS_NOT_OK: MHSI_CUNIT_STATUS_OK;

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

MHSI_CUNIT_STATUS TEST_MHSI_BB_OverrideConfigInfo(MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO acqu_info,
                                                  MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO depth_info,
                                                  TEST_MHSI_ACQUISITION_CONFIG config)
{
    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_BB_Init");
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_test_mhsi_bb_override_acqu_info = acqu_info;
    f_test_mhsi_bb_override_depth_info = depth_info;
    f_test_mhsi_bb_override_config_info = config;

    f_test_mhsi_bb_is_override_config = true;

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_CUNIT_STATUS_OK);
    return MHSI_CUNIT_STATUS_OK;
}

/*******************************************************************************
* Function Name: TEST_MHSI_BB_Init
*******************************************************************************/
/*!
* @brief     Initialise building block for further operations.
*
* @retval    Returns the status of the request as MHSI_CUINT_STATUS.
*            possible values are
*            MHSI_CUNIT_STATUS_OK - Request executed successfully.
*            MHSI_CUNIT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
MHSI_CUNIT_STATUS TEST_MHSI_BB_Init(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_BB_Init");
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (0 != sem_init(&f_test_mhsi_bb_acqu_sem, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED"));
    }
    else
    {
        status = MHSI_CUNIT_STATUS_OK;
    }

    MHSI_CUNIT_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: TEST_MHSI_BB_Term
*******************************************************************************/
/*!
* @brief    Terminate building block.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_CUNIT_STATUS_OK - Request executed successfully.
*            MHSI_CUNIT_STATUS_NOT_OK - Otherwise.
*******************************************************************************/
MHSI_CUNIT_STATUS TEST_MHSI_BB_Term(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN("TEST_MHSI_BB_Term");
    MHSI_CUNIT_LOG_FN_ENTRY();

    (void)sem_destroy(&f_test_mhsi_bb_acqu_sem);

    MHSI_CUNIT_LOG_FN_EXIT(MHSI_CUNIT_STATUS_OK);
    return MHSI_CUNIT_STATUS_OK;
}

/*******************************************************************************
* Function Name: TEST_MHSI_BB_WaitForResponse
*******************************************************************************/
/*!
* @brief     Wait for response for a given period of time.
*
* @param[in] p_sem        The semaphore to wait on.
* @param[in] timeout      The time to wait.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            0 - Request executed successfully.
*            -1 - Otherwise
*******************************************************************************/
int TEST_MHSI_BB_WaitForResponse(sem_t      *p_sem,
                                int         timeout)
{
    struct timespec ts;
    int             rv = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_MHSI_BB_WaitForResponse"));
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


void MHSI_Test_BB_RemoveSvcBinxmlSupport(uint32_t service_db_flag_bits,
                                         uint32_t service_group_db_flag_bits)
{
    MHSI_CFG_ALL_INFO *mhsi_cfg_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_Test_BB_RemoveSvcBinxmlSupport"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_CUNIT_LOG_INFO(("Clearing bits 0x%x and 0x%x from service and service group db", service_db_flag_bits, service_group_db_flag_bits));

    MHSI_CFG_RetrieveAllInfo(&mhsi_cfg_params);

    f_test_mhsi_bb_cfg_params = *mhsi_cfg_params;

    if(mhsi_cfg_params->service_db_columns & service_db_flag_bits)
    {
        mhsi_cfg_params->service_db_columns &= ~(service_db_flag_bits);
    }

    if(mhsi_cfg_params->service_db_columns & service_group_db_flag_bits)
    {
        mhsi_cfg_params->service_db_columns &= ~(service_group_db_flag_bits);
    }

    MHSI_CFG_AssignConfigValues(mhsi_cfg_params);
}


void MHSI_Test_BB_RestoreSvcBinxmlSupport(void)
{
    MHSI_CFG_AssignConfigValues(&f_test_mhsi_bb_cfg_params);
}


void TEST_MHSI_BB_InitMemCheck(void)
{
    uint32_t poolsize = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_MHSI_BB_InitMemCheck"));
    MHSI_LOG_FN_ENTRY();

    poolsize = MEMMAN_API_GetMemorySizeP(g_mhsi_mem_pool,MEMMAN_API_MemInfoPoolTotalSize);
    f_test_mhsi_bb_mem_free_size = MEMMAN_API_GetMemorySizeP(g_mhsi_mem_pool,MEMMAN_API_MemInfoPoolFreeSize);

    MHSI_CUNIT_LOG_INFO(("INIT MEM CHECK : MHSI MEMORY STATS : TOTAL = %d   FREE = %d",
                         poolsize,
                         f_test_mhsi_bb_mem_free_size));
}

int Test_MHSI_BB_CheckMemLeak(void)
{
    uint32_t poolsize = 0U, poolfree = 0U;
    int ret = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_BB_CheckMemLeak"));

    /*wait for a few seconds for the test to complete i.e. the callback to execute and the memory to be freed*/
    sleep(2U);

    poolsize = MEMMAN_API_GetMemorySizeP(g_mhsi_mem_pool,MEMMAN_API_MemInfoPoolTotalSize);
    poolfree = MEMMAN_API_GetMemorySizeP(g_mhsi_mem_pool,MEMMAN_API_MemInfoPoolFreeSize);
    MHSI_CUNIT_LOG_INFO(("MHSI MEMORY STATS : TOTAL = %d   FREE = %d",poolsize,poolfree));

    if((poolfree != f_test_mhsi_bb_mem_free_size) && (f_test_mhsi_bb_mem_free_size > poolfree))
    {
        MHSI_CUNIT_LOG_ERR(("MEMORY LEAK AFTER TEST ==>> before : %d , after : %d",
                            f_test_mhsi_bb_mem_free_size,
                            poolfree));

        TEST_ASSERT_EQUAL(f_test_mhsi_bb_mem_free_size,poolfree);
    }
    else
    {
        ret = 0;
    }

    f_test_mhsi_bb_mem_free_size = poolfree;

    return ret;
}


int TEST_MHSI_BB_GetSystemString(SYSTEMSTRING_Handle sys_string,
                                 uint8_t            *bytes,
                                 uint32_t            max_len,
                                 uint32_t           *length)
{
    int ret = -1;
    uint32_t byteLength = 0U;
    uint32_t actualLength = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_BB_CheckMemLeak"));

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetByteLength(sys_string,
                                                            SYSTEMSTRING_ENCODING_UNCHANGED,
                                                            &byteLength))
    {
        MHSI_CUNIT_LOG_ERR(("SYSTEMSTRING_GetByteLength failed"));
    }
    else
    {
        if((0U != byteLength) &&
           (byteLength <= max_len))
        {
            if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_GetBytes(sys_string,
                                                               SYSTEMSTRING_ENCODING_UNCHANGED,
                                                               max_len,
                                                               &actualLength,
                                                               bytes))

            {
                MHSI_CUNIT_LOG_ERR(("SYSTEMSTRING_GetBytes failed"));
            }
            else
            {
                ret = 0;
            }
        }
    }

    return ret;
}
