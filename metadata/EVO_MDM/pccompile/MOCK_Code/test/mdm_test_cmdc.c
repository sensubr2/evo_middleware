/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     :
*  File Name            : mdm_test_cmdc.c
*  Author               : Mahind PG
*  Originated           : 10/01/13
*
*  Description          : This file has actual Test Implementations for CMDC.
*
*******************************************************************************/

/* ANSI Includes */
#include <string.h>
#include <stdio.h>
#include <nds/xstd.h>
#include <stdlib.h>

/*General  Include */
#include "ucos.h"
#include "type.h"
#include "systemutil_xml.h"

/*API Include*/
#include "apitype.h"
#include "apixdbg.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"

/* MDM API Includes */
#include "apimdm.h"
#include "apitype.h"
#include "apiofs.h"
#include "sqlite3.h"
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* MDM External Includes */
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "cmdc_property.h"
#include "cmdc_filter_sort.h"

/* MDM External Includes */
#include "content_util.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"
#include "x37_common.h"

#include "pcdb.h"
#include "pcdbif.h"
#include "sam.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "apiofs.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_mda_mrdvr.h"
#include "mdm_mda_pcdb.h"
#include "mdm_mda_http.h"
#include "mdm_storage.h"
#include "mdm_chl_cm_client.h"
#include "mdm_tnl_cm_client.h"
#include "mdm_mock_cmdc.h"

#define MDM_CMDC_USER_TAG          1234


void Test_CMDC_Appl_ResponseCallback(API_MDM_NOTIFY_RESPONSE *response);

static void MDM_MOCK_CMDC_GetFilterParams(
                    API_MDM_FILTER_CONFIG_PARAMS *      filter_params);

uint32_t    g_cmdc_response_handle;

char *      g_cmdc_content_id_str = MDM_TEST_CMDC_CONTENT_IDENTIFIER; /* Format: "PEC:Program://programid" */

static bool     g_cmdc_invalid_response = false;



/******************************************************************************
 *  Function Name : test_CMDC_PerformBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_PerformBaseContentData(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    API_MDM_CLIENT_INFO                 client_info;
    API_MDM_SORT_CONFIG_PARAMS          p_sort_params;
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            num_filters = 0;
    uint32_t                            sort_value = 100;

    MDM_DECLARE_FUNCTION("test_CMDC_PerformBaseContentData");
    MDM_LOG_FN_ENTRY();

    mdm_status = APIMdmRegisterClientInfo(client_info);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_BASE_CONTENT_DATA;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));


    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    p_sort_params.sort_type                             = API_MDM_SORT_TYPE_PRIORITY;
    p_sort_params.sort_order                            = API_MDM_SORT_ORDER_ASCENDING;
    p_sort_params.sort_config_info.type                 = API_MDM_SET_TYPE_SET;
    p_sort_params.sort_config_info.num_of_values        = 1;
    p_sort_params.sort_config_info.p_config_value      = (void *)&sort_value;

    mdm_status = APIMdmConfigureSortParams(
                                    request_handle,
                                    1, /* Num of Sort Params */
                                    &p_sort_params);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}

