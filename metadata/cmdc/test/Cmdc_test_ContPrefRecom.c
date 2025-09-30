/*
*    Copyright (c) NDS Limited 2010
*
*   P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*   The copyright of this code and related documentation together with
*    any other associated intellectual property rights are vested in
*    NDS Limited and may not be used except in accordance with the terms
*   of the licence that you have entered into with NDS Limited.
*    Use of this material without an express licence from NDS Limited
*    shall be an infringement of copyright and any other intellectual
*    property rights that may be incorporated with this material.
*/

#include <stdlib.h>

#include "cmdc_test.h"

#define CMDC_TEST_MAX_SYSLOC_STRING_SIZE         128U

extern DIAG_LOG_uiSegmentId_t  g_cmdc_diag_test_id;
extern CMDC_API_Request_Handle g_request_handle;

void ContentPrefRecommResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                         CMDC_API_UserTag          user_tag,
                                         SYSTEM_STATUS             status,
                                         CMDC_API_Response_t       *response);

static void test_cmdc_contentRecommByPref_SendNullParams(void);
static void test_cmdc_contentRecommByPref_RequestBeforeCmdcInit(void);
static void test_cmdc_contentRecommByPref_RequestBeforeServerLocSet(void);
static void test_cmdc_contentRecommByPref_SendNullClientHandle(void);
static void test_cmdc_contentRecommByPref_SetNoRequestType(void);
static void test_cmdc_contentRecommByPref_SetNoProfileId(void);
static void test_cmdc_contentRecommByPref_InvalidClientType(void);
static void test_cmdc_contentRecommByPref_SetAllMandParams(void);
static void test_cmdc_contentRecommByPref_SetNoClassificationList(void);
static void test_cmdc_contentRecommByPref_SetNoChannelsList(void);
static void test_cmdc_contentRecommByPref_SetClassificationList(void);
static void test_cmdc_contentRecommByPref_SetChannelsList(void);
static void test_cmdc_contentRecommByPref_SetClassificationListWithOptions(void);
static void test_cmdc_contentRecommByPref_SetChannelListWithOptions(void);
static void test_cmdc_contentRecommByPref_SetWindowWithOptions(void);
static void test_cmdc_contentRecommByPref_SetContentSizeStandard(void);
static void test_cmdc_contentRecommByPref_SetContentSizeDetailed(void);
static void test_cmdc_contentRecommByPref_SetProductRetrievalTypeDefault(void);
static void test_cmdc_contentRecommByPref_SetProductRetrievalTypeAll(void);
static void cmdc_test_free_recommendationByPref_request(CMDC_API_Recommend_Content_By_Preference_Request_t *pstRecContentContent);

extern SYSTEM_STATUS test_cmdc_GetChannelStrFromLocator(const SYSTEMLOCATOR_Handle channel, uint8_t **string);
void PrintRecommendationResponse(CMDC_API_Response_t *response);
void PrintKeyedRecommendationResponse(CMDC_API_Keyed_Recommend_Content_Response_t *keyedResponse);
void PrintStandardRecommendationResponse(CMDC_API_Content_Response_t *response);



