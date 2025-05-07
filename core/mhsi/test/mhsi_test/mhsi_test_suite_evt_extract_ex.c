/*******************************************************************************
 *	File name : mhsi_test_suite_evt_extract_ex.c
 *	Purpose	  : This file contains test cases related to event information
 *              extraction using generic API.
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
#include "systemlang.h"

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

#define TEST_MHSI_SUITE4_RAM_SIZE_DEFAULT          (302032U) /* Just enough to hold one segment */
#define TEST_MHSI_SUITE4_RAM_PATH                  ("/NDS/MHSI/")

#define TEST_MHSI_SUITE4_HDD_SIZE_DEFAULT          (1185000)
#define TEST_MHSI_SUITE4_HDD_PATH                  ("/NDS/etc/")

#define TEST_MHSI_SUITE4_MAX_SEG                   (0xFFU)
#define TEST_MHSI_SUITE4_DEFAULT_DEPTH             (71U)
#define TEST_MHSI_SUITE4_APPLICATION_PID           (141U)


static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_suite4_dual_storage[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_SUITE4_RAM_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_SUITE4_RAM_PATH,
      1U
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_SUITE4_HDD_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_SUITE4_HDD_PATH,
      TEST_MHSI_SUITE4_MAX_SEG
    }
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_suite4_dual_memory =
{
    2U,
    &f_mhsi_suite4_dual_storage[0]
};

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_suite4_dual_path =
{
    TEST_MHSI_SUITE4_APPLICATION_PID,
    TEST_MHSI_SUITE4_DEFAULT_DEPTH,
    TEST_MHSI_SUITE4_DEFAULT_DEPTH,
    &f_mhsi_suite4_dual_memory
};

static TEST_MHSI_START_PARAMS  f_mhsi_suite4_dual_path_params =
{
    Test_MHSIScheduleInfoListener,
    &f_mhsi_suite4_dual_path,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    Test_MHSIServiceAcquisitionListener
};

void TEST_example_CheckInfo( MHSI_API_OUTPUT_EVENT_EX *output_events);

static TEST_LAST_EVT_WITH_OFFSET_API f_test_get_last_event;

CU_ErrorCode MHSI_CUNIT_Suite4(uint32_t suite_num);
void Suite4_TestCase_14( void );
void Suite4_TestCase_13( void );
void Suite4_TestCase_12( void );
void Suite4_TestCase_11( void );
void Suite4_TestCase_10( void );
void Suite4_TestCase_9( void );
void Suite4_TestCase_8( void );
void Suite4_TestCase_7( void );
void Suite4_TestCase_6( void );
void Suite4_TestCase_5( void );
void Suite4_TestCase_4( void );
void Suite4_TestCase_3( void );
void Suite4_TestCase_2( void );
void Suite4_TestCase_1( void );
void Suite4_TestCase_Term( void );
void Suite4_TestCase_Init( void );
static MHSI_API_STATUS TEST_example_GetResultCountForMatchingGroupId(void);
static MHSI_API_STATUS TEST_example_GetResultCountForMatchingCRID(void);
static MHSI_API_STATUS TEST_example_GetEventByTimeOverlapping(void);
static MHSI_API_STATUS TEST_example_GetEventInScheduleWindowInvalidService(void);
static MHSI_API_STATUS TEST_example_GetEventByEventRefWindow( void );
static MHSI_API_STATUS TEST_example_GetEventByContentRefWindow( void );
static MHSI_API_STATUS TEST_example_GetEventByEventRef( void );
static MHSI_API_STATUS TEST_example_GetEventByContentRef( void );
static MHSI_API_STATUS TEST_example_GetEventByEvtGroupIDAndUPID( void );
static MHSI_API_STATUS TEST_example_GetEventByGroupID( void );
static MHSI_API_STATUS TEST_example_GetEventByEvtWnd(void);
static MHSI_API_STATUS TEST_example_GetWndEventByID(void);
static MHSI_API_STATUS TEST_example_GetEventByID(void);
static MHSI_API_STATUS TEST_example_GetEventByTime(void);
static MHSI_API_STATUS TEST_example_GetEventByDefaultTime(void);
static int Suite4_CleanUp_Func(void);
static int Suite4_Init_Func(void);
static int f_test_example_events_count = 92;

#define TEST_EXAMPLE_MAX_IN_PARAM_BAGS  (10)

/******************************************************************************/
static int Suite4_Init_Func(void)
/******************************************************************************/
{
    return (SuiteCommonInitFunc());
}

/******************************************************************************/
static int Suite4_CleanUp_Func(void)
/******************************************************************************/
{
    return (SuiteCommonCleanUpFunc());
}

#define TEST_EXAMPLE_MAX_RESULTS_REQD   (10)

/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetEventByTime(void)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_SERVICE_REF service_reference = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;
    MHSI_API_IN_PARAM_START_TIME start_time_info = {0};
    MHSI_API_EVENT_BASIC_INFO basic_evt_info = {0};
    uint16_t offset = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetEventByTime"));

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    start_time_info.start_time = 1300303200u;
    start_time_info.inclusive_start_time = true;
    in_param_bag[0].element.aggr_data.pdata = &start_time_info;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);

    service_reference.service_id = 4u;
    service_reference.network_id = 12345u;
    service_reference.ts_id = 20u;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[1].element.aggr_data.pdata = &service_ref;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 2u;

    /* to test the API GetLastEventResultWithOffset */
    input_event.num_of_results = 9U;

    status = MHSI_API_GetLastEventResultWithOffset(&input_event, &basic_evt_info, &offset);

    TEST_ASSERT_EQUAL(status,MHSI_API_STATUS_OK);

    if (MHSI_API_STATUS_OK == status)
    {
        printf("\nLast event: offset: %u, event_id: %u,start_time: %u, duration: %u",offset, basic_evt_info.event_id, basic_evt_info.start_date_time, basic_evt_info.duration);

        f_test_get_last_event.is_test_enable = true;
        f_test_get_last_event.offset = offset;
        f_test_get_last_event.evt_basic_info.duration = basic_evt_info.duration;
        f_test_get_last_event.evt_basic_info.event_id = basic_evt_info.event_id;
        f_test_get_last_event.evt_basic_info.start_date_time = basic_evt_info.start_date_time;
    }

    /* reset to appropriate value */
    input_event.num_of_results = TEST_EXAMPLE_MAX_RESULTS_REQD;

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

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             f_test_example_events_count);
    TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    f_test_get_last_event.is_test_enable = false;

    free(input_event.memory_chunk);
    return status;
}



