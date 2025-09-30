#include <stdlib.h>

#include "CUnit.h"
#include "Automated.h"
#include "cmdc_api.h"
#include "diag_log.h"
#include "cmdc_test.h"
#include "systemconfig.h"

static CMDC_API_Request_Handle g_request_handle;
extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;

static void test_cmdc_request_response_contentSearch_SendNullParams(void);
static void test_cmdc_request_response_contentSearch_RequestBeforeCmdcInit(void);
static void test_cmdc_request_response_contentSearch_RequestBeforeServerLocSet(void);
static void test_cmdc_request_response_contentSearch_SendNullClientHandle(void);
static void test_cmdc_request_response_contentSearch_RequestBeforeClientInfoIsSet(void);
static void test_cmdc_request_response_contentSearch_SetNoRequestType(void);
static void test_cmdc_request_response_contentSearch_SetNoProfileId(void);
static void test_cmdc_request_response_contentSearch_SetNoSearchCrieteria(void);
static void test_cmdc_request_response_contentSearch_SetAllMandParams(void);
static void test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeCast(void);
static void test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeTitle(void);
static void test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeSynopsis(void);
static void test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeAll(void);
static void test_cmdc_request_response_contentSearch_SetAllValues(void);
static void test_cmdc_request_response_contentSearch_SetSoruceTypeVod(void);
static void test_cmdc_request_response_contentSearch_SetSoruceTypeLtv(void);
static void test_cmdc_request_response_contentSearch_SetSoruceTypeWidget(void);
static void test_cmdc_request_response_contentSearch_SetVideoFormatTypeSD(void);
static void test_cmdc_request_response_contentSearch_SetVideoFormatTypeHD(void);
static void test_cmdc_request_response_contentSearch_SetVideoFormatType3D(void);
static void test_cmdc_request_response_contentSearch_SetPriceFilterPay(void);
static void test_cmdc_request_response_contentSearch_SetPriceFilterFree(void);
static void test_cmdc_request_response_contentSearch_SetFacetTypeSource(void);
static void test_cmdc_request_response_contentSearch_SetFacetTypeChannel(void);
static void test_cmdc_request_response_contentSearch_SetFacetTypeBroadcaster(void);
static void test_cmdc_request_response_contentSearch_SetFacetTypeGenre(void);
static void test_cmdc_request_response_contentSearch_SetFacetTypePrice(void);
static void test_cmdc_request_response_contentSearch_SetFacetTypeVideoformat(void);
static void test_cmdc_request_response_contentSearch_SetFacetTypeBroadcastDateTime(void);
static void test_cmdc_request_response_contentSearch_SetFacetTypeAll(void);
static void test_cmdc_request_response_contentSearch_SetContentSizeStandard(void);
static void test_cmdc_request_response_contentSearch_SetContentSizeDetailed(void);
static void test_cmdc_request_response_contentSearch_SetProductRetrievalTypeDefault(void);
static void test_cmdc_request_response_contentSearch_SetProductRetrievalTypeAll(void);
static void test_cmdc_request_response_contentSearch_SetDirectionTypeForward(void);
static void test_cmdc_request_response_contentSearch_SetDirectionTypeBackward(void);

void PrintFacet(CMDC_API_FacetValues_Per_FacetType_t *facetType);


static void PrintContents(CMDC_API_Content_Response_t *contentResponse)
{
    uint16_t count;

    CMDC_TEST_DECLARE_FUNC(("PrintContents"));


    CMDC_TEST_DEBUG(("contentResponse->num_of_contents = %d", contentResponse->num_of_contents));
    for(count = 0; count < contentResponse->num_of_contents; count++)
    {
        CMDC_TEST_DEBUG(("contentResponse->contentSize = %d", contentResponse->contentSize));
        switch(contentResponse->contentSize)
        {
            case CMDC_API_CONTENT_SIZE_BASIC:
                PrintBasicContent(&contentResponse->contents[count].basicContent);
                break;

            case CMDC_API_CONTENT_SIZE_STANDARD:
                PrintContent(&contentResponse->contents[count].content);
                break;

            case CMDC_API_CONTENT_SIZE_DETAILED:
                PrintDetailedContent(&contentResponse->contents[count].detailedContent);
                break;

            default:
                break;
        }
    }

    CMDC_TEST_FUNC_EXIT(0);
}

