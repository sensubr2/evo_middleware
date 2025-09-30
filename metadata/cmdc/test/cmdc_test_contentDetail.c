#include <stdlib.h>
#include <unistd.h>

#include "cmdc_test.h"
#include "cmdc_test_contentDetail.h"
#include "cmdc_api.h"
#include "CUnit.h"

/*global*/
extern DIAG_LOG_uiSegmentId_t   g_cmdc_diag_test_id;
extern CMDC_API_Request_Handle  g_request_handle;
static CMDC_API_Request_Handle  g_request_handle_delayed[2];

static void test_contentDetailReq_NullParam(void);
static void test_contentDetailReq_NoCmdcInit(void);
static void test_contentDetailReq_NoCmdcServerSet(void);
static void test_contentDetailReq_NoClientRegistration(void);
static void test_contentDetailReq_Success(void);
static void test_contentDetailDelayedReq_Success(void);
static void test_contentDetailDelayedReq_Cancelled(int nbRequest);
void contentDetailResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response);
void contentDetailDelayedResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response);
void printContentResponse(CMDC_API_Content_Response_t *contentResponse);


void  test_contentDetailReq_NullParameter_cunit(void)
{
    test_contentDetailReq_NullParam();
}

void  test_contentDetailReq_NoCmdcInit_cunit(void)
{
    test_contentDetailReq_NoCmdcInit();
}

void  test_contentDetailReq_NoCmdcServerSet_cunit(void)
{
    test_contentDetailReq_NoCmdcServerSet();
}

void  test_contentDetailReq_NoClientRegistration_cunit(void)
{
    test_contentDetailReq_NoClientRegistration();
}

void  test_contentDetailReq_Success_cunit(void)
{
    test_contentDetailReq_Success();
}

void  test_contentDetailDelayedReq_Success_cunit(void)
{
    test_contentDetailDelayedReq_Success();
}

void  test_contentDetailDelayedReq_Cancelled_cunit(void)
{
    test_contentDetailDelayedReq_Cancelled(1);
    test_contentDetailDelayedReq_Cancelled(2);
}


