/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#include "cmdc_api.h"
#include "cmdc_resources.h"
#include "cmdc_request.h"

void initializeClassificationDetailRequest(void *request);
void initializeClassificationHierarchyRequest(void *request);
void initializeClassificationSearchRequest(void *request);
void initializeContentDetailRequest(void *request);
void initializeContentDeliveryRequest(void *request);
void initializeContentGroupMemberRequest(void *request);
void initializeContentNextGroupMemberRequest(void *request);
void initializeContentListRequest(void *request);
void initializeContentSearchRequest(void *request);
void initializeContentSuggestionRequest(void *request);
void initializeContentBookmarkRequest(void *request);
void initializeProductContentListRequest(void *request);
void initializePopularSearchRequest(void *request);
void initializeRecommendContentByPrefRequest(void *request);
void initializeRecommendContentByContextRequest(void *request);
void initializeContentRatingRequest(void *request);
void initializeContentRatingPostRequest(void *request);
void initializeRedeemCouponRequest(void *request);
void initializeBundleProposalRequest(void *request);
void initializeGetMessageRequest(void *request);
void initializeClickMessageRequest(void *request);
void initializePromotionMessageRequest(void *request);
void initializeProductDetailRequest(void *request);
void initializeChannelProductListRequest(void *request);
void initializeContentProductListRequest(void *request);
void initializePurchaseProductRequest(void *request);
void initializePurchasedProductListRequest(void *request);
void initializeReserveProductRequest(void *request);
void initializeServiceListRequest(void *request);
void initializeScheduleInfoRequest(void *request);
void initializeTimeDetailRequest(void *request);

void initContentFilter(CMDC_API_Content_Filter_Parameters_t *contentFilter);


Initialize_Request g_intializeReqArr[CMDC_API_RETRIEVAL_TYPE_LAST] ={
                                                                    NULL,
                                                                    initializeClassificationDetailRequest,
                                                                    initializeClassificationHierarchyRequest,
                                                                    initializeClassificationSearchRequest,
                                                                    initializeContentDetailRequest,
                                                                    initializeContentDeliveryRequest,
                                                                    initializeContentGroupMemberRequest,
                                                                    initializeContentNextGroupMemberRequest,
                                                                    initializeContentListRequest,
                                                                    initializeContentSearchRequest,
                                                                    initializeContentSuggestionRequest,
                                                                    initializeContentBookmarkRequest,
                                                                    initializeProductContentListRequest,
                                                                    initializePopularSearchRequest,
                                                                    initializeRecommendContentByPrefRequest,
                                                                    initializeRecommendContentByContextRequest,
                                                                    initializeContentRatingRequest,
                                                                    initializeRedeemCouponRequest,
                                                                    initializeBundleProposalRequest,
                                                                    initializeGetMessageRequest,
                                                                    initializeClickMessageRequest,
                                                                    initializePromotionMessageRequest,
                                                                    initializeProductDetailRequest,
                                                                    initializeChannelProductListRequest,
                                                                    initializeContentProductListRequest,
                                                                    initializePurchaseProductRequest,
                                                                    initializePurchasedProductListRequest,
                                                                    initializeReserveProductRequest,
                                                                    initializeServiceListRequest,
                                                                    initializeScheduleInfoRequest,
                                                                    initializeTimeDetailRequest,
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_CONTENT_MEDIA_LIST*/
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_OFFER_CONTENT_LIST*/
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_RELATED_CONTENT*/
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_CONTENT_OFFER_LIST */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_OFFER_PROPERTIES */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_CATALOGUE */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_PROVIDER_GROUP_LIST */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_SERVER_STATUS */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_MARKETING_TARGET */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_OOB_TUNNEL */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_SERVICE_OFFER_LIST */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_ENTITLED_CONTENT_LIST */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_REGION_INFORMATION */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_CONTENT_CHAPTERS */
                                                                    initializeContentRatingPostRequest,/* CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING_POST */
                                                                    NULL,/* CMDC_API_RETRIEVAL_TYPE_CONTENT_LABELED_MULTIWORD_SUGGESTION */
                                                                    NULL /* CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_ID_LOOKUP */
                                                                    };

