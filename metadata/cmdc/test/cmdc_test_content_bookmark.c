#include <unistd.h>

#include "cmdc_test.h"
#include "cmdc_test_content_Bookmark.h"
#include "cmdc_api.h"
#include "CUnit.h"
#include <unistd.h>


/*global*/
extern DIAG_LOG_uiSegmentId_t   g_cmdc_diag_test_id;
extern CMDC_API_Request_Handle  g_request_handle;

static void test_contentBookmarkReq_NullParam(void);
static void test_contentBookmarkReq_NoCmdcInit(void);
static void test_contentBookmarkReq_NoCmdcServerSet(void);
static void test_contentBookmarkReq_NoClientRegistration(void);
static void test_contentBookmarkReq_Success(void);
static void test_contentBookmarkReq_NullInstanceId(void);

void contentBookmarkResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response);


void  test_contentBookmarkReq_NullParameter_cunit(void)
{
    test_contentBookmarkReq_NullParam();
}

void  test_contentBookmarkReq_NoCmdcInit_cunit(void)
{
    test_contentBookmarkReq_NoCmdcInit();
}

void  test_contentBookmarkReq_NoCmdcServerSet_cunit(void)
{
    test_contentBookmarkReq_NoCmdcServerSet();
}

void  test_contentBookmarkReq_NoClientRegistration_cunit(void)
{
    test_contentBookmarkReq_NoClientRegistration();
}

void test_contentBookmarkReq_NullInstanceId_cunit(void)
{
    test_contentBookmarkReq_NullInstanceId();
}

void  test_contentBookmarkReq_Success_cunit(void)
{
    test_contentBookmarkReq_Success();
}


static void test_contentBookmarkReq_NullParam(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_contentBookmarkReq_NullParam"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentBookmarkResponseListenerCb, NULL, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Content request made with NULL parameter"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_contentBookmarkReq_NoCmdcInit(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle = 0U;
    CMDC_API_Content_Request_t          request;

    CMDC_TEST_DECLARE_FUNC(("test_contentBookmarkReq_NoCmdcInit"));

    status = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentBookmarkResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Content bookmark request made without initialising CMDC"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_contentBookmarkReq_NoCmdcServerSet(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;
    CMDC_API_Content_Request_t          request;

    CMDC_TEST_DECLARE_FUNC(("test_contentBookmarkReq_NoCmdcServerSet"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentBookmarkResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Content bookmark request made without setting CMDC server"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_contentBookmarkReq_NoClientRegistration(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle = 1;
    CMDC_API_Content_Request_t          request;

    CMDC_TEST_DECLARE_FUNC(("test_contentBookmarkReq_NoClientRegistration"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentBookmarkResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Content bookmark request made without registering the client"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_contentBookmarkReq_NullInstanceId(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;
    CMDC_API_Content_Request_t          request;
    SYSTEMLANG_ISO639                   sysLang;

    uint8_t                             lStrCrid2[256] = "upc.com/1001/00000001600p1";
    uint8_t                             lStrImi2[256] = "fadde1d1fba34f57ff1bc0fe3d5caac4";

    CMDC_TEST_DECLARE_FUNC(("test_contentBookmarkReq_NullInstanceId"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = Set_ClientIdInfo((uint8_t *)"1234", (uint8_t *)"101");

    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Set_ClientIdInfo success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_BOOKMARK, &request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Constructor_Request_Object success"));

    if(SYSTEMLANG_MapIso639((uint8_t *)"nld", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }
    else if(SYSTEMSTRING_CreateLong((uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &(request.request_tag.contentBookMark.profileId)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("Cannot Create System String"));

    }
    else
    {

        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &request.request_tag.contentBookMark.contentInstanceId) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
        }
        else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentBookMark.contentInstanceId, SYSTEMLOCATOR_PROPID_S_IMI_URI, lStrImi2) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
        else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentBookMark.contentInstanceId, SYSTEMLOCATOR_PROPID_S_CRID_URI, lStrCrid2) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
        else
        {
          /* force instance id to NULL so that form request URL fails */
            request.request_tag.contentBookMark.contentInstanceId = SYSTEMLOCATOR_NULL_HANDLE;

            status = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentBookmarkResponseListenerCb, &request, 0);
            CMDC_TEST_DEBUG(("Request sent for request handle:%d",g_request_handle));
            CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
            CMDC_TEST_DEBUG(("CMDC_API_Content_Request with NULL instance id(SYSTEM LOCATER)"));

        }
    }

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_contentBookmarkReq_Success(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;
    CMDC_API_Content_Request_t          request;
    SYSTEMLANG_ISO639                   sysLang;

    uint8_t                             lStrCrid2[256] = "upc.com/1001/00000001600p1";
    uint8_t                             lStrImi2[256] = "fadde1d1fba34f57ff1bc0fe3d5caac4";

    CMDC_TEST_DECLARE_FUNC(("test_contentBookmarkReq_Success"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = Set_ClientIdInfo((uint8_t *)"1234", (uint8_t *)"101");

    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Set_ClientIdInfo success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    test_cmdc_sem_init();

    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_BOOKMARK, &request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Constructor_Request_Object success"));

    if(SYSTEMLANG_MapIso639((uint8_t *)"nld", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }
    else if(SYSTEMSTRING_CreateLong((uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &(request.request_tag.contentBookMark.profileId)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("Cannot Create System String"));

    }
    else
    {

        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &request.request_tag.contentBookMark.contentInstanceId) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
        }
        else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentBookMark.contentInstanceId, SYSTEMLOCATOR_PROPID_S_IMI_URI, lStrImi2) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
        else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentBookMark.contentInstanceId, SYSTEMLOCATOR_PROPID_S_CRID_URI, lStrCrid2) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
        else
        {
            status = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentBookmarkResponseListenerCb, &request, 0);
            CMDC_TEST_DEBUG(("Request sent for request handle:%d",g_request_handle));
            CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
            CMDC_TEST_DEBUG(("CMDC_API_Content_Request success"));

            test_cmdc_sem_lock(0);
        }
    }

    sleep(1);

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    CMDC_TEST_FUNC_EXIT(0);
}

void contentBookmarkResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("contentBookmarkResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved responseType = %d", response->responseType));
            CMDC_TEST_DEBUG(("CONTENT BOOKMARK RESPONSE = %d", response->response_tag.content_bookmark_response.bookmark));
            break;

        case CMDC_API_STATUS_PARTIAL:
            CMDC_TEST_DEBUG(("Response partially retrieved"));
            break;

        case CMDC_API_STATUS_TIMEOUT:
            CMDC_TEST_DEBUG(("Response timedout"));
            break;

        case CMDC_API_STATUS_FAILED:
            CMDC_TEST_DEBUG(("Response retrieval failed"));
            break;

        case CMDC_API_STATUS_INVALID_PARAMETER:
            CMDC_TEST_DEBUG(("Response retrieval failed due to bad requests"));
            break;

        default:
            CMDC_TEST_DEBUG(("ERROR : Unknown status value received"));
            break;

    }

    test_cmdc_sem_unlock();
    CMDC_TEST_FUNC_EXIT(0);
}



