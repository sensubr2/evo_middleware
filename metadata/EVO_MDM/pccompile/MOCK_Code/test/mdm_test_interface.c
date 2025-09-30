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
*  File Name            : mdm_test_interface.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file has actual Test Implementations.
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

/* CMCF Includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "system_common.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "apiofs.h"
#include "systemutil_xml.h"
#include "systemalarm.h"
#include "dbengine_api.h"

/*Intermodule Include*/
#include "navitypes.h"
#include "naviapi.h"
#include "navt_port.h"
#include "navtools.h"

/* MDM API Includes */
#include "apimdm.h"
#include "apitype.h"
#include "apiofs.h"
#include "sqlite3.h"

/* MDM External Includes */
#include "content_util.h"
/*lint -e760 */
#include "deviceman.h"
#include "x37_common.h"
#include "x37_client.h"
#include "x37_deviceman.h"
#include "sam.h"
/*lint +e760 */

/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_storage.h"
#include "mdm_mda_http.h"
#include "mdm_chl_cm_client.h"
#include "mdm_log.h"
#include "mdm_mda_http.h"
#include "mdm_chl_cm_client.h"
#include "mdm_tnl_cm_client.h"
#include "mdm_mock_download.h"
#include "mdm_test_internal.h"
#include "mdm_mock_navigator.h"

#define MDM_MRDVR_USER_TAG          1234

void listener(uint32_t           user_context,
            API_MDM_HANDLE     req_handle,
            API_MDM_EVENT      event,
            void *             payload );

void listener(
                        uint32_t           user_context,
                        API_MDM_HANDLE     req_handle,
                        API_MDM_EVENT      event,
                        void *             payload )
{
    printf("listener event: 0x%X handle: 0x%X\n", event,req_handle);
    MDM_Set_listner_Event(event);
    SEM_UNLOCK();
}

void Test_Appl_ResponseCallback(API_MDM_NOTIFY_RESPONSE *response);

static void MDM_MOCK_MRDVR_GetFilterParams(
                    API_MDM_FILTER_CONFIG_PARAMS *      filter_params);

uint32_t    g_mrdvr_response_handle;
char *      g_content_id_str = MDM_TEST_CONTENT_IDENTIFIER; /* Format: PEM:UDN_str##object_id */

static bool     g_mrdvr_invalid_response = false;


extern sqlite3 *db; //db is a pointer to the .db file

