#include "test_cmdc_v2.h"

#include "test_cmdc_bb_response.h"
#include "test_cmdc_bb_common.h"

static void Test_create_property_id(void);

static void Test_create_property_id(void)
{

    /*Test request*/

    SYSTEM_STATUS                         status;
    CMDC_API_Request_Handle               request_handle;
    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    CMDC_API_Filter_Info_t                *filterInfo = NULL;
    CMDC_API_Sort_Info_t                  *sortInfo = NULL;
    CMDC_API_Request_Config_Params_t      config_params;
    uint32_t                              num_prop_ids;
    CMDC_API_Client_Handle                client_handle;

    /*Test response*/

    uint8_t                               test_url[] = "/cmdc/classification?lang=eng&sort=alpha&pset=Group3";
    SYSTEMLANG_ISO639   default_lang;

    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("Test_create_property_id"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    urlgenerate(url_str,test_url);

    /*Create request handle*/

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));

    /*Create collection of property*/
    num_prop_ids = 11;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_CLASSIFICATION_I_SORT;
    prop_ids[1] = CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF;
    prop_ids[2] = CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE;
    prop_ids[3] = CMDC_API_PROPERTY_CLASSIFICATION_B_ADULT;
    prop_ids[4] = CMDC_API_PROPERTY_CLASSIFICATION_S_NAME;
    prop_ids[5] = CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER;
    prop_ids[6] = CMDC_API_PROPERTY_CLASSIFICATION_S_DESCRIPTION;
    prop_ids[7] = CMDC_API_PROPERTY_CLASSIFICATION_B_HIDDEN;
    prop_ids[8] = CMDC_API_PROPERTY_CLASSIFICATION_B_DEFAULT;
    prop_ids[9] = CMDC_API_PROPERTY_CLASSIFICATION_S_ROOT_TYPE;

    status = CMDC_API_Create_PropertyId((uint8_t *)"classifications",(uint8_t *)"Nirmala",&prop_ids[10]);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_PropertyId : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_PropertyId : Success"));

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));

    /*Initialize filter parameters*/

    filterInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.syslang_handle = CMDC_MALLOC(sizeof(SYSTEMLANG_ISO639));
    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", filterInfo[0].value.syslang_handle) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }

    /*CMDC_API_FILTER_S_CATALOGUE_ID*/

    /*Set filter parameters*/

    status = CMDC_API_Set_FilterParams(request_handle, 1,filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    /*Initialize sort parameters*/

    sortInfo = CMDC_MALLOC(1 * sizeof(CMDC_API_Sort_Info_t));

    sortInfo[0].sort_criteria = CMDC_API_SORT_TYPE_ALPHA;
    sortInfo[0].sort_direction = CMDC_API_DIRECTION_FORWARD;
    sortInfo[0].num_of_values = 0U;

    /*Set sort parameters*/

    status = CMDC_API_Set_SortParams(request_handle, 1, sortInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Set_SortParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

    /*Initialize configuration parameters*/

    config_params.prop_collection_handle = prop_coll_handle;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;

    /*Configure request*/

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Set_SortParams : Success"));

    free(prop_ids);
    free(filterInfo[0].value.syslang_handle);
    free(filterInfo);
    free(sortInfo);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);


    CMDC_TEST_FUNC_EXIT("Test_create_property_id : Exit");
}

CU_ErrorCode test_v2_cmdc_add_test_suite_property_id(CU_pSuite pSuite)
{

    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_property_id"));

    if (NULL == CU_add_test(pSuite, "PROPERTY ID TEST", Test_create_property_id))
    {
        CU_cleanup_registry();
        CU_get_error();
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}

