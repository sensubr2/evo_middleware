/*******************************************************************************
 *	File name : mhsi_test_suite_show_evt_list.c
 *	Purpose	  : This file contains test cases related to event information
 *              extraction using show_id.
 *
 ******************************************************************************/
#include "mhsi_test_bb.h"



#define TEST_MHSI_SHOW_EVT_LIST_EVENT_REF ("crid://nds.com/auto_test#imi:-981910608270461382")
#define TEST_MHSI_SHOW_EVT_LIST_SERIES_MASTER_EVENT_REF ("crid://nds.com/auto_test#imi:378365109445542739")
#define TEST_MHSI_SPLIT_EVT_EVENT_REF     ("65.65")

#define TEST_MHSI_SHOW_EVT_LIST_SHOW_ID_NO_SERIES                   (1U)
#define TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_NO_SERIES        (0U)

#define TEST_MHSI_SHOW_EVT_LIST_SHOW_ID_INVALID                     (1111U)

#define TEST_MHSI_SHOW_EVT_LIST_SHOW_ID_WITH_SERIES                 (2U)
#define TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_WITH_SERIES      (10U)
#define TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_EXCESS           (10U)


#define TEST_MHSI_SHOW_EVT_LIST_START_TIME                          (1346214399U)
#define TEST_MHSI_SHOW_EVT_LIST_END_TIME                           (1346527999U)

#define TEST_MHSI_EVT_LIST_EVENT_REF "crid://nds.com/auto_test#imi:-7384385925868466411"
 /*"crid://nds.com/auto_test#imi:-7397158653020361551" , "crid://nds.com/auto_test#imi:5668122759111372511"*/

void Test_TestCase_GetEventInformation(void);
void Test_TestCase_StrHdlOverrun_GetEventInformation(void);
static void Test_StringHdlOverrun_Init(void);
static void Test_Test_StringHdlOverrun_Init_AddServiceLineup(void);
static void Test_ShowEventList_EdgeCases(void);

MHSI_API_SERVICE_REF f_test_mhsi_show_evt_list_service_reference[] =
{
    {
        30U,
        30U,
        0U
    },
    {
        17U,
        17U,
        1U
    },
    {
        2U,
        2U,
        0U
    },
    {
        39U,
        39U,
        1U
    },
    {
        18U,
        18U,
        0U
    },
    {
        48U,
        48U,
        0U
    }
};

MHSI_API_SERVICE_REF f_test_mhsi_evt_uri_retrieve_service_reference[] =
{
    {
        3U,
        3U,
        70U
    },
    {
        29U,
        29U,
        70U
    },
    {
        21U,
        21U,
        70U
    },
    {
        50U,
        50U,
        71U
    },
    {
        37U,
        37U,
        70U
    },
    {
        61U,
        42U,
        70U
    }
};

MHSI_API_SERVICE_REF f_test_mhsi_str_hdl_overrun_service_reference[] =
{
    {
        41251U,
        123U,
        234U
    },
    {
        41252U,
        123U,
        234U
    },
    {
        41253U,
        123U,
        234U
    },
    {
        41254U,
        123U,
        234U
    },
    {
        41255U,
        123U,
        234U
    }
};

MHSI_API_SERVICE_REF f_test_mhsi_show_evt_list_series_master_service_ref =
{
    1U,
    1U,
    1U
};

MHSI_API_SERVICE_REF f_test_mhsi_split_evt_list_service_ref =
{
    302U,
    3U,
    70U
};

/* ========================================================================== *
 *                           *** LOCAL FUNCTIONS ***                          */




static void Test_ShowEventList_Init(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ShowEventList_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_ConfigureMocks("/NDS/test/upc_db/show/",
                                                           "eng"))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_ConfigureMocks() FAILED"));
    }
    else if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StartAcquisition(MHSI_TEST_BB_ACQU_TYPE_FULL,
                                                                  NULL))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StartAcquisition() FAILED"));
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

