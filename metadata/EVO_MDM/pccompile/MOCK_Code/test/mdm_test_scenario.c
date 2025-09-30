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
*  File Name            : mdm_test_scenario.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file has actual test fuctions.
*
*******************************************************************************/
/* ANSI Includes */
#include <string.h>
#include <stdio.h>
#include <nds/xstd.h>
#include <stdlib.h>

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

/* MDM External Includes */
#include "content_util.h"
/*lint -e760 */
#include "xtvtypes.h"
#include "deviceman.h"
#include "x37_common.h"
#include "x37_client.h"
#include "x37_deviceman.h"
#include "sam.h"

/*lint +e760 */

/* MDM API Includes */
#include "apimdm.h"
#include "apitype.h"
#include "apiofs.h"
#include "sqlite3.h"
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"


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
#include "mdm_tnl_cm_client.h"

#include "mdm_test_internal.h"
#include <assert.h>

#define MDM_TEST_TNL_INDEX_FLAG_BUILD                 (0x001)
#define MDM_TEST_TNL_INDEX_FLAG_REQ_CATALOGUE         (0x002)
#define MDM_TEST_TNL_INDEX_FLAG_REQ_CML               (0x004)
#define MDM_TEST_TNL_INDEX_FLAG_REQ_CML_IN_PROGESS    (0x008)
#define MDM_TEST_TNL_INDEX_FLAG_REGIONID_CHANGE       (0x010)
#define MDM_TEST_TNL_INDEX_FLAG_UPDATE                (0x020)
#define MDM_TEST_TNL_INDEX_FLAG_NEW_SCHEMA_VERSION    (0x040)
#define MDM_TEST_TNL_IMAGE_FLAG_REQ_DOWNLOAD          (0x080)
#define MDM_TEST_TNL_IMAGE_FLAG_HOUSE_KEEPING         (0x100)
#define MDM_TEST_TNL_INDEX_FLAG_CATALOGUEID_CHANGE    (0x200)

MDM_ASSET_PROP_THUMBNAIL_DETAILS                 f_asset_tnl_property;

extern  uint32_t    g_image_count;
extern  uint16_t    g_service_id;
extern  uint16_t    g_dynamic_change_case;
MDM_INT_IMAGE_CATEGORY  g_image_category;
char g_string_cat[30]={0};


void API_MDM_CB_GetImage( uint32_t                   user_context,
                          API_MDM_HANDLE             req_handle,
                          API_MDM_EVENT              event,
                          void *                     payload );

void API_MDM_CB_NoImage( uint32_t                   user_context,
                          API_MDM_HANDLE             req_handle,
                          API_MDM_EVENT              event,
                          void *                     payload );

void API_MDM_CB_GetImage_Failure( uint32_t                   user_context,
                                  API_MDM_HANDLE             req_handle,
                                  API_MDM_EVENT              event,
                                  void *                     payload );

#define MDM_MDXCIM_INDEX_FLAG_BUILD                         (0x0001)
#define MDM_MDXCIM_INDEX_FLAG_REQ_TOC                       (0x0002)
#define MDM_MDXCIM_INDEX_FLAG_REQ_TOC_IN_PROGESS            (0x0004)
#define MDM_MDXCIM_INDEX_FLAG_UPDATE                        (0x0008)
#define MDM_MDXCIM_INDEX_FLAG_NEW_SCHEMA_VERSION            (0x0010)
#define MDM_MDXCIM_INDEX_FLAG_IMAGE_DOWNLOAD_IN_PROGRESS    (0x0020)
#define MDM_MDXCIM_INDEX_FLAG_CONFIGURE_SET                 (0x0040)
#define MDM_MDXCIM_INDEX_FLAG_REGIONID_CHANGED              (0x0080)
#define MDM_INT_LOGO_STATE_ALL_IMAGES_REQUESTED             (0x0100)

typedef struct _MDM_DB_RETRIVE_PARAM_
{
    uint32_t    onid;
    uint32_t    tsid;
    uint32_t    sid;
    uint32_t*   status_flags;
    uint32_t    num_status_flags;
    int32_t*    instance;
    uint32_t*   start_index;
} MDM_DB_RETRIVE_PARAM;


typedef struct _MDM_CHL_PROPERTY_DETAILS_
{
    uint32_t    alarm_retry_handle;
    uint32_t    alarm_cmdc_retry_handle;
    uint32_t    index_flag;
} MDM_CHL_PROPERTY_DETAILS;

static MDM_ALARM_PAYLOAD f_test_alarm_payload;


static MDM_ALARM_PAYLOAD f_test_tnl_alarm_payload;


void Test_CHL_CleanDirectory( )
{
    Test_CleanProcess();

    system("chmod -R 777 ./HDD");
    system("rm -rf ./HDD/*");
    system("rm -rf OFS_Images/*");
}


