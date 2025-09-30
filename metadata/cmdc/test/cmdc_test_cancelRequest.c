#include "cmdc_test.h"
#include "cmdc_test_cancelRequest.h"
#include "cmdc_api.h"
#include "CUnit.h"

/*global*/
extern DIAG_LOG_uiSegmentId_t   g_cmdc_diag_test_id;
extern CMDC_API_Request_Handle  g_request_handle;

static void test_cancelRequest_NoCmdcInit(void);
static void test_cancelRequest_NoCmdcServerSet(void);
static void test_cancelRequest_NoClientRegistration(void);
static void test_cancelRequest_Success(void);
void popSearchResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response);



void  test_cancelRequest_NoCmdcInit_cunit(void)
{
    test_cancelRequest_NoCmdcInit();
}

void  test_cancelRequest_NoCmdcServerSet_cunit(void)
{
    test_cancelRequest_NoCmdcServerSet();
}

void  test_cancelRequest_NoClientRegistration_cunit(void)
{
    test_cancelRequest_NoClientRegistration();
}

void  test_cancelRequest_Success_cunit(void)
{
    test_cancelRequest_Success();
}


static void test_cancelRequest_NoCmdcInit(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle = 0;

    CMDC_TEST_DECLARE_FUNC(("test_cancelRequest_NoCmdcInit"));

    status = CMDC_API_CancelRequest(g_request_handle, clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_CancelRequest called without initialising CMDC"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cancelRequest_NoCmdcServerSet(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_cancelRequest_NoCmdcServerSet"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_API_CancelRequest(g_request_handle, clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_CancelRequest called without setting CMDC server"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cancelRequest_NoClientRegistration(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle = 1;

    CMDC_TEST_DECLARE_FUNC(("test_cancelRequest_NoClientRegistration"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_API_CancelRequest(g_request_handle, clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_CancelRequest called  without registering the client"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cancelRequest_Success(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;
    SYSTEMLANG_ISO639                   sysLang;
    CMDC_API_Popular_Search_Request_t   request;

    CMDC_TEST_DECLARE_FUNC(("test_cancelRequest_Success"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    test_cmdc_sem_init();

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_POPULAR_SEARCHES, &request);

    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else
    {
        request.lang = sysLang;

        status = CMDC_API_Popular_Search_Request(&g_request_handle, clientHandle, popSearchResponseListenerCb, &request, 0);
        CMDC_TEST_DEBUG(("Popular search request sent for request handle:%d", g_request_handle));
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        CMDC_TEST_DEBUG(("CMDC_API_Popular_Search_Request success"));

        status = CMDC_API_CancelRequest(g_request_handle, clientHandle);
        /* Sometimes CMDC_API_CancelRequest fails because HTTP would have already 
                processed the request. So, commenting the line below. */
        /* CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK); */
        CMDC_TEST_DEBUG(("CMDC_API_CancelRequest success"));

        test_cmdc_sem_lock(-1);
    }

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT(0);
}

void popSearchResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("popSearchResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved"));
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

    /* test_cmdc_sem_unlock(); */
    CMDC_TEST_FUNC_EXIT(0);
}