void initializeClassificationDetailRequest(void *request)
{
    CMDC_API_Classification_Request_t        *lClassficationReq        = (CMDC_API_Classification_Request_t *)request;
    CMDC_API_Classification_Detail_Request_t *lClassificationDetailReq = &(lClassficationReq->request_tag.classificationDetail);

    lClassficationReq->requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL;

    lClassificationDetailReq->num_of_classificationIds = 0U;
    lClassificationDetailReq->classificationIdList     = NULL;
    lClassificationDetailReq->lang                     = SYSTEMLANG_NONE;
    lClassificationDetailReq->setRegionId              = CMDC_API_BOOLEAN_TRUE;
}

void initializeClassificationHierarchyRequest(void *request)
{
    CMDC_API_Classification_Request_t           *lClassficationReq           = (CMDC_API_Classification_Request_t *)request;
    CMDC_API_Classification_Hierarchy_Request_t *lClassificationHierarchyReq = &(lClassficationReq->request_tag.classificationHierarchy);

    lClassficationReq->requestType = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;

    lClassificationHierarchyReq->parentClassificationId = SYSTEMLOCATOR_NULL_HANDLE;
    lClassificationHierarchyReq->lang                   = SYSTEMLANG_NONE;
    lClassificationHierarchyReq->adult                  = CMDC_API_BOOLEAN_UNDEF;
    lClassificationHierarchyReq->parentalRating         = CMDC_API_PARENTAL_RATING_INVALID;
    lClassificationHierarchyReq->expanded               = CMDC_CLASSIFICATION_HIERARCHY_EXPANDED_INVALID;
    lClassificationHierarchyReq->setRegionId            = CMDC_API_BOOLEAN_TRUE;
    lClassificationHierarchyReq->defaultFilter          = CMDC_API_BOOLEAN_FALSE;
}

void initializeClassificationSearchRequest(void *request)
{
    CMDC_API_Classification_Request_t                  *lClassficationReq = (CMDC_API_Classification_Request_t *)request;
    CMDC_API_Classification_Search_OnChannel_Request_t *lClassifSearchReq = &(lClassficationReq->request_tag.classificationSearchOnChannel);

    lClassficationReq->requestType          = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH;

    lClassifSearchReq->channel              = SYSTEMLOCATOR_NULL_HANDLE;
    lClassifSearchReq->lang                 = SYSTEMLANG_NONE;
    lClassifSearchReq->setRegionId          = CMDC_API_BOOLEAN_TRUE;
}

void initializeContentDetailRequest(void *request)
{
    CMDC_API_Content_Request_t        *lContentReq       = (CMDC_API_Content_Request_t *)request;
    CMDC_API_Content_Detail_Request_t *lContentDetailReq = &(lContentReq->request_tag.contentDetail);

    lContentReq->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL;
    lContentReq->useRandom   = false;
    lContentReq->randomPeriod = 0U;

    lContentDetailReq->profileId                 = SYSTEMSTRING_NULL_HANDLE;
    lContentDetailReq->num_of_contentInstanceIds = 0U;
    lContentDetailReq->contentInstanceIdList     = NULL;
    lContentDetailReq->lang                      = SYSTEMLANG_NONE;
    lContentDetailReq->contentSize               = CMDC_API_CONTENT_SIZE_UNDEF;
    lContentDetailReq->productRetrievalType      = CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF;
    lContentDetailReq->defaultProductClassifId   = SYSTEMLOCATOR_NULL_HANDLE;
}

void initializeContentDeliveryRequest(void *request)
{
    CMDC_API_Content_Request_t              *lContentReq         = (CMDC_API_Content_Request_t *)request;
    CMDC_API_Content_Delivery_Uri_Request_t *lContentDeliveryReq = &(lContentReq->request_tag.contentDelivery);

    lContentReq->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY;
    lContentReq->useRandom   = false;
    lContentReq->randomPeriod = 0U;

    lContentDeliveryReq->profileId                   = SYSTEMSTRING_NULL_HANDLE;
    lContentDeliveryReq->num_of_contentInstanceIds   = 0U;
    lContentDeliveryReq->contentInstanceIdList       = NULL;
}

