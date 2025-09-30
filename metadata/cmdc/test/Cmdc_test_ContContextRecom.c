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


/*global*/

extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;
extern  CMDC_API_Request_Handle           g_request_handle;


void ContentContextRecommResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                                CMDC_API_UserTag          user_tag,
                                                SYSTEM_STATUS             status,
                                                CMDC_API_Response_t       *response);
static void test_cmdc_contentRecommByCtx_SendNullParams(void);
static void test_cmdc_contentRecommByCtx_RequestBeforeCmdcInit(void);
static void test_cmdc_contentRecommByCtx_RequestBeforeServerLocSet(void);
static void test_cmdc_contentRecommByCtx_SendNullClientHandle(void);
static void test_cmdc_contentRecommByCtx_SetNoRequestType(void);
static void test_cmdc_contentRecommByCtx_SetNoProfileId(void);
static void test_cmdc_contentRecommByCtx_InvalidClientType(void);
static void test_cmdc_contentRecommByCtx_SetAllMandParams(void);
static void test_cmdc_contentRecommByCtx_SetNoChannelAndContentIdList(void);
static void test_cmdc_contentRecommByCtx_SetNoSourceAndContentIdList(void);
static void test_cmdc_contentRecommByCtx_SetChannelAndContentIdList(void);
static void test_cmdc_contentRecommByCtx_SetSourceAndContentIdList(void);
static void test_cmdc_contentRecommByCtx_SetChannelAndContentIdListWithOptions(void);
static void test_cmdc_contentRecommByCtx_SetSourceAndContentIdListWithOptions(void);
static void test_cmdc_contentRecommByCtx_SetWindowWithOptions(void);
static void test_cmdc_contentRecommByCtx_SetContentSizeStandard(void);
static void test_cmdc_contentRecommByCtx_SetContentSizeDetailed(void);
static void test_cmdc_contentRecommByCtx_SetProductRetrievalTypeDefault(void);
static void test_cmdc_contentRecommByCtx_SetProductRetrievalTypeAll(void);
static void cmdc_test_free_recommendationByCtx_request(CMDC_API_Recommend_Content_By_Context_Request_t *pstRecContentContent);
extern void PrintRecommendationResponse(CMDC_API_Response_t *response);

void ContentContextRecommResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("ContentContextRecommResponseListenerCb"));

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

static void test_cmdc_contenRecommByCtx_Set_Mandatory_Params(CMDC_API_Content_Recommendation_Request_t *contentRecommendReq, SYSTEMLANG_ISO639 default_lang)
{
    CMDC_API_Recommend_Content_By_Context_Request_t  *lContentRecommendedByCtx;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contenRecommByCtx_Set_Mandatory_Params"));
        
    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT, contentRecommendReq);

    lContentRecommendedByCtx = &contentRecommendReq->request_tag.contentRecommendedByContext;

    if(SYSTEMSTRING_STATUS_OK != SYSTEMSTRING_CreateLong((const uint8_t *)"wxyz", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &lContentRecommendedByCtx->profileId))
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_Create failed"));
    }

    lContentRecommendedByCtx->num_of_windows = 1U;

    lContentRecommendedByCtx->windows = (CMDC_API_Recommend_Window_Type_t *) malloc(lContentRecommendedByCtx->num_of_windows * sizeof (CMDC_API_Recommend_Window_Type_t));
    if(!lContentRecommendedByCtx->windows)
    {
        printf ("Malloc Failed\n");
    }
    
    lContentRecommendedByCtx->windows[0].startDateTime = 1200499500;
    lContentRecommendedByCtx->windows[0].endDateTime   = 1306604799;

    if(SYSTEMSTRING_Create((const uint8_t *)"70", 2U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &lContentRecommendedByCtx->genre) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_Create failed"));
    }
}

