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

#include "cmdc_test.h"
#include "cmdc_api.h"
#include "CUnit.h"

/*global*/
extern DIAG_LOG_uiSegmentId_t   g_cmdc_diag_test_id;
extern CMDC_API_Request_Handle  g_request_handle;


static void contentNextGroupMemberResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response);
static void test_cmdc_free_content_next_group_member_request(CMDC_API_Content_Next_Group_Member_Request_t *contentNextGroupMember);
static void test_cmdc_request_contentNextGroupMember_RequestBeforeCmdcInit(void);
static void test_cmdc_request_contentNextGroupMember_RequestBeforeServerLocSet(void);
static void test_cmdc_request_contentNextGroupMember_Send_illegal_Params(void);
static void test_cmdc_request_contentNextGroupMember_SetBackwardDirection(void);
static void test_cmdc_request_contentNextGroupMember_SetDefaultProductRetrievalType(void);
static void test_cmdc_request_contentNextGroupMember_SetIllegalContentSize(void);
static void test_cmdc_request_contentNextGroupMember_SetIllegalCount(void);
static void test_cmdc_request_contentNextGroupMember_SetIllegalGroupID(void);
static void test_cmdc_request_contentNextGroupMember_SetIllegalLang(void);
static void test_cmdc_request_contentNextGroupMember_SetNoLang(void);
static void test_cmdc_request_contentNextGroupMember_SetIllegalLocator(void);
static void test_cmdc_request_contentNextGroupMember_SetIllegalProductClassifId(void);
static void test_cmdc_request_contentNextGroupMember_SetIllegalProductRetrievalType(void);
static void test_cmdc_request_contentNextGroupMember_SetIllegalProfileID(void);
static void test_cmdc_request_contentNextGroupMember_SetIllegalSkipIndex(void);
static void test_cmdc_request_contentNextGroupMember_SetNoRequestType(void);
static void test_cmdc_request_contentNextGroupMember_SetStandardContentSize(void);
static void test_cmdc_request_contentNextGroupMember_Success(void);
static void test_cmdc_set_content_next_group_member_mandatory_params(char *funcName,
                                                    CMDC_API_Content_Request_t *request,
                                                    SYSTEMLANG_ISO639 default_lang);
static void test_cmdc_print_basicContentValues(CMDC_API_Basic_Content_t *basicContent);
static void test_cmdc_print_StandardContentValues(CMDC_API_Content_t *contents);
static void test_cmdc_print_DetailedContentValues(CMDC_API_Detailed_Content_t *detailedContent);
static void test_cmdc_print_defaultProductValues(CMDC_API_Default_Product_t *defaultProduct);
static void test_cmdc_print_creditValues(CMDC_API_Credit_t *credits);
static void test_cmdc_print_detailedProductValues(CMDC_API_Detailed_Product_t *products);
static void test_cmdc_print_productValues(CMDC_API_Product_t *product);
static void test_cmdc_print_proposalValues(CMDC_API_Proposal_t *proposal);
static void test_cmdc_print_triggerValues(CMDC_API_Trigger_t *triggers);

extern SYSTEM_STATUS Cmdc_AppendSysLocStringToUrl(SYSTEMLOCATOR_Handle sysLocHandle, SYSTEMLOCATOR_Propid property_id, const uint8_t *preStr, uint8_t *url);
extern SYSTEM_STATUS Cmdc_AppendSysStringToUrl(SYSTEMSTRING_Handle sysStrHandle, const uint8_t *preStr, uint8_t *url);
extern SYSTEM_STATUS Cmdc_GetChannelStrFromLocator(const SYSTEMLOCATOR_Handle *channels, uint32_t number_of_channels,
                                            uint8_t **string);

extern void PrintMedia(CMDC_API_Media_t *media);