#ifdef MHSI_TEST_SERIES_MASTER_TESTS
/* Unused */
static void Test_ShowEventList_SeriesMaster_Init(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ShowEventList_SeriesMaster_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_ConfigureMocks("/NDS/test/upc_db/seriesmasteron/",
                                                           "eng"))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_ConfigureMocks() FAILED"));
    }
    else if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StartAcquisition(MHSI_TEST_BB_ACQU_TYPE_FULL,
                                                                  NULL))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StartAcquisition() FAILED"));
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

#ifdef MHSI_TEST_SPLIT_EVENT_TEST
static void Test_SplitEvent_Init(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_SplitEvent_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_Test_BB_RestoreSvcBinxmlSupport();

    MHSI_Test_BB_RemoveSvcBinxmlSupport(0U,0U);


    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_ConfigureMocks("/NDS/test/upc_db/splitevents/",
                                                           "eng"))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_ConfigureMocks() FAILED"));
    }
    else if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StartAcquisition(MHSI_TEST_BB_ACQU_TYPE_FULL,
                                                                  NULL))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StartAcquisition() FAILED"));
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

static void Test_EventList_Term( void )
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_EventList_Term"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StopAcquisition())
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StopAcquisition() FAILED"));
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_ShowEventList_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties[10U];
    uint32_t ii;
    MHSI_API_SERVICE_PROPERTIES_PARAM_BAG params;

    params.type = MHSI_API_SERVICE_PARAM_TYPE_FLAGS;
    params.service_param.service_flags.mask = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                               MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);
    for(ii = 0U; ii < 6U; ii++)
    {
        service_properties[ii].lcn = 0U;
        params.service_param.service_flags.value = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                                   MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;
        service_properties[ii].service_genre = 0U;

        service_properties[ii].props.num_params = 1U;
        service_properties[ii].props.params = &params;

        service_properties[ii].service_reference.service_id = f_test_mhsi_show_evt_list_service_reference[ii].service_id;
        service_properties[ii].service_reference.ts_id      = f_test_mhsi_show_evt_list_service_reference[ii].ts_id;
        service_properties[ii].service_reference.network_id = f_test_mhsi_show_evt_list_service_reference[ii].network_id;

        MHSI_API_AddToServiceLineUp(1U,&service_properties[ii]);
    }
    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}

#ifdef MHSI_TEST_SERIES_MASTER_TESTS
static void Test_ShowEventList_SeriesMaster_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties;

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);

    service_properties.lcn = 0U;
    service_properties.service_flag = 0U;
    service_properties.service_genre = 0U;

    service_properties.service_reference.service_id = f_test_mhsi_show_evt_list_series_master_service_ref.service_id;
    service_properties.service_reference.ts_id      = f_test_mhsi_show_evt_list_series_master_service_ref.ts_id;
    service_properties.service_reference.network_id = f_test_mhsi_show_evt_list_series_master_service_ref.network_id;

    MHSI_API_AddToServiceLineUp(1U,&service_properties);
    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}
#endif

#ifdef MHSI_TEST_SPLIT_EVENT_TEST
static void Test_SplitEvent_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties;

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);

    service_properties.lcn = 0U;
    service_properties.service_flag = 0U;
    service_properties.service_genre = 0U;

    service_properties.service_reference.service_id = f_test_mhsi_split_evt_list_service_ref.service_id;
    service_properties.service_reference.ts_id      = f_test_mhsi_split_evt_list_service_ref.ts_id;
    service_properties.service_reference.network_id = f_test_mhsi_split_evt_list_service_ref.network_id;

    MHSI_API_AddToServiceLineUp(1U,&service_properties);
    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}
#endif