/******************************************************************************
 *  Function Name : test_CMDC_CallbackBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_CallbackBaseContentData(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            num_filters = 0;

    MDM_DECLARE_FUNCTION("test_CMDC_CallbackBaseContentData");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_BASE_CONTENT_DATA;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));


    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}




/******************************************************************************
 *  Function Name : test_CMDC_GetCountBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_GetCountBaseContentData(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;

    MDM_DECLARE_FUNCTION("test_CMDC_GetCountBaseContentData");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_BASE_CONTENT_DATA;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_BASE_CONTENT_DATA,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_CMDC_GetSubHandlesBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_GetSubHandlesBaseContentData(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    API_MDM_Object_Handle               metadata_sub_handle[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    API_MDM_DATA  *                     p_data = NULL;
    uint32_t                            num_filters = 0;


    MDM_DECLARE_FUNCTION("test_CMDC_GetSubHandlesBaseContentData");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_BASE_CONTENT_DATA;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    MDM_LOG_INFO1(("g_cmdc_response_handle: 0x%X ", g_cmdc_response_handle));

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_BASE_CONTENT_DATA,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X ", p_num_objects));


    /* Cancel Request  */
    mdm_status  = APIMdmGetDataSetHandles(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_BASE_CONTENT_DATA,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                1, /* Start Index */
                                &p_num_objects,
                                metadata_sub_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("g_cmdc_response_handle: 0x%X metadata_sub_handle: 0x%X p_num_objects: 0x%X",
                    g_cmdc_response_handle, metadata_sub_handle[0], p_num_objects));

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveBaseContentData(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    uint32_t                            temp_value = 0;
    API_MDM_DATA  *                     p_data = NULL;
    char *                              temp_sys_string = NULL;
    char                                temp_sys_locator[SYSTEMLOCATOR_MAX_SIZE_URI_RESOURCE] = {0};
    SYSTEMLOCATOR_Protocol              locator_protocol;
    SYSTEMLOCATOR_Type                  locator_type;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveBaseContentData");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_BASE_CONTENT_DATA;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_BASE_CONTENT_DATA,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data, 0, sizeof(API_MDM_DATA));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_BASE_CONTENT_DATA),
                (void **) &p_data->request_data_ptr.p_base_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_base_content_data, 0, sizeof(API_MDM_BASE_CONTENT_DATA));

    p_data->metadata_property_type = API_MDM_METADATA_BASE_CONTENT_DATA;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    printf("\nRETRIEVED DATA\n->production_location:[0x%X]"
        "\n->title:[0x%X],\n->episode_title:[0x%X]\n->parental_rating:[0x%X]\n->content_type:[0x%X]"
        "\n->content_source:[0x%X]\n->user_nibbles:[0x%X]\n->group_type:[0x%X]\n->audio_type:[0x%X]"
        "\n->aspect_ratio:[0x%X]\n->video_format:[0x%X]\n->event_id:[0x%X]\n->duration:[0x%X]"
        "\n->season_number:[0x%X]\n->episode_number:[0x%X]\n->num_of_members:[0x%X]"
        "\n->broadcast_date_time:[0x%X]\n->end_availability:[0x%X]\n->production_year:[%u]\n->series_id:[0x%X]"
        "\n->star_rating:[0x%X]\n->content_identifier:[%s]\n->channel_identifier:[%s]\n->parent_group_identifier:[%s]"
        "\n->is_catchup:[0x%X]\n->is_adult_content:[0x%X]\n",
        p_data->request_data_ptr.p_base_content_data->production_location,
        p_data->request_data_ptr.p_base_content_data->title,
        p_data->request_data_ptr.p_base_content_data->episode_title,
        p_data->request_data_ptr.p_base_content_data->parental_rating_info.parental_rating,
        p_data->request_data_ptr.p_base_content_data->content_type,
        p_data->request_data_ptr.p_base_content_data->content_source,
        p_data->request_data_ptr.p_base_content_data->user_nibbles,
        p_data->request_data_ptr.p_base_content_data->group_type,
        p_data->request_data_ptr.p_base_content_data->audio_type,
        p_data->request_data_ptr.p_base_content_data->aspect_ratio,
        p_data->request_data_ptr.p_base_content_data->video_format,
        p_data->request_data_ptr.p_base_content_data->event_id,
        p_data->request_data_ptr.p_base_content_data->duration,
        p_data->request_data_ptr.p_base_content_data->season_number,
        p_data->request_data_ptr.p_base_content_data->episode_number,
        p_data->request_data_ptr.p_base_content_data->num_of_members,
        p_data->request_data_ptr.p_base_content_data->broadcast_date_time,
        p_data->request_data_ptr.p_base_content_data->end_availability,
        p_data->request_data_ptr.p_base_content_data->production_year,
        p_data->request_data_ptr.p_base_content_data->series_id,
        p_data->request_data_ptr.p_base_content_data->star_rating,
        p_data->request_data_ptr.p_base_content_data->content_identifier,
        p_data->request_data_ptr.p_base_content_data->channel_identifier,
        p_data->request_data_ptr.p_base_content_data->parent_group_identifier,
        p_data->request_data_ptr.p_base_content_data->is_catchup,
        p_data->request_data_ptr.p_base_content_data->is_adult_content);

    /* Parse TITLE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_base_content_data->title,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    printf("->TITLE:[%s]\n", temp_sys_string);
    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, (char *)MDM_TEST_CMDC_TITLE)), 0);

    if(NULL != temp_sys_string)
    {
        MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }
    /* Parse TITLE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_base_content_data->episode_title,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    printf("->EPISODE_TITLE:[%s]\n", temp_sys_string);
    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, (char *)MDM_TEST_CMDC_EPISODE_TITLE)), 0);

    if(NULL != temp_sys_string)
    {
        MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }


//    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->parental_rating_info.parental_rating, MDM_TEST_CMDC_PARENTAL_RATING);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->content_type, CMDC_API_CONTENT_TYPE_GROUP);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->content_source, CMDC_API_PB_CONTENT_SOURCE_VOD);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->group_type, CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->audio_type, CMDC_API_PB_AUDIO_TYPE_STEREO);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->aspect_ratio, CMDC_API_PB_ASPECT_RATIO_16_9);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->video_format, CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->event_id, MDM_TEST_CMDC_I_DVB_EVENT_ID);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->duration, MDM_TEST_CMDC_I_DURATION);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->season_number, MDM_TEST_CMDC_I_SEASON_NUMBER);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->episode_number, MDM_TEST_CMDC_I_EPISODE_NUMBER);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->num_of_members, MDM_TEST_CMDC_I_NO_OF_MEMBERS);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->production_year, MDM_TEST_CMDC_I_PRODUCTION_YEAR);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->series_id, MDM_TEST_CMDC_I_SERIES_ID);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->star_rating, MDM_TEST_CMDC_I_STAR_RATING);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->is_catchup, true);
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->is_adult_content, true);


    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_base_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_base_content_data);
        p_data->request_data_ptr.p_base_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_CMDC_RetrieveSynopsis
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveSynopsis(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[3]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string1 = NULL;
    char *                              temp_sys_string2 = NULL;
    char *                              temp_sys_string3 = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveSynopsis");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 3;

    metadata_list[0] = API_MDM_METADATA_SYNOPSIS;
    metadata_list[1] = API_MDM_METADATA_SHORT_SYNOPSIS;
    metadata_list[2] = API_MDM_METADATA_LONG_SYNOPSIS;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE SYNOPSIS ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_SYNOPSIS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_SYNOPSIS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string1);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE SHORT_SYNOPSIS ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_SHORT_SYNOPSIS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_SHORT_SYNOPSIS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string2);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

/********************** RETRIEVE LONG_SYNOPSIS ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_LONG_SYNOPSIS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_LONG_SYNOPSIS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string3);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->DESCRIPTION:[%s]\n",
                    temp_sys_string1));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string1, MDM_TEST_CMDC_SYNOPSIS)), 0);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SHORT_DESCRIPTION:[%s]\n",
                    temp_sys_string2));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string2, MDM_TEST_CMDC_SHORT_SYNOPSIS)), 0);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->LONG_SYNOPSIS:[%s]\n",
                    temp_sys_string3));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string3, MDM_TEST_CMDC_LONG_SYNOPSIS)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string1);
    temp_sys_string1 = NULL;

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string2);
    temp_sys_string2 = NULL;

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string3);
    temp_sys_string3 = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_CMDC_RetrieveMarkingMessage
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveMarkingMessage(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveMarkingMessage");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_MARKETING_MSG;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_MARKETING_MSG,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_MARKETING_MSG;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->MARKING_MSG:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_MARKETING_MSG)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}




/******************************************************************************
 *  Function Name : test_CMDC_RetrieveBroadcaster
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveBroadcaster(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveBroadcaster");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_BROADCASTER;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_BROADCASTER,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_BROADCASTER;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->BROADCASTER:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_BROADCASTER)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}




/******************************************************************************
 *  Function Name : test_CMDC_RetrieveSubtitleLangList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveSubtitleLangList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveSubtitleLangList");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_SUBTITLE_LANG_LIST;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_SUBTITLE_LANG_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_SUBTITLE_LANG_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SUBTITLE_LANG_LIST:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_SUBTITLE_LANGS)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}




/******************************************************************************
 *  Function Name : test_CMDC_RetrieveKeywordList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveKeywordList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveKeywordList");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_KEYWORDS_LIST;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_KEYWORDS_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_KEYWORDS_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->KEYWORDS_LIST:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_KEYWORDS)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}




/******************************************************************************
 *  Function Name : test_CMDC_RetrieveAwardList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveAwardList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveAwardList");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_AWARDS_LIST;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_AWARDS_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_AWARDS_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->AWARDS_LIST:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_AWARDS_INFO)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveCriticsReviewList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveCriticsReviewList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveCriticsReviewList");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CRITICS_REVIEW_LIST;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_CRITICS_REVIEW_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_CRITICS_REVIEW_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->CRITICS_REVIEW_LIST:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_CRITICS_REVIEW)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveAudioLangList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveAudioLangList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveAudioLangList");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_AUDIO_LANG_LIST;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_AUDIO_LANG_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_AUDIO_LANG_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->AUDIO_LANG_LIST:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_AUDIO_LANG_LIST)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_CMDC_RetrieveLocatorProperty
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveLocatorProperty(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveLocatorProperty");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_LOCATOR;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_LOCATOR,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_LOCATOR;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->LOCATOR_STRING:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_LOCATOR_STRING)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_CMDC_RetrieveCollapsingLocator
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveCollapsingLocator(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveCollapsingLocator");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_COLLAPSING_LOCATOR;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_COLLAPSING_LOCATOR,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_COLLAPSING_LOCATOR;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->COLLAPSING_LOCATOR:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_COLLAPSING_LOCATOR)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveOfferFECM
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveOfferFECM(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveOfferFECM");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_OFFER_FECM;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_OFFER_FECM,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_OFFER_FECM;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->OFFER_FECM:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_OFFER_S_OFFER_PAYLOAD)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveClassificationDescription
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveClassificationDescription(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveClassificationDescription");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CLASSIFICATION_DESCRIPTION;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_CLASSIFICATION_DESCRIPTION,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_CLASSIFICATION_DESCRIPTION;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->CLASSIFICATION_DESCRIPTION:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_CLASSIFICATION_DESCRIPTION)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveClassificationSoftKeyName
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveClassificationSoftKeyName(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveClassificationSoftKeyName");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CLASSIFICATION_SOFT_KEY_NAME;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_CLASSIFICATION_SOFT_KEY_NAME,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_CLASSIFICATION_SOFT_KEY_NAME;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->CLASSIFICATION_SOFT_KEY_NAME:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_CLASSIFICATION_S_SOFT_KEY_NAME)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveContentUrl
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveContentUrl(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveContentUrl");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CONTENT_URI;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_CONTENT_URI,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_CONTENT_URI;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->CONTENT_URI:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_CONTENT_S_URI)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveClassificationRootType
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveClassificationRootType(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveClassificationRootType");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CLASSIFICATION_ROOT_TYPE;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_CLASSIFICATION_ROOT_TYPE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_CLASSIFICATION_ROOT_TYPE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->CLASSIFICATION_S_ROOT_TYPE:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_CLASSIFICATION_S_ROOT_TYPE)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveOfferName
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveOfferName(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveOfferName");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_OFFER_NAME;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_OFFER_NAME,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_OFFER_NAME;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->OFFER_NAME:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_OFFER_S_NAME)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}

/******************************************************************************
 *  Function Name : test_CMDC_RetrieveContentClassificationKey
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveContentClassificationKey(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveContentClassificationKey");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_content_classfication_keys);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("test CONTENT_S_CLASSIFICATION_KEY 0x%X 0x%X",
        *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_content_classfication_keys),
        ((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_content_classfication_keys)));

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_content_classfication_keys),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->CONTENT_CLASSIFICATION_KEYS:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_CONTENT_CLASSIFICATION_KEY)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_content_classfication_keys);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveContentProviderName
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveContentProviderName(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveContentProviderName");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_VOD_ASSET_PROVIDER_NAME;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_VOD_ASSET_PROVIDER_NAME,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_VOD_ASSET_PROVIDER_NAME;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("test CONTENT_S_PROVIDER 0x%X 0x%X",
        *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
        ((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data)));

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->CONTENT_S_PROVIDER:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_CONTENT_S_PROVIDER)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveCopyProtection
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveCopyProtection(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveCopyProtection");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_COPY_PROTECTION;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_COPY_PROTECTION,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(uint32_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_COPY_PROTECTION;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->COPY_PROTECTION:[0x%X]\n",
                    *((uint32_t*)p_data->request_data_ptr.p_extended_content_data)));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*((uint32_t*)p_data->request_data_ptr.p_extended_content_data),
                        API_MDM_COPY_PROTECTION_TYPE_COPY_ONCE);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveScoreProperty
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveScoreProperty(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveScoreProperty");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_SCORE;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_SCORE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(uint32_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_SCORE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SCORE:[0x%X]\n",
                    *((uint32_t*)p_data->request_data_ptr.p_extended_content_data)));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*((uint32_t*)p_data->request_data_ptr.p_extended_content_data),
                        MDM_TEST_CMDC_SCORE_PROPERTY);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveOrderNum
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveOrderNum(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveOrderNum");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_ORDERNUM;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_ORDERNUM,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(uint32_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_ORDERNUM;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SCORE:[0x%X]\n",
                    *((uint32_t*)p_data->request_data_ptr.p_extended_content_data)));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*((uint32_t*)p_data->request_data_ptr.p_extended_content_data),
                        MDM_TEST_CMDC_CONTENT_I_ORDER_NUM);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveContentUsage
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveContentUsage(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveContentUsage");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CONTENT_USAGE;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_CONTENT_USAGE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(uint32_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_CONTENT_USAGE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->CONTENT_USAGE:[0x%X]\n",
                    *((uint32_t*)p_data->request_data_ptr.p_extended_content_data)));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*((uint32_t*)p_data->request_data_ptr.p_extended_content_data),
                        API_MDM_CONTENT_USAGE_TYPE_TRAILER);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveClassificationNoOfContents
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveClassificationNoOfContents(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveClassificationNoOfContents");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CLASSIFICATION_NUM_OF_CONTENTS;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_CLASSIFICATION_NUM_OF_CONTENTS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(uint32_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_CLASSIFICATION_NUM_OF_CONTENTS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SCORE:[0x%X]\n",
                    *((uint32_t*)p_data->request_data_ptr.p_extended_content_data)));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*((uint32_t*)p_data->request_data_ptr.p_extended_content_data),
                        MDM_TEST_CMDC_CLASSIFICATION_I_NUMOFCONTENT);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveOfferPriority
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveOfferPriority(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveOfferPriority");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_OFFER_PRIORITY;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_OFFER_PRIORITY,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(uint32_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_OFFER_PRIORITY;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->OFFER_PRIORITY:[0x%X]\n",
                    *((uint32_t*)p_data->request_data_ptr.p_extended_content_data)));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*((uint32_t*)p_data->request_data_ptr.p_extended_content_data),
                        MDM_TEST_CMDC_OFFER_I_PRIORITY);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveHDCP
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveHDCP(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveHDCP");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_HDCP;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_HDCP,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(bool),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_HDCP;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->HDCP:[0x%X]\n",
                    *((uint8_t *)p_data->request_data_ptr.p_extended_content_data)));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*((uint8_t *)p_data->request_data_ptr.p_extended_content_data), true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_CMDC_RetrieveMacrovision
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveMacrovision(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveMacrovision");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_MACROVISION;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_MACROVISION,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(bool),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_MACROVISION;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->MACROVISION:[0x%X]\n",
                    *((uint8_t *)p_data->request_data_ptr.p_extended_content_data)));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*((uint8_t *)p_data->request_data_ptr.p_extended_content_data), true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}




/******************************************************************************
 *  Function Name : test_CMDC_RetrieveAudioDescription
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveAudioDescription(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveAudioDescription");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_AUDIO_DECRIPTION;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_AUDIO_DECRIPTION,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(uint8_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_extended_content_data, 0, sizeof(uint8_t));

    p_data->metadata_property_type = API_MDM_METADATA_AUDIO_DECRIPTION;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->AUDIO_DECRIPTION:[0x%X]\n",
                    *((uint8_t *)p_data->request_data_ptr.p_extended_content_data)));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*((uint8_t *)p_data->request_data_ptr.p_extended_content_data), true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveMixSource
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveMixSource(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveMixSource");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_MIXSOURCE;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_MIXSOURCE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(uint8_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_extended_content_data, 0, sizeof(uint8_t));

    p_data->metadata_property_type = API_MDM_METADATA_MIXSOURCE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->MIXSOURCE:[0x%X]\n",
                    *((uint8_t *)p_data->request_data_ptr.p_extended_content_data)));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*((uint8_t *)p_data->request_data_ptr.p_extended_content_data), true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveMicContentID
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveMicContentID(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveMicContentID");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_MIXCONTENTID;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_MIXCONTENTID,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(uint8_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_extended_content_data, 0, sizeof(uint8_t));

    p_data->metadata_property_type = API_MDM_METADATA_MIXCONTENTID;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->MIXCONTENTID:[0x%X]\n",
                    *((uint8_t *)p_data->request_data_ptr.p_extended_content_data)));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*((uint8_t *)p_data->request_data_ptr.p_extended_content_data), true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveSubtiteHOH
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveSubtiteHOH(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveSubtiteHOH");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_SUBTITLE_HOH;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_SUBTITLE_HOH,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(uint8_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_extended_content_data, 0, sizeof(uint8_t));

    p_data->metadata_property_type = API_MDM_METADATA_SUBTITLE_HOH;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SUBTITLE_HOH:[0x%X]\n",
                    *((uint8_t *)p_data->request_data_ptr.p_extended_content_data)));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*((uint8_t *)p_data->request_data_ptr.p_extended_content_data), true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveClassificationLeafInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveClassificationLeafInfo(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveClassificationLeafInfo");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CLASSIFICATION_LEAF_INFORMATION;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_CLASSIFICATION_LEAF_INFORMATION,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(uint8_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_extended_content_data, 0, sizeof(uint8_t));

    p_data->metadata_property_type = API_MDM_METADATA_CLASSIFICATION_LEAF_INFORMATION;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->CLASSIFICATION_LEAF_INFORMATION:[0x%X]\n",
                    *((uint8_t *)p_data->request_data_ptr.p_extended_content_data)));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*((uint8_t *)p_data->request_data_ptr.p_extended_content_data), true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveContentDRMFlags
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveContentDRMFlags(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    API_MDM_64BIT_UINT                  mdm_64value;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveContentDRMFlags");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_DRM_FLAGS;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_DRM_FLAGS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_CONTENT_DRM_FLAGS),
                (void **) &p_data->request_data_ptr.p_content_drm_flags);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_content_drm_flags, 0, sizeof(API_MDM_CONTENT_DRM_FLAGS));

    p_data->metadata_property_type = API_MDM_METADATA_DRM_FLAGS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_64value.msb = xuint64_t_high((const xuint64_t *)&(p_data->request_data_ptr.p_content_drm_flags->price));
    mdm_64value.lsb = xuint64_t_low((const xuint64_t *)&(p_data->request_data_ptr.p_content_drm_flags->price));

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_content_drm_flags->currency_symbol,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]\n->PRICE:[0x%X 0x%X]"
        "\n->CURRENCY_SYMBOL:[%s]\n->LAST_OFFER_ENDDATETIME:[0x%X]"
        "\n->RENTAL_DURATION:[0x%X]\n->IS_IPPV:[0x%X]"
        "\n->IS_OPPV:[0x%X]\n->IS_SUBSCRIPTION:[0x%X]"
        "\n->IS_DRMFREE:[0x%X]\n->IS_ISU:[0x%X]\n",
        p_data->request_data_ptr.p_content_drm_flags->self_handle,
        mdm_64value.msb, mdm_64value.lsb,
        temp_sys_string,
        p_data->request_data_ptr.p_content_drm_flags->last_offer_enddatetime,
        p_data->request_data_ptr.p_content_drm_flags->rental_duration,
        p_data->request_data_ptr.p_content_drm_flags->is_ippv,
        p_data->request_data_ptr.p_content_drm_flags->is_oppv,
        p_data->request_data_ptr.p_content_drm_flags->is_subscription,
        p_data->request_data_ptr.p_content_drm_flags->is_drmFree,
        p_data->request_data_ptr.p_content_drm_flags->isISU));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->self_handle, g_cmdc_response_handle);

    CU_ASSERT_EQUAL(mdm_64value.lsb, MDM_TEST_CMDC_DRM_PRICE);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_DRM_CURRENCY_SYMBOL)), 0);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->last_offer_enddatetime, MDM_TEST_CMDC_DRM_LAST_OFFER_ENDDATETIME);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->rental_duration, MDM_TEST_CMDC_DRM_RENTAL_DURATION);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->is_ippv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->is_ippv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->is_subscription, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->is_drmFree, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->isISU, true);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_content_drm_flags)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_content_drm_flags);
        p_data->request_data_ptr.p_content_drm_flags = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_CMDC_RetrieveCreditMediaList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveCreditMediaList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    API_MDM_64BIT_UINT                  mdm_64value;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveCreditMediaList");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CREDIT_MEDIALIST;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_CREDIT_MEDIALIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_MEDIA),
                (void **) &p_data->request_data_ptr.p_media);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_media, 0, sizeof(API_MDM_MEDIA));

    p_data->metadata_property_type = API_MDM_METADATA_CREDIT_MEDIALIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_media->uri,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]\n->URL:[%s]"
        "\n->MEDIA_TYPE:[0x%X]\n",
        p_data->request_data_ptr.p_media->self_handle,
        temp_sys_string,
        p_data->request_data_ptr.p_media->media_type));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_media->self_handle, g_cmdc_response_handle);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_CREDIT_MEDIA_URL)), 0);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_media->media_type, API_MDM_MEDIA_TYPE_CHANNEL_LOGO);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_media)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_media);
        p_data->request_data_ptr.p_media = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveMediaInfoList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveMediaInfoList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    API_MDM_64BIT_UINT                  mdm_64value;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveMediaInfoList");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_MEDIA_INFO_LIST;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_MEDIA_INFO_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_MEDIA),
                (void **) &p_data->request_data_ptr.p_media);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_media, 0, sizeof(API_MDM_MEDIA));

    p_data->metadata_property_type = API_MDM_METADATA_MEDIA_INFO_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_media->uri,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]\n->URL:[%s]"
        "\n->MEDIA_TYPE:[0x%X]\n",
        p_data->request_data_ptr.p_media->self_handle,
        temp_sys_string,
        p_data->request_data_ptr.p_media->media_type));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_media->self_handle, g_cmdc_response_handle);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_CREDIT_MEDIA_URL)), 0);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_media->media_type, API_MDM_MEDIA_TYPE_CHANNEL_LOGO);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_media)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_media);
        p_data->request_data_ptr.p_media = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}

/******************************************************************************
 *  Function Name : test_CMDC_RetrieveContentIdExpiry
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveContentIdExpiry(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;
    API_MDM_64BIT_UINT                  mdm_64value;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveContentIdExpiry");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CONTENT_ID_EXPIRY;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_CONTENT_ID_EXPIRY,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(xuint64_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_extended_content_data,0,sizeof(xuint64_t));

    p_data->metadata_property_type = API_MDM_METADATA_CONTENT_ID_EXPIRY;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    mdm_64value.msb = xuint64_t_high((const xuint64_t *)p_data->request_data_ptr.p_extended_content_data);
    mdm_64value.lsb = xuint64_t_low((const xuint64_t *)p_data->request_data_ptr.p_extended_content_data);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nCONTENT_ID_EXPIRY:[0x%X 0x%X]\n",
                        mdm_64value.msb,mdm_64value.lsb));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(mdm_64value.lsb,MDM_TEST_CMDC_CONTENT_ID_EXPIRY);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveSeriesIdExpiry
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveSeriesIdExpiry(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;
    API_MDM_64BIT_UINT                  mdm_64value;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveSeriesIdExpiry");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_SERIES_ID_EXPIRY;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE DATA ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_SERIES_ID_EXPIRY,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(xuint64_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_extended_content_data,0,sizeof(xuint64_t));

    p_data->metadata_property_type = API_MDM_METADATA_SERIES_ID_EXPIRY;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* start_index: Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    mdm_64value.msb = xuint64_t_high((const xuint64_t *)p_data->request_data_ptr.p_extended_content_data);
    mdm_64value.lsb = xuint64_t_low((const xuint64_t *)p_data->request_data_ptr.p_extended_content_data);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nSERIES_ID_EXPIRY:[0x%X 0x%X]\n",
                        mdm_64value.msb,mdm_64value.lsb));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(mdm_64value.lsb,MDM_TEST_CMDC_SERIES_ID_EXPIRY);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_extended_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_extended_content_data);
        p_data->request_data_ptr.p_extended_content_data = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveCreditList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveCreditList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string1 = NULL;
    char *                              temp_sys_string2 = NULL;
    char *                              temp_sys_string3 = NULL;
    char *                              temp_sys_string4 = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    API_MDM_64BIT_UINT                  mdm_64value;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveCreditList");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CREDITLIST;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_CREDITLIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_CREDIT),
                (void **) &p_data->request_data_ptr.p_credit);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_credit, 0, sizeof(API_MDM_CREDIT));

    p_data->metadata_property_type = API_MDM_METADATA_CREDITLIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_credit->person_title,
                (uint8_t **)&temp_sys_string1);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_credit->person_given_name,
                (uint8_t **)&temp_sys_string2);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_credit->person_family_name,
                (uint8_t **)&temp_sys_string3);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_credit->organisation,
                (uint8_t **)&temp_sys_string4);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]\n->CREDIT_CLASSIFICATION:[0x%X]"
        "\n->PERSONAL_TITLE:[%s]\n->PERSONAL_GIVEN_NAME:[%s]"
        "\n->PERSONAL_FAMILY_NAME:[%s]\n->ORGANISATION:[%s]",
        p_data->request_data_ptr.p_credit->self_handle,
        p_data->request_data_ptr.p_credit->classification,
        temp_sys_string1,
        temp_sys_string2,
        temp_sys_string3,
        temp_sys_string4));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_credit->self_handle, g_cmdc_response_handle);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_credit->classification, API_MDM_CREDIT_TYPE_DIRECTOR);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string1, MDM_TEST_CMDC_CREDIT_PERSONAL_TITLE)), 0);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string2, MDM_TEST_CMDC_CREDIT_PERSONAL_GIVEN_NAME)), 0);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string3, MDM_TEST_CMDC_CREDIT_PERSONAL_FAMILY_NAME)), 0);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string4, MDM_TEST_CMDC_CREDIT_ORGANISATION)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string1);
    temp_sys_string1 = NULL;

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string2);
    temp_sys_string2 = NULL;

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string3);
    temp_sys_string3 = NULL;

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string4);
    temp_sys_string4 = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_credit)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_credit);
        p_data->request_data_ptr.p_credit = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}

/******************************************************************************
 *  Function Name : test_CMDC_RetrieveForGenreInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveForGenreInfo(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveForGenreInfo");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_GENRE_LIST;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_GENRE_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_CONTENT_GENRE_DETAILS),
                (void **) &p_data->request_data_ptr.p_content_genre);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_GENRE_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->GENRE:[0x%X],\n->SUB_GENRE:[0x%X]\n",
        p_data->request_data_ptr.p_content_genre->genre,
        p_data->request_data_ptr.p_content_genre->sub_genre));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_genre->genre, MDM_TEST_CMDC_GENRE);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_genre->sub_genre, MDM_TEST_CMDC_SUB_GENRE);

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_content_genre)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_content_genre);
        p_data->request_data_ptr.p_content_genre = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveRelatedMaterialList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveRelatedMaterialList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveRelatedMaterialList");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_RELATED_MATERIAL_LIST;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_RELATED_MATERIAL_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_RELATED_MATERIAL_DETAILS),
                (void **) &p_data->request_data_ptr.p_material);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_material, 0, sizeof(API_MDM_RELATED_MATERIAL_DETAILS));

    p_data->metadata_property_type = API_MDM_METADATA_RELATED_MATERIAL_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]\n->CONTENT_IDENTIFIER:[%s]"
        "\n->CLASSIFICATION_TYPE:[0x%X]\n->CONTENT_TYPE:[0x%X]",
        p_data->request_data_ptr.p_material->self_handle,
        p_data->request_data_ptr.p_material->content_identifier,
        p_data->request_data_ptr.p_material->classification_type,
        p_data->request_data_ptr.p_material->content_type));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_material->self_handle, g_cmdc_response_handle);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_material->classification_type, API_MDM_CREDIT_TYPE_DIRECTOR);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_material->content_type, API_MDM_CREDIT_TYPE_DIRECTOR);

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_credit)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_credit);
        p_data->request_data_ptr.p_credit = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveContentInstanceDelivery
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveContentInstanceDelivery(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    uint32_t                            loop_index = 0;
    bool                                b_url_acquired = false;
    char *                              temp_sys_string1 = NULL;
    char *                              temp_sys_string2 = NULL;
    char *                              temp_sys_string3 = NULL;
    char *                              temp_sys_string4 = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    API_MDM_64BIT_UINT                  mdm_64value;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveContentInstanceDelivery");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE SYNOPSIS ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                (sizeof(API_MDM_DATA) * p_num_objects),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    for(loop_index = 0;
        loop_index < p_num_objects;
        loop_index++)
        {
            mdm_status = MDM_CTRL_AllocateMemory(
                        sizeof(API_MDM_CONTENT_INSTANCE_DELIVERY),
                        (void **) &p_data[loop_index].request_data_ptr.p_content_instance);
                CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);
        }

    memset(p_data->request_data_ptr.p_content_instance,
           0,
           sizeof(API_MDM_CONTENT_INSTANCE_DELIVERY) * p_num_objects);


    p_data->metadata_property_type = API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    for(loop_index = 0;
        loop_index < p_num_objects;
        loop_index++)
        {
            /* Parse URL System String */
            mdm_status = MDM_Utils_DecodeSystemString(
                        p_data[loop_index].request_data_ptr.p_content_instance->uri,
                        (uint8_t **)&temp_sys_string1);
            CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

            /* Parse DRM_PRICE System String */
            mdm_status = MDM_Utils_DecodeSystemString(
                        p_data[loop_index].request_data_ptr.p_content_instance->physical_content_id,
                        (uint8_t **)&temp_sys_string2);
            CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

            /* Parse DRM_PRICE System String */
            mdm_status = MDM_Utils_DecodeSystemString(
                        p_data[loop_index].request_data_ptr.p_content_instance->keyfileurl,
                        (uint8_t **)&temp_sys_string3);
            CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);