void initializeContentGroupMemberRequest(void *request)
{
    CMDC_API_Content_Request_t              *lContentReq            = (CMDC_API_Content_Request_t *)request;
    CMDC_API_Content_Group_Member_Request_t *lContentGroupMemberReq = &(lContentReq->request_tag.contentGroupMember);

    lContentReq->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER;
    lContentReq->useRandom   = false;
    lContentReq->randomPeriod = 0U;

    lContentGroupMemberReq->profileId                   = SYSTEMSTRING_NULL_HANDLE;
    lContentGroupMemberReq->groupId                     = SYSTEMLOCATOR_NULL_HANDLE;
    lContentGroupMemberReq->lang                        = SYSTEMLANG_NONE;
    lContentGroupMemberReq->setRegionId                 = CMDC_API_BOOLEAN_UNDEF;
    lContentGroupMemberReq->contentSize                 = CMDC_API_CONTENT_SIZE_UNDEF;
    lContentGroupMemberReq->productRetrievalType        = CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF;
    lContentGroupMemberReq->defaultProductClassifId     = SYSTEMLOCATOR_NULL_HANDLE;
    lContentGroupMemberReq->locator                     = SYSTEMSTRING_NULL_HANDLE;
    lContentGroupMemberReq->direction                   = CMDC_API_DIRECTION_UNDEF;
    lContentGroupMemberReq->skipIndex                   = CMDC_API_CONTENT_SKIP_INDEX_INVALID;
    lContentGroupMemberReq->count                       = CMDC_API_CONTENT_COUNT_INVALID;
    lContentGroupMemberReq->productRetrievalPropertySet = CMDC_API_PRODUCT_PROPERTY_SET_UNDEF;
}

void initializeContentNextGroupMemberRequest(void *request)
{
    CMDC_API_Content_Request_t                   *lContentReq                = (CMDC_API_Content_Request_t *)request;
    CMDC_API_Content_Next_Group_Member_Request_t *lContentNextGroupMemberReq = &(lContentReq->request_tag.contentNextGroupMember);

    lContentReq->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER;
    lContentReq->useRandom   = false;
    lContentReq->randomPeriod = 0U;

    lContentNextGroupMemberReq->profileId                 = SYSTEMSTRING_NULL_HANDLE;
    lContentNextGroupMemberReq->groupId                   = SYSTEMLOCATOR_NULL_HANDLE;
    lContentNextGroupMemberReq->memberNumber              = 0U;
    lContentNextGroupMemberReq->lang                      = SYSTEMLANG_NONE;
    lContentNextGroupMemberReq->setRegionId               = CMDC_API_BOOLEAN_UNDEF;
    lContentNextGroupMemberReq->contentSize               = CMDC_API_CONTENT_SIZE_UNDEF;
    lContentNextGroupMemberReq->productRetrievalType      = CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF;
    lContentNextGroupMemberReq->defaultProductClassifId   = SYSTEMLOCATOR_NULL_HANDLE;
    lContentNextGroupMemberReq->locator                   = SYSTEMSTRING_NULL_HANDLE;
    lContentNextGroupMemberReq->direction                 = CMDC_API_DIRECTION_UNDEF;
    lContentNextGroupMemberReq->skipIndex                 = CMDC_API_CONTENT_SKIP_INDEX_INVALID;
    lContentNextGroupMemberReq->count                     = CMDC_API_CONTENT_COUNT_INVALID;
}

void initContentFilter(CMDC_API_Content_Filter_Parameters_t *contentFilter)
{
    contentFilter->lang                             = SYSTEMLANG_NONE;
    contentFilter->collapsingLocator                = SYSTEMSTRING_NULL_HANDLE;
    contentFilter->classificationId                 = SYSTEMLOCATOR_NULL_HANDLE;
    contentFilter->setRegionId                      = CMDC_API_BOOLEAN_UNDEF;
    contentFilter->adult                            = CMDC_API_BOOLEAN_UNDEF;
    contentFilter->parentalRating                   = CMDC_API_PARENTAL_RATING_INVALID;
    contentFilter->source                           = CMDC_API_CONTENT_SOURCE_UNDEF;
    contentFilter->channel                          = SYSTEMLOCATOR_NULL_HANDLE;
    contentFilter->broadcaster                      = SYSTEMSTRING_NULL_HANDLE;
    contentFilter->genre                            = SYSTEMSTRING_NULL_HANDLE;
    contentFilter->starRating                       = CMDC_API_CONTENT_STAR_RATING_INVALID;
    contentFilter->videoFormat                      = CMDC_API_CONTENT_VIDEO_FORMAT_UNDEF;
    contentFilter->num_of_broadcastDateTimes        = 0U;
    contentFilter->broadcastDateTimeArr             = NULL;
    contentFilter->priceFilter                      = CMDC_API_PRICE_FILTER_UNDEF;

    contentFilter->facetType                        = CMDC_API_CONTENT_FACET_UNDEF;
    contentFilter->num_of_facet_broadcastDateTimes  = 0U;
    contentFilter->facetBroadcastDateTimeArr        = NULL;
    contentFilter->sort                             = CMDC_API_SORT_TYPE_UNDEF;
    contentFilter->relevancyRules                   = SYSTEMSTRING_NULL_HANDLE;
    contentFilter->contentSize                      = CMDC_API_CONTENT_SIZE_UNDEF;
    contentFilter->productRetrievalType             = CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF;
    contentFilter->defaultProductClassifId          = SYSTEMLOCATOR_NULL_HANDLE;
    contentFilter->searchCriterion                  = NULL;

    contentFilter->locator                          = SYSTEMSTRING_NULL_HANDLE;
    contentFilter->direction                        = CMDC_API_DIRECTION_UNDEF;
    contentFilter->skipIndex                        = CMDC_API_CONTENT_SKIP_INDEX_INVALID;
    contentFilter->count                            = CMDC_API_CONTENT_COUNT_INVALID;
    contentFilter->excludeGroups                    = CMDC_API_BOOLEAN_UNDEF;
    contentFilter->audioLang                        = SYSTEMLANG_NONE;
    contentFilter->collapse                         = CMDC_API_BOOLEAN_UNDEF;

    contentFilter->productRetrievalPropertySet      = CMDC_API_PRODUCT_PROPERTY_SET_UNDEF;
}