void PrintFacet(CMDC_API_FacetValues_Per_FacetType_t *facetType)
{
    uint16_t count;
    uint8_t  lTempStr[100];
    uint8_t  *lChannelURI;

    CMDC_TEST_DECLARE_FUNC(("PrintFacet"));

    CMDC_TEST_DEBUG(("facetType = %d", facetType->facetType));
    CMDC_TEST_DEBUG(("facetType->number_of_facet_values = %d", facetType->number_of_facet_values));
    for(count = 0; count < facetType->number_of_facet_values; count++)
    {
        switch(facetType->facetType)
        {
            case CMDC_API_CONTENT_FACET_SOURCE:
                CMDC_TEST_DEBUG(("source:facetValue[%d] = %d", count, facetType->facetValueAndContentCountArray[count].facetKey.source));
                break;

            case CMDC_API_CONTENT_FACET_CHANNEL:
                if(test_cmdc_GetChannelStrFromLocator(facetType->facetValueAndContentCountArray[count].facetKey.channel, &lChannelURI))
                {
                    CMDC_TEST_DEBUG(("Channel:facetValue[%d]:%s", count, lChannelURI));
                }
                break;

            case CMDC_API_CONTENT_FACET_BROADCASTER:
                sprintf((char *)lTempStr, "broadcaster:facetValue[%d]", count);
                printSystemString((char *)lTempStr, facetType->facetValueAndContentCountArray[count].facetKey.broadcaster);
                break;

            case CMDC_API_CONTENT_FACET_GENRE:
                sprintf((char *)lTempStr, "genre:facetValue[%d]", count);
                printSystemString((char *)lTempStr, facetType->facetValueAndContentCountArray[count].facetKey.genre);
                break;

            case CMDC_API_CONTENT_FACET_PRICE:
                CMDC_TEST_DEBUG(("price:facetValue[%d] = %d", count, facetType->facetValueAndContentCountArray[count].facetKey.price));
                break;

            case CMDC_API_CONTENT_FACET_VIDEO_FORMAT:
                CMDC_TEST_DEBUG(("videoFormat:facetValue[%d] = %d", count, facetType->facetValueAndContentCountArray[count].facetKey.videoFormat));
                break;

            case CMDC_API_CONTENT_FACET_BROADCAST_DATETIME:
                CMDC_TEST_DEBUG(("BroadcaseDatetime:facetValue[%d].startDateTime = %d", count, facetType->facetValueAndContentCountArray[count].facetKey.broadcastDatetime.startDateTime));
                CMDC_TEST_DEBUG(("BroadcaseDatetime:facetValue[%d].endDateTime = %d", count, facetType->facetValueAndContentCountArray[count].facetKey.broadcastDatetime.endDateTime));
                break;
        }
        CMDC_TEST_DEBUG(("numberofContents:%d", facetType->facetValueAndContentCountArray[count].number_of_contents));
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void PrintContentSearchResponse(CMDC_API_Content_List_Response_t *content_list_response)
{
    uint16_t count;

    CMDC_TEST_DECLARE_FUNC(("PrintContentSearchResponse"));

    CMDC_TEST_DEBUG(("content_list_response->number_of_facet_types = %d", content_list_response->number_of_facet_types));
    for(count = 0; count < content_list_response->number_of_facet_types; count++)
    {
        PrintFacet(&content_list_response->facetsArray[count]);
    }
    PrintContents(&content_list_response->contentResponse);

    CMDC_TEST_FUNC_EXIT(0);
}

static void contentSearchResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                     CMDC_API_UserTag          user_tag,
                                     SYSTEM_STATUS             lStatus,
                                     CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("contentSearchResponseListenerCb"));

    switch (lStatus)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved"));
            PrintContentSearchResponse(&response->response_tag.content_list_response);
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

void test_cmdc_free_content_filter_params(CMDC_API_Content_Filter_Parameters_t *filterParams)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_free_content_filter_params"));

    CMDC_TEST_DEBUG(("test_cmdc_free_content_filter_params"));

    if(filterParams->collapsingLocator != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(filterParams->collapsingLocator);
    }

    if(filterParams->classificationId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        SYSTEMLOCATOR_Delete(filterParams->classificationId);
    }

    if(filterParams->channel != SYSTEMLOCATOR_NULL_HANDLE)
    {
        SYSTEMLOCATOR_Delete(filterParams->channel);
    }

    if(filterParams->broadcaster != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(filterParams->broadcaster);
    }

    if(filterParams->genre != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(filterParams->genre);
    }

    if(filterParams->broadcastDateTimeArr != NULL)
    {
        free(filterParams->broadcastDateTimeArr);
    }

    if(filterParams->facetBroadcastDateTimeArr != NULL)
    {
        free(filterParams->facetBroadcastDateTimeArr);
    }

    if(filterParams->locator != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(filterParams->locator);
    }

    CMDC_TEST_DEBUG(("test_cmdc_free_content_filter_params exit"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_free_content_search_request(CMDC_API_Content_Search_Request_t *searchRequest)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_free_content_search_request"));

    if(searchRequest->profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(searchRequest->profileId);
    }

    if(searchRequest->searchCriterion.searchString != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(searchRequest->searchCriterion.searchString);
    }

    test_cmdc_free_content_filter_params(&searchRequest->filterParameters);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_set_default_mandatory_params(char *funcName, CMDC_API_Content_Request_t *request, SYSTEMLANG_ISO639 default_lang)
{
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    CMDC_API_Localization_Info_t        localization_info;

    CMDC_TEST_DECLARE_FUNC((funcName));

    request->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH, request);
    lSearchRequest = &(request->request_tag.contentSearch);

    if(SYSTEMSTRING_CreateLong((const uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lSearchRequest->profileId)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
        CMDC_TEST_DEBUG(("searchRequest->profileId = %d", lSearchRequest->profileId));

    lSearchRequest->searchCriterion.searchFieldType = CMDC_API_CONTENT_SEARCH_CAST;
    if (SYSTEMSTRING_CreateLong((const uint8_t *)"Seymour", 7U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lSearchRequest->searchCriterion.searchString)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    localization_info.city = 100U;
    localization_info.country = 200U;
    localization_info.province = 210U;
    localization_info.network_id= 400U;
    localization_info.catalogue_id = CMDC_API_CATALOG_ID_UNDEFINED;

    CMDC_API_SetLocalizationInformation((const CMDC_API_Localization_Info_t *)&localization_info);

    CMDC_TEST_FUNC_EXIT (0);
}

#if 0
#endif /* if 0 */
static void test_cmdc_request_response_contentSearch_SendNullParams(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SendNullParams"));

    lStatus = CMDC_API_Content_Request(NULL, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_RequestBeforeCmdcInit(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_RequestBeforeCmdcInit"));

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_RequestBeforeServerLocSet(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_RequestBeforeServerLocSet"));

    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SendNullClientHandle(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SendNullClientHandle"));

    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_RequestBeforeClientInfoIsSet(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    uint8_t                    component_name[] = "TestApp";
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_RequestBeforeClientInfoIsSet"));

    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    lStatus = CMDC_RegisterClientComponent(component_name, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetNoRequestType(void)
{
    SYSTEM_STATUS               lStatus;
    CMDC_ClientRegister_Handle  clientHandle = 0;
    CMDC_API_Content_Request_t  request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetNoRequestType"));

    test_init_all(&clientHandle, NULL, "1234", "101");

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetNoProfileId(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetNoProfileId"));

    test_init_all(&clientHandle, NULL, "1234", "101");
    request.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH, &request);

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetNoSearchCrieteria(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetNoSearchCrieteria"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    request.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH, &request);
    lSearchRequest = &(request.request_tag.contentSearch);

    if(SYSTEMSTRING_CreateLong((const uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lSearchRequest->profileId)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("Cannot Create System String"));

    }
    else
        CMDC_TEST_DEBUG(("searchRequest->profileId = %d", lSearchRequest->profileId));

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);

    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetAllMandParams(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetAllMandParams"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetAllMandParams", &request, default_lang);

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeCast(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeCast"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeCast", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->searchCriterion.searchFieldType = CMDC_API_CONTENT_SEARCH_CAST;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeTitle(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeTitle"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeTitle", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->searchCriterion.searchFieldType = CMDC_API_CONTENT_SEARCH_TITLE;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeSynopsis(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeSynopsis"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeSynopsis", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->searchCriterion.searchFieldType = CMDC_API_CONTENT_SEARCH_SYNOPSIS;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeAll(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeAll"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeAll", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->searchCriterion.searchFieldType = CMDC_API_CONTENT_SEARCH_ALL;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetAllValues(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetAllValues"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    lSearchRequest = &(request.request_tag.contentSearch);

    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetAllValues", &request, default_lang);
    test_cmdc_set_default_filter_params("test_cmdc_request_response_contentSearch_SetAllValues", &lSearchRequest->filterParameters, default_lang);

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSoruceTypeVod(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSoruceTypeVod"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSoruceTypeVod", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.source = CMDC_API_CONTENT_SOURCE_VOD;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSoruceTypeLtv(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSoruceTypeLtv"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSoruceTypeLtv", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.source = CMDC_API_CONTENT_SOURCE_LTV;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSoruceTypeWidget(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSoruceTypeWidget"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSoruceTypeWidget", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.source = CMDC_API_CONTENT_SOURCE_WIDGET;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetVideoFormatTypeSD(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetVideoFormatTypeSD"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetVideoFormatTypeSD", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.videoFormat = CMDC_API_CONTENT_VIDEO_FORMAT_SD;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetVideoFormatTypeHD(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetVideoFormatTypeHD"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetVideoFormatTypeHD", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.videoFormat = CMDC_API_CONTENT_VIDEO_FORMAT_HD;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetVideoFormatType3D(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetVideoFormatType3D"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetVideoFormatType3D", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.videoFormat = CMDC_API_CONTENT_VIDEO_FORMAT_3D;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetPriceFilterPay(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetPriceFilterPay"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetPriceFilterPay", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.priceFilter = CMDC_API_PRICE_FILTER_PAY;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetPriceFilterFree(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetPriceFilterFree"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetPriceFilterFree", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.priceFilter = CMDC_API_PRICE_FILTER_FREE;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetFacetTypeSource(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetFacetTypeSource"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetFacetTypeSource", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_SOURCE;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetFacetTypeChannel(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetFacetTypeSource"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetFacetTypeChannel", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_CHANNEL;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetFacetTypeBroadcaster(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetFacetTypeBroadcaster"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetFacetTypeBroadcaster", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_BROADCASTER;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetFacetTypeGenre(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetFacetTypeGenre"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetFacetTypeGenre", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_GENRE;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetFacetTypePrice(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetFacetTypePrice"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetFacetTypePrice", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_PRICE;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetFacetTypeVideoformat(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetFacetTypeVideoformat"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetFacetTypeVideoformat", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_VIDEO_FORMAT;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetFacetTypeBroadcastDateTime(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetFacetTypeBroadcastDateTime"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetFacetTypeBroadcastDateTime", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_BROADCAST_DATETIME;

    lSearchRequest->filterParameters.num_of_facet_broadcastDateTimes = 1;
    lSearchRequest->filterParameters.facetBroadcastDateTimeArr = (CMDC_API_Content_Filter_BroadcastDateTime_Type_t*)malloc(sizeof(CMDC_API_Content_Filter_BroadcastDateTime_Type_t));
    lSearchRequest->filterParameters.facetBroadcastDateTimeArr[0].startDateTime = 1296104700;
    lSearchRequest->filterParameters.facetBroadcastDateTimeArr[0].endDateTime = 1296104700 + 7200;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetFacetTypeAll(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetFacetTypeSource"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetFacetTypeAll", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_ALL;

    lSearchRequest->filterParameters.num_of_facet_broadcastDateTimes = 1;
    lSearchRequest->filterParameters.facetBroadcastDateTimeArr = (CMDC_API_Content_Filter_BroadcastDateTime_Type_t*)malloc(sizeof(CMDC_API_Content_Filter_BroadcastDateTime_Type_t));
    lSearchRequest->filterParameters.facetBroadcastDateTimeArr[0].startDateTime = 1296104700;
    lSearchRequest->filterParameters.facetBroadcastDateTimeArr[0].endDateTime = 1296104700 + 7200;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSortTypeAlpha(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSortTypeAlpha"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSortTypeAlpha", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.sort = CMDC_API_SORT_TYPE_ALPHA;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSortTypeBroadcastdatetime(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSortTypeBroadcastdatetime"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSortTypeBroadcastdatetime", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.sort = CMDC_API_SORT_TYPE_BROADCASTDATETIME;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtEmpty(void)
{
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_FAILED;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtEmpty"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtEmpty", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.sort = CMDC_API_SORT_TYPE_RELEVANCY;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtStore(void)
{
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_FAILED;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtStore"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtStore", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.sort = CMDC_API_SORT_TYPE_RELEVANCY;

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)"classifid:1234~classifid:2345~location:titlecredits", sizeof ("classifid:1234~classifid:2345~location:titlecredits"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &lSearchRequest->filterParameters.relevancyRules))
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_Create failed"));
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtMainMenu(void)
{
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_FAILED;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtMainMenu"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtStore", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.sort = CMDC_API_SORT_TYPE_RELEVANCY;

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)"location:titlecredits", sizeof ("location:titlecredits"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &lSearchRequest->filterParameters.relevancyRules))
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_Create failed"));
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtGrid(void)
{
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_FAILED;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtGrid"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtGrid", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.sort = CMDC_API_SORT_TYPE_RELEVANCY;

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)"source:ltv~location:titlecredits", sizeof ("source:ltv~location:titlecredits"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &lSearchRequest->filterParameters.relevancyRules))
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_Create failed"));
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtCatalog(void)
{
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_FAILED;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtCatalog"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtCatalog", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.sort = CMDC_API_SORT_TYPE_RELEVANCY;

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Create((const uint8_t *)"location:titlecredits", sizeof ("location:titlecredits"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &lSearchRequest->filterParameters.relevancyRules))
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_Create failed"));
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetContentSizeStandard(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetContentSizeStandard"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetContentSizeStandard", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.contentSize = CMDC_API_CONTENT_SIZE_STANDARD;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetContentSizeDetailed(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetContentSizeDetailed"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetContentSizeDetailed", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.contentSize = CMDC_API_CONTENT_SIZE_DETAILED;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetProductRetrievalTypeDefault(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetProductRetrievalTypeDefault"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetProductRetrievalTypeDefault", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetProductRetrievalTypeAll(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetProductRetrievalTypeAll"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetProductRetrievalTypeAll", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetDirectionTypeForward(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetDirectionTypeForward"));


    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetDirectionTypeForward", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.direction = CMDC_API_DIRECTION_FORWARD;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentSearch_SetDirectionTypeBackward(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_Search_Request_t   *lSearchRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentSearch_SetDirectionTypeBackward"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_mandatory_params("test_cmdc_request_response_contentSearch_SetDirectionTypeBackward", &request, default_lang);

    lSearchRequest = &(request.request_tag.contentSearch);
    lSearchRequest->filterParameters.direction = CMDC_API_DIRECTION_BACKWARD;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentSearchResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentSearch);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static const char *gTestCaseNames[] =
{
    "REQ WITH NULL PARAMS",                                 /*0*/
    "REQ BEFORE CMDC INIT",                                 /*1*/
    "REQ BEFORE SERVER LOC SET",                            /*2*/
    "REQ WITH NULL CLIENT HANDLE",                          /*3*/
    "REQ BEFORE CLIENT INFO SET",                           /*4*/
    "REQ WITH INVALID REQ TYPE",                            /*5*/
    "REQ WITH NO PROFILE ID",                               /*6*/
    "REQ WITH NO SEARCH CRITERIA",                          /*7*/
    "REQ WITH ALL MANDATORY PARAMS",                        /*8*/
    "REQ WITH SEARCH CRITERION TYPE CAST",                  /*9*/
    "REQ WITH SEARCH CRITERION TYPE TITLE",                 /*10*/
    "REQ WITH SEARCH CRITERION TYPE SYNOPSIS",              /*11*/
    "REQ WITH SEARCH CRITERION TYPE ALL",                   /*12*/
    "REQ WITH ALL VALUES SET",                              /*13*/
    "REQ WITH SOURCE TYPE VOD",                             /*14*/
    "REQ WITH SOURCE TYPE LTV",                             /*15*/
    "REQ WITH SOURCE TYPE WIDGET",                          /*16*/
    "REQ WITH VIDEO FORMAT TYPE SD",                        /*17*/
    "REQ WITH VIDEO FORMAT TYPE HD",                        /*18*/
    "REQ WITH VIDEO FORMAT TYPE 3D",                        /*19*/
    "REQ WITH PRICE FILTER PAY",                            /*20*/
    "REQ WITH PRICE FILTER FREE",                           /*21*/
    "REQ WITH FACET TYPE SOURCE",                           /*22*/
    "REQ WITH FACET TYPE CHANNEL",                          /*23*/
    "REQ WITH FACET TYPE BROADCASTER",                      /*24*/
    "REQ WITH FACET TYPE GENRE",                            /*25*/
    "REQ WITH FACET TYPE PRICE",                            /*26*/
    "REQ WITH FACET TYPE VIDEO FORMAT",                     /*27*/
    "REQ WITH FACET TYPE BROADCAST DATETIME",               /*28*/
    "REQ WITH FACET TYPE ALL",                              /*29*/
    "REQ WITH SORT TYPE ALPHA",                             /*30*/
    "REQ WITH SORT TYPE BROADCASTDATETIME",                 /*31*/
    "REQ WITH SORT TYPE RELEVANCY EMPTY UI CONTEXT",                         /*33*/
    "REQ WITH SORT TYPE RELEVANCY STORE UI CONTEXT",                         /*34*/
    "REQ WITH SORT TYPE RELEVANCY MAINMENU UI CONTEXT",                         /*35*/
    "REQ WITH SORT TYPE RELEVANCY GRID UI CONTEXT",                         /*36*/
    "REQ WITH SORT TYPE RELEVANCY CATALOG UI CONTEXT",                         /*37*/
    "REQ WITH CONTENT SIZE STANDARD",                       /*38*/
    "REQ WITH CONTENT SIZE DETAILED",                       /*39*/
    "REQ WITH PRODUCT RETRIEVAL TYPE DEFAULT",              /*40*/
    "REQ WITH PRODUCT RETRIEVAL TYPE ALL",                  /*41*/
    "REQ WITH DIRECTION TYPE FORWARD",                      /*42*/
    "REQ WITH DIRECTION TYPE BACKWARD"                      /*43*/
};

const CU_TestFunc gContentSearchTestsArr[] =
{
    test_cmdc_request_response_contentSearch_SendNullParams,
    test_cmdc_request_response_contentSearch_RequestBeforeCmdcInit,
    test_cmdc_request_response_contentSearch_RequestBeforeServerLocSet,
    test_cmdc_request_response_contentSearch_SendNullClientHandle,
    test_cmdc_request_response_contentSearch_RequestBeforeClientInfoIsSet,
    test_cmdc_request_response_contentSearch_SetNoRequestType,
    test_cmdc_request_response_contentSearch_SetNoProfileId,
    test_cmdc_request_response_contentSearch_SetNoSearchCrieteria,
    test_cmdc_request_response_contentSearch_SetAllMandParams,
    test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeCast,
    test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeTitle,
    test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeSynopsis,
    test_cmdc_request_response_contentSearch_SetSearhcCriterionTypeAll,
    test_cmdc_request_response_contentSearch_SetAllValues,
    test_cmdc_request_response_contentSearch_SetSoruceTypeVod,
    test_cmdc_request_response_contentSearch_SetSoruceTypeLtv,
    test_cmdc_request_response_contentSearch_SetSoruceTypeWidget,
    test_cmdc_request_response_contentSearch_SetVideoFormatTypeSD,
    test_cmdc_request_response_contentSearch_SetVideoFormatTypeHD,
    test_cmdc_request_response_contentSearch_SetVideoFormatType3D,
    test_cmdc_request_response_contentSearch_SetPriceFilterPay,
    test_cmdc_request_response_contentSearch_SetPriceFilterFree,
    test_cmdc_request_response_contentSearch_SetFacetTypeSource,
    test_cmdc_request_response_contentSearch_SetFacetTypeChannel,
    test_cmdc_request_response_contentSearch_SetFacetTypeBroadcaster,
    test_cmdc_request_response_contentSearch_SetFacetTypeGenre,
    test_cmdc_request_response_contentSearch_SetFacetTypePrice,
    test_cmdc_request_response_contentSearch_SetFacetTypeVideoformat,
    test_cmdc_request_response_contentSearch_SetFacetTypeBroadcastDateTime,
    test_cmdc_request_response_contentSearch_SetFacetTypeAll,
    test_cmdc_request_response_contentSearch_SetSortTypeAlpha,
    test_cmdc_request_response_contentSearch_SetSortTypeBroadcastdatetime,
    test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtEmpty,
    test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtStore,
    test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtMainMenu,
    test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtGrid,
    test_cmdc_request_response_contentSearch_SetSortTypeRelevencyUICntxtCatalog,
    test_cmdc_request_response_contentSearch_SetContentSizeStandard,
    test_cmdc_request_response_contentSearch_SetContentSizeDetailed,
    test_cmdc_request_response_contentSearch_SetProductRetrievalTypeDefault,
    test_cmdc_request_response_contentSearch_SetProductRetrievalTypeAll,
    test_cmdc_request_response_contentSearch_SetDirectionTypeForward,
    test_cmdc_request_response_contentSearch_SetDirectionTypeBackward
};

CU_ErrorCode test_cmdc_add_test_suite_content_search(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_content_search"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 0; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gContentSearchTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}

