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

/*global for productcontentlist*/
extern DIAG_LOG_uiSegmentId_t   g_cmdc_diag_test_id;
extern CMDC_API_Request_Handle  g_request_handle;


static void productContentListResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response);
static void test_cmdc_free_product_content_list_request(CMDC_API_Product_Content_List_Request_t *productContentList);
static void test_cmdc_request_productContentList_RequestBeforeCmdcInit(void);
static void test_cmdc_request_productContentList_RequestBeforeServerLocSet(void);
static void test_cmdc_request_productContentList_Send_illegal_Params(void);
static void test_cmdc_request_productContentList_SetIllegalContentSize(void);
static void test_cmdc_request_productContentList_SetIllegalProductId(void);
static void test_cmdc_request_productContentList_SetIllegalLang(void);
static void test_cmdc_request_productContentList_SetNoLang(void);
static void test_cmdc_request_productContentList_SetIllegalProfileID(void);
static void test_cmdc_request_productContentList_SetNoRequestType(void);
static void test_cmdc_request_productContentList_SetStandardContentSize(void);
static void test_cmdc_request_productContentList_Success(void);
static void test_cmdc_set_product_content_list_mandatory_params(char *funcName,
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


static void productContentListResponseListenerCb(CMDC_API_Request_Handle   request_handle,
                                            CMDC_API_UserTag          user_tag,
                                            SYSTEM_STATUS             status,
                                            CMDC_API_Response_t       *response)
{
    CMDC_TEST_DECLARE_FUNC(("productContentListResponseListenerCb"));

    switch (status)
    {
        case CMDC_API_STATUS_OK:
        CMDC_TEST_DEBUG(("Response successfully retrieved response->responseType = %d", response->responseType));

        if (response->responseType != CMDC_API_RETRIEVAL_TYPE_PRODUCT_CONTENT_LIST)
        {
            CMDC_TEST_ERROR(("responseType!= PRODUCT_CONTENT_LIST"));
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


static void test_cmdc_set_product_content_list_mandatory_params(char *funcName, CMDC_API_Content_Request_t *request, SYSTEMLANG_ISO639 default_lang)
{
    CMDC_API_Product_Content_List_Request_t   *productContentList = NULL;
    SYSTEM_STATUS status = SYSTEMLOCATOR_STATUS_OK;

    CMDC_TEST_DECLARE_FUNC((funcName));

    request->requestType = CMDC_API_RETRIEVAL_TYPE_PRODUCT_CONTENT_LIST;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_PRODUCT_CONTENT_LIST, request);
    productContentList = &request->request_tag.productContentList;

    if(SYSTEMSTRING_CreateLong((const uint8_t *)"abcd", 4U, SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &productContentList->profileId) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_DEBUG(("SYSTEMSTRING_CreateLong failed"));
    }
    else if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_PRODUCT, &productContentList->productId) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if ((status = SYSTEMLOCATOR_SetStringProperty(productContentList->productId, SYSTEMLOCATOR_PROPID_S_PRODUCT_ID, (uint8_t *)"88934")) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_SetStringProperty failed status = %d", status));
    }
    else
    {
        productContentList->lang = default_lang;
        productContentList->contentSize = CMDC_API_CONTENT_SIZE_DETAILED;
            CMDC_TEST_DEBUG(("sucessfully created the mandatory params"));
    }
    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_free_product_content_list_request(CMDC_API_Product_Content_List_Request_t *productContentList)
{
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_free_product_content_list_request"));


    if (productContentList->profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(productContentList->profileId);
        productContentList->profileId = SYSTEMSTRING_NULL_HANDLE;
    }

    if(productContentList->productId != SYSTEMLOCATOR_NULL_HANDLE)
    {
         SYSTEMLOCATOR_Delete(productContentList->productId);
         productContentList->productId = SYSTEMLOCATOR_NULL_HANDLE;
    }

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_productContentList_Send_illegal_Params()
{
  SYSTEM_STATUS                                                     lStatus = CMDC_API_STATUS_OK;
  CMDC_ClientRegister_Handle                                        clientHandle = -1;
  CMDC_API_Content_Request_t                                        request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_productContentList_Send_illegal_Params"));

    test_init_all(&clientHandle, NULL, "1234", "101");
    request.requestType = CMDC_API_RETRIEVAL_TYPE_PRODUCT_CONTENT_LIST;

    CMDC_API_Constructor_Request_Object(CMDC_API_RETRIEVAL_TYPE_PRODUCT_CONTENT_LIST, &request);

    /* sending NULL request handle */
    lStatus = CMDC_API_Content_Request(
                                        NULL,
                                        clientHandle,
                                        productContentListResponseListenerCb,
                                        &request,
                                        0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL request handle is sucessfully passsed"));

    /* sending Illegal client handle */
    lStatus = CMDC_API_Content_Request(
                                        &g_request_handle,
                                        -1,
                                        productContentListResponseListenerCb,
                                        &request,
                                        0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Illegal client handle is sucessfully passsed"));

    /* sending NULL call back */
    lStatus = CMDC_API_Content_Request(
                                        &g_request_handle,
                                        clientHandle,
                                        NULL,
                                        &request,
                                        0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL CB is sucessfully passsed"));

    /* sending NULL request structure */
    lStatus = CMDC_API_Content_Request(
                                        &g_request_handle,
                                        clientHandle,
                                        productContentListResponseListenerCb,
                                        NULL,
                                        0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving NULL recommentation struct is sucessfully passsed"));

    test_cmdc_free_product_content_list_request(&request.request_tag.productContentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_productContentList_RequestBeforeCmdcInit()
{
    SYSTEM_STATUS                                                       lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                      clientHandle = -1;
    CMDC_API_Content_Request_t      request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_productContentList_RequestBeforeCmdcInit"));

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, productContentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Product content list Request without initialization is passed"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_productContentList_RequestBeforeServerLocSet()
{
    SYSTEM_STATUS                           lStatus = CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle          clientHandle = -1;
    CMDC_API_Content_Request_t      request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_productContentList_RequestBeforeServerLocSet"));

    lStatus = CMDC_API_Init();
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Init success"));

    lStatus = CMDC_RegisterClientComponent((uint8_t *)CMDC_TEST_COMPONENT_NAME, &clientHandle, 0U, NULL);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_RegisterClientComponent success"));

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, productContentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Product content list Request without server location is passed"));

    lStatus = CMDC_API_Terminate();
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL (lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("CMDC_API_Terminate success"));

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_productContentList_SetNoRequestType()
{
    SYSTEM_STATUS                                                       lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                      clientHandle = 0;
    CMDC_API_Content_Request_t     request = {0};

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_productContentList_SetNoRequestType"));

    test_init_all(&clientHandle, NULL, "1234", "101");

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, productContentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_INVALID_PARAMETER)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_INVALID_PARAMETER);
    CMDC_TEST_DEBUG(("Giving Product content list Request without request type is passed"));

    test_cmdc_free_product_content_list_request(&request.request_tag.productContentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_productContentList_SetIllegalProfileID()
{
    SYSTEM_STATUS                     lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle        clientHandle = 0;
    CMDC_API_Content_Request_t        request = {0};
    SYSTEMLANG_ISO639                 default_lang;
    uint32_t                                                    lProfileId = 1234;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_productContentList_SetIllegalProfileID"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_product_content_list_mandatory_params("test_cmdc_request_productContentList_SetIllegalProfileID",
                                                                                    &request, default_lang);

    if (request.request_tag.productContentList.profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(request.request_tag.productContentList.profileId);
        request.request_tag.productContentList.profileId = SYSTEMSTRING_NULL_HANDLE;
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, productContentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Product content list Request with NULL profile ID"));

    request.request_tag.productContentList.profileId = &lProfileId;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, productContentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Product content list Request with Illegal profile ID"));

    request.request_tag.productContentList.profileId = SYSTEMSTRING_NULL_HANDLE;

    test_cmdc_free_product_content_list_request(&request.request_tag.productContentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_productContentList_SetIllegalProductId()
{
    SYSTEM_STATUS                                       lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle              clientHandle = 0;
    CMDC_API_Content_Request_t              request = {0};
    SYSTEMLANG_ISO639                               default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_productContentList_SetIllegalProductId"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_product_content_list_mandatory_params("test_cmdc_request_productContentList_SetIllegalProductId",
                                                                                        &request, default_lang);

    if (request.request_tag.productContentList.productId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        SYSTEMLOCATOR_Delete(request.request_tag.productContentList.productId);
        request.request_tag.productContentList.productId = SYSTEMLOCATOR_NULL_HANDLE;
    }

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, productContentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Product content list Request with NULL Product ID"));

    request.request_tag.productContentList.productId = 12345;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, productContentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_FAILED)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_FAILED);
    CMDC_TEST_DEBUG(("Giving Product content list Request with Illegal Product ID"));

    request.request_tag.productContentList.productId = SYSTEMLOCATOR_NULL_HANDLE;

    test_cmdc_free_product_content_list_request(&request.request_tag.productContentList);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_productContentList_SetIllegalLang()
{
    SYSTEM_STATUS                                       lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle              clientHandle = 0;
    CMDC_API_Content_Request_t              request = {0};
    SYSTEMLANG_ISO639                               default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_productContentList_SetIllegalLang"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_product_content_list_mandatory_params("test_cmdc_request_productContentList_SetIllegalLang",
                                                                                        &request, default_lang);

    request.request_tag.productContentList.lang = 0x001E;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, productContentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Product content list Request with Illegal language"));

    test_cmdc_free_product_content_list_request(&request.request_tag.productContentList);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_productContentList_SetNoLang()
{
    SYSTEM_STATUS                                       lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle              clientHandle = 0;
    CMDC_API_Content_Request_t              request = {0};
    SYSTEMLANG_ISO639                               default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_productContentList_SetIllegalLang"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_product_content_list_mandatory_params("test_cmdc_request_productContentList_SetIllegalLang",
                                                                                        &request, default_lang);


    request.request_tag.productContentList.lang = SYSTEMLANG_NONE;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, productContentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Product content list Request with SYSTEMLANG_NONE"));

    test_cmdc_free_product_content_list_request(&request.request_tag.productContentList);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


static void test_cmdc_request_productContentList_SetIllegalContentSize()
{
    SYSTEM_STATUS                                       lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle              clientHandle = 0;
    CMDC_API_Content_Request_t              request = {0};
    SYSTEMLANG_ISO639                               default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_productContentList_SetIllegalContentSize"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_product_content_list_mandatory_params("test_cmdc_request_productContentList_SetIllegalContentSize",
                                                                                        &request, default_lang);


    request.request_tag.productContentList.contentSize = CMDC_API_CONTENT_SIZE_UNDEF;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, productContentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Product content list Request with Illegal content size"));

    test_cmdc_free_product_content_list_request(&request.request_tag.productContentList);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_productContentList_SetStandardContentSize()
{
    SYSTEM_STATUS                                       lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle              clientHandle = 0;
    CMDC_API_Content_Request_t              request = {0};
    SYSTEMLANG_ISO639                               default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_productContentList_SetStandardContentSize"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_product_content_list_mandatory_params("test_cmdc_request_productContentList_SetStandardContentSize",
                                                                                        &request, default_lang);


    request.request_tag.productContentList.contentSize = CMDC_API_CONTENT_SIZE_STANDARD;
    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, productContentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Product content list Request with Content size standard"));

    test_cmdc_free_product_content_list_request(&request.request_tag.productContentList);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}

static void test_cmdc_request_productContentList_Success()
{
    SYSTEM_STATUS                                                               lStatus =CMDC_API_STATUS_OK;
    CMDC_ClientRegister_Handle                                          clientHandle = 0;
    CMDC_API_Content_Request_t         request = {0};
    SYSTEMLANG_ISO639                                                       default_lang;

    CMDC_TEST_DECLARE_FUNC(("test_cmdc_request_productContentList_Success"));

    test_init_all(&clientHandle, &default_lang, "1234", "101");
    test_cmdc_set_product_content_list_mandatory_params("test_cmdc_request_productContentList_Success",
                                                                                        &request, default_lang);

    lStatus = CMDC_API_Content_Request(&g_request_handle, clientHandle, productContentListResponseListenerCb, &request, 0);
    CMDC_TEST_DEBUG(("Assert is %s OK, status = 0x%X",(lStatus==CMDC_API_STATUS_OK)?"":"NOT", lStatus));
    CU_ASSERT_EQUAL(lStatus, CMDC_API_STATUS_OK);
    CMDC_TEST_DEBUG(("Giving Product content list Request with valid parameters - Success"));

    test_cmdc_free_product_content_list_request(&request.request_tag.productContentList);

    test_cmdc_sem_lock(0);
    test_destroy_all(clientHandle);

    CMDC_TEST_FUNC_EXIT (0);
}


const char *gproductContentListTestCaseNames[] =
{
        "REQ WITH ILLEGAL PARAMS",                                              /*1*/
        "REQ WITH BEFORE CMDC INIT",                                            /*2*/
        "REQ WITH BEFORE SERVER LOC SET",                                   /*3*/
        "REQ WITH NO REQUEST TYPE",                                             /*4*/
        "REQ WITH ILLEGAL PROFILEID",                                       /*5*/
        "REQ WITH ILLEGAL ProductId",                                       /*6*/
        "REQ WITH ILLEGAL LANG",                                                    /*7*/
        "REQ WITH NO LANG",                                                             /*8*/
        "REQ WITH ILLEGAL CONTENTSIZE",                                     /*9*/
        "REQ WITH STANDARD CONTENT SIZE",                               /*10*/
        "REQ WITH VALID PARAMS SUCCESS"                                     /*11*/
};

const CU_TestFunc gproductContentListTestsArr[] =
{
    test_cmdc_request_productContentList_Send_illegal_Params,                                       /*1*/
    test_cmdc_request_productContentList_RequestBeforeCmdcInit,                                 /*2*/
    test_cmdc_request_productContentList_RequestBeforeServerLocSet,                         /*3*/
    test_cmdc_request_productContentList_SetNoRequestType,                                          /*4*/
    test_cmdc_request_productContentList_SetIllegalProfileID,                                   /*5*/
    test_cmdc_request_productContentList_SetIllegalProductId,                                   /*6*/
    test_cmdc_request_productContentList_SetIllegalLang,                                                /*7*/
    test_cmdc_request_productContentList_SetNoLang,                                                         /*8*/
    test_cmdc_request_productContentList_SetIllegalContentSize,                                 /*9*/
    test_cmdc_request_productContentList_SetStandardContentSize,                                /*10*/
    test_cmdc_request_productContentList_Success                                                                /*11*/
};


CU_ErrorCode test_cmdc_add_test_suite_product_content_list(CU_pSuite pSuite)
{
    uint16_t lCount;
    uint16_t lMax;
    CMDC_TEST_DECLARE_FUNC(("test_cmdc_add_test_suite_product_content_list"));

    lMax = sizeof(gproductContentListTestCaseNames)/sizeof(uint8_t *);
    CMDC_TEST_DEBUG(("lmax = %d", lMax));
    for(lCount = 0U; lCount < lMax; lCount++)
    {
        if (NULL == CU_add_test (pSuite, gproductContentListTestCaseNames[lCount], gproductContentListTestsArr[lCount]))
        {
            CU_cleanup_registry ();
            return CU_get_error ();
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
    return CUE_SUCCESS;
}



