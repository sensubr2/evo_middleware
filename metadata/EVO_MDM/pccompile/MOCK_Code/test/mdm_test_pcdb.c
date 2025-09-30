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
*  File Name            : mdm_test_pcdb.c
*  Author               : Mahind PG
*  Originated           : 27/11/12
*
*  Description          : This file has actual Test Implementations for PCDB.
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
#include "xtvtypes.h"
#include "systemutil_xml.h"

/*API Include*/
#include "apitype.h"
#include "apixdbg.h"
#include "parambagtypes.h"
#include "parambagapi.h"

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
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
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
#include "mdm_utils.h"
#include "mdm_tnl_cm_client.h"
#include "mdm_mock_download.h"
#include "mdm_test_internal.h"
#include "mdm_mock_pcdb.h"

#define MDM_PCDB_USER_TAG          1234


void Test_PCDB_Appl_ResponseCallback(API_MDM_NOTIFY_RESPONSE *response);

static void MDM_MOCK_PCDB_GetFilterParams(
                    API_MDM_FILTER_CONFIG_PARAMS *      filter_params);

uint32_t    g_pcdb_response_handle;

char *      g_pcdb_content_id_str = MDM_TEST_PCDB_CONTENT_IDENTIFIER; /* Format: "PEL:PVR://programid" */

static bool     g_pcdb_invalid_response = false;

extern uint8_t *mdm_test_PCDB_Audio_list[];

extern uint8_t *mdm_test_PCDB_Sustitle_list[];

extern uint8_t *mdm_test_PCDB_CriticsReview_list[];

extern uint8_t *mdm_test_PCDB_Awards_list[];

extern uint8_t *mdm_test_PCDB_MarketingMsg_list[];

extern uint8_t *mdm_test_PCDB_Keywords_list[];

extern uint8_t *mdm_test_PCDB_Credit_Personal_Title[];

extern uint8_t *mdm_test_PCDB_Credit_Personal_Given_Title[];

extern uint8_t *mdm_test_PCDB_Credit_Personal_Family_Title[];

extern uint8_t *mdm_test_PCDB_Credit_Organisation[];


