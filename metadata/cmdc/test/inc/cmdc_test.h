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

#ifndef _CMDC_TEST_H
#define _CMDC_TEST_H

#include "cmdc_api.h"
#include "CUnit.h"
#include "Automated.h"

#include "diag_log.h"
#include "systemstring.h"

extern DIAG_LOG_uiSegmentId_t      g_cmdc_diag_test_id;

#define CMDC_TEST_DECLARE_FUNC(a)       DIAG_DECLARE_FUNCTION(a) ; do { DIAG_LOG_FN_ENTRY(g_cmdc_diag_test_id) ; } while(0)
#define CMDC_TEST_DEBUG(a)              DIAG_LOG_INFO(g_cmdc_diag_test_id,a)
#define CMDC_TEST_ERROR(a)              DIAG_LOG_ERROR(g_cmdc_diag_test_id,a)
#define CMDC_TEST_WARN(a)               DIAG_LOG_WARN(g_cmdc_diag_test_id,a)
#define CMDC_TEST_FUNC_EXIT(a)          do { DIAG_LOG_FN_EXIT(g_cmdc_diag_test_id,a) ;}while(0)
#define CMDC_TEST_PRINT(a)              printf("%s\n", a)

#define CMDC_TEST_COMPONENT_NAME        "TestApp"

void printSystemString(char *str, SYSTEMSTRING_Handle hdl);

void test_init_all(CMDC_ClientRegister_Handle *clientHandle, SYSTEMLANG_ISO639 *default_lang,
                   char *stbIdStr, char *householdIdStr);
void test_destroy_all(CMDC_ClientRegister_Handle clientHandle);

void test_cmdc_sem_init(void);
void test_cmdc_sem_destroy(void);
void test_cmdc_sem_lock(int expectedStatus);
void test_cmdc_sem_unlock(void);
void cmdc_server_set(uint32_t isNull);
void cmdc_server_details_set(uint32_t isNull);
SYSTEM_STATUS Set_ClientIdInfo(uint8_t *stbIdStr, uint8_t *householdIdStr);
void Set_LocalizationInfo(void);

void Get_systemLocator_Channels(SYSTEMLOCATOR_Handle    *plocator_handle,
                                 uint32_t               on_d,
                                 uint32_t               ts_id,
                                 uint32_t               svc_id);
SYSTEM_STATUS test_cmdc_GetChannelStrFromLocator(const SYSTEMLOCATOR_Handle channel, uint8_t **string);
void test_cmdc_create_channel_locator(uint32_t onId, uint32_t tsId, uint32_t sId, SYSTEMLOCATOR_Handle *channelLocator);



void PrintErrorResponse(CMDC_API_Error_Response_t *errorResponse);
void PrintMedia(CMDC_API_Media_t *media);
void PrintClassification(CMDC_API_Classification_t *classification);
void PrintExpandedClassification(CMDC_API_Expanded_Classification_t *expandedClassification);
void PrintBasicContent(CMDC_API_Basic_Content_t *basicContent);
void PrintContent(CMDC_API_Content_t *content);
void PrintCredit(CMDC_API_Credit_t *credit);
void PrintDetailedContent(CMDC_API_Detailed_Content_t *detailedContent);
void PrintTrigger(CMDC_API_Trigger_t *trigger);
void PrintProposalCondition(CMDC_API_Proposal_Condition_t *proposalCond);
void PrintBundleProposalCondition(CMDC_API_Bundle_Proposal_Condition_t *bundleProposalCond);
void PrintProposal(CMDC_API_Proposal_t *proposal);
void PrintProduct(CMDC_API_Product_t *product);
void PrintDefaultProduct(CMDC_API_Default_Product_t *defaultProduct);
void PrintDetailedProduct(CMDC_API_Detailed_Product_t *detailedProduct);
void PrintExpandedClassificationResponse(CMDC_API_Expanded_Classification_t *ptr_Expanded_Response);
void PrintClassificationHierarchyResponse(CMDC_API_Response_t *response);

