#include <stdlib.h>

#include "CUnit.h"
#include "Automated.h"
#include "cmdc_api.h"
#include "diag_log.h"
#include "cmdc_test.h"
#include "systemconfig.h"

static CMDC_API_Request_Handle g_request_handle;
extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;

static void test_cmdc_request_response_contentList_SendNullParams(void);
static void test_cmdc_request_response_contentList_RequestBeforeCmdcInit(void);
static void test_cmdc_request_response_contentList_RequestBeforeServerLocSet(void);
static void test_cmdc_request_response_contentList_SendNullClientHandle(void);
static void test_cmdc_request_response_contentList_RequestBeforeClientInfoIsSet(void);
static void test_cmdc_request_response_contentList_SetNoRequestType(void);
static void test_cmdc_request_response_contentList_SetNoProfileId(void);
static void test_cmdc_request_response_contentList_SetNoSearchCrieteria(void);
static void test_cmdc_request_response_contentList_SetAllMandParams(void);
static void test_cmdc_request_response_contentList_SetSearhcCriterionTypeCast(void);
static void test_cmdc_request_response_contentList_SetSearhcCriterionTypeTitle(void);
static void test_cmdc_request_response_contentList_SetSearhcCriterionTypeSynopsis(void);
static void test_cmdc_request_response_contentList_SetSearhcCriterionTypeAll(void);
static void test_cmdc_request_response_contentList_SetAllValues(void);
static void test_cmdc_request_response_contentList_SetSoruceTypeVod(void);
static void test_cmdc_request_response_contentList_SetSourceTypeVodPropertySet(void);
static void test_cmdc_request_response_contentList_SetSoruceTypeLtv(void);
static void test_cmdc_request_response_contentList_SetSoruceTypeWidget(void);
static void test_cmdc_request_response_contentList_SetVideoFormatTypeSD(void);
static void test_cmdc_request_response_contentList_SetVideoFormatTypeHD(void);
static void test_cmdc_request_response_contentList_SetVideoFormatType3D(void);
static void test_cmdc_request_response_contentList_SetPriceFilterPay(void);
static void test_cmdc_request_response_contentList_SetPriceFilterFree(void);
static void test_cmdc_request_response_contentList_SetFacetTypeSource(void);
static void test_cmdc_request_response_contentList_SetFacetTypeChannel(void);
static void test_cmdc_request_response_contentList_SetFacetTypeBroadcaster(void);
static void test_cmdc_request_response_contentList_SetFacetTypeGenre(void);
static void test_cmdc_request_response_contentList_SetFacetTypePrice(void);
static void test_cmdc_request_response_contentList_SetFacetTypeVideoformat(void);
static void test_cmdc_request_response_contentList_SetFacetTypeBroadcastDateTime(void);
static void test_cmdc_request_response_contentList_SetFacetTypeAudioLanguage(void);
static void test_cmdc_request_response_contentList_SetFacetTypeAll(void);
static void test_cmdc_request_response_contentList_SetContentSizeStandard(void);
static void test_cmdc_request_response_contentList_SetContentSizeDetailed(void);
static void test_cmdc_request_response_contentList_SetProductRetrievalTypeDefault(void);
static void test_cmdc_request_response_contentList_SetProductRetrievalTypeDefaultWithClassifId(void);
static void test_cmdc_request_response_contentList_SetProductRetrievalTypeAll(void);
static void test_cmdc_request_response_contentList_SetDirectionTypeForward(void);
static void test_cmdc_request_response_contentList_SetDirectionTypeBackward(void);

extern void PrintFacet(CMDC_API_FacetValues_Per_FacetType_t *facetType);
void test_cmdc_free_content_list_filter_params(CMDC_API_Content_Filter_Parameters_t *filterParams);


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