#if 0
            /* Parse DRM_PRICE System String */
            mdm_status = MDM_Utils_DecodeSystemString(
                        p_data[loop_index].request_data_ptr.p_content_instance->drm_token,
                        (uint8_t **)&temp_sys_string4);
            CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);
#endif

            mdm_64value.msb = xuint64_t_high((const xuint64_t *)&(p_data[loop_index].request_data_ptr.p_content_instance->file_size));
            mdm_64value.lsb = xuint64_t_low((const xuint64_t *)&(p_data[loop_index].request_data_ptr.p_content_instance->file_size));

            /********************** Vaidate Data ********************/

            MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]\n->INSTANCE_IDENTIFIER[%s]"
                            "\n->URL:[%s]\n->PHYSICAL_CONTENT_ID[%s]"
                            "\n->KEY_FILE_URL:[%s]\n->DELIVERY_TYPE[0x%X]"
                            "\n->FILE_SIZE:[0x%X 0x%X]\n->DRM_TOKEN[%s]\n->DRM_FREE[0x%X]\n",
                            p_data[loop_index].request_data_ptr.p_content_instance->self_handle,
                            p_data[loop_index].request_data_ptr.p_content_instance->instance_identifier,
                            temp_sys_string1,
                            temp_sys_string2,
                            temp_sys_string3,
                            p_data[loop_index].request_data_ptr.p_content_instance->deliverytype,
                            mdm_64value.msb, mdm_64value.lsb,
                            temp_sys_string4,
                            p_data[loop_index].request_data_ptr.p_content_instance->drm_free));

            /* Varify Retrieved Values */
            CU_ASSERT_EQUAL(p_data[loop_index].request_data_ptr.p_content_instance->self_handle, g_cmdc_response_handle);

            CU_ASSERT_EQUAL(p_data[loop_index].request_data_ptr.p_content_instance->deliverytype, API_MDM_CONTENT_DELIVERY_TYPE_VODRTSP);