/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetEventByDefaultTime(void)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_SERVICE_REF service_reference = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetEventByDefaultTime"));

    f_test_example_events_count = 103;
    service_reference.service_id = 4u;
    service_reference.network_id = 12345u;
    service_reference.ts_id = 20u;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.aggr_data.pdata = &service_ref;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 1u;
    input_event.num_of_results = TEST_EXAMPLE_MAX_RESULTS_REQD;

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

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             f_test_example_events_count);
    TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);
    return status;
}

#undef TEST_EXAMPLE_MAX_RESULTS_REQD
#define TEST_EXAMPLE_MAX_RESULTS_REQD   (1)



/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetEventByID(void)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_SERVICE_REF service_reference = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;
    MHSI_API_EVENT_BASIC_INFO basic_evt_info = {0};
    uint16_t offset = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetEventByID"));

    f_test_example_events_count = 1;
    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_I_EVENT_ID;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.int_value = 96u;

    service_reference.service_id = 4u;
    service_reference.network_id = 12345u;
    service_reference.ts_id = 20u;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[1].element.aggr_data.pdata = &service_ref;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 2u;
    input_event.num_of_results = TEST_EXAMPLE_MAX_RESULTS_REQD;

    status = MHSI_API_GetLastEventResultWithOffset(&input_event, &basic_evt_info, &offset);

    TEST_ASSERT_EQUAL(status,MHSI_API_STATUS_OK);

    if (MHSI_API_STATUS_OK == status)
    {
        printf("\nLast event: offset: %u, event_id: %u,start_time: %u, duration: %u",offset, basic_evt_info.event_id, basic_evt_info.start_date_time, basic_evt_info.duration);

        f_test_get_last_event.is_test_enable = true;
        f_test_get_last_event.offset = offset;
        f_test_get_last_event.evt_basic_info.duration = basic_evt_info.duration;
        f_test_get_last_event.evt_basic_info.event_id = basic_evt_info.event_id;
        f_test_get_last_event.evt_basic_info.start_date_time = basic_evt_info.start_date_time;
    }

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

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             f_test_example_events_count);
    TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    f_test_get_last_event.is_test_enable = false;

    free(input_event.memory_chunk);
    return status;
}

#undef TEST_EXAMPLE_MAX_RESULTS_REQD
#define TEST_EXAMPLE_MAX_RESULTS_REQD   (1)


/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetWndEventByID(void)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_SERVICE_REF service_reference = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;
    MHSI_API_IN_PARAM_START_TIME start_time_info = {0};
    MHSI_API_IN_PARAM_END_TIME end_time_info = {0};

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetWndEventByID"));

    f_test_example_events_count = 0; /* border line event shall not be included MSCQ1581910 */
    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    start_time_info.start_time = 1300303200u;
    start_time_info.inclusive_start_time = true;
    in_param_bag[0].element.aggr_data.pdata = &start_time_info;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO;
    end_time_info.end_time = 1300362300u;
    end_time_info.inclusive_end_time = true;
    in_param_bag[1].element.aggr_data.pdata = &end_time_info;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_END_TIME);

    in_param_bag[2].param_type = MHSI_API_IN_PARAM_TYPE_I_EVENT_ID;
    in_param_bag[2].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[2].element.int_value = 96u;

    service_reference.service_id = 4u;
    service_reference.network_id = 12345u;
    service_reference.ts_id = 20u;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag[3].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[3].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[3].element.aggr_data.pdata = &service_ref;
    in_param_bag[3].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 4u;
    input_event.num_of_results = TEST_EXAMPLE_MAX_RESULTS_REQD;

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

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             f_test_example_events_count);
    TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

/* Border event shall not be included in the result MSCQ1581910 therefore expecting 0 results in this case.

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);
*/
    status = MHSI_API_STATUS_OK; /* set status OK as borderline event shall not be included */

    free(input_event.memory_chunk);
    return status;
}

#undef TEST_EXAMPLE_MAX_RESULTS_REQD
#define TEST_EXAMPLE_MAX_RESULTS_REQD   (10)


/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetEventByEvtWnd(void)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_SERVICE_REF service_reference = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;
    MHSI_API_IN_PARAM_START_TIME start_time_info = {0};
    MHSI_API_IN_PARAM_END_TIME end_time_info = {0};
    MHSI_API_EVENT_BASIC_INFO basic_evt_info = {0};
    uint16_t offset = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetEventByEvtWnd"));

    f_test_example_events_count = 48;
    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    start_time_info.start_time = 1300303200u;
    start_time_info.inclusive_start_time = false;
    in_param_bag[0].element.aggr_data.pdata = &start_time_info;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO;
    end_time_info.end_time = 1300423200u;
    end_time_info.inclusive_end_time = true;
    in_param_bag[1].element.aggr_data.pdata = &end_time_info;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_END_TIME);

    service_reference.service_id = 4u;
    service_reference.network_id = 12345u;
    service_reference.ts_id = 20u;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag[2].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[2].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[2].element.aggr_data.pdata = &service_ref;
    in_param_bag[2].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 3u;

    input_event.num_of_results = 2U; /* to test GetLastEventResultWithOffset API */
    status = MHSI_API_GetLastEventResultWithOffset(&input_event, &basic_evt_info, &offset);

    TEST_ASSERT_EQUAL(status,MHSI_API_STATUS_OK);

    if (MHSI_API_STATUS_OK == status)
    {
        printf("\nLast event: offset: %u, event_id: %u,start_time: %u, duration: %u",offset, basic_evt_info.event_id, basic_evt_info.start_date_time, basic_evt_info.duration);

        f_test_get_last_event.is_test_enable = true;
        f_test_get_last_event.offset = offset;
        f_test_get_last_event.evt_basic_info.duration = basic_evt_info.duration;
        f_test_get_last_event.evt_basic_info.event_id = basic_evt_info.event_id;
        f_test_get_last_event.evt_basic_info.start_date_time = basic_evt_info.start_date_time;
    }

    input_event.num_of_results = TEST_EXAMPLE_MAX_RESULTS_REQD;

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

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             f_test_example_events_count);
    TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    f_test_get_last_event.is_test_enable = false;

    free(input_event.memory_chunk);
    return status;
}