static void contentNextGroupMemberResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("contentNextGroupMemberResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
        CMDC_TEST_DEBUG(("Response successfully retrieved response->responseType = %d", response->responseType));

        if (response->responseType != CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER)
        {
            CMDC_TEST_ERROR(("responseType!= CONTENT_GROUP_MEMBER"));
        }
        else
        {
            CMDC_API_Content_Size_t contentSize = response->response_tag.content_response.contentSize;
            uint32_t num_of_contents = response->response_tag.content_response.num_of_contents;
            uint32_t iCount = 0;

            CMDC_TEST_DEBUG(("contentSize = %d", contentSize));
            CMDC_TEST_DEBUG(("num_of_contents = %d", num_of_contents));

            for (iCount=0; iCount<num_of_contents; iCount++)
            {
                CMDC_API_Response_Contents_t *contents = &response->response_tag.content_response.contents[iCount];

                if (contentSize== CMDC_API_CONTENT_SIZE_STANDARD)
                {
                    CMDC_API_Content_t *content = &contents->content;
                    test_cmdc_print_StandardContentValues(content);
                }
                else if (contentSize== CMDC_API_CONTENT_SIZE_DETAILED)
                {
                    CMDC_API_Detailed_Content_t *detailedContent = &contents->detailedContent;
                    test_cmdc_print_DetailedContentValues(detailedContent);
                }
                else
                {
                    CMDC_TEST_ERROR(("Content size is wrong"));
                    break;
                }
            }
        }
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

static void test_cmdc_print_basicContentValues(CMDC_API_Basic_Content_t *basicContent)
{
    uint8_t lStr [100] = "";
    uint32_t iCount = 0;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_print_basicContentValues"));
    strcpy((char*)lStr, "");

    if ( Cmdc_AppendSysLocStringToUrl(basicContent->id, SYSTEMLOCATOR_PROPID_S_CRID_URI, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("basicContent->id Cmdc_AppendSysLocStringToUrl failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("id = %s", lStr));
        CMDC_TEST_DEBUG(("type = %d", basicContent->type));
        CMDC_TEST_DEBUG(("adult = %d", basicContent->adult));
        CMDC_TEST_DEBUG(("source = %d", basicContent->source));
        CMDC_TEST_DEBUG(("parentalRating = %d", basicContent->parentalRating));
        CMDC_TEST_DEBUG(("num_of_media = %d", basicContent->num_of_media));

        for(iCount=0; iCount < basicContent->num_of_media; iCount++)
        {
            CMDC_API_Media_t *media = &basicContent->media[iCount];

            strcpy((char*)lStr, "");

            if ( Cmdc_AppendSysStringToUrl(media->mediaUri, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
            {
                CMDC_TEST_ERROR(("media->mediaUri Cmdc_AppendSysStringToUrl failed"));
            }
            else
            {
                CMDC_TEST_DEBUG(("mediaUri = %s", lStr));
                CMDC_TEST_DEBUG(("content mediaType = %d", media->mediaType));
            }
        }
    }
    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_print_StandardContentValues(CMDC_API_Content_t *contents)
{
    uint8_t lStr [100] = "";
    uint32_t iCount = 0;
    uint8_t *lStrTemp  = NULL;
    CMDC_API_Basic_Content_t *basicContent = &contents->basicContent;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_print_StandardContentValues"));

    test_cmdc_print_basicContentValues(basicContent);

    do
    {
        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(contents->uri, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("contents->uri Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("uri = %s", lStr));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(contents->title, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("contents->title Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("title = %s", lStr));

        CMDC_TEST_DEBUG(("score = %d", contents->score));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(contents->genre, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("contents->genre Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("genre = %s", lStr));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(contents->locator, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("contents->locator Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("locator = %s", lStr));

        CMDC_TEST_DEBUG(("seriesId = %d", contents->seriesId));


        if ( Cmdc_GetChannelStrFromLocator(&contents->channel, 1, &lStrTemp) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("contents->channel Cmdc_GetChannelStrFromLocator failed"));
            break;
        }
        CMDC_TEST_DEBUG(("channel = %s", lStrTemp));

        CMDC_TEST_DEBUG(("duration = %d", contents->duration));

        CMDC_TEST_DEBUG(("mixSource = %d", contents->mixSource));

        CMDC_TEST_DEBUG(("groupType = %d", contents->groupType));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(contents->episodeTitle, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("contents->episodeTitle Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("episodeTitle = %s", lStr));

        CMDC_TEST_DEBUG(("seasonNumber = %d", contents->seasonNumber));
        CMDC_TEST_DEBUG(("episodeNumber = %d", contents->episodeNumber));
        CMDC_TEST_DEBUG(("mixContentId = %d", contents->mixContentId));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(contents->channelLogoURL, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("contents->channelLogoURL Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("channelLogoURL = %s", lStr));

        CMDC_TEST_DEBUG(("numOfMembers = %d", contents->numOfMembers));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(contents->collapsingLocator, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("contents->collapsingLocator Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("channelLogoURL = %s", lStr));

        CMDC_TEST_DEBUG(("broadcastDateTime = %d", contents->broadcastDateTime));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(contents->broadcasterLogoURL, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("contents->broadcasterLogoURL Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("broadcasterLogoURL = %s", lStr));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysLocStringToUrl(contents->parentGroupId, SYSTEMLOCATOR_PROPID_S_CRID_URI, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("contents->parentGroupId Cmdc_AppendSysLocStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("parentGroupId = %s", lStr));

        test_cmdc_print_defaultProductValues(&contents->defaultProduct);

        CMDC_TEST_DEBUG(("num_of_products = %d", contents->num_of_products));

        for (iCount = 0; iCount < contents->num_of_products; iCount++)
        {
            test_cmdc_print_detailedProductValues(&contents->products[iCount]);
        }

    }while(0);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_print_DetailedContentValues(CMDC_API_Detailed_Content_t *detailedContent)
{
    uint8_t lStr [100] = "";
    uint32_t iCount = 0;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_print_DetailedContentValues"));

    test_cmdc_print_StandardContentValues(&detailedContent->content);

    do
    {
        CMDC_TEST_DEBUG(("hdcp = %d", detailedContent->hdcp));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(detailedContent->synopsis, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("detailedContent->synopsis Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("synopsis = %s", lStr));

        CMDC_TEST_DEBUG(("starRating = %d", detailedContent->starRating));

        CMDC_TEST_DEBUG(("audioType = %d", detailedContent->audioType));

        CMDC_TEST_DEBUG(("macrovision = %d", detailedContent->macrovision));

        CMDC_TEST_DEBUG(("aspectRatio = %d", detailedContent->aspectRatio));

        CMDC_TEST_DEBUG(("videoFormat = %d", detailedContent->videoFormat));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(detailedContent->broadcaster, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("detailedContent->broadcaster Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("broadcaster = %s", lStr));

        CMDC_TEST_DEBUG(("endAvailability = %d", detailedContent->endAvailability));


        CMDC_TEST_DEBUG(("copyProtection = %d", detailedContent->copyProtection));

        CMDC_TEST_DEBUG(("productionYear = %d", detailedContent->productionYear));

        CMDC_TEST_DEBUG(("num_of_audio_langs = %d", detailedContent->num_of_audio_langs));

        for (iCount = 0; iCount < detailedContent->num_of_audio_langs; iCount++)
        {
            strcpy((char*)lStr, "");
            if ( Cmdc_AppendSysStringToUrl(detailedContent->audioLangList[iCount], (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
            {
                CMDC_TEST_ERROR(("detailedContent->audioLangList[%d] Cmdc_AppendSysStringToUrl failed", iCount));
                break;
            }
            CMDC_TEST_DEBUG(("detailedContent->audioLangList[%d] = %s", iCount, lStr));
        }

        CMDC_TEST_DEBUG(("audioDescription = %d", detailedContent->audioDescription));

        CMDC_TEST_DEBUG(("num_of_subtitle_langs = %d", detailedContent->num_of_subtitle_langs));

        for (iCount = 0; iCount < detailedContent->num_of_subtitle_langs; iCount++)
        {
            strcpy((char*)lStr, "");
            if ( Cmdc_AppendSysStringToUrl(detailedContent->subtitleLangList[iCount], (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
            {
                CMDC_TEST_ERROR(("detailedContent->subtitleLangList[%d] Cmdc_AppendSysStringToUrl failed", iCount));
                break;
            }
            CMDC_TEST_DEBUG(("detailedContent->subtitleLangList[%d] = %s", iCount, lStr));
        }

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(detailedContent->productionLocation, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("detailedContent->productionLocation Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("productionLocation = %s", lStr));

        CMDC_TEST_DEBUG(("num_of_credits = %d", detailedContent->num_of_credits));

        for (iCount = 0; iCount < detailedContent->num_of_credits; iCount++)
        {
            test_cmdc_print_creditValues(&detailedContent->credits[iCount]);
        }

    }while(0);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_print_defaultProductValues(CMDC_API_Default_Product_t *defaultProduct)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_print_defaultProductValues"));

    test_cmdc_print_productValues(&defaultProduct->product);
    test_cmdc_print_proposalValues(&defaultProduct->proposal);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_print_creditValues(CMDC_API_Credit_t *credits)
{
    uint8_t lStr [100] = "";

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_print_creditValues"));

    do
    {
        CMDC_TEST_DEBUG(("credit creditClassification = %d", credits->creditClassification));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(credits->personTitle, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("credits->personTitle Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("credit personTitle = %s", lStr));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(credits->personGivenName, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("credits->personGivenName Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("credit personGivenName = %s", lStr));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(credits->personFamilyName, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("credits->personFamilyName Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("credit personFamilyName = %s", lStr));

    }while(0);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_print_detailedProductValues(CMDC_API_Detailed_Product_t *products)
{
    uint32_t iCount = 0;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_print_detailedProductValues"));

    test_cmdc_print_productValues(&products->product);

    CMDC_TEST_DEBUG(("Detailed Product num_of_proposals = %d", products->num_of_proposals));

    for (iCount = 0; iCount < products->num_of_proposals; iCount++)
    {
        test_cmdc_print_proposalValues(&products->proposals[iCount]);
    }

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_print_productValues(CMDC_API_Product_t *product)
{
    uint8_t lStr [100] = "";
    uint32_t lCount = 0U;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_print_productValues"));

    do
    {
        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysLocStringToUrl(product->id, SYSTEMLOCATOR_PROPID_S_PRODUCT_ID, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("product->id Cmdc_AppendSysLocStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("Product id = %s", lStr));

        CMDC_TEST_DEBUG(("Product type = %d", product->type));

        CMDC_TEST_DEBUG(("Product price = %lld", product->price));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(product->name, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("product->name Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("Product name = %s", lStr));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(product->currencySymbol, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("product->currencySymbol Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("Product currencySymbol = %s", lStr));

        CMDC_TEST_DEBUG(("Product isDefaultProduct = %d", product->isDefaultProduct));

        CMDC_TEST_DEBUG(("Product isDefaultProduct = %d", product->entitled));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(product->description, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("product->description Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("Product description = %s", lStr));

        CMDC_TEST_DEBUG(("Product rentalDuration = %d", product->rentalDuration));

        CMDC_TEST_DEBUG(("Product entitlementEnd = %d", product->entitlementEnd));

        if(product->num_of_media > 0)
        {
            for(lCount = 0; lCount < product->num_of_media; lCount++)
            {
                PrintMedia(&product->media[lCount]);
            }
        }

    }while(0);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_print_proposalValues(CMDC_API_Proposal_t *proposal)
{
    uint8_t lStr [100] = "";
    uint32_t iCount = 0;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_print_proposalValues"));

    do
    {
        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysLocStringToUrl(proposal->id, SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("proposal->id Cmdc_AppendSysLocStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("proposal id = %s", lStr));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(proposal->name, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("proposal->name Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("Product name = %s", lStr));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(proposal->currencySymbol, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("proposal->currencySymbol Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("Product currencySymbol = %s", lStr));

        CMDC_TEST_DEBUG(("proposal isDefault = %d", proposal->isDefault));

        CMDC_TEST_DEBUG(("proposal finalPrice = %lld", proposal->finalPrice));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(proposal->graphicUrl, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("proposal->graphicUrl Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("Product graphicUrl = %s", lStr));

        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(proposal->priceDescription, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("proposal->priceDescription Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("Product priceDescription = %s", lStr));

        CMDC_TEST_DEBUG(("proposal discountAmount = %lld", proposal->discountAmount));

        CMDC_TEST_DEBUG(("proposal discountPercentage = %lld", proposal->discountPercentage));

        CMDC_TEST_DEBUG(("proposal proposalCondition = %d", proposal->proposalCondition));

        CMDC_TEST_DEBUG(("proposal numOfTriggerElements = %d", proposal->numOfTriggerElements));

        for (iCount = 0; iCount < proposal->numOfTriggerElements; iCount++)
        {
            test_cmdc_print_triggerValues(&proposal->triggers[iCount]);
        }

    }while(0);

    CMDC_TEST_FUNC_EXIT(0);
}

static void test_cmdc_print_triggerValues(CMDC_API_Trigger_t *triggers)
{
    uint8_t lStr [100] = "";
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_print_triggerValues"));

    do
    {
        strcpy((char*)lStr, "");
        if ( Cmdc_AppendSysStringToUrl(triggers->name, (const uint8_t *)"", lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_TEST_ERROR(("triggers->name Cmdc_AppendSysStringToUrl failed"));
            break;
        }
        CMDC_TEST_DEBUG(("trigger name = %s", lStr));

        CMDC_TEST_DEBUG(("trigger threshold = %d", triggers->threshold));

    }while(0);
    CMDC_TEST_FUNC_EXIT(0);
}


static void test_cmdc_set_content_next_group_member_mandatory_params(char *funcName, CMDC_API_Content_Request_t *request, SYSTEMLANG_ISO639 default_lang)
{
    CMDC_API_Content_Next_Group_Member_Request_t   *contentNextGroupMember = NULL;
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_OK;

    CMDC_TEST_DECLARE_FUNC((funcName));

    request->requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER, request);
    contentNextGroupMember = &request->request_tag.contentNextGroupMember;

    if(SYSTEMSTRING_CreateLong((const uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &contentNextGroupMember->profileId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION, &contentNextGroupMember->groupId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if ((status = SYSTEMLOCATOR_SetStringProperty(contentNextGroupMember->groupId, SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID, (uint8_t *)"88934")) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed status = %d", status));
    }
    else if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &contentNextGroupMember->defaultProductClassifId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetStringProperty(contentNextGroupMember->defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI, (uint8_t *)"ClasficationID:123") != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
    }
    else if(SYSTEMSTRING_CreateLong((const uint8_t *)"Locator:191.234.234.3", sizeof("Locator:191.234.234.3"), SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &contentNextGroupMember->locator) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else
    {
        CMDC_API_Localization_Info_t localization_info = {0};
        localization_info.city = 100;
        localization_info.country = 200;
        localization_info.province = 200;
        localization_info.network_id= 400;
        CMDC_API_SetLocalizationInformation((const CMDC_API_Localization_Info_t *)&localization_info);

        contentNextGroupMember->memberNumber = 155;
        contentNextGroupMember->lang = default_lang;
        contentNextGroupMember->setRegionId = CMDC_API_BOOLEAN_TRUE;
        contentNextGroupMember->contentSize = CMDC_API_CONTENT_SIZE_DETAILED;
        contentNextGroupMember->productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL;
        contentNextGroupMember->direction = CMDC_API_DIRECTION_FORWARD;
        contentNextGroupMember->skipIndex = 34;
        contentNextGroupMember->count = 440;
        CMDC_TEST_DEBUG(("sucessfully created the mandatory params"));
    }
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_free_content_next_group_member_request(CMDC_API_Content_Next_Group_Member_Request_t *contentNextGroupMember)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_free_content_next_group_member_request"));


    if (contentNextGroupMember->profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(contentNextGroupMember->profileId);
        contentNextGroupMember->profileId = SYSTEMSTRING_NULL_HANDLE;
    }

    if(contentNextGroupMember->groupId != SYSTEMLOCATOR_NULL_HANDLE)
    {
         SYSTEMLOCATOR_Delete(contentNextGroupMember->groupId);
         contentNextGroupMember->groupId = SYSTEMLOCATOR_NULL_HANDLE;
    }

    if (contentNextGroupMember->locator != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(contentNextGroupMember->locator);
        contentNextGroupMember->locator = SYSTEMSTRING_NULL_HANDLE;
    }

    if(contentNextGroupMember->defaultProductClassifId != SYSTEMLOCATOR_NULL_HANDLE)
    {
         SYSTEMLOCATOR_Delete(contentNextGroupMember->defaultProductClassifId);
         contentNextGroupMember->defaultProductClassifId = SYSTEMLOCATOR_NULL_HANDLE;
    }

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_Send_illegal_Params()
{
  SYSTEM_STATUS                                                     lStatus = CMDC_API_STATUS_OK;
  CMDC_ClientRegister_Handle                                        clientHandle = -1;
  CMDC_API_Content_Request_t                                        request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_Send_illegal_Params"));

    test_init_all(&clientHandle, NULL, "1234", "101");
    request.requestType = CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER, &request);

    /* sending NULL request handle */
    lStatus = CMDC_API_Content_Request(NULL,
                                        clientHandle,
                                        contentNextGroupMemberResponseListenerCb,
                                        &request,
                                        0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL request handle is sucessfully passsed"));

    /* sending Illegal client handle */
    lStatus = CMDC_API_Content_Request(&g_request_handle,
                                        -1,
                                        contentNextGroupMemberResponseListenerCb,
                                        &request,
                                        0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Illegal client handle is sucessfully passsed"));

    /* sending NULL call back */
    lStatus = CMDC_API_Content_Request(&g_request_handle,
                                        clientHandle,
                                        NULL,
                                        &request,
                                        0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL CB is sucessfully passsed"));

    /* sending NULL request structure */
    lStatus = CMDC_API_Content_Request(&g_request_handle,
                                        clientHandle,
                                        contentNextGroupMemberResponseListenerCb,
                                        NULL,
                                        0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL recommentation struct is sucessfully passsed"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_RequestBeforeCmdcInit()
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle  clientHandle = -1;
    CMDC_API_Content_Request_t  request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_RequestBeforeCmdcInit"));

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Content group member Request without initialization is passed"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_RequestBeforeServerLocSet()
{
    SYSTEM_STATUS                   lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle      clientHandle = -1;
    CMDC_API_Content_Request_t      request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_RequestBeforeServerLocSet"));

    lStatus = CMDC_API_Init();
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Content group member Request without server location is passed"));

    lStatus = CMDC_API_Terminate();
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_SetNoRequestType()
{
    SYSTEM_STATUS                  lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle     clientHandle = 0;
    CMDC_API_Content_Request_t     request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetNoRequestType"));

    test_init_all(&clientHandle, NULL, "1234", "101");

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving Content group member Request without request type is passed"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_SetIllegalProfileID()
{
    SYSTEM_STATUS               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle  clientHandle = 0;
    CMDC_API_Content_Request_t  request = {0};
    SYSTEMLANG_ISO639           default_lang;
    SYSTEMSTRING_Handle         lProfileId = SYSTEMSTRING_NULL_HANDLE;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetIllegalProfileID"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_SetIllegalProfileID",
                                                              &request, default_lang);

    if (request.request_tag.contentNextGroupMember.profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(request.request_tag.contentNextGroupMember.profileId);
        request.request_tag.contentNextGroupMember.profileId = SYSTEMSTRING_NULL_HANDLE;
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Content group member Request with NULL profile ID"));

    request.request_tag.contentNextGroupMember.profileId = lProfileId;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Content group member Request with Illegal profile ID"));

    request.request_tag.contentNextGroupMember.profileId = SYSTEMSTRING_NULL_HANDLE;

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_SetIllegalGroupID()
{
    SYSTEM_STATUS                                       lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle              clientHandle = 0;
    CMDC_API_Content_Request_t              request = {0};
    SYSTEMLANG_ISO639                               default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetIllegalGroupID"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_SetIllegalGroupID",
                                                              &request, default_lang);

    if (request.request_tag.contentNextGroupMember.groupId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        SYSTEMLOCATOR_Delete(request.request_tag.contentNextGroupMember.groupId);
        request.request_tag.contentNextGroupMember.groupId = SYSTEMLOCATOR_NULL_HANDLE;
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Content group member Request with NULL Group ID"));

    request.request_tag.contentNextGroupMember.groupId = 12345;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Content group member Request with Illegal Group ID"));

    request.request_tag.contentNextGroupMember.groupId = SYSTEMLOCATOR_NULL_HANDLE;

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_SetIllegalLang()
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle  clientHandle = 0;
    CMDC_API_Content_Request_t  request = {0};
    SYSTEMLANG_ISO639           default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetIllegalLang"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_SetIllegalLang",
                                                              &request, default_lang);

    request.request_tag.contentNextGroupMember.lang = 0x001E;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Content group member Request with Illegal language"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_contentNextGroupMember_SetNoLang()
{
    SYSTEM_STATUS               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle  clientHandle = 0;
    CMDC_API_Content_Request_t  request = {0};
    SYSTEMLANG_ISO639           default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetIllegalLang"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_SetIllegalLang",
                                                              &request, default_lang);
 
    request.request_tag.contentNextGroupMember.lang = SYSTEMLANG_NONE;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Content group member Request with SYSTEMLANG_NONE"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_contentNextGroupMember_SetIllegalContentSize()
{
    SYSTEM_STATUS               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle  clientHandle = 0;
    CMDC_API_Content_Request_t  request = {0};
    SYSTEMLANG_ISO639           default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetIllegalContentSize"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_SetIllegalContentSize",
                                                              &request, default_lang);
    request.request_tag.contentNextGroupMember.contentSize = CMDC_API_CONTENT_SIZE_UNDEF;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Content group member Request with Illegal content size"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_SetStandardContentSize()
{
    SYSTEM_STATUS               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle  clientHandle = 0;
    CMDC_API_Content_Request_t  request = {0};
    SYSTEMLANG_ISO639           default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetStandardContentSize"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_SetStandardContentSize",
                                                             &request, default_lang);

    request.request_tag.contentNextGroupMember.contentSize = CMDC_API_CONTENT_SIZE_STANDARD;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Content group member Request with Content size standard"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_contentNextGroupMember_SetIllegalProductRetrievalType()
{
    SYSTEM_STATUS               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle  clientHandle = 0;
    CMDC_API_Content_Request_t  request = {0};
    SYSTEMLANG_ISO639           default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetIllegalProductRetrievalType"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_SetIllegalProductRetrievalType",
                                                              &request, default_lang);
    request.request_tag.contentNextGroupMember.productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Content group member Request with Illegal Product Retrieval Type"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_SetDefaultProductRetrievalType()
{
    SYSTEM_STATUS               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle  clientHandle = 0;
    CMDC_API_Content_Request_t  request = {0};
    SYSTEMLANG_ISO639           default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetDefaultProductRetrievalType"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_SetDefaultProductRetrievalType",
                                                              &request, default_lang);

    request.request_tag.contentNextGroupMember.productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Content group member Request with Default Product Retrieval Type"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_SetIllegalProductClassifId()
{
    SYSTEM_STATUS               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle  clientHandle = 0;
    CMDC_API_Content_Request_t  request = {0};
    SYSTEMLANG_ISO639           default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetIllegalProductClassifId"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_SetIllegalProductClassifId",
                                                               &request, default_lang);
    
    request.request_tag.contentNextGroupMember.productRetrievalType = CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT;

    if (request.request_tag.contentNextGroupMember.defaultProductClassifId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        SYSTEMLOCATOR_Delete(request.request_tag.contentNextGroupMember.defaultProductClassifId);
        request.request_tag.contentNextGroupMember.defaultProductClassifId = SYSTEMLOCATOR_NULL_HANDLE;
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Content group member Request with Illegal Product Classif Id"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_contentNextGroupMember_SetIllegalLocator()
{
    SYSTEM_STATUS                     lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle        clientHandle = 0;
    CMDC_API_Content_Request_t        request = {0};
    SYSTEMLANG_ISO639                 default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetIllegalLocator"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_SetIllegalLocator",
                                                              &request, default_lang);

    if (request.request_tag.contentNextGroupMember.locator != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(request.request_tag.contentNextGroupMember.locator);
        request.request_tag.contentNextGroupMember.locator = SYSTEMSTRING_NULL_HANDLE;
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Content group member Request with Illegal Locator"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_SetBackwardDirection()
{
    SYSTEM_STATUS                     lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle        clientHandle = 0;
    CMDC_API_Content_Request_t        request = {0};
    SYSTEMLANG_ISO639                 default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetBackwardDirection"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_SetBackwardDirection",
                                                              &request, default_lang);

    request.request_tag.contentNextGroupMember.direction= CMDC_API_DIRECTION_BACKWARD;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Content group member Request with Backward Direction"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_SetIllegalSkipIndex()
{
    SYSTEM_STATUS               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle  clientHandle = 0;
    CMDC_API_Content_Request_t  request = {0};
    SYSTEMLANG_ISO639           default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetIllegalSkipIndex"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_SetIllegalSkipIndex",
                                                              &request, default_lang);

    request.request_tag.contentNextGroupMember.skipIndex = CMDC_API_CONTENT_SKIP_INDEX_INVALID;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Content group member Request with Illegal Skip Index"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_SetIllegalCount()
{
   SYSTEM_STATUS               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle  clientHandle = 0;
    CMDC_API_Content_Request_t  request = {0};
    SYSTEMLANG_ISO639           default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_SetIllegalCount"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_SetIllegalCount",
                                                              &request, default_lang);

    request.request_tag.contentNextGroupMember.count= CMDC_API_CONTENT_COUNT_INVALID;

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Content group member Request with Illegal Count"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_contentNextGroupMember_Success()
{
    SYSTEM_STATUS               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle  clientHandle = 0;
    CMDC_API_Content_Request_t  request = {0};
    SYSTEMLANG_ISO639           default_lang;
    
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_contentNextGroupMember_Success"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_content_next_group_member_mandatory_params("test_cmdc_request_contentNextGroupMember_Success",
                                                             &request, default_lang);

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, contentNextGroupMemberResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Content group member Request with valid parameters - Success"));

    test_cmdc_free_content_next_group_member_request(&request.request_tag.contentNextGroupMember);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


const char *gcontentNextGroupMemberTestCaseNames[] =
{
    "REQ WITH ILLEGAL PARAMS",                                          /*1*/
    "REQ WITH BEFORE CMDC INIT",                                        /*2*/
    "REQ WITH BEFORE SERVER LOC SET",                                   /*3*/
    "REQ WITH NO REQUEST TYPE",                                         /*4*/
    "REQ WITH ILLEGAL PROFILEID",                                       /*5*/
    "REQ WITH ILLEGAL GROUPID",                                         /*6*/
    "REQ WITH ILLEGAL LANG",                                            /*7*/
    "REQ WITH NO LANG",                                                 /*8*/
    "REQ WITH ILLEGAL CONTENTSIZE",                                     /*9*/
    "REQ WITH STANDARD CONTENT SIZE",                                   /*10*/
    "REQ WITH ILLEGAL PRODUCTRETRIEVALTYPE",                            /*11*/
    "REQ WITH ILLEGAL PRODUCTCLASSIFID",                                /*12*/
    "REQ WITH DEFAULT PRODUCT RETRIEVAL TYPE",                          /*13*/
    "REQ WITH ILLEGAL LOCATOR",                                         /*14*/
    "REQ WITH BACKWARD DIRECTION",                                      /*15*/
    "REQ WITH ILLEGAL SKIPINDEX",                                       /*16*/
    "REQ WITH ILLEGAL COUNT",                                           /*17*/
    "REQ WITH VALID PARAMS SUCCESS"                                     /*18*/
};

const CU_TestFunc gcontentNextGroupMemberTestsArr[] =
{
    test_cmdc_request_contentNextGroupMember_Send_illegal_Params,                               /*1*/
    test_cmdc_request_contentNextGroupMember_RequestBeforeCmdcInit,                             /*2*/
    test_cmdc_request_contentNextGroupMember_RequestBeforeServerLocSet,                         /*3*/
    test_cmdc_request_contentNextGroupMember_SetNoRequestType,                                  /*4*/
    test_cmdc_request_contentNextGroupMember_SetIllegalProfileID,                               /*5*/
    test_cmdc_request_contentNextGroupMember_SetIllegalGroupID,                                 /*6*/
    test_cmdc_request_contentNextGroupMember_SetIllegalLang,                                    /*7*/
    test_cmdc_request_contentNextGroupMember_SetNoLang,                                         /*8*/
    test_cmdc_request_contentNextGroupMember_SetIllegalContentSize,                             /*9*/
    test_cmdc_request_contentNextGroupMember_SetStandardContentSize,                            /*10*/
    test_cmdc_request_contentNextGroupMember_SetIllegalProductRetrievalType,                    /*11*/
    test_cmdc_request_contentNextGroupMember_SetIllegalProductClassifId,                        /*12*/
    test_cmdc_request_contentNextGroupMember_SetDefaultProductRetrievalType,                    /*13*/
    test_cmdc_request_contentNextGroupMember_SetIllegalLocator,                                 /*14*/
    test_cmdc_request_contentNextGroupMember_SetBackwardDirection,                              /*15*/
    test_cmdc_request_contentNextGroupMember_SetIllegalSkipIndex,                               /*16*/
    test_cmdc_request_contentNextGroupMember_SetIllegalCount,                                   /*17*/
    test_cmdc_request_contentNextGroupMember_Success                                            /*18*/
};


CU_ErrorCode test_cmdc_add_test_suite_content_next_group_member(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_content_next_group_member"));

    lMax = sizeof(gcontentNextGroupMemberTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gcontentNextGroupMemberTestCaseNames[lCount], gcontentNextGroupMemberTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}



