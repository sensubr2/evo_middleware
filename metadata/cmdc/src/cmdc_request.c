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

#include <stdio.h>
#include <stdlib.h>
#include <http_api.h>
#include <http_api_async.h>
#include <string.h>
#include <systemitc_api.h>

#include "cmdc_api.h"
#include "cmdc_internal.h"
#include "cmdc_resources.h"
#include "cmdc_request.h"
#include "cmdc_clientRegistration.h"
#include "cmdc_communication.h"

#define DVB_SERVICE_STR_LEN 32U

extern uint8_t                      g_cmdcInternalServerRetries;
extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;
extern MEMMAN_API_MemoryPoolHandle  *cmdcMemPoolHandle;
extern HTTP_API_ASYNC_Handle_t      *cmdcHttpQueueHdl;
extern SYSTEMUTIL_CTX_Context       cmdcSysUtilCtx;
extern SYSTEMITC_API_QUEUE          g_Cmdc_DelayedRequestQueue;
extern bool                         thread_delayed_request_shutdown;
extern SYSTEMUTIL_THR_Cond_t        cmdcConditionDelayedRequest;

extern void CMDC_getCurrentState(CMDC_API_AvailabilityStatus_t *value);

static SYSTEM_STATUS Cmdc_FormClassificationHierarchyReqURL(const CMDC_API_Classification_Hierarchy_Request_t *request, uint8_t *requestURL);
static SYSTEM_STATUS Cmdc_FormPopularSearchReqURL(const CMDC_API_Popular_Search_Request_t *lPopularSearchReq, uint8_t *requestURL);
static SYSTEM_STATUS Cmdc_FormClassificationSearchOnChannelReqURL(const CMDC_API_Classification_Search_OnChannel_Request_t *request, uint8_t *requestURL);

static SYSTEM_STATUS Cmdc_GetUrlForServiceList(const CMDC_API_Service_Request_t *request,
                                               uint8_t *url);
static SYSTEM_STATUS Cmdc_GetUrlForScheduleInfo(const CMDC_API_Schedule_Request_t *request,
                                                uint8_t *url);
static SYSTEM_STATUS Cmdc_GetUrlForTimeOffsetInfo(const CMDC_API_Time_Request_t *request,
                                                  uint8_t *url);
static SYSTEM_STATUS Cmdc_ClientRequestHandleCreate(CMDC_API_Retrieval_Type_t *requestType,
                                                    CMDC_API_Request_Handle   *requestHdl);
static SYSTEM_STATUS Cmdc_MakeRequestRandomize(CMDC_ClientRegister_Handle registeredClientHdl,
                               Cmdc_ClientRequest_t *clientRequest,
                               HTTP_API_Handle_t *httpSessionHdl,
                               CMDC_API_Retrieval_Type_t requestType,
                               const void *request,
                               CMDC_API_Request_Handle lRequestHdl,
                               bool useRandom,
                               uint32_t randomPeriod);
static SYSTEM_STATUS Cmdc_MakeRequest(CMDC_ClientRegister_Handle registeredClientHdl,
                               Cmdc_ClientRequest_t *clientRequest,
                               HTTP_API_Handle_t *httpSessionHdl,
                               CMDC_API_Retrieval_Type_t requestType, const void *request);
static SYSTEM_STATUS Cmdc_GetClientRequest(SYSTEMUTIL_DLIST_List_t requestList,
                                    CMDC_API_Request_Handle request_handle,
                                    Cmdc_ClientRequest_t *request);
static SYSTEM_STATUS Cmdc_GetClientInDelayedRequestAndRemove(CMDC_RegisteredClient_t         lRegisteredClient,CMDC_API_Request_Handle request_handle);
static int32_t Cmdc_CompareRequestHdl(const void *node, const void * value);
static int32_t Cmdc_CompareDelayedRequestHdl(const void *node, const void * value);
static void Cmdc_ExecuteDelayedRequest(uint32_t user_data_handle);
static SYSTEM_STATUS Cmdc_MakeRequestFromURL(CMDC_ClientRegister_Handle registeredClientHdl,
                               Cmdc_ClientRequest_t *clientRequest,
                               HTTP_API_Handle_t *httpSessionHdl,
                               CMDC_API_Retrieval_Type_t requestType,
                               uint8_t        *lRequestURL);

