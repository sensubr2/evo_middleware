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

#include <memman_api.h>

#include "parser_api.h"
#include "cmdc_internal.h"
#include "cmdc_resources.h"
#include "cmdc_struct_pb_common_response.h"
#include "cmdc_response.h"


extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;
extern MEMMAN_API_MemoryPoolHandle  *cmdcMemPoolHandle;

/*static void Free_Error_Response(const CMDC_API_Error_Response_t *error_response);*/
static void FreeClassification(const CMDC_API_Classification_t *classification);
static void FreeExpandedClassification(const CMDC_API_Expanded_Classification_t *expandedClassification);
static void FreeTrigger(const CMDC_API_Trigger_t *trigger);
static void FreeProposalCondition(const CMDC_API_Proposal_Condition_t *proposalCond);
static void FreeProposal(const CMDC_API_Proposal_t *proposal);
static void Free_Classification_Response(const CMDC_API_Classification_Response_t  *classification_response);
static void Free_Classification_Hierarchy_Response(const CMDC_API_Classification_Hierarchy_Response_t *classification_hierarchy_response);
static void Free_Content_Delivery_Response(const CMDC_API_Content_Delivery_URL_Response_t *content_delivery_response);
static void Free_Bundle_Response(const CMDC_API_Bundle_Response_t *bundle_promotion_response);
static void Free_Message(const CMDC_API_Message_t *message);
static void FreeBundleProposalCondition(const CMDC_API_Bundle_Proposal_Condition_t *bundleProposalCond);

static void Free_Get_Message_Response(const CMDC_API_Get_Message_Response_t *get_message_response);
static void Free_Promotion_Message_Response(const CMDC_API_Promotion_Message_Response_t *promotion_message_response);
static void Free_Product_Detail_Response(const CMDC_API_Product_Detail_Response_t *product_detail_response);
static void FreeBundleProposalCondition(const CMDC_API_Bundle_Proposal_Condition_t *bundleProposalCond);
static void Free_Product_List_Response(const CMDC_API_Product_List_Response_t *product_list_response);

static void FreeMedia(const CMDC_API_Media_t *media);
static void FreeBasicContent(const CMDC_API_Basic_Content_t *basicContent);
static void FreeContent(const CMDC_API_Content_t *content);
static void FreeCredit(const CMDC_API_Credit_t *credit);
static void FreeWebkeyList(CMDC_API_WebKey_t *webkey);
static void FreeDetailedContent(const CMDC_API_Detailed_Content_t *detailedContent);
static void FreeProduct(const CMDC_API_Product_t *product);
static void FreeDefaultProduct(const CMDC_API_Default_Product_t *defaultProduct);
static void FreeDetailedProduct(const CMDC_API_Detailed_Product_t *detailedProduct);
static void Free_Content_Response(const CMDC_API_Content_Response_t *content_response);
static void Free_Content_List_Response(const CMDC_API_Content_List_Response_t *content_list_response);
static void Free_Content_Suggestion_Response(const CMDC_API_Content_Suggestion_Response_t *content_suggestion_response);
static void Free_Popular_Search_Respnse(const CMDC_API_Popular_Searches_Response_t *popular_searches_response);
static void Free_Keyed_Recommended_Content_Response(const CMDC_API_Keyed_Recommend_Content_Response_t *keyed_recommend_content_response);
static void Free_Reserve_Product_Response(uint8_t *reserve_product_response);
static void Free_Product_List_Response(const CMDC_API_Product_List_Response_t *product_list_response);

static void Free_ServiceListResponse(const CMDC_API_Service_List_Response_t *service_list_response);
static void Free_ScheduleResponse(const CMDC_API_Schedule_Response_t *schedule_response);
static void Free_TimeDetailResponse(CMDC_API_Time_Detail_Response_t *timeResponse);