#undef TEST_EXAMPLE_MAX_RESULTS_REQD
#define TEST_EXAMPLE_MAX_RESULTS_REQD   (10)


/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetEventByGroupID( void )
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;
    MHSI_API_EVENT_BASIC_INFO basic_evt_info = {0};
    uint16_t offset = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetEventByGroupID"));

    f_test_example_events_count = 50;
    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_I_GROUP_ID;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.int_value = 1665821820u;

    input_event.in_param_bag = in_param_bag;
    input_event.start_offset = 0U;
    input_event.num_of_params = 1u;
    input_event.num_of_results = TEST_EXAMPLE_MAX_RESULTS_REQD;

    /* since the API is not supported for group id filter */
    status = MHSI_API_GetLastEventResultWithOffset(&input_event, &basic_evt_info, &offset);

    TEST_ASSERT_EQUAL(status,MHSI_API_STATUS_FEATURE_NOT_SUPPORTED);

    printf("\nMHSI_API_GetLastEventResultWithOffset status: 0x%x\n",status);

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

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             f_test_example_events_count);
    TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);
    return status;
}

#undef TEST_EXAMPLE_MAX_RESULTS_REQD
#define TEST_EXAMPLE_MAX_RESULTS_REQD   (1)


/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetEventByEvtGroupIDAndUPID( void )
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetEventByEvtGroupIDAndUPID"));

    f_test_example_events_count = 1;
    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_I_GROUP_ID;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.int_value = 1665821820u;

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_I_UNIQUE_PROGRAM_ID;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[1].element.int_value = 145826273u;

    input_event.in_param_bag = in_param_bag;
    input_event.start_offset = 0U;
    input_event.num_of_params = 2u;
    input_event.num_of_results = TEST_EXAMPLE_MAX_RESULTS_REQD;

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

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             f_test_example_events_count);
    TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);
    return status;
}

#undef TEST_EXAMPLE_MAX_RESULTS_REQD
#define TEST_EXAMPLE_MAX_RESULTS_REQD   (10)


/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetEventByContentRef( void )
/******************************************************************************/
{
    MHSI_API_STATUS                     status = MHSI_API_STATUS_NOT_OK;
    SYSTEM_STATUS                       sys_status;
    MHSI_API_INPUT_EVENT_EX             input_event;
    MHSI_API_OUTPUT_EVENT_EX            output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER     in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT               event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    uint32_t                            memory_chunk_value = 0;
    uint16_t                            num_results = 0U;
    SYSTEMSTRING_Handle                 system_string_content_ref;
    char                               *plain_string_content_ref = "/4-0000-0000-1700362300";

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetEventByContentRef"));

    sys_status = SYSTEMSTRING_Create((uint8_t*)plain_string_content_ref,
                                     (uint8_t)(strlen(plain_string_content_ref)),
                                     SYSTEMSTRING_ENCODING_DVB,
                                     SYSTEMLANG_TO_NUMBER('e','n','g'),
                                     true,
                                     &system_string_content_ref);
    TEST_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    f_test_example_events_count = 1;
    if (SYSTEMSTRING_STATUS_OK == sys_status)
    {
        in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF;
        in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        in_param_bag[0].element.string_data.string_type = MHSI_API_STRING_TYPE_SYSTEMSTRING;
        in_param_bag[0].element.string_data.string_element.system_string = system_string_content_ref;

        input_event.in_param_bag = in_param_bag;
        input_event.num_of_params = 1u;
        input_event.num_of_results = TEST_EXAMPLE_MAX_RESULTS_REQD;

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

        output_event.event_results = event_results;

        status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                            NULL,
                                            0,
                                            &memory_chunk_value);

        input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
        input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

        status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
        printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                                 __LINE__,
                                                                                 status,
                                                                                 num_results,
                                                                                 f_test_example_events_count);
        TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

        status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

        if ( status == MHSI_API_STATUS_OK )
            TEST_example_CheckInfo(&output_event);

        free(input_event.memory_chunk);
        (void)SYSTEMSTRING_Destroy(system_string_content_ref);
    }

    return status;
}

#undef TEST_EXAMPLE_MAX_RESULTS_REQD
#define TEST_EXAMPLE_MAX_RESULTS_REQD   (1)


/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetEventByEventRef( void )
/******************************************************************************/
{
    MHSI_API_STATUS                     status = MHSI_API_STATUS_NOT_OK;
    SYSTEM_STATUS                       sys_status;
    MHSI_API_INPUT_EVENT_EX             input_event;
    MHSI_API_OUTPUT_EVENT_EX            output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER     in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT               event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    uint32_t                            memory_chunk_value = 0;
    uint16_t                            num_results = 0U;
    SYSTEMSTRING_Handle                 system_string_event_ref;
    char                               *plain_string_event_ref = "1700362300";

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetEventByEventRef"));

    sys_status = SYSTEMSTRING_Create((uint8_t*)plain_string_event_ref,
                                     (uint8_t)(strlen(plain_string_event_ref)),
                                     SYSTEMSTRING_ENCODING_DVB,
                                     SYSTEMLANG_TO_NUMBER('e','n','g'),
                                     true,
                                     &system_string_event_ref);
    TEST_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    f_test_example_events_count = 1;
    if (SYSTEMSTRING_STATUS_OK == sys_status)
    {
        in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF;
        in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
        in_param_bag[0].element.string_data.string_type = MHSI_API_STRING_TYPE_SYSTEMSTRING;
        in_param_bag[0].element.string_data.string_element.system_string = system_string_event_ref;

        input_event.in_param_bag = in_param_bag;
        input_event.num_of_params = 1u;
        input_event.num_of_results = TEST_EXAMPLE_MAX_RESULTS_REQD;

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

        output_event.event_results = event_results;

        status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                            input_event.in_param_bag,
                                            input_event.num_of_params,
                                            &memory_chunk_value);

        input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
        input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

        status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
        printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                                 __LINE__,
                                                                                 status,
                                                                                 num_results,
                                                                                 f_test_example_events_count);
        TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

        status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

        if ( status == MHSI_API_STATUS_OK )
            TEST_example_CheckInfo(&output_event);

        free(input_event.memory_chunk);
        (void)SYSTEMSTRING_Destroy(system_string_event_ref);
    }
    return status;
}


