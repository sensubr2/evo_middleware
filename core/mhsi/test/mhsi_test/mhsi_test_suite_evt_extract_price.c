/*******************************************************************************
 *	File name : mhsi_test_suite_show_evt_list.c
 *	Purpose	  : This file contains test cases related to event information
 *              extraction using show_id.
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

#include "mhsi_test_bb.h"


#define TEST_MHSI_PRICE_INFO_SVC_ID                    (26U)
#define TEST_MHSI_PRICE_INFO_TS_ID                     (26U)
#define TEST_MHSI_PRICE_INFO_NET_ID                    (0U)


static void Test_PriceInfo_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties;

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);

    service_properties.lcn = 0U;
    service_properties.service_flag = 0U;
    service_properties.service_genre = 0U;

    service_properties.service_reference.network_id = TEST_MHSI_PRICE_INFO_NET_ID;
    service_properties.service_reference.ts_id = TEST_MHSI_PRICE_INFO_TS_ID;
    service_properties.service_reference.service_id = TEST_MHSI_PRICE_INFO_SVC_ID;

    MHSI_API_AddToServiceLineUp(1U,&service_properties);

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}

/*------------------------------------------------------------------------------
 * test_mhsi_PRICE_INFO_VerifyPartialEventList
 * Always query for full depth.
 * And verify that the GetCount() returns OK and partial results even if full schedule isn't available.
 * Also verify that the count keeps increasing each time.
 *------------------------------------------------------------------------------
 */
static void Test_PriceInfo_GetEvents(void)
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

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_PriceInfo_GetEvents"));

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    start_time_info.start_time = 0U;
    start_time_info.inclusive_start_time = true;
    in_param_bag[0].element.aggr_data.pdata = &start_time_info;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO;
    end_time_info.end_time = 0xFFFFFFFFU;
    end_time_info.inclusive_end_time = true;
    in_param_bag[1].element.aggr_data.pdata = &end_time_info;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_END_TIME);

    service_reference.service_id = TEST_MHSI_PRICE_INFO_SVC_ID;
    service_reference.network_id = TEST_MHSI_PRICE_INFO_NET_ID;
    service_reference.ts_id = TEST_MHSI_PRICE_INFO_TS_ID;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag[2].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[2].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[2].element.aggr_data.pdata = &service_ref;
    in_param_bag[2].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 3u;
    input_event.num_of_results = 10U;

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

    input_event.memory_chunk = (uint8_t *)malloc(10 * memory_chunk_value);
    input_event.memory_size = 10 * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected min count = %d\n",__FILE__,
                                                                                 __LINE__,
                                                                                 status,
                                                                                 num_results,
                                                                                 0);
    TEST_ASSERT_EQUAL(MHSI_API_STATUS_OK, status);

    if (num_results > 0)
    {
        num_results = 1; /* for assert below */
    }

    TEST_ASSERT_EQUAL(1,num_results);

    input_event.num_of_results = 10;
    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if(status == MHSI_API_STATUS_OK)
    {
        TEST_ASSERT_NOT_EQUAL(NULL,output_event.event_results);
    }

    free(input_event.memory_chunk);
    return;
}


static void Test_PriceInfo_Start(void)
{
    MHSI_API_STATUS status = MHSI_CUNIT_STATUS_OK;
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_PriceInfo_Start"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_ConfigureMocks("/NDS/test/upc_db/service_group/",
                                                           "nor"))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_ConfigureMocks() FAILED"));
    }
    else if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StartAcquisition(MHSI_TEST_BB_ACQU_TYPE_FULL,
                                                                  NULL))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StartAcquisition() FAILED"));
    }
    else
    {
        TEST_ASSERT_EQUAL(status, MHSI_CUNIT_STATUS_OK);
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_PriceInfo_Stop( void )
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_PriceInfo_Stop"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StopAcquisition())
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StopAcquisition() FAILED"));
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

int Test_PriceInfo_SuiteInit(void)
{
    int ret;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_PriceInfo_SuiteInit"));

    ret = TEST_MHSI_BB_Init();

    MHSI_CUNIT_LOG_FN_EXIT(ret);
    return ret;
}

int Test_PriceInfo_SuiteTerm(void)
{
    int ret;
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_PriceInfo_SuiteTerm"));

    ret = TEST_MHSI_BB_Term();

    MHSI_CUNIT_LOG_FN_EXIT(ret);
    return ret;
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_Test_PriceInfo,
 * Tests for retreiving price info for events
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_Test_PriceInfo(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[15];

    static CU_TestInfo test_client[] =
    {
        { "[Test_PriceInfo] Start MHSI ",    Test_PriceInfo_Start},
        { "[Test_PriceInfo] Add Svc lineup", Test_PriceInfo_AddServiceLineup},
        { "[Test_PriceInfo] Get Price Info", Test_PriceInfo_GetEvents},
        { "[Test_PriceInfo] Stop MHSI",      Test_PriceInfo_Stop},
        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_Test_PriceInfo", Test_PriceInfo_SuiteInit, Test_PriceInfo_SuiteTerm, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_Test_PriceInfo"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitequery);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}