//            CU_ASSERT_EQUAL(p_data[loop_index].request_data_ptr.p_content_instance->drm_free, true);

            CU_ASSERT_EQUAL(mdm_64value.lsb, MDM_TEST_CMDC_DELIVERY_FILE_SIZE);

            CU_ASSERT_EQUAL((strcmp(temp_sys_string1, MDM_TEST_CMDC_DELIVERY_URL)), 0);

            CU_ASSERT_EQUAL((strcmp(temp_sys_string2, MDM_TEST_CMDC_DELIVERY_PHYSICAL_CONTENT_ID)), 0);

            CU_ASSERT_EQUAL((strcmp(temp_sys_string3, MDM_TEST_CMDC_DELIVERY_KEY_FILE_URL)), 0);

//            CU_ASSERT_EQUAL((strcmp(temp_sys_string4, MDM_TEST_CMDC_DELIVERY_DRM_TOKEN)), 0);

            /* Free the memory allocated for System String */
            (void)MDM_CTRL_FreeMemory((void *)temp_sys_string1);
            temp_sys_string1 = NULL;

            /* Free the memory allocated for System String */
            (void)MDM_CTRL_FreeMemory((void *)temp_sys_string2);
            temp_sys_string2 = NULL;

            /* Free the memory allocated for System String */
            (void)MDM_CTRL_FreeMemory((void *)temp_sys_string3);
            temp_sys_string3 = NULL;

            /* Free the memory allocated for System String */