#undef TEST_EXAMPLE_MAX_RESULTS_REQD
#define TEST_EXAMPLE_MAX_RESULTS_REQD   (1)


/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetEventByContentRefWindow( void )
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    uint32_t memory_chunk_value = 0;
    MHSI_API_IN_PARAM_START_TIME start_time_info = {0};
    MHSI_API_IN_PARAM_END_TIME end_time_info = {0};
    uint16_t num_results = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetEventByContentRefWindow"));

    f_test_example_events_count = 1;
    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
    in_param_bag[0].element.string_data.string_element.plain_string.string = (uint8_t*)"/4-0000-0000-1700362300";
    in_param_bag[0].element.string_data.string_element.plain_string.string_length = strlen((char*)in_param_bag[0].element.string_data.string_element.plain_string.string);

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO;
    end_time_info.end_time = 1300423200u;
    end_time_info.inclusive_end_time = true;
    in_param_bag[1].element.aggr_data.pdata = &end_time_info;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_END_TIME);

    in_param_bag[2].param_type = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[2].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    start_time_info.start_time = 1300303200u;
    start_time_info.inclusive_start_time = false;
    in_param_bag[2].element.aggr_data.pdata = &start_time_info;
    in_param_bag[2].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 3u;
    input_event.num_of_results = TEST_EXAMPLE_MAX_RESULTS_REQD;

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

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             f_test_example_events_count);
    TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);
    return status;
}

#undef TEST_EXAMPLE_MAX_RESULTS_REQD
#define TEST_EXAMPLE_MAX_RESULTS_REQD   (1)


/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetEventByEventRefWindow( void )
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    uint32_t memory_chunk_value = 0;
    MHSI_API_IN_PARAM_START_TIME start_time_info = {0};
    MHSI_API_IN_PARAM_END_TIME end_time_info = {0};
    uint16_t num_results = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetEventByEventRefWindow"));

    f_test_example_events_count = 1;
    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
    in_param_bag[0].element.string_data.string_element.plain_string.string = (uint8_t*)"1700362300";
    in_param_bag[0].element.string_data.string_element.plain_string.string_length = strlen((char*)in_param_bag[0].element.string_data.string_element.plain_string.string);

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    start_time_info.start_time = 1300303200u;
    start_time_info.inclusive_start_time = false;
    in_param_bag[1].element.aggr_data.pdata = &start_time_info;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);

    in_param_bag[2].param_type = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
    in_param_bag[2].operator = MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO;
    end_time_info.end_time = 1300423200u;
    end_time_info.inclusive_end_time = true;
    in_param_bag[2].element.aggr_data.pdata = &end_time_info;
    in_param_bag[2].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_END_TIME);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 3u;
    input_event.num_of_results = TEST_EXAMPLE_MAX_RESULTS_REQD;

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

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             f_test_example_events_count);
    TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);
    return status;
}


/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetEventInScheduleWindowInvalidService(void)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_SERVICE_REF service_reference = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint16_t result_count = 0;
    uint32_t memory_chunk_value = 0;
    MHSI_API_IN_PARAM_START_TIME start_time_info = {0};
    MHSI_API_IN_PARAM_END_TIME end_time_info = {0};

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetEventInScheduleWindowInvalidService"));

    f_test_example_events_count = 0;
    /* Invalid service reference */
    service_reference.service_id = 301u;
    service_reference.network_id = 172u;
    service_reference.ts_id = 10u;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.aggr_data.pdata = &service_ref;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    start_time_info.start_time = 1300303200u;
    start_time_info.inclusive_start_time = false;
    in_param_bag[1].element.aggr_data.pdata = &start_time_info;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);

    in_param_bag[2].param_type = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
    in_param_bag[2].operator = MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO;
    end_time_info.end_time = 1300423200u;
    end_time_info.inclusive_end_time = true;
    in_param_bag[2].element.aggr_data.pdata = &end_time_info;
    in_param_bag[2].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_END_TIME);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 3u;

    status = MHSI_API_GetEventResultsCount(&input_event, &result_count);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             result_count,
                                                                             f_test_example_events_count);
    TEST_ASSERT_EQUAL(result_count,f_test_example_events_count);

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

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    return status;
}

#undef TEST_EXAMPLE_MAX_RESULTS_REQD
#define TEST_EXAMPLE_MAX_RESULTS_REQD   (20)


/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetEventByTimeOverlapping(void)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_SERVICE_REF service_reference = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;
    MHSI_API_IN_PARAM_START_TIME start_time_info = {0};

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetEventByTimeOverlapping"));

    f_test_example_events_count = 92;

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    start_time_info.start_time = 1300303200u;
    start_time_info.inclusive_start_time = false;
    in_param_bag[0].element.aggr_data.pdata = &start_time_info;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);

    service_reference.service_id = 4u;
    service_reference.network_id = 12345u;
    service_reference.ts_id = 20u;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[1].element.aggr_data.pdata = &service_ref;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 2u;
    input_event.num_of_results = TEST_EXAMPLE_MAX_RESULTS_REQD;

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

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             f_test_example_events_count);
    TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);
    return status;
}



/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetResultCountForMatchingCRID(void)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    uint16_t result_count = 0;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetResultCountForMatchingCRID"));

    f_test_example_events_count = 0;
    /* Invalid content reference */
    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_S_EVENT_CONTENT_REF;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
    in_param_bag[0].element.string_data.string_element.plain_string.string = (uint8_t*)"abcdefghijklmnopqrstuvwxyz";
    in_param_bag[0].element.string_data.string_element.plain_string.string_length = 26;

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 1u;

    status = MHSI_API_GetEventResultsCount(&input_event, &result_count);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             result_count,
                                                                             f_test_example_events_count);
    TEST_ASSERT_EQUAL(result_count,f_test_example_events_count);

    return status;
}


/******************************************************************************/
static MHSI_API_STATUS TEST_example_GetResultCountForMatchingGroupId(void)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    uint16_t result_count = 0;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_GetResultCountForMatchingGroupId"));

    f_test_example_events_count = 0;
    /* Invalid group id */
    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_I_GROUP_ID;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.int_value = 342u;

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 1u;

    status = MHSI_API_GetEventResultsCount(&input_event, &result_count);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             result_count,
                                                                             f_test_example_events_count);
    TEST_ASSERT_EQUAL(result_count,f_test_example_events_count);

    return status;
}