static void Test_EvtImgMediaURIretrieval_AddServiceLineup(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_EvtImgMediaURIretrieval_AddServiceLineup"));
    MHSI_API_SERVICE_PROPERTIES service_properties[10U];
    uint32_t ii;
    MHSI_API_SERVICE_PROPERTIES_PARAM_BAG params;

    params.type = MHSI_API_SERVICE_PARAM_TYPE_FLAGS;
    params.service_param.service_flags.mask = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                               MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);
    for(ii = 0U; ii < 6U; ii++)
    {
        service_properties[ii].lcn = 0U;
        params.service_param.service_flags.value = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                                   MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;
        service_properties[ii].service_genre = 0U;

        service_properties[ii].props.num_params = 1U;
        service_properties[ii].props.params = &params;

        service_properties[ii].service_reference.service_id = f_test_mhsi_evt_uri_retrieve_service_reference[ii].service_id;
        service_properties[ii].service_reference.ts_id      = f_test_mhsi_evt_uri_retrieve_service_reference[ii].ts_id;
        service_properties[ii].service_reference.network_id = f_test_mhsi_evt_uri_retrieve_service_reference[ii].network_id;

        MHSI_API_AddToServiceLineUp(1U,&service_properties[ii]);
    }
    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}


static void Test_Test_StringHdlOverrun_Init_AddServiceLineup(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_Test_StringHdlOverrun_Init_AddServiceLineup"));
    MHSI_API_SERVICE_PROPERTIES service_properties[10U];
    uint32_t ii;
    MHSI_API_SERVICE_PROPERTIES_PARAM_BAG params;

    params.type = MHSI_API_SERVICE_PARAM_TYPE_FLAGS;
    params.service_param.service_flags.mask = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                               MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);
    for(ii = 0U; ii < 5U; ii++)
    {
        service_properties[ii].lcn = 0U;
        params.service_param.service_flags.value = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                                   MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;
        service_properties[ii].service_genre = 0U;

        service_properties[ii].props.num_params = 1U;
        service_properties[ii].props.params = &params;

        service_properties[ii].service_reference.service_id = f_test_mhsi_str_hdl_overrun_service_reference[ii].service_id;
        service_properties[ii].service_reference.ts_id      = f_test_mhsi_str_hdl_overrun_service_reference[ii].ts_id;
        service_properties[ii].service_reference.network_id = f_test_mhsi_str_hdl_overrun_service_reference[ii].network_id;

        MHSI_API_AddToServiceLineUp(1U,&service_properties[ii]);
    }
    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}

static void Test_EvtImgMediaURIretrieval_Init(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_EvtImgMediaURIretrieval_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_ConfigureMocks("/NDS/test/upc_db/event_uri/",
                                                           "nor"))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_ConfigureMocks() FAILED"));
    }
    else if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StartAcquisition(MHSI_TEST_BB_ACQU_TYPE_FULL,
                                                                  NULL))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StartAcquisition() FAILED"));
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_StringHdlOverrun_Init(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_StringHdlOverrun_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_ConfigureMocks("/NDS/test/upc_db/bucket_overflow/",
                                                           "eng"))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_ConfigureMocks() FAILED"));
    }
    else if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StartAcquisition(MHSI_TEST_BB_ACQU_TYPE_FULL,
                                                                  NULL))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StartAcquisition() FAILED"));
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

#ifdef MHSI_TEST_MARKETING_MSG_TESTS
static void Test_MarketingMsg_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties[10U];
    MHSI_API_SERVICE_PROPERTIES_PARAM_BAG params;

    params.type = MHSI_API_SERVICE_PARAM_TYPE_FLAGS;
    params.service_param.service_flags.mask = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                               MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);

    service_properties[0].lcn = 0U;
    params.service_param.service_flags.value = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                               MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;
    service_properties[0].service_genre = 0U;

    service_properties[0].props.num_params = 1U;
    service_properties[0].props.params = &params;

    service_properties[0].service_reference.service_id = 111U;
    service_properties[0].service_reference.ts_id      = 1U;
    service_properties[0].service_reference.network_id = 42499U;

    MHSI_API_AddToServiceLineUp(1U,&service_properties[0]);

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}