void CMDC_FreeResponse(CMDC_API_Response_t *cmdcResponse)
{
    CMDC_FN_ENTRY(("CMDC_FreeResponse"));

    cmdcResponse = cmdcResponse; /* To keep Misra happy */

    Free_Error_Response(&cmdcResponse->error_response);
    switch(cmdcResponse->responseType)
    {
        case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL:
        case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH:
            Free_Classification_Response(&(cmdcResponse->response_tag.classification_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY:
            Free_Classification_Hierarchy_Response(&(cmdcResponse->response_tag.classification_hierarchy_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY:
            Free_Content_Delivery_Response(&(cmdcResponse->response_tag.content_delivery_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL:
        case CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER:
        case CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER:
        case CMDC_API_RETRIEVAL_TYPE_PRODUCT_CONTENT_LIST:
            Free_Content_Response(&(cmdcResponse->response_tag.content_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST:
        case CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH:
            Free_Content_List_Response(&(cmdcResponse->response_tag.content_list_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION:
            Free_Content_Suggestion_Response(&(cmdcResponse->response_tag.content_suggestion_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_POPULAR_SEARCHES:
            Free_Popular_Search_Respnse(&(cmdcResponse->response_tag.popular_searches_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE:
        case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT:
            Free_Recommended_Content_Response(&(cmdcResponse->response_tag.recommend_content_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_BUNDLE_PROPOSAL:
            Free_Bundle_Response(&(cmdcResponse->response_tag.bundle_promotion_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE:
            Free_Get_Message_Response(&(cmdcResponse->response_tag.get_message_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_PROMOTION_MESSAGE:
            Free_Promotion_Message_Response(&(cmdcResponse->response_tag.promotion_message_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_PRODUCT_DETAIL:
        case CMDC_API_RETRIEVAL_TYPE_PURCHASED_PRODUCT_LIST:
            Free_Product_Detail_Response(&(cmdcResponse->response_tag.product_detail_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_CHANNEL_PRODUCT_LIST:
        case CMDC_API_RETRIEVAL_TYPE_CONTENT_PRODUCT_LIST:
            Free_Product_List_Response(&(cmdcResponse->response_tag.product_list_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT:
            Free_Reserve_Product_Response(cmdcResponse->response_tag.reserve_product_response);
            break;

        case CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST:
            Free_ServiceListResponse(&(cmdcResponse->response_tag.service_list_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_SCHEDULE_INFO:
            Free_ScheduleResponse(&(cmdcResponse->response_tag.schedule_response));
            break;

        case CMDC_API_RETRIEVAL_TYPE_TIME_DETAIL_INFO:
            Free_TimeDetailResponse(&(cmdcResponse->response_tag.time_detail_response));
            break;

        default:
            break;
    }

    CMDC_FN_EXIT (0);
}


static void Free_Classification_Response(const CMDC_API_Classification_Response_t  *classification_response)
{
    uint16_t lCount;
    CMDC_FN_ENTRY(("Free_Classification_Response"));
    for(lCount = 0U; lCount < classification_response->num_of_classifications; lCount++)
    {
        FreeClassification(&(classification_response->classifications[lCount]));
    }
    CMDC_FREE(classification_response->classifications);
    CMDC_FN_EXIT (0);
}

static void Free_Classification_Hierarchy_Response(const CMDC_API_Classification_Hierarchy_Response_t *classification_hierarchy_response)
{
    uint16_t lCount;

    CMDC_FN_ENTRY(("Free_Classification_Hierarchy_Response"));

    for(lCount = 0U; lCount < classification_hierarchy_response->number_of_hierarchy_classification; lCount++)
    {
        FreeExpandedClassification(&(classification_hierarchy_response->hierarchy_classification[lCount]));
    }

    if(classification_hierarchy_response->hierarchy_classification)
    {
        CMDC_FREE(classification_hierarchy_response->hierarchy_classification);
    }

    CMDC_FN_EXIT (0);
}

static void Free_Content_Delivery_Response(const CMDC_API_Content_Delivery_URL_Response_t *content_delivery_response)
{
    uint16_t lXcount;
    uint16_t lYcount;

    CMDC_FN_ENTRY(("Free_Content_Delivery_Response"));

    for(lXcount = 0U; lXcount < content_delivery_response->num_of_pairs; lXcount++)
    {
        if(content_delivery_response->contentInstanceIdDeliveryURLList[lXcount].contentInstanceId != SYSTEMLOCATOR_NULL_HANDLE)
        {
            (void)SYSTEMLOCATOR_Delete(content_delivery_response->contentInstanceIdDeliveryURLList[lXcount].contentInstanceId);
        }

        if(content_delivery_response->contentInstanceIdDeliveryURLList[lXcount].deliveryURLList != NULL)
        {
            for(lYcount = 0U; lYcount < content_delivery_response->contentInstanceIdDeliveryURLList[lXcount].num_of_urls; lYcount++)
            {
                if(content_delivery_response->contentInstanceIdDeliveryURLList[lXcount].deliveryURLList[lYcount] != SYSTEMSTRING_NULL_HANDLE)
                {
                    (void)SYSTEMSTRING_Destroy(content_delivery_response->contentInstanceIdDeliveryURLList[lXcount].deliveryURLList[lYcount]);
                }
            }
            CMDC_FREE(content_delivery_response->contentInstanceIdDeliveryURLList[lXcount].deliveryURLList);
        }
    }

    CMDC_FREE(content_delivery_response->contentInstanceIdDeliveryURLList);

    CMDC_FN_EXIT (0);
}

static void FreeClassification(const CMDC_API_Classification_t *classification)
{
    uint16_t lCount = 0U;

    CMDC_FN_ENTRY(("FreeClassification"));

    if(classification->id != SYSTEMLOCATOR_NULL_HANDLE)
    {
       (void)SYSTEMLOCATOR_Delete(classification->id);
    }

    if((classification->num_of_filters > 0U) && (classification->filters != NULL))
    {
        for(lCount = 0U; lCount < classification->num_of_filters; lCount++)
        {
            (void)SYSTEMSTRING_Destroy(classification->filters[lCount].displayName);
        }

        CMDC_FREE(classification->filters);
    }

    if(classification->name != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(classification->name);
    }

    if((classification->num_of_barker_channels > 0U) && (classification->barkerChannelList != NULL))
    {
        for(lCount = 0U; lCount < classification->num_of_barker_channels; lCount++)
        {
            (void)SYSTEMLOCATOR_Delete(classification->barkerChannelList[lCount]);
        }

        CMDC_FREE(classification->barkerChannelList);
    }

    if(classification->description != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(classification->description);
    }

    if(classification->parentClassificationId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        (void)SYSTEMLOCATOR_Delete(classification->parentClassificationId);
    }

    if((classification->num_of_media > 0U) && (classification->media != NULL))
    {
        for(lCount = 0U; lCount < classification->num_of_media; lCount++)
        {
            FreeMedia(&classification->media[lCount]);
        }

        CMDC_FREE(classification->media);
    }

    CMDC_FN_EXIT(0);
}

static void FreeExpandedClassification(const CMDC_API_Expanded_Classification_t *expandedClassification)
{
    uint16_t lCount = 0U;

    CMDC_FN_ENTRY(("FreeExpandedClassification"));

    if(expandedClassification != NULL)
    {
        FreeClassification(&expandedClassification->classification);

        if(expandedClassification->num_of_expanded_classifications != 0U)
        {
            for(lCount = 0U; lCount < expandedClassification->num_of_expanded_classifications; lCount++)
            {
                FreeExpandedClassification(&expandedClassification->expanded_classifications[lCount]);
            }

            CMDC_FREE(expandedClassification->expanded_classifications);
        }
    }

    CMDC_FN_EXIT (0);
}

static void Free_Message(const CMDC_API_Message_t *message)
{
    CMDC_FN_ENTRY(("Free_Message"));

    if(message->messageType == CMDC_API_MESSAGE_TYPE_BANNER)
    {
        if(message->message_tag.bannerMessage.bannerUri != SYSTEMSTRING_NULL_HANDLE)
        {
            (void)SYSTEMSTRING_Destroy(message->message_tag.bannerMessage.bannerUri);
        }

        if(message->message_tag.bannerMessage.bannerLink != SYSTEMSTRING_NULL_HANDLE)
        {
            (void)SYSTEMSTRING_Destroy(message->message_tag.bannerMessage.bannerLink);
        }

        if(message->message_tag.bannerMessage.bannerLinkType != SYSTEMSTRING_NULL_HANDLE)
        {
            (void)SYSTEMSTRING_Destroy(message->message_tag.bannerMessage.bannerLinkType);
        }

        if(message->message_tag.bannerMessage.offer != SYSTEMSTRING_NULL_HANDLE)
        {
            (void)SYSTEMSTRING_Destroy(message->message_tag.bannerMessage.offer);
        }
    }
    else if(message->messageType == CMDC_API_MESSAGE_TYPE_TEXT)
    {
        if(message->message_tag.textMessage.promoText != SYSTEMSTRING_NULL_HANDLE)
        {
            (void)SYSTEMSTRING_Destroy(message->message_tag.textMessage.promoText);
        }

        if(message->message_tag.textMessage.offer != SYSTEMSTRING_NULL_HANDLE)
        {
            (void)SYSTEMSTRING_Destroy(message->message_tag.textMessage.offer);
        }
    }
    else
    {
        /* To keep misra happy*/
    }

    CMDC_FN_EXIT (0);
}

static void Free_Get_Message_Response(const CMDC_API_Get_Message_Response_t *get_messages_response)
{
    uint16_t lXcount;
    uint16_t lYcount;

    CMDC_FN_ENTRY(("Free_Get_Message_Response"));

    if(get_messages_response->keyedMessages != NULL)
    {
        for(lXcount = 0U; lXcount < get_messages_response->num_of_keyed_messages; lXcount++)
        {
            (void)SYSTEMLOCATOR_Delete(get_messages_response->keyedMessages[lXcount].classificationId);

            for(lYcount = 0U; lYcount < get_messages_response->keyedMessages[lXcount].num_of_messages; lYcount++)
            {
                Free_Message(&(get_messages_response->keyedMessages[lXcount].messages[lYcount]));
            }

            CMDC_FREE(get_messages_response->keyedMessages[lXcount].messages);
        }

        CMDC_FREE(get_messages_response->keyedMessages);
    }

    CMDC_FN_EXIT (0);
}

static void Free_Promotion_Message_Response(const CMDC_API_Promotion_Message_Response_t *promotion_message_response)
{
    uint16_t lCount;

    CMDC_FN_ENTRY(("Free_Promotion_Message_Response"));

    if(promotion_message_response->messages != NULL)
    {
        for(lCount = 0U; lCount < promotion_message_response->num_of_messages; lCount++)
        {
            Free_Message(&(promotion_message_response->messages[lCount]));
        }

        CMDC_FREE(promotion_message_response->messages);
    }

    CMDC_FN_EXIT (0);
}

static void Free_Bundle_Response(const CMDC_API_Bundle_Response_t *bundle_promotion_response)
{
    uint16_t lCount;

    CMDC_FN_ENTRY(("Free_Bundle_Response"));

    if(bundle_promotion_response->bundleProposals)
    {
        for(lCount = 0U; lCount < bundle_promotion_response->num_of_bundles; lCount++)
        {
            if(bundle_promotion_response->bundleProposals[lCount].bundleId != SYSTEMLOCATOR_NULL_HANDLE)
            {
                (void)SYSTEMLOCATOR_Delete(bundle_promotion_response->bundleProposals[lCount].bundleId);
            }

            if(bundle_promotion_response->bundleProposals[lCount].description!= SYSTEMSTRING_NULL_HANDLE)
            {
                (void)SYSTEMSTRING_Destroy(bundle_promotion_response->bundleProposals[lCount].description);
            }

            if(bundle_promotion_response->bundleProposals[lCount].proposalName != SYSTEMSTRING_NULL_HANDLE)
            {
                (void)SYSTEMSTRING_Destroy(bundle_promotion_response->bundleProposals[lCount].proposalName);
            }

            if(bundle_promotion_response->bundleProposals[lCount].currencySymbol != SYSTEMSTRING_NULL_HANDLE)
            {
                (void)SYSTEMSTRING_Destroy(bundle_promotion_response->bundleProposals[lCount].currencySymbol);
            }

        }

        CMDC_FREE(bundle_promotion_response->bundleProposals);
    }

    CMDC_FN_EXIT (0);
}

static void Free_Product_Detail_Response(const CMDC_API_Product_Detail_Response_t *product_detail_response)
{
    uint16_t lCount;

    CMDC_FN_ENTRY(("Free_Product_Detail_Response"));

    if(product_detail_response->products != NULL)
    {
        for(lCount = 0U; lCount < product_detail_response->num_of_products; lCount++)
        {
            FreeDetailedProduct(&(product_detail_response->products[lCount]));
        }

        CMDC_FREE(product_detail_response->products);
    }

    CMDC_FN_EXIT (0);
}

static void FreeBundleProposalCondition(const CMDC_API_Bundle_Proposal_Condition_t *bundleProposalCond)
{
    CMDC_FN_ENTRY(("FreeBundleProposalCondition"));

    if(bundleProposalCond->bundleProductId != SYSTEMLOCATOR_NULL_HANDLE)
    {
       (void)SYSTEMLOCATOR_Delete(bundleProposalCond->bundleProductId);
    }

    if(bundleProposalCond->bundleDescription != SYSTEMSTRING_NULL_HANDLE)
    {
       (void)SYSTEMSTRING_Destroy(bundleProposalCond->bundleDescription);
    }

    if(bundleProposalCond->currencySymbol != SYSTEMSTRING_NULL_HANDLE)
    {
       (void)SYSTEMSTRING_Destroy(bundleProposalCond->currencySymbol);
    }

    CMDC_FN_EXIT (0);
}
static void FreeProposalCondition(const CMDC_API_Proposal_Condition_t *proposalCondition)
{
    CMDC_FN_ENTRY(("FreeProposalCondition"));

    if((proposalCondition->propConditionType == CMDC_API_PROPOSAL_CONDITION_TYPE_BUNDLE)
        && (proposalCondition->propConditionInstance.bundlePropCondition != NULL))
    {
        FreeBundleProposalCondition(proposalCondition->propConditionInstance.bundlePropCondition);
        CMDC_FREE(proposalCondition->propConditionInstance.bundlePropCondition);
    }

    CMDC_FN_EXIT (0);
}

void FreeTrigger(const CMDC_API_Trigger_t *trigger)
{
    CMDC_FN_ENTRY(("FreeTrigger"));

    if(trigger->name != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(trigger->name);
    }

    CMDC_FN_EXIT (0);
}

static void FreeProposal(const CMDC_API_Proposal_t *proposal)
{
    uint16_t lCount = 0U;

    CMDC_FN_ENTRY(("FreeProposal"));

    if (proposal != NULL)
    {
        if(proposal->id != SYSTEMLOCATOR_NULL_HANDLE)
        {
           (void)SYSTEMLOCATOR_Delete(proposal->id);
        }

        if(proposal->name != SYSTEMSTRING_NULL_HANDLE)
        {
           (void)SYSTEMSTRING_Destroy(proposal->name);
        }

        if(proposal->currencySymbol != SYSTEMSTRING_NULL_HANDLE)
        {
           (void)SYSTEMSTRING_Destroy(proposal->currencySymbol);
        }

        if(proposal->graphicUrl != SYSTEMSTRING_NULL_HANDLE)
        {
           (void)SYSTEMSTRING_Destroy(proposal->graphicUrl);
        }

        if(proposal->priceDescription != SYSTEMSTRING_NULL_HANDLE)
        {
           (void)SYSTEMSTRING_Destroy(proposal->priceDescription);
        }

        FreeProposalCondition(&(proposal->proposalCondition));

        if(proposal->triggers != NULL)
        {
            for(lCount = 0U; lCount < proposal->numOfTriggerElements; lCount++)
            {
                FreeTrigger(&(proposal->triggers[lCount]));
            }

            CMDC_FREE(proposal->triggers);
        }
    }

    CMDC_FN_EXIT (0);
}


static void Free_Product_List_Response(const CMDC_API_Product_List_Response_t *product_list_response)
{
    uint16_t lXcount;
    uint16_t lYcount;

    CMDC_FN_ENTRY(("Free_Product_List_Response"));

    if(product_list_response->productResponses)
    {
        for(lXcount = 0U; lXcount < product_list_response->num_of_product_respones; lXcount++)
        {
            if((product_list_response->productResponses[lXcount].productListKeyType == CMDC_API_PRODUCT_LIST_KEY_TYPE_CONTENT_ID)
                || (product_list_response->productResponses[lXcount].productListKeyType == CMDC_API_PRODUCT_LIST_KEY_TYPE_CONTENT_ID_AND_INSTANCE_ID))
            {
                (void)SYSTEMLOCATOR_Delete(product_list_response->productResponses[lXcount].productListKey.contentIdAndInstanceId);
            }
            else if(product_list_response->productResponses[lXcount].productListKeyType == CMDC_API_PRODUCT_LIST_KEY_TYPE_CHANNEL)
            {
                (void)SYSTEMLOCATOR_Delete(product_list_response->productResponses[lXcount].productListKey.channel);
            }
            else
            {
                /* To keep misra happy*/
            }

            for(lYcount = 0U; lYcount < product_list_response->productResponses[lXcount].num_of_products; lYcount++)
            {
                FreeDetailedProduct(&(product_list_response->productResponses[lXcount].products[lYcount]));
            }

            CMDC_FREE(product_list_response->productResponses[lXcount].products);
        }

        CMDC_FREE(product_list_response->productResponses);
    }

    CMDC_FN_EXIT (0);
}


static void Free_Content_Response(const CMDC_API_Content_Response_t *content_response)
{
    uint16_t lCount;

    CMDC_FN_ENTRY(("Free_Content_Response"));

    if(content_response->contents != NULL)
    {
        for(lCount = 0U; lCount < content_response->num_of_contents; lCount++)
        {
            switch(content_response->contentSize)
            {
                case CMDC_API_CONTENT_SIZE_BASIC:
                    FreeBasicContent(&(content_response->contents[lCount].basicContent));
                    break;

                case CMDC_API_CONTENT_SIZE_STANDARD:
                    FreeContent(&(content_response->contents[lCount].content));
                    break;

                case CMDC_API_CONTENT_SIZE_DETAILED:
                    FreeDetailedContent(&(content_response->contents[lCount].detailedContent));
                    break;

                default:
                    break;
            }
        }

        CMDC_FREE(content_response->contents);
    }

    CMDC_FN_EXIT (0);
}

static void Free_Content_List_Response(const CMDC_API_Content_List_Response_t *content_list_response)
{
    uint16_t lXCount;
    uint16_t lYCount;

    CMDC_FN_ENTRY(("Free_Content_List_Response"));

    Free_Content_Response(&(content_list_response->contentResponse));

    if(content_list_response->facetsArray != NULL)
    {
        for(lXCount = 0U; lXCount < content_list_response->number_of_facet_types; lXCount++)
        {
            if(content_list_response->facetsArray[lXCount].facetValueAndContentCountArray != NULL)
            {
                for(lYCount = 0U; lYCount < content_list_response->facetsArray[lXCount].number_of_facet_values; lYCount++)
                {
                    switch(content_list_response->facetsArray[lXCount].facetType)
                    {
                        case CMDC_API_CONTENT_FACET_CHANNEL:
                            (void)SYSTEMLOCATOR_Delete(content_list_response->facetsArray[lXCount].facetValueAndContentCountArray[lYCount].facetKey.channel);
                            break;

                        case CMDC_API_CONTENT_FACET_BROADCASTER:
                            (void)SYSTEMSTRING_Destroy(content_list_response->facetsArray[lXCount].facetValueAndContentCountArray[lYCount].facetKey.broadcaster);
                            break;

                        case CMDC_API_CONTENT_FACET_GENRE:
                            (void)SYSTEMSTRING_Destroy(content_list_response->facetsArray[lXCount].facetValueAndContentCountArray[lYCount].facetKey.genre);
                            break;

                        default:
                            break;
                    }
                }
                CMDC_FREE(content_list_response->facetsArray[lXCount].facetValueAndContentCountArray);
            }
        }
        CMDC_FREE(content_list_response->facetsArray);
    }

    CMDC_FN_EXIT (0);
}

static void Free_Content_Suggestion_Response(const CMDC_API_Content_Suggestion_Response_t *content_suggestion_response)
{
    uint16_t lCount;

    CMDC_FN_ENTRY(("Free_Content_Suggestion_Response"));

    if(content_suggestion_response->keywords)
    {
        for(lCount = 0U; lCount < content_suggestion_response->num_of_keywords; lCount++)
        {
            (void)SYSTEMSTRING_Destroy(content_suggestion_response->keywords[lCount].keyword);
        }
        CMDC_FREE(content_suggestion_response->keywords);
    }

    if(content_suggestion_response->letters)
    {
        for(lCount = 0U; lCount < content_suggestion_response->num_of_letters; lCount++)
        {
            (void)SYSTEMSTRING_Destroy(content_suggestion_response->letters[lCount]);
        }
        CMDC_FREE(content_suggestion_response->letters);
    }

    CMDC_FN_EXIT (0);
}

static void Free_Popular_Search_Respnse(const CMDC_API_Popular_Searches_Response_t *popular_searches_response)
{
    uint16_t lCount;

    CMDC_FN_ENTRY(("Free_Popular_Search_Respnse"));

    if(popular_searches_response->searches)
    {
        for(lCount = 0U; lCount < popular_searches_response->num_of_searches; lCount++)
        {
            (void)SYSTEMSTRING_Destroy(popular_searches_response->searches[lCount].name);
            (void)SYSTEMSTRING_Destroy(popular_searches_response->searches[lCount].query);
        }
        CMDC_FREE(popular_searches_response->searches);
    }

    CMDC_FN_EXIT (0);
}


void Free_Recommended_Content_Response(const CMDC_API_Recommend_Content_Response_t *recommend_content_response)
{
    CMDC_FN_ENTRY(("Free_Recommended_Content_Response"));

    switch(recommend_content_response->responseType)
    {
        case CMDC_API_RECOMMEND_RESPONSE_TYPE_STANDARD:
            Free_Content_Response(&(recommend_content_response->responseTag.standardResponse));
            break;

        case CMDC_API_RECOMMEND_RESPONSE_TYPE_KEYED:
            Free_Keyed_Recommended_Content_Response(&(recommend_content_response->responseTag.keyedResponse));
            break;
    }

    CMDC_FN_EXIT (0);
}

static void Free_Keyed_Recommended_Content_Response(const CMDC_API_Keyed_Recommend_Content_Response_t *keyed_recommend_content_response)
{
    uint16_t lXcount;
    uint16_t lYcount;

    CMDC_FN_ENTRY(("Free_Keyed_Recommended_Content_Response"));

    for(lXcount = 0U; lXcount < keyed_recommend_content_response->num_of_recommended_contents; lXcount++)
    {
        switch(keyed_recommend_content_response->recommendedContents[lXcount].recommendKeyType)
        {
            case CMDC_API_RECOMMEND_KEY_TYPE_CLASSIFICATION_ID:
                (void)SYSTEMLOCATOR_Delete(keyed_recommend_content_response->recommendedContents[lXcount].recommendedKey.classificationId);
                break;

            case CMDC_API_RECOMMEND_KEY_TYPE_CONTENT_ID:
                (void)SYSTEMLOCATOR_Delete(keyed_recommend_content_response->recommendedContents[lXcount].recommendedKey.contentId);
                break;

            case CMDC_API_RECOMMEND_KEY_TYPE_CHANNEL:
                (void)SYSTEMLOCATOR_Delete(keyed_recommend_content_response->recommendedContents[lXcount].recommendedKey.channel);
                break;

            default:
                break;
        }

        if(keyed_recommend_content_response->recommendedContents[lXcount].contents != NULL)
        {
            for(lYcount = 0U; lYcount < keyed_recommend_content_response->recommendedContents[lXcount].num_of_contents; lYcount++)
            {
                switch(keyed_recommend_content_response->recommendedContents[lXcount].contentSize)
                {
                    case CMDC_API_CONTENT_SIZE_BASIC:
                        FreeBasicContent(&(keyed_recommend_content_response->recommendedContents[lXcount].contents[lYcount].basicContent));
                        break;

                    case CMDC_API_CONTENT_SIZE_STANDARD:
                        FreeContent(&(keyed_recommend_content_response->recommendedContents[lXcount].contents[lYcount].content));
                        break;

                    case CMDC_API_CONTENT_SIZE_DETAILED:
                        FreeDetailedContent(&(keyed_recommend_content_response->recommendedContents[lXcount].contents[lYcount].detailedContent));
                        break;

                    default:
                        break;
                }
            }
            CMDC_FREE(keyed_recommend_content_response->recommendedContents[lXcount].contents);
        }
    }

    CMDC_FREE(keyed_recommend_content_response->recommendedContents);

    CMDC_FN_EXIT (0);
}

static void Free_Reserve_Product_Response(uint8_t *reserve_product_response)
{
	if (!reserve_product_response)
	{
		CMDC_FREE(reserve_product_response);
	}
}

static void FreeMedia(const CMDC_API_Media_t *media)
{
    CMDC_FN_ENTRY(("FreeMedia"));

    if(media->mediaUri != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(media->mediaUri);
    }
    if (media->trailer != SYSTEMLOCATOR_NULL_HANDLE)
    {
        (void)SYSTEMLOCATOR_Delete(media->trailer);
    }
    if(media->promoText != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(media->promoText);
    }
    if(media->mimeType != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(media->mimeType);
    }

    CMDC_FN_EXIT (0);
}

static void FreeBasicContent(const CMDC_API_Basic_Content_t *basicContent)
{
    uint16_t lCount = 0U;

    CMDC_FN_ENTRY(("FreeBasicContent"));

    if(basicContent->id != SYSTEMLOCATOR_NULL_HANDLE)
    {
       (void)SYSTEMLOCATOR_Delete(basicContent->id);
    }

    if(basicContent->instanceId != SYSTEMLOCATOR_NULL_HANDLE)
    {
       (void)SYSTEMLOCATOR_Delete(basicContent->instanceId);
    }

    if(basicContent->media != NULL)
    {
        for(lCount = 0U; lCount < basicContent->num_of_media; lCount++)
        {
            FreeMedia(&(basicContent->media[lCount]));
        }

        CMDC_FREE(basicContent->media);
    }

    CMDC_FN_EXIT (0);
}

static void FreeContent(const CMDC_API_Content_t *content)
{
    uint16_t lCount = 0U;
    CMDC_FN_ENTRY(("FreeContent"));

    FreeBasicContent(&content->basicContent);

    if(content->uri != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(content->uri);
    }

    if(content->title != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(content->title);
    }

    if(content->genre != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(content->genre);
    }

    if(content->locator != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(content->locator);
    }

    if(content->channel != SYSTEMLOCATOR_NULL_HANDLE)
    {
        (void)SYSTEMLOCATOR_Delete(content->channel);
    }

    if(content->episodeTitle != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(content->episodeTitle);
    }

    if(content->channelLogoURL != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(content->channelLogoURL);
    }

    if(content->collapsingLocator != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(content->collapsingLocator);
    }

    if(content->broadcasterLogoURL != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(content->broadcasterLogoURL);
    }

    if(content->parentGroupId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        (void)SYSTEMLOCATOR_Delete(content->parentGroupId);
    }

    FreeDefaultProduct(&content->defaultProduct);

    if(content->products != NULL)
    {
        for(lCount = 0U; lCount < content->num_of_products; lCount++)
        {
           FreeDetailedProduct(&(content->products[lCount]));
        }

        CMDC_FREE(content->products);
    }

    /* free the memory allocated for ndsDrmFlags */
    if(content->nds_drm_flgs != NULL)
    {
        if(content->nds_drm_flgs->currencySymbol != SYSTEMSTRING_NULL_HANDLE)
        {
            (void)SYSTEMSTRING_Destroy(content->nds_drm_flgs->currencySymbol);
        }

        CMDC_FREE(content->nds_drm_flgs);
    }

    CMDC_FN_EXIT (0);
}

static void FreeCredit(const CMDC_API_Credit_t *credit)
{
    uint32_t lCount;

    CMDC_FN_ENTRY(("FreeCredit"));

    if(credit->personTitle != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(credit->personTitle);
    }

    if(credit->personGivenName != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(credit->personGivenName);
    }

    if(credit->personFamilyName != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(credit->personFamilyName);
    }

    if(credit->organisationName != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(credit->organisationName);
    }

    if(credit->creditMediaList.media != NULL)
    {
        for(lCount = 0U; lCount < credit->creditMediaList.num_of_media; lCount++)
        {
            (void)FreeMedia(&credit->creditMediaList.media[lCount]);
        }

        CMDC_FREE(credit->creditMediaList.media);
    }

    CMDC_FN_EXIT (0);
}

static void FreeWebkeyList(CMDC_API_WebKey_t *webkey)
{
    CMDC_FN_ENTRY(("FreeWebkeyList"));
    webkey = webkey;
    if(NULL != webkey)
    {
        (void)SYSTEMSTRING_Destroy(webkey->key);
        (void)SYSTEMSTRING_Destroy(webkey->sourceName);
        (void)SYSTEMSTRING_Destroy(webkey->sourceLogo);
        (void)SYSTEMSTRING_Destroy(webkey->sourceHomePage);
        (void)SYSTEMSTRING_Destroy(webkey->uri);
    }

    CMDC_FN_EXIT(0);
}

static void FreeDetailedContent(const CMDC_API_Detailed_Content_t *detailedContent)
{
    uint16_t lCount = 0U;
    CMDC_FN_ENTRY(("FreeDetailedContent"));

    FreeContent(&(detailedContent->content));

    if(detailedContent->synopsis != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(detailedContent->synopsis);
    }

    if(detailedContent->broadcaster != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(detailedContent->broadcaster);
    }

    if(detailedContent->audioLangList != NULL)
    {
        for(lCount = 0U; lCount < detailedContent->num_of_audio_langs; lCount++)
        {
            (void)SYSTEMSTRING_Destroy(detailedContent->audioLangList[lCount]);
        }

        CMDC_FREE(detailedContent->audioLangList);
    }

    if(detailedContent->subtitleLangList != NULL)
    {
        for(lCount = 0U; lCount < detailedContent->num_of_subtitle_langs; lCount++)
        {
            (void)SYSTEMSTRING_Destroy(detailedContent->subtitleLangList[lCount]);
        }

        CMDC_FREE(detailedContent->subtitleLangList);
    }

    if(detailedContent->productionLocation != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(detailedContent->productionLocation);
    }

    if(detailedContent->credits != NULL)
    {
        for(lCount = 0U; lCount < detailedContent->num_of_credits; lCount++)
        {
            FreeCredit(&detailedContent->credits[lCount]);
        }

        CMDC_FREE(detailedContent->credits);
    }

    if(detailedContent->marketingMessage != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(detailedContent->marketingMessage);
    }

    if(detailedContent->shortSynopsis != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(detailedContent->shortSynopsis);
    }

    if(detailedContent->longSynopsis != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(detailedContent->longSynopsis);
    }

    /* webKey list freeing */
    if(detailedContent->webKeyList.webKey_list != NULL)
    {
        for(lCount = 0U; lCount < detailedContent->webKeyList.num_of_webKey; lCount++)
        {
            FreeWebkeyList(&(detailedContent->webKeyList.webKey_list[lCount]));
        }

        CMDC_FREE(detailedContent->webKeyList.webKey_list);
    }

    if(detailedContent->keywordList != NULL)
    {
        for(lCount = 0U; lCount < detailedContent->num_of_keywords; lCount++)
        {
            (void)SYSTEMSTRING_Destroy(detailedContent->keywordList[lCount]);
        }
        CMDC_FREE(detailedContent->keywordList);
    }

    if(detailedContent->awardList != NULL)
    {
        for(lCount = 0U; lCount < detailedContent->num_of_awards; lCount++)
        {
            (void)SYSTEMSTRING_Destroy(detailedContent->awardList[lCount]);
        }
        CMDC_FREE(detailedContent->awardList);
    }

    if(detailedContent->criticReviewList != NULL)
    {
        for(lCount = 0U; lCount < detailedContent->num_of_critic_reviews; lCount++)
        {
            (void)SYSTEMSTRING_Destroy(detailedContent->criticReviewList[lCount]);
        }
        CMDC_FREE(detailedContent->criticReviewList);
    }

    /* parentDetailedContent freeing required */

    CMDC_FN_EXIT (0);
}

static void FreeProduct(const CMDC_API_Product_t *product)
{
    uint32_t lCount = 0U;

    CMDC_FN_ENTRY(("FreeProduct"));

    if (product != NULL)
    {
        if(product->id != SYSTEMLOCATOR_NULL_HANDLE)
        {
            (void)SYSTEMLOCATOR_Delete(product->id);
        }

        if(product->name != SYSTEMSTRING_NULL_HANDLE)
        {
           (void)SYSTEMSTRING_Destroy(product->name);
        }

        if(product->currencySymbol != SYSTEMSTRING_NULL_HANDLE)
        {
           (void)SYSTEMSTRING_Destroy(product->currencySymbol);
        }

        if(product->description != SYSTEMSTRING_NULL_HANDLE)
        {
           (void)SYSTEMSTRING_Destroy(product->description);
        }

        if(product->media != NULL)
        {
            for(lCount = 0U; lCount < product->num_of_media; lCount++)
            {
                FreeMedia(&(product->media[lCount]));
            }

            CMDC_FREE(product->media);
        }
    }

    CMDC_FN_EXIT (0);
}

static void FreeDefaultProduct(const CMDC_API_Default_Product_t *defaultProduct)
{
    CMDC_FN_ENTRY(("FreeDefaultProduct"));

    if (defaultProduct != NULL)
    {
        FreeProduct(&(defaultProduct->product));
        FreeProposal(&(defaultProduct->proposal));
    }

    CMDC_FN_EXIT (0);
}

static void FreeDetailedProduct(const CMDC_API_Detailed_Product_t *detailedProduct)
{
    uint16_t lCount;

    CMDC_FN_ENTRY(("FreeDetailedProduct"));

    FreeProduct(&(detailedProduct->product));
    if(detailedProduct->proposals)
    {
        for(lCount = 0U; lCount < detailedProduct->num_of_proposals; lCount++)
        {
            FreeProposal(&detailedProduct->proposals[lCount]);
        }

        CMDC_FREE(detailedProduct->proposals);
    }

    CMDC_FN_EXIT (0);
}


static void FreeAbrNdsDelivery(CMDC_API_AbrNdsDelivery_t *abr_nds_delivery)
{
    abr_nds_delivery = abr_nds_delivery;
    (void)SYSTEMSTRING_Destroy(abr_nds_delivery->uri);

    return;
}

static void FreeServiceGenre(CMDC_API_ServiceGenre_t *service_genre)
{
    service_genre = service_genre;
    (void)SYSTEMSTRING_Destroy(service_genre->type);

    return;
}

static void FreeService(CMDC_API_Service_t *service)
{
    uint32_t lCount = 0U;
    service = service;
    (void)SYSTEMSTRING_Destroy(service->id);
    (void)SYSTEMSTRING_Destroy(service->name);
    (void)SYSTEMSTRING_Destroy(service->description);
    (void)SYSTEMSTRING_Destroy(service->serviceProvider);
    (void)SYSTEMSTRING_Destroy(service->uri);
    (void)SYSTEMSTRING_Destroy(service->serviceType);
    (void)SYSTEMSTRING_Destroy(service->locator);

    if(SYSTEMLOCATOR_NULL_HANDLE != service->dvbTriplet)
    {
        (void)SYSTEMLOCATOR_Delete(service->dvbTriplet);
    }

    if(NULL != service->mediaList.media)
    {
        for(lCount = 0U; lCount < service->mediaList.num_of_media ; lCount++)
        {
            FreeMedia(&(service->mediaList.media[lCount]));
        }

        CMDC_FREE(service->mediaList.media);
    }

    if(NULL != service->genresList.serviceGenres)
    {
        for(lCount = 0U; lCount < service->genresList.numServiceGenre; lCount++)
        {
            FreeServiceGenre(&(service->genresList.serviceGenres[lCount]));
        }

        CMDC_FREE(service->genresList.serviceGenres);
    }

    if(NULL != service->abrNdsDeliveryList.delivery)
    {
        for(lCount = 0U; lCount < service->abrNdsDeliveryList.numAbrNdsDelivery; lCount++)
        {
            FreeAbrNdsDelivery(&(service->abrNdsDeliveryList.delivery[lCount]));
        }

        CMDC_FREE(service->abrNdsDeliveryList.delivery);
    }

    return;
}


static void Free_ServiceListResponse(const CMDC_API_Service_List_Response_t *serviceList)
{
    uint32_t lCount = 0U;

    CMDC_FN_ENTRY("Free_ServiceListResponse");

     if(NULL != serviceList->services)
     {
         for(lCount = 0U; lCount < serviceList->numServices; lCount++)
         {
             FreeService(&(serviceList->services[lCount]));
         }

         CMDC_FREE(serviceList->services);
     }

    CMDC_FN_EXIT(0);
    return;
}


static void FreeServiceSchedule(CMDC_API_Service_Schedule_t *service_schedule)
{
    uint32_t lCount = 0U;

    if(NULL != service_schedule)
    {
        FreeService(&(service_schedule->service));

        if(NULL != service_schedule->detailedContent)
        {
            for(lCount = 0U; lCount < service_schedule->numOfContent; lCount++)
            {
                FreeDetailedContent(&(service_schedule->detailedContent[lCount]));
            }

            CMDC_FREE(service_schedule->detailedContent);
        }

        (void)SYSTEMSTRING_Destroy(service_schedule->gridLocator);
    }

    return;
}


static void Free_ScheduleResponse(const CMDC_API_Schedule_Response_t *schedule_response)
{
    uint32_t lCount = 0U;

    CMDC_FN_ENTRY("Free_ScheduleResponse");

    if(NULL != schedule_response->serviceSchedule)
    {
        for(lCount = 0U; lCount <schedule_response->numOfServiceSchedule; lCount++)
        {
            FreeServiceSchedule(&(schedule_response->serviceSchedule[lCount]));
        }

        CMDC_FREE(schedule_response->serviceSchedule);
    }

    CMDC_FN_EXIT(0);
    return;
}

static void Free_TimeDetailResponse(CMDC_API_Time_Detail_Response_t *timeResponse)
{
    CMDC_FN_ENTRY("Free_TimeDetailResponse");
    timeResponse = timeResponse;
    if(NULL != timeResponse->offsetInfo)
    {
        CMDC_FREE(timeResponse->offsetInfo);
    }

    CMDC_FN_EXIT(0);
    return;
}