/******************************************************************************
 *  Function Name : test_PCDB_PerformBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_PerformBaseContentData(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_PerformBaseContentData");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}

/******************************************************************************
 *  Function Name : test_PCDB_CallbackBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_CallbackBaseContentData(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_CallbackBaseContentData");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_GetCountBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_GetCountBaseContentData(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_GetCountBaseContentData");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_BASE_CONTENT_DATA,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_GetSubHandlesBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_GetSubHandlesBaseContentData(void)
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


    MDM_DECLARE_FUNCTION("test_PCDB_GetSubHandlesBaseContentData");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    MDM_LOG_INFO1(("g_pcdb_response_handle: 0x%X ", g_pcdb_response_handle));

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_BASE_CONTENT_DATA,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X ", p_num_objects));


    /* Cancel Request  */
    mdm_status  = APIMdmGetDataSetHandles(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_BASE_CONTENT_DATA,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                1, /* Start Index */
                                &p_num_objects,
                                metadata_sub_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("g_pcdb_response_handle: 0x%X metadata_sub_handle: 0x%X p_num_objects: 0x%X",
                    g_pcdb_response_handle, metadata_sub_handle[0], p_num_objects));

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveBaseContentData(void)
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
    char*                               value_str= "07";

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveBaseContentData");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    printf("\nRETRIEVED DATA\n->SERIES_ID:[0x%X]"
        "\n->EventID:[0x%X],\n->RATING:[0x%X]\n->SCHD_START_TIME:[0x%X]\n->SCHD_DURATION:[0x%X]"
        "\n->HD_FLAG:[0x%X]\n->FINAL_EXPIRY_DATE:[0x%X]\n->content_type:[0x%X]\n->content_source:[0x%X]"
        "\n->content_identifier:[%s]\n->channel_identifier:[%s]"
        "\n->AUDIO_TYPE:[0x%X]\n->ASPECT_RATION:[0x%X]\n->SESSION_NO:[0x%X]"
        "\n->EPISODE_NO:[0x%X]\n->PRODUCTION_YEAR:[0x%X]\n->STAR_RATING:[0x%X]\n",
        p_data->request_data_ptr.p_base_content_data->series_id,
        p_data->request_data_ptr.p_base_content_data->event_id,
        p_data->request_data_ptr.p_base_content_data->parental_rating_info.parental_rating,
        p_data->request_data_ptr.p_base_content_data->broadcast_date_time,
        p_data->request_data_ptr.p_base_content_data->duration,
        p_data->request_data_ptr.p_base_content_data->video_format,
        p_data->request_data_ptr.p_base_content_data->end_availability,
        p_data->request_data_ptr.p_base_content_data->content_type,
        p_data->request_data_ptr.p_base_content_data->content_source,
        p_data->request_data_ptr.p_base_content_data->content_identifier,
        p_data->request_data_ptr.p_base_content_data->channel_identifier,
        p_data->request_data_ptr.p_base_content_data->audio_type,
        p_data->request_data_ptr.p_base_content_data->aspect_ratio,
        p_data->request_data_ptr.p_base_content_data->season_number,
        p_data->request_data_ptr.p_base_content_data->episode_number,
        p_data->request_data_ptr.p_base_content_data->production_year,
        p_data->request_data_ptr.p_base_content_data->star_rating);

    /* Parse TITLE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_base_content_data->title,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    printf("->TITLE:[%s]\n", temp_sys_string);
    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, (char *)MDM_TEST_PCDB_TITLE)), 0);

    if(NULL != temp_sys_string)
    {
        MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }

    /* Parse PRODUCTION_LOCATION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_base_content_data->production_location,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    printf("->PRODUCTION_LOCATION:[%s]\n", temp_sys_string);
    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, (char *)MDM_TEST_PCDB_PRODUCTION_LOCATION)), 0);

    if(NULL != temp_sys_string)
    {
        MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->series_id, MDM_TEST_PCDB_SERIES_ID);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->event_id, MDM_TEST_PCDB_PROGRAM_ID);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->parental_rating_info.parental_rating, MDM_TEST_PCDB_PARENTAL_RATING);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->broadcast_date_time, MDM_TEST_PCDB_START_TIME);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->duration, MDM_TEST_PCDB_DURATION);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->video_format, API_MDM_CONTENT_VIDEO_FORMAT_HD);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->end_availability, MDM_TEST_PCDB_EXPIRATION_TIME);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->content_type, API_MDM_CONTENT_TYPE_INSTANCE);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->content_source, API_MDM_CONTENT_SOURCE_TYPE_PVR);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->audio_type, API_MDM_AUDIO_TYPE_DOLBY_DIGITAL);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->aspect_ratio, API_MDM_ASPECT_RATIO_16_9);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->season_number, MDM_TEST_PCDB_SESSION_NUMBER);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->episode_number, MDM_TEST_PCDB_EPISODE_NUMBER);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->production_year, MDM_TEST_PCDB_PRODUCTION_YEAR);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->star_rating, MDM_TEST_PCDB_STAR_RATING);


    CU_ASSERT_EQUAL((strcmp(p_data->request_data_ptr.p_base_content_data->content_identifier,
                        (char *)MDM_TEST_PCDB_CONTENT_IDENTIFIER)), 0);

    CU_ASSERT_EQUAL((strcmp(p_data->request_data_ptr.p_base_content_data->channel_identifier,
                        (char *)MDM_TEST_PCDB_CHANNEL_IDENTIFIER)), 0);

    /* Parse CHANNEL_NAME System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_base_content_data->user_nibbles,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    printf("User Nibble Value:[%s]\n", temp_sys_string);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string,value_str)), 0);

    if(NULL != temp_sys_string)
    {
        MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveRestrictedFlag
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveRestrictedFlag(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveRestrictedFlag");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_RESTRICTED_FLAG;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_RESTRICTED_FLAG,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE RESTRICTED_FLAG ********************/

    p_data->metadata_property_type = API_MDM_METADATA_RESTRICTED_FLAG;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nRESTRICTED_FLAG:[0x%X",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrievePlayingFlag
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrievePlayingFlag(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrievePlayingFlag");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_PLAYING_FLAG;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_PLAYING_FLAG,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE PLAYING_FLAG ********************/

    p_data->metadata_property_type = API_MDM_METADATA_PLAYING_FLAG;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nPLAYING_FLAG:[0x%X",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveKeepFlag
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveKeepFlag(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveKeepFlag");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_KEEP_FLAG;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_KEEP_FLAG,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE KEEP_FLAG ********************/

    p_data->metadata_property_type = API_MDM_METADATA_KEEP_FLAG;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nKEEP_FLAG:[0x%X",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveLockedFlag
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveLockedFlag(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveLockedFlag");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_LOCKED_FLAG;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_LOCKED_FLAG,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE LOCKED_FLAG ********************/

    p_data->metadata_property_type = API_MDM_METADATA_LOCKED_FLAG;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nLOCKED_FLAG:[0x%X",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveViewedFlag
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveViewedFlag(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveViewedFlag");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_VIEWED_FLAG;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_VIEWED_FLAG,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE VIEWED_FLAG ********************/

    p_data->metadata_property_type = API_MDM_METADATA_VIEWED_FLAG;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nVIEWED_FLAG:[0x%X",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrievePlayingAvailableStatus
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrievePlayingAvailableStatus(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrievePlayingAvailableStatus");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE PLAYBACK_AVAILABLE_STATUS ********************/

    p_data->metadata_property_type = API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nPLAYBACK_AVAILABLE_STATUS:[0x%X",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveIS_FULLY_ViewedFlag
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveIS_FULLY_ViewedFlag(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveIS_FULLY_ViewedFlag");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_IS_FULLY_VIEWED;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_IS_FULLY_VIEWED,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE IS_FULLY_VIEWED ********************/

    p_data->metadata_property_type = API_MDM_METADATA_IS_FULLY_VIEWED;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nIS_FULLY_VIEWED:[0x%X]",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_GetCountForGenreInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_GetCountForGenreInfo(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    API_MDM_SORT_CONFIG_PARAMS          sort_param = {0};
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;

    MDM_DECLARE_FUNCTION("test_PCDB_GetCountForGenreInfo");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    sort_param.sort_type = API_MDM_SORT_TYPE_PRIORITY;
    sort_param.sort_order = API_MDM_SORT_ORDER_ASCENDING;
    sort_param.sort_config_info.type = API_MDM_SET_TYPE_CLEAR;

    mdm_status = APIMdmConfigureSortParams(request_handle,
                                          1,
                                          &sort_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_GENRE_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_GetSubHandlesForGenreInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_GetSubHandlesForGenreInfo(void)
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
    uint32_t                            num_filters = 0;


    MDM_DECLARE_FUNCTION("test_PCDB_GetSubHandlesForGenreInfo");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    MDM_LOG_INFO1(("g_pcdb_response_handle: 0x%X ", g_pcdb_response_handle));

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_GENRE_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X ", p_num_objects));


    /* Cancel Request  */
    mdm_status  = APIMdmGetDataSetHandles(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_GENRE_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                1, /* Start Index */
                                &p_num_objects,
                                metadata_sub_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("g_pcdb_response_handle: 0x%X metadata_sub_handle: 0x%X p_num_objects: 0x%X",
                    g_pcdb_response_handle, metadata_sub_handle[0], p_num_objects));

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveForGenreInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveForGenreInfo(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveForGenreInfo");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->GENRE:[0x%X],\n->SUB_GENRE:[0x%X]\n",
        p_data->request_data_ptr.p_content_genre->genre,
        p_data->request_data_ptr.p_content_genre->sub_genre));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_genre->genre, MDM_TEST_PCDB_GENRE);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_genre->sub_genre, MDM_TEST_PCDB_SUB_GENRE);

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_GetCountForPurchaseInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_GetCountForPurchaseInfo(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_GetCountForPurchaseInfo");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_PURCHASE_INFO;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_PURCHASE_INFO,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_GetSubHandlesForPurchaseInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_GetSubHandlesForPurchaseInfo(void)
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
    uint32_t                            num_filters = 0;

    MDM_DECLARE_FUNCTION("test_PCDB_GetSubHandlesForPurchaseInfo");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_PURCHASE_INFO;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    MDM_LOG_INFO1(("g_pcdb_response_handle: 0x%X ", g_pcdb_response_handle));

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_PURCHASE_INFO,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X ", p_num_objects));


    /* Cancel Request  */
    mdm_status  = APIMdmGetDataSetHandles(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_PURCHASE_INFO,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                1, /* Start Index */
                                &p_num_objects,
                                metadata_sub_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("g_pcdb_response_handle: 0x%X metadata_sub_handle: 0x%X p_num_objects: 0x%X",
                    g_pcdb_response_handle, metadata_sub_handle[0], p_num_objects));

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveForPurchaseInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveForPurchaseInfo(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveForPurchaseInfo");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_PURCHASE_INFO;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_PURCHASE_INFO,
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
                sizeof(API_MDM_PURCHASE_INFO_DETAILS),
                (void **) &p_data->request_data_ptr.p_purchase_info);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_PURCHASE_INFO;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /* Parse PURCHASE_PACKET System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_purchase_info->purchase_packet,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->PURCHASE_PACKET:[%s],\n->PURCHASE_PACKET_VALID:[0x%X]\n",
        temp_sys_string,
        p_data->request_data_ptr.p_purchase_info->is_purchase_packet_valid));

    /* Varify Retrieved Values */
//    CU_ASSERT_EQUAL((strcmp(temp_sys_string, "PURCHASE_PACKET")), 0);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_purchase_info->is_purchase_packet_valid, true);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_purchase_info)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_purchase_info);
        p_data->request_data_ptr.p_purchase_info = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}




/******************************************************************************
 *  Function Name : test_PCDB_RetrieveForBookingType
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveForBookingType(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveForBookingType");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_BOOKING_TYPE;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_BOOKING_TYPE,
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
                sizeof(API_MDM_BOOKING_DETAILS),
                (void **) &p_data->request_data_ptr.p_booking_details);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_BOOKING_TYPE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->BOOKING_TYPE:[0x%X],\n->BASE_TYPE:[0x%X],\n->BOOKING_SOURC:[0x%X]\n",
        p_data->request_data_ptr.p_booking_details->booking_type,
        p_data->request_data_ptr.p_booking_details->base_type,
        p_data->request_data_ptr.p_booking_details->booking_source));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_booking_details->booking_type, API_MDM_BOOKING_TYPE_SOFTWARE_DOWNLOAD);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_booking_details->base_type, API_MDM_BASE_TYPE_TIMER);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_booking_details->booking_source, API_MDM_BOOKING_SOURCE_REMOTE);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_base_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_booking_details);
        p_data->request_data_ptr.p_booking_details =  NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_PCDB_RetrieveForRecordStatus
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveForRecordStatus(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveForRecordStatus");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_RECORD_STATUS;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_RECORD_STATUS,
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
                sizeof(API_MDM_RECORD_DETAILS),
                (void **) &p_data->request_data_ptr.p_record_details);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_RECORD_STATUS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->REC_STATUS:[0x%X],\n->CURRENT_STATUS:[0x%X]\n",
        p_data->request_data_ptr.p_record_details->record_status,
        p_data->request_data_ptr.p_record_details->content_status));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_record_details->record_status, API_MDM_RECORD_STATUS_FINISHED);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_record_details->content_status, API_MDM_CONTENT_STATUS_ALL);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_base_content_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_record_details);
        p_data->request_data_ptr.p_record_details = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_PCDB_RetrieveContentDRMFlags
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveContentDRMFlags(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveContentDRMFlags");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]\n->IPPV_FLAG:[0x%X]"
        "\n->OPPV_FLAG:[0x%X]\n->DRMFREE_FLAG:[0x%X]\n->SUBSCRIPTION:[0x%X]\n",
        p_data->request_data_ptr.p_content_drm_flags->self_handle,
        p_data->request_data_ptr.p_content_drm_flags->is_ippv,
        p_data->request_data_ptr.p_content_drm_flags->is_oppv,
        p_data->request_data_ptr.p_content_drm_flags->is_drmFree,
        p_data->request_data_ptr.p_content_drm_flags->is_subscription));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->self_handle, g_pcdb_response_handle);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->is_ippv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->is_oppv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->is_drmFree, false);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->is_subscription, true);

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_TwoMetaDataHandleCreateAndDestroy
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_TwoMetaDataHandleCreateAndDestroy(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle1;
    API_MDM_MetadataSet_Handle          metadata_handle2;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;

    MDM_DECLARE_FUNCTION("test_PCDB_TwoMetaDataHandleCreateAndDestroy");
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

    /* Create MetaDatRequest */
    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle2));

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_PCDB_TwoReqestHandleCreateAndDestroy
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_TwoReqestHandleCreateAndDestroy(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_Request_Handle              request_handle1;
    API_MDM_Request_Handle              request_handle2;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;

    MDM_DECLARE_FUNCTION("test_PCDB_TwoReqestHandleCreateAndDestroy");
    MDM_LOG_FN_ENTRY();

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle1));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle2));

    /* Destroy Request */
    mdm_status  = APIMdmDestroyRequest(request_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request */
    mdm_status  = APIMdmDestroyRequest(request_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_PCDB_TwoMetaDataHandleOneRequestHandleConfigure
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_TwoMetaDataHandleOneRequestHandleConfigure(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle1;
    API_MDM_MetadataSet_Handle          metadata_handle2;
    API_MDM_Request_Handle              request_handle1;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            num_filters = 0;

    MDM_DECLARE_FUNCTION("test_PCDB_TwoMetaDataHandleOneRequestHandleConfigure");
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

    /* Create MetaDatRequest */
    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle2));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle1));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle1,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle2;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle1,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request */
    mdm_status  = APIMdmDestroyRequest(request_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_PCDB_TwoMetaDataHandleOneRequestHandleConfigureCancelReuse
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_TwoMetaDataHandleOneRequestHandleConfigureCancelReuse(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle1;
    API_MDM_MetadataSet_Handle          metadata_handle2;
    API_MDM_Request_Handle              request_handle1;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;

    MDM_DECLARE_FUNCTION("test_PCDB_TwoMetaDataHandleOneRequestHandleConfigureCancelReuse");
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

    /* Create MetaDatRequest */
    mdm_status = APIMdmCreateMetaDataSet(num_metadata_items,
                                        &metadata_list[0],
                                        num_strings,
                                        NULL,
                                        &metadata_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle2));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle1));

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle1,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle2;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle1,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request */
    mdm_status  = APIMdmDestroyRequest(request_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle2);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_PCDB_OneMetaDataHandleTwoRequestHandleConfigure
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_OneMetaDataHandleTwoRequestHandleConfigure(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_OneMetaDataHandleTwoRequestHandleConfigure");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle1,
                                        &config_param);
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle2,
                                        &config_param);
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
 *  Function Name : test_PCDB_OneMetaDataOneRequestConfigureFilterTwice
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_OneMetaDataOneRequestConfigureFilterTwice(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle1;
    API_MDM_Request_Handle              request_handle1;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            num_filters = 0;

    MDM_DECLARE_FUNCTION("test_PCDB_OneMetaDataOneRequestConfigureFilterTwice");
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

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle1,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle1,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle1,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle1,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request */
    mdm_status  = APIMdmDestroyRequest(request_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle1);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_PCDB_OneMetaDataHandleTwoRequestHandleConfigure
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_OneMetaDataOneRequestConfigureFilterTwiceCancelReuse(void)
    {
        API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
        SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
        API_MDM_MetadataSet_Handle          metadata_handle1;
        API_MDM_Request_Handle              request_handle1;
        API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
        API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
        API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
        uint32_t                            num_strings;
        uint32_t                            num_metadata_items = 0;
        uint32_t                            num_filters = 0;

        MDM_DECLARE_FUNCTION("test_PCDB_TwoMetaDataHandleOneRequestHandleConfigureCancelReuse");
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

        /* Configure Request */
        config_param.config_type                                    =
                        API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
        config_param.config_details.config_params.retrieval_type    =
                        API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
        config_param.config_details.config_params.retrieval_source  =
                        API_MDM_RETRIEVAL_SOURCE_PCDB;
        config_param.config_details.config_params.metadata_handle   =
                        metadata_handle1;
        config_param.config_details.config_params.res_callback      =
            Test_PCDB_Appl_ResponseCallback;
        config_param.config_details.config_params.p_dataset_id      = NULL;
        config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

        mdm_status = APIMdmConfigureRequest(request_handle1,
                                            &config_param);
        CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

        /* Configure Filter */
        num_filters = 2;

        /* Get Filter Params */
        MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

        mdm_status = APIMdmConfigureFilterParams(request_handle1,
                                                num_filters,
                                                &filter_params[0]);
        CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

        /* Configure Request */
        config_param.config_type                                    =
                        API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
        config_param.config_details.config_params.retrieval_type    =
                        API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
        config_param.config_details.config_params.retrieval_source  =
                        API_MDM_RETRIEVAL_SOURCE_PCDB;
        config_param.config_details.config_params.metadata_handle   =
                        metadata_handle1;
        config_param.config_details.config_params.res_callback      =
            Test_PCDB_Appl_ResponseCallback;
        config_param.config_details.config_params.p_dataset_id      = NULL;
        config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

        mdm_status = APIMdmConfigureRequest(request_handle1,
                                            &config_param);
        CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

        /* Configure Filter */
        num_filters = 2;

        /* Get Filter Params */
        MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

        mdm_status = APIMdmConfigureFilterParams(request_handle1,
                                                num_filters,
                                                &filter_params[0]);
        CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

        /* Destroy Request */
        mdm_status  = APIMdmDestroyRequest(request_handle1);
        CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

        /* Destroy MetaDataRequest */
        mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle1);
        CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

        MDM_LOG_FN_EXIT(mdm_status);
    }




/******************************************************************************
 *  Function Name : test_PCDB_FreeResponseHandling
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_FreeResponseHandling(void)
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


    MDM_DECLARE_FUNCTION("test_PCDB_FreeResponseHandling");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_SYNOPSIS;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse PURCHASE_PACKET System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SHORT_DESCRIPTION:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, "SHORT_DESCRIPTION")), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveChannelNumber
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveChannelNumber(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveChannelNumber");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CHANNEL_NUMBER;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE CHANNEL_NO ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_CHANNEL_NUMBER,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_CHANNEL_NUMBER;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nCHANNEL_NO:[0x%X]\n",
                    *(uint16_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint16_t *)p_data->request_data_ptr.p_extended_content_data, MDM_TEST_PCDB_CHANNEL_NUMBER);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveRecordedStartTime
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveRecordedStartTime(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveRecordedStartTime");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_RECORDED_START_DATE_TIME;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE RECORDED_START_DATE_TIME ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_RECORDED_START_DATE_TIME,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_RECORDED_START_DATE_TIME;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nRECORDED_START_DATE_TIME:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
            MDM_TEST_PCDB_RECORDED_START_TIME);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveContentStatus
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveContentStatus(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveContentStatus");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CONTENT_STATUS;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE CONTENT_STATUS ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_CONTENT_STATUS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_CONTENT_STATUS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nCONTENT_STATUS:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                    API_MDM_CONTENT_STATUS_ALL);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveBookngTime
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveBookngTime(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveBookngTime");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_BOOKING_TIME;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE BOOKING_TIME ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_BOOKING_TIME,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_BOOKING_TIME;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nBOOKING_TIME:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
            MDM_TEST_PCDB_BOOKING_TIME);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveRecordSize
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveRecordSize(void)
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
    API_MDM_64BIT_UINT                  mdm_64value;

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveRecordSize");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_RECORD_SIZE;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(xuint64_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_extended_content_data,0,sizeof(xuint64_t));


/********************** RETRIEVE RECORD_SIZE ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_RECORD_SIZE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_RECORD_SIZE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    mdm_64value.msb = xuint64_t_high((const xuint64_t *)p_data->request_data_ptr.p_extended_content_data);
    mdm_64value.lsb = xuint64_t_low((const xuint64_t *)p_data->request_data_ptr.p_extended_content_data);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nRECORD_SIZE:[0x%X 0x%X]\n",
                        mdm_64value.msb,mdm_64value.lsb));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(mdm_64value.lsb,MDM_TEST_PCDB_PROGRAM_SIZE_BYTE);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveRecordDuration
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveRecordDuration(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveRecordDuration");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_RECORDED_DURATION;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(uint32_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE RECORDED_DURATION ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_RECORDED_DURATION,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_RECORDED_DURATION;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nRECORDED_DURATION:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
            MDM_TEST_PCDB_RECORD_DURATION);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveLastPlaybackPosition
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveLastPlaybackPosition(void)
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
    API_MDM_64BIT_UINT                  mdm_64value;
    API_MDM_64BIT_UINT                  mdm_64lpv;


    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveLastPlaybackPosition");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_LAST_PLAYBACK_POSITION;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(xuint64_t),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    memset(p_data->request_data_ptr.p_extended_content_data,0,sizeof(xuint64_t));

/********************** RETRIEVE LAST_PLAYBACK_POSITION ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_LAST_PLAYBACK_POSITION,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_LAST_PLAYBACK_POSITION;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/


    mdm_64value.msb = xuint64_t_high((const xuint64_t *)p_data->request_data_ptr.p_extended_content_data);
    mdm_64value.lsb = xuint64_t_low((const xuint64_t *)p_data->request_data_ptr.p_extended_content_data);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nLAST_PLAYBACK_POSITION:[0x%X 0x%X]\n",
                        mdm_64value.msb,mdm_64value.lsb));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(mdm_64value.lsb,MDM_TEST_PCDB_LAST_POSITION);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveRecordExceptionCode
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveRecordExceptionCode(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveRecordExceptionCode");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_RECORD_EXCEPTION_CODE;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE RECORD_EXCEPTION_CODE ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_RECORD_EXCEPTION_CODE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_RECORD_EXCEPTION_CODE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nRECORD_EXCEPTION_CODE:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                E_XREC_WARN_REASON_CA_STOPPED);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveReminderStatus
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveReminderStatus(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveReminderStatus");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_REMINDER_STATUS;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE REMINDER_STATUS ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_REMINDER_STATUS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_REMINDER_STATUS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nREMINDER_STATUS:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                API_MDM_REMINDER_STATE_REMINDER_TRIGGERED);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveDownloadStatus
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveDownloadStatus(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveDownloadStatus");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_DOWNLOAD_STATUS;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE DOWNLOAD_STATUS ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_DOWNLOAD_STATUS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_DOWNLOAD_STATUS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nDOWNLOAD_STATUS:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                API_MDM_DOWNLOAD_STATUS_ENDED);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveDownloadExceptionCode
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveDownloadExceptionCode(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveDownloadExceptionCode");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE DOWNLOAD_EXCEPTION_CODE ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nDOWNLOAD_EXCEPTION_CODE:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                E_XREC_WARN_REASON_CA_STOPPED);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_DiskEstimatedSize
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_DiskEstimatedSize(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_DiskEstimatedSize");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_DISK_ESTIMATED_SIZE;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE DISK_ESTIMATED_SIZE ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_DISK_ESTIMATED_SIZE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_DISK_ESTIMATED_SIZE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nDISK_ESTIMATED_SIZE:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                MDM_TEST_PCDB_DISK_ESTIMATED_SIZE);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveServiceType
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveServiceType(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveServiceType");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_SERVICE_TYPE;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE SERVICE_TYPE ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_SERVICE_TYPE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_SERVICE_TYPE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nSERVICE_TYPE:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                API_MDM_SERVICE_TYPE_AVC_SD_NVOD_REFERENCE);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrievePDLContentType
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrievePDLContentType(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrievePDLContentType");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_PDL_CONTENT_TYPE;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE PDL_CONTENT_TYPE ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_PDL_CONTENT_TYPE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_PDL_CONTENT_TYPE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nPDL_CONTENT_TYPE:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                API_MDM_PDL_CONTENT_TYPE_MARKETING_VIDEO);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveDiskQuotaName
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveDiskQuotaName(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveDiskQuotaName");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_DISK_QUOTA_NAME;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE DISK_QUOTA_NAME ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_DISK_QUOTA_NAME,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_DISK_QUOTA_NAME;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/


    /* Parse CHANNEL_NAME System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nDISK_QUOTA_NAME:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, "Network")), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveSynopsis
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveSynopsis(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[2]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            metadata_prop_ct = 0;
    uint32_t                            p_num_objects;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string1 = NULL;
    char *                              temp_sys_string2 = NULL;
    API_MDM_DATA  *                     p_data = NULL;


    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveSynopsis");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 2;

    metadata_list[0] = API_MDM_METADATA_SYNOPSIS;
    metadata_list[1] = API_MDM_METADATA_LONG_SYNOPSIS;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

/********************** RETRIEVE SYNOPSIS ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string1);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE LONG_SYNOPSIS ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_LONG_SYNOPSIS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_LONG_SYNOPSIS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string2);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SHORT_DESCRIPTION:[%s]\n",
                    temp_sys_string1));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string1, MDM_TEST_PCDB_SYNOPSIS)), 0);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->LONG_SYNOPSIS:[%s]\n",
                    temp_sys_string2));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string2, MDM_TEST_PCDB_LONG_SYNOPSIS)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string1);
    temp_sys_string1 = NULL;

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string2);
    temp_sys_string2 = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveContentInstanceDelievery
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveContentInstanceDelievery(void)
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
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveContentInstanceDelievery");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

/********************** RETRIEVE SYNOPSIS ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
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

    p_data->metadata_property_type = API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    for(loop_index = 0;
        loop_index < p_num_objects;
        loop_index++)
        {
            if(SYSTEMSTRING_NULL_HANDLE != p_data[loop_index].request_data_ptr.p_content_instance->uri)
            {
                /* Parse SHORT_DESCRIPTION System String */
                mdm_status = MDM_Utils_DecodeSystemString(
                            p_data[loop_index].request_data_ptr.p_content_instance->uri,
                            (uint8_t **)&temp_sys_string);
                CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

                /********************** Vaidate Data ********************/

                MDM_LOG_INFO1(("\nRETRIEVED DATA\n->playback_url:[%s]\n->DeliveryType[0x%X]\n",
                                temp_sys_string,
                                p_data[loop_index].request_data_ptr.p_content_instance->deliverytype));

                /* Varify Retrieved Values */
                CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_PCDB_CONTENT_INST_DELIVERY)), 0);

                /* Varify Retrieved Values */
                CU_ASSERT_EQUAL(p_data[loop_index].request_data_ptr.p_content_instance->deliverytype,
                                API_MDM_CONTENT_DELIVERY_TYPE_DVB);

                b_url_acquired = true;

                /* Free the memory allocated for Playback URL */
                (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
                temp_sys_string = NULL;

            }
            else
            {
                MDM_LOG_INFO1(("\nRETRIEVED DATA\n->playback_url is SYSTEMSTRING_NULL_HANDLE\n"));
            }
        }

    CU_ASSERT_EQUAL(b_url_acquired, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveChannelName
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveChannelName(void)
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
    uint32_t                            event_id = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveChannelName");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_CHANNEL_NAME;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


    /********************** RETRIEVE CHANNEL_NAME ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_CHANNEL_NAME,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_CHANNEL_NAME;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    /* Parse CHANNEL_NAME System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->CHANNEL_NAME:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_PCDB_CHANNEL_NAME)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveOPPV_Code
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveOPPV_Code(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveOPPV_Code");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_OPPV_OPCODE;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE OPPV_OPCODE ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_OPPV_OPCODE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_OPPV_OPCODE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    /* Parse CHANNEL_NAME System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nOPPV_OPCODE:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_PCDB_OPPV_OPCODE)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveProgramID
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveProgramID(void)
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
    uint32_t                            event_id = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveProgramID");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_PROGRAM_ID;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMSTRING_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE PROGRAM_ID ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_PROGRAM_ID,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_PROGRAM_ID;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    /* Parse PROGRAM_ID System Locator to Get Event ID */
    sys_status = SYSTEMLOCATOR_GetIntegerProperty(
                  *((SYSTEMLOCATOR_Handle *)p_data->request_data_ptr.p_extended_content_data),
                  SYSTEMLOCATOR_PROPID_I_EVENT_ID,
                  &event_id);

    CU_ASSERT_EQUAL(sys_status, SYSTEMLOCATOR_STATUS_OK);


    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->EVENT_ID:[%d]\n", event_id));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(event_id, MDM_TEST_PCDB_PROGRAM_ID);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveAssetID
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveAssetID(void)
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
    uint8_t                             string[256] = {0};
    uint8_t *                           temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveAssetID");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_PDL_ASSET_ID;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMLOCATOR_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


/********************** RETRIEVE PROGRAM_ID ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_PDL_ASSET_ID,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_PDL_ASSET_ID;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    /* Parse PROGRAM_ID System Locator to Get Event ID */
    sys_status = SYSTEMLOCATOR_GetStringProperty(
                  *((SYSTEMLOCATOR_Handle *)p_data->request_data_ptr.p_extended_content_data),
                  SYSTEMLOCATOR_PROPID_S_URI,
                  256,
                  (uint8_t *)&string);

    CU_ASSERT_EQUAL(sys_status, SYSTEMLOCATOR_STATUS_OK);


    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->EVENT_ID:[%s]\n", (uint8_t *)&string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp((uint8_t *)&string, MDM_TEST_PCDB_ASSET_ID)), 0);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveGroupID
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveGroupID(void)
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
    uint8_t                             string[256] = {0};
    uint8_t *                           temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveGroupID");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_PDL_GROUP_ID;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA),
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(SYSTEMLOCATOR_Handle),
                (void **) &p_data->request_data_ptr.p_extended_content_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

/********************** RETRIEVE PROGRAM_ID ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_PDL_GROUP_ID,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_PDL_GROUP_ID;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    /* Parse PROGRAM_ID System Locator to Get GROUP_ID */
    sys_status = SYSTEMLOCATOR_GetStringProperty(
                  *((SYSTEMLOCATOR_Handle *)p_data->request_data_ptr.p_extended_content_data),
                  SYSTEMLOCATOR_PROPID_S_URI,
                  256,
                  (uint8_t *)&string);

    CU_ASSERT_EQUAL(sys_status, SYSTEMLOCATOR_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->GROUP_ID:[%s]\n", (uint8_t *)&string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp((uint8_t *)&string, MDM_TEST_PCDB_GROUP_PROGRAM_ID_STR)), 0);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveObjectID
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveObjectID(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveObjectID");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_OBJECT_ID;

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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

/********************** RETRIEVE OBJECT ID ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_OBJECT_ID,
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

    p_data->metadata_property_type = API_MDM_METADATA_OBJECT_ID;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    /* Parse SHORT_DESCRIPTION System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data),
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->Object_ID:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, "XPRG:400")), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveCreditList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveCreditList(void)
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
    uint32_t                            mdm_index = 0;

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveCreditList");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
                                API_MDM_METADATA_CREDITLIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* It should be one For Testing Purpose */
    CU_ASSERT_EQUAL(p_num_objects, 3);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    mdm_status = MDM_CTRL_AllocateMemory(
                sizeof(API_MDM_DATA) * p_num_objects,
                (void **) &p_data);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    for(mdm_index = 0; mdm_index < p_num_objects; mdm_index++)
    {
        mdm_status = MDM_CTRL_AllocateMemory(
                    sizeof(API_MDM_CREDIT),
                    (void **) &p_data[mdm_index].request_data_ptr.p_credit);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

        memset(p_data[mdm_index].request_data_ptr.p_credit, 0, sizeof(API_MDM_CREDIT));

        p_data[mdm_index].metadata_property_type = API_MDM_METADATA_CREDITLIST;
    }

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        0 /* Always its 0 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    for(mdm_index = 0; mdm_index < p_num_objects; mdm_index++)
    {
        /* Parse DRM_PRICE System String */
        mdm_status = MDM_Utils_DecodeSystemString(
                    p_data[mdm_index].request_data_ptr.p_credit->person_title,
                    (uint8_t **)&temp_sys_string1);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

        /* Parse DRM_PRICE System String */
        mdm_status = MDM_Utils_DecodeSystemString(
                    p_data[mdm_index].request_data_ptr.p_credit->person_given_name,
                    (uint8_t **)&temp_sys_string2);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

        /* Parse DRM_PRICE System String */
        mdm_status = MDM_Utils_DecodeSystemString(
                    p_data[mdm_index].request_data_ptr.p_credit->person_family_name,
                    (uint8_t **)&temp_sys_string3);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

        /* Parse DRM_PRICE System String */
        mdm_status = MDM_Utils_DecodeSystemString(
                    p_data[mdm_index].request_data_ptr.p_credit->organisation,
                    (uint8_t **)&temp_sys_string4);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

        MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]\n->CREDIT_CLASSIFICATION:[0x%X]"
            "\n->PERSONAL_TITLE:[%s]\n->PERSONAL_GIVEN_NAME:[%s]"
            "\n->PERSONAL_FAMILY_NAME:[%s]\n->ORGANISATION:[%s]",
            p_data[mdm_index].request_data_ptr.p_credit->self_handle,
            p_data[mdm_index].request_data_ptr.p_credit->classification,
            temp_sys_string1,
            temp_sys_string2,
            temp_sys_string3,
            temp_sys_string4));

        /* Varify Retrieved Values */
        CU_ASSERT_EQUAL(p_data[mdm_index].request_data_ptr.p_credit->self_handle, g_pcdb_response_handle);

        CU_ASSERT_EQUAL(p_data[mdm_index].request_data_ptr.p_credit->classification, API_MDM_CREDIT_TYPE_DIRECTOR);

        CU_ASSERT_EQUAL((strcmp(temp_sys_string1, mdm_test_PCDB_Credit_Personal_Title[mdm_index])), 0);

        CU_ASSERT_EQUAL((strcmp(temp_sys_string2, mdm_test_PCDB_Credit_Personal_Given_Title[mdm_index])), 0);

        CU_ASSERT_EQUAL((strcmp(temp_sys_string3, mdm_test_PCDB_Credit_Personal_Family_Title[mdm_index])), 0);

        CU_ASSERT_EQUAL((strcmp(temp_sys_string4, mdm_test_PCDB_Credit_Organisation[mdm_index])), 0);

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
    }

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    for(mdm_index = 0; mdm_index < p_num_objects; mdm_index++)
    {
        if(NULL != p_data[mdm_index].request_data_ptr.p_credit)
        {
            MDM_CTRL_FreeMemory((void *)p_data[mdm_index].request_data_ptr.p_credit);
            p_data[mdm_index].request_data_ptr.p_credit = NULL;
        }
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_PCDB_RetrieveMediaInfoList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveMediaInfoList(void)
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

    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveMediaInfoList");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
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
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_media->self_handle, g_pcdb_response_handle);

    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_PCDB_CREDIT_MEDIA_URL)), 0);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_media->media_type, API_MDM_MEDIA_TYPE_POSTER);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveAudioLangList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveAudioLangList(void)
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
    uint32_t                            p_num_objects;
    uint32_t                            start_index = 0;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    uint32_t                            mdm_index = 0;


    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveAudioLangList");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