void initializeContentListRequest(void *request)
{
    CMDC_API_Content_Request_t        *lContentReq       = (CMDC_API_Content_Request_t *)request;
    CMDC_API_Content_List_Request_t   *lContentListReq   = &(lContentReq->request_tag.contentList);

    lContentReq->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
    lContentReq->useRandom   = false;
    lContentReq->randomPeriod = 0U;

    lContentListReq->profileId = SYSTEMSTRING_NULL_HANDLE;
    lContentListReq->contentId = SYSTEMLOCATOR_NULL_HANDLE;
    initContentFilter(&lContentListReq->filterParameters);
}

void initializeContentSearchRequest(void *request)
{
    CMDC_API_Content_Request_t        *lContentReq       = (CMDC_API_Content_Request_t *)request;
    CMDC_API_Content_Search_Request_t *lContentSearchReq = &(lContentReq->request_tag.contentSearch);

    lContentReq->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH;
    lContentReq->useRandom   = false;
    lContentReq->randomPeriod = 0U;

    lContentSearchReq->profileId                         = SYSTEMSTRING_NULL_HANDLE;
    lContentSearchReq->searchCriterion.searchFieldType   = CMDC_API_CONTENT_SEARCH_UNDEF;
    lContentSearchReq->searchCriterion.searchString      = SYSTEMSTRING_NULL_HANDLE;
    initContentFilter(&lContentSearchReq->filterParameters);
}

void initializeContentSuggestionRequest(void *request)
{
    CMDC_API_Content_Request_t            *lContentReq           = (CMDC_API_Content_Request_t *)request;
    CMDC_API_Content_Suggestion_Request_t *lContentSuggestionReq = &(lContentReq->request_tag.contentSuggestion);

    lContentReq->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION;
    lContentReq->useRandom   = false;
    lContentReq->randomPeriod = 0U;

    lContentSuggestionReq->searchCriterion.searchFieldType   = CMDC_API_CONTENT_SEARCH_UNDEF;
    lContentSuggestionReq->searchCriterion.searchString      = SYSTEMSTRING_NULL_HANDLE;
    initContentFilter(&lContentSuggestionReq->filterParameters);
}

void initializeContentBookmarkRequest(void *request)
{
    CMDC_API_Content_Request_t          *lContentReq         = (CMDC_API_Content_Request_t *)request;
    CMDC_API_Content_Bookmark_Request_t *lContentBookmarkReq = &(lContentReq->request_tag.contentBookMark);

    lContentReq->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_BOOKMARK;
    lContentReq->useRandom   = false;
    lContentReq->randomPeriod = 0U;

    lContentBookmarkReq->profileId           = SYSTEMSTRING_NULL_HANDLE;
	lContentBookmarkReq->contentInstanceId   = SYSTEMLOCATOR_NULL_HANDLE;
}