void Suite4_TestCase_Term( void )
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_Term"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Stop the MHSI component */
	MHSI_CUNIT_LOG_INFO(("calling MHSI_API_Stop()"));
	mhsi_status = MHSI_API_Stop();
	TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
	MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

	/* delay added after MHSI_API_Stop() so that enough time to cancel all the
	* request given to collect the files
	*/
	sleep(50); /* 50sec delay */

    MHSI_Test_BB_RestoreSvcBinxmlSupport();
}

/*------------------------------------------------------------------------------
 * Suite4_TestCase_1
 * Fetch 'n' events for the given service reference and from given start time.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_1( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_1"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetEventByTime();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetEventByTime, status:[0x%x]", status));

    status = TEST_example_GetEventByDefaultTime();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetEventByDefaultTime, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_OK)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_1 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_1 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Suite4_TestCase_2
 * Fetch event for the given service reference and event identifier.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_2( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_2"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetEventByID();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetEventByID, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_OK)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_2 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_2 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Suite4_TestCase_3
 * Fetch event for the given service reference and window time.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_3( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_3"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetEventByEvtWnd();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetEventByEvtWnd, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_OK)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_3 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_3 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}


/*------------------------------------------------------------------------------
 * Suite4_TestCase_4
 * Fetch event for the given GroupID.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_4( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_4"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetEventByGroupID();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetEventByGroupID, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_OK)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_4 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_4 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Suite4_TestCase_5
 * Fetch event for the given GroupID & UPID.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_5( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_5"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetEventByEvtGroupIDAndUPID();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetEventByEvtGroupIDAndUPID, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_OK)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_5 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_5 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Suite4_TestCase_6
 * Fetch event for the given CONTENT_REF.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_6( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_6"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetEventByContentRef();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetEventByContentRef, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_OK)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_6 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_6 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Suite4_TestCase_7
 * Fetch event for the given EVENT_REF.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_7( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_7"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetEventByEventRef();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetEventByEventRef, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_OK)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_7 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_7 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Suite4_TestCase_8
 * Fetch result count for the given service reference and window time.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_8( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_8"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetEventInScheduleWindowInvalidService();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INFO_NOT_FOUND);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetEventInScheduleWindowInvalidService, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_INFO_NOT_FOUND)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_8 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_8 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Suite4_TestCase_9
 * Fetch event for the given CRID.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_9( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_9"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetResultCountForMatchingCRID();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INFO_NOT_FOUND);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetResultCountForMatchingCRID, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_INFO_NOT_FOUND)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_9 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_9 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Suite4_TestCase_10
 * Fetch event for the given Group ID.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_10( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_10"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetResultCountForMatchingGroupId();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INFO_NOT_FOUND);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetResultCountForMatchingGroupId, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_INFO_NOT_FOUND)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_10 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_10 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}


/*------------------------------------------------------------------------------
 * Suite4_TestCase_11
 * Fetch event for the given service reference and event identifier.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_11( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_11"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetWndEventByID();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetWndEventByID, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_OK)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_11 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_11 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);

}

/*------------------------------------------------------------------------------
 * Suite4_TestCase_12
 * Fetch 'n' events for the given service reference and from given start time.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_12( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_12"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetEventByTimeOverlapping();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetEventByTimeOverlapping, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_OK)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_12 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_12 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Suite4_TestCase_13
 * Fetch event for the given CONTENT_REF.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_13( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_13"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetEventByContentRefWindow();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetEventByContentRefWindow, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_OK)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_13 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_13 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Suite4_TestCase_14
 * Fetch event for the given EVENT_REF.
 *------------------------------------------------------------------------------
 */
void Suite4_TestCase_14( void )
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_14"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    status = TEST_example_GetEventByEventRefWindow();
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("TEST_example_GetEventByEventRefWindow, status:[0x%x]", status));
    if (status == MHSI_API_STATUS_OK)
    {
        TEST_PASS("=== PASSED: Suite4_TestCase_14 ===");
    }
    else
    {
        TEST_FAIL("=== FAILED: Suite4_TestCase_14 ===");
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}


static void Test_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES_EX service_properties[5U];
    uint32_t ii;
    MHSI_API_SERVICE_PROPERTIES_PARAM_BAG params;
    MHSI_API_STATUS status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_AddServiceLineup"));

    params.type = MHSI_API_SERVICE_PARAM_TYPE_FLAGS;
    params.service_param.service_flags.mask = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                               MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;

    status = MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    for(ii = 0U; ii < 5U; ii++)
    {
        service_properties[ii].lcn = 0U;
        params.service_param.service_flags.value = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                                   MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;
        service_properties[ii].service_genre = 0U;

        service_properties[ii].props.num_params = 1U;
        service_properties[ii].props.params = &params;

        service_properties[ii].service_reference.type = MHSI_API_SERVICE_REF_TRIPLET;
        service_properties[ii].service_reference.ref.triplet.network_id = 12345u;
        service_properties[ii].service_reference.ref.triplet.ts_id = 20u;
        service_properties[ii].service_reference.ref.triplet.service_id = ii+1;

        status = MHSI_API_ServiceLineUpChange(MHSI_API_SERVICE_LINE_UP_CHANGE_ADD_SERVICES,
                                              1u,
                                              &service_properties[ii]);
        TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);

    }

    status = MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
}

