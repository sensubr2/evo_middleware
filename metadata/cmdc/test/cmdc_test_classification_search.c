#include "cmdc_api.h"
#include "diag_log.h"
#include "cmdc_test.h"
#include "CUnit.h"
#include "Automated.h"
#include "systemconfig.h"

static CMDC_API_Request_Handle g_request_handle;
extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;

static void PrintClassificationSearchResponse(CMDC_API_Classification_Response_t *classification_response)
{
    uint32_t count;

    CMDC_TEST_DECLARE_FUNC(("PrintClassificationSearchResponse"));

    for(count = 0; count < classification_response->num_of_classifications; count++)
    {
        PrintClassification(&classification_response->classifications[count]);
    }
}


static void classificationSearchResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                                   CMDC_API_UserTag          user_tag,
                                                   SYSTEM_STATUS             lStatus,
                                                   CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("classificationSearchResponseListenerCb"));

    switch (lStatus)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved"));
            PrintClassificationSearchResponse(&response->response_tag.classification_response);
            break;

        case CMDC_API_STATUS_PARTIAL:
            CMDC_TEST_DEBUG(("Response partially retrieved"));
            break;

        case  CMDC_API_STATUS_TIMEOUT:
            CMDC_TEST_DEBUG(("Response timedout"));
            break;

        case CMDC_API_STATUS_FAILED:
            CMDC_TEST_DEBUG(("Response retrieval failed"));
            break;

        case CMDC_API_STATUS_INVALID_PARAMETER:
            CMDC_TEST_DEBUG(("Response retrieval failed due to bad requests"));
            break;
    }

    test_cmdc_sem_unlock();

    CMDC_TEST_FUNC_EXIT(0);
}


static void test_cmdc_request_response_ClassificationSearch_SendNullParams(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0U;
    CMDC_API_Classification_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_ClassificationSearch_SendNullParams"));

    lStatus = CMDC_API_Classification_Request(NULL, clientHandle, classificationSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request lStatus = %d", lStatus));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_ClassificationSearch_RequestBeforeCmdcInit(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0U;
    CMDC_API_Classification_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_ClassificationSearch_RequestBeforeCmdcInit"));

    lStatus = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request lStatus = %d", lStatus));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_ClassificationSearch_RequestBeforeServerLocSet(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0U;
    CMDC_API_Classification_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_ClassificationSearch_RequestBeforeServerLocSet"));

    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request lStatus = %d", lStatus));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_ClassificationSearch_SendNullClientHandle(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Classification_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_ClassificationSearch_RequestBeforeServerLocSet"));

    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    lStatus = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request lStatus = %d", lStatus));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_ClassificationSearch_SetNoRequestType(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Classification_Request_t request;
    uint8_t       component_name[] = "TestApp";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_ClassificationSearch_SetNoRequestType"));

    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    lStatus = CMDC_RegisterClientComponent(component_name, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request lStatus = %d", lStatus));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_ClassificationSearch_SetNoChannel(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Classification_Request_t request;
    uint8_t       component_name[] = "TestApp";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_ClassificationSearch_SetNoChannel"));

    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    lStatus = CMDC_RegisterClientComponent(component_name, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH_ON_CHANNEL, &request);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    lStatus = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request lStatus = %d", lStatus));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_ClassificationSearch_SetChannel(void)
{
    SYSTEM_STATUS                                       lStatus;
    CMDC_ClientRegister_Handle                          clientHandle = 0;
    CMDC_API_Classification_Request_t                   request;
    uint8_t                                             component_name[] = "TestApp";
    uint8_t                                             lang_buf[] = { (uint8_t)'e', (uint8_t)'n', (uint8_t)'g' };
    CMDC_API_Classification_Search_OnChannel_Request_t  *classificationSearchOnChannel;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_ClassificationSearch_SetChannel"));

    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    lStatus = CMDC_RegisterClientComponent(component_name, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH_ON_CHANNEL, &request);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    classificationSearchOnChannel = &request.request_tag.classificationSearchOnChannel;

    test_cmdc_create_channel_locator(0x600, 0x5, 0x53, &classificationSearchOnChannel->channel);

    if(SYSTEMLANG_MapIso639(lang_buf, &classificationSearchOnChannel->lang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }

    lStatus = CMDC_API_Classification_Request(&g_request_handle, clientHandle, classificationSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Classification_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);

}

const char *gTestCaseNames[] =
{
    "REQ WITH NULL PARAMS",                                 /*0*/
    "REQ BEFORE CMDC INIT",                                 /*1*/
    "REQ BEFORE SERVER LOC SET",                            /*2*/
    "REQ WITH NULL CLIENT HANDLE",                          /*3*/
    "REQ WITH INVALID REQ TYPE",                            /*4*/
    "REQ WITH NO CHANNEL",                                  /*5*/
    "REQ WITH CHANNEL"                                      /*6*/
 };

const CU_TestFunc gClassificationSearchTestsArr[] =
{
    test_cmdc_request_response_ClassificationSearch_SendNullParams,
    test_cmdc_request_response_ClassificationSearch_RequestBeforeCmdcInit,
    test_cmdc_request_response_ClassificationSearch_RequestBeforeServerLocSet,
    test_cmdc_request_response_ClassificationSearch_SendNullClientHandle,
    test_cmdc_request_response_ClassificationSearch_SetNoRequestType,
    test_cmdc_request_response_ClassificationSearch_SetNoChannel,
    test_cmdc_request_response_ClassificationSearch_SetChannel
};

CU_ErrorCode test_cmdc_add_test_suite_classification_search(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_classification_search"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gClassificationSearchTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}