static void PrintcontentListResponse(CMDC_API_Content_List_Response_t *content_list_response)
{
    uint16_t count;

    CMDC_TEST_DECLARE_FUNC(("PrintcontentListResponse"));

    CMDC_TEST_DEBUG(("content_list_response->number_of_facet_types = %d", content_list_response->number_of_facet_types));
    for(count = 0; count < content_list_response->number_of_facet_types; count++)
    {
        PrintFacet(&content_list_response->facetsArray[count]);
    }
    PrintContents(&content_list_response->contentResponse);

    CMDC_TEST_FUNC_EXIT(0);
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
            PrintcontentListResponse(&response->response_tag.content_list_response);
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

void test_cmdc_free_content_list_filter_params(CMDC_API_Content_Filter_Parameters_t *filterParams)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_free_content_list_filter_params"));

    CMDC_TEST_DEBUG(("test_cmdc_free_content_list_filter_params"));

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

    if(filterParams->defaultProductClassifId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        SYSTEMLOCATOR_Delete(filterParams->defaultProductClassifId);
    }

    if(filterParams->searchCriterion != NULL)
    {
        if(filterParams->searchCriterion->searchString != SYSTEMSTRING_NULL_HANDLE)
        {
            SYSTEMSTRING_Destroy(filterParams->searchCriterion->searchString);
        }
    }

    CMDC_TEST_DEBUG(("test_cmdc_free_content_list_filter_params exit"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_free_content_search_request(CMDC_API_Content_List_Request_t *searchRequest)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_free_content_search_request"));

    if(searchRequest->profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(searchRequest->profileId);
    }

    test_cmdc_free_content_list_filter_params(&searchRequest->filterParameters);

    CMDC_TEST_FUNC_EXIT (0);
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

void test_cmdc_set_default_filter_params(char *funcName, CMDC_API_Content_Filter_Parameters_t *filterParameters, SYSTEMLANG_ISO639 default_lang)
{
    CMDC_TEST_DECLARE_FUNC((funcName));

    filterParameters->lang = default_lang;

    if(SYSTEMSTRING_Create((uint8_t *)"collLoc", 7, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &filterParameters->collapsingLocator) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Create failed"));
    }

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &filterParameters->classificationId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterParameters->classificationId, SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis.nl%") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    filterParameters->setRegionId    = CMDC_API_BOOLEAN_FALSE;
    filterParameters->adult          = CMDC_API_BOOLEAN_TRUE;
    filterParameters->parentalRating = 8;
    filterParameters->source = CMDC_API_CONTENT_SOURCE_VOD;
    test_cmdc_create_channel_locator(0x600, 0x5, 0x53, &filterParameters->channel);

    if (SYSTEMSTRING_CreateLong((uint8_t *)"UPC", 3U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterParameters->broadcaster)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    if (SYSTEMSTRING_CreateLong((uint8_t *)"10", 2U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterParameters->genre)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    filterParameters->starRating = 3;
    filterParameters->videoFormat = CMDC_API_CONTENT_VIDEO_FORMAT_HD;

    filterParameters->num_of_broadcastDateTimes = 2;
    filterParameters->broadcastDateTimeArr = (CMDC_API_Content_Filter_BroadcastDateTime_Type_t*)malloc(2 * sizeof(CMDC_API_Content_Filter_BroadcastDateTime_Type_t));
    filterParameters->broadcastDateTimeArr[0].startDateTime = 1296104700;
    filterParameters->broadcastDateTimeArr[0].endDateTime   = (1296104700 + 7200);
    filterParameters->broadcastDateTimeArr[1].startDateTime = 1296104701;
    filterParameters->broadcastDateTimeArr[1].endDateTime   = (1296104701 + 7200);
    filterParameters->priceFilter = CMDC_API_PRICE_FILTER_FREE;
    filterParameters->facetType  = CMDC_API_CONTENT_FACET_ALL;

    filterParameters->num_of_facet_broadcastDateTimes = 2;
    filterParameters->facetBroadcastDateTimeArr = (CMDC_API_Content_Filter_BroadcastDateTime_Type_t*)malloc(2 * sizeof(CMDC_API_Content_Filter_BroadcastDateTime_Type_t));
    filterParameters->facetBroadcastDateTimeArr[0].startDateTime = 1296104700;
    filterParameters->facetBroadcastDateTimeArr[0].endDateTime   = (1296104700 + 7200);
    filterParameters->facetBroadcastDateTimeArr[1].startDateTime = 1296104701;
    filterParameters->facetBroadcastDateTimeArr[1].endDateTime   = (1296104701 + 7200);

    filterParameters->sort = CMDC_API_SORT_TYPE_RELEVANCY;
    if (SYSTEMSTRING_CreateLong((uint8_t *)"relevRules", 10U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterParameters->relevancyRules)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }
    filterParameters->contentSize          = CMDC_API_CONTENT_SIZE_DETAILED;
    filterParameters->productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &filterParameters->defaultProductClassifId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(filterParameters->defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis.nl%123") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    filterParameters->searchCriterion = (CMDC_API_Content_Search_Criterion_Type_t*)malloc(sizeof(CMDC_API_Content_Search_Criterion_Type_t));
    filterParameters->searchCriterion->searchFieldType = CMDC_API_CONTENT_SEARCH_CAST;
    if (SYSTEMSTRING_CreateLong((uint8_t *)"Seymour", 7U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(filterParameters->searchCriterion->searchString)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    if (SYSTEMSTRING_Create((uint8_t *)"LOCATOR", 7, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &filterParameters->locator) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Create failed"));
    }

    filterParameters->direction = CMDC_API_DIRECTION_BACKWARD;

    filterParameters->skipIndex = 2;
    filterParameters->count = 3;

    filterParameters->excludeGroups = CMDC_API_BOOLEAN_TRUE;
    filterParameters->audioLang = default_lang;
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SendNullParams(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SendNullParams"));

    lStatus = CMDC_API_Content_Request(NULL, clientHandle, contentListResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_RequestBeforeCmdcInit(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_RequestBeforeCmdcInit"));

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_RequestBeforeServerLocSet(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_RequestBeforeServerLocSet"));

    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SendNullClientHandle(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SendNullClientHandle"));

    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_RequestBeforeClientInfoIsSet(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    uint8_t                    component_name[] = "TestApp";
    CMDC_API_Content_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_RequestBeforeClientInfoIsSet"));

    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    lStatus = CMDC_RegisterClientComponent(component_name, &clientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetNoRequestType(void)
{
    SYSTEM_STATUS               lStatus;
    CMDC_ClientRegister_Handle  clientHandle = 0;
    CMDC_API_Content_Request_t  request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetNoRequestType"));

    test_init_all(&clientHandle, NULL, "1234", "101");

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetNoProfileId(void)
{
    SYSTEM_STATUS              lStatus;
    CMDC_ClientRegister_Handle clientHandle = 0;
    CMDC_API_Content_Request_t request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetNoProfileId"));

    test_init_all(&clientHandle, NULL, "1234", "101");
    request.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST, &request);

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetNoSearchCrieteria(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetNoSearchCrieteria"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    request.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST, &request);
    lListRequest = &(request.request_tag.contentList);

    if(SYSTEMSTRING_CreateLong((uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lListRequest->profileId)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("Cannot Create System String"));

    }
    else
        CMDC_TEST_DEBUG(("searchRequest->profileId = %d", lListRequest->profileId));

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_free_content_search_request(&request.request_tag.contentList);

    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetAllMandParams(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetAllMandParams"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetAllMandParams", &request, default_lang);

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetSearhcCriterionTypeCast(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t     *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetSearhcCriterionTypeCast"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetSearhcCriterionTypeCast", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.searchCriterion = (CMDC_API_Content_Search_Criterion_Type_t*)malloc(sizeof(CMDC_API_Content_Search_Criterion_Type_t));
    lListRequest->filterParameters.searchCriterion->searchFieldType = CMDC_API_CONTENT_SEARCH_CAST;
    if (SYSTEMSTRING_CreateLong((uint8_t *)"Seymour", 7U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lListRequest->filterParameters.searchCriterion->searchString)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetSearhcCriterionTypeTitle(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t     *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetSearhcCriterionTypeTitle"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetSearhcCriterionTypeTitle", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.searchCriterion = (CMDC_API_Content_Search_Criterion_Type_t*)malloc(sizeof(CMDC_API_Content_Search_Criterion_Type_t));
    lListRequest->filterParameters.searchCriterion->searchFieldType = CMDC_API_CONTENT_SEARCH_TITLE;
    if (SYSTEMSTRING_CreateLong((uint8_t *)"Seymour", 7U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lListRequest->filterParameters.searchCriterion->searchString)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetSearhcCriterionTypeSynopsis(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetSearhcCriterionTypeSynopsis"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetSearhcCriterionTypeSynopsis", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);

    lListRequest->filterParameters.searchCriterion = (CMDC_API_Content_Search_Criterion_Type_t*)malloc(sizeof(CMDC_API_Content_Search_Criterion_Type_t));
    lListRequest->filterParameters.searchCriterion->searchFieldType = CMDC_API_CONTENT_SEARCH_SYNOPSIS;
    if (SYSTEMSTRING_CreateLong((uint8_t *)"Seymour", 7U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lListRequest->filterParameters.searchCriterion->searchString)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetSearhcCriterionTypeAll(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetSearhcCriterionTypeAll"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetSearhcCriterionTypeAll", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.searchCriterion = (CMDC_API_Content_Search_Criterion_Type_t*)malloc(sizeof(CMDC_API_Content_Search_Criterion_Type_t));
    lListRequest->filterParameters.searchCriterion->searchFieldType = CMDC_API_CONTENT_SEARCH_ALL;
    if (SYSTEMSTRING_CreateLong((uint8_t *)"Seymour", 7U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &(lListRequest->filterParameters.searchCriterion->searchString)) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_CreateLong failed"));
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetAllValues(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetAllValues"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    lListRequest = &(request.request_tag.contentList);

    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetAllValues", &request, default_lang);
    test_cmdc_set_default_filter_params("test_cmdc_request_response_contentList_SetAllValues", &lListRequest->filterParameters, default_lang);

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_response_contentList_SetSourceTypeVodPropertySet(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetSourceTypeVodPropertySet"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetSourceTypeVodPropertySet", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.source = CMDC_API_CONTENT_SOURCE_VOD;
    lListRequest->filterParameters.productRetrievalPropertySet = CMDC_API_PRODUCT_PROPERTY_SET_LISTING;
    lListRequest->filterParameters.productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &lListRequest->filterParameters.defaultProductClassifId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(lListRequest->filterParameters.defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis.nl%123") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetSoruceTypeVod(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetSoruceTypeVod"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetSoruceTypeVod", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.source = CMDC_API_CONTENT_SOURCE_VOD;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetSoruceTypeLtv(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetSoruceTypeLtv"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetSoruceTypeLtv", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.source = CMDC_API_CONTENT_SOURCE_LTV;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetSoruceTypeWidget(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetSoruceTypeWidget"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetSoruceTypeWidget", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.source = CMDC_API_CONTENT_SOURCE_WIDGET;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetVideoFormatTypeSD(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetVideoFormatTypeSD"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetVideoFormatTypeSD", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.videoFormat = CMDC_API_CONTENT_VIDEO_FORMAT_SD;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetVideoFormatTypeHD(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetVideoFormatTypeHD"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetVideoFormatTypeHD", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.videoFormat = CMDC_API_CONTENT_VIDEO_FORMAT_HD;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetVideoFormatType3D(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetVideoFormatType3D"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetVideoFormatType3D", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.videoFormat = CMDC_API_CONTENT_VIDEO_FORMAT_3D;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetPriceFilterPay(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetPriceFilterPay"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetPriceFilterPay", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.priceFilter = CMDC_API_PRICE_FILTER_PAY;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetPriceFilterFree(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetPriceFilterFree"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetPriceFilterFree", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.priceFilter = CMDC_API_PRICE_FILTER_FREE;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetFacetTypeSource(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetFacetTypeSource"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetFacetTypeSource", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_SOURCE;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetFacetTypeChannel(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetFacetTypeSource"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetFacetTypeChannel", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_CHANNEL;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetFacetTypeBroadcaster(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetFacetTypeBroadcaster"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetFacetTypeBroadcaster", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_BROADCASTER;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetFacetTypeGenre(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetFacetTypeGenre"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetFacetTypeGenre", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_GENRE;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetFacetTypePrice(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetFacetTypePrice"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetFacetTypePrice", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_PRICE;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetFacetTypeVideoformat(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetFacetTypeVideoformat"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetFacetTypeVideoformat", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_VIDEO_FORMAT;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetFacetTypeBroadcastDateTime(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetFacetTypeBroadcastDateTime"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetFacetTypeBroadcastDateTime", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_BROADCAST_DATETIME;

    lListRequest->filterParameters.num_of_facet_broadcastDateTimes = 1;
    lListRequest->filterParameters.facetBroadcastDateTimeArr = (CMDC_API_Content_Filter_BroadcastDateTime_Type_t*)malloc(sizeof(CMDC_API_Content_Filter_BroadcastDateTime_Type_t));
    lListRequest->filterParameters.facetBroadcastDateTimeArr[0].startDateTime = 1296104700;
    lListRequest->filterParameters.facetBroadcastDateTimeArr[0].endDateTime = 1296104700 + 7200;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetFacetTypeAudioLanguage(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetFacetTypeAudioLanguage"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetFacetTypeVideoformat", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_AUDIO_LANGUAGE;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetFacetTypeAll(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetFacetTypeSource"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetFacetTypeAll", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.facetType = CMDC_API_CONTENT_FACET_ALL;

    lListRequest->filterParameters.num_of_facet_broadcastDateTimes = 1;
    lListRequest->filterParameters.facetBroadcastDateTimeArr = (CMDC_API_Content_Filter_BroadcastDateTime_Type_t*)malloc(sizeof(CMDC_API_Content_Filter_BroadcastDateTime_Type_t));
    lListRequest->filterParameters.facetBroadcastDateTimeArr[0].startDateTime = 1296104700;
    lListRequest->filterParameters.facetBroadcastDateTimeArr[0].endDateTime = 1296104700 + 7200;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetSortTypeAlpha(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetSortTypeAlpha"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetSortTypeAlpha", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.sort = CMDC_API_SORT_TYPE_ALPHA;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetSortTypeBroadcastdatetime(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetSortTypeBroadcastdatetime"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetSortTypeBroadcastdatetime", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.sort = CMDC_API_SORT_TYPE_BROADCASTDATETIME;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetSortTypeRelevency(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetSortTypeRelevency"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetSortTypeRelevency", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.sort = CMDC_API_SORT_TYPE_RELEVANCY;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetContentSizeStandard(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetContentSizeStandard"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetContentSizeStandard", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.contentSize = CMDC_API_CONTENT_SIZE_STANDARD;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetContentSizeDetailed(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetContentSizeDetailed"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetContentSizeDetailed", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.contentSize = CMDC_API_CONTENT_SIZE_DETAILED;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetProductRetrievalTypeDefault(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetProductRetrievalTypeDefault"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetProductRetrievalTypeDefault", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetProductRetrievalTypeDefaultWithClassifId(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetProductRetrievalTypeDefaultWithClassifId"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetProductRetrievalTypeDefault", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &lListRequest->filterParameters.defaultProductClassifId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(lListRequest->filterParameters.defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis.nl%123") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_response_contentList_SetProductRetrievalTypeAll(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetProductRetrievalTypeAll"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetProductRetrievalTypeAll", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetDirectionTypeForward(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetDirectionTypeForward"));


    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetDirectionTypeForward", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.direction = CMDC_API_DIRECTION_FORWARD;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_response_contentList_SetDirectionTypeBackward(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          clientHandle = 0;
    CMDC_API_Content_Request_t          request = {0};
    CMDC_API_Content_List_Request_t   *lListRequest = NULL;
    SYSTEMLANG_ISO639                   default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_response_contentList_SetDirectionTypeBackward"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_default_contentlist_mandatory_params("test_cmdc_request_response_contentList_SetDirectionTypeBackward", &request, default_lang);

    lListRequest = &(request.request_tag.contentList);
    lListRequest->filterParameters.direction = CMDC_API_DIRECTION_BACKWARD;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Request lStatus = %d", lStatus));

    test_cmdc_sem_lock(0);

    test_cmdc_free_content_search_request(&request.request_tag.contentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static const char *gTestCaseNames[] =
{
    "REQ WITH NULL PARAMS",                                         /*0*/
    "REQ BEFORE CMDC INIT",                                         /*1*/
    "REQ BEFORE SERVER LOC SET",                                    /*2*/
    "REQ WITH NULL CLIENT HANDLE",                                  /*3*/
    "REQ BEFORE CLIENT INFO SET",                                   /*4*/
    "REQ WITH INVALID REQ TYPE",                                    /*5*/
    "REQ WITH NO PROFILE ID",                                       /*6*/
    "REQ WITH NO SEARCH CRITERIA",                                  /*7*/
    "REQ WITH ALL MANDATORY PARAMS",                                /*8*/
    "REQ WITH SEARCH CRITERION TYPE CAST",                          /*9*/
    "REQ WITH SEARCH CRITERION TYPE TITLE",                         /*10*/
    "REQ WITH SEARCH CRITERION TYPE SYNOPSIS",                      /*11*/
    "REQ WITH SEARCH CRITERION TYPE ALL",                           /*12*/
    "REQ WITH ALL VALUES SET",                                      /*13*/
    "REQ WITH SOURCE TYPE VOD",                                     /*14*/
    "REQ WITH SOURCE TYPE LTV",                                     /*15*/
    "REQ WITH SOURCE TYPE WIDGET",                                  /*16*/
    "REQ WITH VIDEO FORMAT TYPE SD",                                /*17*/
    "REQ WITH VIDEO FORMAT TYPE HD",                                /*18*/
    "REQ WITH VIDEO FORMAT TYPE 3D",                                /*19*/
    "REQ WITH PRICE FILTER PAY",                                    /*20*/
    "REQ WITH PRICE FILTER FREE",                                   /*21*/
    "REQ WITH FACET TYPE SOURCE",                                   /*22*/
    "REQ WITH FACET TYPE CHANNEL",                                  /*23*/
    "REQ WITH FACET TYPE BROADCASTER",                              /*24*/
    "REQ WITH FACET TYPE GENRE",                                    /*25*/
    "REQ WITH FACET TYPE PRICE",                                    /*26*/
    "REQ WITH FACET TYPE VIDEO FORMAT",                             /*27*/
    "REQ WITH FACET TYPE BROADCAST DATETIME",                       /*28*/
    "REQ WITH FACET TYPE AUDIO LANGUAGE",                           /*29*/
    "REQ WITH FACET TYPE ALL",                                      /*30*/
    "REQ WITH SORT TYPE ALPHA",                                     /*31*/
    "REQ WITH SORT TYPE BROADCASTDATETIME",                         /*32*/
    "REQ WITH SORT TYPE RELEVANCY",                                 /*33*/
    "REQ WITH CONTENT SIZE STANDARD",                               /*34*/
    "REQ WITH CONTENT SIZE DETAILED",                               /*35*/
    "REQ WITH PRODUCT RETRIEVAL TYPE DEFAULT",                      /*36*/
    "REQ WITH PRODUCT RETRIEVAL TYPE DEFAULT WITH CLASSIF ID",      /*37*/
    "REQ WITH PRODUCT RETRIEVAL TYPE ALL",                          /*38*/
    "REQ WITH DIRECTION TYPE FORWARD",                              /*39*/
    "REQ WITH DIRECTION TYPE BACKWARD",                             /*40*/
    "REQ WITH SOURCE TYPE VOD PROPERTY SET"                         /*41*/
};

const CU_TestFunc gcontentListTestsArr[] =
{
    test_cmdc_request_response_contentList_SendNullParams,
    test_cmdc_request_response_contentList_RequestBeforeCmdcInit,
    test_cmdc_request_response_contentList_RequestBeforeServerLocSet,
    test_cmdc_request_response_contentList_SendNullClientHandle,
    test_cmdc_request_response_contentList_RequestBeforeClientInfoIsSet,
    test_cmdc_request_response_contentList_SetNoRequestType,
    test_cmdc_request_response_contentList_SetNoProfileId,
    test_cmdc_request_response_contentList_SetNoSearchCrieteria,
    test_cmdc_request_response_contentList_SetAllMandParams,
    test_cmdc_request_response_contentList_SetSearhcCriterionTypeCast,
    test_cmdc_request_response_contentList_SetSearhcCriterionTypeTitle,
    test_cmdc_request_response_contentList_SetSearhcCriterionTypeSynopsis,
    test_cmdc_request_response_contentList_SetSearhcCriterionTypeAll,
    test_cmdc_request_response_contentList_SetAllValues,
    test_cmdc_request_response_contentList_SetSoruceTypeVod,
    test_cmdc_request_response_contentList_SetSoruceTypeLtv,
    test_cmdc_request_response_contentList_SetSoruceTypeWidget,
    test_cmdc_request_response_contentList_SetVideoFormatTypeSD,
    test_cmdc_request_response_contentList_SetVideoFormatTypeHD,
    test_cmdc_request_response_contentList_SetVideoFormatType3D,
    test_cmdc_request_response_contentList_SetPriceFilterPay,
    test_cmdc_request_response_contentList_SetPriceFilterFree,
    test_cmdc_request_response_contentList_SetFacetTypeSource,
    test_cmdc_request_response_contentList_SetFacetTypeChannel,
    test_cmdc_request_response_contentList_SetFacetTypeBroadcaster,
    test_cmdc_request_response_contentList_SetFacetTypeGenre,
    test_cmdc_request_response_contentList_SetFacetTypePrice,
    test_cmdc_request_response_contentList_SetFacetTypeVideoformat,
    test_cmdc_request_response_contentList_SetFacetTypeBroadcastDateTime,
    test_cmdc_request_response_contentList_SetFacetTypeAudioLanguage,
    test_cmdc_request_response_contentList_SetFacetTypeAll,
    test_cmdc_request_response_contentList_SetSortTypeAlpha,
    test_cmdc_request_response_contentList_SetSortTypeBroadcastdatetime,
    test_cmdc_request_response_contentList_SetSortTypeRelevency,
    test_cmdc_request_response_contentList_SetContentSizeStandard,
    test_cmdc_request_response_contentList_SetContentSizeDetailed,
    test_cmdc_request_response_contentList_SetProductRetrievalTypeDefault,
    test_cmdc_request_response_contentList_SetProductRetrievalTypeDefaultWithClassifId,
    test_cmdc_request_response_contentList_SetProductRetrievalTypeAll,
    test_cmdc_request_response_contentList_SetDirectionTypeForward,
    test_cmdc_request_response_contentList_SetDirectionTypeBackward,
    test_cmdc_request_response_contentList_SetSourceTypeVodPropertySet
};

CU_ErrorCode test_cmdc_add_test_suite_content_list(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_content_list"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 22; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gcontentListTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}