void initializeProductContentListRequest(void *request)
{
    CMDC_API_Content_Request_t              *lContentReq            = (CMDC_API_Content_Request_t *)request;
    CMDC_API_Product_Content_List_Request_t *lProductContentListReq = &(lContentReq->request_tag.productContentList);

    lContentReq->requestType = CMDC_API_RETRIEVAL_TYPE_PRODUCT_CONTENT_LIST;
    lContentReq->useRandom   = false;
    lContentReq->randomPeriod = 0U;

    lProductContentListReq->profileId    = SYSTEMSTRING_NULL_HANDLE;
    lProductContentListReq->productId    = SYSTEMLOCATOR_NULL_HANDLE;
    lProductContentListReq->lang         = SYSTEMLANG_NONE;
    lProductContentListReq->contentSize  = CMDC_API_CONTENT_SIZE_UNDEF;
}

void initializePopularSearchRequest(void *request)
{
    CMDC_API_Popular_Search_Request_t *lPopularSearchReq = (CMDC_API_Popular_Search_Request_t *)request;

    lPopularSearchReq->count = 0U;
    lPopularSearchReq->lang  = SYSTEMLANG_NONE;
}

void initializeRecommendContentByPrefRequest(void *request)
{
    CMDC_API_Content_Recommendation_Request_t          *lRecommendationReq        = (CMDC_API_Content_Recommendation_Request_t *)request;
    CMDC_API_Recommend_Content_By_Preference_Request_t *lRecommendContenByPrefReq = &(lRecommendationReq->request_tag.contentRecommendedByPref);

    lRecommendationReq->requestType = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE;

    lRecommendContenByPrefReq->profileId                = SYSTEMSTRING_NULL_HANDLE;
    lRecommendContenByPrefReq->clientType               = 0U;
    lRecommendContenByPrefReq->num_of_windows           = 0U;
    lRecommendContenByPrefReq->windows                  = NULL;
    lRecommendContenByPrefReq->num_of_classifIds        = 0U;
    lRecommendContenByPrefReq->classificationIdList     = NULL;
    lRecommendContenByPrefReq->num_of_channels          = 0U;
    lRecommendContenByPrefReq->channelList              = NULL;
    lRecommendContenByPrefReq->lang                     = SYSTEMLANG_NONE;
    lRecommendContenByPrefReq->genre                    = SYSTEMSTRING_NULL_HANDLE;
    lRecommendContenByPrefReq->broadcaster              = SYSTEMSTRING_NULL_HANDLE;
    lRecommendContenByPrefReq->contentSize              = CMDC_API_CONTENT_SIZE_UNDEF;
    lRecommendContenByPrefReq->productRetrievalType     = CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF;
    lRecommendContenByPrefReq->defaultProductClassifId  = SYSTEMLOCATOR_NULL_HANDLE;
    lRecommendContenByPrefReq->count                    = CMDC_API_CONTENT_COUNT_INVALID;
}

void initializeRecommendContentByContextRequest(void *request)
{
    CMDC_API_Content_Recommendation_Request_t       *lRecommendationReq        = (CMDC_API_Content_Recommendation_Request_t *)request;
    CMDC_API_Recommend_Content_By_Context_Request_t *lRecommendContenByCtxReq  = &(lRecommendationReq->request_tag.contentRecommendedByContext);

    lRecommendationReq->requestType = CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT;

    lRecommendContenByCtxReq->profileId                  = SYSTEMSTRING_NULL_HANDLE;
    lRecommendContenByCtxReq->clientType                 = 0U;
    lRecommendContenByCtxReq->genre                      = SYSTEMSTRING_NULL_HANDLE;
    lRecommendContenByCtxReq->num_of_windows             = 0U;
    lRecommendContenByCtxReq->windows                    = NULL;
    lRecommendContenByCtxReq->num_of_channelAndContentId = 0U;
    lRecommendContenByCtxReq->channelAndContentIdList    = NULL;
    lRecommendContenByCtxReq->num_of_sourceAndContentId  = 0U;
    lRecommendContenByCtxReq->sourceAndContentIdList     = NULL;
    lRecommendContenByCtxReq->lang                       = SYSTEMLANG_NONE;
    lRecommendContenByCtxReq->contentSize                = CMDC_API_CONTENT_SIZE_UNDEF;
    lRecommendContenByCtxReq->productRetrievalType       = CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF;
    lRecommendContenByCtxReq->defaultProductClassifId    = SYSTEMLOCATOR_NULL_HANDLE;
    lRecommendContenByCtxReq->count                      = CMDC_API_CONTENT_COUNT_INVALID;
}