static void Test_MarketingMsg_Init(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MarketingMsg_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_ConfigureMocks("/NDS/test/upc_db/markt_msg/",
                                                           "nor"))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_ConfigureMocks() FAILED"));
    }
    else if(MHSI_CUNIT_STATUS_OK != TEST_MHSI_BB_StartAcquisition(MHSI_TEST_BB_ACQU_TYPE_FULL,
                                                                  NULL))
    {
        MHSI_CUNIT_LOG_ERR(("TEST_MHSI_BB_StartAcquisition() FAILED"));
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_MarketingMsg_GetEventInformation(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_SERVICE_REF service_reference = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[1];
    MHSI_API_EVENT_RESULT event_results[10];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MarketingMsg_GetEventInformation"));


    service_reference.service_id = 111u;
    service_reference.network_id = 42499u;
    service_reference.ts_id = 1u;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.aggr_data.pdata = &service_ref;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);


    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 1u;
    input_event.num_of_results = 10;

    input_event.request_fields  = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO|
                                  MHSI_API_EVENT_REQUEST_FIELDS_MARKETING_MESSAGE;

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(10U * memory_chunk_value);
    input_event.memory_size = 10 * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             30);
    //TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);
}
#endif

/******************************************************************************/
static void Test_ShowEventList_GetEvent( void )
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[10];
    MHSI_API_EVENT_RESULT event_results[10];
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
    in_param_bag[0].element.string_data.string_element.plain_string.string = (uint8_t*)TEST_MHSI_SHOW_EVT_LIST_EVENT_REF;
    in_param_bag[0].element.string_data.string_element.plain_string.string_length = strlen((char*)in_param_bag[0].element.string_data.string_element.plain_string.string);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 1u;
    input_event.num_of_results = 1;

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
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_SERIES_INFO;

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(10 * memory_chunk_value);
    input_event.memory_size = 10 * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             1);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);
}



#ifdef MHSI_TEST_SERIES_MASTER_TESTS
/******************************************************************************/
static void Test_ShowEventList_SeriesMaster_GetEvent( void )
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[10];
    MHSI_API_EVENT_RESULT event_results[10];
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
    in_param_bag[0].element.string_data.string_element.plain_string.string = (uint8_t*)TEST_MHSI_SHOW_EVT_LIST_SERIES_MASTER_EVENT_REF;
    in_param_bag[0].element.string_data.string_element.plain_string.string_length = strlen((char*)in_param_bag[0].element.string_data.string_element.plain_string.string);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 1u;
    input_event.num_of_results = 1;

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
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_SERIES_INFO;

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(10 * memory_chunk_value);
    input_event.memory_size = 10 * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             1);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);
}
#endif

/******************************************************************************/
static MHSI_API_STATUS Test_ShowEventList_GetEventListByShowId(uint32_t show_id,
                                                               bool  mem_fail,
                                                               uint32_t offset,
                                                               uint32_t num_expected,
                                                               uint32_t *num_retreived)
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[10];
    MHSI_API_EVENT_RESULT event_results[100];
    MHSI_API_IN_PARAM_START_TIME start_time_info = {0};
    MHSI_API_IN_PARAM_END_TIME end_time_info = {0};
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ShowEventList_GetEventListByShowId"));

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_I_SHOW_ID;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.int_value = show_id;

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO;
    //end_time_info.end_time = TEST_MHSI_SHOW_EVT_LIST_END_TIME;
    end_time_info.end_time = 1346587199u;
    end_time_info.inclusive_end_time = true;
    in_param_bag[1].element.aggr_data.pdata = &end_time_info;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_END_TIME);

    in_param_bag[2].param_type = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[2].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    //start_time_info.start_time = TEST_MHSI_SHOW_EVT_LIST_START_TIME;
    start_time_info.start_time = 0U;
    start_time_info.inclusive_start_time = false;
    in_param_bag[2].element.aggr_data.pdata = &start_time_info;
    in_param_bag[2].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);


    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 3u;
    input_event.num_of_results = num_expected;
    input_event.start_offset = offset;

    if(0U == input_event.num_of_results)
    {
        input_event.num_of_results = 1U;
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
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_SERIES_INFO;

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);


    input_event.memory_chunk = (uint8_t *)malloc(input_event.num_of_results * memory_chunk_value);
    input_event.memory_size = input_event.num_of_results * memory_chunk_value;

    if(true == mem_fail)
    {
        input_event.memory_size = input_event.memory_size/4U;
    }

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             num_expected);

    if((0U != num_expected) &&
    ((offset + num_expected)< TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_WITH_SERIES))
    {
        TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    }

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
    {
        *num_retreived = output_event.num_of_results;
        TEST_example_CheckInfo(&output_event);
    }

    printf("%s, %d : status = 0x%X, result_count = %d expected_count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             *num_retreived,
                                                                             num_expected);

    free(input_event.memory_chunk);
    return status;
}