void Test_TNL_CleanDirectory( )
{
    Test_TNL_CleanProcess();

    system("chmod -R 777 ./HDD");
    system("rm -rf ./HDD/*");
    //system("rm -rf OFS_Images/*");
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 3: Test Case-1
/*---------------------------------------------------------------------------------*/

void Test_APIConfigDataAcqParam_InvalidRetriveType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_LAST;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    localization_info.type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    localization_info.info.config_info.region_id = reg_id_handle;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 3: Test Case-2
/*---------------------------------------------------------------------------------*/
void Test_APIConfigDataAcqParam_InvalidAssetType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_START;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    localization_info.type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    localization_info.info.config_info.region_id = reg_id_handle;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 3: Test Case-3
/*---------------------------------------------------------------------------------*/
void Test_APIConfigDataAcqParam_InvalidAssetProperty(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_UNDEF;

    localization_info.type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    localization_info.info.config_info.region_id = reg_id_handle;


    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 3: Test Case-4
/*---------------------------------------------------------------------------------*/
void Test_APIConfigDataAcqParam_InvalidLocalizationType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    localization_info.type = API_MDM_LOCALIZATION_INFO_UNDEF;
    localization_info.info.config_info.region_id = reg_id_handle;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 3: Test Case-5
/*---------------------------------------------------------------------------------*/
void Test_APIConfigDataAcqParam_InvalidRegionCofig(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "0";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_START;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    localization_info.type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    localization_info.info.config_info.region_id = reg_id_handle;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 3: Test Case-6
/*---------------------------------------------------------------------------------*/
void Test_APIConfigDataAcqParam_NULLParams(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS *    data_config = NULL;
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    localization_info.type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    localization_info.info.config_info.region_id = reg_id_handle;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 3: Test Case-7
/*---------------------------------------------------------------------------------*/
void Test_APIConfigDataAcqParam_MismatchSrcType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_CMDC;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_END;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    localization_info.type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    localization_info.info.config_info.region_id = reg_id_handle;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 4: Test Case-1
/*---------------------------------------------------------------------------------*/
void Test_APIConfigDataAcqParam_ProperValue(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint8_t *                       version_str = "1";
    SYSTEMSTRING_Handle             version_handle;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(version_str,
                                  (uint8_t)strlen((const int8_t *)version_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &version_handle);

    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    localization_info.type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    localization_info.info.config_info.region_id = reg_id_handle;
    localization_info.info.config_info.version = version_handle;
    localization_info.info.config_info.catalogue_id = NULL;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(2000);

    api_mdm_status = SEM_LOCK(6000);


    /* Give some time to MDM to process request */
    OSTimeDly(100);
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 5: Test Case-1
/*---------------------------------------------------------------------------------*/
void Test_APIClearDataAcqParam_NULLParam(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS *   data_config = NULL;

    api_mdm_status = APIMdmClearDataAcquisitionParam(data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 5: Test Case-2
/*---------------------------------------------------------------------------------*/
void Test_APIClearDataAcqParam_InvalidSrcType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    uint32_t                        num_localization = 1;

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_LAST;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;


    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 5: Test Case-3
/*---------------------------------------------------------------------------------*/
void Test_APIClearDataAcqParam_InvalidAssetType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_START;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    api_mdm_status = APIMdmClearDataAcquisitionParam(&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 5: Test Case-4
/*---------------------------------------------------------------------------------*/
void Test_APIClearDataAcqParam_InvalidAssetProperty(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_LAST;

    api_mdm_status = APIMdmClearDataAcquisitionParam(&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 5: Test Case-5
/*---------------------------------------------------------------------------------*/
void Test_APIClearDataAcqParam(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    api_mdm_status = APIMdmClearDataAcquisitionParam(&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_NOT_SUPPORTED);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 6: Test Case-1
/*---------------------------------------------------------------------------------*/
void Test_TNL_RequestMetaData_FGData_NoStorage(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    STATUS                          cu_status = OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_ASSET_CONFIG_PARAMS     asset_data_config = {0};
    API_MDM_ASSET_LOCATOR           locator_details[5];
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             image_uri_handle;

    uint32_t                        loop_count = 0U;
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_HANDLE                  req_handle;
    uint32_t                        num_locator = 1;
    API_MDM_APP_LISTENER            listener = API_MDM_CB_GetImage;
    int8_t*                         image_uri_path_1 = "http://127.0.0.1:8080/1.jpg";
    int8_t*                         image_uri_path_2 = "http://127.0.0.1:8080/2.jpg";
    int8_t*                         image_uri_path_3 = "http://127.0.0.1:8080/3.jpg";
    int8_t*                         image_uri_path_4 = "http://127.0.0.1:8080/4.jpg";
    int8_t*                         image_uri_path_5 = "http://127.0.0.1:8080/5.jpg";
    CU_CONTENT_REFERENCE            content_ref;
    int8_t*                          content_id_1 = "programid://121";
    int8_t*                          content_id_2 = "programid://122";
    int8_t*                          content_id_3 = "programid://123";
    int8_t*                          content_id_4 = "programid://124";
    int8_t*                          content_id_5 = "programid://125";


    int8_t                          content_id[30][5];

    MDM_DECLARE_FUNCTION("Test_TNL_RequestMetaData_FGData_NoStorage");

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    memset(&data_config,0x00,sizeof(data_config));

    asset_data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    asset_data_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    memset(locator_details,0x00,sizeof(API_MDM_ASSET_LOCATOR)* num_locator);

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(image_uri_path_1,
                                  (uint8_t)strlen((const int8_t *)image_uri_path_1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &image_uri_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    locator_details[0].image_uri = image_uri_handle;

    locator_details[0].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    memset(&content_ref,0,sizeof(content_ref));
    content_ref.content_id = content_id_1;
    content_ref.content_instance_id = NULL;
    content_ref.other_identifier = NULL;

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_CMDC,
                              CU_CONTENT_TYPE_VOD,
                              (void *)&content_ref,
                              &locator_details[0].locator.type.content.content_id,
                              MDM_MAX_IDENTIFIER_LENGTH);
    if(ERROR == cu_status)
    {
        MDM_LOG_ERROR(("Error creating the content identifier for conetnet id"));
    }

#if 0
    image_uri_handle = 0;

    sys_status = SYSTEMSTRING_Create(image_uri_path_2,
                                  (uint8_t)strlen((const int8_t *)image_uri_path_2),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &image_uri_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    locator_details[1].image_uri = image_uri_handle;

    locator_details[1].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    memset(&content_ref,0,sizeof(content_ref));
    content_ref.content_id = content_id_1;
    content_ref.content_instance_id = NULL;
    content_ref.other_identifier = NULL;

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_CMDC,
                              CU_CONTENT_TYPE_VOD,
                              (void *)&content_ref,
                              &locator_details[1].locator.type.content.content_id,
                              MDM_MAX_IDENTIFIER_LENGTH);
    if(ERROR == cu_status)
    {
        MDM_LOG_ERROR(("Error creating the content identifier for conetnet id"));
    }


    image_uri_handle = 0;

    sys_status = SYSTEMSTRING_Create(image_uri_path_3,
                                  (uint8_t)strlen((const int8_t *)image_uri_path_3),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &image_uri_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    locator_details[2].image_uri = image_uri_handle;

    locator_details[2].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    memset(&content_ref,0,sizeof(content_ref));
    content_ref.content_id = content_id_3;
    content_ref.content_instance_id = NULL;
    content_ref.other_identifier = NULL;

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_CMDC,
                              CU_CONTENT_TYPE_VOD,
                              (void *)&content_ref,
                              &locator_details[2].locator.type.content.content_id,
                              MDM_MAX_IDENTIFIER_LENGTH);
    if(ERROR == cu_status)
    {
        MDM_LOG_ERROR(("Error creating the content identifier for conetnet id"));
    }

    image_uri_handle = 0;

    sys_status = SYSTEMSTRING_Create(image_uri_path_4,
                                  (uint8_t)strlen((const int8_t *)image_uri_path_4),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &image_uri_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    locator_details[3].image_uri = image_uri_handle;

    locator_details[3].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    memset(&content_ref,0,sizeof(content_ref));
    content_ref.content_id = content_id_4;
    content_ref.content_instance_id = NULL;
    content_ref.other_identifier = NULL;

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_CMDC,
                              CU_CONTENT_TYPE_VOD,
                              (void *)&content_ref,
                              &locator_details[3].locator.type.content.content_id,
                              MDM_MAX_IDENTIFIER_LENGTH);
    if(ERROR == cu_status)
    {
        MDM_LOG_ERROR(("Error creating the content identifier for conetnet id"));
    }



    image_uri_handle = 0;

    sys_status = SYSTEMSTRING_Create(image_uri_path_5,
                                  (uint8_t)strlen((const int8_t *)image_uri_path_5),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &image_uri_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    locator_details[4].image_uri = image_uri_handle;

    locator_details[4].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    memset(&content_ref,0,sizeof(content_ref));
    content_ref.content_id = content_id_5;
    content_ref.content_instance_id = NULL;
    content_ref.other_identifier = NULL;

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_CMDC,
                              CU_CONTENT_TYPE_VOD,
                              (void *)&content_ref,
                              &locator_details[4].locator.type.content.content_id,
                              MDM_MAX_IDENTIFIER_LENGTH);
    if(ERROR == cu_status)
    {
        MDM_LOG_ERROR(("Error creating the content identifier for conetnet id"));
    }

#endif
    data_info.locator_details = locator_details;
    data_info.num_locator = num_locator;
    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_RESET;
    data_info.acqusition_mask =(uint32_t)API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND;

    for(loop_count = 0; loop_count < 1; loop_count++)
    {
        MDM_LOG_INFO1(("request image for content id %s uri %s",
            locator_details[loop_count].locator.type.content.content_id,
            locator_details[loop_count].image_uri));
    }

    api_mdm_status = APIMdmRequestMetaData(
                                      &asset_data_config,
                                      &data_info,
                                      listener,
                                      &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(2000);

}


/* Request Image which is already available with MDM */
void Test_TNL_RequestMetaData_FDDataAvailable_Storage(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    STATUS                          cu_status = OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_ASSET_CONFIG_PARAMS     asset_data_config = {0};
    API_MDM_ASSET_LOCATOR           locator_details[5];
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             image_uri_handle;

    uint32_t                        loop_count = 0U;
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_HANDLE                  req_handle;
    uint32_t                        num_locator = 1;
    API_MDM_APP_LISTENER            listener = API_MDM_CB_GetImage;
    int8_t*                         image_uri_path_1 = "http://127.0.0.1:8080/1.jpg";
    int8_t*                         image_uri_path_2 = "http://127.0.0.1:8080/2.jpg";
    int8_t*                         image_uri_path_3 = "http://127.0.0.1:8080/3.jpg";
    int8_t*                         image_uri_path_4 = "http://127.0.0.1:8080/4.jpg";
    int8_t*                         image_uri_path_5 = "http://127.0.0.1:8080/5.jpg";
    CU_CONTENT_REFERENCE            content_ref;
    int8_t*                          content_id_1 = "programid://121";
    int8_t*                          content_id_2 = "programid://122";
    int8_t*                          content_id_3 = "programid://123";
    int8_t*                          content_id_4 = "programid://124";
    int8_t*                          content_id_5 = "programid://125";


    int8_t                          content_id[30][5];

    MDM_DECLARE_FUNCTION("Test_TNL_RequestMetaData_FGData_NoStorage");

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    memset(&data_config,0x00,sizeof(data_config));

    asset_data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    asset_data_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    memset(locator_details,0x00,sizeof(API_MDM_ASSET_LOCATOR)* num_locator);

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(image_uri_path_1,
                                  (uint8_t)strlen((const int8_t *)image_uri_path_1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &image_uri_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    locator_details[0].image_uri = image_uri_handle;

    locator_details[0].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    memset(&content_ref,0,sizeof(content_ref));
    content_ref.content_id = content_id_1;
    content_ref.content_instance_id = NULL;
    content_ref.other_identifier = NULL;

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_CMDC,
                              CU_CONTENT_TYPE_VOD,
                              (void *)&content_ref,
                              &locator_details[0].locator.type.content.content_id,
                              MDM_MAX_IDENTIFIER_LENGTH);
    if(ERROR == cu_status)
    {
        MDM_LOG_ERROR(("Error creating the content identifier for conetnet id"));
    }

#if 0
    image_uri_handle = 0;

    sys_status = SYSTEMSTRING_Create(image_uri_path_2,
                                  (uint8_t)strlen((const int8_t *)image_uri_path_2),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &image_uri_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    locator_details[1].image_uri = image_uri_handle;

    locator_details[1].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    memset(&content_ref,0,sizeof(content_ref));
    content_ref.content_id = content_id_1;
    content_ref.content_instance_id = NULL;
    content_ref.other_identifier = NULL;

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_CMDC,
                              CU_CONTENT_TYPE_VOD,
                              (void *)&content_ref,
                              &locator_details[1].locator.type.content.content_id,
                              MDM_MAX_IDENTIFIER_LENGTH);
    if(ERROR == cu_status)
    {
        MDM_LOG_ERROR(("Error creating the content identifier for conetnet id"));
    }


    image_uri_handle = 0;

    sys_status = SYSTEMSTRING_Create(image_uri_path_3,
                                  (uint8_t)strlen((const int8_t *)image_uri_path_3),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &image_uri_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    locator_details[2].image_uri = image_uri_handle;

    locator_details[2].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    memset(&content_ref,0,sizeof(content_ref));
    content_ref.content_id = content_id_3;
    content_ref.content_instance_id = NULL;
    content_ref.other_identifier = NULL;

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_CMDC,
                              CU_CONTENT_TYPE_VOD,
                              (void *)&content_ref,
                              &locator_details[2].locator.type.content.content_id,
                              MDM_MAX_IDENTIFIER_LENGTH);
    if(ERROR == cu_status)
    {
        MDM_LOG_ERROR(("Error creating the content identifier for conetnet id"));
    }

    image_uri_handle = 0;

    sys_status = SYSTEMSTRING_Create(image_uri_path_4,
                                  (uint8_t)strlen((const int8_t *)image_uri_path_4),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &image_uri_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    locator_details[3].image_uri = image_uri_handle;

    locator_details[3].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    memset(&content_ref,0,sizeof(content_ref));
    content_ref.content_id = content_id_4;
    content_ref.content_instance_id = NULL;
    content_ref.other_identifier = NULL;

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_CMDC,
                              CU_CONTENT_TYPE_VOD,
                              (void *)&content_ref,
                              &locator_details[3].locator.type.content.content_id,
                              MDM_MAX_IDENTIFIER_LENGTH);
    if(ERROR == cu_status)
    {
        MDM_LOG_ERROR(("Error creating the content identifier for conetnet id"));
    }



    image_uri_handle = 0;

    sys_status = SYSTEMSTRING_Create(image_uri_path_5,
                                  (uint8_t)strlen((const int8_t *)image_uri_path_5),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &image_uri_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    locator_details[4].image_uri = image_uri_handle;

    locator_details[4].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    memset(&content_ref,0,sizeof(content_ref));
    content_ref.content_id = content_id_5;
    content_ref.content_instance_id = NULL;
    content_ref.other_identifier = NULL;

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_CMDC,
                              CU_CONTENT_TYPE_VOD,
                              (void *)&content_ref,
                              &locator_details[4].locator.type.content.content_id,
                              MDM_MAX_IDENTIFIER_LENGTH);
    if(ERROR == cu_status)
    {
        MDM_LOG_ERROR(("Error creating the content identifier for conetnet id"));
    }

#endif
    data_info.locator_details = locator_details;
    data_info.num_locator = num_locator;
    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_RESET;
    data_info.acqusition_mask =(uint32_t)API_MDM_ACQ_MASK_TYPE_ACQUIRE_ON_DEMAND;

    for(loop_count = 0; loop_count < 1; loop_count++)
    {
        MDM_LOG_INFO1(("request image for content id %s uri %s",
            locator_details[loop_count].locator.type.content.content_id,
            locator_details[loop_count].image_uri));
    }

    api_mdm_status = APIMdmRequestMetaData(
                                      &asset_data_config,
                                      &data_info,
                                      listener,
                                      &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(3000);

}


/* Request Image which is not available with MDM */
void Test_TNL_RequestMetaData_FDDataUnAvailable_Storage(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    STATUS                          cu_status = OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_ASSET_CONFIG_PARAMS     asset_data_config = {0};
    API_MDM_ASSET_LOCATOR           locator_details[2];
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             image_uri_handle;

    uint32_t                        loop_count = 0U;
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_HANDLE                  req_handle;
    uint32_t                        num_locator = 2;
    API_MDM_APP_LISTENER            listener = API_MDM_CB_GetImage;
    int8_t*                         image_uri_path_1 = "http://127.0.0.1:8080/90.jpg";
    int8_t*                         image_uri_path_2 = "http://127.0.0.1:8080/91.jpg";
    CU_CONTENT_REFERENCE            content_ref;
    int8_t*                          content_id_1 = "programid://121";
    int8_t*                          content_id_2 = "programid://122";
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1010";
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint8_t *                       version_str = "1";
    SYSTEMSTRING_Handle             version_handle;


    int8_t                          content_id[30][5];

    MDM_DECLARE_FUNCTION("Test_TNL_RequestMetaData_FDDataUnAvailable_Storage");

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    memset(&data_config,0x00,sizeof(data_config));

    asset_data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    asset_data_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    memset(locator_details,0x00,sizeof(API_MDM_ASSET_LOCATOR)* num_locator);

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(image_uri_path_1,
                                  (uint8_t)strlen((const int8_t *)image_uri_path_1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &image_uri_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    locator_details[0].image_uri = image_uri_handle;

    locator_details[0].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    memset(&content_ref,0,sizeof(content_ref));
    content_ref.content_id = content_id_1;
    content_ref.content_instance_id = NULL;
    content_ref.other_identifier = NULL;

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_CMDC,
                              CU_CONTENT_TYPE_VOD,
                              (void *)&content_ref,
                              &locator_details[0].locator.type.content.content_id,
                              MDM_MAX_IDENTIFIER_LENGTH);
    if(ERROR == cu_status)
    {
        MDM_LOG_ERROR(("Error creating the content identifier for conetnet id"));
    }


    image_uri_handle = 0;

    sys_status = SYSTEMSTRING_Create(image_uri_path_2,
                                  (uint8_t)strlen((const int8_t *)image_uri_path_2),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &image_uri_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    locator_details[1].image_uri = image_uri_handle;

    locator_details[1].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    memset(&content_ref,0,sizeof(content_ref));
    content_ref.content_id = content_id_1;
    content_ref.content_instance_id = NULL;
    content_ref.other_identifier = NULL;

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_CMDC,
                              CU_CONTENT_TYPE_VOD,
                              (void *)&content_ref,
                              &locator_details[1].locator.type.content.content_id,
                              MDM_MAX_IDENTIFIER_LENGTH);
    if(ERROR == cu_status)
    {
        MDM_LOG_ERROR(("Error creating the content identifier for conetnet id"));
    }

    data_info.locator_details = locator_details;
    data_info.num_locator = num_locator;
    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_RESET;
    data_info.acqusition_mask =(uint32_t)API_MDM_ACQ_MASK_TYPE_TO_BE_STORED;

    for(loop_count = 0; loop_count < num_locator; loop_count++)
    {
        MDM_LOG_INFO1(("request image for content id %s uri %s",
            locator_details[loop_count].locator.type.content.content_id,
            locator_details[loop_count].image_uri));
    }


    g_dynamic_change_case = MDM_TEST_TNL_ACQUISITION;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(version_str,
                                  (uint8_t)strlen((const int8_t *)version_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &version_handle);

    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    localization_info.type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    localization_info.info.config_info.region_id = reg_id_handle;
    localization_info.info.config_info.version = version_handle;
    localization_info.info.config_info.catalogue_id = NULL;

//    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(3000);

    api_mdm_status = APIMdmRequestMetaData(
                                      &asset_data_config,
                                      &data_info,
                                      listener,
                                      &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(3000);

}




/*---------------------------------------------------------------------------------*/
/*                     Suite 6: Test Case-1
/*---------------------------------------------------------------------------------*/
void Test_APIMdmRequestMetaData_NULLDataConfig(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS *   data_config = NULL;
    API_MDM_IMAGE_DATA_INFO         data_info;
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE                  req_handle = 1;
    API_MDM_ASSET_LOCATOR  *        locator_details;

    locator_details = (API_MDM_ASSET_LOCATOR *)malloc(sizeof(API_MDM_ASSET_LOCATOR));

    data_info.locator_details = locator_details;

    api_mdm_status = APIMdmRequestMetaData(
                                        data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 6: Test Case-2
/*---------------------------------------------------------------------------------*/
void Test_APIMdmRequestMetaData_NULLDataInfo(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config;
    API_MDM_IMAGE_DATA_INFO *       data_info = NULL;
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE                  req_handle = 1;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        data_info,
                                        listener,
                                        &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 6: Test Case-3
/*---------------------------------------------------------------------------------*/
void Test_APIMdmRequestMetaData_NULLLocatorDetails(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config = {0};
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE                  req_handle = 1;

    data_info.locator_details = NULL;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 6: Test Case-4
/*---------------------------------------------------------------------------------*/
void Test_APIMdmRequestMetaData_InvalidAssetType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config = {0};
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE                  req_handle = 1;
    API_MDM_ASSET_LOCATOR  *        locator_details;

    locator_details = (API_MDM_ASSET_LOCATOR *)malloc(sizeof(API_MDM_ASSET_LOCATOR));

    data_info.locator_details = locator_details;

    data_config.asset_type                  = API_MDM_ASSET_TYPE_START;
    data_config.asset_property              = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 6: Test Case-5
/*---------------------------------------------------------------------------------*/
void Test_APIMdmRequestMetaData_InvalidAssetProperty(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config = {0};
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE                  req_handle = 1;
    API_MDM_ASSET_LOCATOR  *        locator_details;

    locator_details = (API_MDM_ASSET_LOCATOR *)malloc(sizeof(API_MDM_ASSET_LOCATOR));

    data_info.locator_details = locator_details;

    data_config.asset_type                  = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_property              = API_MDM_ASSET_PROP_TYPE_UNDEF;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 6: Test Case-6
/*---------------------------------------------------------------------------------*/
void Test_APIMdmRequestMetaData_NULLLocatorHandle(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config = {0};
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE                  req_handle = 1;
    API_MDM_ASSET_LOCATOR  *        locator_details;

    data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    locator_details = (API_MDM_ASSET_LOCATOR *)malloc(sizeof(API_MDM_ASSET_LOCATOR));

    data_info.locator_details = locator_details;

    data_config.asset_type                  = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_property              = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    data_info.locator_details->locator.locator_type = API_MDM_LOC_TYPE_START;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 6: Test Case-7
/*---------------------------------------------------------------------------------*/
void Test_APIMdmRequestMetaData_NULLListner(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config = {0};
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_APP_LISTENER            listener = NULL;
    API_MDM_HANDLE                  req_handle = 1;
    API_MDM_ASSET_LOCATOR  *        locator_details;

    data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    locator_details = (API_MDM_ASSET_LOCATOR *)malloc(sizeof(API_MDM_ASSET_LOCATOR));

    data_info.locator_details = locator_details;

    data_info.locator_details->locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 6: Test Case-8
/*---------------------------------------------------------------------------------*/
void Test_APIMdmRequestMetaData_NULLRequestHandle(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config = {0};
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE *                req_handle = NULL;
    API_MDM_ASSET_LOCATOR  *        locator_details;

    data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    locator_details = (API_MDM_ASSET_LOCATOR *)malloc(sizeof(API_MDM_ASSET_LOCATOR));

    data_info.locator_details = locator_details;

    data_info.locator_details->locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        &data_info,
                                        listener,
                                        req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 6: Test Case-9
/*---------------------------------------------------------------------------------*/
void Test_APIMdmRequestMetaData_InvalidLocatorType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config = {0};
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE                  req_handle = 1;
    API_MDM_ASSET_LOCATOR  *        locator_details;

    data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    locator_details = (API_MDM_ASSET_LOCATOR *)malloc(sizeof(API_MDM_ASSET_LOCATOR));

    data_info.locator_details = locator_details;

    data_info.locator_details->locator.locator_type = API_MDM_LOC_TYPE_START;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 7: Test Case-1
/*---------------------------------------------------------------------------------*/
void Test_APIMdmDestroyData_InvalidHandle(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_HANDLE                  req_handle = MDM_CM_INVALID_SESSION_HANDLE;

    api_mdm_status = APIMdmDestroyData(req_handle,NULL);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_NOT_OK);
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 8: Test Case-1
/*---------------------------------------------------------------------------------*/
void Test_APIMdmGetDownloadStatus_InvalidAssetType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     asset_config = {0};
    bool                            status = false;

    asset_config.asset_type     = API_MDM_ASSET_TYPE_START;
    asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    api_mdm_status = APIMdmGetDownloadStatus(asset_config,&status);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 8: Test Case-2
/*---------------------------------------------------------------------------------*/
void Test_APIMdmGetDownloadStatus_InvalidAssetProperty(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     asset_config = {0};
    bool                            status = false;

    asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_UNDEF;

    api_mdm_status = APIMdmGetDownloadStatus(asset_config,&status);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 8: Test Case-3
/*---------------------------------------------------------------------------------*/
void Test_APIMdmGetDownloadStatus_properValue(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     asset_config = {0};
    bool                            status = false;

    asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    api_mdm_status = APIMdmGetDownloadStatus(asset_config,&status);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 10: Test Case-1
/*---------------------------------------------------------------------------------*/
void TEST_Normal_Build(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1010";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint8_t *                       version_str = "1";
    SYSTEMSTRING_Handle             version_handle;

    g_dynamic_change_case = MDM_TEST_TNL_ACQUISITION;
    system("rm -rf ./Media_Files/MediaList_7.nds");
    strcpy(g_string_cat,"_97");
    system("cp ./Media_Files/97urls.nds ./Media_Files/MediaList_7.nds");

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(version_str,
                                  (uint8_t)strlen((const int8_t *)version_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &version_handle);

    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    localization_info.type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    localization_info.info.config_info.region_id = reg_id_handle;
    localization_info.info.config_info.version = version_handle;
    localization_info.info.config_info.catalogue_id = NULL;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    MDM_CM_ProcessClientEvent(MDM_CM_EVENT_INFO_TYPE_SOURCE, MDM_INT_SOURCE_STATUS_ACTIVE);

    /* Give some time to MDM to process request */
    OSTimeDly(5000);

    api_mdm_status = SEM_LOCK(3000);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    MDM_Get_Updated_Event(&event_received);
    CU_ASSERT_EQUAL(event_received, MDM_INT_EV_TOC_DOWNLOAD_COMPLETE);
    printf("event_received: 0x%X\n", event_received);

    /* Give some time to MDM to process request */
    OSTimeDly(1500);
    Test_TNL_CleanDirectory();
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 10: Test Case-2
/*---------------------------------------------------------------------------------*/
void TEST_Normal_SuspendResumeBuild(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1010";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint8_t *                       version_str = "1";
    SYSTEMSTRING_Handle             version_handle;
    bool                            col_status = false;
    uint32_t                        session_handle,
                                    loop_count = 15000,
                                    file_state = 0;

    MDM_DECLARE_FUNCTION("TEST_Normal_SuspendResumeBuild");

    g_dynamic_change_case = MDM_TEST_TNL_ACQUISITION;
    system("rm -rf ./HDD/tnl_toc.db");
    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(version_str,
                                  (uint8_t)strlen((const int8_t *)version_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &version_handle);

    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    localization_info[0].info.config_info.region_id = reg_id_handle;
    localization_info[0].info.config_info.version = version_handle;
    localization_info[0].info.config_info.catalogue_id = NULL;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(6000);

    session_handle = MDM_GET_SESSION_HANDLE(
                                            MDM_DBE_CLIENT_TYPE_TNL,
                                            MDM_CM_SESSION_TYPE_TOC,
                                            0x00,0x00,0x00);


    MDM_CM_ProcessClientEvent( MDM_CM_EVENT_INFO_TYPE_SOURCE,MDM_INT_SOURCE_STATUS_INACTIVE);

    OSTimeDly(500);

    MDM_CM_ProcessClientEvent(MDM_CM_EVENT_INFO_TYPE_SOURCE, MDM_INT_SOURCE_STATUS_ACTIVE);


    /* Give some time to MDM to process request */
    OSTimeDly(5000);

    SEM_LOCK(8000);

    col_status = MDM_TNL_IsDataCollected();

    CU_ASSERT_EQUAL(col_status, true);    /* Give some time to MDM to process request */
    OSTimeDly(5000);
    Test_TNL_CleanDirectory();
}

void Test_TNL_APIMdmSuspendAndResumeDuringTocRequest()
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1010";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle = 0;
    uint32_t                        loop_count;
    MDM_CHL_PROPERTY_DETAILS        asset_property;
    uint32_t                        session_handle;
    uint32_t                        file_state;
    bool                            col_status = false;
    uint8_t *                       version_str = "1";
    SYSTEMSTRING_Handle             version_handle;

    MDM_DECLARE_FUNCTION("Test_TNL_APIMdmSuspendAndResumeDuringTocRequest");

    g_dynamic_change_case = MDM_TEST_TNL_ACQUISITION;
        system("rm -rf ./HDD/tnl_toc.db");
    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(version_str,
                                  (uint8_t)strlen((const int8_t *)version_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &version_handle);

    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    localization_info[0].info.config_info.region_id = reg_id_handle;
    localization_info[0].info.config_info.version = version_handle;
    localization_info[0].info.config_info.catalogue_id = NULL;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(5000);

    api_mdm_status = SEM_LOCK(8000);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(20);

    session_handle =
            MDM_GET_SESSION_HANDLE(
                        MDM_DBE_CLIENT_TYPE_CHL,
                        MDM_CM_SESSION_TYPE_TOC,
                        0x00,0x00,0x00);

    do
    {
        loop_count --;

        /* Give some time to MDM to process request */
        usleep(1);

        file_state = MDM_CM_GetFileState(session_handle);

    } while((!(file_state & MDM_CM_FILE_STATE_TOC_INPROGRESS) && loop_count));

    CU_ASSERT_EQUAL(
                MDM_IS_FLAG_SET(file_state, MDM_CM_FILE_STATE_TOC_INPROGRESS),
                MDM_CM_FILE_STATE_TOC_INPROGRESS);

    MDM_LOG_INFO1(("loopcnt:%d file_state:%u",loop_count, file_state));

    MDM_CM_ProcessClientEvent( MDM_CM_EVENT_INFO_TYPE_SOURCE,MDM_INT_SOURCE_STATUS_INACTIVE);

    OSTimeDly(500);

    MDM_CM_ProcessClientEvent(MDM_CM_EVENT_INFO_TYPE_SOURCE, MDM_INT_SOURCE_STATUS_ACTIVE);

    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    col_status = MDM_TNL_IsDataCollected();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);
    Test_TNL_CleanDirectory();

}


void Test_TNL_SuspendAndResumeDuringImageDownloading()
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1010";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle = 0;
    uint32_t                        loop_count;
    MDM_CHL_PROPERTY_DETAILS        asset_property;
    uint32_t                        session_handle;
    uint32_t                        file_state;
    bool                            col_status = false;
    uint8_t *                       version_str = "1";
    SYSTEMSTRING_Handle             version_handle;

    MDM_DECLARE_FUNCTION("Test_TNL_SuspendAndResumeDuringImageDownloading");

    g_dynamic_change_case = MDM_TEST_TNL_ACQUISITION;
    system("rm -rf ./HDD/tnl_toc.db");
    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(version_str,
                                  (uint8_t)strlen((const int8_t *)version_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &version_handle);

    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    localization_info[0].info.config_info.region_id = reg_id_handle;
    localization_info[0].info.config_info.version = version_handle;
    localization_info[0].info.config_info.catalogue_id = NULL;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(55000);

    api_mdm_status = SEM_LOCK(8000);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(500);

    loop_count = 2500;

    session_handle =
            MDM_GET_SESSION_HANDLE(
                        MDM_DBE_CLIENT_TYPE_CHL,
                        MDM_CM_SESSION_TYPE_BG,
                        0x00,0x00,0x00);
    do
    {
        loop_count --;

        /* Give some time to MDM to process request */
        usleep(100);

        file_state = MDM_CM_GetFileState(session_handle);

    } while((!(file_state & MDM_CM_FILE_STATE_IMAGE_COLLECTION_IN_PROGRESS) && loop_count));

    MDM_LOG_INFO1(("loopcnt:%d",loop_count));

    CU_ASSERT_EQUAL(MDM_IS_FLAG_SET(file_state,
                    MDM_CM_FILE_STATE_IMAGE_COLLECTION_IN_PROGRESS),
                    MDM_CM_FILE_STATE_IMAGE_COLLECTION_IN_PROGRESS);


    MDM_CM_ProcessClientEvent( MDM_CM_EVENT_INFO_TYPE_SOURCE,MDM_INT_SOURCE_STATUS_INACTIVE);

    OSTimeDly(500);

    MDM_CM_ProcessClientEvent( MDM_CM_EVENT_INFO_TYPE_SOURCE,MDM_INT_SOURCE_STATUS_ACTIVE);

    /* Give some time to MDM to process request */
    OSTimeDly(1500);

    col_status = MDM_TNL_GetCacheStatus();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);

    Test_TNL_CleanDirectory();


}


/*---------------------------------------------------------------------------------*/
/*                     Suite 10: Test Case-1
/*---------------------------------------------------------------------------------*/
void TEST_Version_Build(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1010";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint8_t *                       version_str = "1";
    SYSTEMSTRING_Handle             version_handle;
    int i = 1 ;
    uint32_t                        monitor_handle;
    MDM_TNL_ALARM*                  tnl_alarm_info = NULL;
    bool                            col_status = false;

    g_dynamic_change_case = MDM_TEST_TNL_ACQUISITION;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    system("rm -rf ./Media_Files/MediaList_7.nds");
    strcpy(g_string_cat,"_97");
    system("cp ./Media_Files/97urls.nds ./Media_Files/MediaList_7.nds");

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(version_str,
                                  (uint8_t)strlen((const int8_t *)version_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &version_handle);

    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL;

    localization_info.type = API_MDM_LOCALIZATION_INFO_LOCAL_CONFIG;
    localization_info.info.config_info.region_id = reg_id_handle;
    localization_info.info.config_info.version = version_handle;
    localization_info.info.config_info.catalogue_id = NULL;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(1000);

    api_mdm_status = SEM_LOCK(500);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    col_status = MDM_TNL_GetCacheStatus();

    CU_ASSERT_EQUAL(col_status, true);
    printf("complete_status: 0x%X\n", col_status);


    while(i)
    {
        if (true == MDM_TNL_GetCacheStatus())
        {
//            MDM_TNL_GetNextVersionmedialist();
            strcpy(g_string_cat,"_15");
            system("cp ./HDD/MDMTNL/tnl_toc.db ./HDD/MDMTNL/tnl_doc_b4_15.db");

            system("rm -rf ./Media_Files/MediaList_7.nds");

            system("rm -rf ./HDD/MDMTNL/Mlist/");
            fprintf(stderr,"removed 97 urls medialist file");
            system("cp -rf ./Media_Files/15urls.nds ./Media_Files/MediaList_7.nds");
            fprintf(stderr,"copied 15 urls to medialist file");
            i = 0;
        }
        OSTimeDly(100);
    }

    Test_TNL_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);


    MDM_CTRL_AllocateMemory(sizeof(MDM_TNL_ALARM), (void**)&tnl_alarm_info);

    f_test_tnl_alarm_payload.client_type        = MDM_DBE_CLIENT_TYPE_TNL;
    f_test_tnl_alarm_payload.client_user_tag    = (uint32_t)tnl_alarm_info;

    tnl_alarm_info->evt_msg         = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    tnl_alarm_info->session_handle  = MDM_GET_SESSION_HANDLE(
                                                        MDM_DBE_CLIENT_TYPE_TNL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);

    MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)monitor_handle, &f_test_tnl_alarm_payload);
    /* Give some time to MDM to process request */
    OSTimeDly(9000);

    api_mdm_status = SEM_LOCK(500);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    col_status = MDM_TNL_GetCacheStatus();

    CU_ASSERT_EQUAL(col_status, true);
    printf("complete_status: 0x%X\n", col_status);

    i = 1;

    while(i)
    {
        if (true == MDM_TNL_GetCacheStatus())
        {
            system("cp -rf ./HDD/MDMTNL/tnl_toc.db ./HDD/MDMTNL/tnl_doc_b4_30.db");
  //          MDM_TNL_GetNextVersionmedialist();
            strcpy(g_string_cat,"_30");
            system("rm -rf ./Media_Files/MediaList_7.nds");
            system("rm -rf ./HDD/MDMTNL/Mlist/");
            system("cp ./Media_Files/30urls.nds ./Media_Files/MediaList_7.nds");
            i = 0;
        }
    }

    Test_TNL_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);


    MDM_CTRL_AllocateMemory(sizeof(MDM_TNL_ALARM), (void**)&tnl_alarm_info);

    f_test_tnl_alarm_payload.client_type        = MDM_DBE_CLIENT_TYPE_TNL;
    f_test_tnl_alarm_payload.client_user_tag    = (uint32_t)tnl_alarm_info;

    tnl_alarm_info->evt_msg         = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    tnl_alarm_info->session_handle  = MDM_GET_SESSION_HANDLE(
                                                        MDM_DBE_CLIENT_TYPE_TNL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);

    MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)monitor_handle, &f_test_tnl_alarm_payload);

    /* Give some time to MDM to process request */
    OSTimeDly(1000);
    Test_TNL_CleanDirectory();
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 29: Test Case-1
/*---------------------------------------------------------------------------------*/

void Test_CHL_APIConfigDataAcqParam_InvalidRetriveType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_LAST;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info.type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info.info.config_info.region_id = reg_id_handle;
    localization_info.instance = API_MDM_INSTANCE_1;


    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 29: Test Case-2
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIConfigDataAcqParam_InvalidAssetType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_START;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info.type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info.info.config_info.region_id = reg_id_handle;
    localization_info.instance = API_MDM_INSTANCE_1;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 29: Test Case-3
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIConfigDataAcqParam_InvalidAssetProperty(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_UNDEF;

    localization_info.type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info.info.config_info.region_id = reg_id_handle;
    localization_info.instance = API_MDM_INSTANCE_1;


    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 29: Test Case-4
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIConfigDataAcqParam_InvalidLocalizationType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info.type = API_MDM_LOCALIZATION_INFO_UNDEF;
    localization_info.info.config_info.region_id = reg_id_handle;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 29: Test Case-5
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIConfigDataAcqParam_NULLParams(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS *    data_config = NULL;
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    localization_info.type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info.info.config_info.region_id = reg_id_handle;
    localization_info.instance = API_MDM_INSTANCE_1;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 29: Test Case-6
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIConfigDataAcqParam_MismatchSrcType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_CMDC;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info.type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info.info.config_info.region_id = reg_id_handle;
    localization_info.instance = API_MDM_INSTANCE_1;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 29: Test Case-7
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIConfigDataAcqParam_InvalidInstance(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle;
    uint8_t *                       region_id_str = "1000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str,
                                  (uint8_t)strlen((const int8_t *)region_id_str),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info.type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info.info.config_info.region_id = reg_id_handle;
    localization_info.instance = API_MDM_INSTANCE_UNDEF;

    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,&localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-1
/*---------------------------------------------------------------------------------*/
void Test_APIMdmSingleRegionConfig(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    uint32_t                        session_handle;
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;
    bool                            col_status = false;

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    Test_CHL_SetBoxBootUpType(false);

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(3000);

    col_status = MDM_CHL_IsBGCacheComplete();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-2
/*---------------------------------------------------------------------------------*/
void Test_APIMdmSingleRegionConfigWithBoxBootUp(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    uint32_t                        session_handle;
    uint32_t                        event;
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;
    bool                            col_status = false;

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;
    Test_CHL_SetBoxBootUpType(true);

    system("cp *.db ./HDD/");

    session_handle =
            MDM_GET_SESSION_HANDLE(
                        MDM_CM_CLIENT_TYPE_CHL,
                        MDM_CM_SESSION_TYPE_TOC,
                        0x00,0x00,0x00);

    MDM_CM_DestroySession(session_handle);

    event = MDM_INT_EV_VALIDATE_DB_FILE;
    MDM_SET_PRIORITY(event, MDM_EVENT_PRIORITY_TYPE_HIGH);
    MDM_SET_CLIENT_TYPE(event, MDM_CM_CLIENT_TYPE_CHL);

    MDM_PostEventToMDM(event, NULL, 0U);

    OSTimeDly(1000);

    Test_CHL_SetBoxBootUpType(false);

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    col_status = MDM_CHL_IsBGCacheComplete();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-2
/*---------------------------------------------------------------------------------*/
void Test_APIMdmSingleRegionConfigWithMonitorTimeOut(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    uint32_t                        session_handle;
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;
    bool                            col_status = false;

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;
    g_dynamic_change_case = 0;

    Test_CHL_CleanDirectory( );

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    col_status = MDM_CHL_IsBGCacheComplete();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&chl_alarm_info);

    f_test_alarm_payload.client_type        = MDM_CM_CLIENT_TYPE_CHL;
    f_test_alarm_payload.client_user_tag    = (uint32_t)chl_alarm_info;

    chl_alarm_info->evt_msg                  = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    chl_alarm_info->session_handle           = MDM_GET_SESSION_HANDLE(
                                                        MDM_CM_CLIENT_TYPE_CHL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);

    g_dynamic_change_case = MDM_TEST_DYNAMIC_TOC_ERROR_MSG;

    MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)monitor_handle, (uint32_t)&f_test_alarm_payload);

    /* Give some time to MDM to process request */
    OSTimeDly(2000);

    g_dynamic_change_case = 0;

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-3
/*---------------------------------------------------------------------------------*/
void Test_APIMdmRegionIdChanged(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[2] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2002";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    bool                            col_status = false;

    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(4000);

    col_status = MDM_CHL_IsBGCacheComplete( );
    CU_ASSERT_EQUAL(col_status, true);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, 1);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-4
/*---------------------------------------------------------------------------------*/
void Test_APIMdmMultipleRegionConfig(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[2] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    SYSTEMSTRING_Handle             reg_id_handle2;
    uint8_t *                       region_id_str1 = "2000";
    uint8_t *                       region_id_str2 = "2001";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    bool                            col_status = false;

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;
    Test_CHL_SetBoxBootUpType(false);

    Test_CHL_CleanDirectory( );

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str2,
                                  (uint8_t)strlen((const int8_t *)region_id_str2),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle2);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    localization_info[1].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[1].info.config_info.region_id = reg_id_handle2;
    localization_info[1].instance  = API_MDM_INSTANCE_2;

    num_localization = 2;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(5000);

    col_status = MDM_CHL_IsBGCacheComplete( );
    CU_ASSERT_EQUAL(col_status, true);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-5
/*---------------------------------------------------------------------------------*/
void Test_APIMdmRegionIdRemoved(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[2] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "0";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    bool                            col_status = false;

    g_service_id = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    col_status = MDM_CHL_IsBGCacheComplete( );
    CU_ASSERT_EQUAL(col_status, true);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, 1);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-6
/*---------------------------------------------------------------------------------*/
void Test_APIMdmSingleRegionConfigAndMonitoring(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;
    bool                            col_status = false;

    Test_CHL_CleanDirectory( );

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);

    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);

    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    col_status = MDM_CHL_IsBGCacheComplete( );
    CU_ASSERT_EQUAL(col_status, true);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&chl_alarm_info);

    f_test_alarm_payload.client_type        = MDM_CM_CLIENT_TYPE_CHL;
    f_test_alarm_payload.client_user_tag    = (uint32_t)chl_alarm_info;

    chl_alarm_info->evt_msg                  = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    chl_alarm_info->session_handle           = MDM_GET_SESSION_HANDLE(
                                                        MDM_CM_CLIENT_TYPE_CHL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);

    MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)monitor_handle, (uint32_t)&f_test_alarm_payload);

    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-7
/*---------------------------------------------------------------------------------*/
void Test_APIMdmMultiRegionConfigAndMonitoring(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[2] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    SYSTEMSTRING_Handle             reg_id_handle2;
    uint8_t *                       region_id_str1 = "2000";
    uint8_t *                       region_id_str2 = "2001";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;
    bool                            col_status = false;

    Test_CHL_CleanDirectory( );

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);

    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);

    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str2,
                                  (uint8_t)strlen((const int8_t *)region_id_str2),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle2);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    localization_info[1].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[1].info.config_info.region_id = reg_id_handle2;
    localization_info[1].instance  = API_MDM_INSTANCE_2;

    num_localization = 2;


    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(4000);

    col_status = MDM_CHL_IsBGCacheComplete( );
    CU_ASSERT_EQUAL(col_status, true);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);


    MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&chl_alarm_info);

    f_test_alarm_payload.client_type        = MDM_CM_CLIENT_TYPE_CHL;
    f_test_alarm_payload.client_user_tag    = (uint32_t)chl_alarm_info;

    chl_alarm_info->evt_msg                  = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    chl_alarm_info->session_handle           = MDM_GET_SESSION_HANDLE(
                                                        MDM_CM_CLIENT_TYPE_CHL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);

    MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)monitor_handle, (uint32_t)&f_test_alarm_payload);

    /* Give some time to MDM to process request */
    OSTimeDly(4000);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-8
/*---------------------------------------------------------------------------------*/
void Test_APIMdmUrlChangesDuringMonitor(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    MDM_DB_RETRIVE_PARAM            retrieve_info= {0};
    MDM_CHL_TOC_SCHEMA              service_info = {0};
    uint8_t                         *image_name = NULL;
    uint8_t *                       region_id_str1 = "2000";
    char                            local_buffer[4] = {0};
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    uint32_t                        loop_count;
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;
    bool                            col_status = false;

    MDM_DECLARE_FUNCTION("Test_APIMdmUrlChangesDuringMonitor");

    Test_CHL_CleanDirectory( );

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);

    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);

    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    col_status = MDM_CHL_IsBGCacheComplete( );
    CU_ASSERT_EQUAL(col_status, true);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;
    g_dynamic_change_case = MDM_TEST_DYNAMIC_URL_CHANGES;

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&chl_alarm_info);

    f_test_alarm_payload.client_type        = MDM_CM_CLIENT_TYPE_CHL;
    f_test_alarm_payload.client_user_tag    = (uint32_t)chl_alarm_info;

    chl_alarm_info->evt_msg                  = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    chl_alarm_info->session_handle           = MDM_GET_SESSION_HANDLE(
                                                        MDM_CM_CLIENT_TYPE_CHL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);

    MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)monitor_handle, (uint32_t)&f_test_alarm_payload);


    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-9
/*---------------------------------------------------------------------------------*/
void Test_APIMdmChannelAddedDuringMonitoring(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;
    bool                            col_status = false;

    MDM_DECLARE_FUNCTION("Test_APIMdmChannelAddedDuringMonitoring");

    Test_CHL_CleanDirectory( );

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);

    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);

    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    col_status = MDM_CHL_IsBGCacheComplete( );
    CU_ASSERT_EQUAL(col_status, true);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;
    g_dynamic_change_case = MDM_TEST_DYNAMIC_SERVICE_ADDITION;

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&chl_alarm_info);

    f_test_alarm_payload.client_type        = MDM_CM_CLIENT_TYPE_CHL;
    f_test_alarm_payload.client_user_tag    = (uint32_t)chl_alarm_info;

    chl_alarm_info->evt_msg                  = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    chl_alarm_info->session_handle           = MDM_GET_SESSION_HANDLE(
                                                        MDM_CM_CLIENT_TYPE_CHL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);

    MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)monitor_handle, (uint32_t)&f_test_alarm_payload);

    /* Give some time to MDM to process request */
    OSTimeDly(2000);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);

    /* 10 services are added dynamically during hk mode */
    CU_ASSERT_EQUAL(row_count,( num_localization * 50) + 10);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-10
/*---------------------------------------------------------------------------------*/
void Test_APIMdmChannelRemovedDuringMonitoring(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;
    bool                            col_status = false;

    MDM_DECLARE_FUNCTION("Test_APIMdmChannelRemovedDuringMonitoring");

    Test_CHL_CleanDirectory( );

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;
    g_dynamic_change_case = 0;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);

    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);

    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(3000);

    col_status = MDM_CHL_IsBGCacheComplete( );
    CU_ASSERT_EQUAL(col_status, true);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;
    g_dynamic_change_case = MDM_TEST_DYNAMIC_SERVICE_DELETION;

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&chl_alarm_info);

    f_test_alarm_payload.client_type        = MDM_CM_CLIENT_TYPE_CHL;
    f_test_alarm_payload.client_user_tag    = (uint32_t)chl_alarm_info;

    chl_alarm_info->evt_msg                  = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    chl_alarm_info->session_handle           = MDM_GET_SESSION_HANDLE(
                                                        MDM_CM_CLIENT_TYPE_CHL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);

    MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)monitor_handle, (uint32_t)&f_test_alarm_payload);

    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);

    /* 10 services are added dynamically during hk mode */
    CU_ASSERT_EQUAL(row_count,( num_localization * 50) - 10);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-11
/*---------------------------------------------------------------------------------*/
void Test_APIMdmChannelAddedRemoveddDuringMonitoring(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;
    bool                            col_status = false;

    MDM_DECLARE_FUNCTION("Test_APIMdmChannelAddedRemoveddDuringMonitoring");

    Test_CHL_CleanDirectory( );

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;
    g_dynamic_change_case = 0;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);

    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);
    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;
    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;
    num_localization = 1;
    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(3000);

    col_status = MDM_CHL_IsBGCacheComplete( );
    CU_ASSERT_EQUAL(col_status, true);
    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);
    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);


    /* Process for Addition */
    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;
    g_dynamic_change_case = MDM_TEST_DYNAMIC_SERVICE_ADDITION;

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&chl_alarm_info);

    f_test_alarm_payload.client_type        = MDM_CM_CLIENT_TYPE_CHL;
    f_test_alarm_payload.client_user_tag    = (uint32_t)chl_alarm_info;

    chl_alarm_info->evt_msg                  = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    chl_alarm_info->session_handle           = MDM_GET_SESSION_HANDLE(
                                                        MDM_CM_CLIENT_TYPE_CHL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);

    MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)monitor_handle, (uint32_t)&f_test_alarm_payload);

    /* Give some time to MDM to process request */
    OSTimeDly(3000);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);

    /* 10 services are added dynamically during hk mode */
    CU_ASSERT_EQUAL(row_count,( num_localization * 50) + 10);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    /* Process for Addition */
    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;
    g_dynamic_change_case = MDM_TEST_DYNAMIC_SERVICE_DELETION;

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&chl_alarm_info);

    f_test_alarm_payload.client_type        = MDM_CM_CLIENT_TYPE_CHL;
    f_test_alarm_payload.client_user_tag    = (uint32_t)chl_alarm_info;

    chl_alarm_info->evt_msg                  = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    chl_alarm_info->session_handle           = MDM_GET_SESSION_HANDLE(
                                                        MDM_CM_CLIENT_TYPE_CHL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);

    MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)monitor_handle, (uint32_t)&f_test_alarm_payload);


    /* Give some time to MDM to process request */
    OSTimeDly(2000);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);

    /* 10 services are added dynamically during hk mode */
    CU_ASSERT_EQUAL(row_count,( num_localization * 50) - 10);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-12
