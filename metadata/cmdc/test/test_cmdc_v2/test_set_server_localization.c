#include "cmdc_test.h"
#include "test_cmdc_v2.h"

extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;
extern void cmdc_pb_server_set(uint32_t isNull);
extern uint8_t     cmdc_server_loc[256];

extern void CMDC_Set_DrmSchemeFormat(uint32_t drmScheme);

static void Test_cmdc_set_server_location_noCmdcInit(void);
static void Test_cmdc_set_server_location_Null(void);
static void Test_cmdc_set_server_location_twice(void);
static void Test_cmdc_set_localization_noCmdcInit(void);
static void Test_cmdc_set_localization_with_regionId_NULL(void);
static void Test_cmdc_set_localization_nullParam(void);
static void Test_cmdc_set_localization_success(void);
static void Test_cmdc_set_localization_without_catalogueID(void);
static void Test_cmdc_set_clientInfo_invalidParam(void);
static void Test_cmdc_set_clientInfo_noCmdcInit(void);
static void Test_cmdc_set_clientInfo_success(void);
static void Test_cmdc_set_server_location_with_drm_security_scheme(void);
static void Test_cmdc_set_server_location_with_drm_security_scheme_uri_driven(void);
static void Test_cmdc_set_server_location_with_srp_security_scheme(void);
static void Test_cmdc_set_server_location_with_random_security_scheme(void);
static void Test_cmdc_set_server_location_srp_without_auth_server(void);
static void Test_cmdc_set_server_location_srp_without_http(void);
static void Test_cmdc_set_server_location_with_srp_security_scheme_no_http(void);