void initializeContentRatingRequest(void *request)
{
    CMDC_API_Content_Recommendation_Request_t   *lRecommendationReq = (CMDC_API_Content_Recommendation_Request_t *)request;
    CMDC_API_Content_Rating_Request_t           *lContentRatingReq  = &(lRecommendationReq->request_tag.rateContent);

    lRecommendationReq->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING;

    lContentRatingReq->profileId         = SYSTEMSTRING_NULL_HANDLE;
    lContentRatingReq->clientType        = 0U;
    lContentRatingReq->contentId         = SYSTEMLOCATOR_NULL_HANDLE;
    lContentRatingReq->contentSource     = CMDC_API_CONTENT_SOURCE_UNDEF;
    lContentRatingReq->rating            = CMDC_API_CONTENT_STAR_RATING_INVALID;
}

void initializeContentRatingPostRequest(void *request)
{
    CMDC_API_Content_Recommendation_Request_t *lRecommendationReq    =  (CMDC_API_Content_Recommendation_Request_t *)request;
    CMDC_API_Content_Rating_Post_Request_t    *lContentRatingPostReq =  &(lRecommendationReq->request_tag.ratePostContent);

    lRecommendationReq->requestType          = CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING_POST;

    lContentRatingPostReq->contentId         = SYSTEMSTRING_NULL_HANDLE;
    lContentRatingPostReq->contentInstanceId = 0U;
    lContentRatingPostReq->clientId          = SYSTEMLOCATOR_NULL_HANDLE;
    lContentRatingPostReq->contentSource     = CMDC_API_CONTENT_SOURCE_UNDEF;
    lContentRatingPostReq->panelId           = SYSTEMSTRING_NULL_HANDLE;
    lContentRatingPostReq->rating            = CMDC_API_CONTENT_STAR_RATING_INVALID;
    lContentRatingPostReq->likeOrDislike     = CMDC_API_CONTENT_STAR_RATING_INVALID;
}

void initializeRedeemCouponRequest(void *request)
{
    CMDC_API_Promotion_Request_t     *lPromotionRequest = (CMDC_API_Promotion_Request_t *)request;
    CMDC_API_Redeem_Coupon_Request_t *lRedeemCouponReq  = &(lPromotionRequest->request_tag.redeemCoupon);

    lPromotionRequest->requestType = CMDC_API_RETRIEVAL_TYPE_REDEEM_COUPON;

    lRedeemCouponReq->profileId   = SYSTEMSTRING_NULL_HANDLE;
    lRedeemCouponReq->couponId    = SYSTEMSTRING_NULL_HANDLE;
}

void initializeBundleProposalRequest(void *request)
{
    CMDC_API_Promotion_Request_t *lPromotionRequest = (CMDC_API_Promotion_Request_t *)request;
    CMDC_API_Bundle_Request_t    *lBundleReq        = &(lPromotionRequest->request_tag.bundleRequest);

    lPromotionRequest->requestType = CMDC_API_RETRIEVAL_TYPE_BUNDLE_PROPOSAL;

    lBundleReq->profileId    = SYSTEMSTRING_NULL_HANDLE;
    lBundleReq->lang         = SYSTEMLANG_NONE;
}

void initializeGetMessageRequest(void *request)
{
    CMDC_API_Promotion_Request_t   *lPromotionRequest = (CMDC_API_Promotion_Request_t *)request;
    CMDC_API_Get_Message_Request_t *lGetMessageReq = &(lPromotionRequest->request_tag.getMessage);

    lPromotionRequest->requestType = CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE;

    lGetMessageReq->profileId            = SYSTEMSTRING_NULL_HANDLE;
    lGetMessageReq->num_of_classifIds    = 0U;
    lGetMessageReq->classificationIdList = NULL;
    lGetMessageReq->lang                 = SYSTEMLANG_NONE;
}

void initializeClickMessageRequest(void *request)
{
    CMDC_API_Promotion_Request_t     *lPromotionRequest = (CMDC_API_Promotion_Request_t *)request;
    CMDC_API_Click_Message_Request_t *lClickMessageReq = &(lPromotionRequest->request_tag.clickMessage);

    lPromotionRequest->requestType = CMDC_API_RETRIEVAL_TYPE_CLICK_MESSAGE;

    lClickMessageReq->profileId                 = SYSTEMSTRING_NULL_HANDLE;
    lClickMessageReq->messageId.offerId         = SYSTEMSTRING_NULL_HANDLE;
    lClickMessageReq->messageId.communicationId = SYSTEMSTRING_NULL_HANDLE;
}