CU_ErrorCode MHSI_CUNIT_Suite_EventInfoEx(uint32_t suite_num,
                                          char     *suite_name,
                                          TEST_MHSI_CUNIT_EVENT_INFO_EX_INIT suite_init)
{
    CU_ErrorCode    error_code;
    char            cunit_suite_no[10];
    uint8_t         ii;
    char            *test_name = NULL;

    CU_TestInfo test_cases[] = {
        { "[S4_TC000]: Init MHSI",                               NULL },
        { "[s4_TC000]: Add Service lineup",                      Test_AddServiceLineup},

        { "[S4_TC001]: Extract Event By Date Time",              Suite4_TestCase_1 },
        { "[S4_TC002]: Extract Event By EID",                    Suite4_TestCase_2 },
        { "[S4_TC003]: Extract Event By Event Window",           Suite4_TestCase_3 },
        { "[S4_TC011]: Extract Event By Window EventID",         Suite4_TestCase_11 },
        { "[S4_TC012]: Extract Event By Window OverLapping",     Suite4_TestCase_12 },

        { "[S4_TC006]: Extract Event By CONTENT_REF ",              Suite4_TestCase_6 },
         { "[S4_TC007]: Extract Event By EVENT_REF ",               Suite4_TestCase_7 },

        {"[S4_TC013]: Extract Event By CONTENT_REF Window ",       Suite4_TestCase_13 },
        { "[S4_TC014]: Extract Event By EVENT_REF Window",         Suite4_TestCase_14 },

        { "[S4_TC004]: Extract Event By GroupID ",               Suite4_TestCase_4 },
        { "[S4_TC005]: Extract Event By GroupID UPID",           Suite4_TestCase_5 },

        { "[S4_TC008]: Extract Event with Invalid Service Ref ", Suite4_TestCase_8 },
        { "[S4_TC009]: Get Count by CRID ",                      Suite4_TestCase_9 },
        { "[S4_TC010]: Get Count by GroupID ",                   Suite4_TestCase_10 },

        { "[S4_TC11]: Terminate MHSI",                          Suite4_TestCase_Term },
        CU_TEST_INFO_NULL
    };
    test_cases[0].pTestFunc = suite_init;

    for(ii = 0U; ii < ((sizeof(test_cases)/sizeof(test_cases[0])) - 1U); ii++)
    {
        test_name = (char*)malloc(100);
        strcpy(test_name,suite_name);
        strcat(test_name,test_cases[ii].pName);
        test_cases[ii].pName = test_name;
    }

    CU_SuiteInfo suite4[] = {
        { NULL, Suite4_Init_Func, Suite4_CleanUp_Func, test_cases },
        CU_SUITE_INFO_NULL
    };
    suite4[0].pName = suite_name;

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite4"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));

    error_code = CU_register_suites(suite4);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}