static void test_cmdc_contentRecommByCtx_SendNullParams(void)
{
    SYSTEM_STATUS                             status;
    CMDC_ClientRegister_Handle                clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SendNullParams"));

    status = CMDC_API_Content_Recommendation_Request(NULL, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_contentRecommByCtx_RequestBeforeCmdcInit(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_RequestBeforeCmdcInit"));

    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
     CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_contentRecommByCtx_RequestBeforeServerLocSet(void)
{
    SYSTEM_STATUS                             status;
    CMDC_API_Content_Recommendation_Request_t request;
    CMDC_ClientRegister_Handle                clientHandle = 0;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_RequestBeforeServerLocSet"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_contentRecommByCtx_SendNullClientHandle(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SendNullClientHandle"));

    status = CMDC_API_Init();
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    cmdc_server_set(0);

    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Request sent for request handle:%d", g_request_handle));
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    status = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_contentRecommByCtx_SetNoRequestType(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request = {0};
    SYSTEMLANG_ISO639                           default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetNoRequestType"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");

    request.requestType = CMDC_API_RETRIEVAL_TYPE_UNDEF;

    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_SetNoProfileId(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetNoProfileId"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE, &request);

    request.requestType = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE;
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_InvalidClientType(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_InvalidClientType"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    cmdc_test_free_recommendationByCtx_request(&request.request_tag.contentRecommendedByContext);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_SetAllMandParams(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Context_Request_t  *lContentRecommendedByCtx;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetAllMandParams"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByCtx = &request.request_tag.contentRecommendedByContext;

    lContentRecommendedByCtx->clientType = 101;
        
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByCtx_request(lContentRecommendedByCtx);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_SetNoChannelAndContentIdList(void)
{
    SYSTEM_STATUS                                    status;
    CMDC_ClientRegister_Handle                       clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t        request;
    SYSTEMLANG_ISO639                                default_lang;
    CMDC_API_Recommend_Content_By_Context_Request_t  *lContentRecommendedByCtx;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetNoChannelAndContentIdList"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByCtx = &request.request_tag.contentRecommendedByContext;

    lContentRecommendedByCtx->clientType = 102;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));
    
    cmdc_test_free_recommendationByCtx_request(lContentRecommendedByCtx);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_SetNoSourceAndContentIdList(void)
{
    SYSTEM_STATUS                                       status;
    CMDC_ClientRegister_Handle                          clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t           request;
    SYSTEMLANG_ISO639                                   default_lang;
    CMDC_API_Recommend_Content_By_Context_Request_t     *lContentRecommendedByCtx;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetSourceAndContentIdList"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByCtx = &request.request_tag.contentRecommendedByContext;

    lContentRecommendedByCtx->clientType = 103;

    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));
    
    cmdc_test_free_recommendationByCtx_request(lContentRecommendedByCtx);
    test_destroy_all(clientHandle);
}


static void test_cmdc_contentRecommByCtx_SetChannelAndContentIdList(void)
{
    SYSTEM_STATUS                                    status;
    CMDC_ClientRegister_Handle                       clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t        request;
    SYSTEMLANG_ISO639                                default_lang;
    CMDC_API_Recommend_Content_By_Context_Request_t  *lContentRecommendedByCtx;
    uint32_t                                         lDvbTriplet[2][6] = {{0x600, 0x5, 0051},{0, 0, 0}};
    uint8_t                                          *contentIdStr[] = {(uint8_t *)"crid://eventis.nl/00000000-0000-1000-0004-0000001267CA", (uint8_t *)"S1_E3"};
    int                                              i;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetChannelAndContentIdList"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByCtx = &request.request_tag.contentRecommendedByContext;

    lContentRecommendedByCtx->clientType = 102;

    lContentRecommendedByCtx->num_of_channelAndContentId = 2;

    lContentRecommendedByCtx->channelAndContentIdList = (CMDC_API_Channel_And_ContentId_Pair_t *) malloc (lContentRecommendedByCtx->num_of_channelAndContentId * sizeof (CMDC_API_Channel_And_ContentId_Pair_t));

    if (!lContentRecommendedByCtx->channelAndContentIdList)
    {
        CMDC_TEST_ERROR(("Malloc Failed \n"));
    }

    for (i = 0; i < lContentRecommendedByCtx->num_of_channelAndContentId; ++i)
    {
        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty (SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_SERVICE, &lContentRecommendedByCtx->channelAndContentIdList[i].channel))
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty Failed"));
        }
        else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty (SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &lContentRecommendedByCtx->channelAndContentIdList[i].contentId))
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty Failed"));
        }
        else
        {
            CMDC_TEST_DEBUG(("Get_systemLocator_Channels"));

            Get_systemLocator_Channels(&lContentRecommendedByCtx->channelAndContentIdList[i].channel,
                                        lDvbTriplet[i][0],
                                        lDvbTriplet[i][1],
                                        lDvbTriplet[i][2]);  

            if(SYSTEMLOCATOR_SetStringProperty(lContentRecommendedByCtx->channelAndContentIdList[i].contentId, SYSTEMLOCATOR_PROPID_S_CRID_URI, contentIdStr[i]) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
            }

            CMDC_TEST_DEBUG(("channels = %d Content ID = %d" , 
                             lContentRecommendedByCtx->channelAndContentIdList[i].channel,
                             lContentRecommendedByCtx->channelAndContentIdList[i].contentId));
        }
    }
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByCtx_request(lContentRecommendedByCtx);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_SetSourceAndContentIdList(void)
{
    SYSTEM_STATUS                                       status;
    CMDC_ClientRegister_Handle                          clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t           request;
    SYSTEMLANG_ISO639                                   default_lang;
    CMDC_API_Recommend_Content_By_Context_Request_t     *lContentRecommendedByCtx;
    uint8_t                                             *contentIdStr[] = {(uint8_t *)"crid://eventis.nl/00000000-0000-1000-0004-0000001267CA"};
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetSourceAndContentIdList"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByCtx = &request.request_tag.contentRecommendedByContext;

    lContentRecommendedByCtx->clientType = 103;

    lContentRecommendedByCtx->num_of_sourceAndContentId = 1;

    lContentRecommendedByCtx->sourceAndContentIdList = (CMDC_API_Source_And_ContentId_Pair_t *) malloc (lContentRecommendedByCtx->num_of_sourceAndContentId * \
                                                        sizeof (CMDC_API_Source_And_ContentId_Pair_t));

    if (!lContentRecommendedByCtx->sourceAndContentIdList)
    {
        printf ("Malloc Failed \n");
    }
    
    if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &lContentRecommendedByCtx->sourceAndContentIdList[0].contentId))
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty Failed"));
    }
    else if(SYSTEMLOCATOR_SetStringProperty(lContentRecommendedByCtx->sourceAndContentIdList[0].contentId, SYSTEMLOCATOR_PROPID_S_CRID_URI, contentIdStr[0]) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    lContentRecommendedByCtx->sourceAndContentIdList[0].contentSource = CMDC_API_CONTENT_SOURCE_LTV;

    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));
    
    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByCtx_request(lContentRecommendedByCtx);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_SetChannelAndContentIdListWithOptions(void)
{
    SYSTEM_STATUS                                    status;
    CMDC_ClientRegister_Handle                       clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t        request;
    SYSTEMLANG_ISO639                                default_lang;
    CMDC_API_Recommend_Content_By_Context_Request_t  *lContentRecommendedByCtx;
    uint32_t                                         lDvbTriplet[2][6] = {{0x600, 0x5, 0x51}, {0, 0, 0}};
    uint8_t                                          *contentIdStr[] = {(uint8_t *)"crid://eventis.nl/00000000-0000-1000-0004-0000001267CA", (uint8_t *)"S1_E3"};
    int                                              i;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetChannelAndContentIdListWithOptions"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByCtx = &request.request_tag.contentRecommendedByContext;

    lContentRecommendedByCtx->clientType = 102;

    lContentRecommendedByCtx->num_of_channelAndContentId = 2;

    lContentRecommendedByCtx->channelAndContentIdList = (CMDC_API_Channel_And_ContentId_Pair_t *) malloc (lContentRecommendedByCtx->num_of_channelAndContentId * sizeof (CMDC_API_Channel_And_ContentId_Pair_t));

    if (!lContentRecommendedByCtx->channelAndContentIdList)
    {
        CMDC_TEST_ERROR(("Malloc Failed \n"));
    }

    for (i = 0; i < lContentRecommendedByCtx->num_of_channelAndContentId; ++i)
    {
        if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty (SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_SERVICE, &lContentRecommendedByCtx->channelAndContentIdList[i].channel))
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty Failed"));
        }
        else if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty (SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &lContentRecommendedByCtx->channelAndContentIdList[i].contentId))
        {
            CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty Failed"));
        }
        else
        {
            CMDC_TEST_DEBUG(("Get_systemLocator_Channels"));

            Get_systemLocator_Channels(&lContentRecommendedByCtx->channelAndContentIdList[i].channel,
                                        lDvbTriplet[i][0],
                                        lDvbTriplet[i][1],
                                        lDvbTriplet[i][2]);  

            if(SYSTEMLOCATOR_SetStringProperty(lContentRecommendedByCtx->channelAndContentIdList[i].contentId, SYSTEMLOCATOR_PROPID_S_CRID_URI, contentIdStr[i]) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
            }

            CMDC_TEST_DEBUG  (("channels = %d Content ID = %d" , 
            lContentRecommendedByCtx->channelAndContentIdList[i].channel,
            lContentRecommendedByCtx->channelAndContentIdList[i].contentId));
        }
    }

    lContentRecommendedByCtx->contentSize = CMDC_API_CONTENT_SIZE_DETAILED;
    lContentRecommendedByCtx->productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL;
    lContentRecommendedByCtx->count = 5;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByCtx_request(lContentRecommendedByCtx);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_SetSourceAndContentIdListWithOptions(void)
{
    SYSTEM_STATUS                                       status;
    CMDC_ClientRegister_Handle                          clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t           request;
    SYSTEMLANG_ISO639                                   default_lang;
    CMDC_API_Recommend_Content_By_Context_Request_t     *lContentRecommendedByCtx;
    uint8_t                                             *contentIdStr[] = {(uint8_t *)"crid://eventis.nl/00000000-0000-1000-0004-0000001267CA"};
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetSourceAndContentIdListWithOptions"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByCtx = &request.request_tag.contentRecommendedByContext;

    lContentRecommendedByCtx->clientType = 103;

    lContentRecommendedByCtx->num_of_sourceAndContentId = 1;

    lContentRecommendedByCtx->sourceAndContentIdList = (CMDC_API_Source_And_ContentId_Pair_t *) malloc (lContentRecommendedByCtx->num_of_sourceAndContentId * \
                                                                                                        sizeof (CMDC_API_Source_And_ContentId_Pair_t));
    if (!lContentRecommendedByCtx->sourceAndContentIdList)
    {
        printf ("Malloc Failed \n");
    }
    
    if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_CreateEmpty (SYSTEMLOCATOR_PROTOCOL_TVA , SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &lContentRecommendedByCtx->sourceAndContentIdList[0].contentId))
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty Failed"));
    }

    
    if (SYSTEMLOCATOR_SetStringProperty(lContentRecommendedByCtx->sourceAndContentIdList[0].contentId, SYSTEMLOCATOR_PROPID_S_CRID_URI, contentIdStr[0]) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }

    lContentRecommendedByCtx->sourceAndContentIdList[0].contentSource = CMDC_API_CONTENT_SOURCE_LTV;

    lContentRecommendedByCtx->lang = default_lang;
    lContentRecommendedByCtx->contentSize = CMDC_API_CONTENT_SIZE_DETAILED;
    lContentRecommendedByCtx->productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL;
    lContentRecommendedByCtx->count = 5;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));
    
    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByCtx_request(lContentRecommendedByCtx);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_SetWindowWithOptions(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Context_Request_t  *lContentRecommendedByCtx;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetWindowWithOptions"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByCtx = &request.request_tag.contentRecommendedByContext;

    lContentRecommendedByCtx->clientType = 101;

    lContentRecommendedByCtx->lang = default_lang;
    lContentRecommendedByCtx->contentSize = CMDC_API_CONTENT_SIZE_DETAILED;
    lContentRecommendedByCtx->productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL;
    lContentRecommendedByCtx->count = 5;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));
    
    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByCtx_request(lContentRecommendedByCtx);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_SetContentSizeBasic(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Context_Request_t  *lContentRecommendedByCtx;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetContentSizeBasic"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByCtx = &request.request_tag.contentRecommendedByContext;

    lContentRecommendedByCtx->clientType = 101;
    lContentRecommendedByCtx->contentSize = CMDC_API_CONTENT_SIZE_BASIC;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByCtx_request(lContentRecommendedByCtx);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_SetContentSizeStandard(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Context_Request_t  *lContentRecommendedByCtx;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetContentSizeStandard"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByCtx = &request.request_tag.contentRecommendedByContext;

    lContentRecommendedByCtx->clientType = 101;
    lContentRecommendedByCtx->contentSize = CMDC_API_CONTENT_SIZE_STANDARD;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByCtx_request(lContentRecommendedByCtx);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_SetContentSizeDetailed(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Context_Request_t  *lContentRecommendedByCtx;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetContentSizeDetailed"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByCtx = &request.request_tag.contentRecommendedByContext;

    lContentRecommendedByCtx->clientType = 101;
    lContentRecommendedByCtx->contentSize = CMDC_API_CONTENT_SIZE_DETAILED;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByCtx_request(lContentRecommendedByCtx);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_SetProductRetrievalTypeDefault(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Context_Request_t  *lContentRecommendedByCtx;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetProductRetrievalTypeDefault"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByCtx = &request.request_tag.contentRecommendedByContext;

    lContentRecommendedByCtx->clientType = 101;
    lContentRecommendedByCtx->productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT;

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &lContentRecommendedByCtx->defaultProductClassifId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(lContentRecommendedByCtx->defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"eventis://classif1") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByCtx_request(lContentRecommendedByCtx);
    test_destroy_all(clientHandle);
}

static void test_cmdc_contentRecommByCtx_SetProductRetrievalTypeAll(void)
{
    SYSTEM_STATUS                               status;
    CMDC_ClientRegister_Handle                  clientHandle = 0;
    CMDC_API_Content_Recommendation_Request_t   request;
    SYSTEMLANG_ISO639                           default_lang;
    CMDC_API_Recommend_Content_By_Context_Request_t  *lContentRecommendedByCtx;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_contentRecommByCtx_SetProductRetrievalTypeAll"));

    test_init_all(&clientHandle, &default_lang, "9876", "1234");
    
    test_cmdc_contenRecommByCtx_Set_Mandatory_Params(&request, default_lang);
    
    lContentRecommendedByCtx = &request.request_tag.contentRecommendedByContext;

    lContentRecommendedByCtx->clientType = 101;
    lContentRecommendedByCtx->productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL;
    
    status = CMDC_API_Content_Recommendation_Request(&g_request_handle, clientHandle, ContentContextRecommResponseListenerCb, &request, 0);
    CU_ASSERT_EQUAL(status, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Content_Recommendation_Request status = %d", status));

    test_cmdc_sem_lock(0);
    
    cmdc_test_free_recommendationByCtx_request(lContentRecommendedByCtx);
    test_destroy_all(clientHandle);
}

void cmdc_test_free_recommendationByCtx_request(CMDC_API_Recommend_Content_By_Context_Request_t * pstRecContentByContext)
{
    uint32_t i;
    
    CMDC_TEST_DECLARE_FUNC(("cmdc_test_free_recommendationByCtx_request"));

    if(pstRecContentByContext->profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        /*Profile ID*/
        if (SYSTEMSTRING_STATUS_OK !=  SYSTEMSTRING_Destroy(pstRecContentByContext->profileId))
        {
            CMDC_TEST_DEBUG(("SYSTEMSTRING_Destroy failed"));
        }
    }

    if(pstRecContentByContext->num_of_windows > 0U)
    {
        /*Windows*/ 
        free (pstRecContentByContext->windows);
    }

    if (pstRecContentByContext->num_of_channelAndContentId > 0U)
    {
        for (i = 0; i < pstRecContentByContext->num_of_channelAndContentId; ++i)    
        {
            if(pstRecContentByContext->channelAndContentIdList[i].channel != SYSTEMLOCATOR_NULL_HANDLE)
            {
                if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Delete(pstRecContentByContext->channelAndContentIdList[i].channel))
                {
                    CMDC_TEST_ERROR(("SYSTEMLOCATOR_Delete Failed"));
                }
            }
            
            if(pstRecContentByContext->channelAndContentIdList[i].contentId != SYSTEMLOCATOR_NULL_HANDLE)
            {
                if(SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Delete(pstRecContentByContext->channelAndContentIdList[i].contentId))
                {
                    CMDC_TEST_ERROR(("SYSTEMLOCATOR_Delete Failed"));
                }
            }
        }
        free (pstRecContentByContext->channelAndContentIdList);
    }   

    if (pstRecContentByContext->num_of_sourceAndContentId > 0U)
    {
        /* Channels */  
        for (i = 0; i < pstRecContentByContext->num_of_sourceAndContentId; ++i)
        {
            if(pstRecContentByContext->sourceAndContentIdList[i].contentId != SYSTEMLOCATOR_NULL_HANDLE)
            {
                if (SYSTEMLOCATOR_STATUS_OK != SYSTEMLOCATOR_Delete(pstRecContentByContext->sourceAndContentIdList[i].contentId))
                {
                    CMDC_TEST_ERROR(("SYSTEMLOCATOR_Delete Failed"));
                }
            }
        }
        free (pstRecContentByContext->sourceAndContentIdList);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

static const char *gTestCaseNames[] = 
{
    "1.REQU WITH NULL PARAMS",                                     /*0*/
    "2.REQU BEFORE CMDC INIT",                                     /*1*/                                 
    "3.REQU BEFORE SERVER LOC SET",                                /*2*/
    "4.REQU WITH NULL CLIENT HANDLE",                              /*3*/
    "5.REQU WITH INVALID REQ TYPE",                                /*4*/
    "6.REQU WITH NO PROFILE ID",                                   /*5*/
    "7.REQU BEFORE INVALID CLIENT TYPE",                           /*6*/
    "8.REQU WITH ALL MANDATORY PARAMS",                            /*7*//*Client Type 101*/
    "9.1REQ WITH CHANNEL AND CONTENT ID NOT SET",                  /*8*//*Client Type 102*/
    "10.1REQ WITH SOURCE AND CONTENT ID NOT SET",                  /*9*//*Client Type 103*/
    "11.1REQ WITH CHANNEL AND CONTENT ID SET",                     /*10*//*Client Type 102*/
    "12.1REQ WITH SOURCE AND CONTENT ID SET",                      /*11*//*Client Type 103*/
    "13.1REQ WITH CHANNEL AND CONTENT ID + ALL OPTIONAL VALUES",   /*12*/
    "14.1REQ WITH SOURCE AND CONTENT ID + ALL OPTIONAL VALUES",    /*13*/
    "15.1REQ WITH WINDOW + ALL OPTIONAL VALUES",                   /*14*/
    "16.1REQ WITH CONTENT SIZE BASIC",                             /*15*/
    "17.1REQ WITH CONTENT SIZE STANDARD",                          /*16*/
    "18.1REQ WITH CONTENT SIZE DETAILED",                          /*17*/
    "19.1REQ WITH PRODUCT RETRIEVAL TYPE DEFAULT",                 /*18*/
    "20.1REQ WITH PRODUCT RETRIEVAL TYPE ALL"                      /*19*/
};

const CU_TestFunc gContentRecommByCtxTestsArr[] = 
{
    test_cmdc_contentRecommByCtx_SendNullParams,
    test_cmdc_contentRecommByCtx_RequestBeforeCmdcInit,
    test_cmdc_contentRecommByCtx_RequestBeforeServerLocSet,
    test_cmdc_contentRecommByCtx_SendNullClientHandle,
    test_cmdc_contentRecommByCtx_SetNoRequestType,
    test_cmdc_contentRecommByCtx_SetNoProfileId,
    test_cmdc_contentRecommByCtx_InvalidClientType,
    test_cmdc_contentRecommByCtx_SetAllMandParams,
    test_cmdc_contentRecommByCtx_SetNoChannelAndContentIdList,
    test_cmdc_contentRecommByCtx_SetNoSourceAndContentIdList,
    test_cmdc_contentRecommByCtx_SetChannelAndContentIdList,
    test_cmdc_contentRecommByCtx_SetSourceAndContentIdList,
    test_cmdc_contentRecommByCtx_SetChannelAndContentIdListWithOptions,
    test_cmdc_contentRecommByCtx_SetSourceAndContentIdListWithOptions,
    test_cmdc_contentRecommByCtx_SetWindowWithOptions,
    test_cmdc_contentRecommByCtx_SetContentSizeBasic,
    test_cmdc_contentRecommByCtx_SetContentSizeStandard,
    test_cmdc_contentRecommByCtx_SetContentSizeDetailed,
    test_cmdc_contentRecommByCtx_SetProductRetrievalTypeDefault,
    test_cmdc_contentRecommByCtx_SetProductRetrievalTypeAll
};

CU_ErrorCode test_cmdc_add_test_suite_content_recommend_by_ctx(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_content_recommend_by_ctx"));

    lMax = sizeof(gTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gTestCaseNames[lCount], gContentRecommByCtxTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}