void PrintKeyedRecommendationResponse(CMDC_API_Keyed_Recommend_Content_Response_t *keyedResponse)
{
    uint32_t count;
    uint32_t count1;
    uint8_t  lContentId[CMDC_TEST_MAX_SYSLOC_STRING_SIZE];
    uint8_t  lClassificationId[CMDC_TEST_MAX_SYSLOC_STRING_SIZE];
    uint8_t  *lChannelURI;
    
    CMDC_TEST_DECLARE_FUNC(("PrintKeyedRecommendationResponse"));

    CMDC_TEST_DEBUG(("keyedResponse->num_of_recommended_contents = %d", keyedResponse->num_of_recommended_contents));

    for(count = 0; count < keyedResponse->num_of_recommended_contents; count++)
    {
        CMDC_TEST_DEBUG(("keyedResponse->recommendedContents[%d].recommendKeyType = %d", count, keyedResponse->recommendedContents[count].recommendKeyType));

        switch(keyedResponse->recommendedContents[count].recommendKeyType)
        {
            case CMDC_API_RECOMMEND_KEY_TYPE_CLASSIFICATION_ID:
                if(keyedResponse->recommendedContents[count].recommendedKey.classificationId != SYSTEMLOCATOR_NULL_HANDLE)
                {
                   if(SYSTEMLOCATOR_GetStringProperty(keyedResponse->recommendedContents[count].recommendedKey.classificationId,
                                                      SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                      CMDC_TEST_MAX_SYSLOC_STRING_SIZE,
                                                      lClassificationId))
                   {
                        CMDC_TEST_DEBUG(("keyedResponse->recommendedContents[%d].recommendedKey.classificationId = %s", count, lClassificationId));
                   }     
                }
                break;
                
            case CMDC_API_RECOMMEND_KEY_TYPE_CHANNEL:
                if(keyedResponse->recommendedContents[count].recommendedKey.channel != SYSTEMLOCATOR_NULL_HANDLE)
                {
                    if(test_cmdc_GetChannelStrFromLocator(keyedResponse->recommendedContents[count].recommendedKey.channel, &lChannelURI))
                    {
                        CMDC_TEST_DEBUG(("keyedResponse->recommendedContents[%d].recommendedKey.channel:%s", count,lChannelURI));
                    }
                }
                break;
                
            case CMDC_API_RECOMMEND_KEY_TYPE_CONTENT_ID:
                if(keyedResponse->recommendedContents[count].recommendedKey.classificationId != SYSTEMLOCATOR_NULL_HANDLE)
                {
                   if(SYSTEMLOCATOR_GetStringProperty(keyedResponse->recommendedContents[count].recommendedKey.contentId,
                                                      SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                      CMDC_TEST_MAX_SYSLOC_STRING_SIZE,
                                                      lContentId))
                   {
                        CMDC_TEST_DEBUG(("keyedResponse->recommendedContents[%d].recommendedKey.contentId = %s", count, lContentId));
                   }     
                }
                break;
                
            default:
                CMDC_TEST_DEBUG(("Wrong Key type"));
        }

        CMDC_TEST_DEBUG(("keyedResponse->recommendedContents[%d].contentSize = %d", count, keyedResponse->recommendedContents[count].contentSize));
        for(count1 = 0; count1 < keyedResponse->recommendedContents[count].num_of_contents; count1++)
        {
            switch(keyedResponse->recommendedContents[count].contentSize)
            {
                case CMDC_API_CONTENT_SIZE_BASIC:
                    PrintBasicContent(&keyedResponse->recommendedContents[count].contents[count1].basicContent);
                    break;
                    
                case CMDC_API_CONTENT_SIZE_STANDARD:
                    PrintContent(&keyedResponse->recommendedContents[count].contents[count1].content);
                    break;
                    
                case CMDC_API_CONTENT_SIZE_DETAILED:
                    PrintDetailedContent(&keyedResponse->recommendedContents[count].contents[count1].detailedContent);
                    break;
                    
                default:
                    break;
            }
        }
    }
    
}

void PrintStandardRecommendationResponse(CMDC_API_Content_Response_t *response)
{
    uint32_t count;
    CMDC_TEST_DECLARE_FUNC(("PrintStandardRecommendationResponse"));

    CMDC_TEST_DEBUG(("response->num_of_contents = %d", response->num_of_contents));
    for(count = 0; count < response->num_of_contents; count++)
    {
        CMDC_TEST_DEBUG(("contentResponse->contentSize = %d", response->contentSize));
        switch(response->contentSize)
        {
            case CMDC_API_CONTENT_SIZE_BASIC:
                PrintBasicContent(&response->contents[count].basicContent);
                break;
                
            case CMDC_API_CONTENT_SIZE_STANDARD:
                PrintContent(&response->contents[count].content);
                break;
                
            case CMDC_API_CONTENT_SIZE_DETAILED:
                PrintDetailedContent(&response->contents[count].detailedContent);
                break;
                
            default:
                break;
        }
    }
}

