/*****************************************************************************
 *	File name : mhsi_test_suite_evt_extract_ex_partial.c
 *	Purpose	  : This file contains suite definitions for test cases which extract partial event lists.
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
#include "systemstring.h"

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
#define TEST_MHSI_PARTIAL_EVENTS_MIN_DEPTH                 (24U)

#define TEST_MHSI_PARTIAL_EVENTS_DEFAULT_DEPTH             (168U)
#define TEST_MHSI_PARTIAL_EVENTS_SCHEDULE_START_TIME (1325700000U)
#define TEST_MHSI_PARTIAL_EVENTS_SCHEDULE_END_TIME   (TEST_MHSI_PARTIAL_EVENTS_SCHEDULE_START_TIME + (TEST_MHSI_PARTIAL_EVENTS_DEFAULT_DEPTH * 3600U))

#define TEST_MHSI_PARTIAL_EVENTS_NUM_SEGMENTS              (4U)

#define TEST_MHSI_PARTIAL_EVENTS_NUM_FILES                 (14U)
#define TEST_MHSI_PARTIAL_EVENTS_SRC_FILE_PATH             ("/NDS/test/upc_db/config_acqu/")
#define TEST_MHSI_PARTIAL_EVENTS_DIR_DB_PATH               ("/NDS/test/upc_db/config_acqu/directory.db")


#define TEST_MHSI_PARTIAL_EVENTS_TIMEOUT                   (70U)

#define TEST_MHSI_PARTIAL_EVENTS_SVC_ID                    (102U)
#define TEST_MHSI_PARTIAL_EVENTS_TS_ID                     (65501U)
#define TEST_MHSI_PARTIAL_EVENTS_NET_ID                    (1U)

#define TEST_MHSI_PARTIAL_EVENTS_SIZE_DEFAULT              (20800U)

#define TEST_MHSI_PARTIAL_EVENTS_RAM_PATH                  ("/NDS/MHSI")
#define TEST_MHSI_PARTIAL_EVENTS_HDD_PATH                  ("/NDS/etc/")

#define TEST_MHSI_PARTIAL_EVENTS_APPLICATION_PID           (141U)

#define TEST_MHSI_PARTIAL_EVENTS_MAX_RESULTS_REQD          (30U)


static void Test_MHSI_PartialEvents_ScheduleInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                                         MHSI_API_SCHEDULE_INFO* schedule_info);

static void Test_MHSI_PartialEvents_ServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                    MHSI_API_SERVICE_ACQUISITION_INFO *svc_acquisition_info);

/******************************** file scope variables **********************************/

static sem_t           f_test_mhsi_partial_events_sem;
static sem_t           f_test_mhsi_partial_events_sem_2;
static MHSI_API_SCHEDULE_INFO_NOTIFICATION f_test_mhsi_partial_events_status;


static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_partial_events_dual_storage[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_PARTIAL_EVENTS_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_PARTIAL_EVENTS_RAM_PATH,
      1U,
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_PARTIAL_EVENTS_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_PARTIAL_EVENTS_HDD_PATH,
      0xFFU,
    }
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_partial_events_dual_memory =
{
    2U,
    &f_mhsi_partial_events_dual_storage[0]
};

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_partial_events_dual_path =
{
    TEST_MHSI_PARTIAL_EVENTS_APPLICATION_PID,
    TEST_MHSI_PARTIAL_EVENTS_DEFAULT_DEPTH,
    TEST_MHSI_PARTIAL_EVENTS_MIN_DEPTH,
    &f_mhsi_partial_events_dual_memory
};

static TEST_MHSI_START_PARAMS  f_mhsi_partial_events_start_params =
{
    Test_MHSI_PartialEvents_ScheduleInfoListener,
    &f_mhsi_test_partial_events_dual_path,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    Test_MHSI_PartialEvents_ServiceAcquisitionListener
};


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


/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIScheduleInfoListener
 *
 * Brief         : the schedule info listener, listener will be called when the
 *                  schedule info is getting changed.
 *------------------------------------------------------------------------------------
 */