/********************** RETRIEVE AUDIO LANG LIST ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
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
                sizeof(SYSTEMSTRING_Handle) * p_num_objects,
                (void **) &(p_data->request_data_ptr.p_audio_lang));
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_AUDIO_LANG_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        start_index, /* Always its 1 */
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    for(mdm_index = 0; mdm_index < p_num_objects; mdm_index++)
    {

        /* Parse SHORT_DESCRIPTION System String */
        mdm_status = MDM_Utils_DecodeSystemString(
                    (SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_audio_lang[mdm_index],
                    (uint8_t **)&temp_sys_string);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


        /********************** Vaidate Data ********************/

        MDM_LOG_INFO1(("\nRETRIEVED DATA\n->AUDIO_LANG:[%s]\n",
                        temp_sys_string));

        /* Varify Retrieved Values */
        CU_ASSERT_EQUAL((strcmp(temp_sys_string, mdm_test_PCDB_Audio_list[mdm_index])), 0);

        /* Free the memory allocated for System String */
        (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_audio_lang)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_audio_lang);
        p_data->request_data_ptr.p_audio_lang = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_PCDB_RetrieveSubtitleLangList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveSubtitleLangList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            p_num_objects;
    uint32_t                            start_index = 0;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    uint32_t                            mdm_index = 0;


    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveSubtitleLangList");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

/********************** RETRIEVE AUDIO LANG LIST ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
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
                sizeof(SYSTEMSTRING_Handle) * p_num_objects,
                (void **) &(p_data->request_data_ptr.p_subtitle_lang));
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_SUBTITLE_LANG_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        start_index, /* Always its 1 */
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    for(mdm_index = 0; mdm_index < p_num_objects; mdm_index++)
    {

        /* Parse SHORT_DESCRIPTION System String */
        mdm_status = MDM_Utils_DecodeSystemString(
                    (SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_subtitle_lang[mdm_index],
                    (uint8_t **)&temp_sys_string);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


        /********************** Vaidate Data ********************/

        MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SUBTITLE_LANG:[%s]\n",
                        temp_sys_string));

        /* Varify Retrieved Values */
        CU_ASSERT_EQUAL((strcmp(temp_sys_string, mdm_test_PCDB_Sustitle_list[mdm_index])), 0);

        /* Free the memory allocated for System String */
        (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_subtitle_lang)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_subtitle_lang);
        p_data->request_data_ptr.p_subtitle_lang = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_PCDB_RetrieveCritcsReviewList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveCritcsReviewList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            p_num_objects;
    uint32_t                            start_index = 0;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    uint32_t                            mdm_index = 0;


    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveCritcsReviewList");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