//            (void)MDM_CTRL_FreeMemory((void *)temp_sys_string4);
//            temp_sys_string4 = NULL;


            b_url_acquired = true;
        }

    CU_ASSERT_EQUAL(b_url_acquired, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_content_instance)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_content_instance);
        p_data->request_data_ptr.p_content_instance = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveBaseOffer
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveBaseOffer(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveBaseOffer");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_BASE_OFFER;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

/********************** RETRIEVE SYNOPSIS ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_BASE_OFFER,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                (sizeof(API_MDM_DATA) * p_num_objects),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_BASE_OFFER),
                (void **) &p_data->request_data_ptr.p_offer_list);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_offer_list, 0, sizeof(API_MDM_BASE_OFFER));

    p_data->metadata_property_type = API_MDM_METADATA_BASE_OFFER;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

        /* Parse URL System String */
        mdm_status = MDM_Utils_DecodeSystemString(
                    p_data->request_data_ptr.p_offer_list->offer_description,
                    (uint8_t **)&temp_sys_string);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

        /********************** Vaidate Data ********************/

        MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE: [0x%X]\n->OFFER_DES: [%s]"
                        "\n->OFFERID: [0x%X]\n->START_DATE)TME: [0x%X]"
                        "\n->EXPIRY_DATE_TIME: [0x%X]\n->PLANNER_RETENTION: [0x%X]\n",
                        p_data->request_data_ptr.p_offer_list->self_handle,
                        temp_sys_string,
                        p_data->request_data_ptr.p_offer_list->offer_id,
                        p_data->request_data_ptr.p_offer_list->start_date_time,
                        p_data->request_data_ptr.p_offer_list->expiry_date_time,
                        p_data->request_data_ptr.p_offer_list->planner_retention));

        /* Varify Retrieved Values */
        CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_list->self_handle, g_cmdc_response_handle);

        CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_OFFER_DESCRIPTION)), 0);

        CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_list->offer_id, MDM_TEST_CMDC_OFFER_I_ID);

        CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_list->start_date_time, MDM_TEST_CMDC_OFFER_SYSTIME_START_DATETIME);

        CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_list->expiry_date_time, MDM_TEST_CMDC_OFFER_SYSTIME_EXPIRY_DATETIME);

        CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_list->planner_retention, MDM_TEST_CMDC_OFFER_I_PLANNER_RETENTION_DAYS);

        /* Free the memory allocated for System String */
        (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_content_instance)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_content_instance);
        p_data->request_data_ptr.p_content_instance = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveBaseClassification
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveBaseClassification(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string1 = NULL;
    char *                              temp_sys_string2 = NULL;
    char *                              temp_sys_string3 = NULL;
    char *                              temp_sys_string4 = NULL;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveBaseClassification");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_BASE_CLASSIFICATION;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_BASE_CLASSIFICATION,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_BASE_CLASSIFICATION),
                (void **) &p_data->request_data_ptr.p_classification_details);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_classification_details, 0, sizeof(API_MDM_BASE_CLASSIFICATION));

    p_data->metadata_property_type = API_MDM_METADATA_BASE_CLASSIFICATION;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_classification_details->classification_name,
                (uint8_t **)&temp_sys_string1);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_classification_details->classification_key,
                (uint8_t **)&temp_sys_string2);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_classification_details->short_name,
                (uint8_t **)&temp_sys_string3);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_classification_details->recommend_attributes,
                (uint8_t **)&temp_sys_string4);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]\n->CLASSIFICATION_NAME:[%s]"
        "\n->CLASSIFICATION_KEY:[%s]\n->SHORT_NAME:[%s]"
        "\n->RECOMMENDATION_ATTRI:[%s]\n->CLASSIFICATION_TYPE:[0x%X]"
        "\n->PARENTAL_RATING_SCM:[0x%X]\n->PARENTAL_RATING:[0x%X]"
        "\n->PARENTAL_RATING_ADD:[0x%X]\n->IS_ADULT:[0x%X]"
        "\n->HIDDEN:[0x%X]\n->DEFAULT_PEER_CLASS:[0x%X]",
        p_data->request_data_ptr.p_classification_details->self_handle,
        temp_sys_string1,
        temp_sys_string2,
        temp_sys_string3,
        temp_sys_string4,
        p_data->request_data_ptr.p_classification_details->classification_type,
        p_data->request_data_ptr.p_classification_details->parental_rating_info.parental_rating_scheme,
        p_data->request_data_ptr.p_classification_details->parental_rating_info.parental_rating,
        p_data->request_data_ptr.p_classification_details->parental_rating_info.parental_rating_advisories,
        p_data->request_data_ptr.p_classification_details->is_adult,
        p_data->request_data_ptr.p_classification_details->hidden,
        p_data->request_data_ptr.p_classification_details->default_peer_classification));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_classification_details->self_handle, g_cmdc_response_handle);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string1, MDM_TEST_CMDC_CLASSIFICATION_NAME)), 0);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string2, MDM_TEST_CMDC_CLASSIFICATION_KEY)), 0);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string3, MDM_TEST_CMDC_SHORT_NAME)), 0);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string4, MDM_TEST_CMDC_RECOMMENDATION_ATTRI)), 0);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_classification_details->classification_type, API_MDM_CLASSIFCATION_TYPE_BUTTON);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_classification_details->parental_rating_info.parental_rating_scheme, API_MDM_PARENTAL_RATING_SCHEME_MPAA);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_classification_details->parental_rating_info.parental_rating, MDM_TEST_CMDC_CLASSIFICATION_PARENTAL_RATING);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_classification_details->parental_rating_info.parental_rating_advisories, MDM_TEST_CMDC_CLASSIFICATION_PARENTAL_RATING_ADD);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_classification_details->is_adult, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_classification_details->hidden, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_classification_details->default_peer_classification, true);


    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string1);
    temp_sys_string1 = NULL;

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string2);
    temp_sys_string2 = NULL;

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string3);
    temp_sys_string3 = NULL;

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string4);
    temp_sys_string4 = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_credit)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_credit);
        p_data->request_data_ptr.p_credit = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_RetrieveOfferDRMFlags
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveOfferDRMFlags(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    API_MDM_64BIT_UINT                  mdm_64value;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveOfferDRMFlags");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_OFFER_DRM_FLAGS;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_OFFER_DRM_FLAGS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_OFFER_DRM_FLAGS),
                (void **) &p_data->request_data_ptr.p_offer_drm_flags);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_offer_drm_flags, 0, sizeof(API_MDM_OFFER_DRM_FLAGS));

    p_data->metadata_property_type = API_MDM_METADATA_OFFER_DRM_FLAGS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_64value.msb = xuint64_t_high((const xuint64_t *)&(p_data->request_data_ptr.p_offer_drm_flags->price));
    mdm_64value.lsb = xuint64_t_low((const xuint64_t *)&(p_data->request_data_ptr.p_offer_drm_flags->price));

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_offer_drm_flags->currency_symbol,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]"
        "\n->PRICE:[0x%X 0x%X]\n->CURRENCY_SYMBOL:[%s]"
        "\n->RENTAL_DURATION:[0x%X]\n->IS_IPPV:[0x%X]"
        "\n->IS_OPPV:[0x%X]\n->IS_SUBSCRIPTION:[0x%X]"
        "\n->IS_DRMFREE:[0x%X]\n->HAS_FECM:[0x%X]"
        "\n->IS_ISU:[0x%X]\n->IS_BUNDLE:[0x%X]\n",
        p_data->request_data_ptr.p_offer_drm_flags->self_handle,
        mdm_64value.msb, mdm_64value.lsb,
        temp_sys_string,
        p_data->request_data_ptr.p_offer_drm_flags->rental_duration,
        p_data->request_data_ptr.p_offer_drm_flags->is_ippv,
        p_data->request_data_ptr.p_offer_drm_flags->is_oppv,
        p_data->request_data_ptr.p_offer_drm_flags->is_drmFree,
        p_data->request_data_ptr.p_offer_drm_flags->has_fecm,
        p_data->request_data_ptr.p_offer_drm_flags->isISU,
        p_data->request_data_ptr.p_offer_drm_flags->is_bundle));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->self_handle, g_cmdc_response_handle);

    CU_ASSERT_EQUAL(mdm_64value.lsb, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRI_CURRENCY_SYMBOL)), 0);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->rental_duration, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRI_RENTAL_DURATION);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_ippv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_oppv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_subscription, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_drmFree, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->has_fecm, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->isISU, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_bundle, true);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_offer_drm_flags)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_offer_drm_flags);
        p_data->request_data_ptr.p_offer_drm_flags = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_CMDC_ConfigureFilterTwice
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_ConfigureFilterTwice(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    API_MDM_64BIT_UINT                  mdm_64value;

    MDM_DECLARE_FUNCTION("test_CMDC_ConfigureFilterTwice");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_OFFER_DRM_FLAGS;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_OFFER_DRM_FLAGS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_OFFER_DRM_FLAGS),
                (void **) &p_data->request_data_ptr.p_offer_drm_flags);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_offer_drm_flags, 0, sizeof(API_MDM_OFFER_DRM_FLAGS));

    p_data->metadata_property_type = API_MDM_METADATA_OFFER_DRM_FLAGS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_64value.msb = xuint64_t_high((const xuint64_t *)&(p_data->request_data_ptr.p_offer_drm_flags->price));
    mdm_64value.lsb = xuint64_t_low((const xuint64_t *)&(p_data->request_data_ptr.p_offer_drm_flags->price));

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_offer_drm_flags->currency_symbol,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]"
        "\n->PRICE:[0x%X 0x%X]\n->CURRENCY_SYMBOL:[%s]"
        "\n->RENTAL_DURATION:[0x%X]\n->IS_IPPV:[0x%X]"
        "\n->IS_OPPV:[0x%X]\n->IS_SUBSCRIPTION:[0x%X]"
        "\n->IS_DRMFREE:[0x%X]\n->HAS_FECM:[0x%X]"
        "\n->IS_ISU:[0x%X]\n->IS_BUNDLE:[0x%X]\n",
        p_data->request_data_ptr.p_offer_drm_flags->self_handle,
        mdm_64value.msb, mdm_64value.lsb,
        temp_sys_string,
        p_data->request_data_ptr.p_offer_drm_flags->rental_duration,
        p_data->request_data_ptr.p_offer_drm_flags->is_ippv,
        p_data->request_data_ptr.p_offer_drm_flags->is_oppv,
        p_data->request_data_ptr.p_offer_drm_flags->is_drmFree,
        p_data->request_data_ptr.p_offer_drm_flags->has_fecm,
        p_data->request_data_ptr.p_offer_drm_flags->isISU,
        p_data->request_data_ptr.p_offer_drm_flags->is_bundle));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->self_handle, g_cmdc_response_handle);

    CU_ASSERT_EQUAL(mdm_64value.lsb, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRI_CURRENCY_SYMBOL)), 0);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->rental_duration, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRI_RENTAL_DURATION);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_ippv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_oppv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_subscription, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_drmFree, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->has_fecm, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->isISU, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_bundle, true);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_offer_drm_flags)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_offer_drm_flags);
        p_data->request_data_ptr.p_offer_drm_flags = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}