void TEST_Configure_RequestFromIndexFile(void)
{
    API_MDM_STATUS              status = API_MDM_STATUS_OK;
    API_MDM_IMAGE_DATA_INFO     data_info;
    API_MDM_HANDLE              req_handle;
    SYSTEMLOCATOR_Handle        hdl;
    API_MDM_LOCATOR             locator_details;
    char                        data[5][20]={"programid://10","programid://11","programid://12","programid://13","programid://14"};
    char                        data_inst[5][20]={"programid://10","programid://11","programid://12","programid://13","programid://14"};
    SYSTEM_STATUS               sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS test_param;
    int                         i;
    API_MDM_ASSET_CONFIG_PARAMS asset_params;
    API_MDM_ASSET_LOCATOR       asset_locator[5];
    SYSTEMLANG_ISO639           language;
    API_MDM_EVENT               event;
    API_MDM_LOCALIZATION_INFO   mdm_locator_info = {0};
    uint32_t                    num_localization = 1;
    uint8_t                     encodedString[5][50] = {"http://127.0.0.1/5.jpg",
                                                        "http://127.0.0.1/6.jpg",
                                                        "http://127.0.0.1/7.jpg",
                                                        "http://127.0.0.1/8.jpg",
                                                        "http://127.0.0.1/9.jpg"};
    SYSTEMSTRING_Handle         handle;
    uint8_t *                   region_id_str = "22";
    CU_CONTENT_REF              content_ref;

    MDM_DECLARE_FUNCTION("TEST_Configure_RequestFromIndexFile");
    MDM_LOG_FN_ENTRY();

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    test_param.src_type = API_MDM_RETRIEVAL_SOURCE_HTTP;
    test_param.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
    test_param.asset_config.asset_type = API_MDM_ASSET_TYPE_IMAGE;
    test_param.minor_type.tag = API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
    test_param.minor_type.asset_details.image_sub_type.image_type = API_MDM_ASSET_IMAGE_MASK_1;

    mdm_locator_info.type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    mdm_locator_info.info.config_info.region_id = handle;

    status = APIMdmConfigureDataAcquisitionParam(num_localization,&mdm_locator_info,&test_param);
    CU_ASSERT_EQUAL(status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(600);

    for (i =0;i<5;i++)
    {
        asset_locator[i].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

        content_ref.content_id = data[i];
        content_ref.content_instance_id = data_inst[i];

        status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
                                            CU_CONTENT_TYPE_VOD,
                                            (void *)&content_ref,
                                            asset_locator[i].locator.type.content.content_id,
                                            MDM_MAX_IDENTIFIER_LENGTH);


        sys_status = SYSTEMLANG_MapIso639("eng", &language);
        CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

        sys_status = SYSTEMSTRING_Create(
                                    encodedString[i],
                                    (uint8_t)strlen((const char *)encodedString[i]),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    language,
                                    true,
                                    &handle);
        CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

        asset_locator[i].image_uri = handle;
    }
    data_info.locator_details = asset_locator;

    status = APIMdmRequestMetaData(&asset_params,&data_info,listener,&req_handle);
    CU_ASSERT_EQUAL(status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
//    OSTimeDly(10);

    status = SEM_LOCK(6000);
    CU_ASSERT_EQUAL(status, API_MDM_STATUS_OK);

    MDM_Get_listner_Event(&event);
    CU_ASSERT_EQUAL(event, API_MDM_EVENT_DATA_AVAILABLE);

    /* Give some time to MDM to process request */
    OSTimeDly(50);
}


void TEST_Configure_RequestOnDemandIndexFile(void)
{
    API_MDM_STATUS              status = API_MDM_STATUS_OK;
    API_MDM_IMAGE_DATA_INFO     data_info;
    API_MDM_HANDLE              req_handle;
    SYSTEMLOCATOR_Handle        hdl;
    API_MDM_LOCATOR             locator_details;
    char                        data[5][20]={"programid://20","programid://21","programid://22","programid://23","programid://24"};
    char                        data_inst[5][20]={"programid://20","programid://21","programid://22","programid://23","programid://24"};
    SYSTEM_STATUS               sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS test_param;
    int                         i;
    API_MDM_ASSET_CONFIG_PARAMS asset_params = {0};
    API_MDM_ASSET_LOCATOR       asset_locator[5];
    SYSTEMLANG_ISO639           language;
    API_MDM_EVENT               event;
    API_MDM_LOCALIZATION_INFO   mdm_locator_info = {0};
    uint32_t                    num_localization = 1;
    uint8_t                     encodedString[5][50] = {"http://127.0.0.1/11.jpg",
                                                        "http://127.0.0.1/12.jpg",
                                                        "http://127.0.0.1/13.jpg",
                                                        "http://127.0.0.1/14.jpg",
                                                        "http://127.0.0.1/15.jpg"};
    SYSTEMSTRING_Handle         handle;
    uint8_t *                   region_id_str = "23";
    CU_CONTENT_REF              content_ref;

    MDM_DECLARE_FUNCTION("TEST_Configure_RequestOnDemandIndexFile");
    MDM_LOG_FN_ENTRY();

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    test_param.src_type = API_MDM_RETRIEVAL_SOURCE_HTTP;
    test_param.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
    test_param.asset_config.asset_type = API_MDM_ASSET_TYPE_IMAGE;
    test_param.minor_type.tag = API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
    test_param.minor_type.asset_details.image_sub_type.image_type = API_MDM_ASSET_IMAGE_MASK_1;

    mdm_locator_info.type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    mdm_locator_info.info.config_info.region_id = handle;


    status = APIMdmConfigureDataAcquisitionParam (num_localization,&mdm_locator_info,&test_param);
    CU_ASSERT_EQUAL(status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(600);

    for (i =0;i<5;i++)
    {
        asset_locator[i].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

        content_ref.content_id = data[i];
        content_ref.content_instance_id = data_inst[i];

        status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
                                            CU_CONTENT_TYPE_VOD,
                                            (void *)&content_ref,
                                            asset_locator[i].locator.type.content.content_id,
                                            MDM_MAX_IDENTIFIER_LENGTH);


        sys_status = SYSTEMLANG_MapIso639("eng", &language);
        CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

        sys_status = SYSTEMSTRING_Create(
                                    encodedString[i],
                                    (uint8_t)strlen((const char *)encodedString[i]),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    language,
                                    true,
                                    &handle);
        CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

        asset_locator[i].image_uri = handle;



#if 0
        sys_status = SYSTEMLOCATOR_CreateEmpty(
                                    SYSTEMLOCATOR_PROTOCOL_TVA,
                                    SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                    &hdl);
        CU_ASSERT_EQUAL(sys_status, SYSTEMLOCATOR_STATUS_OK);

        sys_status = SYSTEMLOCATOR_SetStringProperty(
                                        hdl,
                                    SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                    (void *)&data[i]);
        CU_ASSERT_EQUAL(sys_status, SYSTEMLOCATOR_STATUS_OK);


        asset_params.asset_property =  API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        asset_params.asset_type = API_MDM_ASSET_TYPE_IMAGE;

        sys_status = SYSTEMLANG_MapIso639("eng", &language);
        CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

        sys_status = SYSTEMSTRING_Create(
                                    encodedString[i],
                                    (uint8_t)strlen((const char *)encodedString[i]),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    language,
                                    true,
                                    &handle);
        CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

        asset_locator[i].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDNETIFIER;
        asset_locator[i].locator.type.handle = hdl;
        asset_locator[i].image_uri = handle;
#endif
    }

    data_info.locator_details = asset_locator;
    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_1;
    data_info.num_locator = 5;
    MDM_SET_FLAG(data_info.acqusition_mask,
                     (uint32_t)API_MDM_ACQ_MASK_TYPE_TO_BE_STORED);

    status = APIMdmRequestMetaData(&asset_params,&data_info,listener,&req_handle);
    CU_ASSERT_EQUAL(status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    status = SEM_LOCK(5000);
    CU_ASSERT_EQUAL(status, API_MDM_STATUS_OK);

    MDM_Get_listner_Event(&event);
    CU_ASSERT_EQUAL(event, API_MDM_EVENT_DATA_AVAILABLE);

    /* Give some time to MDM to process request */
    OSTimeDly(100);
}

void TEST_Configure_RequestIndexFileANDOnDemand(void)
{
    API_MDM_STATUS              status = API_MDM_STATUS_OK;
    API_MDM_IMAGE_DATA_INFO     data_info;
    API_MDM_HANDLE              req_handle;
    SYSTEMLOCATOR_Handle        hdl;
    API_MDM_LOCATOR             locator_details;
    char                        data[5][20]={"programid://11","programid://12","programid://13","programid://26","programid://27"};
    char                        data_inst[5][20]={"programid://11","programid://12","programid://13","programid://26","programid://27"};
    SYSTEM_STATUS               sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS test_param;
    int                         i;
    API_MDM_ASSET_CONFIG_PARAMS asset_params = {0};
    API_MDM_ASSET_LOCATOR       asset_locator[5];
    SYSTEMLANG_ISO639           language;
    API_MDM_EVENT               event;
    API_MDM_LOCALIZATION_INFO   mdm_locator_info = {0};
    uint32_t                    num_localization = 1;
    uint8_t                     encodedString[5][50] = {"http://127.0.0.1/1.jpg",
                                                        "http://127.0.0.1/2.jpg",
                                                        "http://127.0.0.1/3.jpg",
                                                        "http://127.0.0.1/16.jpg",
                                                        "http://127.0.0.1/17.jpg"};
    SYSTEMSTRING_Handle         handle;
    uint8_t *                   region_id_str = "22";
    CU_CONTENT_REF              content_ref;

    MDM_DECLARE_FUNCTION("TEST_Configure_RequestIndexFileANDOnDemand");
    MDM_LOG_FN_ENTRY();

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    test_param.src_type = API_MDM_RETRIEVAL_SOURCE_HTTP;
    test_param.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
    test_param.asset_config.asset_type = API_MDM_ASSET_TYPE_IMAGE;
    test_param.minor_type.tag = API_MDM_ASSET_INFO_IMAGE_SUB_TYPE;
    test_param.minor_type.asset_details.image_sub_type.image_type = API_MDM_ASSET_IMAGE_MASK_1;

    mdm_locator_info.type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    mdm_locator_info.info.config_info.region_id = handle;


    status = APIMdmConfigureDataAcquisitionParam (num_localization,&mdm_locator_info,&test_param);
    CU_ASSERT_EQUAL(status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(600);

    asset_params.asset_property =  API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
    asset_params.asset_type = API_MDM_ASSET_TYPE_IMAGE;

    for (i =0;i<5;i++)
    {
        asset_locator[i].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

        content_ref.content_id = data[i];
        content_ref.content_instance_id = data_inst[i];

        status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_CMDC,
                                            CU_CONTENT_TYPE_VOD,
                                            (void *)&content_ref,
                                            asset_locator[i].locator.type.content.content_id,
                                            MDM_MAX_IDENTIFIER_LENGTH);


        sys_status = SYSTEMLANG_MapIso639("eng", &language);
        CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

        sys_status = SYSTEMSTRING_Create(
                                    encodedString[i],
                                    (uint8_t)strlen((const char *)encodedString[i]),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    language,
                                    true,
                                    &handle);
        CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

        asset_locator[i].image_uri = handle;



#if 0
        sys_status = SYSTEMLOCATOR_CreateEmpty(
                                    SYSTEMLOCATOR_PROTOCOL_TVA,
                                    SYSTEMLOCATOR_TYPE_VOD_ASSET,
                                    &hdl);
        CU_ASSERT_EQUAL(sys_status, SYSTEMLOCATOR_STATUS_OK);

        sys_status = SYSTEMLOCATOR_SetStringProperty(
                                        hdl,
                                    SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                    (void *)&data[i]);
        CU_ASSERT_EQUAL(sys_status, SYSTEMLOCATOR_STATUS_OK);


        asset_params.asset_property =  API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;
        asset_params.asset_type = API_MDM_ASSET_TYPE_IMAGE;

        sys_status = SYSTEMLANG_MapIso639("eng", &language);
        CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

        sys_status = SYSTEMSTRING_Create(
                                    encodedString[i],
                                    (uint8_t)strlen((const char *)encodedString[i]),
                                    SYSTEMSTRING_ENCODING_UTF8,
                                    language,
                                    true,
                                    &handle);
        CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

        asset_locator[i].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDNETIFIER;
        asset_locator[i].locator.type.handle = hdl;
        asset_locator[i].image_uri = handle;
#endif
    }

    data_info.locator_details = asset_locator;
    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_1;
    data_info.num_locator = 5;

    MDM_SET_FLAG(data_info.acqusition_mask,
                     (uint32_t)API_MDM_ACQ_MASK_TYPE_TO_BE_STORED);

    status = APIMdmRequestMetaData(&asset_params,&data_info,listener,&req_handle);
    CU_ASSERT_EQUAL(status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
//    OSTimeDly(10);

    status = SEM_LOCK(5000);
    CU_ASSERT_EQUAL(status, API_MDM_STATUS_OK);

    MDM_Get_listner_Event(&event);
    CU_ASSERT_EQUAL(event, API_MDM_EVENT_DATA_AVAILABLE);

    /* Give some time to MDM to process request */
    OSTimeDly(100);
}


/******************************************************************************
 *  Function Name : test_MRDVR_MetaDataRequestAndDestroy
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_MetaDataRequestAndDestroy(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;

    MDM_DECLARE_FUNCTION("test_MRDVR_MetaDataRequestAndDestroy");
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
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_MRDVR_CreateRequestAndDestroy
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_CreateRequestAndDestroy(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle;
    API_MDM_Request_Handle              request_handle;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;

    MDM_DECLARE_FUNCTION("test_MRDVR_CreateRequestAndDestroy");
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
                                        &metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("metadata_handle 0x%X", metadata_handle));

    /* Create Request */
    mdm_status  = APIMdmCreateRequest(&request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("request_handle 0x%X", request_handle));

    /* Destroy Request */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_MRDVR_PerformBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_PerformBaseContentData(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_PerformBaseContentData");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_MRDVR_CallbackBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_CallbackBaseContentData(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_CallbackBaseContentData");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}




/******************************************************************************
 *  Function Name : test_MRDVR_GetCountBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_GetCountBaseContentData(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_GetCountBaseContentData");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_BASE_CONTENT_DATA,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_MRDVR_GetSubHandlesBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_GetSubHandlesBaseContentData(void)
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


    MDM_DECLARE_FUNCTION("test_MRDVR_GetSubHandlesBaseContentData");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    MDM_LOG_INFO1(("g_mrdvr_response_handle: 0x%X ", g_mrdvr_response_handle));

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_BASE_CONTENT_DATA,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X ", p_num_objects));


    /* Cancel Request  */
    mdm_status  = APIMdmGetDataSetHandles(
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_BASE_CONTENT_DATA,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                1, /* Start Index */
                                &p_num_objects,
                                metadata_sub_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("g_mrdvr_response_handle: 0x%X metadata_sub_handle: 0x%X p_num_objects: 0x%X",
                    g_mrdvr_response_handle, metadata_sub_handle[0], p_num_objects));

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);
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
 *  Function Name : test_MRDVR_RetrieveBaseContentData
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveBaseContentData(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveBaseContentData");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    printf("\nRETRIEVED DATA\n->SERIES_ID:[0x%X]"
        "\n->EventID:[0x%X],\n->RATING:[0x%X]\n->SCHD_START_TIME:[0x%X]\n->SCHD_DURATION:[0x%X]"
        "\n->HD_FLAG:[0x%X]\n->FINAL_EXPIRY_DATE:[0x%X]\n->content_type:[0x%X]\n->content_source:[0x%X]"
        "\n->content_identifier:[%s]\n->channel_identifier:[%s]\n",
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
        p_data->request_data_ptr.p_base_content_data->channel_identifier);

    /* Parse TITLE System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_base_content_data->title,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    printf("->TITLE:[%s]\n", temp_sys_string);
    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, (char *)MDM_TEST_NAV_TITLE)), 0);

    if(NULL != temp_sys_string)
    {
        MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->series_id, 0x5E41A1);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->event_id, 202);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->parental_rating_info.parental_rating, 0x4A1174);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->broadcast_date_time, 0x5111E);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->duration, 0xD74A1107);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->video_format, API_MDM_CONTENT_VIDEO_FORMAT_HD);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->end_availability, 0xE411DA1E);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->content_type, API_MDM_CONTENT_TYPE_INSTANCE);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_base_content_data->content_source, API_MDM_CONTENT_SOURCE_TYPE_PVR);


    CU_ASSERT_EQUAL((strcmp(p_data->request_data_ptr.p_base_content_data->content_identifier,
                        (char *)MDM_TEST_CONTENT_IDENTIFIER)), 0);

    CU_ASSERT_EQUAL((strcmp(p_data->request_data_ptr.p_base_content_data->channel_identifier,
                        (char *)MDM_TEST_CHANNEL_IDENTIFIER)), 0);

    /* Parse CHANNEL_NAME System String */
    mdm_status = MDM_Utils_DecodeSystemString(
                p_data->request_data_ptr.p_base_content_data->user_nibbles,
                (uint8_t **)&temp_sys_string);
    CU_ASSERT_EQUAL(mdm_status, MDM_INT_STATUS_OK);

    printf("->EPG_INFO_BITS:[%s]\n", temp_sys_string);

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_NAV_EPG_INFO_BITS)), 0);

    if(NULL != temp_sys_string)
    {
        MDM_CTRL_FreeMemory((void *)temp_sys_string);
        temp_sys_string = NULL;
    }

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_GetCountForGenreInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_GetCountForGenreInfo(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_GetCountForGenreInfo");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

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

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_GENRE_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /* Destroy Response Handle  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_MRDVR_GetSubHandlesForGenreInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_GetSubHandlesForGenreInfo(void)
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


    MDM_DECLARE_FUNCTION("test_MRDVR_GetSubHandlesForGenreInfo");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    MDM_LOG_INFO1(("g_mrdvr_response_handle: 0x%X ", g_mrdvr_response_handle));

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_GENRE_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X ", p_num_objects));


    /* Cancel Request  */
    mdm_status  = APIMdmGetDataSetHandles(
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_GENRE_LIST,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                1, /* Start Index */
                                &p_num_objects,
                                metadata_sub_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("g_mrdvr_response_handle: 0x%X metadata_sub_handle: 0x%X p_num_objects: 0x%X",
                    g_mrdvr_response_handle, metadata_sub_handle[0], p_num_objects));

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_MRDVR_RetrieveForGenreInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveForGenreInfo(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveForGenreInfo");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->GENRE:[0x%X],\n->SUB_GENRE:[0x%X]\n",
        p_data->request_data_ptr.p_content_genre->genre,
        p_data->request_data_ptr.p_content_genre->sub_genre));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_genre->genre, 0x6E74E);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_genre->sub_genre, 0x57B6E74E);

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveContentDRMFlags
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveContentDRMFlags(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveContentDRMFlags");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->SELF_HANDLE:[0x%X]\n->IPPV_FLAG:[0x%X]"
        "\n->OPPV_FLAG:[0x%X]\n->DRMFREE_FLAG:[0x%X]\n",
        p_data->request_data_ptr.p_content_drm_flags->self_handle,
        p_data->request_data_ptr.p_content_drm_flags->is_ippv,
        p_data->request_data_ptr.p_content_drm_flags->is_oppv,
        p_data->request_data_ptr.p_content_drm_flags->is_drmFree));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->self_handle, g_mrdvr_response_handle);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->is_ippv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->is_ippv, true);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_content_drm_flags->is_drmFree, false);

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_GetCountForPurchaseInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_GetCountForPurchaseInfo(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_GetCountForPurchaseInfo");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_PURCHASE_INFO,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : test_MRDVR_GetSubHandlesForPurchaseInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_GetSubHandlesForPurchaseInfo(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_GetSubHandlesForPurchaseInfo");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    MDM_LOG_INFO1(("g_mrdvr_response_handle: 0x%X ", g_mrdvr_response_handle));

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_PURCHASE_INFO,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X ", p_num_objects));


    /* Cancel Request  */
    mdm_status  = APIMdmGetDataSetHandles(
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_PURCHASE_INFO,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                1, /* Start Index */
                                &p_num_objects,
                                metadata_sub_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("g_mrdvr_response_handle: 0x%X metadata_sub_handle: 0x%X p_num_objects: 0x%X",
                    g_mrdvr_response_handle, metadata_sub_handle[0], p_num_objects));

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}