static void test_contentDetailReq_NullParam(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_contentDetailReq_NullParam"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentDetailResponseListenerCb, NULL, 0);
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

static void test_contentDetailReq_NoCmdcInit(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle = 0U;
    CMDC_API_Content_Request_t          request;

    CMDC_TEST_DECLARE_FUNC(("test_contentDetailReq_NoCmdcInit"));

    status = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentDetailResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Content request made without initialising CMDC"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_contentDetailReq_NoCmdcServerSet(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;
    CMDC_API_Content_Request_t          request;

    CMDC_TEST_DECLARE_FUNC(("test_contentDetailReq_NoCmdcServerSet"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentDetailResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Content request made without setting CMDC server"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_contentDetailReq_NoClientRegistration(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle = 1;
    CMDC_API_Content_Request_t          request;

    CMDC_TEST_DECLARE_FUNC(("test_contentDetailReq_NoClientRegistration"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentDetailResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Content request made without registering the client"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_contentDetailReq_Success(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;
    CMDC_API_Content_Request_t          request;
    SYSTEMLANG_ISO639                   sysLang;
    uint8_t                             lStrCrid2[256] = "upc.com/1001/00000001600p1";
    uint8_t                             lStrImi2[256] = "fadde1d1fba34f57ff1bc0fe3d5caac4";

    CMDC_TEST_DECLARE_FUNC(("test_contentDetailReq_Success"));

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

    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL, &request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Constructor_Request_Object success"));

    if(SYSTEMLANG_MapIso639((uint8_t *)"nld", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }
    else if(SYSTEMSTRING_CreateLong((uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &(request.request_tag.contentDetail.profileId)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("Cannot Create System String"));

    }
    else
    {
        request.request_tag.contentDetail.num_of_contentInstanceIds = 1;
        request.request_tag.contentDetail.contentInstanceIdList     = (SYSTEMLOCATOR_Handle*)malloc(request.request_tag.contentDetail.num_of_contentInstanceIds * sizeof(SYSTEMLOCATOR_Handle));
        request.request_tag.contentDetail.lang                      = sysLang;
        request.request_tag.contentDetail.contentSize               = CMDC_API_CONTENT_SIZE_DETAILED;
        request.request_tag.contentDetail.productRetrievalType      = CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT;

        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &request.request_tag.contentDetail.defaultProductClassifId) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
        }
        else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentDetail.defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis://classif1") != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }

        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &request.request_tag.contentDetail.contentInstanceIdList[0]) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
        }
        else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentDetail.contentInstanceIdList[0], SYSTEMLOCATOR_PROPID_S_IMI_URI, lStrImi2) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
        else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentDetail.contentInstanceIdList[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, lStrCrid2) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
        else
        {
            status = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentDetailResponseListenerCb, &request, 0);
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

static void test_contentDetailDelayedReq_Success(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;
    CMDC_API_Content_Request_t          request;
    SYSTEMLANG_ISO639                   sysLang;
    uint8_t                             lStrCrid2[256] = "upc.com/1001/00000001600p1";
    uint8_t                             lStrImi2[256] = "fadde1d1fba34f57ff1bc0fe3d5caac4";
    SYSTEMTIME_CLOCK_CALENDAR           utc_time;
    int                                 nbRequest;

    CMDC_TEST_DECLARE_FUNC(("test_contentDetailDelayedReq_Success"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = SYSTEMTIME_Init();
    if (status != SYSTEMTIME_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMTIME_Init failed : 0x%x",status));
    }

    status = SYSTEMTIME_SetLocalTimeOffset(0);
    if (status != SYSTEMTIME_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMTIME_SetLocalTimeOffset failed : 0x%x",status));
    }

    utc_time.year = 2012;
    utc_time.month = 1;
    utc_time.day = 1;
    utc_time.hour = 12;
    utc_time.minute = 0;
    utc_time.second = 0;

    status = SYSTEMTIME_SetTime(&utc_time,0);
    if (status != SYSTEMTIME_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMTIME_SetTime failed : 0x%x",status));
    }
    CMDC_API_ConfigureRandomizeTimeRange(0,6);

    cmdc_server_set(0);

    status = Set_ClientIdInfo((uint8_t *)"1234", (uint8_t *)"101");
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Set_ClientIdInfo success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    test_cmdc_sem_init();

    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL, &request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Constructor_Request_Object success"));

    g_request_handle_delayed[0] = 0xFFFFFFFFU;
    g_request_handle_delayed[1] = 0xFFFFFFFFU;
    for (nbRequest=0;nbRequest<2;nbRequest++)
    {
    if(SYSTEMLANG_MapIso639((uint8_t *)"nld", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }
    else if(SYSTEMSTRING_CreateLong((uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &(request.request_tag.contentDetail.profileId)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("Cannot Create System String"));

    }
    else
    {
        request.request_tag.contentDetail.num_of_contentInstanceIds = 1;
        request.request_tag.contentDetail.contentInstanceIdList     = (SYSTEMLOCATOR_Handle*)malloc(request.request_tag.contentDetail.num_of_contentInstanceIds * sizeof(SYSTEMLOCATOR_Handle));
        request.request_tag.contentDetail.lang                      = sysLang;
        request.request_tag.contentDetail.contentSize               = CMDC_API_CONTENT_SIZE_DETAILED;
        request.request_tag.contentDetail.productRetrievalType      = CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT;
        CMDC_TEST_ERROR(("content detail request with random timeout"));
        request.useRandom                                           = true;
        request.randomPeriod                                        = 10;

        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &request.request_tag.contentDetail.defaultProductClassifId) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
        }
        else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentDetail.defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis://classif1") != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }

        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &request.request_tag.contentDetail.contentInstanceIdList[0]) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
        }
        else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentDetail.contentInstanceIdList[0], SYSTEMLOCATOR_PROPID_S_IMI_URI, lStrImi2) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
        else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentDetail.contentInstanceIdList[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, lStrCrid2) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
        else
        {
            status = CMDC_API_Content_Request(&g_request_handle_delayed[nbRequest], clientHandle, contentDetailDelayedResponseListenerCb, &request, 0);
            CMDC_TEST_DEBUG(("Request sent for request handle:%d",g_request_handle));
            CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
            CMDC_TEST_DEBUG(("CMDC_API_Content_Request success"));

        }
    }
    }
    test_cmdc_sem_lock(0);
    sleep(1);

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    SYSTEMTIME_Term();

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_contentDetailDelayedReq_Cancelled(int nbRequest)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;
    CMDC_API_Content_Request_t          request;
    SYSTEMLANG_ISO639                   sysLang;
    uint8_t                             lStrCrid2[256] = "upc.com/1001/00000001600p1";
    uint8_t                             lStrImi2[256] = "fadde1d1fba34f57ff1bc0fe3d5caac4";
    SYSTEMTIME_CLOCK_CALENDAR           utc_time;
    int                                 reqId;

    CMDC_TEST_DECLARE_FUNC(("test_contentDetailDelayedReq_Cancelled"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = SYSTEMTIME_Init();
    if (status != SYSTEMTIME_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMTIME_Init failed : 0x%x",status));
    }

    status = SYSTEMTIME_SetLocalTimeOffset(0);
    if (status != SYSTEMTIME_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMTIME_SetLocalTimeOffset failed : 0x%x",status));
    }

    utc_time.year = 2012;
    utc_time.month = 1;
    utc_time.day = 1;
    utc_time.hour = 12;
    utc_time.minute = 0;
    utc_time.second = 0;

    status = SYSTEMTIME_SetTime(&utc_time,0);
    if (status != SYSTEMTIME_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMTIME_SetTime failed : 0x%x",status));
    }
    CMDC_API_ConfigureRandomizeTimeRange(0,6);

    cmdc_server_set(0);

    status = Set_ClientIdInfo((uint8_t *)"1234", (uint8_t *)"101");
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Set_ClientIdInfo success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    test_cmdc_sem_init();

    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL, &request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Constructor_Request_Object success"));

    g_request_handle_delayed[0] = 0xFFFFFFFFU;
    g_request_handle_delayed[1] = 0xFFFFFFFFU;
    for (reqId=0;reqId<nbRequest;reqId++)
    {
    if(SYSTEMLANG_MapIso639((uint8_t *)"nld", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMLANG_MapIso639 failed"));
    }
    else if(SYSTEMSTRING_CreateLong((uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, sysLang, true, &(request.request_tag.contentDetail.profileId)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("Cannot Create System String"));

    }
    else
    {
        request.request_tag.contentDetail.num_of_contentInstanceIds = 1;
        request.request_tag.contentDetail.contentInstanceIdList     = (SYSTEMLOCATOR_Handle*)malloc(request.request_tag.contentDetail.num_of_contentInstanceIds * sizeof(SYSTEMLOCATOR_Handle));
        request.request_tag.contentDetail.lang                      = sysLang;
        request.request_tag.contentDetail.contentSize               = CMDC_API_CONTENT_SIZE_DETAILED;
        request.request_tag.contentDetail.productRetrievalType      = CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT;
        CMDC_TEST_ERROR(("content detail request with random timeout"));
        request.useRandom                                           = true;
        request.randomPeriod                                        = 10;

        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &request.request_tag.contentDetail.defaultProductClassifId) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
        }
        else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentDetail.defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis://classif1") != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }

        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &request.request_tag.contentDetail.contentInstanceIdList[0]) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
        }
        else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentDetail.contentInstanceIdList[0], SYSTEMLOCATOR_PROPID_S_IMI_URI, lStrImi2) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
        else if (SYSTEMLOCATOR_SetStringProperty(request.request_tag.contentDetail.contentInstanceIdList[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, lStrCrid2) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
        else
        {
            status = CMDC_API_Content_Request(&g_request_handle_delayed[reqId], clientHandle, contentDetailDelayedResponseListenerCb, &request, 0);
            CMDC_TEST_DEBUG(("Request sent for request handle:%d",g_request_handle));
            CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
            CMDC_TEST_DEBUG(("CMDC_API_Content_Request success"));

        }
    }
    }

    CMDC_API_CancelRequest(g_request_handle_delayed[0], clientHandle);

    /* The test cancels one request. If there is another request, it will be executed. Test must wait for its execution. */
    if (nbRequest >1)
        test_cmdc_sem_lock(0);

    sleep(1);

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    test_cmdc_sem_destroy();

    SYSTEMTIME_Term();

    CMDC_TEST_FUNC_EXIT(0);
}

void contentDetailDelayedResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("contentDetailDelayedResponseListenerCb"));

    if (request_handle == g_request_handle_delayed[0])
    {
        CMDC_TEST_ERROR(("request_handle=g_request_handle_delayed[0]=0x%x",request_handle));
        g_request_handle_delayed[0] = 0xFFFFFFFF;
    }
    else if (request_handle == g_request_handle_delayed[1])
    {
        CMDC_TEST_ERROR(("request_handle=g_request_handle_delayed[1]=0x%x",request_handle));
        g_request_handle_delayed[1] = 0xFFFFFFFF;
    }
    else
    {
        CMDC_TEST_ERROR(("invalid request_handle=0x%x",request_handle));
        CU_ASSERT("invalid handle");
    }

    test_cmdc_sem_unlock();
    CMDC_TEST_FUNC_EXIT(0);
}


void contentDetailResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("contentDetailResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved response->responseType = %d", response->responseType));
            printContentResponse((CMDC_API_Content_Response_t *)&response->response_tag.content_response);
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
    }

    test_cmdc_sem_unlock();
    CMDC_TEST_FUNC_EXIT(0);
}

void printContentResponse(CMDC_API_Content_Response_t *contentResponse)
{
    uint32_t count;
    CMDC_TEST_DECLARE_FUNC(("printContentResponse"));

    CMDC_TEST_DEBUG(("contentResponse->num_of_contents = %d", contentResponse->num_of_contents));
    CMDC_TEST_DEBUG(("contentResponse->contentSize = %d", contentResponse->contentSize));
    for(count = 0; count < contentResponse->num_of_contents; count++)
    {
        switch (contentResponse->contentSize)
        {
            case CMDC_API_CONTENT_SIZE_STANDARD:
                PrintContent((CMDC_API_Content_t *)&(contentResponse->contents[count].content));
                break;

            case CMDC_API_CONTENT_SIZE_DETAILED:
                PrintDetailedContent((CMDC_API_Detailed_Content_t *)&(contentResponse->contents[count].detailedContent));
                break;

            default:
                CMDC_TEST_DEBUG(("unexpected content size"));
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
}