/*---------------------------------------------------------------------------------*/
void Test_APIMdmRetryMode(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    MDM_CHL_PROPERTY_DETAILS        asset_property;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        retry_handle;
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;
    bool                            col_status = false;

    Test_CHL_CleanDirectory( );

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    g_service_id = 1;
    g_image_count = 1;
    g_image_category = MDM_INT_IMAGE_RETRY;
    g_dynamic_change_case = 0U;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
     OSTimeDly(2500);

    MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&chl_alarm_info);

    f_test_alarm_payload.client_type        = MDM_CM_CLIENT_TYPE_CHL;
    f_test_alarm_payload.client_user_tag    = (uint32_t)chl_alarm_info;

    chl_alarm_info->evt_msg                  = MDM_TIMER_EVENTS_RETRY_IMAGES;
    chl_alarm_info->session_handle           = MDM_GET_SESSION_HANDLE(
                                                        MDM_CM_CLIENT_TYPE_CHL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);
    Test_GetRetryAlaramHandle(&retry_handle);

    if(retry_handle)
    {
        g_service_id = 1;
        g_image_count = 1;

        MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)retry_handle, (uint32_t)&f_test_alarm_payload);
        OSTimeDly(2000);
    }
    else
    {
        Test_GetMonitorAlaramHandle(&retry_handle);
        CU_ASSERT_NOT_EQUAL(retry_handle,0U);
    }

    col_status = MDM_CHL_IsBGCacheComplete();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_CHL_CleanDirectory( );

    g_image_category = 0;
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 31: Test Case-1
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmRequestMetaData_NULLDataConfig(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS *   data_config = NULL;
    API_MDM_IMAGE_DATA_INFO         data_info;
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE                  req_handle = 1;
    API_MDM_ASSET_LOCATOR  *        locator_details;

    locator_details = (API_MDM_ASSET_LOCATOR *)malloc(sizeof(API_MDM_ASSET_LOCATOR));

    data_info.locator_details = locator_details;

    api_mdm_status = APIMdmRequestMetaData(
                                        data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);
    free(locator_details);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);

}