SYSTEM_STATUS Cmdc_GetRecommendRequestParams(CMDC_API_Content_Recommendation_Request_t *request, Cmdc_Request_Params_t *requestParams)
{
    SYSTEM_STATUS                                       lStatus = CMDC_API_STATUS_FAILED;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *contentRecommendedByPref;
    CMDC_API_Recommend_Content_By_Context_Request_t     *contentRecommendedByContext;

    CMDC_FN_ENTRY("Cmdc_GetRecommendResponseKeyType");

    switch(request->requestType)
    {
        case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE:
            contentRecommendedByPref = &request->request_tag.contentRecommendedByPref;
            if(contentRecommendedByPref->clientType == 104U)
            {
                requestParams->recommendRespKeyType = CMDC_API_RECOMMEND_KEY_TYPE_CLASSIFICATION_ID;
                if(contentRecommendedByPref->classificationIdList == NULL)
                {
                    CMDC_LOG_ERROR(("classificationIdList is NULL"));
                }
                else if (SYSTEMLOCATOR_GetType(contentRecommendedByPref->classificationIdList[0], &requestParams->locatorType) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetType failed"));
                }
                else
                {
                    lStatus = CMDC_API_STATUS_OK;
                }
            }
            else
            {
                CMDC_LOG_INFO(("No need of recommendRespKeyType"));
                lStatus = CMDC_API_STATUS_OK;
            }
            break;

        case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT:
            contentRecommendedByContext = &request->request_tag.contentRecommendedByContext;
            if(contentRecommendedByContext->clientType == 102U)
            {
                requestParams->recommendRespKeyType = CMDC_API_RECOMMEND_KEY_TYPE_CHANNEL;
                if(contentRecommendedByContext->channelAndContentIdList == NULL)
                {
                    CMDC_LOG_ERROR(("channelAndContentIdList is NULL"));
                }
                else if(SYSTEMLOCATOR_GetType(contentRecommendedByContext->channelAndContentIdList[0].contentId, &requestParams->locatorType) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetType failed"));
                }
                else
                {
                    lStatus = CMDC_API_STATUS_OK;
                }
            }
            else if(contentRecommendedByContext->clientType == 103U)
            {
                requestParams->recommendRespKeyType = CMDC_API_RECOMMEND_KEY_TYPE_CONTENT_ID;

                if(contentRecommendedByContext->sourceAndContentIdList == NULL)
                {
                    CMDC_LOG_ERROR(("sourceAndContentIdList is NULL"));
                }
                else if (SYSTEMLOCATOR_GetType(contentRecommendedByContext->sourceAndContentIdList[0].contentId, &requestParams->locatorType) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetType failed"));
                }
                else
                {
                    lStatus = CMDC_API_STATUS_OK;
                }
            }
            else
            {
                CMDC_LOG_INFO(("No need of recommendRespKeyType"));
                lStatus = CMDC_API_STATUS_OK;
            }
            break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING:
        case CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING_POST:
            lStatus = CMDC_API_STATUS_OK;
            break;

        default:
            requestParams->recommendRespKeyType = CMDC_API_RECOMMEND_KEY_TYPE_UNDEF;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_FormRequestURL(CMDC_API_Retrieval_Type_t requestType, const void *request, uint8_t *requestURL)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint8_t         *lAppendString;
    uint8_t         *lReqUrl = NULL;

    CMDC_FN_ENTRY("Cmdc_FormRequestURL");

    if(CMDC_API_STATUS_OK != CMDC_getCmdcInternalServerLocation(&lReqUrl))
    {
        return CMDC_API_STATUS_FAILED;
    }

    strncpy((char *)requestURL, (char *)lReqUrl, (size_t)strlen((char *)lReqUrl));
    requestURL[strlen((char *)lReqUrl)] = (uint8_t)'\0';
    CMDC_FREE(lReqUrl);

    CMDC_URL_Strcat((char *)requestURL, "/cmdc");
    lAppendString = CMDC_MALLOC(CMDC_MAX_URL_LEN);

    /* Nagarjuna: Why can't this be a stack variable? */
    if(NULL == lAppendString)
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed while allocating memory for URL"));
        return CMDC_API_STATUS_FAILED;
    }
    memset((void *)lAppendString, 0, (size_t)CMDC_MAX_URL_LEN);

    switch (requestType)
    {
        case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY:
            lStatus = Cmdc_FormClassificationHierarchyReqURL((CMDC_API_Classification_Hierarchy_Request_t *)request, lAppendString);
            if (lStatus != CMDC_API_STATUS_OK)
            {
                lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
                CMDC_LOG_ERROR(("Cmdc_FormClassificationHierarchyReqURL failed"));
            }
            break;

        case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH:
            lStatus = Cmdc_FormClassificationSearchOnChannelReqURL((CMDC_API_Classification_Search_OnChannel_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_POPULAR_SEARCHES:
            lStatus = Cmdc_FormPopularSearchReqURL((CMDC_API_Popular_Search_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL:
            lStatus = Cmdc_GetUrlForContentDetailRequest((CMDC_API_Content_Detail_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER:
            lStatus = Cmdc_GetUrlForContentGroupReq((CMDC_API_Content_Group_Member_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER:
            lStatus = Cmdc_GetUrlForContentNextGroupMemberRequest((CMDC_API_Content_Next_Group_Member_Request_t*)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE:
            lStatus = Cmdc_GetUrlForContentPrefRecommendationReq((CMDC_API_Recommend_Content_By_Preference_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT:
            lStatus = Cmdc_GetUrlForContentContextRecommendationReq((CMDC_API_Recommend_Content_By_Context_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH:
            lStatus = Cmdc_GetUrlForContentSearchRequest((CMDC_API_Content_Search_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION:
            lStatus = Cmdc_GetUrlForContentSuggestionRequest((CMDC_API_Content_Suggestion_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_PRODUCT_LIST:
            lStatus = Cmdc_GetUrlForContentProductListReq((CMDC_API_Content_Product_List_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST:
            lStatus = Cmdc_FormUrlForContentListRequest((CMDC_API_Content_List_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_PRODUCT_CONTENT_LIST:
            lStatus = Cmdc_FormUrlForProductContentListRequest((CMDC_API_Product_Content_List_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_PRODUCT_DETAIL:
            lStatus = Cmdc_FormUrlForProductDetailRequest((CMDC_API_Product_Detail_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_PURCHASE_PRODUCT:
            lStatus = Cmdc_FormUrlForPurchaseProductRequest((CMDC_API_Purchase_Product_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT:
            lStatus = Cmdc_GetUrlForReserveProductReq((CMDC_API_Reserve_Product_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING:
             lStatus = Cmdc_GetUrlForContentRatingRequest((CMDC_API_Content_Rating_Request_t *)request, lAppendString);
             break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING_POST:
             lStatus = Cmdc_GetUrlForContentRatingPostRequest((CMDC_API_Content_Rating_Post_Request_t *)request, lAppendString);
             break;

        case CMDC_API_RETRIEVAL_TYPE_REDEEM_COUPON:
             lStatus = Cmdc_GetUrlForRedeemCouponRequest((CMDC_API_Redeem_Coupon_Request_t*)request, lAppendString);
             break;

        case CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE:
             lStatus = Cmdc_GetUrlForGetMessageRequest((CMDC_API_Get_Message_Request_t*)request, lAppendString);
             break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_BOOKMARK:
            lStatus = Cmdc_GetUrlForContentBookMarkReq((CMDC_API_Content_Bookmark_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST:
            lStatus = Cmdc_GetUrlForServiceList((CMDC_API_Service_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_SCHEDULE_INFO:
            lStatus = Cmdc_GetUrlForScheduleInfo((CMDC_API_Schedule_Request_t *)request, lAppendString);
            break;

        case CMDC_API_RETRIEVAL_TYPE_TIME_DETAIL_INFO:
            lStatus = Cmdc_GetUrlForTimeOffsetInfo((CMDC_API_Time_Request_t *)request, lAppendString);
            break;

        default:
            CMDC_LOG_INFO(("Other request types yet to be implemented"));
    }

    if(lStatus != CMDC_API_STATUS_OK)
    {
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
        CMDC_LOG_ERROR(("forming the Url failed"));
    }
    else
    {
        CMDC_URL_Strcat((char *)requestURL, (char *)lAppendString);
                CMDC_LOG_MIL(("requestURL = %s", requestURL));
            }

    CMDC_FREE(lAppendString);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_FormClassificationHierarchyReqURL(const CMDC_API_Classification_Hierarchy_Request_t *request, uint8_t *requestURL)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_OK;
    SYSTEMLANG_ISO639_CODE      lSysLangCode;
    uint8_t                     lAppendString[100] = {0U};
    uint8_t                     lParentClassificationId[CMDC_MAX_SYSLOC_STRING_SIZE] = {0U};
    uint8_t                     *lUrlEncodedStr = NULL;
    uint8_t                     *lRegionId = NULL;
    uint8_t                     *lCatalogueId = NULL;

    CMDC_FN_ENTRY("Cmdc_FormClassificationHierarchyReqURL");

    /* Initialize "requestURL" to empty string */
    strcpy((char *)requestURL, "");

    CMDC_URL_Strcat((char *)requestURL, "/classification");

    /* Get "parentClassificationId" */
    if (request->parentClassificationId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        if (SYSTEMLOCATOR_GetStringProperty(request->parentClassificationId,
                                            SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                            CMDC_MAX_SYSLOC_STRING_SIZE,
                                            lParentClassificationId) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetStringProperty failed"));
        }
        else
        {
            if ((lUrlEncodedStr = (uint8_t *)HTTP_API_Escape((const char *)lParentClassificationId, (int)strlen((char *)lParentClassificationId))) == NULL)
            {
                CMDC_LOG_ERROR(("HTTP_API_Escape failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                sprintf((char *)lAppendString, "/%s/classification", lUrlEncodedStr);
                CMDC_URL_Strcat((char *)requestURL, (char *)lAppendString);
                HTTP_API_Free((char *)lUrlEncodedStr);
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"parentClassificationId\" parameter not present"));
    }

    CMDC_URL_Strcat((char *)requestURL, "?");

    /* Get "lang" */
    if (request->lang != SYSTEMLANG_NONE)
    {
        if (SYSTEMLANG_GetIso639Code(request->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            sprintf((char *)lAppendString, "lang=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
            CMDC_URL_Strcat((char *)requestURL, (char *)lAppendString);
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"lang\" parameter not present"));
    }

    /* Get "adult" */
    if (request->adult != CMDC_API_BOOLEAN_UNDEF)
    {
        if (request->adult == CMDC_API_BOOLEAN_TRUE)
        {
            CMDC_URL_Strcat((char *)requestURL, "&adult=true");
        }
        else
        {
            CMDC_URL_Strcat((char *)requestURL, "&adult=false");
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"adult\" parameter not present"));
    }

    /* Get "parentalRating" */
    if (request->parentalRating != CMDC_API_PARENTAL_RATING_INVALID)
    {
        sprintf((char *)lAppendString, "&parentalRating=%d", request->parentalRating);
        CMDC_URL_Strcat((char *)requestURL, (char *)lAppendString);
    }
    else
    {
        CMDC_LOG_INFO(("\"parentalRating\" parameter not present"));
    }

    /* Get "expanded" */
    if (request->expanded != CMDC_CLASSIFICATION_HIERARCHY_EXPANDED_INVALID)
    {
        sprintf((char *)lAppendString, "&expanded=%d", request->expanded);
        CMDC_URL_Strcat((char *)requestURL, (char *)lAppendString);
    }
    else
    {
        CMDC_LOG_INFO(("\"expanded\" parameter not present"));
    }

    if(CMDC_API_STATUS_OK == CMDC_getRegionId(&lRegionId))
    {
        if((strcmp((char *)lRegionId, "") != 0) && (request->setRegionId == CMDC_API_BOOLEAN_TRUE))
        {
            CMDC_URL_Strcat((char *)requestURL, "&region=");
            CMDC_URL_Strcat((char *)requestURL, (char *)lRegionId);
        }

        CMDC_FREE(lRegionId);
    }

    if(CMDC_API_STATUS_OK == CMDC_getCatalogueId(&lCatalogueId))
    {
        if(strcmp((char *)lCatalogueId, "") != 0)
        {
            CMDC_URL_Strcat((char *)requestURL, "&catalogueId=");
            CMDC_URL_Strcat((char *)requestURL, (char *)lCatalogueId);
        }

        CMDC_FREE(lCatalogueId);
    }
    /* Get "defaultFilter" */
    if (request->defaultFilter == CMDC_API_BOOLEAN_TRUE)
    {
        CMDC_URL_Strcat((char *)requestURL, "&expandedFilter=default~true");
    }

    CMDC_LOG_INFO(("URL for classification hierarchy request = %s", requestURL));

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_FormClassificationSearchOnChannelReqURL(const CMDC_API_Classification_Search_OnChannel_Request_t *request, uint8_t *requestURL)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_OK;
    SYSTEMLANG_ISO639_CODE      lSysLangCode;
    uint8_t                     lAppendString[100] = "";
    uint8_t                     *lChannelStr = NULL;
    uint8_t                     *lRegionId = NULL;

    CMDC_FN_ENTRY("Cmdc_FormClassificationSearchOnChannelReqURL");

    /* Initialize "requestURL" to empty string */
    strcpy((char *)requestURL, "");

    if(request->channel != SYSTEMLOCATOR_NULL_HANDLE)
    {
        CMDC_URL_Strcat((char *)requestURL, "/classification/search/channel~");
        if(Cmdc_GetChannelStrFromLocator(&request->channel, 1U, &lChannelStr) == CMDC_API_STATUS_OK)
        {
            CMDC_URL_Strcat((char *)requestURL, (char *)lChannelStr);
            CMDC_URL_Strcat((char *)requestURL, "?");
            CMDC_FREE(lChannelStr);
            if(request->lang != SYSTEMLANG_NONE)
            {
                if(SYSTEMLANG_GetIso639Code(request->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
                }
                else
                {
                    sprintf((char *)lAppendString, "lang=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
                    CMDC_URL_Strcat((char *)requestURL, (const char *)lAppendString);
                }
            }

            if(CMDC_API_STATUS_OK == CMDC_getRegionId(&lRegionId))
            {

                if((strcmp((char *)lRegionId, "") != 0) && (request->setRegionId == CMDC_API_BOOLEAN_TRUE))
                {
                    CMDC_URL_Strcat((char *)requestURL, "&region=");
                    CMDC_URL_Strcat((char *)requestURL, (char *)lRegionId);
                }

                CMDC_FREE(lRegionId);
            }
        }
        else
        {
            CMDC_LOG_ERROR(("Cmdc_GetChannelStrFromLocator failed"));
            lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
        }

    }
    else
    {
        CMDC_LOG_ERROR(("Valid channel is mandatory"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_FormPopularSearchReqURL(const CMDC_API_Popular_Search_Request_t *lPopularSearchReq, uint8_t *requestURL)
{
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_OK;
    SYSTEMLANG_ISO639_CODE              lSysLangCode;
    uint8_t                             lAppendString[400];

    CMDC_FN_ENTRY("Cmdc_FormPopularSearchReqURL");

    CMDC_URL_Strcat((char *)requestURL, "/search/popular?");

    if (lPopularSearchReq->lang != SYSTEMLANG_NONE)
    {
        if (SYSTEMLANG_GetIso639Code(lPopularSearchReq->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
        }
        else
        {
            sprintf((char *)lAppendString, "lang=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
            CMDC_URL_Strcat((char *)requestURL, (char *)lAppendString);
        }
    }
    else
    {
        CMDC_LOG_INFO(("Language not present"));
    }

    if(lPopularSearchReq->count > 0U)
    {
        sprintf((char *)lAppendString, "&count=%d",lPopularSearchReq -> count);
        CMDC_URL_Strcat((char *)requestURL,(char *)lAppendString);
    }
    else
    {
        CMDC_LOG_INFO(("Count not present"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


static SYSTEM_STATUS Cmdc_GetUrlForServiceList(const CMDC_API_Service_Request_t *request,
                                               uint8_t *url)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    SYSTEMLANG_ISO639_CODE lSysLangCode;
    uint32_t lIndx = 0U;
    uint8_t lBufSmall[200] = {0U};
    uint8_t *preStr = NULL;

    CMDC_FN_ENTRY("Cmdc_GetUrlForServiceList");

    do
    {

        CMDC_URL_Strcat((char *)url, "/services?");

        /* Append the language field */
        if(SYSTEMLANG_NONE != request->lang)
        {
            if(SYSTEMLANG_GetIso639Code(request->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
            {
                lStatus = CMDC_API_STATUS_FAILED;
                CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed in serviceList API"));
                break; /* break out of do{}while */
            }
            else
            {
                sprintf((char *)lBufSmall, "lang=%c%c%c", lSysLangCode.code[0],
                                                          lSysLangCode.code[1],
                                                          lSysLangCode.code[2]);

                CMDC_URL_Strcat((char *)url, (char *)lBufSmall);
            }
        }
        else
        {
            CMDC_LOG_WARN(("Language not specified, default SI language will be returned"));
        }

        /* Append the service-id list */
        if((0U < request->numofServices) && (NULL != request->serviceIdList))
        {
            for(lIndx = 0U; lIndx < request->numofServices; lIndx++)
            {
                preStr = (uint8_t *)((lIndx == 0U)?"&serviceList=":",");

                lStatus = Cmdc_AppendSysStringToUrl(request->serviceIdList[lIndx],
                                                    preStr,
                                                    url);

                if(CMDC_API_STATUS_OK != lStatus)
                {
                    CMDC_LOG_ERROR(("NULL service-id handle passed for serviceList API"));
                    break; /* break out of for() */
                }
            }

            if(CMDC_API_STATUS_OK != lStatus)
            {
                break; /* break out of do{}while */
            }
        }

        /* Append the count */
        if(0U != request->count)
        {
            sprintf((char *)lBufSmall, "&count=%u", request->count);
            CMDC_URL_Strcat((char *)url, (char *)lBufSmall);
        }

        /* Append the skipIndex */
        if(0U != request->skipIndex)
        {
            sprintf((char *)lBufSmall, "&skipIndex=%u", request->skipIndex);
            CMDC_URL_Strcat((char *)url, (char *)lBufSmall);
        }

        /* Add Search params to URL */
        /* 1.Search based on service-name */
        if(0U != (request->serviceSearchParameters.searchType & CMDC_API_SERVICE_SEARCH_TYPE_SERVICE_NAME))
        {
            lStatus = Cmdc_AppendSysStringToUrl(request->serviceSearchParameters.serviceName,
                                                (uint8_t *)"&q=name~",
                                                url);

            if(CMDC_API_STATUS_OK != lStatus)
            {
                CMDC_LOG_ERROR(("NULL Search string passed for serviceList API"));
                break; /* break out of do{}while */
            }
        }

        /* 2.Search based on service-description */
        if(0U != (request->serviceSearchParameters.searchType & CMDC_API_SERVICE_SEARCH_TYPE_SERVICE_DESCRIPTION))
        {
            lStatus = Cmdc_AppendSysStringToUrl(request->serviceSearchParameters.serviceDescription,
                                                (uint8_t *)"&q=description~",
                                                url);

            if(CMDC_API_STATUS_OK != lStatus)
            {
                CMDC_LOG_ERROR(("NULL Search string passed for serviceList API"));
                break; /* break out of do{}while */
            }
        }

        /* Add Filter params to the URL */
        /* 1.Filter based on Genre */
        if(0U != (request->serviceFilterParameters.filterType & CMDC_API_SERVICE_FILTER_TYPE_GENRE))
        {
            lStatus = Cmdc_AppendSysStringToUrl(request->serviceFilterParameters.genre,
                                                (uint8_t *)"&filter=genre~",
                                                url);

            if(CMDC_API_STATUS_OK != lStatus)
            {
                CMDC_LOG_ERROR(("Genre filter parameter not specified for serviceList API"));
                break; /* break out of do{}while */
            }
        }

        /* 2.Filter based on service-type */
        if(0U != (request->serviceFilterParameters.filterType & CMDC_API_SERVICE_FILTER_TYPE_SERVICE_TYPE))
        {
            lStatus = Cmdc_AppendSysStringToUrl(request->serviceFilterParameters.serviceType,
                                                (uint8_t *)"&filter=type~",
                                                 url);

            if(CMDC_API_STATUS_OK != lStatus)
            {
                CMDC_LOG_ERROR(("Service-type filter parameter not specified for serviceList API"));
                break; /* break out of do{}while */
            }
        }

        /* 3.Filter based on region */
        if(0U != (request->serviceFilterParameters.filterType & CMDC_API_SERVICE_FILTER_TYPE_REGION))
        {
            lStatus = Cmdc_AppendSysStringToUrl(request->serviceFilterParameters.region,
                                                (uint8_t *)"&region=",
                                                url);

            if(CMDC_API_STATUS_OK != lStatus)
            {
                CMDC_LOG_ERROR(("Region filter parameter not specified for serviceList API"));
                break; /* break out of do{}while */
            }
        }

        /* Add the locator */
        if(SYSTEMSTRING_NULL_HANDLE != request->resultLocator)
        {
            (void)Cmdc_AppendSysStringToUrl(request->resultLocator,
                                            (uint8_t *)"&locator=",
                                            url);
        }

        /**
         * Add sort-params to URL. As multiple sort options and +/- options
         * are not supported by server,simple switch-case logic is used.
         */
        switch(request->serviceSortParameters.sortType)
        {
            case CMDC_API_SERVICE_SORT_TYPE_UNDEF:
                /* no sort parameters specified. Silently break! */
                break;

            case CMDC_API_SERVICE_SORT_TYPE_SERVICE_NAME:
                CMDC_URL_Strcat((char *)url, "&sort=name");
                break;

            case CMDC_API_SERVICE_SORT_TYPE_SERVICE_TYPE:
                CMDC_URL_Strcat((char *)url, "&sort=type");
                break;

            case CMDC_API_SERVICE_SORT_TYPE_LOGICAL_CHANNEL_NUMBER:
                CMDC_URL_Strcat((char *)url, "&sort=logicalChannelNumber");
                break;

            case CMDC_API_SERVICE_SORT_TYPE_SERVICE_ORDER:
                CMDC_URL_Strcat((char *)url, "&sort=service");
                break;

            case CMDC_API_SERVICE_SORT_TYPE_SERVICE_ALPHA:
                CMDC_URL_Strcat((char *)url, "&sort=alpha");
                break;

            default:
                lStatus = CMDC_API_STATUS_FAILED;
                CMDC_LOG_ERROR(("Invalid sort parameters specified for serviceList API"));
                break;
        }

    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


static SYSTEM_STATUS Cmdc_GetUrlForScheduleInfo(const CMDC_API_Schedule_Request_t *request,
                                                uint8_t *url)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    SYSTEMLANG_ISO639_CODE lSysLangCode;
    uint32_t lIndx = 0U;
    uint8_t lBufSmall[200] = {0U};
    xuint64_t start_time;
    xuint64_t end_time;
    uint8_t *preStr = NULL;

    CMDC_FN_ENTRY("Cmdc_GetUrlForScheduleInfo");

    do
    {

        CMDC_URL_Strcat((char *)url, "/services/schedule");

        /* Add Window duration: window-start~window-end */
        if((0U != request->windowStart) && (0U != request->windowEnd))
        {
            /* Server expects the time in milli-seconds */
            start_time = ((xuint64_t)(request->windowStart) * 1000U);
            end_time = ((xuint64_t)(request->windowEnd) * 1000U);

            sprintf((char *)lBufSmall, "/%llu~%llu?", start_time, end_time);
            CMDC_URL_Strcat((char *)url, (char *)lBufSmall);
        }
        else
        {
            CMDC_LOG_ERROR(("Invalid window duration suppiled for gridList API"));
            lStatus = CMDC_API_STATUS_FAILED;
            break;
        }

        /* Append SI language field */
        if(SYSTEMLANG_NONE != request->lang)
        {
            if(SYSTEMLANG_GetIso639Code(request->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
            {
                lStatus = CMDC_API_STATUS_FAILED;
                CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed in gridList API"));
                break; /* break out-of do{}while */
            }
            else
            {
                sprintf((char *)lBufSmall, "lang=%c%c%c", lSysLangCode.code[0],
                                                  lSysLangCode.code[1],
                                                  lSysLangCode.code[2]);
                CMDC_URL_Strcat((char *)url, (char *)lBufSmall);
            }
        }
        else
        {
            CMDC_LOG_WARN(("Language not specified, default SI language will be returned"));
        }

        /* Append the service-id list */
        if((0U < request->numOfServices) && (NULL != request->serviceIdList))
        {
            for(lIndx = 0U; lIndx < request->numOfServices; lIndx++)
            {
                preStr = (uint8_t *)((lIndx == 0U)?"&serviceList=":",");

                lStatus = Cmdc_AppendSysStringToUrl(request->serviceIdList[lIndx],
                                                    preStr,
                                                    url);

                if(CMDC_API_STATUS_OK != lStatus)
                {
                    CMDC_LOG_ERROR(("NULL service-id handle passed for gridList API"));
                    break; /* break out of for() */
                }
            }

            if(CMDC_API_STATUS_OK != lStatus)
            {
                break; /* break out of do{}while */
            }
        }

        /* Append service count */
        if(0U != request->count)
        {
            sprintf((char *)lBufSmall, "&count=%u", request->count);
            CMDC_URL_Strcat((char *)url, (char *)lBufSmall);
        }

        /* Append event count for each service */
        if(0U != request->eventCount)
        {
            sprintf((char *)lBufSmall, "&eventCount=%u", request->eventCount);
            CMDC_URL_Strcat((char *)url, (char *)lBufSmall);
        }

        /* Append the skipIndex */
        if(0U != request->skipIndex)
        {
            sprintf((char *)lBufSmall, "&skipIndex=%u", request->skipIndex);
            CMDC_URL_Strcat((char *)url, (char *)lBufSmall);
        }

        /* Add the locator */
        if(SYSTEMSTRING_NULL_HANDLE != request->resultLocator)
        {
            (void)Cmdc_AppendSysStringToUrl(request->resultLocator,
                                            (uint8_t *)"&locator=",
                                            url);
        }

        /* Add the direction, default is forward */
        if(request->direction == CMDC_API_SCHEDULE_REQUEST_DIRECTION_BACKWARD)
        {
            CMDC_URL_Strcat((char *)url, "&direction=backward");
        }

        /* Add the Search params to the URL */
        /* 1.Search based on service-name */
        if(0U != (request->scheduleSearchParameters.searchType & CMDC_API_SCHEDULE_SEARCH_TYPE_SERVICE_NAME))
        {
            lStatus = Cmdc_AppendSysStringToUrl(request->scheduleSearchParameters.name,
                                                (uint8_t *)"&search=name~",
                                                url);

            if(CMDC_API_STATUS_OK != lStatus)
            {
                CMDC_LOG_ERROR(("NULL Search string passed for gridList API"));
                break; /* break out of do{}while */
            }
        }

        /* 2.Seach based on service-description */
        if(0U != (request->scheduleSearchParameters.searchType & CMDC_API_SCHEDULE_SEARCH_TYPE_SERVICE_DESCRIPTION))
        {
            lStatus = Cmdc_AppendSysStringToUrl(request->scheduleSearchParameters.description,
                                                (uint8_t *)"&search=description~",
                                                url);

            if(CMDC_API_STATUS_OK != lStatus)
            {
                CMDC_LOG_ERROR(("NULL Search string passed for gridList API"));
                break; /* break out of do{}while */
            }
        }

        /* Add Filter params to the URL */
        /* 1.Filter based on Region */
        if(0U != (request->scheduleFilterParameters.filterType & CMDC_API_SCHEDULE_FILTER_TYPE_REGION))
        {
            lStatus = Cmdc_AppendSysStringToUrl(request->scheduleFilterParameters.region,
                                                (uint8_t *)"&filter=region~",
                                                url);

            if(CMDC_API_STATUS_OK != lStatus)
            {
                CMDC_LOG_ERROR(("Region filter parameter not specified for gridList API"));
                break; /* break out of do{}while */
            }
        }

        /* 2.Filter based on GroupID */
        if(0U != (request->scheduleFilterParameters.filterType & CMDC_API_SCHEDULE_FILTER_TYPE_GROUID))
        {
            lStatus = Cmdc_AppendSysStringToUrl(request->scheduleFilterParameters.groupId,
                                                (uint8_t *)"&filter=groupId~",
                                                url);

            if(CMDC_API_STATUS_OK != lStatus)
            {
                CMDC_LOG_ERROR(("groupID filter parameter not specified for gridList API"));
                break; /* break out of do{}while */
            }
        }

        /**
         * Add sort-params to URL. As multiple sort options and +/- options
         * are not supported by server,simple switch-case logic is used.
         */
        switch(request->scheduleSortParameters.sortType)
        {
            case CMDC_API_SCHEDULE_SORT_TYPE_UNDEF:
                /* no sort parameters specified. Silently break! */
                break;

            case CMDC_API_SCHEDULE_SORT_TYPE_SERVICE_NAME:
                CMDC_URL_Strcat((char *)url, "&sort=name");
                break;

            case CMDC_API_SCHEDULE_SORT_TYPE_SERVICE_TYPE:
                CMDC_URL_Strcat((char *)url, "&sort=type");
                break;

            case CMDC_API_SCHEDULE_SORT_TYPE_LOGICAL_CHANNEL_NUMBER:
                CMDC_URL_Strcat((char *)url, "&sort=logicalChannelNumber");
                break;

            case CMDC_API_SCHEDULE_SORT_TYPE_SERVICE_ORDER:
                CMDC_URL_Strcat((char *)url, "&sort=service");
                break;

            case CMDC_API_SCHEDULE_SORT_TYPE_SERVICE_ALPHA:
                CMDC_URL_Strcat((char *)url, "&sort=alpha");
                break;

            default:
                lStatus = CMDC_API_STATUS_FAILED;
                CMDC_LOG_ERROR(("Invalid sort parameters specified for gridList API"));
                break;
        }

    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


static SYSTEM_STATUS Cmdc_GetUrlForTimeOffsetInfo(const CMDC_API_Time_Request_t *request,
                                                  uint8_t *url)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint8_t lBufSmall[32] = {0U};

    CMDC_FN_ENTRY("Cmdc_GetUrlForTimeOffsetInfo");

    do
    {

        CMDC_URL_Strcat((char *)url, "/utility/timeOffset");

        /* Append ISO3166 3-letter country-code */
        if(0 != strcmp((char *)request->countryCode.country, "\0"))
        {
            sprintf((char *)lBufSmall, "/%c%c%c", request->countryCode.country[0],
                                                  request->countryCode.country[1],
                                                  request->countryCode.country[2]);
            CMDC_URL_Strcat((char *)url, (char *)lBufSmall);
        }
        else
        {
            /* break here as regionCode has no meaning without countryCode */
            CMDC_LOG_WARN(("countryCode not specified, all region timeOffsets will be returned"));
            break; /* break out of do{}while */
        }

        /* Append the region */
        if(CMDC_API_COUNTRY_REGION_CODE_INVALID != request->region)
        {

            if(request->region <= CMDC_API_COUNTRY_REGION_CODE_MAX)
            {
                sprintf((char *)lBufSmall, "/%u", request->region);
                CMDC_URL_Strcat((char *)url, (char *)lBufSmall);
            }
            else
            {
                CMDC_LOG_ERROR(("Invalid regionCode = %u passed for timeOffset API",
                                request->region));
                lStatus = CMDC_API_STATUS_FAILED;
                break; /* break out of do{}while */
            }

        }

    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_GetUrlForReserveProductReq(const CMDC_API_Reserve_Product_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint8_t         lAppendString[CMDC_CONST_256_BYTES] = "";

    CMDC_FN_ENTRY("Cmdc_GetUrlForReserveProductReq");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

    /*set  client ID */
    if(request->profileId == SYSTEMSTRING_NULL_HANDLE)
    {
        CMDC_LOG_ERROR(("Profile id should be present"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
      if(Cmdc_FormClientId(request->profileId, lAppendString, CMDC_CONST_256_BYTES) != CMDC_API_STATUS_OK)
      {
          CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
      }
      else
      {
        CMDC_URL_Strcat((char *)url, "/client/");
        CMDC_URL_Strcat((char *)url, (char *)lAppendString);

            /*set	product Id */
            if(Cmdc_AppendSysLocStringToUrl(request->productProposalId, SYSTEMLOCATOR_PROPID_S_PRODUCT_ID, (uint8_t *)"/product/", url) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
                lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            }
            else
            {
                /*set  price */
                if ((request->price == CMDC_API_PRICE_NOT_SET) || (request->price < 0))
                {
                    CMDC_LOG_ERROR(("Price should be present"));
                    lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
                }
                else
                {
                    sprintf((char *)lAppendString, "/reserved?price=%lld", request->price);
                    CMDC_URL_Strcat((char *)url, (char *)lAppendString);

                    /*set  Proposal Id */
                    if(Cmdc_AppendSysLocStringToUrl(request->productProposalId, SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID,(const uint8_t *)"&proposalId=", url)!= CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
                    }
                    else
                    {
                        lStatus = CMDC_API_STATUS_OK;
                        CMDC_LOG_INFO(("Successfully created the URL = %s", url));
                    }
                }
            }
        }
    }
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_AddClientRequest(CMDC_API_Request_Handle             *handle,
                                    CMDC_ClientRegister_Handle          registeredClientHandle,
                                    CMDC_API_Retrieval_Type_t           requestType,
                                    const Cmdc_Request_Params_t         *requestParams,
                                    const void                          *request,
                                    CMDC_API_RetrievalListenerCb        callback,
                                    CMDC_API_UserTag                    userTag,
                                    bool useRandom,
                                    uint32_t randomPeriod)
{
    SYSTEM_STATUS                   lStatus             = CMDC_API_STATUS_FAILED;
    CMDC_RegisteredClient_t         lRegisteredClient   = {0};
    Cmdc_ClientRequest_t            *lClientRequest     = NULL;
    SYSTEMUTIL_DLIST_ListNode_t     lNode               = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    bool                            lListFull           = false;
    CMDC_API_Request_Handle         lRequestHdl         = 0U;
    HTTP_API_Handle_t               *lHttpSessionHdl    = NULL;
    CMDC_API_AvailabilityStatus_t   lCmdcCurrentState = CMDC_API_UNAVAILABLE;


    CMDC_FN_ENTRY("Cmdc_AddClientRequest");

    CMDC_getCurrentState(&lCmdcCurrentState);
    if(CMDC_API_UNAVAILABLE == lCmdcCurrentState)
    {
        CMDC_LOG_ERROR(("CMDC is UNAVAILABLE"));
    }
    else if (Cmdc_GetClient(registeredClientHandle, &lRegisteredClient) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_GetClient failed"));
    }
    else
    {
        /* Create a node and add it to the list */
        if (SYSTEMUTIL_DLIST_IsFull(lRegisteredClient.requestList, &lListFull) != SYSTEMUTIL_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull failed"));
        }
        else
        {
            if (lListFull == true)
            {
                CMDC_LOG_ERROR(("List is full"));
            }
            else
            {
                if ((lClientRequest = (Cmdc_ClientRequest_t *)CMDC_MALLOC(sizeof(Cmdc_ClientRequest_t))) == NULL)
                {
                    CMDC_LOG_ERROR(("CMDC_MALLOC failed; size = %d", sizeof(Cmdc_ClientRequest_t)));
                }
                else if (Cmdc_ClientRequestHandleCreate(&requestType, &lRequestHdl) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_ClientRequestHandleCreate failed"));
                    CMDC_FREE(lClientRequest);
                }
                else if ((lHttpSessionHdl = HTTP_API_SessionCreate()) == NULL)
                {
                    CMDC_LOG_ERROR(("HTTP_API_SessionCreate failed"));
                    (void)Cmdc_ClientRequestHandleDestroy(lRequestHdl);
                    CMDC_FREE(lClientRequest);
                }
                else
                {
                    lClientRequest->requestType     = requestType;
                    lClientRequest->clientCB        = callback;
                    lClientRequest->requestHandle   = lRequestHdl;
                    lClientRequest->queueHandle     = cmdcHttpQueueHdl;
                    lClientRequest->sessionHandle   = lHttpSessionHdl;
                    lClientRequest->userTag         = userTag;
                    if (requestType == CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY)
                    {
                        CMDC_API_Classification_Hierarchy_Request_t *lRequest = (CMDC_API_Classification_Hierarchy_Request_t*)request;
                        lClientRequest->expanded = lRequest->expanded;
                        lClientRequest->defaultFilter = lRequest->defaultFilter;
                    }
                    else
                    {
                        lClientRequest->expanded = 0;
                    }

                    if (requestParams->lang == SYSTEMLANG_NONE)
                    {
                        CMDC_LOG_INFO(("lang = SYSTEMLANG_NONE"));
                        lClientRequest->requestParams.lang         = SYSTEMLANG_ANY;
                    }
                    else
                    {
                        lClientRequest->requestParams.lang        = requestParams->lang;
                    }
                    lClientRequest->requestParams.locatorType = requestParams->locatorType;
                    lClientRequest->requestParams.productRetrievalType = requestParams->productRetrievalType;
                    lClientRequest->requestParams.contentSize = requestParams->contentSize;
                    lClientRequest->requestParams.recommendRespKeyType = requestParams->recommendRespKeyType;

                    CMDC_LOG_INFO(("lHttpSessionHdl = 0x%x", lHttpSessionHdl));

                    if (SYSTEMUTIL_DLIST_NodeCreate(&lNode, cmdcSysUtilCtx, lClientRequest) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed"));
                        HTTP_API_SessionDestroy(lHttpSessionHdl);
                        (void)Cmdc_ClientRequestHandleDestroy(lRequestHdl);
                        CMDC_FREE(lClientRequest);
                    }
                    else if (SYSTEMUTIL_DLIST_Append(lRegisteredClient.requestList, lNode) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Append failed"));
                        (void)SYSTEMUTIL_DLIST_NodeDestroy(lNode);
                        HTTP_API_SessionDestroy(lHttpSessionHdl);
                        (void)Cmdc_ClientRequestHandleDestroy(lRequestHdl);
                        CMDC_FREE(lClientRequest);
                    }
                    else if (Cmdc_MakeRequestRandomize(registeredClientHandle,
                                                       lClientRequest,
                                                       lHttpSessionHdl,
                                                       requestType,
                                                       request,
                                                       lRequestHdl,
                                                       useRandom,
                                                       randomPeriod) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_MakeRequestRandomize failed"));
                        (void)SYSTEMUTIL_DLIST_Remove(lRegisteredClient.requestList, lNode);
                        (void)SYSTEMUTIL_DLIST_NodeDestroy(lNode);
                        HTTP_API_SessionDestroy(lHttpSessionHdl);
                        (void)Cmdc_ClientRequestHandleDestroy(lRequestHdl);
                        CMDC_FREE(lClientRequest);
                    }
                    else
                    {
                        CMDC_LOG_INFO(("Client request successfully added: handle = 0x%x", lRequestHdl));
                        *handle = lRequestHdl;
                        lStatus = CMDC_API_STATUS_OK;
                    }
                }
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_ClientRequestHandleCreate(CMDC_API_Retrieval_Type_t   *requestType, CMDC_API_Request_Handle *requestHdl)
{
    SYSTEM_STATUS               status = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_HDL_Handle_t     handle = SYSTEMUTIL_INVALID_HANDLE;

    CMDC_FN_ENTRY("Cmdc_ClientRequestHandleCreate");

    if(Cmdc_HandleCreate(requestType, &handle) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_HandleCreate failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Client request handle 0x%x successfully created", handle));
        *requestHdl = handle;
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_ClientRequestHandleDestroy(CMDC_API_Request_Handle requestHdl)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_ClientRequestHandleDestroy");

    if(Cmdc_HandleDestroy(requestHdl) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_HandleCreate failed"));
    }
    else
    {
        CMDC_LOG_INFO(("Client request handle 0x%x successfully destroyed", requestHdl));
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}

#ifdef HEADEND_METADATA_CMDC_LEGACY
static int32_t Cmdc_CompareNodeDelayedRequest (const void *dataLeft,
                                               const void *dataRight)
{
    Cmdc_ClientDelayedRequest_t     *lRequestLeft = (Cmdc_ClientDelayedRequest_t*)dataLeft;
    Cmdc_ClientDelayedRequest_t     *lRequestRight = (Cmdc_ClientDelayedRequest_t*)dataRight;
    int32_t                          result;

    if ((dataLeft==NULL) || (dataRight==NULL))
    {
        return 0;
    }
    if (SYSTEMTIME_Compare(lRequestLeft->executionTime, lRequestRight->executionTime, &result) != SYSTEMTIME_STATUS_OK)
    {
        return 0;
    }
    return result;
}
#endif

void* Cmdc_DelayedRequestThreadLegacy(void* args)
{
    SYSTEM_STATUS                   status                              = SYSTEMITC_OK;
    uint8_t                         buf[SYSTEMITC_API_MAX_PAYLOAD_SIZE] = "";
#ifdef ENABLE_LP64_SUPPORT	
    uintptr_t                        event                               = 0U;
    size_t                            buf_size                            = 0U;
#else
    uint32_t                        event                               = 0U;
    uint32_t                        buf_size                            = 0U;
#endif
    uint32_t                        *user_data_handle;

    CMDC_FN_ENTRY("Cmdc_DelayedRequestThreadLegacy");

    args = args; /* To keep Misra happy */
    thread_delayed_request_shutdown = false;
    while (true != thread_delayed_request_shutdown)
    {
        status = SYSTEMITC_API_PendEvent(&g_Cmdc_DelayedRequestQueue, SYSTEMITC_API_PEND_FOREVER);

        if (SYSTEMITC_OK == status)
        {
            /* read event */
            buf_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
            status = SYSTEMITC_API_ReadEvent(&g_Cmdc_DelayedRequestQueue, &event, buf, &buf_size);

            if (SYSTEMITC_OK == status)
            {
                if (event == CMDC_ITC_EVENT_EXECUTE)
                {
                    user_data_handle = (uint32_t*)buf;
                    Cmdc_ExecuteDelayedRequest(*user_data_handle);
                }
            }
        }
    }
    (void)SYSTEMUTIL_THR_CondSignal(&cmdcConditionDelayedRequest);
    return NULL;
}

static void Cmdc_DelayedRequestTimerCallback(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle)
{
    uint8_t                         buf[sizeof(uint32_t)];
    CMDC_FN_ENTRY("Cmdc_DelayedRequestTimerCallback");

    (void)handle;
    memcpy(buf,&user_data_handle,sizeof(uint32_t));

    if (SYSTEMITC_API_PostEvent(&g_Cmdc_DelayedRequestQueue,
                                CMDC_ITC_EVENT_EXECUTE,
                                (void *)&user_data_handle,
                                sizeof(uint32_t)) != SYSTEMITC_OK)
    {
        CMDC_LOG_ERROR(("Failed to post HTTP_ASYNC_NOTIFICATION_CB event"));
    }
}

static void Cmdc_ExecuteDelayedRequest(uint32_t user_data_handle)
{
    CMDC_ClientRegister_Handle      registeredClientHdl = (CMDC_ClientRegister_Handle)user_data_handle;
    CMDC_RegisteredClient_t         lRegisteredClient   = {0};
    SYSTEMUTIL_DLIST_ListNode_t     lNode               = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    Cmdc_ClientDelayedRequest_t     *lDelaydRequest;
    SYSTEMALARM_ALARM_INFO          alarmInfo;
    bool                            isEmpty;

    CMDC_FN_ENTRY("Cmdc_ExecuteDelayedRequest");

    if (Cmdc_GetClient(registeredClientHdl, &lRegisteredClient) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_GetClient failed"));
    }
    else if (SYSTEMUTIL_DLIST_IsEmpty(lRegisteredClient.delayedRequestList,&isEmpty) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed"));
    }
    else if (isEmpty == true)
    {
        CMDC_LOG_INFO(("List is empty"));
    }
    else if (SYSTEMUTIL_DLIST_RemoveFirst(lRegisteredClient.delayedRequestList,&lNode) != SYSTEMUTIL_STATUS_OK)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_RemoveFirst failed"));
    }
    else if (lNode == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_LOG_ERROR(("No node in list of delayed requests"));
    }
    else
    {
        CMDC_LOG_INFO(("Removed First element. list=0x%x node=0x%x",lRegisteredClient.delayedRequestList,lNode));
        lDelaydRequest = (Cmdc_ClientDelayedRequest_t*)SYSTEMUTIL_DLIST_NodeGet(lNode);
        if (lDelaydRequest == NULL)
        {
            CMDC_LOG_ERROR(("Node data is null"));
        }
        else
        {
            (void)Cmdc_MakeRequestFromURL(lDelaydRequest->registeredClientHdl,
                                 lDelaydRequest->clientRequest,
                                 lDelaydRequest->httpSessionHdl,
                                 lDelaydRequest->requestType,
                                 lDelaydRequest->lRequestURL);
                (void)SYSTEMUTIL_DLIST_NodeDestroy(lNode);
                CMDC_FREE(lDelaydRequest);
        }

        /* Re-arm the timer if there are still elements in the list. Otherwise set its value to invalid */
        if ((lNode=SYSTEMUTIL_DLIST_First(lRegisteredClient.delayedRequestList)) == NULL)
        {
            CMDC_LOG_INFO(("List of delayed request is empty"));
            lRegisteredClient.timerDelayedRequest = SYSTEMALARM_HANDLE_ILLEGAL;
        }
        else if ((lDelaydRequest=(Cmdc_ClientDelayedRequest_t*)SYSTEMUTIL_DLIST_NodeGet(lNode))==NULL)
        {
            CMDC_LOG_ERROR(("First element in list of delayed request has null data"));
            /* We shouldn't be there!!! */
            lRegisteredClient.timerDelayedRequest = SYSTEMALARM_HANDLE_ILLEGAL;
            (void)SYSTEMUTIL_DLIST_Remove(lRegisteredClient.delayedRequestList,lNode);
        }
        else
        {
            alarmInfo.is_absolute = true;
            alarmInfo.alarm_data.abs_info.timeout = lDelaydRequest->executionTime;
            alarmInfo.alarm_data.abs_info.callback = Cmdc_DelayedRequestTimerCallback;
            alarmInfo.alarm_data.abs_info.user_data = (uint32_t)registeredClientHdl;

            if (SYSTEMALARM_Set(&alarmInfo,&lRegisteredClient.timerDelayedRequest) != SYSTEMALARM_STATUS_OK)
            {
                CMDC_LOG_WARN(("SYSTEMALARM_Set Failed"));
            }
        }
    }
}

static SYSTEM_STATUS Cmdc_MakeRequestRandomize(CMDC_ClientRegister_Handle registeredClientHdl,
                               Cmdc_ClientRequest_t *clientRequest,
                               HTTP_API_Handle_t *httpSessionHdl,
                               CMDC_API_Retrieval_Type_t requestType,
                               const void *request,
                               CMDC_API_Request_Handle         lRequestHdl,
                               bool useRandom,
                               uint32_t randomPeriod)
{
#ifdef HEADEND_METADATA_CMDC_LEGACY
    SYSTEM_STATUS                   lStatus = CMDC_API_STATUS_FAILED;
    CMDC_RegisteredClient_t         lRegisteredClient   = {0};
    float                           randNum;
    SYSTEMTIME_TIMEDATE             executionTime;
    bool                            lListFull           = false;
    Cmdc_ClientDelayedRequest_t     *lDelaydRequest = NULL;
    SYSTEMUTIL_DLIST_ListNode_t     lNode               = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMALARM_ALARM_INFO          alarmInfo;
    uint8_t                         *lRequestURL = NULL;
#endif

    CMDC_FN_ENTRY("Cmdc_MakeRequestRandomize");

#ifdef HEADEND_METADATA_CMDC_LEGACY

    if (requestType != CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL)
    {
        lStatus = Cmdc_MakeRequest(registeredClientHdl,
                               clientRequest,
                               httpSessionHdl,
                               requestType,
                               request);
    }
    else /* Content detail request may be executed with random delay */
    {
        if (Cmdc_GetClient(registeredClientHdl, &lRegisteredClient) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_GetClient failed"));
        }
        else
        {
            if (!useRandom)
            {
                CMDC_LOG_INFO(("No random delay for this request"));
                lStatus = Cmdc_MakeRequest(registeredClientHdl,
                               clientRequest,
                               httpSessionHdl,
                               requestType,
                               request);
            }
            else if ((useRandom) && (lRegisteredClient.maxRandomPeriod==0U))
            {
                CMDC_LOG_ERROR(("Invalid random period config parameters"));
            }
            else if ((useRandom) &&
                    ((randomPeriod == SYSTEMTIME_TIMEDATE_INVALID) ||
                     ((randomPeriod <= lRegisteredClient.minRandomPeriod))))
            {
                CMDC_LOG_ERROR(("Invalid random period parameters"));
            }
            else if(NULL == (lRequestURL = CMDC_MALLOC(CMDC_MAX_URL_LEN)))
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed while making CMDC request"));
            }
            else if (Cmdc_FormRequestURL(requestType, request, lRequestURL) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_FormRequestURL failed"));
            }
            else
            {
                /* compute execution time, create node, add in list of delayed request and start timer if list was empty */
                randNum = (float)rand();
                CMDC_LOG_INFO(("randNum=%d maxRandomPeriod=%d RAND_MAX=%d",(int)randNum,(int)lRegisteredClient.maxRandomPeriod,(int)RAND_MAX));
                randNum = randNum/(float)RAND_MAX;
                randNum = randNum*(float)lRegisteredClient.maxRandomPeriod;
                if (randNum > (float)randomPeriod)
                {
                    CMDC_LOG_WARN(("time-out is greater than randomPeriod. Request will not be sent"));
                }
                else if(SYSTEMTIME_GetTime(&executionTime) != SYSTEMTIME_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMTIME_GetTime() Failed"));
                }
                else if (SYSTEMTIME_AddSeconds(&executionTime,(int32_t)randNum) != SYSTEMTIME_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMTIME_AddSeconds() Failed"));
                }
                else if (SYSTEMUTIL_DLIST_IsFull(lRegisteredClient.delayedRequestList, &lListFull) != SYSTEMUTIL_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_IsFull failed"));
                }
                else if (lListFull == true)
                {
                    CMDC_LOG_ERROR(("List is full"));
                }
                else if ((lDelaydRequest = (Cmdc_ClientDelayedRequest_t*)CMDC_MALLOC(sizeof(Cmdc_ClientDelayedRequest_t))) == NULL)
                {
                    CMDC_LOG_ERROR(("Cannot allocate memory for request"));
                }
                else
                {
                    CMDC_LOG_INFO(("The request shall be executed with a random delay. Value=%d",(int)randNum));

                    lDelaydRequest->lRequestHdl = lRequestHdl;
                    lDelaydRequest->registeredClientHdl = registeredClientHdl;
                    lDelaydRequest->clientRequest = clientRequest;
                    lDelaydRequest->httpSessionHdl = httpSessionHdl;
                    lDelaydRequest->requestType = requestType;
                    lDelaydRequest->lRequestURL = lRequestURL;
                    lDelaydRequest->executionTime = executionTime;

                    if (SYSTEMUTIL_DLIST_NodeCreate(&lNode, cmdcSysUtilCtx, lDelaydRequest) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate() Failed"));
                        CMDC_FREE(lDelaydRequest);
                    }
                    else if (SYSTEMUTIL_DLIST_InsertSorted(lRegisteredClient.delayedRequestList,
                                                lNode,
                                                Cmdc_CompareNodeDelayedRequest) != SYSTEMUTIL_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_InsertSorted() Failed"));
                        (void)SYSTEMUTIL_DLIST_NodeDestroy(lNode);
                        CMDC_FREE(lDelaydRequest);
                    }
                    else
                    {
                        CMDC_LOG_INFO(("New node added 0x%x. Req handle=0x%x",lNode,lRequestHdl));
                        /* When inserting the first element in list, timer is not started. Start it now */
                        if (lRegisteredClient.timerDelayedRequest == SYSTEMALARM_HANDLE_ILLEGAL)
                        {
                            alarmInfo.is_absolute = true;
                            alarmInfo.alarm_data.abs_info.timeout = executionTime;
                            alarmInfo.alarm_data.abs_info.callback = Cmdc_DelayedRequestTimerCallback;
                            alarmInfo.alarm_data.abs_info.user_data = (uint32_t)registeredClientHdl;

                            if (SYSTEMALARM_Set(&alarmInfo,&lRegisteredClient.timerDelayedRequest) != SYSTEMALARM_STATUS_OK)
                            {
                                CMDC_LOG_WARN(("SYSTEMALARM_Set Failed"));
                            }
                        }

                        lStatus = CMDC_API_STATUS_OK;
                    }
                }
            }
        }
    }
    if ((lRequestURL != NULL) && (lStatus != CMDC_API_STATUS_OK))
    {
        CMDC_FREE(lRequestURL);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
#else
    (void)lRequestHdl;
    (void)useRandom;
    (void)randomPeriod;
    return Cmdc_MakeRequest(registeredClientHdl,
                               clientRequest,
                               httpSessionHdl,
                               requestType,
                               request);
#endif
}

SYSTEM_STATUS Cmdc_MakeRequest(CMDC_ClientRegister_Handle registeredClientHdl,
                               Cmdc_ClientRequest_t *clientRequest,
                               HTTP_API_Handle_t *httpSessionHdl,
                               CMDC_API_Retrieval_Type_t requestType,
                               const void *request)
{
    SYSTEM_STATUS  lStatus          = CMDC_API_STATUS_FAILED;
    Cmdc_Http_UserData_t userData;
    uint8_t        *lRequestURL = NULL;
    SYSTEM_STATUS httpStatus = HTTP_API_E_OK;

    CMDC_FN_ENTRY("Cmdc_MakeRequest");

    CMDC_LOG_INFO(("registeredClientHdl = %d", registeredClientHdl));

    lRequestURL = CMDC_MALLOC(CMDC_MAX_URL_LEN);
    if(NULL == lRequestURL)
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed while making CMDC request"));
    }
    else
    {

        lStatus = Cmdc_FormRequestURL(requestType, request, lRequestURL);
        if(lStatus != CMDC_API_STATUS_INVALID_PARAMETER)
        {

            Cmdc_GetHttpRequestMethod(requestType, &clientRequest->httpRequestMethod);
            userData.uiUserDataType = CMDC_HTTP_USERDATA_V1;
            userData.tUserData.tClientHdl = registeredClientHdl;
            userData.lRequestURL = lRequestURL;
            userData.remainingAttempts = g_cmdcInternalServerRetries;
            userData.httpRequestMethod = clientRequest->httpRequestMethod;
            userData.postBodyData = NULL;

            lStatus = Cmdc_SendRequestToHttp(userData,
                                             httpSessionHdl,
                                             clientRequest->httpRequestMethod,
                                             lRequestURL,
                                             &httpStatus,
                                             NULL,
                                             CMDC_CLIENT_VERSION_v1);

            if(CMDC_API_STATUS_OK != lStatus)
            {
                CMDC_LOG_ERROR(("Cmdc_SendRequestToHttp failed"));
                CMDC_FREE(lRequestURL);
            }
            else
            {
                CMDC_LOG_INFO(("Request successfully made"));
                lStatus = CMDC_API_STATUS_OK;
            }
        }
        else
        {
            CMDC_FREE(lRequestURL);
        }
    }
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS Cmdc_MakeRequestFromURL(CMDC_ClientRegister_Handle registeredClientHdl,
                               Cmdc_ClientRequest_t *clientRequest,
                               HTTP_API_Handle_t *httpSessionHdl,
                               CMDC_API_Retrieval_Type_t requestType,
                               uint8_t        *lRequestURL)
{
    SYSTEM_STATUS  lStatus          = CMDC_API_STATUS_FAILED;
    Cmdc_Http_UserData_t userData;
    SYSTEM_STATUS httpStatus = HTTP_API_E_OK;

    CMDC_FN_ENTRY("Cmdc_MakeRequestFromURL");

    CMDC_LOG_INFO(("registeredClientHdl = %d", registeredClientHdl));

    if (lRequestURL != NULL)
    {
        Cmdc_GetHttpRequestMethod(requestType, &clientRequest->httpRequestMethod);
        userData.uiUserDataType = CMDC_HTTP_USERDATA_V1;
        userData.tUserData.tClientHdl = registeredClientHdl;
        userData.lRequestURL = lRequestURL;
        userData.remainingAttempts = g_cmdcInternalServerRetries;
        userData.httpRequestMethod = clientRequest->httpRequestMethod;
        userData.postBodyData = NULL;

        lStatus = Cmdc_SendRequestToHttp(userData,
                                         httpSessionHdl,
                                         clientRequest->httpRequestMethod,
                                         lRequestURL,
                                         &httpStatus,
                                         NULL,
                                         CMDC_CLIENT_VERSION_v1);

        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_LOG_ERROR(("Cmdc_SendRequestToHttp failed"));
        }
        else
        {
            CMDC_LOG_INFO(("Request successfully made"));
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_GetClientInDelayedRequestAndRemove(CMDC_RegisteredClient_t         lRegisteredClient,CMDC_API_Request_Handle request_handle)
{
    SYSTEM_STATUS                   status      = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     node        = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_DLIST_ListNode_t     nodeFirst   = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    Cmdc_ClientDelayedRequest_t     *lDelaydRequest;
    Cmdc_ClientDelayedRequest_t     *lDelaydRequestFirst;
    Cmdc_ClientRequest_t            *lRequest   = NULL;
    SYSTEMALARM_ALARM_INFO          alarmInfo;

    CMDC_FN_ENTRY("Cmdc_GetClientInDelayedRequestAndRemove");

    if ((node = SYSTEMUTIL_DLIST_Find(lRegisteredClient.delayedRequestList,&request_handle,Cmdc_CompareDelayedRequestHdl))
            == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_LOG_INFO(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {
        /* if the request is found in the delayed request list, return OK even if the next operations fail
         * otherwise CMDC will attempt to cancel the HTTP request. But this request is not started.
         */
        status = CMDC_API_STATUS_OK;

        if ((lDelaydRequest = (Cmdc_ClientDelayedRequest_t*)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
        {
            CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {

            /* Before removing a node, check if this is the first node in the list.
             * If so, we must cancel the timer and set it to the the time of the next node (or set invalid value if no other node in list)
             */
            if ((nodeFirst = SYSTEMUTIL_DLIST_First(lRegisteredClient.delayedRequestList)) == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_First failed"));
            }
            else if ((lDelaydRequestFirst = (Cmdc_ClientDelayedRequest_t*)SYSTEMUTIL_DLIST_NodeGet(nodeFirst)) == NULL)
            {
                CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeGet failed"));
            }
            else if (lDelaydRequestFirst->lRequestHdl != lDelaydRequest->lRequestHdl)
            {
                CMDC_LOG_INFO(("The node removed is not the first. Timer is not affected. First req handle=0x%x handle to delete=0x%x",
                               lDelaydRequestFirst->lRequestHdl,lDelaydRequest->lRequestHdl));
            }
            else if (SYSTEMALARM_Cancel(lRegisteredClient.timerDelayedRequest) != SYSTEMALARM_STATUS_OK)
            {
                CMDC_LOG_WARN(("SYSTEMALARM_Cancel failed"));
                lRegisteredClient.timerDelayedRequest = SYSTEMALARM_HANDLE_ILLEGAL;
            }
            else if ((nodeFirst = SYSTEMUTIL_DLIST_Next(lRegisteredClient.delayedRequestList,nodeFirst)) == NULL)
            {
                CMDC_LOG_INFO(("There is no more node in the list of delayed requests"));
                lRegisteredClient.timerDelayedRequest = SYSTEMALARM_HANDLE_ILLEGAL;
            }
            else if ((lDelaydRequestFirst = (Cmdc_ClientDelayedRequest_t*)SYSTEMUTIL_DLIST_NodeGet(nodeFirst)) == NULL)
            {
                CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeGet failed"));
                lRegisteredClient.timerDelayedRequest = SYSTEMALARM_HANDLE_ILLEGAL;
            }
            else
            {
                alarmInfo.is_absolute = true;
                alarmInfo.alarm_data.abs_info.timeout = lDelaydRequestFirst->executionTime;
                alarmInfo.alarm_data.abs_info.callback = Cmdc_DelayedRequestTimerCallback;
                alarmInfo.alarm_data.abs_info.user_data = (uint32_t)lDelaydRequestFirst->registeredClientHdl;

                if (SYSTEMALARM_Set(&alarmInfo,&lRegisteredClient.timerDelayedRequest) != SYSTEMALARM_STATUS_OK)
                {
                    CMDC_LOG_WARN(("SYSTEMALARM_Set Failed"));
                    lRegisteredClient.timerDelayedRequest = SYSTEMALARM_HANDLE_ILLEGAL;
                }
            }
            (void)SYSTEMUTIL_DLIST_Remove(lRegisteredClient.delayedRequestList,node);
            CMDC_LOG_INFO(("node 0x%x removed",node));
            (void)SYSTEMUTIL_DLIST_NodeDestroy(node);
            CMDC_FREE(lDelaydRequest->lRequestURL);
            CMDC_FREE(lDelaydRequest);
        }

        /* The request is also in the request list. Remove it from this list */
        if ((node = SYSTEMUTIL_DLIST_Find(lRegisteredClient.requestList, &request_handle, Cmdc_CompareRequestHdl))
                == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_Find failed"));
        }
        else
        {
            if ((lRequest = (Cmdc_ClientRequest_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
            {
                CMDC_LOG_WARN(("SYSTEMUTIL_DLIST_NodeGet failed"));
            }
            else
            {
                (void)SYSTEMUTIL_DLIST_Remove(lRegisteredClient.requestList,node);
                (void)SYSTEMUTIL_DLIST_NodeDestroy(node);
                CMDC_FREE(lRequest);
            }
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS Cmdc_GetClientRequest(SYSTEMUTIL_DLIST_List_t requestList,
                                    CMDC_API_Request_Handle request_handle,
                                    Cmdc_ClientRequest_t *request)
{
    SYSTEM_STATUS                   status      = CMDC_API_STATUS_FAILED;
    SYSTEMUTIL_DLIST_ListNode_t     node        = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    Cmdc_ClientRequest_t            *lRequest   = NULL;

    CMDC_FN_ENTRY("Cmdc_GetClientRequest");

    if ((node = SYSTEMUTIL_DLIST_Find(requestList, &request_handle, Cmdc_CompareRequestHdl))
            == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_Find failed"));
    }
    else
    {
        if ((lRequest = (Cmdc_ClientRequest_t *)SYSTEMUTIL_DLIST_NodeGet(node)) == NULL)
        {
            CMDC_LOG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
        }
        else
        {
            CMDC_LOG_INFO(("Request 0x%x successfully retrieved", request_handle));
            (void)memcpy(request, lRequest, sizeof(Cmdc_ClientRequest_t));
            status = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(status);
    return status;
}

static int32_t Cmdc_CompareDelayedRequestHdl(const void *node, const void * value)
{
    int32_t                     returnVal       = 1;
    Cmdc_ClientDelayedRequest_t *lDelaydRequest;
    CMDC_API_Request_Handle     *lRequestHdl    = NULL;

    CMDC_FN_ENTRY("Cmdc_CompareRequestHdl");

    lDelaydRequest = (Cmdc_ClientDelayedRequest_t*)node;
    lRequestHdl    = (CMDC_API_Request_Handle *)value;

    if (lDelaydRequest->lRequestHdl == *lRequestHdl)
    {
        CMDC_LOG_INFO(("Matching request hdls: lClientRequest = 0x%x, lRequestHdl = 0x%x", lDelaydRequest->lRequestHdl, *lRequestHdl));
        returnVal = 0;
    }
    else
    {
        CMDC_LOG_INFO(("Request hdls not matching: lClientRequest = 0x%x, lRequestHdl = 0x%x", lDelaydRequest->lRequestHdl, *lRequestHdl));
    }

    CMDC_FN_EXIT(returnVal);
    return returnVal;
}
static int32_t Cmdc_CompareRequestHdl(const void *node, const void * value)
{
    int32_t                     returnVal       = 1;
    CMDC_API_Request_Handle     *lRequestHdl    = NULL;
    Cmdc_ClientRequest_t        *lClientRequest = NULL;

    CMDC_FN_ENTRY("Cmdc_CompareRequestHdl");

    lClientRequest  = (Cmdc_ClientRequest_t *)node;
    lRequestHdl     = (CMDC_API_Request_Handle *)value;
    if (lClientRequest->requestHandle == *lRequestHdl)
    {
        CMDC_LOG_INFO(("Matching request hdls: lClientRequest = 0x%x, lRequestHdl = 0x%x", lClientRequest->requestHandle, lRequestHdl));
        returnVal = 0;
    }
    else
    {
        CMDC_LOG_INFO(("Request hdls not matching: lClientRequest = 0x%x, lRequestHdl = 0x%x", lClientRequest->requestHandle, lRequestHdl));
    }

    CMDC_FN_EXIT(returnVal);
    return returnVal;
}

int32_t Cmdc_RequestListCompareHttpSessionHdl(const void *node, const void * value)
{
    int32_t                 returnVal           = 1;
    HTTP_API_Handle_t       *lHttpSessionHdl    = NULL;
    Cmdc_ClientRequest_t    *lClientReq         = NULL;

    CMDC_FN_ENTRY("Cmdc_RequestListCompareHttpSessionHdl");

    lClientReq      = (Cmdc_ClientRequest_t *)   node;
    lHttpSessionHdl = (HTTP_API_Handle_t *)     value;
    if (lClientReq->sessionHandle == lHttpSessionHdl)
    {
        CMDC_LOG_INFO(("Matching http session: nodeHttpHdl = 0x%x, lHttpSessionHdl = 0x%x", lClientReq->sessionHandle, lHttpSessionHdl));
        returnVal = 0;
    }
    else
    {
        CMDC_LOG_INFO(("HttpSessionHdls not matching: nodeHttpHdl = 0x%x, lHttpSessionHdl = 0x%x", lClientReq->sessionHandle, lHttpSessionHdl));
    }

    CMDC_FN_EXIT(returnVal);
    return returnVal;
}

SYSTEM_STATUS Cmdc_CancelClientRequest(CMDC_API_Request_Handle request_handle,
                                       CMDC_ClientRegister_Handle client_registered_handle)
{
    SYSTEM_STATUS                   lStatus             = CMDC_API_STATUS_FAILED;
    CMDC_RegisteredClient_t         lRegisteredClient   = {0};
    Cmdc_ClientRequest_t            lClientRequest;

    CMDC_FN_ENTRY("Cmdc_CancelClientRequest");

    if(Cmdc_GetClient(client_registered_handle, &lRegisteredClient) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_GetClient failed"));
    }
    /* If request is not yet executed (still in list of delayed request), just remove it from the lists.
     * Don't call Cmdc_CancelDownload
     */
    else if(Cmdc_GetClientInDelayedRequestAndRemove(lRegisteredClient,request_handle) == CMDC_API_STATUS_OK)
    {
        CMDC_LOG_INFO(("Request removed from delayed request list"));
        lStatus = CMDC_API_STATUS_OK;
    }
    else if(Cmdc_GetClientRequest(lRegisteredClient.requestList, request_handle, &lClientRequest) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_GetClientRequest failed"));
    }
    else
    {
        lStatus = Cmdc_CancelDownload(lClientRequest.sessionHandle);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS Cmdc_AppendSysLocStringToUrl(SYSTEMLOCATOR_Handle sysLocHandle,
                                           SYSTEMLOCATOR_Propid property_id,
                                           const uint8_t *preStr,
                                           uint8_t *url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;
    uint8_t         lTempLocStr[CMDC_MAX_SYSLOC_STRING_SIZE];
    uint8_t         *lUrlEncodedStr = NULL;

    CMDC_FN_ENTRY("Cmdc_AppendSysLocStringToUrl");

    if(sysLocHandle != SYSTEMLOCATOR_NULL_HANDLE)
    {
        if(SYSTEMLOCATOR_GetStringProperty(sysLocHandle,
                                           property_id,
                                           CMDC_MAX_SYSLOC_STRING_SIZE,
                                           lTempLocStr) == SYSTEMLOCATOR_STATUS_OK)
        {
            if(strcmp((char *)lTempLocStr, ""))
            {
                CMDC_URL_Strcat((char *)url, (const char*)preStr);
                if ((lUrlEncodedStr = (uint8_t *)HTTP_API_Escape((const char *)lTempLocStr, (int)strlen((char *)lTempLocStr))) == NULL)
                {
                    CMDC_LOG_ERROR(("HTTP_API_Escape failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
                else
                {
                    CMDC_URL_Strcat((char *)url, (char *)lUrlEncodedStr);
                    HTTP_API_Free((char *)lUrlEncodedStr);
                }
            }
            else
            {
                CMDC_LOG_ERROR(("Property string is empty"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetStringProperty failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        lStatus = CMDC_API_STATUS_FAILED;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

void CMDC_URL_Strcat(char *requestURL, const char *appendString)
{
    CMDC_FN_ENTRY("CMDC_URL_Strcat");

    if (strlen(requestURL) + strlen(appendString) >= CMDC_MAX_URL_LEN)
    {
        CMDC_LOG_WARN(("Too long URL %d instead of %d",strlen(requestURL) + strlen(appendString),CMDC_MAX_URL_LEN));
    }
    else
    {
        strcat(requestURL, appendString);
    }

    CMDC_FN_EXIT(0);
}