void test_cmdc_initialize_before_CMDC_init(void);
void test_cmdc_initialize_send_Invalid_retrievalType(void);
void test_cmdc_initialize_send_null_request(void);
void test_cmdc_initialize_classificationDetail_request(void);
void test_cmdc_initialize_classificationHierarchy_request(void);
void test_cmdc_initialize_classificationSearch_request(void);
void test_cmdc_initialize_contentDetail_request(void);
void test_cmdc_initialize_contentDelivery_request(void);
void test_cmdc_initialize_contentGroupMember_request(void);
void test_cmdc_initialize_contentList_request(void);
void test_cmdc_initialize_contentSearch_request(void);
void test_cmdc_initialize_contentSuggestion_request(void);
void test_cmdc_initialize_contentBookmark_request(void);
void test_cmdc_initialize_productContentList_request(void);
void test_cmdc_initialize_popularSearch_request(void);
void test_cmdc_initialize_recommendContentByPref_request(void);
void test_cmdc_initialize_recommendContentByContext_request(void);
void test_cmdc_initialize_contentRating_request(void);
void test_cmdc_initialize_redeemCoupon_request(void);
void test_cmdc_initialize_bundleProposal_request(void);
void test_cmdc_initialize_getMessage_request(void);
void test_cmdc_initialize_clickMessage_request(void);
void test_cmdc_initialize_promotionMessage_request(void);
void test_cmdc_initialize_productDetail_request(void);
void test_cmdc_initialize_channelProductList_request(void);
void test_cmdc_initialize_contentProductList_request(void);
void test_cmdc_initialize_purchaseProduct_request(void);
void test_cmdc_initialize_purchasedProductList_request(void);
void test_cmdc_initialize_reserveProduct_request(void);

CU_ErrorCode test_cmdc_add_test_suite_content_list(CU_pSuite pSuite);


CU_ErrorCode test_cmdc_add_test_suite_content_search(CU_pSuite pSuite);
void test_cmdc_free_content_filter_params(CMDC_API_Content_Filter_Parameters_t *filterParams);
void test_cmdc_set_default_filter_params(char *funcName, CMDC_API_Content_Filter_Parameters_t *filterParameters, SYSTEMLANG_ISO639 default_lang);

CU_ErrorCode test_cmdc_add_test_suite_content_suggestion(CU_pSuite pSuite);
CU_ErrorCode test_cmdc_add_test_suite_content_rating(CU_pSuite pSuite);
CU_ErrorCode test_cmdc_add_test_suite_redeem_coupon(CU_pSuite pSuite);
CU_ErrorCode test_cmdc_add_test_suite_get_message(CU_pSuite pSuite);

void test_ContentList_NoCmdcInit_cunit(void);
void test_ContentList_NoCmdcServerSet_cunit(void);
void test_ContentList_NoClientRegistration_cunit(void);
void test_ContentList_NullParameter_cunit(void);
void test_ContentList_Success_cunit(void);

void test_ContentContextRecomm_No_Server_Set_cunit(void);
void test_ContentContextRecomm_No_Client_Registration_cunit(void);
void test_ContentContextRecomm_With_Null_cunit(void);
void test_ContentContextRecomm_ProfileID_cuint (void);
void test_ContentContextRecomm_AllMandatoryParams_cuint (void);
void test_ContentContextRecomm_Channel_ContentID_cunit (void);
void test_ContentContextRecomm_Channel_ContentID_All_cunit (void);
void test_ContentContextRecomm_Source_ContentId_cuint (void);
void test_ContentContextRecomm_Source_ContentId_All_cuint (void);

CU_ErrorCode test_cmdc_add_test_suite_content_recommend_by_pref(CU_pSuite pSuite);
CU_ErrorCode test_cmdc_add_test_suite_content_recommend_by_ctx(CU_pSuite pSuite);
CU_ErrorCode test_cmdc_add_test_suite_reserve_product(CU_pSuite pSuite);


void test_ContentProductList_No_Server_Set_cunit(void);
void test_ContentProductList_No_Client_Registration_cunit(void);
void test_ContentProductList_With_Null_Client_Handle_cunit(void);
void test_ContentProductList_Success_cunit (void);

CU_ErrorCode test_cmdc_add_test_suite_product_detail(CU_pSuite pSuite);
CU_ErrorCode test_cmdc_add_test_suite_purchase_product(CU_pSuite pSuite);
CU_ErrorCode test_cmdc_add_test_suite_classification_search(CU_pSuite pSuite);
CU_ErrorCode test_cmdc_add_test_suite_content_group_member(CU_pSuite pSuite);
CU_ErrorCode test_cmdc_add_test_suite_content_next_group_member(CU_pSuite pSuite);
CU_ErrorCode test_cmdc_add_test_suite_product_content_list(CU_pSuite pSuite);

void test_cmdcGetVersionString_cunit(void);
CU_ErrorCode test_cmdc_add_test_suite_set_unset_monitor(CU_pSuite pSuite);


void CMDC_API_MonitorErrorCallbackTest(CMDC_API_Error_Response_t *errResponse,      /* Decoded Error */
                                       uint32_t                  httpResonseCode,   /* http Response Code */
                                       uint8_t                   *compName) ;        /* Name */



#endif/*_CMDC_TEST_H*/