static void Test_MHSI_PartialEvents_ScheduleInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                    MHSI_API_SCHEDULE_INFO* schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_PartialEvents_ScheduleInfoListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(schedule_info_notification)
    {
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED"));
            f_test_mhsi_partial_events_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED;
            sem_post(&f_test_mhsi_partial_events_sem);
            sem_wait(&f_test_mhsi_partial_events_sem_2);

            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED"));
            f_test_mhsi_partial_events_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED;
            sem_post(&f_test_mhsi_partial_events_sem);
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

static MHSI_CUNIT_STATUS Test_mhsi_PartialEvents_OpenModuleByName(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_PartialEvents_OpenModuleByName"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL; /* currently not used */

    open_mod_byname_param.file_details_cfg.file_count = TEST_MHSI_PARTIAL_EVENTS_NUM_FILES;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path, TEST_MHSI_PARTIAL_EVENTS_SRC_FILE_PATH);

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


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 5;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;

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
 * test_mhsi_partial_events_VerifyPartialEventList
 * Always query for full depth.
 * And verify that the GetCount() returns OK and partial results even if full schedule isn't available.
 * Also verify that the count keeps increasing each time.
 *------------------------------------------------------------------------------
 */
static MHSI_API_STATUS test_mhsi_partial_events_VerifyPartialEventList(MHSI_API_STATUS expected_status,
                                                            uint32_t        min_event_count,
                                                            uint32_t       *event_count)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_SERVICE_REF service_reference = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[3U];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;
    MHSI_API_IN_PARAM_START_TIME start_time_info = {0};
    MHSI_API_IN_PARAM_END_TIME end_time_info = {0};

    MHSI_CUNIT_LOG_DECLARE_FN(("test_mhsi_partial_events_VerifyPartialEventList"));

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    start_time_info.start_time = TEST_MHSI_PARTIAL_EVENTS_SCHEDULE_START_TIME;
    start_time_info.inclusive_start_time = true;
    in_param_bag[0].element.aggr_data.pdata = &start_time_info;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO;
    end_time_info.end_time = TEST_MHSI_PARTIAL_EVENTS_SCHEDULE_END_TIME;
    end_time_info.inclusive_end_time = true;
    in_param_bag[1].element.aggr_data.pdata = &end_time_info;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_END_TIME);

    service_reference.service_id = TEST_MHSI_PARTIAL_EVENTS_SVC_ID;
    service_reference.network_id = TEST_MHSI_PARTIAL_EVENTS_NET_ID;
    service_reference.ts_id = TEST_MHSI_PARTIAL_EVENTS_TS_ID;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag[2].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[2].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[2].element.aggr_data.pdata = &service_ref;
    in_param_bag[2].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 3u;
    input_event.num_of_results = TEST_MHSI_PARTIAL_EVENTS_MAX_RESULTS_REQD;

    input_event.request_fields  = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_EVENT_SYNOPSIS;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_PARENTAL_RATING;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_RECORD_REPLAY;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_GROUP_INFO;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_AUDIO_TYPE;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_SUBTITLE_TYPE;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_FLAGS;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_COPY_CONTROL_TYPE;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_EVENT_REF;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_REF;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_CA_INFO;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_IPPV_PRODUCT_ID;

    output_event.event_results = NULL;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_MHSI_PARTIAL_EVENTS_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_MHSI_PARTIAL_EVENTS_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected min count = %d\n",__FILE__,
                                                                                 __LINE__,
                                                                                 status,
                                                                                 num_results,
                                                                                 min_event_count);
    TEST_ASSERT_EQUAL(expected_status, status);

    TEST_ASSERT_EQUAL(1,(num_results >= min_event_count));
    *event_count = num_results;

    input_event.num_of_results = TEST_MHSI_PARTIAL_EVENTS_MAX_RESULTS_REQD;
    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if(status == MHSI_API_STATUS_OK)
    {
        TEST_ASSERT_NOT_EQUAL(NULL,output_event.event_results);
    }

    free(input_event.memory_chunk);
    return status;
}

static void Test_PartialEvents_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties;
    uint32_t ii;

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);
    for(ii = 0U; ii < 13U; ii++)
    {
        service_properties.lcn = 0U;
        service_properties.service_flag = 0U;
        service_properties.service_genre = 0U;

        service_properties.service_reference.network_id = TEST_MHSI_PARTIAL_EVENTS_NET_ID;
        service_properties.service_reference.ts_id = TEST_MHSI_PARTIAL_EVENTS_TS_ID;
        service_properties.service_reference.service_id = TEST_MHSI_PARTIAL_EVENTS_SVC_ID + ii;

        MHSI_API_AddToServiceLineUp(1U,&service_properties);
    }
    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}


