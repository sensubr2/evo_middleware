#include <stdlib.h>

#include "cmdc_test.h"
#include "cmdc_test_popularSearch.h"
#include "cmdc_api.h"
#include "CUnit.h"

/*global*/
extern DIAG_LOG_uiSegmentId_t   g_cmdc_diag_test_id;
extern CMDC_API_Request_Handle  g_request_handle;

static void test_PopularSearchReq_NullParam(void);
static void test_PopularSearchReq_NoCmdcInit(void);
static void test_PopularSearchReq_NoCmdcServerSet(void);
static void test_PopularSearchReq_NoClientRegistration(void);
static void test_PopularSearchReq_Success(void);
void popularSearchResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                                CMDC_API_UserTag          user_tag,
                                                SYSTEM_STATUS             status,
                                                CMDC_API_Response_t       *response);
static void printPopularSearchResponse(CMDC_API_Popular_Searches_Response_t *popularSearchResponse);


void  test_PopularSearchReq_NullParameter_cunit(void)
{
    test_PopularSearchReq_NullParam();
}

void  test_PopularSearchReq_NoCmdcInit_cunit(void)
{
    test_PopularSearchReq_NoCmdcInit();
}

void  test_PopularSearchReq_NoCmdcServerSet_cunit(void)
{
    test_PopularSearchReq_NoCmdcServerSet();
}

void  test_PopularSearchReq_NoClientRegistration_cunit(void)
{
    test_PopularSearchReq_NoClientRegistration();
}

void  test_PopularSearchReq_Success_cunit(void)
{
    test_PopularSearchReq_Success();
}


static void test_PopularSearchReq_NullParam(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;

    CMDC_TEST_DECLARE_FUNC(("test_PopularSearchReq_NullParam"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);
    cmdc_server_details_set(0);

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_API_Popular_Search_Request(&g_request_handle, clientHandle, popularSearchResponseListenerCb, NULL, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Popular search request made with NULL parameter"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_PopularSearchReq_NoCmdcInit(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Popular_Search_Request_t   request;

    CMDC_TEST_DECLARE_FUNC(("test_PopularSearchReq_NoCmdcInit"));

    status = CMDC_API_Popular_Search_Request(&g_request_handle, clientHandle, popularSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Popular search request made without initialising CMDC"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_PopularSearchReq_NoCmdcServerSet(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;
    CMDC_API_Popular_Search_Request_t   request;

    CMDC_TEST_DECLARE_FUNC(("test_PopularSearchReq_NoCmdcServerSet"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    status = CMDC_API_Popular_Search_Request(&g_request_handle, clientHandle, popularSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Popular search request made without setting CMDC server"));

    status = CMDC_UnRegisterClientComponent(clientHandle);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_PopularSearchReq_NoClientRegistration(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle = 1;
    CMDC_API_Popular_Search_Request_t   request;

    CMDC_TEST_DECLARE_FUNC(("test_PopularSearchReq_NoClientRegistration"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);
    cmdc_server_details_set(0);

    status = CMDC_API_Popular_Search_Request(&g_request_handle, clientHandle, popularSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Popular search request made without registering the client"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_PopularSearchReq_Success(void)
{
    SYSTEM_STATUS                       status;
    CMDC_ClientRegister_Handle          clientHandle;
    SYSTEMLANG_ISO639                   sysLang;
    CMDC_API_Popular_Search_Request_t   request;

    CMDC_TEST_DECLARE_FUNC(("test_PopularSearchReq_Success"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);
    cmdc_server_details_set(0);

    status = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    test_cmdc_sem_init();

    status = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_POPULAR_SEARCHES, &request);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Constructor_Request_Object success"));

    if (SYSTEMLANG_MapIso639((uint8_t *)"eng", &sysLang) != SYSTEMLANG_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLANG_MapIso639 failed"));
    }
    else
    {
        request.lang = sysLang;

        status = CMDC_API_Popular_Search_Request(&g_request_handle, clientHandle, popularSearchResponseListenerCb, &request, 0);
        CMDC_TEST_DEBUG(("Popular search request sent for request handle:%d", g_request_handle));
        CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
        CMDC_TEST_DEBUG(("CMDC_API_Popular_Search_Request success"));

        test_cmdc_sem_lock(0);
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

void popularSearchResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                                CMDC_API_UserTag          user_tag,
                                                SYSTEM_STATUS             status,
                                                CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("popularSearchResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved response->responseType = %d", response->responseType));
            printPopularSearchResponse(&response->response_tag.popular_searches_response);
            break;

        case CMDC_API_STATUS_PARTIAL:
            CMDC_TEST_DEBUG(("Response partially retrieved"));
            break;

        case  CMDC_API_STATUS_TIMEOUT:
            CMDC_TEST_DEBUG(("Response timedout"));
            break;

        case CMDC_API_STATUS_FAILED:
            CMDC_TEST_DEBUG(("Response retrieval failed"));
            PrintErrorResponse(&response->error_response);
            break;

        case CMDC_API_STATUS_INVALID_PARAMETER:
            CMDC_TEST_DEBUG(("Response retrieval failed due to bad requests"));
            break;
    }

    test_cmdc_sem_unlock();
    CMDC_TEST_FUNC_EXIT(0);
}


static void printPopularSearchResponse(CMDC_API_Popular_Searches_Response_t *popularSearchResponse)
{
    uint16_t                    i, j, lNumSearches = 0U;
    uint32_t                    lBytelength = 0U, actualLength = 0U;
    CMDC_API_Search_Response_t  *lSearchResponse;
    SYSTEMSTRING_Encoding       lEncoding = SYSTEMSTRING_ENCODING_UNDEF;
    uint8_t                     *lStr = NULL;
    SYSTEMSTRING_Handle         lHdl;

    CMDC_TEST_DECLARE_FUNC(("printPopularSearchResponse"));

    lNumSearches = popularSearchResponse->num_of_searches;
    CMDC_TEST_DEBUG(("Number of searches = %d", lNumSearches));

    for(i = 0; i < lNumSearches; i++)
    {
        lSearchResponse = popularSearchResponse->searches + i;

        lHdl = lSearchResponse->name;
        for(j = 0; j < 2; j++)
        {
            if (SYSTEMSTRING_GetEncoding(lHdl, &lEncoding) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_TEST_ERROR(("SYSTEMSTRING_GetEncoding failed"));
            }

            if (SYSTEMSTRING_GetByteLength(lHdl, lEncoding, &lBytelength) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_TEST_ERROR(("SYSTEMSTRING_GetByteLength failed"));
            }

            if (lBytelength)
            {
                if ((lStr = (uint8_t*)malloc(lBytelength + 1)) == NULL)
                {
                    CMDC_TEST_ERROR(("CMDC_MALLOC failed"));
                }
                else
                {
                    if (SYSTEMSTRING_GetBytes(lHdl, lEncoding, lBytelength,&actualLength, lStr) != SYSTEMSTRING_STATUS_OK)
                    {
                        CMDC_TEST_ERROR(("CMDC Problem System String Get ByTe "));
                    }
                    else
                    {
                        if(*(lStr + actualLength) != '\0')
                        {
                            *(lStr + actualLength) = '\0';
                        }
                        CMDC_TEST_DEBUG(("%s", lStr));
                    }
                    free(lStr);
                }
            }

            lHdl = lSearchResponse->query;
        }
        CMDC_TEST_DEBUG((""));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

