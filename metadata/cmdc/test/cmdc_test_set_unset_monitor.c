#include <stdlib.h>

#include "cmdc_test.h"
#include "cmdc_test_set_unset_monitor.h"
#include "cmdc_api.h"
#include "CUnit.h"

extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;

static void Test_MonitorErrorCallback(CMDC_API_Error_Response_t *errResponse,      /* Decoded Error */
                                      uint32_t          httpResonseCode,   /* http Response Code */
                                      uint8_t           *compName)         /* Name */
{
    CMDC_TEST_DECLARE_FUNC(("Test_MonitorErrorCallback"));

    CMDC_TEST_DEBUG(("Test_MonitorErrorCallback Callback Received httpResonseCode = %d", httpResonseCode));
    test_cmdc_sem_unlock();
}

static void contentListResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                          CMDC_API_UserTag          user_tag,
                                          SYSTEM_STATUS             lStatus,
                                          CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("contentListResponseListenerCb"));

    switch (lStatus)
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

    CMDC_TEST_FUNC_EXIT(0);
}


static void test_cmdc_set_nullCallback(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_reg_nullClientHdl"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_SetErrorMonitorCallback(NULL);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("NULL client handle passed"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_before_init(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_set_before_init"));

    status = CMDC_API_SetErrorMonitorCallback(Test_MonitorErrorCallback);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_unset_after_term(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_unset_after_term"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    status = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Unset after term"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_unset_beforeInit(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_unset_beforeInit"));

    status = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Unset before Init"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_unset_withoutset(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_unset_withoutset"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Unset without set"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_unset(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_set_unset"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_SetErrorMonitorCallback(Test_MonitorErrorCallback);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("set the callback"));

    status = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Unset the callback"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_twice(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_set_twice"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_SetErrorMonitorCallback(Test_MonitorErrorCallback);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_SetErrorMonitorCallback first"));

    status = CMDC_API_SetErrorMonitorCallback(Test_MonitorErrorCallback);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_SetErrorMonitorCallback second"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);

}

static void test_cmdc_set_unsetTwice(void)
{
    SYSTEM_STATUS  status;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_set_unsetTwice"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    status = CMDC_API_SetErrorMonitorCallback(Test_MonitorErrorCallback);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Set the monitor"));

    status = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("UnSet the monitor 1"));

    status = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("UnSet the monitor 2"));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_set_default_contentlist_mandatory_params(char *funcName, CMDC_API_Content_Request_t *request, SYSTEMLANG_ISO639 default_lang)
{
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    CMDC_TEST_DECLARE_FUNC((funcName));

    request->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST, request);
    lListRequest = &(request->request_tag.contentList);

    if(SYSTEMSTRING_CreateLong((uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lListRequest->profileId)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
        CMDC_TEST_DEBUG(("searchRequest->profileId = %d", lListRequest->profileId));

    Set_LocalizationInfo();

    CMDC_TEST_FUNC_EXIT (0);
}
static CMDC_API_Request_Handle g_request_handle;

static void test_cmdc_server_error(void)
{
    SYSTEM_STATUS                     lStatus;
    CMDC_ClientRegister_Handle        clientHandle = 0;
    CMDC_API_Content_Request_t        request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                 default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_server_error"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");

    lStatus = CMDC_API_SetErrorMonitorCallback(Test_MonitorErrorCallback);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);

    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_server_error", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.searchCriterion = (CMDC_API_Content_Search_Criterion_Type_t*)malloc(sizeof(CMDC_API_Content_Search_Criterion_Type_t));
    lListRequest->filterParameters.searchCriterion->searchFieldType = CMDC_API_CONTENT_SEARCH_TITLE;
    if (SYSTEMSTRING_CreateLong((uint8_t *)"ErrorMonitor", 12U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lListRequest->filterParameters.searchCriterion->searchString)) != SYSTEMSTRING_STATUS_OK)
    {
      CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    
    test_cmdc_sem_lock(0);

    lStatus = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("UnSet the monitor"));

    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_server_timeout(void)
{
    SYSTEM_STATUS                     lStatus;
    CMDC_ClientRegister_Handle        clientHandle = 0;
    CMDC_API_Content_Request_t        request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                 default_lang;
   
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_server_timeout"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");

    lStatus = CMDC_API_SetErrorMonitorCallback(Test_MonitorErrorCallback);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
  
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_server_timeout", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.searchCriterion = (CMDC_API_Content_Search_Criterion_Type_t*)malloc(sizeof(CMDC_API_Content_Search_Criterion_Type_t));
    lListRequest->filterParameters.searchCriterion->searchFieldType = CMDC_API_CONTENT_SEARCH_TITLE;
    if (SYSTEMSTRING_CreateLong((uint8_t *)"ErrorMonitorTimeout", 19U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lListRequest->filterParameters.searchCriterion->searchString)) != SYSTEMSTRING_STATUS_OK)
    {
      CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));

    test_cmdc_sem_lock(0);

    lStatus = CMDC_API_UnsetErrorMonitorCallback();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("UnSet the monitor"));

    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT(0);
}

const char *gMonitorTestCaseNames[] =
{
    "SET WITH NULL CB",                                   /*0*/
    "SET BEFORE INIT",                                    /*1*/
    "UNSET AFTER TERM",                                   /*2*/
    "UNSET BEFORE INIT",                                  /*3*/
    "UNSET WITHOUT SET",                                  /*4*/
    "SET THEN UNSET",                                     /*5*/
    "SET TWICE",                                          /*6*/
    "SET ONCE AND UNSET TWICE",                           /*7*/
    "SERVER ERROR",                                       /*8*/
    "SERVER TIMEOUT"                                      /*9*/
};

const CU_TestFunc gMonitorTestsArr[] =
{
    test_cmdc_set_nullCallback,                          /*0*/
    test_cmdc_set_before_init,                           /*1*/
    test_cmdc_unset_after_term,                          /*2*/
    test_cmdc_unset_beforeInit,                          /*3*/
    test_cmdc_unset_withoutset,                          /*4*/
    test_cmdc_set_unset,                                 /*5*/
    test_cmdc_set_twice,                                 /*6*/
    test_cmdc_set_unsetTwice,                            /*7*/
    test_cmdc_server_error,                              /*8*/
    test_cmdc_server_timeout                             /*9*/
};

CU_ErrorCode test_cmdc_add_test_suite_set_unset_monitor(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_set_unset_monitor"));

    lMax = sizeof(gMonitorTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gMonitorTestCaseNames[lCount], gMonitorTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}

