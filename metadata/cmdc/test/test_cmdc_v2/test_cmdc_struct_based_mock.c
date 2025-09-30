#include "cmdc_test.h"
#include "test_cmdc_v2.h"

extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;

static void test_cmdc_struct_based(void);

static void test_cmdc_struct_based(void)
{
    SYSTEM_STATUS status;
    CMDC_ClientRegister_Handle clientHandle;
    CMDC_API_Client_Config_Data_t *configDataArr;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Localization_Info_t localizationInfo;

    SYSTEMSTRING_Handle     stbId = 0;
    SYSTEMSTRING_Handle householdId = 0;

    CMDC_API_Classification_Request_t request;
    CMDC_API_Request_Handle  g_request_handle;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_api_init_struct_based"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_Init : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_Init : Success"));

    status = CMDC_API_ConfigureRandomizeTimeRange(0U,1U);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_NOT_SUPPORTED);

    configDataArr = (CMDC_API_Client_Config_Data_t*)malloc(sizeof(CMDC_API_Client_Config_Data_t));
    configDataArr[0].configType = CMDC_API_CLIENT_CONFIG_TYPE_REGISTERED_HANDLE_MULTIPLE_CONTEXT;

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 1U, configDataArr);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_RegisterClientComponent : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_RegisterClientComponent : Success"));

    status = CMDC_API_SetServerLocation(handle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_SetServerLocation : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_SetServerLocation : Success"));

    status = CMDC_API_SetServerDetails(handle,0U,0U);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_SetServerDetails : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_SetServerDetails : Success"));

    localizationInfo.country = 10;
    localizationInfo.province = 20;
    localizationInfo.city = 30;
    localizationInfo.network_id = 40;
    localizationInfo.catalogue_id = CMDC_API_CATALOG_ID_UNDEFINED;

    status = CMDC_API_SetLocalizationInformation(&localizationInfo);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_SetLocalizationInformation : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_SetLocalizationInformation : Success"));
/*
    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    if (SYSTEMSTRING_CreateLong(stbIdStr, (uint16_t)strlen((char *)stbIdStr), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &stbId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else if (SYSTEMSTRING_CreateLong(householdIdStr, (uint16_t)strlen((char *)householdIdStr), SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &householdId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
    */
        status = CMDC_API_SetClientInfo(stbId, householdId);
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
        if(CMDC_API_STATUS_NOT_SUPPORTED != status)
            CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_SetClientInfo : Failed"));
        else
            CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_SetClientInfo : Success"));

    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY, (void *)&request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_Constructor_Request_Object : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_Constructor_Request_Object : Success"));

    status = CMDC_API_Classification_Request(&g_request_handle, clientHandle, NULL, NULL, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_Classification_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_Classification_Request : Success"));

    status = CMDC_API_Popular_Search_Request(&g_request_handle, clientHandle, NULL, NULL, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_Popular_Search_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_Popular_Search_Request : Success"));

    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, NULL, NULL, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_Content_Recommendation_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_Content_Recommendation_Request : Success"));

    status = CMDC_API_Content_Request(&g_request_handle, clientHandle, NULL, NULL, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_Content_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_Content_Request : Success"));

    status = CMDC_API_Promotion_Request(&g_request_handle, clientHandle, NULL, NULL, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_Promotion_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_Promotion_Request : Success"));

    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, NULL, NULL, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_Content_Recommendation_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_Content_Recommendation_Request : Success"));

    status = CMDC_API_Product_Request(&g_request_handle, clientHandle, NULL, NULL, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_Product_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_Product_Request : Success"));

    status = CMDC_API_Schedule_Request(&g_request_handle, clientHandle, NULL, NULL, 0);
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_Schedule_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_Schedule_Request : Success"));

    status = CMDC_API_Service_Request(&g_request_handle, clientHandle,NULL,NULL,22);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_Service_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_Service_Request : Success"));

    status = CMDC_API_Time_Request(&g_request_handle, clientHandle,NULL,NULL,20);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_Time_Request : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_Time_Request : Success"));

    /*check to Monitor callback set or unset with null and a callback*/
    status = CMDC_API_SetErrorMonitorCallback(NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    if(CMDC_API_STATUS_INVALID_PARAMETER != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_SetErrorMonitorCallback : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_SetErrorMonitorCallback : Success"));

    status = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    if(CMDC_API_STATUS_FAILED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_UnsetErrorMonitorCallback : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_UnsetErrorMonitorCallback : Success"));


    status = CMDC_API_CancelRequest(g_request_handle,clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_CancelRequest : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_CancelRequest : Success"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_UnRegisterClientComponent : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_UnRegisterClientComponent : Success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status,CMDC_API_STATUS_NOT_SUPPORTED);
    if(CMDC_API_STATUS_NOT_SUPPORTED != status)
        CMDC_TEST_ERROR(("test_cmdc_struct_based : CMDC_API_Terminate : Failed"));
    else
        CMDC_TEST_DEBUG(("test_cmdc_struct_based : CMDC_API_Terminate : Success"));

    CMDC_TEST_FUNC_EXIT (status);
}


CU_ErrorCode test_v2_cmdc_add_test_suite_SB_mock(CU_pSuite pSuite)
{

    CMDC_TEST_DECLARE_FUNC(("test_v2_cmdc_add_test_suite_SB_mock"));

    if (NULL == CU_add_test(pSuite, "STRUCTURE BASED MOCKS", test_cmdc_struct_based))
    {
        CU_cleanup_registry();
        CU_get_error();
    }

    CMDC_TEST_FUNC_EXIT(0);
    return CUE_SUCCESS;
}


