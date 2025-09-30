/*
   Copyright (c) NDS Limited 2006

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include "CUnit.h" 
#include "cmdc_api.h"
#include "cmdc_test.h"
#include "diag_log.h"
#include "CUnit.h"


extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;
void test_cmdc_initialize_before_CMDC_init(void)
{
    SYSTEM_STATUS                            lStatus;
    CMDC_API_Classification_Detail_Request_t lClassificationDetailRequest;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL, (void *)(&lClassificationDetailRequest));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED); 
}

void test_cmdc_initialize_send_Invalid_retrievalType(void)
{
    SYSTEM_STATUS                            lStatus;
    CMDC_ClientRegister_Handle               lClientHandle;
    uint8_t                                  lComponent_name[] = "TestApp";
    CMDC_API_Classification_Detail_Request_t lClassificationDetailRequest;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_UNDEF, (void *)&lClassificationDetailRequest);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_send_null_request(void)
{
    SYSTEM_STATUS                lStatus;
    CMDC_ClientRegister_Handle   lClientHandle;
    uint8_t                      lComponent_name[] = "TestApp";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_UNDEF, (void *)NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);

    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_classificationDetail_request(void)
{
    SYSTEM_STATUS                            lStatus;
    CMDC_ClientRegister_Handle               lClientHandle;
    uint8_t                                  lComponent_name[] = "TestApp";
    CMDC_API_Classification_Request_t        lClassificationRequest;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL, (void *)&lClassificationRequest);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_classificationHierarchy_request(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          lClientHandle;
    uint8_t                             lComponent_name[] = "TestApp";
    CMDC_API_Classification_Request_t   lClassificationRequest;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY, (void *)&lClassificationRequest);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_classificationSearch_request(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          lClientHandle;
    uint8_t                             lComponent_name[] = "TestApp";
    CMDC_API_Classification_Request_t   lClassificationRequest;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH_ON_CHANNEL, (void *)&lClassificationRequest);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_contentDetail_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Content_Request_t      lContentReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL, (void *)&lContentReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_contentDelivery_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Content_Request_t      lContentReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY, (void *)&lContentReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_contentGroupMember_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Content_Request_t      lContentReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER, (void *)&lContentReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_contentList_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Content_Request_t      lContentReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST, (void *)&lContentReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_contentSearch_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Content_Request_t      lContentReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH, (void *)&lContentReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_contentSuggestion_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Content_Request_t      lContentReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION, (void *)&lContentReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_contentBookmark_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Content_Request_t      lContentReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
   
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_BOOKMARK, (void *)&lContentReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_productContentList_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Content_Request_t      lContentReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_PRODUCT_CONTENT_LIST, (void *)&lContentReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_popularSearch_request(void)
{
    SYSTEM_STATUS                       lStatus;
    CMDC_ClientRegister_Handle          lClientHandle;
    uint8_t                             lComponent_name[] = "TestApp";
    CMDC_API_Popular_Search_Request_t   lPopularSearchRequest;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_POPULAR_SEARCHES, (void *)&lPopularSearchRequest);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_recommendContentByPref_request(void)
{
    SYSTEM_STATUS                               lStatus;
    CMDC_ClientRegister_Handle                  lClientHandle;
    uint8_t                                     lComponent_name[] = "TestApp";
    CMDC_API_Content_Recommendation_Request_t   lContentRecommendationReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE, (void *)&lContentRecommendationReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_recommendContentByContext_request(void)
{
    SYSTEM_STATUS                               lStatus;
    CMDC_ClientRegister_Handle                  lClientHandle;
    uint8_t                                     lComponent_name[] = "TestApp";
    CMDC_API_Content_Recommendation_Request_t   lContentRecommendationReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT, (void *)&lContentRecommendationReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_contentRating_request(void)
{
    SYSTEM_STATUS                               lStatus;
    CMDC_ClientRegister_Handle                  lClientHandle;
    uint8_t                                     lComponent_name[] = "TestApp";
    CMDC_API_Content_Recommendation_Request_t   lContentRecommendationReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING, (void *)&lContentRecommendationReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_redeemCoupon_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Promotion_Request_t    lPromotionReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_REDEEM_COUPON, (void *)&lPromotionReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_bundleProposal_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Promotion_Request_t    lPromotionReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_BUNDLE_PROPOSAL, (void *)&lPromotionReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_getMessage_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Promotion_Request_t    lPromotionReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE, (void *)&lPromotionReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_clickMessage_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Promotion_Request_t    lPromotionReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CLICK_MESSAGE, (void *)&lPromotionReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_promotionMessage_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Promotion_Request_t    lPromotionReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_PROMOTION_MESSAGE, (void *)&lPromotionReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_productDetail_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Product_Request_t      lProductReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_PRODUCT_DETAIL, (void *)&lProductReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_channelProductList_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Product_Request_t      lProductReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CHANNEL_PRODUCT_LIST, (void *)&lProductReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_contentProductList_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Product_Request_t      lProductReq;
    

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_PRODUCT_LIST, (void *)&lProductReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_purchaseProduct_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Product_Request_t      lProductReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_PURCHASE_PRODUCT, (void *)&lProductReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_purchasedProductList_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Product_Request_t      lProductReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_PURCHASED_PRODUCT_LIST, (void *)&lProductReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

void test_cmdc_initialize_reserveProduct_request(void)
{
    SYSTEM_STATUS                   lStatus;
    CMDC_ClientRegister_Handle      lClientHandle;
    uint8_t                         lComponent_name[] = "TestApp";
    CMDC_API_Product_Request_t      lProductReq;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_initialize_classificationDetail_request"));
    
    lStatus = CMDC_API_Init();
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent(lComponent_name, &lClientHandle, 0U, NULL);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));
    
    lStatus = CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT, (void *)&lProductReq);
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    
    lStatus =  CMDC_UnRegisterClientComponent(lClientHandle);
    CU_ASSERT_EQUAL(lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_UnRegisterClientComponent success"));

    lStatus = CMDC_API_Terminate();
    CU_ASSERT_EQUAL (lStatus,CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));
}