void PrintRecommendationResponse(CMDC_API_Response_t *response)
{
    CMDC_API_Recommend_Content_Response_t *recommend_content_response;
    
    CMDC_TEST_DECLARE_FUNC(("PrintRecommendationResponse"));

    CMDC_TEST_DEBUG(("response->responseType = %d", response->responseType));
    CMDC_TEST_DEBUG(("response->total = %d", response->total));

    recommend_content_response = &response->response_tag.recommend_content_response;

    CMDC_TEST_DEBUG(("recommend_content_response->responseType = %d", recommend_content_response->responseType));

    switch(recommend_content_response->responseType)
    {
        case CMDC_API_RECOMMEND_RESPONSE_TYPE_KEYED:
            PrintKeyedRecommendationResponse(&recommend_content_response->responseTag.keyedResponse);
            break;
            
        case CMDC_API_RECOMMEND_RESPONSE_TYPE_STANDARD:
            PrintStandardRecommendationResponse(&recommend_content_response->responseTag.standardResponse);
            break;

        default:
            CMDC_TEST_DEBUG(("invalid response type"));
    }

}

void ContentPrefRecommResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                         CMDC_API_UserTag          user_tag,
                                         SYSTEM_STATUS             status,
                                         CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("ContentPrefRecommResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
            CMDC_TEST_DEBUG(("Response successfully retrieved"));
            PrintRecommendationResponse(response);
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

static void test_cmdc_contenRecommByPref_Set_Mandatory_Params(CMDC_API_Content_Recommendation_Request_t *contentRecommendReq, SYSTEMLANG_ISO639 default_lang)
{
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contenRecommByPref_Set_Mandatory_Params"));
        
    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE, contentRecommendReq);

    lContentRecommendedByPref = &contentRecommendReq->request_tag.contentRecommendedByPref;

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong((const uint8_t *)"wxyz", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &lContentRecommendedByPref->profileId))
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_Create failed"));
    }

    lContentRecommendedByPref->num_of_windows = 1U;

    lContentRecommendedByPref->windows = (CMDC_API_Recommend_Window_Type_t *) malloc(lContentRecommendedByPref->num_of_windows * sizeof (CMDC_API_Recommend_Window_Type_t));
    if(!lContentRecommendedByPref->windows)
    {
        printf ("Malloc Failed\n");
    }
    
    lContentRecommendedByPref->windows[0].startDateTime = 1200499500;
    lContentRecommendedByPref->windows[0].endDateTime   = 1306604799;
}