void Suite4_Init_SinglePath(void)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    extern sem_t  mhsi_cunit_semaphore;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Configure Mock MHC APIs */
    mhsi_cunit_status = Common_TestcaseCfg();
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {
        /* Register Schedule Info Listener and Do MHSI Satrt */
        mhsi_status = Test_MHSISchInfoListDefaultConfigAndStart(MHSI_CUNIT_LANGUAGE_PREF_1);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Tes_MHSISchInfoListAndStart, mhsi_status:[0x%x]", mhsi_status));

        /* delay added after MHSI_API_Start() so that enough time for data collection */
        sem_wait(&mhsi_cunit_semaphore);
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("Common_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }
}

void Suite4_Init_DualPath(void)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS mhsi_cunit_status = MHSI_CUNIT_STATUS_NOT_OK;
    extern sem_t  mhsi_cunit_semaphore;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite4_TestCase_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Configure Mock MHC APIs */
    mhsi_cunit_status = Common_TestcaseCfg();

    MHSI_Test_BB_RemoveSvcBinxmlSupport((MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG),
                                                 (MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG));

    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {
        /* Register Schedule Info Listener and Do MHSI Satrt */
        mhsi_status = Test_MHSI_SchInfoListConfigAndStart(&f_mhsi_suite4_dual_path_params);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Test_MHSI_SchInfoListConfigAndStart, mhsi_status:[0x%x]", mhsi_status));

        MHSI_API_SetPartitionState(1U, MHSI_API_PARTITION_STATE_AVAILABLE);

        /* delay added after MHSI_API_Start() so that enough time for data collection */
        sem_wait(&mhsi_cunit_semaphore);
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("Common_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }
}
/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite4,
 * Priority-1   MHSI Test cases for retrieving event information using
 *              Generic API interface. MHSI configured for single path.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite4_SinglePath(uint32_t suite_num)
{
    char            suite_name[100] = "EventEx_Single_Path:";

    printf(">> MHSI_CUNIT_Suite4_SinglePath\n");
    return MHSI_CUNIT_Suite_EventInfoEx(suite_num,
                                        suite_name,
                                        Suite4_Init_SinglePath);
    printf("<< MHSI_CUNIT_Suite4_SinglePath\n");
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite4,
 * Priority-1   MHSI Test cases for retrieving event information using
 *              Generic API interface. MHSI configured for dual path.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite4_DualPath(uint32_t suite_num)
{
    char            suite_name[100] = "EventEx_Dual_Path:";

    printf(">> MHSI_CUNIT_Suite4_DualPath\n");
    return MHSI_CUNIT_Suite_EventInfoEx(suite_num,
                                        suite_name,
                                        Suite4_Init_DualPath);
    printf("<< MHSI_CUNIT_Suite4_DualPath\n");
}

/*---------------------------------------------------------------------------------
 * This API prints the information stored inside the output param bag
 *--------------------------------------------------------------------------------*/
void TEST_example_CheckInfo( MHSI_API_OUTPUT_EVENT_EX *output_events )
{
    MHSI_API_EVENT_RESULT *event_results;
    MHSI_API_OUT_PARAM_BAG_PARAMETER *output_param_bag;
    uint32_t param_count;
    uint32_t length,event_count;
    uint32_t count;
    uint32_t num_of_results = 1U;
    char tmp_dump[360];
    bool chk_last_evt_prop = false;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_example_CheckInfo"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    num_of_results = output_events->num_of_results;
    MHSI_CUNIT_LOG_INFO(("\nTotal Event Count: %u",num_of_results));
    for ( event_count = 0U; event_count< num_of_results; ++event_count)
    {
        event_results =&(output_events->event_results[event_count]);
        MHSI_CUNIT_LOG_INFO(("\nEvent Count: %u",event_count));

        if ((f_test_get_last_event.is_test_enable == true) &&
            (f_test_get_last_event.offset == (event_count +1)))
        {
            chk_last_evt_prop = true;
        }

        //TEST_ASSERT_EQUAL(event_results->num_of_result_params, 15U);

        for ( param_count = 0U; param_count< event_results->num_of_result_params; ++param_count )
        {
            MHSI_CUNIT_LOG_INFO(("Param Count: %u",param_count));
            output_param_bag = &(event_results->result_param_bag[param_count]);

            if(output_param_bag->validity == MHSI_API_PARAMETER_VALIDITY_VALID)
            {
                /* ===== Basic Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_BASIC_INFO )
                {
                    MHSI_API_OUT_PARAM_EVENT_BASIC_INFO *op_basic_info;

                    op_basic_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_CUNIT_LOG_INFO(("EvtID:%u StartTime: %u Dur:%u Flag:%X Genre:%X SubGenre:%X NID:%u TS:%u ServID:%u",
                                op_basic_info->event_id,
                                op_basic_info->start_date_time,
                                op_basic_info->duration,
                                op_basic_info->flags,
                                op_basic_info->genre,
                                op_basic_info->sub_genre,
                                op_basic_info->sref.network_id,
                                op_basic_info->sref.ts_id,
                                op_basic_info->sref.service_id));

                    if (true == chk_last_evt_prop)
                    {
                        MHSI_CUNIT_LOG_INFO(("Checking last event properties"));
                        TEST_ASSERT_EQUAL(op_basic_info->event_id, f_test_get_last_event.evt_basic_info.event_id);
                        TEST_ASSERT_EQUAL(op_basic_info->start_date_time, f_test_get_last_event.evt_basic_info.start_date_time);
                        TEST_ASSERT_EQUAL(op_basic_info->duration, f_test_get_last_event.evt_basic_info.duration);
                        chk_last_evt_prop = false;
                    }
                }

  	   /* ===== Event Title Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_TITLE )
                {
                    SYSTEMSTRING_Handle string = output_param_bag->element.string_data.string_element.system_string;
                    uint8_t title[MHSI_MAX_EVT_DESCR_LEN] = {0};
                    uint32_t byteLength = 0U;
                    uint32_t actualLength = 0U;

                    if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetByteLength(string, SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength))
                    {
                        if(0U != byteLength)
                        {
                            if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetBytes(string, SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, title))
                            {
                                MHSI_QC_LOG_INFO1(("Event Title => %s",title));
                            }
                            else
                            {
                                MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                            }
                        }
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
                    }
                }

                /* ===== Synopsis Information ==== */
                if (( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_SYNOPSIS ) ||
                    ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_MARKETING_MSG ))
                {
                    SYSTEMSTRING_Handle string = output_param_bag->element.string_data.string_element.system_string;
                    uint8_t synopsis[MHSI_MAX_EVT_DESCR_LEN] = {0};
                    uint32_t byteLength = 0U;
                    uint32_t actualLength = 0U;

                    if(SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetByteLength(string, SYSTEMSTRING_ENCODING_UNCHANGED, &byteLength))
                    {
                        if(0U != byteLength)
                        {
                            if((SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetBytes(string, SYSTEMSTRING_ENCODING_UNCHANGED, byteLength, &actualLength, synopsis))
                                && NULL != synopsis)
                            {
                                if( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_SYNOPSIS )
                                {
                                    MHSI_QC_LOG_INFO1(("Synopsis => %s",synopsis));
                                }
                                else
                                {
                                    MHSI_QC_LOG_INFO1(("Marketing Message => %s",synopsis));
                                }
                            }
                            else
                            {
                                MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetBytes failed"));
                            }
                        }
                    }
                    else
                    {
                        MHSI_QC_LOG_ERROR(("SYSTEMSTRING_GetByteLength failed"));
                    }
                }

                 /* ===== Parental Rating Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_PARENTAL_RATING )
                {
                    MHSI_API_OUT_PARAM_PARENTAL_RATING *op_parental_rating;
                    MHSI_API_PARENTAL_RATING  *par_rating;

                    op_parental_rating = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_CUNIT_LOG_INFO(("Parental Count %u \n",op_parental_rating->num_of_parental_ratings));
                    for ( count=0U; count< op_parental_rating->num_of_parental_ratings; ++count)
                    {
                        par_rating = &(op_parental_rating->par_rating[count]);
                        MHSI_CUNIT_LOG_INFO(("Parental Value=>%X",par_rating->parental_rating));
                        MHSI_CUNIT_LOG_INFO(("Country:%c%c%c ",
                                           par_rating->country_code[0],
                                           par_rating->country_code[1],
                                           par_rating->country_code[2]));
                        MHSI_CUNIT_LOG_INFO(("Adult Flag=>%u",par_rating->is_adult));
                    }
                }

                /* ===== Record Replay Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_RECORD_REPLAY )
                {
                    MHSI_API_OUT_PARAM_RECORD_REPLAY *op_record_info;

                    op_record_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_CUNIT_LOG_INFO(("Record=>%X Replay:%X",op_record_info->record,op_record_info->replay));
                }

                /* ===== Purchase Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_PURCHASE_INFO )
                {
                    MHSI_API_OUT_PARAM_PURCHASE_INFO *op_purchase_info;
                    MHSI_API_PRICE_INFO  *purchase_info;

                    op_purchase_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                     MHSI_CUNIT_LOG_INFO(("Price Count %u \n",op_purchase_info->num_of_price_info));
                    for ( count=0U; count< op_purchase_info->num_of_price_info; ++count)
                    {
                        purchase_info = &(op_purchase_info->price_information[count]);
                        MHSI_CUNIT_LOG_INFO(("Curr Id = %d",purchase_info->currency_id));

                        MHSI_CUNIT_LOG_INFO(("Curr Code = %c%c%c",purchase_info->currency_code[0],
                                                                purchase_info->currency_code[1],
                                                                purchase_info->currency_code[2]));

                        MHSI_CUNIT_LOG_INFO(("Price = %d",purchase_info->price_mantissa));
                        MHSI_CUNIT_LOG_INFO(("Exp Delta = %d",purchase_info->price_exponent_delta));
                    }
                }

                /* ===== Group Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_GROUP_INFO )
                {
                    MHSI_API_OUT_PARAM_GROUP_INFO *op_group_info;
                    MHSI_API_GROUP_INFO_EX*group_info;

                    op_group_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_CUNIT_LOG_INFO(("PID=>%u Exp:%u",op_group_info->upid,
                                                          op_group_info->upid_expiration_time));

                    for ( count=0U; count< op_group_info->n_groups; ++count)
                    {
                        group_info = &(op_group_info->group_info[count]);
                        MHSI_CUNIT_LOG_INFO(("Time=>%u ID:%u Type:%u",group_info->group_expiration_time,
                                                              group_info->group_id,
                                                              group_info->group_type));
                    }
                }

                /* ===== Audio Type Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_AUDIO_TYPE )
                {
                    MHSI_API_OUT_PARAM_AUDIO_TYPE *op_audio_info;
                    MHSI_API_AUDIO_INFO *audio_info;

                    op_audio_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_CUNIT_LOG_INFO(("Audio Count %u \n",op_audio_info->num_of_audio_types));
                    for ( count=0U; count< op_audio_info->num_of_audio_types; ++count)
                    {
                        audio_info = &(op_audio_info->audio_type[count]);
                        MHSI_CUNIT_LOG_INFO(("Audio Value=>%u",audio_info->audio_value));
                        MHSI_CUNIT_LOG_INFO(("Language:%c%c%c ",
                                           audio_info->language[0],
                                           audio_info->language[1],
                                           audio_info->language[2]));

                    }
                }

                /* ===== Subtitle Type Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_SUBTITLE_TYPE )
                {
                    MHSI_API_OUT_PARAM_SUBTITLE_TYPE *op_subtitle_info;
                    MHSI_API_SUBTITLE_INFO *subtitle_info;

                    op_subtitle_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_CUNIT_LOG_INFO(("SubTitle Count %u \n",op_subtitle_info->num_of_subtitle_types));
                    for ( count=0U; count< op_subtitle_info->num_of_subtitle_types; ++count)
                    {
                        subtitle_info = &(op_subtitle_info->subtitle_type[count]);
                        MHSI_CUNIT_LOG_INFO(("Subtitle Value=>%u",subtitle_info->subtitle_value));
                        MHSI_CUNIT_LOG_INFO(("Language:%c%c%c ",
                                           subtitle_info->language[0],
                                           subtitle_info->language[1],
                                           subtitle_info->language[2]));
                    }
                }

                /* ===== Content Flags Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_CONTENT_FLAGS )
                {
                    MHSI_API_OUT_PARAM_CONTENT_FLAGS *op_content_flag;

                    op_content_flag = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_CUNIT_LOG_INFO(("ContentFlag=>%X",op_content_flag->content_flags));
                }

                /* ===== Copy Control Type Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_COPY_CONTROL_TYPE )
                {
                    MHSI_API_OUT_PARAM_COPY_CONTROL_TYPE *op_copy_info;

                    op_copy_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    MHSI_CUNIT_LOG_INFO(("CopyContent=>%X",op_copy_info->copy_control_type));
                }


                /* ===== EVENT REF Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_REF )
                {
                    MHSI_API_OUT_PARAM_EVENT_REF *op_event_ref;

                    op_event_ref = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    if ( length )
                    {
                        strncpy(tmp_dump,(char *)op_event_ref->event_ref,op_event_ref->event_ref_length);
                        tmp_dump[op_event_ref->event_ref_length] = 0;
                        MHSI_CUNIT_LOG_INFO(("EVENT REF=> %s Len=>%u",tmp_dump,op_event_ref->event_ref_length));
                    }
                }


                /* ===== CONTENT REF Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_CONTENT_REF )
                {
                    MHSI_API_OUT_PARAM_CONTENT_REF *op_content_ref;

                    op_content_ref = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    if ( length )
                    {
                        strncpy(tmp_dump,(char *)op_content_ref->content_ref,op_content_ref->content_ref_length);
                        tmp_dump[op_content_ref->content_ref_length] = 0;
                        MHSI_CUNIT_LOG_INFO(("CONTENT REF=>%s Len=>%u",tmp_dump,op_content_ref->content_ref_length));
                    }

                }


                /* ===== CA or NASP Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_CA_INFO )
                {
                    MHSI_API_OUT_PARAM_CA_INFO *op_ca_info;

                    op_ca_info = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;

                    if ( length )
                        MHSI_CUNIT_LOG_INFO(("CA=>%s Len=>%u",op_ca_info->ca_info,op_ca_info->ca_info_length));
                }


                /* ===== IPPV Product ID Information ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_IPPV_PRODUCT_ID )
                {
                    MHSI_API_OUT_PARAM_IPPV_PRODUCT_ID *op_ippv_pid;

                    op_ippv_pid = output_param_bag->element.aggr_data.pdata;
                    length = output_param_bag->element.aggr_data.data_len;
                    if ( length  )
                        MHSI_CUNIT_LOG_INFO(("IPPV=>%s Len=>%u",op_ippv_pid->ippv_product_id,op_ippv_pid->ippv_pid_length));
                }

                /* ===== Event Image URI ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_IMAGE_URI)
                {
                    MHSI_CUNIT_LOG_INFO(("MHSI_API_RESULT_PARAM_TYPE_EVENT_IMAGE_URI"));
                    if(MHSI_API_PARAMETER_VALIDITY_VALID == output_param_bag->validity)
                    {
                        MHSI_API_STRING_DATA *logo;

                        logo = &(output_param_bag->element.string_data);

                        if (MHSI_API_STRING_TYPE_PLAINSTRING == logo->string_type )
                        {
                            if(logo->string_element.plain_string.string_length)
                            {
                                MHSI_CUNIT_LOG_INFO(("Logo URI => %s ",logo->string_element.plain_string.string));
                            }
                            else
                            {
                                MHSI_CUNIT_LOG_INFO(("Empty URI string "));
                            }
                        }
                        else
                        {
                             MHSI_CUNIT_LOG_INFO(("Unsupported string type"));

                        }
                    }
                    else
                    {
                        MHSI_CUNIT_LOG_INFO(("Parameter type SERVICE_LOGO_URI is Invalid for this service"));
                    }
                }

                /* ===== Event Image URI dimensions ==== */
                if ( output_param_bag->result_params == MHSI_API_RESULT_PARAM_TYPE_EVENT_IMAGE_DIMENSION)
                {
                    MHSI_CUNIT_LOG_INFO(("MHSI_API_RESULT_PARAM_TYPE_EVENT_IMAGE_DIMENSION"));

                    if(MHSI_API_PARAMETER_VALIDITY_VALID == output_param_bag->validity)
                    {
                        MHSI_API_OUT_PARAM_EVENT_IMG_DIMENSION *img_dim;

                        img_dim = (MHSI_API_OUT_PARAM_EVENT_IMG_DIMENSION *)output_param_bag->element.aggr_data.pdata;
                         MHSI_CUNIT_LOG_INFO(("Media uri Image dimensions - height:%u, width:%u", img_dim->height, img_dim->width));
                    }
                }
            }
        }
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
    return;
}