/*------------------------------------------------------------------------------
 * Test_MHSI_ExtractPartialEventList
 * While shcedule is being acquired, query for events and verify that partial results are give.
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_ExtractPartialEventList(void)
{

    MHSI_API_STATUS     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;
    uint32_t            ii;
    uint32_t            event_count = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_ExtractPartialEventList"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    /* Configure Mock MHC APIs */
    mhsi_cunit_status = ConfigAcquisition_TestcaseCfg(Test_mhsi_PartialEvents_OpenModuleByName);
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {
        /* Register Schedule Info Listener, configure acquisition parameters and Do MHSI Satrt */
        mhsi_status = Test_MHSI_SchInfoListConfigAndStart(&f_mhsi_partial_events_start_params);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Test_MHSI_SchInfoListConfigAndStart, mhsi_status:[0x%x]", mhsi_status));
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("ConfigAcquisition_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }

    for(ii = 0U; ii < TEST_MHSI_PARTIAL_EVENTS_NUM_SEGMENTS ; ii++)
    {
        TEST_WaitForResponse(&f_test_mhsi_partial_events_sem,
                             TEST_MHSI_PARTIAL_EVENTS_TIMEOUT);

        TEST_ASSERT_EQUAL(f_test_mhsi_partial_events_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED);

        test_mhsi_partial_events_VerifyPartialEventList(MHSI_API_STATUS_OK, event_count, &event_count);

        (void)sem_post(&f_test_mhsi_partial_events_sem_2);
    }


    TEST_WaitForResponse(&f_test_mhsi_partial_events_sem,
                         TEST_MHSI_PARTIAL_EVENTS_TIMEOUT);

    TEST_ASSERT_EQUAL(f_test_mhsi_partial_events_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_PARTIAL_EVENTS_TIMEOUT);

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                        f_mhsi_partial_events_start_params.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

#if 0 /* not used currently */
static MHSI_CUNIT_STATUS MHSISearchCallback(
                                        MHSI_API_SEARCH_HANDLE search_handle,
                                        MHSI_API_SEARCH_STATUS search_status)
{
    if ((search_status == MHSI_API_SEARCH_STATUS_COMPLETE) ||
        (search_status == MHSI_API_SEARCH_STATUS_PARTIAL))
    {
        (void)sem_post(&f_test_mhsi_partial_events_sem);
    }

    return MHSI_API_STATUS_OK;
}
#endif


static int Suite_PartialEvents_Init(void)
/******************************************************************************/
{
    int retval = -1;
    SYSTEMTIME_CLOCK_CALENDAR clock_cal;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite_PartialEvents_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (0 != sem_init(&f_test_mhsi_partial_events_sem, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED"));
    }
    else if (0 != sem_init(&f_test_mhsi_partial_events_sem_2, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED"));
    }
    else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(TEST_MHSI_PARTIAL_EVENTS_SCHEDULE_START_TIME,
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

    MHSI_Test_BB_RemoveSvcBinxmlSupport((MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG),
                                                 (MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG));

    MHSI_CUNIT_LOG_FN_EXIT(retval);

    return (retval);
}

/******************************************************************************/
static int Suite_PartialEvents_CleanUp(void)
/******************************************************************************/
{
    (void)sem_destroy(&f_test_mhsi_partial_events_sem);
    (void)sem_destroy(&f_test_mhsi_partial_events_sem_2);
    MHSI_Test_BB_RestoreSvcBinxmlSupport();

    return 0;
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_PartialEventList,
 * Initialize MHSI Run Levels and MHSI Component.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_PartialEventList(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[10];

    static CU_TestInfo test_client[] =
    {   { "[PartialEventList]Add service lineup",       Test_PartialEvents_AddServiceLineup},
        { "[PartialEventList]Verify partial event list",    Test_MHSI_ExtractPartialEventList},
        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_PartialEventList", Suite_PartialEvents_Init, Suite_PartialEvents_CleanUp, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_PartialEventList"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitequery);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}


/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSI_PartialEvents_ServiceAcquisitionListener
 *
 * Brief         : the service acquisition listener, listener will be called when the
 *                  schedule info is getting changed.
 *------------------------------------------------------------------------------------
 */
static void Test_MHSI_PartialEvents_ServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                    MHSI_API_SERVICE_ACQUISITION_INFO *svc_acquisition_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_PartialEvents_ServiceAcquisitionListener"));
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