void initializePromotionMessageRequest(void *request)
{
    CMDC_API_Promotion_Request_t         *lPromotionRequest    = (CMDC_API_Promotion_Request_t *)request;
    CMDC_API_Promotion_Message_Request_t *lPromotionMessageReq = &(lPromotionRequest->request_tag.promotion);

    lPromotionRequest->requestType = CMDC_API_RETRIEVAL_TYPE_PROMOTION_MESSAGE;

    lPromotionMessageReq->profileId    = SYSTEMSTRING_NULL_HANDLE;
    lPromotionMessageReq->lang         = SYSTEMLANG_NONE;
}

void initializeProductDetailRequest(void *request)
{
    CMDC_API_Product_Request_t        *lProductRequest   = (CMDC_API_Product_Request_t *)request;
    CMDC_API_Product_Detail_Request_t *lProductDetailReq = &(lProductRequest->request_tag.productDetail);

    lProductRequest->requestType = CMDC_API_RETRIEVAL_TYPE_PRODUCT_DETAIL;

    lProductDetailReq->profileId         = SYSTEMSTRING_NULL_HANDLE;
    lProductDetailReq->num_of_products   = 0U;
    lProductDetailReq->productIdList     = NULL;
    lProductDetailReq->lang              = SYSTEMLANG_NONE;
}

void initializeChannelProductListRequest(void *request)
{
    CMDC_API_Product_Request_t              *lProductRequest        = (CMDC_API_Product_Request_t *)request;
    CMDC_API_Channel_Product_List_Request_t *lChannelProductListReq = &(lProductRequest->request_tag.channelProductList);

    lProductRequest->requestType = CMDC_API_RETRIEVAL_TYPE_CHANNEL_PRODUCT_LIST;

    lChannelProductListReq->profileId        = SYSTEMSTRING_NULL_HANDLE;
    lChannelProductListReq->num_of_channels  = 0U;
    lChannelProductListReq->channelList      = NULL;
    lChannelProductListReq->lang             = SYSTEMLANG_NONE;
}

void initializeContentProductListRequest(void *request)
{
    CMDC_API_Product_Request_t              *lProductRequest        = (CMDC_API_Product_Request_t *)request;
    CMDC_API_Content_Product_List_Request_t *lContentProductListReq = &(lProductRequest->request_tag.contentProductList);

    lProductRequest->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_PRODUCT_LIST;

    lContentProductListReq->profileId                = SYSTEMSTRING_NULL_HANDLE;
    lContentProductListReq->num_of_contents          = 0U;
    lContentProductListReq->contentInstanceIdList    = NULL;
    lContentProductListReq->productRetrievalType     = CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF;
    lContentProductListReq->defaultProductClassifId  = SYSTEMLOCATOR_NULL_HANDLE;
    lContentProductListReq->lang                     = SYSTEMLANG_NONE;
}

void initializePurchaseProductRequest(void *request)
{
    CMDC_API_Product_Request_t          *lProductRequest     = (CMDC_API_Product_Request_t *)request;
    CMDC_API_Purchase_Product_Request_t *lPurchaseProductReq = &(lProductRequest->request_tag.purchaseProduct);

    lProductRequest->requestType = CMDC_API_RETRIEVAL_TYPE_PURCHASE_PRODUCT;

    lPurchaseProductReq->profileId           = SYSTEMSTRING_NULL_HANDLE;
    lPurchaseProductReq->productProposalId   = SYSTEMLOCATOR_NULL_HANDLE;
    lPurchaseProductReq->price               = CMDC_API_PRICE_NOT_SET;
}

void initializeReserveProductRequest(void *request)
{
    CMDC_API_Product_Request_t         *lProductRequest        = (CMDC_API_Product_Request_t *)request;
    CMDC_API_Reserve_Product_Request_t *lReserveProductRequest = &(lProductRequest->request_tag.reserveProduct);

    lProductRequest->requestType = CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT;

    lReserveProductRequest->profileId           = SYSTEMSTRING_NULL_HANDLE;
    lReserveProductRequest->productProposalId   = SYSTEMLOCATOR_NULL_HANDLE;
    lReserveProductRequest->price               = CMDC_API_PRICE_NOT_SET;
}

void initializePurchasedProductListRequest(void *request)
{
    CMDC_API_Product_Request_t                *lProductRequest          = (CMDC_API_Product_Request_t *)request;
    CMDC_API_Purchased_Product_List_Request_t *lPurchasedProductListReq = &(lProductRequest->request_tag.purchasedProductList);

    lProductRequest->requestType = CMDC_API_RETRIEVAL_TYPE_PURCHASED_PRODUCT_LIST;

    lPurchasedProductListReq->profileId = SYSTEMSTRING_NULL_HANDLE;
    lPurchasedProductListReq->lang      = SYSTEMLANG_NONE;
}