static void Test_cmdc_set_server_location_Null(void)
{
    SYSTEM_STATUS  status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_server_location_invalidParam");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_PB_SetServerLocation(handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Invalid parameter passed"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_server_location_noCmdcInit(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = (SYSTEMSTRING_Handle)10;

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_server_location_noCmdcInit");

    status = CMDC_API_PB_SetServerLocation(handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC not initialized"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_server_location_twice(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639       sysLang = SYSTEMLANG_NONE;
    uint8_t                 str[] = "http:random";

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_server_location_twice");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_pb_server_set(0);

    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong(str, (uint16_t)strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_API_PB_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        CMDC_TEST_DEBUG(("Trying to set server location twice"));
    }

    SYSTEMSTRING_Destroy(handle);

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_server_location_with_drm_security_scheme(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       sysLang;
    uint8_t                 serv_str[] = "?securityscheme=DRM_SCHEME";
    uint8_t                 str[256] = "";
    CMDC_API_Client_Handle    client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_server_location_with_drm_security_scheme");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    urlgenerate(str,serv_str);

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_Init failed"));
    }
     else if (SYSTEMLANG_MapIso639((uint8_t *)lang_buf, &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong(str, (uint16_t)strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_API_PB_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        status = CMDC_API_Register_Client((char *)"Test", &client_handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        CMDC_TEST_DEBUG(("CMDC_API_Register_Client success"));
		CMDC_Set_DrmSchemeFormat(1);
        status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        config_params.prop_collection_handle = 0U;
        config_params.callback = cmdc_response_listener_Cb;
        config_params.prop_set_id = NULL;
        config_params.user_tag = 20;
        config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
        status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        status=CMDC_API_Perform_Request(request_handle);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        CMDC_Set_DrmSchemeFormat(0);
        sleep(1);
        status = CMDC_API_Cancel_Request(request_handle);

/* To Do : Need to check the response call back status and then assert
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
*/

        status =  CMDC_API_UnRegister_Client(client_handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        SYSTEMSTRING_Destroy(handle);
    }

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}


static void Test_cmdc_set_server_location_with_drm_security_scheme_uri_driven(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    SYSTEMLANG_ISO639       sysLang;
    uint8_t                 serv_str[] = "?securityscheme=DRM_SCHEME&auth_server=http://10.38.7.150:12980";
    uint8_t                 str[256] = "";
    CMDC_API_Client_Handle    client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_server_location_with_drm_security_scheme");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    urlgenerate(str,serv_str);

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_Init failed"));
    }
     else if (SYSTEMLANG_MapIso639((uint8_t *)lang_buf, &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong(str, (uint16_t)strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_API_PB_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        status = CMDC_API_Register_Client((char *)"Test", &client_handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        CMDC_TEST_DEBUG(("CMDC_API_Register_Client success"));
		CMDC_Set_DrmSchemeFormat(2); /* Uri driven */
        status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        config_params.prop_collection_handle = 0U;
        config_params.callback = cmdc_response_listener_Cb;
        config_params.prop_set_id = NULL;
        config_params.user_tag = 20;
        config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
        status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        status=CMDC_API_Perform_Request(request_handle);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        sleep(1);
        CMDC_Set_DrmSchemeFormat(0);
        status = CMDC_API_Cancel_Request(request_handle);

/* To Do : Need to check the response call back status and then assert
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
*/

        status =  CMDC_API_UnRegister_Client(client_handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        SYSTEMSTRING_Destroy(handle);
    }

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_server_location_with_srp_security_scheme(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639       sysLang;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    uint8_t                 serv_str[] = "http://10.201.76.47:8080?securityscheme=HTTP_DIGEST_SRP_SCHEME&auth_server=";
    uint8_t                 str[256] = "";
    CMDC_API_Client_Handle    client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_server_location_with_srp_security_scheme");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    strcpy((char *)str, (char *)serv_str);
    strcat((char *)str, (char *)cmdc_server_loc);

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_Init failed"));
    }
     else if (SYSTEMLANG_MapIso639(lang_buf, &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong(str, (uint16_t)strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_API_PB_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        status = CMDC_API_Register_Client((char *)"Test", &client_handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        config_params.prop_collection_handle = 0U;
        config_params.callback = cmdc_response_listener_Cb;
        config_params.prop_set_id = NULL;
        config_params.user_tag = 20;
        config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
        status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        status=CMDC_API_Perform_Request(request_handle);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        sleep(1);
        status = CMDC_API_Cancel_Request(request_handle);

/* To Do : Need to check the response call back status and then assert
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
*/

        status =  CMDC_API_UnRegister_Client(client_handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        SYSTEMSTRING_Destroy(handle);
    }

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_server_location_with_random_security_scheme(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639       sysLang = SYSTEMLANG_NONE;
    uint8_t                 str[] = "http://10.201.76.47:8080?securityscheme=RANDOM&auth_server=10.201.76.47:8081";

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_server_location_with_random_security_scheme");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

     if (SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong(str, (uint16_t)strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_API_PB_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);

        SYSTEMSTRING_Destroy(handle);
    }

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_server_location_srp_without_auth_server(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639       sysLang = SYSTEMLANG_NONE;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    uint8_t                 str[] = "http://10.201.76.47:8080?securityscheme=HTTP_DIGEST_SRP_SCHEME&";

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_server_location_srp_without_auth_server");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

        if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_TEST_DEBUG(("SYSTEMSTRING_Init failed"));
        }

        if(SYSTEMLANG_MapIso639(lang_buf, &sysLang) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }
    else if (SYSTEMSTRING_CreateLong(str, (uint16_t)strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_API_PB_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);

        SYSTEMSTRING_Destroy(handle);
    }

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_server_location_srp_without_http(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639       sysLang = SYSTEMLANG_NONE;
    uint8_t                 str[] = "http://10.201.76.47:8080?securityscheme=HTTP_DIGEST_SRP_SCHEME&auth_server=10.201.76.47:8081";

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_server_location_srp_without_http");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

     if (SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong(str, (uint16_t)strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_API_PB_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        SYSTEMSTRING_Destroy(handle);
    }

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_server_location_with_srp_security_scheme_no_http(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639       sysLang;
    uint8_t                 lang_buf[] = {(uint8_t)'e', (uint8_t)'n', (uint8_t)'g'};
    uint8_t                 serv_str[] = "cmdc?securityscheme=HTTP_DIGEST_SRP_SCHEME&auth_server=";
    uint8_t                 str[256] = "";
    CMDC_API_Client_Handle    client_handle;
    CMDC_API_Request_Handle               request_handle;
    CMDC_API_Request_Config_Params_t      config_params;
    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_server_location_with_srp_security_scheme");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    strcpy((char *)str, (char *)serv_str);
    strcat((char *)str, (char *)cmdc_server_loc);

    if (SYSTEMSTRING_Init() != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_Init failed"));
    }
     else if (SYSTEMLANG_MapIso639(lang_buf, &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong(str, (uint16_t)strlen((char *)str), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &handle) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_API_PB_SetServerLocation(handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        status = CMDC_API_Register_Client((char *)"Test", &client_handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        config_params.prop_collection_handle = 0U;
        config_params.callback = cmdc_response_listener_Cb;
        config_params.prop_set_id = NULL;
        config_params.user_tag = 20;
        config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
        status=CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        status=CMDC_API_Perform_Request(request_handle);
        CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
        sleep(1);
        status = CMDC_API_Cancel_Request(request_handle);

/* To Do : Need to check the response call back status and then assert
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
*/

        status =  CMDC_API_UnRegister_Client(client_handle);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

        SYSTEMSTRING_Destroy(handle);
    }

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_localization_nullParam(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_localization_nullParam");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_PB_SetLocalizationInformation(NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Null parameter passed"));

    /*In any case, config has been read and g_cmdc_catalogue_id has been taken care.*/
    CMDC_TEST_DEBUG(("Test_cmdc_set_localization_nullParam, catalogue Id will be taken from system configuration"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_localization_noCmdcInit(void)
{
    SYSTEM_STATUS  status;
    CMDC_API_PB_Localization_Info_t localizationInfo = {0};

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_localization_noCmdcInit");

    status = CMDC_API_PB_SetLocalizationInformation((CMDC_API_PB_Localization_Info_t *)&localizationInfo);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC not initialized"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_localization_with_regionId_NULL(void)
{
    SYSTEM_STATUS  status;
    CMDC_API_PB_Localization_Info_t localizationInfo = {0};

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_localization_with_regionId_NULL");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    localizationInfo.country = 10;
    localizationInfo.province = 20;
    localizationInfo.city = 30;
    localizationInfo.network_id = 40;
    localizationInfo.catalogue_id = CMDC_API_CATALOG_ID_UNDEFINED;
    localizationInfo.regionID = NULL;

    status = CMDC_API_PB_SetLocalizationInformation((CMDC_API_PB_Localization_Info_t *)&localizationInfo);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_SetLocalizationInformation success"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}
static void Test_cmdc_set_localization_success(void)
{
    SYSTEM_STATUS  status;
    CMDC_API_PB_Localization_Info_t localizationInfo = {0};

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_localization_success");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    localizationInfo.country = 10;
    localizationInfo.province = 20;
    localizationInfo.city = 30;
    localizationInfo.network_id = 40;
    localizationInfo.catalogue_id = (uint32_t)CMDC_API_CATALOG_ID_UNDEFINED;
    localizationInfo.regionID = (uint8_t *)"1~1~1~1";

    status = CMDC_API_PB_SetLocalizationInformation((CMDC_API_PB_Localization_Info_t *)&localizationInfo);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_SetLocalizationInformation success"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}
/*create request with catalogue id from config*/
static void Test_cmdc_set_localization_without_catalogueID(void)
{
    SYSTEM_STATUS  status;
    CMDC_API_PB_Localization_Info_t localizationInfo = {0};
    CMDC_API_Client_Handle           client_handle;
    CMDC_API_Request_Handle          request_handle;
    CMDC_API_Request_Config_Params_t config_params;
    uint8_t                          test_url1[128];
    uint8_t                          *cmdc_url;
    uint8_t                          test_url[] = "/cmdc?&region=6453~321&catalogueId=cataID";
    uint8_t                          test_url2[] = "/cmdc/region/6453~32";
    uint32_t                         dif;
    SYSTEMLANG_ISO639                default_lang;

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_localization_without_catalogueID");

    cmdc_pb_test_init_all(&client_handle, &default_lang, "1234", "101");

    localizationInfo.country = 10;
    localizationInfo.province = 20;
    localizationInfo.city = 30;
    localizationInfo.network_id = 40;
    localizationInfo.catalogue_id = (uint32_t)CMDC_API_CATALOG_ID_UNDEFINED;
    localizationInfo.regionID = malloc(strlen("6453~321"));
    strcpy((char *)localizationInfo.regionID, "6453~321");

    status = CMDC_API_PB_SetLocalizationInformation((CMDC_API_PB_Localization_Info_t *)&localizationInfo);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_SetLocalizationInformation success"));

    /*calling as CMDC_API_PB_SetLocalizationInformation is called after init*/
    cmdc_updateFreeMemory();

    urlgenerate(test_url1, test_url);

    status = CMDC_API_Create_RequestHandle(client_handle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle Success"));

    config_params.prop_collection_handle = 0U;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL;

    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request Failed"));
    else
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request Success"));

    status = CMDC_URLG_GenerateRequestURL_test(request_handle, &cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    dif = strcmp((char*)cmdc_url,(char*)test_url1);
    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("URL validation Success: catalougeID has been read from CONFIG"));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation Failed, not taken from CONFIG"));
    }

    dif = strcmp((char*)cmdc_url,(char*)test_url2);

    if(0 == dif)
    {
        CMDC_TEST_DEBUG(("URL validation Success: catalougeID has been not been taken from CONFIG"));
    }
    else
    {
        CMDC_TEST_ERROR(("URL validation Failed, neither in config, nor taken properly ERROR"));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    cmdc_pb_destroy_request_response(client_handle, request_handle);

    cmdc_pb_test_destroy_all(client_handle);

    CMDC_TEST_FUNC_EXIT(0);
}
static void Test_cmdc_set_clientInfo_invalidParam(void)
{
    SYSTEM_STATUS  status;
    SYSTEMSTRING_Handle stbId, householdId;

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_clientInfo_invalidParam");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    stbId = SYSTEMSTRING_NULL_HANDLE;
    householdId = SYSTEMSTRING_NULL_HANDLE;
    status = CMDC_API_PB_SetClientInfo(stbId, householdId);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Invalid parameter passed"));

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_clientInfo_noCmdcInit(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     stbId =(SYSTEMSTRING_Handle)10, householdId = (SYSTEMSTRING_Handle)20;

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_clientInfo_noCmdcInit");

    status = CMDC_API_PB_SetClientInfo(stbId, householdId);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC not initialized"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_clientInfo_success(void)
{
    SYSTEM_STATUS           status;
    SYSTEMSTRING_Handle     stbId, householdId;
    uint8_t                 stbIdStr[] = "1234";
    uint8_t                 householdIdStr[] = "5678";
    SYSTEMLANG_ISO639       sysLang = SYSTEMLANG_NONE;

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_clientInfo_success");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong(stbIdStr, (uint16_t)strlen((char *)stbIdStr), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &stbId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else if (SYSTEMSTRING_CreateLong(householdIdStr, (uint16_t)strlen((char *)householdIdStr), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &householdId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        status = CMDC_API_PB_SetClientInfo(stbId, householdId);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        CMDC_TEST_DEBUG(("CMDC_API_SetClientInfo success"));

        SYSTEMSTRING_Destroy(stbId);
        SYSTEMSTRING_Destroy(householdId);
    }

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void Test_cmdc_set_clientInfo_with_invalid_stb_id(void)
{
    SYSTEM_STATUS                    status;
    SYSTEMSTRING_Handle              stbId, householdId;
    uint8_t                          householdIdStr[] = "xyz";
    SYSTEMLANG_ISO639                sysLang = SYSTEMLANG_NONE;
    CMDC_API_Client_Handle           clientHandle;
    CMDC_API_Request_Handle          request_handle;
    CMDC_API_Request_Config_Params_t config_params;
    CMDC_API_Filter_Info_t           *filterInfo = NULL;
    uint8_t                          *cmdc_url;
    uint8_t                          test_url[] = "/cmdc/content?filter=source~ltv&clientId=~abcd~xyz";
    uint32_t                         dif;
    uint8_t                          url_str[300] = "";

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_clientInfo_with_invalid_stb_id");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_pb_server_set(0);

    urlgenerate(url_str,test_url);

    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong(householdIdStr, (uint16_t)strlen((char *)householdIdStr), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &householdId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    stbId = SYSTEMSTRING_NULL_HANDLE;

    status = CMDC_API_PB_SetClientInfo(stbId, householdId);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);

    SYSTEMSTRING_Destroy(householdId);

    status = CMDC_API_Register_Client((char *)"CMDC_TEST", &clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_Create_RequestHandle(clientHandle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_LTV;

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_S_PROFILE_ID;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &(filterInfo[1].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }

    config_params.prop_collection_handle = CMDC_API_INVALID_HANDLE;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }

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
        CMDC_TEST_ERROR(("URL validation : Failed, cmdc_url = %s \n url_str = %s", cmdc_url, url_str));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));


    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo);

    CMDC_TEST_FUNC_EXIT(0);
}


static void Test_cmdc_set_clientInfo_with_invalid_household_id(void)
{
    SYSTEM_STATUS                    status;
    SYSTEMSTRING_Handle              stbId, householdId;
    uint8_t                          stbIdStr[] = "1234";
    SYSTEMLANG_ISO639                sysLang = SYSTEMLANG_NONE;
    CMDC_API_Client_Handle           clientHandle;
    CMDC_API_Request_Handle          request_handle;
    CMDC_API_Request_Config_Params_t config_params;
    CMDC_API_Filter_Info_t           *filterInfo = NULL;
    uint8_t                          *cmdc_url;
    uint8_t                          test_url[] = "/cmdc/content?filter=source~ltv&clientId=1234~abcd~";
    uint32_t                         dif;
    uint8_t                          url_str[300] = "";

    CMDC_TEST_DECLARE_FUNC("Test_cmdc_set_clientInfo_with_invalid_household_id");

    status = CMDC_API_PB_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_pb_server_set(0);

    urlgenerate(url_str,test_url);

    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else if (SYSTEMSTRING_CreateLong(stbIdStr, (uint16_t)strlen((char *)stbIdStr), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &stbId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    householdId = SYSTEMSTRING_NULL_HANDLE;

    status = CMDC_API_PB_SetClientInfo(stbId, householdId);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);

    SYSTEMSTRING_Destroy(stbId);

    status = CMDC_API_Register_Client((char *)"CMDC_TEST", &clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);

    status = CMDC_API_Create_RequestHandle(clientHandle, &request_handle);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Create_RequestHandle : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Create_RequestHandle : Success"));
    }

    filterInfo = CMDC_MALLOC(2 * sizeof(CMDC_API_Filter_Info_t));

    filterInfo[0].filter_param_id  = CMDC_API_FILTER_I_SOURCE;
    filterInfo[0].num_of_values    = 1U;
    filterInfo[0].value.int_value = CMDC_MALLOC(sizeof(uint32_t));
    *(filterInfo[0].value.int_value) = CMDC_API_PB_CONTENT_SOURCE_LTV;

    filterInfo[1].filter_param_id  = CMDC_API_FILTER_S_PROFILE_ID;
    filterInfo[1].num_of_values    = 1U;
    filterInfo[1].value.int_value = CMDC_MALLOC(sizeof(SYSTEMSTRING_Handle));

    if(SYSTEMSTRING_CreateLong((uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &(filterInfo[1].value.str_handle[0])) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    status = CMDC_API_Set_FilterParams(request_handle, 2, filterInfo);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);
    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Set_FilterParams : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Set_FilterParams : Success"));
    }

    config_params.prop_collection_handle = CMDC_API_INVALID_HANDLE;
    config_params.callback = cmdc_response_listener_Cb;
    config_params.prop_set_id = NULL;
    config_params.user_tag = 20;
    config_params.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    status = CMDC_API_Configure_Request(request_handle, CMDC_API_REQUEST_CONFIG_PARAMS, (void *)&config_params);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    if(status != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("CMDC_API_Configure_Request : Failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("CMDC_API_Configure_Request : Success"));
    }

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
        CMDC_TEST_ERROR(("URL validation : Failed, cmdc_url = %s \n url_str = %s", cmdc_url, url_str));
    }

    status = CMDC_URLG_FreeRequestURL_test(cmdc_url);
    CU_ASSERT_EQUAL(CMDC_API_STATUS_OK, status);

    status = CMDC_API_PB_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    free(filterInfo[0].value.int_value);
    free(filterInfo[1].value.int_value);
    free(filterInfo);

    CMDC_TEST_FUNC_EXIT(0);
}

static const char *gTestCaseNames[] =
{
    "Set Server Location without CMDC INIT",
    "Set Server Location Passing NULL Param",
    "Set Server Location Twice",
    "Set Localisation Info without CMDC INIT",
    "Set Localisation Info with RegionID NULL",
    "Set Localisation Info Passing NULL Param",
    "Set Localisation Info SUCCESS",
    "Set Localization Without catalogueID",
    "Set Client Info Passing Invalid Param",
    "Set Client Info without CMDC INIT",
    "Set Client Info SUCCESS",
    "Set client info with invalid stb id",
    "Set client info with invalid household id",
    "set server location with drm security scheme",
    "Set server location with srp security scheme",
    "Set server location with random security scheme",
    "Set server location srp without auth server",
    "Set server location srp without http",
    "Srp sec sheme with no http for auth server"
};

static const CU_TestFunc gSetServerLocalisationTestsArr[] =
{
    Test_cmdc_set_server_location_noCmdcInit,
    Test_cmdc_set_server_location_Null,
    Test_cmdc_set_server_location_twice,
    Test_cmdc_set_localization_noCmdcInit,
    Test_cmdc_set_localization_with_regionId_NULL,
    Test_cmdc_set_localization_nullParam,
    Test_cmdc_set_localization_success,
    Test_cmdc_set_localization_without_catalogueID,
    Test_cmdc_set_clientInfo_invalidParam,
    Test_cmdc_set_clientInfo_noCmdcInit,
    Test_cmdc_set_clientInfo_success,
    Test_cmdc_set_clientInfo_with_invalid_stb_id,
    Test_cmdc_set_clientInfo_with_invalid_household_id,
    Test_cmdc_set_server_location_with_drm_security_scheme,
    Test_cmdc_set_server_location_with_drm_security_scheme_uri_driven,
    Test_cmdc_set_server_location_with_srp_security_scheme,
    Test_cmdc_set_server_location_with_random_security_scheme,
    Test_cmdc_set_server_location_srp_without_auth_server,
    Test_cmdc_set_server_location_srp_without_http,
    Test_cmdc_set_server_location_with_srp_security_scheme_no_http
};

CU_ErrorCode test_v2_cmdc_add_test_suite_set_server_localisation_client_info(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;

    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_set_server_localisation_client_info"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gSetServerLocalisationTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}
