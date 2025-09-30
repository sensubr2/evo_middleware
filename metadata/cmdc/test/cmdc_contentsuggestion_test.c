#include <stdlib.h>

#include "CUnit.h"
#include "cmdc_api.h"
#include "diag_log.h"
#include "cmdc_test.h"
#include "systemconfig.h"

static CMDC_API_Request_Handle g_request_handle;
extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;

static void test_cmdc_request_response_contentSuggestion_SendNullParams(void);
static void test_cmdc_request_response_contentSuggestion_RequestBeforeCmdcInit(void);
static void test_cmdc_request_response_contentSuggestion_RequestBeforeServerLocSet(void);
static void test_cmdc_request_response_contentSuggestion_SendNullClientHandle(void);
static void test_cmdc_request_response_contentSuggestion_SetNoRequestType(void);
static void test_cmdc_request_response_contentSuggestion_SetNoSearchCrieteria(void);
static void test_cmdc_request_response_contentSuggestion_SetAllMandParams(void);
static void test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeCast(void);
static void test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeTitle(void);
static void test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeSynopsis(void);
static void test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeAll(void);
static void test_cmdc_request_response_contentSuggestion_SetAllValues(void);
static void test_cmdc_request_response_contentSuggestion_SetSoruceTypeVod(void);
static void test_cmdc_request_response_contentSuggestion_SetSoruceTypeLtv(void);
static void test_cmdc_request_response_contentSuggestion_SetSoruceTypeWidget(void);
static void test_cmdc_request_response_contentSuggestion_SetVideoFormatTypeSD(void);
static void test_cmdc_request_response_contentSuggestion_SetVideoFormatTypeHD(void);
static void test_cmdc_request_response_contentSuggestion_SetVideoFormatType3D(void);
static void test_cmdc_request_response_contentSuggestion_SetPriceFilterPay(void);
static void test_cmdc_request_response_contentSuggestion_SetPriceFilterFree(void);
static void test_cmdc_request_response_contentSuggestion_SetDirectionTypeForward(void);
static void test_cmdc_request_response_contentSuggestion_SetDirectionTypeBackward(void);


static void test_cmdc_free_content_suggestion_request(CMDC_API_Content_Suggestion_Request_t *suggestionRequest)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_free_content_suggestion_request"));

    if(suggestionRequest->searchCriterion.searchString != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(suggestionRequest->searchCriterion.searchString);
    }

    test_cmdc_free_content_filter_params(&suggestionRequest->filterParameters);

    CMDC_TEST_FUNC_EXIT (0);
}

static void PrintContentSuggestionResponse(CMDC_API_Content_Suggestion_Response_t *content_suggestion_response)
{
    uint16_t count;
    uint8_t  lTempStr[100];
    
    CMDC_TEST_DECLARE_FUNC(("PrintContentSuggestionResponse"));
    
    for(count = 0; count < content_suggestion_response->num_of_letters; count++)
    {
        sprintf((char *)lTempStr, "letters[%d]", count);
        printSystemString((char *)lTempStr, content_suggestion_response->letters[count]);
    }

    for(count = 0; count < content_suggestion_response->num_of_keywords; count++)
    {
        sprintf((char *)lTempStr, "keywrods[%d].key", count);
        printSystemString((char *)lTempStr, content_suggestion_response->keywords[count].keyword);
        CMDC_TEST_DEBUG(("keywrods[%d].number_of_contents:%d", count, content_suggestion_response->keywords[count].number_of_contents));
    }
   
    CMDC_TEST_FUNC_EXIT(0);
}

static void contentSuggestionResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                                CMDC_API_UserTag          user_tag,
                                                SYSTEM_STATUS             status,
                                                CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("contentSuggestionResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved"));
            PrintContentSuggestionResponse(&response->response_tag.content_suggestion_response);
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