void initializeServiceListRequest(void *request)
{
    CMDC_API_Service_Request_t *serviceListReq = (CMDC_API_Service_Request_t *)request;

    serviceListReq->lang                                       = SYSTEMLANG_NONE;
    serviceListReq->skipIndex                                  = 0U;
    serviceListReq->count                                      = 0U;
    serviceListReq->numofServices                              = 0U;
    serviceListReq->serviceIdList                              = NULL;
    serviceListReq->resultLocator                              = SYSTEMSTRING_NULL_HANDLE;

    serviceListReq->serviceSearchParameters.searchType         = CMDC_API_SERVICE_SEARCH_TYPE_UNDEF;
    serviceListReq->serviceSearchParameters.serviceName        = SYSTEMSTRING_NULL_HANDLE;
    serviceListReq->serviceSearchParameters.serviceDescription = SYSTEMSTRING_NULL_HANDLE;

    serviceListReq->serviceFilterParameters.filterType         = CMDC_API_SERVICE_FILTER_TYPE_UNDEF;
    serviceListReq->serviceFilterParameters.serviceType        = SYSTEMSTRING_NULL_HANDLE;
    serviceListReq->serviceFilterParameters.genre              = SYSTEMSTRING_NULL_HANDLE;
    serviceListReq->serviceFilterParameters.region             = SYSTEMSTRING_NULL_HANDLE;

    serviceListReq->serviceSortParameters.sortType             = CMDC_API_SERVICE_SORT_TYPE_UNDEF;
    serviceListReq->serviceSortParameters.alpha                = 0U;
    serviceListReq->serviceSortParameters.name                 = 0U;
    serviceListReq->serviceSortParameters.type                 = 0U;
    serviceListReq->serviceSortParameters.logicalChannelNum    = 0U;
    serviceListReq->serviceSortParameters.serviceOrder         = 0U;
    return;
}

void initializeScheduleInfoRequest(void *request)
{
    CMDC_API_Schedule_Request_t *gridListReq = (CMDC_API_Schedule_Request_t *)request;

    gridListReq->lang                                     = SYSTEMLANG_NONE;
    gridListReq->windowStart                              = 0U;
    gridListReq->windowEnd                                = 0U;
    gridListReq->direction                                = CMDC_API_SCHEDULE_REQUEST_DIRECTION_DEFAULT;
    gridListReq->skipIndex                                = 0U;
    gridListReq->count                                    = 0U;
    gridListReq->eventCount                               = 0U;
    gridListReq->numOfServices                            = 0U;
    gridListReq->serviceIdList                            = NULL;
    gridListReq->resultLocator                            = SYSTEMSTRING_NULL_HANDLE;

    gridListReq->scheduleFilterParameters.filterType      = CMDC_API_SCHEDULE_FILTER_TYPE_UNDEF;
    gridListReq->scheduleFilterParameters.region          = SYSTEMSTRING_NULL_HANDLE;
    gridListReq->scheduleFilterParameters.groupId         = SYSTEMSTRING_NULL_HANDLE;

    gridListReq->scheduleSortParameters.sortType          = CMDC_API_SCHEDULE_SORT_TYPE_UNDEF;
    gridListReq->scheduleSortParameters.alpha             = 0U;
    gridListReq->scheduleSortParameters.name              = 0U;
    gridListReq->scheduleSortParameters.type              = 0U;
    gridListReq->scheduleSortParameters.logicalChannelNum = 0U;
    gridListReq->scheduleSortParameters.serviceOrder      = 0U;

    gridListReq->scheduleSearchParameters.searchType      = CMDC_API_SCHEDULE_SEARCH_TYPE_UNDEF;
    gridListReq->scheduleSearchParameters.name            = SYSTEMSTRING_NULL_HANDLE;
    gridListReq->scheduleSearchParameters.description     = SYSTEMSTRING_NULL_HANDLE;
    return;
}

void initializeTimeDetailRequest(void *request)
{
    CMDC_API_Time_Request_t *timeReq = (CMDC_API_Time_Request_t *)request;

    timeReq->countryCode.country[0] = 0U;
    timeReq->countryCode.country[1] = 0U;
    timeReq->countryCode.country[2] = 0U;
    timeReq->region                 = CMDC_API_COUNTRY_REGION_CODE_INVALID;
    return;
}

