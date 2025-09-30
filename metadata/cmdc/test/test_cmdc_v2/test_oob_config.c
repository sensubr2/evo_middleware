#include "test_cmdc_v2.h"

#include "test_cmdc_bb_common.h"
#include "test_cmdc_bb_response.h"

extern CMDC_API_Object_Handle         g_response_handle;

static void test_oob_config(void);

static void test_oob_config(void)
{

    SYSTEM_STATUS                            status;
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    CMDC_API_Filter_Info_t                   *filterInfo = NULL;
    CMDC_API_Request_Config_Params_t         config_params;

    TEST_CMDC_RESULT_HANDLE               result_handle;

    uint32_t                              oob_tunnel_count = 0;
    CMDC_API_Object_Handle                oob_tunnel_handles[10];
    uint32_t                              oob_tunnel_indx,i;

    uint32_t                              src_address_count = 0;
    CMDC_API_Object_Handle                src_address_handles[10];
    uint32_t                              src_address_indx;

    uint32_t                              dst_address_count = 0;
    CMDC_API_Object_Handle                dst_address_handles[10];
    uint32_t                              dst_address_indx;

    uint32_t                              tables_count = 0;
    CMDC_API_Object_Handle                tables_handles[10];
    uint32_t                              tables_indx;

    uint32_t                              server_count = 0;
    CMDC_API_Object_Handle                server_handles[10];
    uint32_t                              server_indx;

    uint32_t                              *prop_ids;
    CMDC_API_PropertyCollection_Handle    prop_coll_handle;
    uint32_t                              num_prop_ids;


    uint8_t                                  *cmdc_url;
    uint8_t                                  test_url[] = "/cmdc/utility/oobConfig/1234?clientId=987";
    uint32_t                                 dif;
    SYSTEMLANG_ISO639                        default_lang;
    uint8_t url_str[300]="";

    CMDC_TEST_DECLARE_FUNC(("test_oob_config"));

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_Request_Handle : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_Request_Handle : Success"));


    num_prop_ids = 11;

    prop_ids = CMDC_MALLOC(num_prop_ids * sizeof(uint32_t));

    prop_ids[0] = CMDC_API_PROPERTY_OOB_TUNNEL_I_USAGE;
    prop_ids[1] = CMDC_API_PROPERTY_OOB_TUNNEL_I_MODE;

    prop_ids[2] = CMDC_API_PROPERTY_MPEGTABLE_I_ID;
    prop_ids[3] = CMDC_API_PROPERTY_MPEGTABLE_I_PID;

    prop_ids[4] = CMDC_API_PROPERTY_IPADDRESS_I_ADDRESSTYPE;
    prop_ids[5] = CMDC_API_PROPERTY_IPADDRESS_S_ADDRESS;
    prop_ids[6] = CMDC_API_PROPERTY_IPADDRESS_I_PORT;

    prop_ids[7] = CMDC_API_PROPERTY_ON_DEMAND_SERVER_OBJECT;
    prop_ids[8] = CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TYPE;
    prop_ids[9] = CMDC_API_PROPERTY_ON_DEMAND_SERVER_S_URI;
    prop_ids[10] = CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_RETRIES;

    status = CMDC_API_Create_PropertyCollection(client_handle, num_prop_ids, prop_ids, &prop_coll_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_CreatePropertyCollection : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_CreatePropertyCollection : Success"));


    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_S_LOCATION_ID;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.str_handle    = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"1234", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterInfo[0].value.str_handle[0]));
    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong : Failed"));
    else
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong : Success"));


    filterInfo[1].filter_param_id = CMDC_API_FILTER_S_CLIENT_ID;
    filterInfo[1].num_of_values = 1;
    filterInfo[1].value.str_handle = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));
    status = SYSTEMSTRING_CreateLong((uint8_t *)"987", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang,
                                     true, &(filterInfo[1].value.str_handle[0]));

    CU_ASSERT_EQUAL(SYSTEMSTRING_STATUS_OK, status);
    if(status != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_SetFilterParams : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_SetFilterParams : Success"));

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 127;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_OOB_TUNNEL;

    status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Configure : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Configure : Success"));

    urlgenerate(url_str,test_url);

    status = CMDC_URLG_GenerateRequestURL_test(request_handle,&cmdc_url);

    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

   dif = strcmp((char*)cmdc_url,(char*)url_str);
    CU_ASSERT_EQUAL(0, dif);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("URL validation : Success"));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation : Failed"));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);


    /*Perform request*/

    status=CMDC_API_Perform_Request(request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Request_Perform : Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Request_Perform : Success"));


    status = TEST_WaitForResponse(CMDC_TEST_SEM_TIMEOUT);
    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

    if(CMDC_API_INVALID_HANDLE != g_response_handle)
    {

        /*Open test result file and obtain handle*/

        status = TEST_CMDC_OpenTestResults((uint8_t *)"test_oob_configuration.cfg",&result_handle);
        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

        if(status != TEST_CMDC_STATUS_OK)
            CMDC_TEST_ERROR(("TEST_CMDC_OpenTestResults : Failed"));
        else
            CMDC_TEST_DEBUG(("TEST_CMDC_OpenTestResults : Success"));

        if(status == TEST_CMDC_STATUS_OK)
        {
            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_OOB_TUNNEL_LIST,
                                                CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT,
                                                0,
                                                &oob_tunnel_count,
                                                &oob_tunnel_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_OK)
                    CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(oob_tunnel_indx = 0; oob_tunnel_indx < oob_tunnel_count; oob_tunnel_indx++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            oob_tunnel_handles[oob_tunnel_indx],
                                                            CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            oob_tunnel_indx);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {

                        /*Verify src_address object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            oob_tunnel_handles[oob_tunnel_indx],
                                                            CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT,
                                                            CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_SRCADDRESS,
                                                            oob_tunnel_indx,
                                                            &src_address_count,
                                                            &src_address_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < src_address_count; i++)
                            {
                                 src_address_indx = (oob_tunnel_indx * TEST_MAX_NUM_SRCADDRESS_OBJECTS_PER_OOBTUNNEL) + i;

                                 /*verify srcAddress properties*/

                                 status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                         src_address_handles[i],
                                                                         CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_SRCADDRESS,
                                                                         num_prop_ids,
                                                                         prop_ids,
                                                                         src_address_indx);
                                 CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                            }
                        }
                    }

                    if(status != TEST_CMDC_STATUS_FAILED)
                    {

                        /*Verify service dst_address object*/

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            oob_tunnel_handles[oob_tunnel_indx],
                                                            CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT,
                                                            CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_DSTADDRESS,
                                                            oob_tunnel_indx,
                                                            &dst_address_count,
                                                            &dst_address_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < dst_address_count; i++)
                            {
                                 dst_address_indx = (oob_tunnel_indx * TEST_MAX_NUM_DSTADDRESS_OBJECTS_PER_OOBTUNNEL) + i;

                                 /*verify service dst_address properties*/

                                 status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                         dst_address_handles[i],
                                                                         CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT_DSTADDRESS,
                                                                         num_prop_ids,
                                                                         prop_ids,
                                                                         dst_address_indx);
                                 CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                            }
                        }
                    }

                    /*Verify mpeg table object*/
                    if(status != TEST_CMDC_STATUS_FAILED)
                    {

                        status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                            oob_tunnel_handles[oob_tunnel_indx],
                                                            CMDC_API_PROPERTY_OOB_TUNNEL_OBJECT,
                                                            CMDC_API_PROPERTY_MPEGTABLE_OBJECT,
                                                            oob_tunnel_indx,
                                                            &tables_count,
                                                            &tables_handles[0]);
                        CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);


                        if(status != TEST_CMDC_STATUS_FAILED)
                        {
                            for(i = 0; i < tables_count; i++)
                            {
                                 tables_indx = (oob_tunnel_indx * TEST_MAX_NUM_TABLE_OBJECTS_PER_OOBTUNNEL) + i;

                                 /*verify abr nds delivery properties*/

                                 status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                                         tables_handles[i],
                                                                         CMDC_API_PROPERTY_MPEGTABLE_OBJECT,
                                                                         num_prop_ids,
                                                                         prop_ids,
                                                                         tables_indx);
                                 CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                            }
                        }
                    }
                }
            }

            /* Verify onDemand Server */

            status = TEST_CMDC_VerifyNumObjects(result_handle,
                                                g_response_handle,
                                                TEST_CMDC_OBJECT_TYPE_OOB_TUNNEL_LIST,
                                                CMDC_API_PROPERTY_ON_DEMAND_SERVER_OBJECT,
                                                0,
                                                &server_count,
                                                &server_handles[0]);

            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);

            if(status != TEST_CMDC_STATUS_OK)
                    CMDC_TEST_ERROR(("TEST_CMDC_VerifyNumObjects : Failed"));

            if(status != TEST_CMDC_STATUS_FAILED)
            {
                for(server_indx = 0; server_indx < server_count; server_indx++)
                {

                    /*Verify response*/

                    status = TEST_CMDC_VerifyResponseObject(result_handle,
                                                            server_handles[server_indx],
                                                            CMDC_API_PROPERTY_ON_DEMAND_SERVER_OBJECT,
                                                            num_prop_ids,
                                                            prop_ids,
                                                            server_indx);
                    CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
                }
            }

            /*Close test results*/

            status = TEST_CMDC_CloseTestResults(result_handle);
            CU_ASSERT_EQUAL(TEST_CMDC_STATUS_OK, status);
            if(TEST_CMDC_STATUS_OK != status)
                    CMDC_TEST_ERROR(("TEST_CMDC_CloseTestResults : Failed"));
            else
                    CMDC_TEST_DEBUG(("TEST_CMDC_CloseTestResults : Success"));
        }
    }


    SYSTEMSTRING_Destroy(filterInfo[0].value.str_handle[0]);
    free(filterInfo[0].value.str_handle);
    SYSTEMSTRING_Destroy(filterInfo[1].value.str_handle[0]);
    free(filterInfo[1].value.str_handle);
    free(filterInfo);
    cmdc_pb_destroy_request_response(client_handle, request_handle);
    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT("Exit");

}

CU_ErrorCode test_v2_cmdc_add_test_suite_oob_config(CU_pSuite pSuite)
{

    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_oob_config"));

    if (NULL == CU_add_test(pSuite, "OOB CONFIG TEST", test_oob_config))
    {
        CU_cleanup_registry();
        CU_get_error();
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}