#ifdef MHSI_TEST_SPLIT_EVENT_TEST
/******************************************************************************/
static void Test_SplitEvent_GetEvent( void )
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[10];
    MHSI_API_EVENT_RESULT event_results[10];
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_SplitEvent_GetEvent"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
    in_param_bag[0].element.string_data.string_element.plain_string.string = (uint8_t*)TEST_MHSI_SPLIT_EVT_EVENT_REF;
    in_param_bag[0].element.string_data.string_element.plain_string.string_length = strlen((char*)in_param_bag[0].element.string_data.string_element.plain_string.string);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 1u;
    input_event.num_of_results = 1;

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
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_SERIES_INFO;

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(10 * memory_chunk_value);
    input_event.memory_size = 10 * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             1);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

#define TEST_EXAMPLE_MAX_RESULTS_REQD   (10)

#ifdef MHSI_TEST_SPLIT_EVENT_TEST
/******************************************************************************/
static void Test_SplitEvent_GetEventsFromGID( void )
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[10];
    MHSI_API_EVENT_RESULT event_results[10];
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_SplitEvent_GetEventsFromGID"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_I_GROUP_ID;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.int_value = 25u;

    input_event.in_param_bag = in_param_bag;
    input_event.start_offset = 0U;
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
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_SERIES_INFO;

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(10 * memory_chunk_value);
    input_event.memory_size = 10 * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d\n ",__FILE__,
                                                        __LINE__,
                                                        status,
                                                        num_results);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

static void Test_ShowEventList_GetNumExpected(void)
{
    MHSI_API_STATUS status;
    uint32_t num_retreived = 0U;
    uint32_t show_id = TEST_MHSI_SHOW_EVT_LIST_SHOW_ID_WITH_SERIES;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ShowEventList_GetNumExpected"));

    status = Test_ShowEventList_GetEventListByShowId(show_id,
                                                     false,
                                                     0U,
                                                     TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_WITH_SERIES,
                                                     &num_retreived);

    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    TEST_ASSERT_EQUAL(TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_WITH_SERIES, num_retreived);
}

#if 0 /* not being used */
static void Test_ShowEventList_GetNone(void)
{
    MHSI_API_STATUS status;
    uint32_t num_retreived = 0U;
    uint32_t invalid_show_id = TEST_MHSI_SHOW_EVT_LIST_SHOW_ID_NO_SERIES;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ShowEventList_GetNone"));

    status = Test_ShowEventList_GetEventListByShowId(invalid_show_id,
                                                     false,
                                                     0U,
                                                     0U,
                                                     &num_retreived);

    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INFO_NOT_FOUND);
    TEST_ASSERT_EQUAL(0U, num_retreived);
}
#endif

static void Test_ShowEventList_InvalidShowId(void)
{
    MHSI_API_STATUS status;
    uint32_t num_retreived = 0U;
    uint32_t invalid_show_id = TEST_MHSI_SHOW_EVT_LIST_SHOW_ID_INVALID;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ShowEventList_InvalidShowId"));

    status = Test_ShowEventList_GetEventListByShowId(invalid_show_id,
                                                     false,
                                                     0U,
                                                     0U,
                                                     &num_retreived);

    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INFO_NOT_FOUND);
    TEST_ASSERT_EQUAL(0U, num_retreived);
}

static void Test_ShowEventList_GetLessThanExpected(void)
{
    MHSI_API_STATUS status;
    uint32_t num_retreived = 0U;
    uint32_t show_id = TEST_MHSI_SHOW_EVT_LIST_SHOW_ID_WITH_SERIES;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ShowEventList_GetLessThanExpected"));

    status = Test_ShowEventList_GetEventListByShowId(show_id,
                                                     false,
                                                     0U,
                                                     TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_WITH_SERIES + 1U,
                                                     &num_retreived);

    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
    TEST_ASSERT_EQUAL(true,
    ((TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_WITH_SERIES + TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_EXCESS) > num_retreived));
}