/*---------------------------------------------------------------------------------*/
/*                     Suite 31: Test Case-2
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmRequestMetaData_NULLDataInfo(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config;
    API_MDM_IMAGE_DATA_INFO *       data_info = NULL;
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE                  req_handle = 1;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        data_info,
                                        listener,
                                        &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);

}

/*---------------------------------------------------------------------------------*/
/*                     Suite 31: Test Case-3
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmRequestMetaData_NULLLocatorDetails(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config = {0};
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE                  req_handle = 1;

    data_info.locator_details = NULL;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 31: Test Case-4
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmRequestMetaData_InvalidAssetType(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config = {0};
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE                  req_handle = 1;
    API_MDM_ASSET_LOCATOR  *        locator_details;

    locator_details = (API_MDM_ASSET_LOCATOR *)malloc(sizeof(API_MDM_ASSET_LOCATOR));

    data_info.locator_details = locator_details;

    data_config.asset_type                  = API_MDM_ASSET_TYPE_START;
    data_config.asset_property              = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);

    free(locator_details);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 31: Test Case-5
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmRequestMetaData_InvalidAssetProperty(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config = {0};
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE                  req_handle = 1;
    API_MDM_ASSET_LOCATOR  *        locator_details;

    locator_details = (API_MDM_ASSET_LOCATOR *)malloc(sizeof(API_MDM_ASSET_LOCATOR));

    data_info.locator_details = locator_details;

    data_config.asset_type                  = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_property              = API_MDM_ASSET_PROP_TYPE_UNDEF;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);
    free(locator_details);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 31: Test Case-6
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmRequestMetaData_NULLListner(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config = {0};
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_APP_LISTENER            listener = NULL;
    API_MDM_HANDLE                  req_handle = 1;
    API_MDM_ASSET_LOCATOR  *        locator_details;

    data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    locator_details = (API_MDM_ASSET_LOCATOR *)malloc(sizeof(API_MDM_ASSET_LOCATOR));

    data_info.locator_details = locator_details;

    data_info.locator_details->locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);
    free(locator_details);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 31: Test Case-7
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmRequestMetaData_NULLRequestHandle(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_ASSET_CONFIG_PARAMS     data_config = {0};
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_APP_LISTENER            listener;
    API_MDM_HANDLE *                req_handle = NULL;
    API_MDM_ASSET_LOCATOR  *        locator_details;

    data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    locator_details = (API_MDM_ASSET_LOCATOR *)malloc(sizeof(API_MDM_ASSET_LOCATOR));

    data_info.locator_details = locator_details;

    data_info.locator_details->locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

    api_mdm_status = APIMdmRequestMetaData(
                                        &data_config,
                                        &data_info,
                                        listener,
                                        req_handle);
    free(locator_details);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_INVALID_PARAMETER);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 31: Test Case-9
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmRequestMetaData_validServices(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_ASSET_CONFIG_PARAMS     asset_data_config = {0};
    API_MDM_ASSET_LOCATOR           locator_details[5];
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        loop_count = 0U;
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_HANDLE                  req_handle;
    uint32_t                        num_locator = 4;
    bool                            col_status = false;
    API_MDM_APP_LISTENER            listener = API_MDM_CB_GetImage;
    SERVICE_REF                     service_ref = {0};

    MDM_DECLARE_FUNCTION("Test_CHL_APIMdmRequestMetaData_validServices");

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;
    Test_CHL_CleanDirectory( );

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(2000);

    col_status = MDM_CHL_IsBGCacheComplete();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);


    memset(&data_config,0x00,sizeof(data_config));

    asset_data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    asset_data_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    memset(locator_details,0x00,sizeof(API_MDM_ASSET_LOCATOR)* num_locator);

    MDM_LOG_INFO1(("Going to request images"));

    for(loop_count = 0U; loop_count < num_locator; ++loop_count)
    {
        service_ref.original_network_id = 1000;
        service_ref.transport_stream_id = 1001;
        service_ref.service_id = loop_count + 1;

        locator_details[loop_count].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

        CU_CreateContentIdentifier( CU_CONTENT_SOURCE_LOCAL,
                                    CU_CONTENT_TYPE_SERVICE,
                                    (void *)&service_ref,
                                    locator_details[loop_count].locator.type.content.content_id,
                                    MDM_MAX_IDENTIFIER_LENGTH);
    }

    data_info.locator_details = locator_details;
    data_info.num_locator = num_locator;
    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_1;
    data_info.acqusition_mask =(uint32_t)API_MDM_ACQ_MASK_TYPE_TO_BE_STORED;

    api_mdm_status = APIMdmRequestMetaData(
                                        &asset_data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);

    /* Give some time to MDM to process request */
    OSTimeDly(1000);

    api_mdm_status = APIMdmDestroyData(req_handle,NULL);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);
    Test_CHL_CleanDirectory( );
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 31: Test Case-10
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmRequestMetaData_ViaOnDemand(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_ASSET_CONFIG_PARAMS     asset_data_config = {0};
    API_MDM_ASSET_LOCATOR           locator_details[5];
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        loop_count = 0U;
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_HANDLE                  req_handle;
    uint32_t                        num_locator = 4;
    bool                            col_status = false;
    API_MDM_APP_LISTENER            listener = API_MDM_CB_GetImage;
    SERVICE_REF                     service_ref = {0};

    MDM_DECLARE_FUNCTION("Test_CHL_APIMdmRequestMetaData_ViaOnDemand");

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(800);

    memset(&data_config,0x00,sizeof(data_config));

    asset_data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    asset_data_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    memset(locator_details,0x00,sizeof(API_MDM_ASSET_LOCATOR)* num_locator);

    MDM_LOG_INFO1(("Going to request images"));

    for(loop_count = 0U; loop_count < num_locator; ++loop_count)
    {
        service_ref.original_network_id = 1000;
        service_ref.transport_stream_id = 1001;
        service_ref.service_id = loop_count + 46U;

        locator_details[loop_count].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

        CU_CreateContentIdentifier( CU_CONTENT_SOURCE_LOCAL,
                                  CU_CONTENT_TYPE_SERVICE,
                                  (void *)&service_ref,
                                  locator_details[loop_count].locator.type.content.content_id,
                                  MDM_MAX_IDENTIFIER_LENGTH);
    }

    data_info.locator_details = locator_details;
    data_info.num_locator = num_locator;
    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_1;
    data_info.acqusition_mask =(uint32_t)API_MDM_ACQ_MASK_TYPE_TO_BE_STORED;

    api_mdm_status = APIMdmRequestMetaData(
                                      &asset_data_config,
                                      &data_info,
                                      listener,
                                      &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    OSTimeDly(2000);

    api_mdm_status = APIMdmDestroyData(req_handle,NULL);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_CHL_CleanDirectory( );
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 31: Test Case-11
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmRequestMetaData_ViaOnDemandNoStorage(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_ASSET_CONFIG_PARAMS     asset_data_config = {0};
    API_MDM_ASSET_LOCATOR           locator_details[5];
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        loop_count = 0U;
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_HANDLE                  req_handle;
    uint32_t                        num_locator = 4;
    bool                            col_status = false;
    API_MDM_APP_LISTENER            listener = API_MDM_CB_GetImage;
    SERVICE_REF                     service_ref = {0};

    MDM_DECLARE_FUNCTION("Test_CHL_APIMdmRequestMetaData_ViaOnDemandNoStorage");

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(800);

    memset(&data_config,0x00,sizeof(data_config));

    asset_data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    asset_data_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    memset(locator_details,0x00,sizeof(API_MDM_ASSET_LOCATOR)* num_locator);

    MDM_LOG_INFO1(("Going to request images"));

    for(loop_count = 0U; loop_count < num_locator; ++loop_count)
    {
        service_ref.original_network_id = 1000;
        service_ref.transport_stream_id = 1001;
        service_ref.service_id = loop_count + 46U;

        locator_details[loop_count].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

        CU_CreateContentIdentifier( CU_CONTENT_SOURCE_LOCAL,
                                  CU_CONTENT_TYPE_SERVICE,
                                  (void *)&service_ref,
                                  locator_details[loop_count].locator.type.content.content_id,
                                  MDM_MAX_IDENTIFIER_LENGTH);
    }

    data_info.locator_details = locator_details;
    data_info.num_locator = num_locator;
    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_1;

    api_mdm_status = APIMdmRequestMetaData(
                                      &asset_data_config,
                                      &data_info,
                                      listener,
                                      &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(2500);

    api_mdm_status = APIMdmDestroyData(req_handle,NULL);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_CHL_CleanDirectory( );
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 31: Test Case-12
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmRequestMetaData_OnDemandNoServicesMatches(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_ASSET_CONFIG_PARAMS     asset_data_config = {0};
    API_MDM_ASSET_LOCATOR           locator_details[5];
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        loop_count = 0U;
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_HANDLE                  req_handle;
    uint32_t                        num_locator = 4;
    bool                            col_status = false;
    API_MDM_APP_LISTENER            listener = API_MDM_CB_GetImage_Failure;
    SERVICE_REF                     service_ref = {0};

    MDM_DECLARE_FUNCTION("Test_CHL_APIMdmRequestMetaData_OnDemandNoServicesMatches");

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(1500);

    memset(&data_config,0x00,sizeof(data_config));

    asset_data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    asset_data_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    memset(locator_details,0x00,sizeof(API_MDM_ASSET_LOCATOR)* num_locator);

    MDM_LOG_INFO1(("Going to request images"));

    for(loop_count = 0U; loop_count < num_locator; ++loop_count)
    {
        service_ref.original_network_id = 1002;
        service_ref.transport_stream_id = 1002;
        service_ref.service_id = loop_count + 46U;

        locator_details[loop_count].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

        CU_CreateContentIdentifier( CU_CONTENT_SOURCE_LOCAL,
                                  CU_CONTENT_TYPE_SERVICE,
                                  (void *)&service_ref,
                                  locator_details[loop_count].locator.type.content.content_id,
                                  MDM_MAX_IDENTIFIER_LENGTH);
    }

    data_info.locator_details = locator_details;
    data_info.num_locator = num_locator;
    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_1;

    api_mdm_status = APIMdmRequestMetaData(
                                      &asset_data_config,
                                      &data_info,
                                      listener,
                                      &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    /* give some time. because may be requested image might not be downloaded.
     * so, it will take some time to download the requested images
     */
    OSTimeDly(2000);

    api_mdm_status = APIMdmDestroyData(req_handle,NULL);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_CHL_CleanDirectory( );
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 31: Test Case-13
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmRequestMetaData_OnDemandFailure(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_ASSET_CONFIG_PARAMS     asset_data_config = {0};
    API_MDM_ASSET_LOCATOR           locator_details[5];
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        loop_count = 0U;
    uint32_t                        retry_handle;
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_HANDLE                  req_handle;
    uint32_t                        num_locator = 4;
    bool                            col_status = false;
    API_MDM_APP_LISTENER            listener = API_MDM_CB_GetImage_Failure;
    SERVICE_REF                     service_ref = {0};
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;

    MDM_DECLARE_FUNCTION("Test_CHL_APIMdmRequestMetaData_OnDemandFailure");

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    g_image_category = MDM_INT_IMAGE_RETRY;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(2000);

    retry_handle = 0U;
    Test_GetRetryAlaramHandle(&retry_handle);
    CU_ASSERT_NOT_EQUAL(retry_handle,0U);

    MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&chl_alarm_info);

    f_test_alarm_payload.client_type        = MDM_CM_CLIENT_TYPE_CHL;
    f_test_alarm_payload.client_user_tag    = (uint32_t)chl_alarm_info;

    chl_alarm_info->evt_msg                  = MDM_TIMER_EVENTS_RETRY_IMAGES;
    chl_alarm_info->session_handle           = MDM_GET_SESSION_HANDLE(
                                                        MDM_CM_CLIENT_TYPE_CHL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);

    MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)retry_handle, (uint32_t)&f_test_alarm_payload);

    OSTimeDly(1000);

    memset(&data_config,0x00,sizeof(data_config));

    asset_data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    asset_data_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    memset(locator_details,0x00,sizeof(API_MDM_ASSET_LOCATOR)* num_locator);

    MDM_LOG_INFO1(("Going to request images"));

    for(loop_count = 0U; loop_count < num_locator; ++loop_count)
    {
        service_ref.original_network_id = 1000;
        service_ref.transport_stream_id = 1001;
        service_ref.service_id = loop_count + 1U;

        locator_details[loop_count].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

        CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                                   CU_CONTENT_TYPE_SERVICE,
                                   (void *)&service_ref,
                                   locator_details[loop_count].locator.type.content.content_id,
                                   MDM_MAX_IDENTIFIER_LENGTH);
    }

    data_info.locator_details = locator_details;
    data_info.num_locator = num_locator;
    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_1;

    api_mdm_status = APIMdmRequestMetaData(
                                      &asset_data_config,
                                      &data_info,
                                      listener,
                                      &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    /* give some time. because may be requested image might not be downloaded.
     * so, it will take some time to download the requested images
     */
    OSTimeDly(1000);

    api_mdm_status = APIMdmDestroyData(req_handle,NULL);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_CHL_CleanDirectory( );

    g_image_category = 0;
}

void API_MDM_CB_GetImage( uint32_t                   user_context,
                          API_MDM_HANDLE             req_handle,
                          API_MDM_EVENT              event,
                          void *                     payload )
{
    FILE*                       fp;
    uint32_t                    loop_index = 0U;
    API_MDM_PL_DATA_ACQUIRED    *payload_data_acquired = payload;
    uint8_t                     file_name[30] = {0};

    MDM_DECLARE_FUNCTION("API_MDM_CB_GetImage");

    CU_ASSERT_NOT_EQUAL(payload_data_acquired,NULL);
    CU_ASSERT_NOT_EQUAL(event,API_MDM_EVENT_DATA_UNAVAILABLE);

    for(loop_index = 0U; loop_index < payload_data_acquired->num_locators; ++loop_index)
    {
        CU_ASSERT_NOT_EQUAL(payload_data_acquired->data_info[loop_index].data, NULL);
        CU_ASSERT_NOT_EQUAL(payload_data_acquired->data_info[loop_index].size, 0U);

        sprintf(file_name,
               "./HDD/%d",
               loop_index);

        fp = fopen(file_name,"wb");

        if(NULL != fp)
        {
            fwrite(
                    payload_data_acquired->data_info[loop_index].data,
                    payload_data_acquired->data_info[loop_index].size,
                    1,
                    fp);

            fclose(fp);
        }

        MDM_LOG_INFO1(("Retrieved Image Triplet:%s Size:%u data:%x",
                        payload_data_acquired->data_info[loop_index].locator_details.type.content.content_id,
                        payload_data_acquired->data_info[loop_index].size,
                        payload_data_acquired->data_info[loop_index].data));

    }
}

void API_MDM_CB_NoImage( uint32_t                   user_context,
                          API_MDM_HANDLE             req_handle,
                          API_MDM_EVENT              event,
                          void *                     payload )
{
    FILE*                       fp;
    uint32_t                    loop_index = 0U;
    API_MDM_PL_DATA_ACQUIRED    *payload_data_acquired = payload;
    uint8_t                     file_name[30] = {0};

    MDM_DECLARE_FUNCTION("API_MDM_CB_GetImage");

    CU_ASSERT_NOT_EQUAL(payload_data_acquired,NULL);
    CU_ASSERT_NOT_EQUAL(event,API_MDM_EVENT_DATA_AVAILABLE);

    for(loop_index = 0U; loop_index < payload_data_acquired->num_locators; ++loop_index)
    {
        CU_ASSERT_EQUAL(payload_data_acquired->data_info[loop_index].data, NULL);
        CU_ASSERT_EQUAL(payload_data_acquired->data_info[loop_index].size, 0U);

        MDM_LOG_INFO1(("Retrieved Image Triplet:%s Size:%u data:%x",
                        payload_data_acquired->data_info[loop_index].locator_details.type.content.content_id,
                        payload_data_acquired->data_info[loop_index].size,
                        payload_data_acquired->data_info[loop_index].data));

    }
}

void API_MDM_CB_GetImage_Failure( uint32_t                   user_context,
                                  API_MDM_HANDLE             req_handle,
                                  API_MDM_EVENT              event,
                                  void *                     payload )
{
    uint32_t                    loop_index = 0U;
    API_MDM_PL_DATA_ACQUIRED    *payload_data_acquired = payload;

    MDM_DECLARE_FUNCTION("API_MDM_CB_GetImage_Failure");

    CU_ASSERT_NOT_EQUAL(payload_data_acquired,NULL);
    CU_ASSERT_NOT_EQUAL(event,API_MDM_EVENT_DATA_AVAILABLE);

    for(loop_index = 0U; loop_index < payload_data_acquired->num_locators; ++loop_index)
    {
        CU_ASSERT_EQUAL(payload_data_acquired->data_info[loop_index].data, NULL);
        CU_ASSERT_EQUAL(payload_data_acquired->data_info[loop_index].size, 0U);

        MDM_LOG_INFO1(("Retrieved Image Triplet:%s Size:%u data:%x",
                        payload_data_acquired->data_info[loop_index].locator_details.type.content.content_id,
                        payload_data_acquired->data_info[loop_index].size,
                        payload_data_acquired->data_info[loop_index].data));
    }
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 32: Test Case-1
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmSuspendAndResumeDuringTocRequest(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle = 0;
    uint32_t                        loop_count;
    MDM_CHL_PROPERTY_DETAILS        asset_property;
    uint32_t                        session_handle;
    uint32_t                        file_state;
    bool                            col_status = false;

    MDM_DECLARE_FUNCTION("Test_CHL_APIMdmSuspendAndResumeDuringTocRequest");

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;
    loop_count = 2500;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(20);

    session_handle =
            MDM_GET_SESSION_HANDLE(
                        MDM_CM_CLIENT_TYPE_CHL,
                        MDM_CM_SESSION_TYPE_TOC,
                        0x00,0x00,0x00);

    do
    {
        loop_count --;

        /* Give some time to MDM to process request */
        usleep(1);

        file_state = MDM_CM_GetFileState(session_handle);

    } while((!(file_state & MDM_CM_FILE_STATE_TOC_INPROGRESS) && loop_count));

    CU_ASSERT_EQUAL(
                MDM_IS_FLAG_SET(file_state, MDM_CM_FILE_STATE_TOC_INPROGRESS),
                MDM_CM_FILE_STATE_TOC_INPROGRESS);

    MDM_LOG_INFO1(("loopcnt:%d file_state:%u",loop_count, file_state));

    /* as soon as request posted, update channel logo state as SUSPEND */
    MDM_MOCK_OFS_updateEthernetStatus(MODEM_NOT_CONNECTED);

    OSTimeDly(500);

    MDM_MOCK_OFS_updateEthernetStatus(MODEM_IS_CONNECTED);

    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    col_status = MDM_CHL_IsBGCacheComplete();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    Test_CHL_CleanDirectory( );
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 32: Test Case-2
/*---------------------------------------------------------------------------------*/
void SuspendAndResumeDuringImageDownloading(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        loop_count = 2000;
    uint32_t                        monitor_handle = 0;
    MDM_CHL_PROPERTY_DETAILS        asset_property;
    uint32_t                        session_handle;
    uint32_t                        file_state;
    bool                            col_status = false;

    MDM_DECLARE_FUNCTION("SuspendAndResumeDuringImageDownloading");

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(500);

    loop_count = 2500;

    session_handle =
            MDM_GET_SESSION_HANDLE(
                        MDM_CM_CLIENT_TYPE_CHL,
                        MDM_CM_SESSION_TYPE_TOC,
                        0x00,0x00,0x00);
    do
    {
        loop_count --;

        /* Give some time to MDM to process request */
        usleep(100);

        file_state = MDM_CM_GetFileState(session_handle);

    } while((!(file_state & MDM_CM_FILE_STATE_IMAGE_COLLECTION_IN_PROGRESS) && loop_count));

    MDM_LOG_INFO1(("loopcnt:%d",loop_count));

    CU_ASSERT_EQUAL(MDM_IS_FLAG_SET(file_state,
                    MDM_CM_FILE_STATE_IMAGE_COLLECTION_IN_PROGRESS),
                    MDM_CM_FILE_STATE_IMAGE_COLLECTION_IN_PROGRESS);
    MDM_MOCK_OFS_updateEthernetStatus(MODEM_NOT_CONNECTED);

    OSTimeDly(1000);

    MDM_MOCK_OFS_updateEthernetStatus(MODEM_IS_CONNECTED);

    /* Give some time to MDM to process request */
    OSTimeDly(1500);

    col_status = MDM_CHL_IsBGCacheComplete();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    Test_CHL_CleanDirectory( );
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 32: Test Case-3
/*---------------------------------------------------------------------------------*/
void StorageSuspendAndResumeDuringImageDownloading(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        loop_count = 2000;
    uint32_t                        monitor_handle = 0;
    MDM_CHL_PROPERTY_DETAILS        asset_property;
    uint32_t                        session_handle;
    uint32_t                        file_state;
    uint32_t                        event;
    MDM_PL_STORAGE_STATUS           pl_storage;
    bool                            col_status = false;

    MDM_DECLARE_FUNCTION("StorageSuspendAndResumeDuringImageDownloading");

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(500);

    loop_count = 2500;

    session_handle =
            MDM_GET_SESSION_HANDLE(
                        MDM_CM_CLIENT_TYPE_CHL,
                        MDM_CM_SESSION_TYPE_TOC,
                        0x00,0x00,0x00);
    do
    {
        loop_count --;

        /* Give some time to MDM to process request */
        usleep(100);

        file_state = MDM_CM_GetFileState(session_handle);

    } while((!(file_state & MDM_CM_FILE_STATE_IMAGE_COLLECTION_IN_PROGRESS) && loop_count));

    MDM_LOG_INFO1(("loopcnt:%d",loop_count));

    CU_ASSERT_EQUAL(MDM_IS_FLAG_SET(file_state,
                    MDM_CM_FILE_STATE_IMAGE_COLLECTION_IN_PROGRESS),
                    MDM_CM_FILE_STATE_IMAGE_COLLECTION_IN_PROGRESS);


    event = MDM_INT_EV_STORAGE_STATUS;
    MDM_SET_PRIORITY(event, MDM_EVENT_PRIORITY_TYPE_HIGH);
    MDM_SET_CLIENT_TYPE(event, MDM_CM_CLIENT_TYPE_CHL);

    pl_storage.storage_status = MDM_SOURCE_STORAGE_STATUS_INACTIVE;
    MDM_PostEventToMDM(event, &pl_storage, sizeof(MDM_PL_STORAGE_STATUS));

    OSTimeDly(900);

    pl_storage.storage_status = MDM_SOURCE_STORAGE_STATUS_ACTIVE;
    MDM_PostEventToMDM(event, &pl_storage, sizeof(MDM_PL_STORAGE_STATUS));

    /* Give some time to MDM to process request */
    OSTimeDly(1500);

    col_status = MDM_CHL_IsBGCacheComplete();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    Test_CHL_CleanDirectory( );
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 32: Test Case-4
/*---------------------------------------------------------------------------------*/
void StorageSuspendAndResumeDuringOnDemand(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_ASSET_CONFIG_PARAMS     asset_data_config = {0};
    API_MDM_ASSET_LOCATOR           locator_details[5];
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        loop_count = 0U;
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_HANDLE                  req_handle;
    uint32_t                        num_locator = 4;
    bool                            col_status = false;
    API_MDM_APP_LISTENER            listener = API_MDM_CB_NoImage;
    SERVICE_REF                     service_ref = {0};
    uint32_t                        event;
    MDM_PL_STORAGE_STATUS           pl_storage;

    MDM_DECLARE_FUNCTION("StorageSuspendAndResumeDuringOnDemand");

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    col_status = MDM_CHL_IsBGCacheComplete();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    memset(&data_config,0x00,sizeof(data_config));

    asset_data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    asset_data_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    memset(locator_details,0x00,sizeof(API_MDM_ASSET_LOCATOR)* num_locator);

    MDM_LOG_INFO1(("Going to request images"));

    event = MDM_INT_EV_STORAGE_STATUS;
    MDM_SET_PRIORITY(event, MDM_EVENT_PRIORITY_TYPE_HIGH);
    MDM_SET_CLIENT_TYPE(event, MDM_CM_CLIENT_TYPE_CHL);

    pl_storage.storage_status = MDM_SOURCE_STORAGE_STATUS_INACTIVE;
    MDM_PostEventToMDM(event, &pl_storage, sizeof(MDM_PL_STORAGE_STATUS));

    OSTimeDly(900);

    for(loop_count = 0U; loop_count < num_locator; ++loop_count)
    {
        service_ref.original_network_id = 1000;
        service_ref.transport_stream_id = 1001;
        service_ref.service_id = loop_count + 1;

        locator_details[loop_count].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

        CU_CreateContentIdentifier( CU_CONTENT_SOURCE_LOCAL,
                                    CU_CONTENT_TYPE_SERVICE,
                                    (void *)&service_ref,
                                    locator_details[loop_count].locator.type.content.content_id,
                                    MDM_MAX_IDENTIFIER_LENGTH);
    }

    data_info.locator_details = locator_details;
    data_info.num_locator = num_locator;
    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_1;
    data_info.acqusition_mask =(uint32_t)API_MDM_ACQ_MASK_TYPE_TO_BE_STORED;

    api_mdm_status = APIMdmRequestMetaData(
                                        &asset_data_config,
                                        &data_info,
                                        listener,
                                        &req_handle);

    OSTimeDly(1000);

    api_mdm_status = APIMdmDestroyData(req_handle,NULL);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(900);

    event = MDM_INT_EV_STORAGE_STATUS;
    MDM_SET_PRIORITY(event, MDM_EVENT_PRIORITY_TYPE_HIGH);
    MDM_SET_CLIENT_TYPE(event, MDM_CM_CLIENT_TYPE_CHL);

    pl_storage.storage_status = MDM_SOURCE_STORAGE_STATUS_ACTIVE;
    MDM_PostEventToMDM(event, &pl_storage, sizeof(MDM_PL_STORAGE_STATUS));

    OSTimeDly(90);

    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);
    Test_CHL_CleanDirectory( );
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 33: Test Case-1
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmTocErrorResponseFromCMDC(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    MDM_CHL_PROPERTY_DETAILS        asset_property;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    bool                            col_status = false;

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    g_dynamic_change_case = MDM_TEST_DYNAMIC_TOC_ERROR_MSG;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(1500);

    g_dynamic_change_case = 0;

    col_status = MDM_CHL_IsBGCacheComplete();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, 0);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    Test_CHL_CleanDirectory( );
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 33: Test Case-2
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmZeroServicesFromCmdc(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    MDM_CHL_PROPERTY_DETAILS        asset_property;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    bool                            col_status = false;

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    g_dynamic_change_case = MDM_TEST_DYNAMIC_TOC_ZERO_SERVICES;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(500);

    g_dynamic_change_case = 0;

    col_status = MDM_CHL_IsBGCacheComplete();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, 0U);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    Test_CHL_CleanDirectory( );
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 34: Test Case-1
/*---------------------------------------------------------------------------------*/
void Test_APIMdmMimeTypeChangedDuringMonitor(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    uint32_t                        image_index;
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;
    char                            file_name[30];
    bool                            col_status = false;
    FILE*                           fp;

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);

    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);

    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    col_status = MDM_CHL_IsBGCacheComplete( );
    CU_ASSERT_EQUAL(col_status, true);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;
    g_dynamic_change_case = MDM_TEST_DYNAMIC_MIME_TYPE_CHANGES;

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&chl_alarm_info);

    f_test_alarm_payload.client_type        = MDM_CM_CLIENT_TYPE_CHL;
    f_test_alarm_payload.client_user_tag    = (uint32_t)chl_alarm_info;

    chl_alarm_info->evt_msg                  = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    chl_alarm_info->session_handle           = MDM_GET_SESSION_HANDLE(
                                                        MDM_CM_CLIENT_TYPE_CHL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);

    MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)monitor_handle, (uint32_t)&f_test_alarm_payload);


    /* Give some time to MDM to process request */
    OSTimeDly(2000);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    for(image_index = 1U; image_index <= 10; ++image_index)
    {
        sprintf(file_name,"./OFS_Images/%d.png",image_index);

        if( NULL == (fp = fopen(file_name,"r")))
        {
            CU_ASSERT_NOT_EQUAL(1U, 0U);
        }

        fclose(fp);
    }

    g_dynamic_change_case = 0U;

    Test_CHL_CleanDirectory( );
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 35: Test Case-1
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmDestroyDataInvalidHandle(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_HANDLE                  req_handle = MDM_CM_INVALID_SESSION_HANDLE;

    api_mdm_status = APIMdmDestroyData(req_handle,NULL);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_NOT_OK);
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 35: Test Case-2
/*---------------------------------------------------------------------------------*/
void Test_CHL_APIMdmDestroyDataValidHanlde(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_ASSET_CONFIG_PARAMS     asset_data_config = {0};
    API_MDM_ASSET_LOCATOR           locator_details[5];
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        loop_count = 0U;
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    API_MDM_HANDLE                  req_handle;
    uint32_t                        num_locator = 4;
    bool                            col_status = false;
    API_MDM_APP_LISTENER            listener = API_MDM_CB_GetImage;
    SERVICE_REF                     service_ref = {0};

    MDM_DECLARE_FUNCTION("Test_CHL_APIMdmDestroyDataValidHanlde");

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);


    /* Give some time to MDM to process request */
    OSTimeDly(2000);

    memset(&data_config,0x00,sizeof(data_config));

    asset_data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    asset_data_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    memset(locator_details,0x00,sizeof(API_MDM_ASSET_LOCATOR)* num_locator);

    MDM_LOG_INFO1(("Going to request images"));

    for(loop_count = 0U; loop_count < num_locator; ++loop_count)
    {
        service_ref.original_network_id = 1000;
        service_ref.transport_stream_id = 1001;
        service_ref.service_id = loop_count + 46U;

        locator_details[loop_count].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

        CU_CreateContentIdentifier( CU_CONTENT_SOURCE_LOCAL,
                                  CU_CONTENT_TYPE_SERVICE,
                                  (void *)&service_ref,
                                  locator_details[loop_count].locator.type.content.content_id,
                                  MDM_MAX_IDENTIFIER_LENGTH);
    }

    data_info.locator_details = locator_details;
    data_info.num_locator = num_locator;
    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_1;
    data_info.acqusition_mask =(uint32_t)API_MDM_ACQ_MASK_TYPE_TO_BE_STORED;


    api_mdm_status = APIMdmRequestMetaData(
                                      &asset_data_config,
                                      &data_info,
                                      listener,
                                      &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(600);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    api_mdm_status = APIMdmDestroyData(req_handle,NULL);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    OSTimeDly(900);

    SYSTEMSTRING_Destroy(reg_id_handle1);

    Test_CHL_CleanDirectory( );
}

/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-13
/*---------------------------------------------------------------------------------*/
void Test_APIMdmChlOneWayConfig(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_PL_DATA_ACQUIRED        data_acq_info;
    API_MDM_METADATA_CONFIG         metadata_config;
    SERVICE_REF                     service_ref = {0};
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        monitor_handle;
    uint32_t                        session_handle;
    API_MDM_APP_LISTENER            listener = API_MDM_CB_GetImage;
    API_MDM_ASSET_LOCATOR           locator_details[5];
    API_MDM_ASSET_CONFIG_PARAMS     asset_data_config = {0};
    uint32_t                        loop_count = 0U;
    API_MDM_IMAGE_DATA_INFO         data_info = {0};
    uint32_t                        num_locator = 2;
    API_MDM_HANDLE                  req_handle;
    bool                            col_status = false;
    uint32_t                        number_of_services;
    uint32_t                        loop_index;

    MDM_DECLARE_FUNCTION("Test_APIMdmChlOneWayConfig");

    Test_CHL_CleanDirectory( );

    Test_CleanAllDB( );

    Test_CHL_ChangeConfigParams(1);

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;
    Test_CHL_SetBoxBootUpType(false);

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);

    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_SVC_DELIVERY_DESCRIPTOR;
    localization_info[0].info.svc_desc_info.network_id = 10;
    localization_info[0].info.svc_desc_info.ts_id = 11;
    localization_info[0].info.svc_desc_info.service_id = 12;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(2000);

#if 1
    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);

    MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&chl_alarm_info);

    f_test_alarm_payload.client_type        = MDM_CM_CLIENT_TYPE_CHL;
    f_test_alarm_payload.client_user_tag    = (uint32_t)chl_alarm_info;

    chl_alarm_info->evt_msg                 = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    chl_alarm_info->session_handle          = MDM_GET_SESSION_HANDLE(
                                                        MDM_CM_CLIENT_TYPE_CHL,
                                                        MDM_CM_SESSION_TYPE_TOC,
                                                        0x00,0x00,0x00);

    MDM_AlarmCallback((SYSTEMALARM_ALARM_HANDLE)monitor_handle, (uint32_t)&f_test_alarm_payload);

    /* Give some time to MDM to process request */
    OSTimeDly(2000);
#endif /* if 0 */

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, 2);


    MDM_LOG_INFO1(("Going to request images"));

    asset_data_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    asset_data_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    memset(locator_details,0x00,sizeof(API_MDM_ASSET_LOCATOR)* num_locator);

    for(loop_count = 0U; loop_count < num_locator; ++loop_count)
    {
        service_ref.original_network_id = 86;
        service_ref.transport_stream_id = 17;
        service_ref.service_id = loop_count + 90;

        locator_details[loop_count].locator.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

        CU_CreateContentIdentifier(
                        CU_CONTENT_SOURCE_LOCAL,
                        CU_CONTENT_TYPE_SERVICE,
                        (void *)&service_ref,
                        locator_details[loop_count].locator.type.content.content_id,
                        MDM_MAX_IDENTIFIER_LENGTH);
    }

    data_info.locator_details = locator_details;
    data_info.num_locator = num_locator;
    data_info.image_mask = API_MDM_ASSET_IMAGE_MASK_1;
    data_info.acqusition_mask =(uint32_t)API_MDM_ACQ_MASK_TYPE_TO_BE_STORED;

    api_mdm_status = APIMdmRequestMetaData(
                                    &asset_data_config,
                                    &data_info,
                                    listener,
                                    &req_handle);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(1000);

    api_mdm_status = APIMdmDestroyData(req_handle,NULL);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    metadata_config.acqusition_mask = 0U;
    metadata_config.asset_property  = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;
    metadata_config.asset_type      = API_MDM_ASSET_TYPE_IMAGE;
    metadata_config.metadata_type   = API_MDM_METADATA_TYPE_URL;
    metadata_config.image_mask      = 0U;

    data_acq_info.num_locators      = 2;

    data_acq_info.data_info = malloc(sizeof(API_MDM_DATA_INFO) * data_acq_info.num_locators );

    if(data_acq_info.data_info)
    {
        for( loop_index = 0U; loop_index < data_acq_info.num_locators ; ++loop_index)
        {
            data_acq_info.data_info[loop_index].data = malloc(1024 + 8);
            data_acq_info.data_info[loop_index].size = 1024 + 8;
            data_acq_info.data_info[loop_index].locator_details.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

            service_ref.original_network_id = 86;
            service_ref.transport_stream_id = 17;
            service_ref.service_id          = 90 + loop_index;

            CU_CreateContentIdentifier( CU_CONTENT_SOURCE_LOCAL,
                                      CU_CONTENT_TYPE_SERVICE,
                                      (void *)&service_ref,
                                      data_acq_info.data_info[loop_index].locator_details.type.content.content_id,
                                      MDM_MAX_IDENTIFIER_LENGTH);
        }

        api_mdm_status = APIMdmRequestMetaDataSync(&metadata_config, &data_acq_info);
        CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

        for( loop_index = 0U; loop_index < data_acq_info.num_locators ; ++loop_index)
        {
            printf("\n retrived url:%s", data_acq_info.data_info[loop_index].data);
            CU_ASSERT_NOT_EQUAL(data_acq_info.data_info[loop_index].data, NULL);
        }
    }

    free(data_acq_info.data_info);

    Test_CHL_ChangeConfigParams(0);

    Test_CHL_FreeXmlDocument( );

    Test_CleanProcess( );
}