static void test_cmdc_contentRecommByPref_SendNullParams(void)
{
    SYSTEM_STATUS                             status;
    CMDC_ClientRegister_Handle                clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SendNullParams"));

    status = CMDC_API_Content_Recommendation_Request(NULL, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_contentRecommByPref_RequestBeforeCmdcInit(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_RequestBeforeCmdcInit"));

    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
     CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_contentRecommByPref_RequestBeforeServerLocSet(void)
{
    SYSTEM_STATUS                             status;
    CMDC_API_Content_Recommendation_Request_t request;
    CMDC_ClientRegister_Handle                clientHandle = 0;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_RequestBeforeServerLocSet"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_contentRecommByPref_SendNullClientHandle(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SendNullClientHandle"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_contentRecommByPref_SetNoRequestType(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request = {0};
    SYSTEMLANG_ISO639                           default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetNoRequestType"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");

    request.requestType = CMDC_API_RETRIEVAL_TYPE_UNDEF;

    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetNoProfileId(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetNoRequestType"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE, &request);

    request.requestType = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE;
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_InvalidClientType(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetNoRequestType"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    cmdc_test_free_recommendationByPref_request(&request.request_tag.contentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetAllMandParams(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetAllMandParams"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByPref = &request.request_tag.contentRecommendedByPref;

    lContentRecommendedByPref->clientType = 105;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);

    cmdc_test_free_recommendationByPref_request(lContentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetNoClassificationList(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetNoClassificationList"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByPref = &request.request_tag.contentRecommendedByPref;

    lContentRecommendedByPref->clientType = 104;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));
    
    cmdc_test_free_recommendationByPref_request(lContentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetNoChannelsList(void)
{
    SYSTEM_STATUS                                       status;
    CMDC_ClientRegister_Handle                          clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t           request;
    SYSTEMLANG_ISO639                                   default_lang;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetChannelsList"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByPref = &request.request_tag.contentRecommendedByPref;

    lContentRecommendedByPref->clientType = 100;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));
    
    cmdc_test_free_recommendationByPref_request(lContentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetClassificationList(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetClassificationList"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByPref = &request.request_tag.contentRecommendedByPref;

    lContentRecommendedByPref->clientType = 104;

    /*Classfication ID*/    
    lContentRecommendedByPref->num_of_classifIds = 1;

    lContentRecommendedByPref->classificationIdList = (SYSTEMLOCATOR_Handle *) malloc(lContentRecommendedByPref->num_of_classifIds * sizeof (SYSTEMLOCATOR_Handle));

    if (!lContentRecommendedByPref->classificationIdList)
    {
        printf ("Malloc Failed\n");
    }
    
    if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty (SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &lContentRecommendedByPref->classificationIdList[0]))
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty Failed"));
    }
    else
    {
        if (SYSTEMLOCATOR_SetStringProperty(lContentRecommendedByPref->classificationIdList[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid://eventis.1") != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
        }
    }
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByPref_request(lContentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetChannelsList(void)
{
    SYSTEM_STATUS                                       status;
    CMDC_ClientRegister_Handle                          clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t           request;
    SYSTEMLANG_ISO639                                   default_lang;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;
    uint32_t                                            lDvbTriplet[2][6] = {{0x600, 0x5, 0x5b}, {0, 0, 0}};
    uint32_t                                            i;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetChannelsList"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByPref = &request.request_tag.contentRecommendedByPref;

    lContentRecommendedByPref->clientType = 100;

    /*Classfication ID*/    
    lContentRecommendedByPref->num_of_channels = 2;

    lContentRecommendedByPref->channelList = NULL;
    
    lContentRecommendedByPref->channelList = (SYSTEMLOCATOR_Handle *) malloc(lContentRecommendedByPref->num_of_channels * sizeof (SYSTEMLOCATOR_Handle));

    if (!lContentRecommendedByPref->channelList)
    {
        printf ("Malloc Failed\n");
    }
    else
        CMDC_TEST_DEBUG  (("lContentRecommendedByPref->channels= %d" , lContentRecommendedByPref->channelList));

    for (i = 0; i < lContentRecommendedByPref->num_of_channels; i++)
    {
        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty (SYSTEMLOCATOR_PROTOCOL_DVB , SYSTEMLOCATOR_TYPE_SERVICE_COMPONENTS, &lContentRecommendedByPref->channelList[i]))
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty Failed"));
        }
        else
        {
            Get_systemLocator_Channels (&lContentRecommendedByPref->channelList[i],
                                         lDvbTriplet[i][0],
                                         lDvbTriplet[i][1],
                                         lDvbTriplet[i][2]);  

            CMDC_TEST_DEBUG  (("lContentRecommendedByPref->channelList= %d" , lContentRecommendedByPref->channelList[i]));
        }
    }
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByPref_request(lContentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetClassificationListWithOptions(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetClassificationListWithOptions"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");

    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);

    lContentRecommendedByPref = &request.request_tag.contentRecommendedByPref;

    lContentRecommendedByPref->clientType = 104;

    /*Classfication ID*/    
    lContentRecommendedByPref->num_of_classifIds = 1;

    lContentRecommendedByPref->classificationIdList = (SYSTEMLOCATOR_Handle *) malloc(lContentRecommendedByPref->num_of_classifIds * sizeof (SYSTEMLOCATOR_Handle));

    if (!lContentRecommendedByPref->classificationIdList)
    {
        printf ("Malloc Failed\n");
    }

    if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty (SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &lContentRecommendedByPref->classificationIdList[0]))
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty Failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(lContentRecommendedByPref->classificationIdList[0], SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"crid:\\eventis.1") != SYSTEMLOCATOR_STATUS_OK)
    {    
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    lContentRecommendedByPref->lang = default_lang;
    if(SYSTEMSTRING_Create((uint8_t *)"F2", 2U, SYSTEMSTRING_ENCODING_DVB, default_lang, true, &lContentRecommendedByPref->genre) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Create failed"));
    }

    if(SYSTEMSTRING_Create((uint8_t *)"UPC", 3U, SYSTEMSTRING_ENCODING_DVB, default_lang, true, &lContentRecommendedByPref->broadcaster) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Create failed"));
    }
    lContentRecommendedByPref->contentSize = CMDC_API_CONTENT_SIZE_DETAILED;
    lContentRecommendedByPref->productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL;
    lContentRecommendedByPref->count = 5;
     
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByPref_request(lContentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetChannelListWithOptions(void)
{
    SYSTEM_STATUS                                       status;
    CMDC_ClientRegister_Handle                          clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t           request;
    SYSTEMLANG_ISO639                                   default_lang;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;
    uint32_t                                            lDvbTriplet[2][6] = {{0x600, 0x5, 0x5b}, {0, 0, 0}};
    uint32_t                                            i;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetChannelListWithOptions"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByPref = &request.request_tag.contentRecommendedByPref;

    lContentRecommendedByPref->clientType = 100;

    /*Classfication ID*/    
    lContentRecommendedByPref->num_of_channels = 2;

    lContentRecommendedByPref->channelList = NULL;
    
    lContentRecommendedByPref->channelList = (SYSTEMLOCATOR_Handle *) malloc(lContentRecommendedByPref->num_of_channels * sizeof (SYSTEMLOCATOR_Handle));

    if (!lContentRecommendedByPref->channelList)
    {
        printf ("Malloc Failed\n");
    }
    else
        CMDC_TEST_DEBUG  (("lContentRecommendedByPref->channels= %d" , lContentRecommendedByPref->channelList));

    for (i = 0; i < lContentRecommendedByPref->num_of_channels; i++)
    {
        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty (SYSTEMLOCATOR_PROTOCOL_DVB , SYSTEMLOCATOR_TYPE_SERVICE_COMPONENTS, &lContentRecommendedByPref->channelList[i]))
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty Failed"));
        }
        else
        {
            Get_systemLocator_Channels (&lContentRecommendedByPref->channelList[i],
                                         lDvbTriplet[i][0],
                                         lDvbTriplet[i][1],
                                         lDvbTriplet[i][2]);  

            CMDC_TEST_DEBUG  (("lContentRecommendedByPref->channelList= %d" , lContentRecommendedByPref->channelList[i]));
        }
    }

    lContentRecommendedByPref->lang = default_lang;
    lContentRecommendedByPref->contentSize = CMDC_API_CONTENT_SIZE_DETAILED;
    lContentRecommendedByPref->productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL;
    lContentRecommendedByPref->count = 5;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByPref_request(lContentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetWindowWithOptions(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetWindowWithOptions"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByPref = &request.request_tag.contentRecommendedByPref;

    lContentRecommendedByPref->clientType = 105;

    lContentRecommendedByPref->lang = default_lang;
    lContentRecommendedByPref->contentSize = CMDC_API_CONTENT_SIZE_DETAILED;
    lContentRecommendedByPref->productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL;
    lContentRecommendedByPref->count = 5;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByPref_request(lContentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetContentSizeBasic(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetContentSizeBasic"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByPref = &request.request_tag.contentRecommendedByPref;

    lContentRecommendedByPref->clientType = 105;
    lContentRecommendedByPref->contentSize = CMDC_API_CONTENT_SIZE_BASIC;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByPref_request(lContentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetContentSizeStandard(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetContentSizeStandard"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByPref = &request.request_tag.contentRecommendedByPref;

    lContentRecommendedByPref->clientType = 105;
    lContentRecommendedByPref->contentSize = CMDC_API_CONTENT_SIZE_STANDARD;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByPref_request(lContentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetContentSizeDetailed(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetContentSizeDetailed"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByPref = &request.request_tag.contentRecommendedByPref;

    lContentRecommendedByPref->clientType = 105;
    lContentRecommendedByPref->contentSize = CMDC_API_CONTENT_SIZE_DETAILED;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByPref_request(lContentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetProductRetrievalTypeDefault(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetProductRetrievalTypeDefault"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByPref = &request.request_tag.contentRecommendedByPref;

    lContentRecommendedByPref->clientType = 105;
    lContentRecommendedByPref->productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &lContentRecommendedByPref->defaultProductClassifId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(lContentRecommendedByPref->defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis://classif1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));
    
    test_cmdc_sem_lock(0);

    cmdc_test_free_recommendationByPref_request(lContentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByPref_SetProductRetrievalTypeAll(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lContentRecommendedByPref;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByPref_SetProductRetrievalTypeAll"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByPref_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByPref = &request.request_tag.contentRecommendedByPref;

    lContentRecommendedByPref->clientType = 105;
    lContentRecommendedByPref->productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentPrefRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByPref_request(lContentRecommendedByPref);
    test_destroy_all(clientHandle);
}

static void cmdc_test_free_recommendationByPref_request(CMDC_API_Recommend_Content_By_Preference_Request_t *pstRecContentContent)
{
    uint32_t i;
    
    CMDC_TEST_DECLARE_FUNC(("cmdc_test_free_recommendationByPref_request"));
   
    if (pstRecContentContent->profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        /*Profile ID*/
        if (SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_Destroy(pstRecContentContent->profileId))
        {
            CMDC_TEST_ERROR(("SYSTEMSTRING_Destroy failed"));
        }
    }

    if(pstRecContentContent->windows != NULL)
    {
        free(pstRecContentContent->windows);
    }

    if (pstRecContentContent->num_of_classifIds > 0)
    {
        /*Classfication ID*/
        for (i = 0; i < pstRecContentContent->num_of_classifIds; i++)
        {
            if(pstRecContentContent->classificationIdList [i] != SYSTEMLOCATOR_NULL_HANDLE)
            {
                if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Delete (pstRecContentContent->classificationIdList [i]))
                {
                    CMDC_TEST_ERROR(("SYSTEMLOCATOR_Delete Failed"));
                }
            }
        }
        free (pstRecContentContent->classificationIdList);
    }   

    if (pstRecContentContent->num_of_channels > 0)
    {
        /* Channels */  
        for (i = 0; i < pstRecContentContent->num_of_channels; i++)
        {
            if(pstRecContentContent->channelList [i] != SYSTEMLOCATOR_NULL_HANDLE)
            {
                if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Delete (pstRecContentContent->channelList [i]))
                {
                    CMDC_TEST_ERROR(("SYSTEMLOCATOR_Delete Failed"));
                }
            }
        }
        free (pstRecContentContent->channelList);
    }

    if (pstRecContentContent->broadcaster != SYSTEMSTRING_NULL_HANDLE)
    {
        if (SYSTEMSTRING_STATUS_OK !=  SYSTEMSTRING_Destroy(pstRecContentContent->broadcaster))
        {
            CMDC_TEST_ERROR(("SYSTEMSTRING_Destroy failed"));
        }
    }

    if (pstRecContentContent->genre != SYSTEMSTRING_NULL_HANDLE)
    {
        if (SYSTEMSTRING_STATUS_OK !=  SYSTEMSTRING_Destroy(pstRecContentContent->genre))
        {
            CMDC_TEST_ERROR(("SYSTEMSTRING_Destroy failed"));
        }
    
    }

    CMDC_TEST_FUNC_EXIT (0);
}

static const char *gTestCaseNames[] = 
{
    "REQ WITH NULL PARAMS",                                 /*0*/
    "REQ BEFORE CMDC INIT",                                 /*1*/                                 
    "REQ BEFORE SERVER LOC SET",                            /*2*/
    "REQ WITH NULL CLIENT HANDLE",                          /*3*/
    "REQ WITH INVALID REQ TYPE",                            /*4*/
    "REQ WITH NO PROFILE ID",                               /*5*/
    "REQ BEFORE INVALID CLIENT TYPE",                       /*6*/
    "REQ WITH ALL MANDATORY PARAMS",                        /*7*//*Client Type 105*/
    "REQ WITH NO CLASSIFICATIONS SET",                      /*8*//*Client Type 104*/
    "REQ WITH NO CHANNELS SET",                             /*9*//*Client Type 104*/
    "REQ WITH CLASSIFICATIONS SET",                         /*10*//*Client Type 104*/
    "REQ WITH CHANNELS SET",                                /*11*//*Client Type 100*/
    "REQ WITH CLASSIFICATIONS + ALL OPTIONAL VALUES",       /*12*/
    "REQ WITH CHANNELS + ALL OPTIONAL VALUES",              /*13*/
    "REQ WITH WINDOW + ALL OPTIONAL VALUES",                /*14*/
    "REQ WITH CONTENT SIZE BASIC",                          /*15*/
    "REQ WITH CONTENT SIZE STANDARD",                       /*16*/
    "REQ WITH CONTENT SIZE DETAILED",                       /*17*/
    "REQ WITH PRODUCT RETRIEVAL TYPE DEFAULT",              /*18*/
    "REQ WITH PRODUCT RETRIEVAL TYPE ALL"                   /*19*/
};

const CU_TestFunc gContentRecommByPrefTestsArr[] = 
{
    test_cmdc_contentRecommByPref_SendNullParams,
    test_cmdc_contentRecommByPref_RequestBeforeCmdcInit,
    test_cmdc_contentRecommByPref_RequestBeforeServerLocSet,
    test_cmdc_contentRecommByPref_SendNullClientHandle,
    test_cmdc_contentRecommByPref_SetNoRequestType,
    test_cmdc_contentRecommByPref_SetNoProfileId,
    test_cmdc_contentRecommByPref_InvalidClientType,
    test_cmdc_contentRecommByPref_SetAllMandParams,
    test_cmdc_contentRecommByPref_SetNoClassificationList,
    test_cmdc_contentRecommByPref_SetNoChannelsList,
    test_cmdc_contentRecommByPref_SetClassificationList,
    test_cmdc_contentRecommByPref_SetChannelsList,
    test_cmdc_contentRecommByPref_SetClassificationListWithOptions,
    test_cmdc_contentRecommByPref_SetChannelListWithOptions,
    test_cmdc_contentRecommByPref_SetWindowWithOptions,
    test_cmdc_contentRecommByPref_SetContentSizeBasic,
    test_cmdc_contentRecommByPref_SetContentSizeStandard,
    test_cmdc_contentRecommByPref_SetContentSizeDetailed,
    test_cmdc_contentRecommByPref_SetProductRetrievalTypeDefault,
    test_cmdc_contentRecommByPref_SetProductRetrievalTypeAll
};

CU_ErrorCode test_cmdc_add_test_suite_content_recommend_by_pref(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_content_recommend_by_pref"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test(pSuite, gTestCaseNames[lCount], gContentRecommByPrefTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}