static void Test_ShowEventList_MemFail(void)
{
    MHSI_API_STATUS status;
    uint32_t num_retreived = 0U;
    uint32_t show_id = TEST_MHSI_SHOW_EVT_LIST_SHOW_ID_WITH_SERIES;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ShowEventList_MemFail"));

    status = Test_ShowEventList_GetEventListByShowId(show_id,
                                                     true,
                                                     0U,
                                                     TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_WITH_SERIES,
                                                     &num_retreived);

    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_NOT_ENOUGH_MEMORY);
}


static void Test_ShowEventList_GetAllWithOffset(void)
{
    MHSI_API_STATUS status;
    uint32_t num_retreived = 0U;
    uint32_t show_id = TEST_MHSI_SHOW_EVT_LIST_SHOW_ID_WITH_SERIES;
    uint32_t ii;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ShowEventList_GetAllWithOffset"));

    for(ii = 0U; ii < TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_WITH_SERIES; ii++)
    {
        num_retreived = 0U;

        status = Test_ShowEventList_GetEventListByShowId(show_id,
                                                         false,
                                                         ii,
                                                         (TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_WITH_SERIES - ii),
                                                         &num_retreived);

        printf("%s, %d : status = 0x%X, offset = %d num_retreived = %d\n",__FILE__,
                                                                          __LINE__,
                                                                          status,
                                                                          ii,
                                                                          num_retreived);

        if(ii < TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_WITH_SERIES)
        {
            TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
            TEST_ASSERT_EQUAL((TEST_MHSI_SHOW_EVT_LIST_NUM_EVENTS_IN_SHOW_WITH_SERIES - ii), num_retreived);
        }
    }
}

static void Test_ShowEventList_EdgeCases(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[10];
    MHSI_API_EVENT_RESULT event_results[100];
    MHSI_API_IN_PARAM_START_TIME start_time_info = {0};
    MHSI_API_IN_PARAM_END_TIME end_time_info = {0};
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ShowEventList_EdgeCases"));

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_I_SHOW_ID;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.int_value = 2;

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO;
    //end_time_info.end_time = TEST_MHSI_SHOW_EVT_LIST_END_TIME;
    end_time_info.end_time = 0xFFFFFFFFu;
    end_time_info.inclusive_end_time = true;
    in_param_bag[1].element.aggr_data.pdata = &end_time_info;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_END_TIME);

    in_param_bag[2].param_type = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[2].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    //start_time_info.start_time = TEST_MHSI_SHOW_EVT_LIST_START_TIME;
    start_time_info.start_time = 1346587200U;
    start_time_info.inclusive_start_time = false;
    in_param_bag[2].element.aggr_data.pdata = &start_time_info;
    in_param_bag[2].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);


    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 3u;
    input_event.num_of_results = 1;
    input_event.start_offset = 0;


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
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_SERIES_INFO;

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);


    input_event.memory_chunk = (uint8_t *)malloc(input_event.num_of_results * memory_chunk_value);
    input_event.memory_size = input_event.num_of_results * memory_chunk_value;


    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             0);

    TEST_ASSERT_EQUAL(num_results, 0);


    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);
    TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_INFO_NOT_FOUND);

    printf("%s, %d : status = 0x%X, result_count = %d expected_count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             output_event.num_of_results,
                                                                             0);

    free(input_event.memory_chunk);
}

int Test_ShowEventList_SuiteInit(void)
{
    int ret;
	MHSI_CUNIT_LOG_DECLARE_FN(("Test_ShowEventList_SuiteInit"));

    ret = TEST_MHSI_BB_Init();

    MHSI_Test_BB_RemoveSvcBinxmlSupport(0U,
                                        (MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG));

	MHSI_CUNIT_LOG_FN_EXIT(ret);
    return ret;
}