/******************************************************************************
 *  Function Name : test_CMDC_ConfigureSortTwice
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_ConfigureSortTwice(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    API_MDM_64BIT_UINT                  mdm_64value;
    API_MDM_SORT_CONFIG_PARAMS          sort_param = {0};

    MDM_DECLARE_FUNCTION("test_CMDC_ConfigureSortTwice");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_OFFER_DRM_FLAGS;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    sort_param.sort_type = API_MDM_SORT_TYPE_PRIORITY;
    sort_param.sort_order = API_MDM_SORT_ORDER_ASCENDING;
    sort_param.sort_config_info.type = API_MDM_SET_TYPE_CLEAR;

    mdm_status = APIMdmConfigureSortParams(request_handle,
                                          1,
                                          &sort_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmConfigureSortParams(request_handle,
                                          1,
                                          &sort_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_OFFER_DRM_FLAGS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_OFFER_DRM_FLAGS),
                (void **) &p_data->request_data_ptr.p_offer_drm_flags);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_offer_drm_flags, 0, sizeof(API_MDM_OFFER_DRM_FLAGS));

    p_data->metadata_property_type = API_MDM_METADATA_OFFER_DRM_FLAGS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_64value.msb = xuint64_t_high((const xuint64_t *)&(p_data->request_data_ptr.p_offer_drm_flags->price));
    mdm_64value.lsb = xuint64_t_low((const xuint64_t *)&(p_data->request_data_ptr.p_offer_drm_flags->price));

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_offer_drm_flags->currency_symbol,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]"
        "\n->PRICE:[0x%X 0x%X]\n->CURRENCY_SYMBOL:[%s]"
        "\n->RENTAL_DURATION:[0x%X]\n->IS_IPPV:[0x%X]"
        "\n->IS_OPPV:[0x%X]\n->IS_SUBSCRIPTION:[0x%X]"
        "\n->IS_DRMFREE:[0x%X]\n->HAS_FECM:[0x%X]"
        "\n->IS_ISU:[0x%X]\n->IS_BUNDLE:[0x%X]\n",
        p_data->request_data_ptr.p_offer_drm_flags->self_handle,
        mdm_64value.msb, mdm_64value.lsb,
        temp_sys_string,
        p_data->request_data_ptr.p_offer_drm_flags->rental_duration,
        p_data->request_data_ptr.p_offer_drm_flags->is_ippv,
        p_data->request_data_ptr.p_offer_drm_flags->is_oppv,
        p_data->request_data_ptr.p_offer_drm_flags->is_drmFree,
        p_data->request_data_ptr.p_offer_drm_flags->has_fecm,
        p_data->request_data_ptr.p_offer_drm_flags->isISU,
        p_data->request_data_ptr.p_offer_drm_flags->is_bundle));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->self_handle, g_cmdc_response_handle);

    CU_ASSERT_EQUAL(mdm_64value.lsb, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRI_CURRENCY_SYMBOL)), 0);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->rental_duration, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRI_RENTAL_DURATION);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_ippv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_oppv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_subscription, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_drmFree, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->has_fecm, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->isISU, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_bundle, true);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_offer_drm_flags)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_offer_drm_flags);
        p_data->request_data_ptr.p_offer_drm_flags = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_CMDC_ConfigurePerformTwice
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_ConfigurePerformTwice(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    API_MDM_64BIT_UINT                  mdm_64value;
    API_MDM_SORT_CONFIG_PARAMS          sort_param = {0};

    MDM_DECLARE_FUNCTION("test_CMDC_ConfigurePerformTwice");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_OFFER_DRM_FLAGS;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    sort_param.sort_type = API_MDM_SORT_TYPE_PRIORITY;
    sort_param.sort_order = API_MDM_SORT_ORDER_ASCENDING;
    sort_param.sort_config_info.type = API_MDM_SET_TYPE_CLEAR;

    mdm_status = APIMdmConfigureSortParams(request_handle,
                                          1,
                                          &sort_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmConfigureSortParams(request_handle,
                                          1,
                                          &sort_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();


    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_OFFER_DRM_FLAGS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_OFFER_DRM_FLAGS),
                (void **) &p_data->request_data_ptr.p_offer_drm_flags);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_offer_drm_flags, 0, sizeof(API_MDM_OFFER_DRM_FLAGS));

    p_data->metadata_property_type = API_MDM_METADATA_OFFER_DRM_FLAGS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_64value.msb = xuint64_t_high((const xuint64_t *)&(p_data->request_data_ptr.p_offer_drm_flags->price));
    mdm_64value.lsb = xuint64_t_low((const xuint64_t *)&(p_data->request_data_ptr.p_offer_drm_flags->price));

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_offer_drm_flags->currency_symbol,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]"
        "\n->PRICE:[0x%X 0x%X]\n->CURRENCY_SYMBOL:[%s]"
        "\n->RENTAL_DURATION:[0x%X]\n->IS_IPPV:[0x%X]"
        "\n->IS_OPPV:[0x%X]\n->IS_SUBSCRIPTION:[0x%X]"
        "\n->IS_DRMFREE:[0x%X]\n->HAS_FECM:[0x%X]"
        "\n->IS_ISU:[0x%X]\n->IS_BUNDLE:[0x%X]\n",
        p_data->request_data_ptr.p_offer_drm_flags->self_handle,
        mdm_64value.msb, mdm_64value.lsb,
        temp_sys_string,
        p_data->request_data_ptr.p_offer_drm_flags->rental_duration,
        p_data->request_data_ptr.p_offer_drm_flags->is_ippv,
        p_data->request_data_ptr.p_offer_drm_flags->is_oppv,
        p_data->request_data_ptr.p_offer_drm_flags->is_drmFree,
        p_data->request_data_ptr.p_offer_drm_flags->has_fecm,
        p_data->request_data_ptr.p_offer_drm_flags->isISU,
        p_data->request_data_ptr.p_offer_drm_flags->is_bundle));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->self_handle, g_cmdc_response_handle);

    CU_ASSERT_EQUAL(mdm_64value.lsb, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRI_CURRENCY_SYMBOL)), 0);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->rental_duration, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRI_RENTAL_DURATION);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_ippv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_oppv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_subscription, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_drmFree, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->has_fecm, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->isISU, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_bundle, true);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_offer_drm_flags)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_offer_drm_flags);
        p_data->request_data_ptr.p_offer_drm_flags = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_ConfigureRequestTwice
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_ConfigureRequestTwice(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    API_MDM_64BIT_UINT                  mdm_64value;
    API_MDM_SORT_CONFIG_PARAMS          sort_param = {0};

    MDM_DECLARE_FUNCTION("test_CMDC_ConfigureRequestTwice");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_OFFER_DRM_FLAGS;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    sort_param.sort_type = API_MDM_SORT_TYPE_PRIORITY;
    sort_param.sort_order = API_MDM_SORT_ORDER_ASCENDING;
    sort_param.sort_config_info.type = API_MDM_SET_TYPE_CLEAR;

    mdm_status = APIMdmConfigureSortParams(request_handle,
                                          1,
                                          &sort_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();


    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_OFFER_DRM_FLAGS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_OFFER_DRM_FLAGS),
                (void **) &p_data->request_data_ptr.p_offer_drm_flags);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_offer_drm_flags, 0, sizeof(API_MDM_OFFER_DRM_FLAGS));

    p_data->metadata_property_type = API_MDM_METADATA_OFFER_DRM_FLAGS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_64value.msb = xuint64_t_high((const xuint64_t *)&(p_data->request_data_ptr.p_offer_drm_flags->price));
    mdm_64value.lsb = xuint64_t_low((const xuint64_t *)&(p_data->request_data_ptr.p_offer_drm_flags->price));

    /* Parse DRM_PRICE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_offer_drm_flags->currency_symbol,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]"
        "\n->PRICE:[0x%X 0x%X]\n->CURRENCY_SYMBOL:[%s]"
        "\n->RENTAL_DURATION:[0x%X]\n->IS_IPPV:[0x%X]"
        "\n->IS_OPPV:[0x%X]\n->IS_SUBSCRIPTION:[0x%X]"
        "\n->IS_DRMFREE:[0x%X]\n->HAS_FECM:[0x%X]"
        "\n->IS_ISU:[0x%X]\n->IS_BUNDLE:[0x%X]\n",
        p_data->request_data_ptr.p_offer_drm_flags->self_handle,
        mdm_64value.msb, mdm_64value.lsb,
        temp_sys_string,
        p_data->request_data_ptr.p_offer_drm_flags->rental_duration,
        p_data->request_data_ptr.p_offer_drm_flags->is_ippv,
        p_data->request_data_ptr.p_offer_drm_flags->is_oppv,
        p_data->request_data_ptr.p_offer_drm_flags->is_drmFree,
        p_data->request_data_ptr.p_offer_drm_flags->has_fecm,
        p_data->request_data_ptr.p_offer_drm_flags->isISU,
        p_data->request_data_ptr.p_offer_drm_flags->is_bundle));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->self_handle, g_cmdc_response_handle);

    CU_ASSERT_EQUAL(mdm_64value.lsb, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRI_CURRENCY_SYMBOL)), 0);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->rental_duration, MDM_TEST_CMDC_OFFER_NDS_DRM_ATTRI_RENTAL_DURATION);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_ippv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_oppv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_subscription, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_drmFree, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->has_fecm, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->isISU, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_offer_drm_flags->is_bundle, true);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_offer_drm_flags)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_offer_drm_flags);
        p_data->request_data_ptr.p_offer_drm_flags = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_CMDC_TwoParallelRequest
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_TwoParallelRequest(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle1;
    API_MDM_Request_Handle              request_handle2;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;
    uint32_t                            cmdc_response_handle1 = 0;
    uint32_t                            cmdc_response_handle2 = 0;

    MDM_DECLARE_FUNCTION("test_CMDC_TwoParallelRequest");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_GENRE_LIST;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle1));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle2));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle1,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmConfigureRequest(request_handle2,
                                         &config_param);
     CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle1,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmConfigureFilterParams(request_handle2,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    cmdc_response_handle1 = g_cmdc_response_handle;

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                cmdc_response_handle1,
                                API_MDM_METADATA_GENRE_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_CONTENT_GENRE_DETAILS),
                (void **) &p_data->request_data_ptr.p_content_genre);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_GENRE_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&cmdc_response_handle1,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->GENRE:[0x%X],\n->SUB_GENRE:[0x%X]\n",
        p_data->request_data_ptr.p_content_genre->genre,
        p_data->request_data_ptr.p_content_genre->sub_genre));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_genre->genre, MDM_TEST_CMDC_GENRE);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_genre->sub_genre, MDM_TEST_CMDC_SUB_GENRE);

    mdm_status = APIMdmPerformRequest(request_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    cmdc_response_handle2 = g_cmdc_response_handle;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(cmdc_response_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(cmdc_response_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_content_genre)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_content_genre);
        p_data->request_data_ptr.p_content_genre = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}




/******************************************************************************
 *  Function Name : test_CMDC_OneMetaDataHandleTwoRequestHandlePerform
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_OneMetaDataHandleTwoRequestHandlePerform(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle1;
    API_MDM_Request_Handle              request_handle1;
    API_MDM_Request_Handle              request_handle2;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            num_filters = 0;

    MDM_DECLARE_FUNCTION("test_CMDC_OneMetaDataHandleTwoRequestHandlePerform");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_BASE_CONTENT_DATA;

    /* Create MetaDatRequest */
    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle1));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle1));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle2));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle1,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle1,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request */
    mdm_status  = APIMdmDestroyRequest(request_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle2,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle2,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request */
    mdm_status  = APIMdmDestroyRequest(request_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MOCK_CMDC_GetFilterParam
 *****************************************************************************/
 /*!
 *  \brief     Format: PEM:UDN_str##object_id
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MOCK_CMDC_GetFilterParams(
                    API_MDM_FILTER_CONFIG_PARAMS *      filter_params)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    SYSTEMLOCATOR_Handle                sys_locator_hdl;
    SYSTEMLANG_ISO639                   language;
    API_MDM_DATA  *                     p_data = NULL;
    char *                              temp_sys_string = NULL;

    filter_params[0].filter_type                        = API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER;
    filter_params[0].config_info.type                   = API_MDM_SET_TYPE_SET;
    filter_params[0].config_info.num_of_values          = 1;
    filter_params[0].config_info.p_config_value         = (void *)g_cmdc_content_id_str;

    /* Language filter */
    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    filter_params[1].filter_type                            = API_MDM_FILTER_TYPE_LANGUAGE;
    filter_params[1].config_info.type                       = API_MDM_SET_TYPE_SET;
    filter_params[1].config_info.num_of_values              = 1;
    filter_params[1].config_info.p_config_value             = (void *)&language;
}


/******************************************************************************
 * Function Name : Test_CMDC_Appl_ResponseCallback
 *
 * Description   : return callback reponse
 *
 * Param         :
 *
 *
 * Return        :
 *
 *****************************************************************************/
void Test_CMDC_Appl_ResponseCallback(API_MDM_NOTIFY_RESPONSE *response)
{

    MDM_DECLARE_FUNCTION("Test_CMDC_Appl_ResponseCallback");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("response:[0x%X]------ Entry", response));

    if(response != NULL)
    {
        MDM_LOG_INFO1(("\n->request_handle:[0x%X],\n->response_handle:[0x%X],\n->error_response:[0x%X],\n->[API_MDM_STATUS_OK][status]:[0x%X][0x%X],\n->user_tag:[%d]\n",
            response->request_handle,
            response->response_handle,
            response->error_response,
            API_MDM_STATUS_OK,
            response->status,
            response->user_tag));

        if(!g_cmdc_invalid_response)
        {
            CU_ASSERT_EQUAL(response->user_tag, MDM_CMDC_USER_TAG);
        }

        g_cmdc_response_handle = response->response_handle;


        /* check for the error responce,
         * if (error_responce == NULL), then no error has occured
         * else error has occured
         */
        if((response->error_response == NULL) &&
            (response->status == API_MDM_STATUS_OK))
        {
            /* working case */
        }
        else
        {
            /* error case */
            if(response->error_response != NULL)
            {
                MDM_LOG_INFO1(("!!!!! error in response, error_id:[%d]",
                    response->error_response->error_id));
            }
            MDM_LOG_INFO1(("!!!!! wrong response status:[0x%X]",
                response->status));
        }
    }
    else
    {
        MDM_LOG_INFO1(("!!!!! error - response == NULL"));
    }

    MDM_LOG_INFO1(("------ Exit"));
}

/******************************************************************************
 *  Function Name : test_CMDC_RetrieveOfferLastBuy
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_CMDC_RetrieveOfferLastBuy(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    API_MDM_DATA  *                     p_data = NULL;
    SYSTEMTIME_TIMEDATE                 lastbuy_duration = 0;

    MDM_DECLARE_FUNCTION("test_CMDC_RetrieveOfferLastBuy");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_OFFER_LASTBUY_DATETIME;

    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_CMDC;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_CMDC_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_CMDC_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_CMDC_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_TEST_CMDC_Callback();

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_cmdc_response_handle,
                                API_MDM_METADATA_OFFER_LASTBUY_DATETIME,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 1);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->request_data_ptr.p_extended_content_data = &lastbuy_duration;

    p_data->metadata_property_type = API_MDM_METADATA_OFFER_LASTBUY_DATETIME;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_cmdc_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    CU_ASSERT_EQUAL(lastbuy_duration, MDM_TEST_CMDC_OFFER_LASTBUY_DATETIME);

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_cmdc_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}