static void test_cmdc_contentsuggestion_set_default_mandatory_params(char *funcName, CMDC_API_Content_Request_t *request, SYSTEMLANG_ISO639 default_lang)
{
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    
    CMDC_TEST_DECLARE_FUNC((funcName));

    request->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION, request);
    lSuggestionRequest = &(request->request_tag.contentSuggestion);
      
    lSuggestionRequest->searchCriterion.searchFieldType = CMDC_API_CONTENT_SEARCH_CAST;
    if (SYSTEMSTRING_CreateLong((const uint8_t *)"Seymour", 7U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lSuggestionRequest->searchCriterion.searchString)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SendNullParams(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SendNullParams"));
     
    lStatus = CMDC_API_Content_Request(NULL, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));
       
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_RequestBeforeCmdcInit(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_RequestBeforeCmdcInit"));
           
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_RequestBeforeServerLocSet(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_RequestBeforeServerLocSet"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));
  
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SendNullClientHandle(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SendNullClientHandle"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);
    
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));
    
    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetNoRequestType(void)
{
    SYSTEM_STATUS                           lStatus;
    CMDC_ClientRegister_Handle              clientHandle = 0;
    CMDC_API_Content_Request_t              request = {0};
        
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetNoRequestType"));
    
    test_init_all(&clientHandle, NULL, "1234", "101");
    
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_destroy_all(clientHandle);
    
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetNoSearchCrieteria(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    SYSTEMLANG_ISO639                   default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetNoSearchCrieteria"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    request.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION, &request);
   
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

#if 0
static void test_cmdc_request_response_contentSuggestion_SetNoSearchstring(void)
{
    SYSTEM_STATUS                           lStatus;
    CMDC_ClientRegister_Handle              clientHandle = 0;
    CMDC_API_Content_Request_t              request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetAll"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    request.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION, &request);
    lSuggestionRequest = &(request.request_tag.contentSuggestion);
   
    lSuggestionRequest->searchCriterion.searchString = malloc(1);

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    free(lSuggestionRequest->searchCriterion.searchString);
    lSuggestionRequest->searchCriterion.searchString = SYSTEMSTRING_NULL_HANDLE;

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}
#endif /* if 0 */

static void test_cmdc_request_response_contentSuggestion_SetAllMandParams(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    SYSTEMLANG_ISO639                   default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetAllMandParams"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetAllMandParams", &request, default_lang);

    CMDC_TEST_DEBUG(("request.requesttag.contentSuggestion.searchCriterion.searchFieldType = %d", request.request_tag.contentSuggestion.searchCriterion.searchFieldType));
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(&(request.request_tag.contentSuggestion));
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeCast(void)
{
    SYSTEM_STATUS                           lStatus;
    CMDC_ClientRegister_Handle              clientHandle = 0;
    CMDC_API_Content_Request_t              request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeCast"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeCast", &request, default_lang);
    
    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->searchCriterion.searchFieldType = CMDC_API_CONTENT_SEARCH_CAST;
     
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeTitle(void)
{
    SYSTEM_STATUS                           lStatus;
    CMDC_ClientRegister_Handle              clientHandle = 0;
    CMDC_API_Content_Request_t              request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeTitle"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeTitle", &request, default_lang);
    
    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->searchCriterion.searchFieldType = CMDC_API_CONTENT_SEARCH_TITLE;
     
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeSynopsis(void)
{
    SYSTEM_STATUS                           lStatus;
    CMDC_ClientRegister_Handle              clientHandle = 0;
    CMDC_API_Content_Request_t              request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeSynopsis"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeSynopsis", &request, default_lang);
    
    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->searchCriterion.searchFieldType = CMDC_API_CONTENT_SEARCH_SYNOPSIS;
     
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeAll(void)
{
    SYSTEM_STATUS                           lStatus;
    CMDC_ClientRegister_Handle              clientHandle = 0;
    CMDC_API_Content_Request_t              request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                       default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeAll"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeAll", &request, default_lang);
    
    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->searchCriterion.searchFieldType = CMDC_API_CONTENT_SEARCH_ALL;
     
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));
    
    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetAllValues(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetAllValues"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");

    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetAllValues", &request, default_lang);
    test_cmdc_set_default_filter_params("test_cmdc_request_response_contentSuggestion_SetAllValues", &lSuggestionRequest->filterParameters, default_lang);
   
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));
    
    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetSoruceTypeVod(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetSoruceTypeVod"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetSoruceTypeVod", &request, default_lang);

    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->filterParameters.source = CMDC_API_CONTENT_SOURCE_VOD;
    
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));
    
    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetSoruceTypeLtv(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetSoruceTypeLtv"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetSoruceTypeLtv", &request, default_lang);

    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->filterParameters.source = CMDC_API_CONTENT_SOURCE_LTV;
    
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetSoruceTypeWidget(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetSoruceTypeWidget"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetSoruceTypeWidget", &request, default_lang);

    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->filterParameters.source = CMDC_API_CONTENT_SOURCE_WIDGET;
    
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetVideoFormatTypeSD(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetVideoFormatTypeSD"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetVideoFormatTypeSD", &request, default_lang);

    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->filterParameters.videoFormat = CMDC_API_CONTENT_VIDEO_FORMAT_SD;
    
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetVideoFormatTypeHD(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetVideoFormatTypeHD"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetVideoFormatTypeHD", &request, default_lang);

    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->filterParameters.videoFormat = CMDC_API_CONTENT_VIDEO_FORMAT_HD;
    
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetVideoFormatType3D(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetVideoFormatType3D"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetVideoFormatType3D", &request, default_lang);

    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->filterParameters.videoFormat = CMDC_API_CONTENT_VIDEO_FORMAT_3D;
    
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetPriceFilterPay(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetPriceFilterPay"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetPriceFilterPay", &request, default_lang);

    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->filterParameters.priceFilter = CMDC_API_PRICE_FILTER_PAY;
    
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetPriceFilterFree(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetPriceFilterFree"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetPriceFilterFree", &request, default_lang);

    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->filterParameters.priceFilter = CMDC_API_PRICE_FILTER_FREE;
    
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetDirectionTypeForward(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetDirectionTypeForward"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetDirectionTypeForward", &request, default_lang);

    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->filterParameters.productRetrievalType = CMDC_API_DIRECTION_FORWARD;
    
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSuggestion_SetDirectionTypeBackward(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Suggestion_Request_t   *lSuggestionRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSuggestion_SetDirectionTypeBackward"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_contentsuggestion_set_default_mandatory_params("test_cmdc_request_response_contentSuggestion_SetDirectionTypeBackward", &request, default_lang);

    lSuggestionRequest = &(request.request_tag.contentSuggestion);
    lSuggestionRequest->filterParameters.productRetrievalType = CMDC_API_DIRECTION_BACKWARD;
    
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSuggestionResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_suggestion_request(lSuggestionRequest);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

const char *gContentSuggestionTestCaseNames[] = 
{
    "REQ WITH NULL PARAMS",                                 /*0*/
    "REQ BEFORE CMDC INIT",                                 /*1*/                                 
    "REQ BEFORE SERVER LOC SET",                            /*2*/
    "REQ WITH NULL CLIENT HANDLE",                          /*3*/
    "REQ WITH INVALID REQ TYPE",                            /*4*/
    "REQ WITH NO SEARCH CRITERIA",                          /*5*/
    "REQ WITH ALL MANDATORY PARAMS",                        /*6*/
    "REQ WITH SEARCH CRITERION TYPE CAST",                  /*7*/
    "REQ WITH SEARCH CRITERION TYPE TITLE",                 /*8*/
    "REQ WITH SEARCH CRITERION TYPE SYNOPSIS",              /*9*/
    "REQ WITH SEARCH CRITERION TYPE ALL",                   /*10*/
    "REQ WITH ALL VALUES SET",                              /*11*/
    "REQ WITH SOURCE TYPE VOD",                             /*12*/
    "REQ WITH SOURCE TYPE LTV",                             /*13*/
    "REQ WITH SOURCE TYPE WIDGET",                          /*14*/
    "REQ WITH VIDEO FORMAT TYPE SD",                        /*15*/
    "REQ WITH VIDEO FORMAT TYPE HD",                        /*16*/
    "REQ WITH VIDEO FORMAT TYPE 3D",                        /*17*/
    "REQ WITH PRICE FILTER PAY",                            /*18*/
    "REQ WITH PRICE FILTER FREE",                           /*19*/
    "REQ WITH DIRECTION TYPE FORWARD",                      /*20*/
    "REQ WITH DIRECTION TYPE BACKWARD"                      /*21*/
};

const CU_TestFunc gContentSuggestionTestsArr[] = 
{
    test_cmdc_request_response_contentSuggestion_SendNullParams,
    test_cmdc_request_response_contentSuggestion_RequestBeforeCmdcInit,
    test_cmdc_request_response_contentSuggestion_RequestBeforeServerLocSet,
    test_cmdc_request_response_contentSuggestion_SendNullClientHandle,
    test_cmdc_request_response_contentSuggestion_SetNoRequestType,
    test_cmdc_request_response_contentSuggestion_SetNoSearchCrieteria,
    test_cmdc_request_response_contentSuggestion_SetAllMandParams,
    test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeCast,
    test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeTitle,
    test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeSynopsis,
    test_cmdc_request_response_contentSuggestion_SetSearhcCriterionTypeAll,
    test_cmdc_request_response_contentSuggestion_SetAllValues,
    test_cmdc_request_response_contentSuggestion_SetSoruceTypeVod,
    test_cmdc_request_response_contentSuggestion_SetSoruceTypeLtv,
    test_cmdc_request_response_contentSuggestion_SetSoruceTypeWidget,
    test_cmdc_request_response_contentSuggestion_SetVideoFormatTypeSD,
    test_cmdc_request_response_contentSuggestion_SetVideoFormatTypeHD,
    test_cmdc_request_response_contentSuggestion_SetVideoFormatType3D,
    test_cmdc_request_response_contentSuggestion_SetPriceFilterPay,
    test_cmdc_request_response_contentSuggestion_SetPriceFilterFree,
    test_cmdc_request_response_contentSuggestion_SetDirectionTypeForward,
    test_cmdc_request_response_contentSuggestion_SetDirectionTypeBackward
};

CU_ErrorCode test_cmdc_add_test_suite_content_suggestion(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_content_suggestion"));

    lMax = sizeof(gContentSuggestionTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 0; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gContentSuggestionTestCaseNames[lCount], gContentSuggestionTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }    
    }
   
    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}