/********************** RETRIEVE AUDIO LANG LIST ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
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
                sizeof(SYSTEMSTRING_Handle) * p_num_objects,
                (void **) &(p_data->request_data_ptr.p_critics_review));
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_CRITICS_REVIEW_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        start_index, /* Always its 1 */
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    for(mdm_index = 0; mdm_index < p_num_objects; mdm_index++)
    {

        /* Parse SHORT_DESCRIPTION System String */
        mdm_status = MDM_Utils_DecodeSystemString(
                    (SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_critics_review[mdm_index],
                    (uint8_t **)&temp_sys_string);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


        /********************** Vaidate Data ********************/

        MDM_LOG_INFO1(("\nRETRIEVED DATA\n->CRITICS_REVIEW_LIST:[%s]\n",
                        temp_sys_string));

        /* Varify Retrieved Values */
        CU_ASSERT_EQUAL((strcmp(temp_sys_string, mdm_test_PCDB_CriticsReview_list[mdm_index])), 0);

        /* Free the memory allocated for System String */
        (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_critics_review)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_critics_review);
        p_data->request_data_ptr.p_critics_review = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_PCDB_RetrieveAwardsList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveAwardsList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            p_num_objects;
    uint32_t                            start_index = 0;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    uint32_t                            mdm_index = 0;


    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveAwardsList");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

/********************** RETRIEVE AUDIO LANG LIST ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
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
                sizeof(SYSTEMSTRING_Handle) * p_num_objects,
                (void **) &(p_data->request_data_ptr.p_awards_info));
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_AWARDS_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        start_index, /* Always its 1 */
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    for(mdm_index = 0; mdm_index < p_num_objects; mdm_index++)
    {

        /* Parse SHORT_DESCRIPTION System String */
        mdm_status = MDM_Utils_DecodeSystemString(
                    (SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_awards_info[mdm_index],
                    (uint8_t **)&temp_sys_string);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


        /********************** Vaidate Data ********************/

        MDM_LOG_INFO1(("\nRETRIEVED DATA\n->AWARDS_LIST:[%s]\n",
                        temp_sys_string));

        /* Varify Retrieved Values */
        CU_ASSERT_EQUAL((strcmp(temp_sys_string, mdm_test_PCDB_Awards_list[mdm_index])), 0);

        /* Free the memory allocated for System String */
        (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_awards_info)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_awards_info);
        p_data->request_data_ptr.p_awards_info = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_PCDB_RetrieveMarketingMsgList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveMarketingMsgList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            p_num_objects;
    uint32_t                            start_index = 0;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    uint32_t                            mdm_index = 0;


    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveMarketingMsgList");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

/********************** RETRIEVE AUDIO LANG LIST ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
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
                sizeof(SYSTEMSTRING_Handle) * p_num_objects,
                (void **) &(p_data->request_data_ptr.p_extended_content_data));
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_MARKETING_MSG;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        start_index, /* Always its 1 */
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    for(mdm_index = 0; mdm_index < p_num_objects; mdm_index++)
    {

        /* Parse SHORT_DESCRIPTION System String */
        mdm_status = MDM_Utils_DecodeSystemString(
                    *((SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_extended_content_data + mdm_index),
                    (uint8_t **)&temp_sys_string);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


        /********************** Vaidate Data ********************/

        MDM_LOG_INFO1(("\nRETRIEVED DATA\n->MARKETING_MSG:[%s]\n",
                        temp_sys_string));

        /* Varify Retrieved Values */
        CU_ASSERT_EQUAL((strcmp(temp_sys_string, mdm_test_PCDB_MarketingMsg_list[mdm_index])), 0);

        /* Free the memory allocated for System String */
        (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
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
 *  Function Name : test_PCDB_RetrieveKeywordsList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_PCDB_RetrieveKeywordsList(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    API_MDM_REQUEST_CONFIG_PARAMS_INFO  config_param;
    API_MDM_FILTER_CONFIG_PARAMS        filter_params[2];
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;
    uint32_t                            p_num_objects;
    uint32_t                            start_index = 0;
    uint32_t                            num_filters = 0;
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;
    uint32_t                            mdm_index = 0;


    MDM_DECLARE_FUNCTION("test_PCDB_RetrieveKeywordsList");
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
                    API_MDM_RETRIEVAL_SOURCE_PCDB;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_PCDB_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_PCDB_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_PCDB_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

/********************** RETRIEVE AUDIO LANG LIST ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_pcdb_response_handle,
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
                sizeof(SYSTEMSTRING_Handle) * p_num_objects,
                (void **) &(p_data->request_data_ptr.p_keywords));
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    p_data->metadata_property_type = API_MDM_METADATA_KEYWORDS_LIST;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_pcdb_response_handle,
                                        start_index, /* Always its 1 */
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    for(mdm_index = 0; mdm_index < p_num_objects; mdm_index++)
    {

        /* Parse SHORT_DESCRIPTION System String */
        mdm_status = MDM_Utils_DecodeSystemString(
                    (SYSTEMSTRING_Handle *)p_data->request_data_ptr.p_keywords[mdm_index],
                    (uint8_t **)&temp_sys_string);
        CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);


        /********************** Vaidate Data ********************/

        MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SUBTITLE_LANG:[%s]\n",
                        temp_sys_string));

        /* Varify Retrieved Values */
        CU_ASSERT_EQUAL((strcmp(temp_sys_string, mdm_test_PCDB_Keywords_list[mdm_index])), 0);

        /* Free the memory allocated for System String */
        (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_pcdb_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    if(NULL != p_data->request_data_ptr.p_keywords)
    {
        MDM_CTRL_FreeMemory((void *)p_data->request_data_ptr.p_keywords);
        p_data->request_data_ptr.p_keywords = NULL;
    }

    if(NULL != p_data)
    {
        MDM_CTRL_FreeMemory((void *)p_data);
        p_data = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : MDM_MOCK_PCDB_GetFilterParam
 *****************************************************************************/
 /*!
 *  \brief     Format: PEM:UDN_str##object_id
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MOCK_PCDB_GetFilterParams(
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
    filter_params[0].config_info.p_config_value         = (void *)g_pcdb_content_id_str;

    /* Language filter */
    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    filter_params[1].filter_type                            = API_MDM_FILTER_TYPE_LANGUAGE;
    filter_params[1].config_info.type                       = API_MDM_SET_TYPE_SET;
    filter_params[1].config_info.num_of_values              = 1;
    filter_params[1].config_info.p_config_value             = (void *)&language;
}


/******************************************************************************
 * Function Name : Test_PCDB_Appl_ResponseCallback
 *
 * Description   : return callback reponse
 *
 * Param         :
 *
 *
 * Return        :
 *
 *****************************************************************************/
void Test_PCDB_Appl_ResponseCallback(API_MDM_NOTIFY_RESPONSE *response)
{

    MDM_DECLARE_FUNCTION("Test_PCDB_Appl_ResponseCallback");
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

        if(!g_pcdb_invalid_response)
        {
            CU_ASSERT_EQUAL(response->user_tag, MDM_PCDB_USER_TAG);
        }

        g_pcdb_response_handle = response->response_handle;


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