/******************************************************************************
 *  Function Name : test_MRDVR_RetrieveForPurchaseInfo
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveForPurchaseInfo(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveForPurchaseInfo");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, "PURCHASE_PACKET")), 0);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_purchase_info->is_purchase_packet_valid, true);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveForBookingType
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveForBookingType(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveForBookingType");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_booking_details->booking_type, API_MDM_BOOKING_TYPE_RECORD);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_booking_details->base_type, API_MDM_BASE_TYPE_DOWNLOAD);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_booking_details->booking_source, API_MDM_BOOKING_SOURCE_SERIES_SIGNUP);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveForRecordStatus
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveForRecordStatus(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveForRecordStatus");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->REC_STATUS:[0x%X],\n->CURRENT_STATUS:[0x%X]\n",
        p_data->request_data_ptr.p_record_details->record_status,
        p_data->request_data_ptr.p_record_details->content_status));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_record_details->record_status, API_MDM_RECORD_STATUS_BOOKED);

    CU_ASSERT_EQUAL(p_data->request_data_ptr.p_record_details->record_status, API_MDM_CONTENT_STATUS_NO_CONTENT);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_TwoMetaDataHandleCreateAndDestroy
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_TwoMetaDataHandleCreateAndDestroy(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_MetadataSet_Handle          metadata_handle1;
    API_MDM_MetadataSet_Handle          metadata_handle2;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;

    MDM_DECLARE_FUNCTION("test_MRDVR_TwoMetaDataHandleCreateAndDestroy");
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
 *  Function Name : test_MRDVR_TwoReqestHandleCreateAndDestroy
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_TwoReqestHandleCreateAndDestroy(void)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                       sys_status = SYSTEMLOCATOR_STATUS_OK;
    API_MDM_Request_Handle              request_handle1;
    API_MDM_Request_Handle              request_handle2;
    API_MDM_METADATA_PROPERTIES         metadata_list[1]; /* BB: array size should be same as num_metadata_prop_items in g_test_richui_tc_input_params */
    uint32_t                            num_strings;
    uint32_t                            num_metadata_items = 0;

    MDM_DECLARE_FUNCTION("test_MRDVR_TwoReqestHandleCreateAndDestroy");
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
 *  Function Name : test_MRDVR_TwoMetaDataHandleOneRequestHandleConfigure
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_TwoMetaDataHandleOneRequestHandleConfigure(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_TwoMetaDataHandleOneRequestHandleConfigure");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle2;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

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
 *  Function Name : test_MRDVR_TwoMetaDataHandleOneRequestHandleConfigureCancelReuse
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_TwoMetaDataHandleOneRequestHandleConfigureCancelReuse(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_TwoMetaDataHandleOneRequestHandleConfigureCancelReuse");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle1,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Request */
    config_param.config_type                                    =
                    API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
    config_param.config_details.config_params.retrieval_type    =
                    API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
    config_param.config_details.config_params.retrieval_source  =
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle2;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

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
 *  Function Name : test_MRDVR_OneMetaDataHandleTwoRequestHandleConfigure
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_OneMetaDataHandleTwoRequestHandleConfigure(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_OneMetaDataHandleTwoRequestHandleConfigure");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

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
 *  Function Name : test_MRDVR_OneMetaDataOneRequestConfigureFilterTwice
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_OneMetaDataOneRequestConfigureFilterTwice(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_OneMetaDataOneRequestConfigureFilterTwice");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle1,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle1;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle1,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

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
 *  Function Name : test_MRDVR_OneMetaDataHandleTwoRequestHandleConfigure
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_OneMetaDataOneRequestConfigureFilterTwiceCancelReuse(void)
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

        MDM_DECLARE_FUNCTION("test_MRDVR_TwoMetaDataHandleOneRequestHandleConfigureCancelReuse");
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
                        API_MDM_RETRIEVAL_SOURCE_MRDVR;
        config_param.config_details.config_params.metadata_handle   =
                        metadata_handle1;
        config_param.config_details.config_params.res_callback      =
            Test_Appl_ResponseCallback;
        config_param.config_details.config_params.p_dataset_id      = NULL;
        config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

        mdm_status = APIMdmConfigureRequest(request_handle1,
                                            &config_param);
        CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

        /* Configure Filter */
        num_filters = 2;

        /* Get Filter Params */
        MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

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
                        API_MDM_RETRIEVAL_SOURCE_MRDVR;
        config_param.config_details.config_params.metadata_handle   =
                        metadata_handle1;
        config_param.config_details.config_params.res_callback      =
            Test_Appl_ResponseCallback;
        config_param.config_details.config_params.p_dataset_id      = NULL;
        config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

        mdm_status = APIMdmConfigureRequest(request_handle1,
                                            &config_param);
        CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

        /* Configure Filter */
        num_filters = 2;

        /* Get Filter Params */
        MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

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
 *  Function Name : test_MRDVR_FreeResponseHandling
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_FreeResponseHandling(void)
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


    MDM_DECLARE_FUNCTION("test_MRDVR_FreeResponseHandling");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

    /* Cancel Request  */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_FreeResponseHandling
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveSynopsis(void)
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


    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveSynopsis");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

/********************** RETRIEVE SYNOPSIS ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_LONG_SYNOPSIS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_LONG_SYNOPSIS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    CU_ASSERT_EQUAL((strcmp(temp_sys_string1, "SHORT_DESCRIPTION")), 0);

    MDM_LOG_INFO1(("\nRETRIEVED DATA\n->LONG_SYNOPSIS:[%s]\n",
                    temp_sys_string2));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string2, "LONG_DESCRIPTION")), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string1);
    temp_sys_string1 = NULL;

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string2);
    temp_sys_string2 = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_FreeResponseHandling
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveContentInstanceDelievery(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveContentInstanceDelievery");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

/********************** RETRIEVE SYNOPSIS ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
                CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_NAV_PLAYBACK_URL)), 0);

                /* Varify Retrieved Values */
                CU_ASSERT_EQUAL(p_data[loop_index].request_data_ptr.p_content_instance->deliverytype,
                                API_MDM_CONTENT_DELIVERY_TYPE_HOME_NETWORK);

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
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveObjectID
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveObjectID(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveObjectID");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);

/********************** RETRIEVE OBJECT ID ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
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
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, "OBJECT_ID")), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrievePDLProperties
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrievePDLProperties(void)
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
    char *                              temp_sys_string = NULL;
    API_MDM_DATA  *                     p_data = NULL;

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrievePDLProperties");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 3;

    metadata_list[0] = API_MDM_METADATA_PDL_ASSET_ID;
    metadata_list[1] = API_MDM_METADATA_PDL_CATALOGUE_ID;
    metadata_list[2] = API_MDM_METADATA_PDL_GROUP_ID;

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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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


/********************** RETRIEVE PDL_ASSET_ID ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_PDL_ASSET_ID,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_PDL_ASSET_ID;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, "OBJECT_ID")), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveProgramID
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveProgramID(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveProgramID");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_PROGRAM_ID,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_PROGRAM_ID;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    CU_ASSERT_EQUAL(event_id, 202);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveChannelName
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveChannelName(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveChannelName");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_CHANNEL_NAME,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_CHANNEL_NAME;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, "CHANNEL_NAME")), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveChannelNumber
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveChannelNumber(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveChannelNumber");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_CHANNEL_NUMBER,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_CHANNEL_NUMBER;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nCHANNEL_NO:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data, 0xCA44E140);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveRecordedStartTime
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveRecordedStartTime(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveRecordedStartTime");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_RECORDED_START_DATE_TIME,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_RECORDED_START_DATE_TIME;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nRECORDED_START_DATE_TIME:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
            MDM_TEST_RECORD_START_DATETIME);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);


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
 *  Function Name : test_MRDVR_RetrieveContentStatus
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveContentStatus(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveContentStatus");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_CONTENT_STATUS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_CONTENT_STATUS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nCONTENT_STATUS:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                    API_MDM_CONTENT_STATUS_NO_CONTENT);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveBookngTime
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveBookngTime(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveBookngTime");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_BOOKING_TIME,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_BOOKING_TIME;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nBOOKING_TIME:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
            MDM_TEST_BOOKING_TIME);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveRecordSize
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveRecordSize(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveRecordSize");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_RECORD_SIZE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_RECORD_SIZE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    CU_ASSERT_EQUAL(mdm_64value.lsb,MDM_TEST_RES_SIZE);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveRecordDuration
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveRecordDuration(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveRecordDuration");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_RECORDED_DURATION,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_RECORDED_DURATION;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nRECORDED_DURATION:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
            MDM_TEST_RECORD_DURATION);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveLastPlaybackPosition
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveLastPlaybackPosition(void)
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


    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveLastPlaybackPosition");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_LAST_PLAYBACK_POSITION,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_LAST_PLAYBACK_POSITION;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    CU_ASSERT_EQUAL(mdm_64value.lsb,MDM_TEST_LAST_PLAYBACK_POS);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveRecordExceptionCode
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveRecordExceptionCode(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveRecordExceptionCode");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_RECORD_EXCEPTION_CODE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_RECORD_EXCEPTION_CODE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nRECORD_EXCEPTION_CODE:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                MDM_TEST_REC_EXCEPTION);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveReminderStatus
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveReminderStatus(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveReminderStatus");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_REMINDER_STATUS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_REMINDER_STATUS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveDownloadStatus
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveDownloadStatus(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveDownloadStatus");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_DOWNLOAD_STATUS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_DOWNLOAD_STATUS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nDOWNLOAD_STATUS:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                API_MDM_DOWNLOAD_STATUS_DOWNLOADING);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveDownloadExceptionCode
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveDownloadExceptionCode(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveDownloadExceptionCode");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_DOWNLOAD_EXCEPTION_CODE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nDOWNLOAD_EXCEPTION_CODE:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                MDM_TEST_DOWNLOAD_EXCEPTION_CODE);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_DiskEstimatedSize
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_DiskEstimatedSize(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_DiskEstimatedSize");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_DISK_ESTIMATED_SIZE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_DISK_ESTIMATED_SIZE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nDISK_ESTIMATED_SIZE:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                MDM_TEST_DISK_ESTIMATED_SIZE);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveServiceType
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveServiceType(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveServiceType");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_SERVICE_TYPE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_SERVICE_TYPE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nSERVICE_TYPE:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                API_MDM_SERVICE_TYPE_DATA_BROADCAST);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrievePDLContentType
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrievePDLContentType(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrievePDLContentType");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_PDL_CONTENT_TYPE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_PDL_CONTENT_TYPE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveOfferId
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveOfferId(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveOfferId");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_OFFER_ID;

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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_OFFER_ID,
                                API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_OFFER_ID;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nAPI_MDM_METADATA_OFFER_ID:[0x%X]\n",
                    *(uint32_t *)p_data->request_data_ptr.p_extended_content_data));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL(*(uint32_t *)p_data->request_data_ptr.p_extended_content_data,
                                      MDM_TEST_NAV_OFFER_ID);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveDiskQuotaName
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveDiskQuotaName(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveDiskQuotaName");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_DISK_QUOTA_NAME,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_DISK_QUOTA_NAME;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_BOOKING_DISK_QUOTA_NAME)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveCRID_Info
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveCRID_Info(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveCRID_Info");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_SIGNUP_CRID_INFO;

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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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


/********************** RETRIEVE SIGNUP_CRID_INFO ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_SIGNUP_CRID_INFO,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_SIGNUP_CRID_INFO;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nSIGNUP_CRID_INFO:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_SIGNUP_CRID_INFO)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveOPPV_Code
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveOPPV_Code(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveOPPV_Code");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_OPPV_OPCODE,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_OPPV_OPCODE;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_OPPV_OPCODE)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveContentURL
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveContentURL(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveContentURL");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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


/********************** RETRIEVE CONTENT_URI ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_CONTENT_URI,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_CONTENT_URI;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nCONTENT_URI:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_CONTENT_URI)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveRestrictedFlag
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_Reported_Viewed(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_Reported_Viewed");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_REPORTED_VIEWED;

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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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


/********************** RETRIEVE CONTENT_URI ********************/

    /* Get Num of Data Set */
    mdm_status  = APIMdmGetNumDataSet(
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_REPORTED_VIEWED,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    p_data->metadata_property_type = API_MDM_METADATA_REPORTED_VIEWED;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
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

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nREPORTED_VIEWED:[%s]\n",
                    temp_sys_string));

    /* Varify Retrieved Values */
    CU_ASSERT_EQUAL((strcmp(temp_sys_string, MDM_TEST_REPORTED_VIEWED)), 0);

    /* Free the memory allocated for System String */
    (void)MDM_CTRL_FreeMemory((void *)temp_sys_string);
    temp_sys_string = NULL;

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveRestrictedFlag
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveRestrictedFlag(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveRestrictedFlag");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_RESTRICTED_FLAG,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE RESTRICTED_FLAG ********************/

    p_data->metadata_property_type = API_MDM_METADATA_RESTRICTED_FLAG;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nRESTRICTED_FLAG:[0x%X",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrievePlayingFlag
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrievePlayingFlag(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrievePlayingFlag");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_PLAYING_FLAG,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE PLAYING_FLAG ********************/

    p_data->metadata_property_type = API_MDM_METADATA_PLAYING_FLAG;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nPLAYING_FLAG:[0x%X",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveKeepFlag
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveKeepFlag(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveKeepFlag");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_KEEP_FLAG,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE KEEP_FLAG ********************/

    p_data->metadata_property_type = API_MDM_METADATA_KEEP_FLAG;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nKEEP_FLAG:[0x%X",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveLockedFlag
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveLockedFlag(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveLockedFlag");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_LOCKED_FLAG,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE LOCKED_FLAG ********************/

    p_data->metadata_property_type = API_MDM_METADATA_LOCKED_FLAG;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nLOCKED_FLAG:[0x%X",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveViewedFlag
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveViewedFlag(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveViewedFlag");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_VIEWED_FLAG,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE VIEWED_FLAG ********************/

    p_data->metadata_property_type = API_MDM_METADATA_VIEWED_FLAG;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nVIEWED_FLAG:[0x%X",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrievePlayingAvailableStatus
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrievePlayingAvailableStatus(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrievePlayingAvailableStatus");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE PLAYBACK_AVAILABLE_STATUS ********************/

    p_data->metadata_property_type = API_MDM_METADATA_PLAYBACK_AVAILABLE_STATUS;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nPLAYBACK_AVAILABLE_STATUS:[0x%X",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_RetrieveIS_FULLY_ViewedFlag
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveIS_FULLY_ViewedFlag(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveIS_FULLY_ViewedFlag");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_IS_FULLY_VIEWED,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE IS_FULLY_VIEWED ********************/

    p_data->metadata_property_type = API_MDM_METADATA_IS_FULLY_VIEWED;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nIS_FULLY_VIEWED:[0x%X]",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_FailureCallback_NAV_NOT_OK
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_RetrieveIS_HEP_PURCHASED(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_RetrieveIS_HEP_PURCHASED");
    MDM_LOG_FN_ENTRY();

    /* Create MetaDataSet for Metadata Properties set */
    num_strings = 0;
    num_metadata_items = 1;

    metadata_list[0] = API_MDM_METADATA_IS_HEP_PURCHASED;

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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_Test_Nav_Callback(NAV_BROWSE_OK);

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
                                g_mrdvr_response_handle,
                                API_MDM_METADATA_IS_HEP_PURCHASED,
                                API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL,
                                &p_num_objects);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_INFO1(("p_num_objects 0x%X", p_num_objects));

    /********************** RETRIEVE IS_FULLY_VIEWED ********************/

    p_data->metadata_property_type = API_MDM_METADATA_IS_HEP_PURCHASED;

    /* Retrieve Metadata Set */
    mdm_status = APIMdmRetrieveMetaData(&g_mrdvr_response_handle,
                                        p_num_objects /* Always its 1 */,
                                        &p_num_objects,
                                        p_data);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);


    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nRETRIEVED DATA\nIS_FULLY_VIEWED:[0x%X]",
        *(bool *)p_data->request_data_ptr.p_extended_content_data));

    CU_ASSERT_EQUAL(*(bool *)p_data->request_data_ptr.p_extended_content_data, true);

    /* Destroy Response  */
    mdm_status  = APIMdmFreeResponse(g_mrdvr_response_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);
    OSTimeDly(20);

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
 *  Function Name : test_MRDVR_FailureCallback_NAV_NOT_OK
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_FailureCallback_NAV_NOT_OK(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_FailureCallback_NAV_NOT_OK");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    g_mrdvr_invalid_response = true;

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_Test_Nav_Callback(NAV_BROWSE_NOT_OK);

    g_mrdvr_invalid_response = false;

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nCALLBACK VALUES\ng_mrdvr_response_handle:[0x%X]\n",
                g_mrdvr_response_handle));

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}





/******************************************************************************
 *  Function Name : test_MRDVR_FailureCallback_NAV_EMPTY
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
void test_MRDVR_FailureCallback_NAV_EMPTY(void)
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

    MDM_DECLARE_FUNCTION("test_MRDVR_FailureCallback_NAV_EMPTY");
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
                    API_MDM_RETRIEVAL_SOURCE_MRDVR;
    config_param.config_details.config_params.metadata_handle   =
                    metadata_handle;
    config_param.config_details.config_params.res_callback      =
        Test_Appl_ResponseCallback;
    config_param.config_details.config_params.p_dataset_id      = NULL;
    config_param.config_details.config_params.user_tag          = MDM_MRDVR_USER_TAG; /* any value */

    mdm_status = APIMdmConfigureRequest(request_handle,
                                        &config_param);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Configure Filter */
    num_filters = 2;

    /* Get Filter Params */
    MDM_MOCK_MRDVR_GetFilterParams(&filter_params[0]);

    mdm_status = APIMdmConfigureFilterParams(request_handle,
                                            num_filters,
                                            &filter_params[0]);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    mdm_status = APIMdmPerformRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    g_mrdvr_invalid_response = true;

    /* Give some time to MDM to process request */
    OSTimeDly(10);
    MDM_Test_Nav_Callback(NAV_BROWSE_EMPTY);

    g_mrdvr_invalid_response = false;

    /********************** Vaidate Data ********************/

    MDM_LOG_INFO1(("\nCALLBACK VALUES\ng_mrdvr_response_handle:[0x%X]\n",
                g_mrdvr_response_handle));

    /* Destroy Request  */
    mdm_status  = APIMdmDestroyRequest(request_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    /* Destroy MetaDataRequest */
    mdm_status  = APIMdmDestroyMetaDataSet(metadata_handle);
    CU_ASSERT_EQUAL(mdm_status, API_MDM_STATUS_OK);

    MDM_LOG_FN_EXIT(mdm_status);
}



/******************************************************************************
 *  Function Name : MDM_MOCK_MRDVR_GetContentIDSysLocator
 *****************************************************************************/
 /*!
 *  \brief     Format: PEM:UDN_str##object_id
 *
 *  \param[in]
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MOCK_MRDVR_GetFilterParams(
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
    filter_params[0].config_info.p_config_value        = (void *)g_content_id_str;

    /* Language filter */
    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    filter_params[1].filter_type                            = API_MDM_FILTER_TYPE_LANGUAGE;
    filter_params[1].config_info.type                       = API_MDM_SET_TYPE_SET;
    filter_params[1].config_info.num_of_values              = 1;
    filter_params[1].config_info.p_config_value             = (void *)&language;
}


/******************************************************************************
 * Function Name : Test_Appl_ResponseCallback
 *
 * Description   : return callback reponse
 *
 * Param         :
 *
 *
 * Return        :
 *
 *****************************************************************************/
void Test_Appl_ResponseCallback(API_MDM_NOTIFY_RESPONSE *response)
{

    MDM_DECLARE_FUNCTION("Test_Appl_ResponseCallback");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Address of response:[0x%X]------ Entry", response));

    if(response != NULL)
    {
        MDM_LOG_INFO1(("\n->request_handle:[0x%X],\n->response_handle:[0x%X],\n->error_response:[0x%X],\n->[API_MDM_STATUS_OK][status]:[0x%X][0x%X],\n->user_tag:[%d]\n",
            response->request_handle,
            response->response_handle,
            response->error_response,
            API_MDM_STATUS_OK,
            response->status,
            response->user_tag));

        if(!g_mrdvr_invalid_response)
        {
            CU_ASSERT_EQUAL(response->user_tag, MDM_MRDVR_USER_TAG);
        }

        g_mrdvr_response_handle = response->response_handle;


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