int Test_ShowEventList_SuiteTerm(void)
{
    int ret;
	MHSI_CUNIT_LOG_DECLARE_FN(("Test_ShowEventList_SuiteTerm"));

    ret = TEST_MHSI_BB_Term();

    MHSI_Test_BB_RestoreSvcBinxmlSupport();

	MHSI_CUNIT_LOG_FN_EXIT(ret);
    return ret;
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_ShowEventList,
 * Tests for retreiving event list using show_id
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_ShowEventList(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[10];

    static CU_TestInfo test_client[] =
    {
#if 1
        { "[ShowEventList]Init MHSI ",               Test_ShowEventList_Init},
        { "[ShowEventList]Add Service lineup",       Test_ShowEventList_AddServiceLineup},
        { "[ShowEventList] Get Evt Details",         Test_ShowEventList_GetEvent},
        { "[ShowEventList]Normal case",              Test_ShowEventList_GetNumExpected},
        { "[ShowEventList]Less than expected",       Test_ShowEventList_GetLessThanExpected},
        { "[ShowEventList]Invalid Show Id",          Test_ShowEventList_InvalidShowId},
        { "[ShowEventList]Mem fail",                 Test_ShowEventList_MemFail},
        { "[ShowEventList]Get All with offset",      Test_ShowEventList_GetAllWithOffset},
        { "[ShowEventList]EdgeCases",                Test_ShowEventList_EdgeCases},
        { "[ShowEventList]Term MHSI ",               Test_EventList_Term},
#ifdef MHSI_TEST_SERIES_MASTER_TESTS
        { "[ShowEventList_SeriesMaster] Init MHSI",      Test_ShowEventList_SeriesMaster_Init},
        { "[ShowEventList_SeriesMaster] Service lineup", Test_ShowEventList_SeriesMaster_AddServiceLineup},
        { "[ShowEventList_SeriesMaster] Get Events",     Test_ShowEventList_SeriesMaster_GetEvent},
        { "[ShowEventList_SeriesMaster] Term MHSI ",     Test_EventList_Term},
#endif
#ifdef MHSI_TEST_SPLIT_EVENT_TEST
        { "[SplitEvents] Init MHSI",                Test_SplitEvent_Init},
        { "[SplitEvents] Service lineup",           Test_SplitEvent_AddServiceLineup},
        { "[SplitEvents] Get Evt Details",          Test_SplitEvent_GetEvent},
        { "[SplitEvents] Get Evts from Group ID",   Test_SplitEvent_GetEventsFromGID},
        { "[SplitEvents] Term MHSI ",               Test_EventList_Term},
#endif
#endif
#if 1
        { "[RetrieveEvtURI] Init MHSI",                Test_EvtImgMediaURIretrieval_Init},
        { "[RetrieveEvtURI] Service lineup",           Test_EvtImgMediaURIretrieval_AddServiceLineup},
        { "[RetrieveEvtURI] Get Evt URI Details",      Test_TestCase_GetEventInformation},
        { "[RetrieveEvtURI] Term MHSI ",               Test_EventList_Term},

        { "[StringHdlOverrun] Init MHSI",              Test_StringHdlOverrun_Init},
        { "[StringHdlOverrun] Service lineup",         Test_Test_StringHdlOverrun_Init_AddServiceLineup},
        { "[StringHdlOverrun] Get Evt Title",          Test_TestCase_StrHdlOverrun_GetEventInformation},
        { "[StringHdlOverrun] Term MHSI ",             Test_EventList_Term},
#endif
#ifdef MHSI_TEST_MARKETING_MSG_TESTS
       /* Marketing message can be retrieved with event image uri test (above) */
        { "[RetrieveEvtURI] Init MHSI",                Test_MarketingMsg_Init},
        { "[RetrieveEvtURI] Service lineup",           Test_MarketingMsg_AddServiceLineup},
        { "[RetrieveEvtURI] Get Evt URI Details",      Test_MarketingMsg_GetEventInformation},
        { "[RetrieveEvtURI] Term MHSI ",               Test_EventList_Term},
#endif
        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_ShowEventList", Test_ShowEventList_SuiteInit, Test_ShowEventList_SuiteTerm, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_ShowEventList"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitequery);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}

void Test_TestCase_GetEventInformation(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_SERVICE_REF service_reference = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[1];
    MHSI_API_EVENT_RESULT event_results[10];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_TestCase_GetEventInformation"));


    service_reference.service_id = 3u;
    service_reference.network_id = 70u;
    service_reference.ts_id = 3u;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.aggr_data.pdata = &service_ref;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);


    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 1u;
    input_event.num_of_results = 10;

    input_event.request_fields  = MHSI_API_EVENT_REQUEST_FIELDS_IMAGE_URI |
                                  MHSI_API_EVENT_REQUEST_FIELDS_IMAGE_DIMENSION;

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
                                                                             1);
    //TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);
}