/*---------------------------------------------------------------------------------*/
/*                     Suite 30: Test Case-1
/*---------------------------------------------------------------------------------*/
void Test_APIMdmGetUrls(void)
{
    API_MDM_STATUS                  api_mdm_status = API_MDM_STATUS_OK;
    API_MDM_METADATA_CONFIG         metadata_config;
    API_MDM_PL_DATA_ACQUIRED        data_acq_info;
    API_MDM_MEDIA_CONFIG_PARAMS     data_config = {0};
    SERVICE_REF                     service_ref = {0};
    API_MDM_LOCALIZATION_INFO       localization_info[1] = {0};
    SYSTEMLANG_ISO639               language;
    SYSTEMSTRING_Handle             reg_id_handle1;
    uint8_t *                       region_id_str1 = "2000";
    SYSTEM_STATUS                   sys_status = SYSTEMLOCATOR_STATUS_OK;
    uint32_t                        event_received;
    uint32_t                        num_localization = 1;
    uint32_t                        row_count = 0U;
    uint32_t                        loop_index = 0U;
    uint32_t                        monitor_handle;
    uint32_t                        session_handle;
    MDM_CHL_ALARM*                  chl_alarm_info = NULL;
    bool                            col_status = false;

    /* reset global variable for dynamic change */
    g_service_id = 1;
    g_image_count = 1;

    Test_CHL_SetBoxBootUpType(false);

    sys_status = SYSTEMLANG_MapIso639("eng", &language);
    CU_ASSERT_EQUAL(sys_status, SYSTEMLANG_STATUS_OK);

    sys_status = SYSTEMSTRING_Create(region_id_str1,
                                  (uint8_t)strlen((const int8_t *)region_id_str1),
                                  SYSTEMSTRING_ENCODING_UTF8,
                                  language,
                                  true,
                                  &reg_id_handle1);
    CU_ASSERT_EQUAL(sys_status, SYSTEMSTRING_STATUS_OK);


    data_config.src_type                    = API_MDM_RETRIEVAL_SOURCE_HTTP;
    data_config.asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;
    data_config.asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;

    localization_info[0].type = API_MDM_LOCALIZATION_INFO_REGION_ID;
    localization_info[0].info.config_info.region_id = reg_id_handle1;
    localization_info[0].instance  = API_MDM_INSTANCE_1;

    num_localization = 1;

    /* first time region id added */
    api_mdm_status = APIMdmConfigureDataAcquisitionParam(num_localization,localization_info,&data_config);
    CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

    /* Give some time to MDM to process request */
    OSTimeDly(2500);

    col_status = MDM_CHL_IsBGCacheComplete();
    CU_ASSERT_EQUAL(col_status, true);

    printf("col_status:%u\n", col_status);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_CONFIG);
    CU_ASSERT_EQUAL(row_count, num_localization);

    Test_GetRowCount(&row_count, MDM_FILE_TYPE_BFS_TOC);
    CU_ASSERT_EQUAL(row_count, num_localization * 50);

    Test_GetMonitorAlaramHandle(&monitor_handle);
    CU_ASSERT_NOT_EQUAL(monitor_handle,0U);


    metadata_config.acqusition_mask = 0U;
    metadata_config.asset_property  = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;
    metadata_config.asset_type      = API_MDM_ASSET_TYPE_IMAGE;
    metadata_config.metadata_type   = API_MDM_METADATA_TYPE_URL;
    metadata_config.image_mask      = 0U;

    data_acq_info.num_locators      = 5;

    data_acq_info.data_info = malloc(sizeof(API_MDM_DATA_INFO) * data_acq_info.num_locators );

    if(data_acq_info.data_info)
    {
        for( loop_index = 0U; loop_index < data_acq_info.num_locators ; ++loop_index)
        {
            data_acq_info.data_info[loop_index].data = malloc(1024 + 8);
            data_acq_info.data_info[loop_index].size = 1024 + 8;
            data_acq_info.data_info[loop_index].locator_details.locator_type = API_MDM_LOC_TYPE_CONTENT_IDENTIFIER;

            service_ref.original_network_id = 1000;
            service_ref.transport_stream_id = 1001;
            service_ref.service_id          = loop_index + 1;

            CU_CreateContentIdentifier( CU_CONTENT_SOURCE_LOCAL,
                                      CU_CONTENT_TYPE_SERVICE,
                                      (void *)&service_ref,
                                      data_acq_info.data_info[loop_index].locator_details.type.content.content_id,
                                      MDM_MAX_IDENTIFIER_LENGTH);
        }

        api_mdm_status = APIMdmRequestMetaDataSync(&metadata_config, &data_acq_info);
        CU_ASSERT_EQUAL(api_mdm_status, API_MDM_STATUS_OK);

        for( loop_index = 0U; loop_index < data_acq_info.num_locators ; ++loop_index)
        {
            printf("\n retrived url:%s", data_acq_info.data_info[loop_index].data);
            CU_ASSERT_NOT_EQUAL(data_acq_info.data_info[loop_index].data, NULL);
        }
    }

    free(data_acq_info.data_info);
}

void Test_TNL_GetMonitorAlaramHandle(uint32_t *monitor_handle)
{

}

uint32_t MDM_TNL_GetCacheStatus(void)
{
    return 0;
}

void Test_TNL_CleanProcess( void)
{

}