void Test_TestCase_StrHdlOverrun_GetEventInformation(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_SERVICE_REF service_reference = {0};
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[1];
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag2[2];
    MHSI_API_EVENT_RESULT event_results[10];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_TestCase_StrHdlOverrun_GetEventInformation"));


    service_reference.service_id = 41251u;
    service_reference.network_id = 234u;
    service_reference.ts_id = 123u;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.aggr_data.pdata = &service_ref;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);


    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 1u;
    input_event.num_of_results = 3;

    input_event.request_fields  = MHSI_API_EVENT_REQUEST_FIELDS_IMAGE_URI |
                                  MHSI_API_EVENT_REQUEST_FIELDS_IMAGE_DIMENSION |
                                  MHSI_API_EVENT_REQUEST_FIELDS_MARKETING_MESSAGE |
                                  MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE;

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    MHSI_CUNIT_LOG_INFO(("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             3));
    //TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);


    MHSI_CUNIT_LOG_INFO(("Checking Event Title for Event ID 3000034"));
    /* Query event info based upon event ID (test for string handle overwrap situation) */
    in_param_bag2[0].param_type = MHSI_API_IN_PARAM_TYPE_I_EVENT_ID;
    in_param_bag2[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag2[0].element.int_value = 3000034U;

    service_reference.service_id = 41255u;
    service_reference.network_id = 234u;
    service_reference.ts_id = 123u;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag2[1].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag2[1].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag2[1].element.aggr_data.pdata = &service_ref;
    in_param_bag2[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);


    input_event.in_param_bag = in_param_bag2;
    input_event.num_of_params = 2u;
    input_event.num_of_results = 1;

    input_event.request_fields  = MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE;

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
                                                                             1);
    //TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);

    MHSI_CUNIT_LOG_INFO(("Checking Event Title for Event ID 3000032"));
    /* Query event info based upon event ID (test for string handle overwrap situation) */
    in_param_bag2[0].param_type = MHSI_API_IN_PARAM_TYPE_I_EVENT_ID;
    in_param_bag2[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag2[0].element.int_value = 3000032U;

    service_reference.service_id = 41255u;
    service_reference.network_id = 234u;
    service_reference.ts_id = 123u;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag2[1].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag2[1].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag2[1].element.aggr_data.pdata = &service_ref;
    in_param_bag2[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);


    input_event.in_param_bag = in_param_bag2;
    input_event.num_of_params = 2u;
    input_event.num_of_results = 1;

    input_event.request_fields  = MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE;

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
                                                                             1);
    //TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);


     MHSI_CUNIT_LOG_INFO(("Checking Event Title for Event ID 3000033"));
     /* Query event info based upon event ID (test for string handle overwrap situation) */
    in_param_bag2[0].param_type = MHSI_API_IN_PARAM_TYPE_I_EVENT_ID;
    in_param_bag2[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag2[0].element.int_value = 3000033U;

    service_reference.service_id = 41255u;
    service_reference.network_id = 234u;
    service_reference.ts_id = 123u;
    service_ref.service_reference = &service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag2[1].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag2[1].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag2[1].element.aggr_data.pdata = &service_ref;
    in_param_bag2[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);


    input_event.in_param_bag = in_param_bag2;
    input_event.num_of_params = 2u;
    input_event.num_of_results = 1;

    input_event.request_fields  = MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE;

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
                                                                             1);
    //TEST_ASSERT_EQUAL(num_results,f_test_example_events_count);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);
}

