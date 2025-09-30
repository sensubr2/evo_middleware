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

#include <string.h>
#include <strings.h>
#include <stdint.h>

#include "parser_api.h"
#include "cmdc_internal.h"
#include "cmdc_request.h"
#include "cmdc_resources.h"
#include "cmdc_response.h"

extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;
extern char *gFacetStrings[];

#define MAX_AUDIO_TYPE                  7U
#define MAX_AUDIO_TYPE_STRING_SIZE      sizeof("dolby prologic")
const uint8_t audioTypeString[MAX_AUDIO_TYPE][MAX_AUDIO_TYPE_STRING_SIZE] =
{
    "no sound",
    "mono",
    "stereo",
    "surround",
    "dolby digital",
    "dolby prologic",
    "movie theatre"
};

#define MAX_ASPECT_RATIO                2U
#define MAX_ASPECT_RATIO_STRING_SIZE    sizeof("16:9")
const uint8_t aspectRatioString[MAX_ASPECT_RATIO][MAX_ASPECT_RATIO_STRING_SIZE] =
{
    "4:3",
    "16:9"
};

#define MAX_CONTENT_VIDEO_FORMAT_TYPE           3U
#define MAX_CONTENT_VIDEO_FORMAT_STRING_SIZE    sizeof("sd")
const uint8_t contentVideoFormatTypeString[MAX_CONTENT_VIDEO_FORMAT_TYPE][MAX_CONTENT_VIDEO_FORMAT_STRING_SIZE] =
{
    "sd",
    "hd",
    "3d"
};

#define MAX_COPY_PROTECTION                 4U
#define MAX_COPY_PROTECTION_STRING_SIZE     sizeof("copy no more")
const uint8_t copyProtectionString[MAX_COPY_PROTECTION][MAX_COPY_PROTECTION_STRING_SIZE] =
{
    "copy freely",
    "copy no more",
    "copy once",
    "copy never"
};

#define MAX_CONTENT_GROUP_TYPE          3U
#define MAX_CONTENT_GROUP_STRING_SIZE   sizeof("presentation")
const uint8_t contentGroupTypeString[MAX_CONTENT_GROUP_TYPE][MAX_CONTENT_GROUP_STRING_SIZE] =
{
    "show",
    "series",
    "presentation"
};

#define MAX_CONTENT_TYPE                3U
#define MAX_CONTENT_TYPE_STRING_SIZE    sizeof("collapsedInstance")
const uint8_t contentTypeString[MAX_CONTENT_TYPE][MAX_CONTENT_TYPE_STRING_SIZE] =
{
    "instance",
    "group",
    "collapsedInstance"
};

#define MAX_CONTENT_SOURCE_TYPE         3U
#define MAX_CONTENT_SOURCE_STRING_SIZE  sizeof("widget")
const uint8_t contentSourceTypeString[MAX_CONTENT_SOURCE_TYPE][MAX_CONTENT_SOURCE_STRING_SIZE] =
{
    "vod",
    "ltv",
    "widget"
};

#define MAX_MEDIA_TYPE                  6U
#define MAX_MEDIA_TYPE_STRING_SIZE      sizeof("thumbnail")
const uint8_t mediaTypeString[MAX_MEDIA_TYPE][MAX_MEDIA_TYPE_STRING_SIZE] =
{
    "poster",
    "33.1",
    "boxCover",
    "thumbnail",
    "logo",
    "10.2"
};

#define MAX_CREDIT_TYPE                  2U
#define MAX_CREDIT_TYPE_STRING_SIZE      sizeof("DIRECTOR")
const uint8_t creditTypeString[MAX_CREDIT_TYPE][MAX_CREDIT_TYPE_STRING_SIZE] =
{
    "ACTOR",
    "DIRECTOR"
};

#define MAX_PRODUCT_TYPE                3U
#define MAX_PRODUCT_TYPE_STRING_SIZE    sizeof("transactional")
const uint8_t productTypeString[MAX_PRODUCT_TYPE][MAX_PRODUCT_TYPE_STRING_SIZE] =
{
    "free",
    "subscription",
    "transactional"
};

#define MAX_SORT_TYPE                   4U
#define MAX_SORT_TYPE_STRING_SIZE       sizeof("broadcastDateTime")
const uint8_t sortTypeString[MAX_SORT_TYPE][MAX_SORT_TYPE_STRING_SIZE] =
{
    "alpha",
    "broadcastDateTime",
    "relevancy",
    "seq"
};

#define MAX_ROOT_TYPE                   2U
#define MAX_ROOT_TYPE_STRING_SIZE       sizeof("popular")
const uint8_t rootTypeString[MAX_ROOT_TYPE][MAX_ROOT_TYPE_STRING_SIZE] =
{
    "store",
    "popular"
};

#define MAX_DIRECTION                   2U
#define MAX_DIRECTION_STRING_SIZE       sizeof("backward")
const uint8_t directionString[MAX_DIRECTION][MAX_DIRECTION_STRING_SIZE] =
{
    "forward",
    "backward"
};


#define SERVICE_RESTART_DURATION 90U /* restart window duration in minutes */


/**
 * service-list response fields
 */
#define SERVICE_FIELD_ID                    "id"
#define SERVICE_FIELD_NAME                  "name"
#define SERVICE_FIELD_DESCRIPTION           "description"
#define SERVICE_FIELD_PROVIDER              "provider"
#define SERVICE_FIELD_LOGICALCHANNELNUMBER  "logicalChannelNumber"
#define SERVICE_FIELD_DVBTRIPLET            "channel"
#define SERVICE_FIELD_RUNNINGSTATUS         "runningStatus"
#define SERVICE_FIELD_DRMPROTECTED          "drmProtected"
#define SERVICE_FIELD_SCHEDULEAVAILABLE     "scheduleAvailable"
#define SERVICE_FIELD_NOWNEXTAVAILABLE      "nowNextAvailable"
#define SERVICE_FIELD_HIDDEN                "hidden"
#define SERVICE_FIELD_RECORDCONTROL         "recordControl"
#define SERVICE_FIELD_REPLAYCONTROL         "replayControl"
#define SERVICE_FIELD_TYPE                  "type"
#define SERVICE_FIELD_MEDIA                 "media"
#define SERVICE_FIELD_GENRES                "genres"
#define SERVICE_FIELD_ABRNDSDELIVERY        "abrNdsDelivery "
#define SERVICE_FIELD_URI                   "uri"
#define SERVICE_FIELD_LOCATOR               "locator"


static SYSTEMLOCATOR_Type g_locatorType = SYSTEMLOCATOR_TYPE_INVALID;

static void setLocatorType(void *object);

void initDetailedContent(CMDC_API_Detailed_Content_t *detailedContent)
{
    if (detailedContent != NULL)
    {
        detailedContent->hdcp                   = CMDC_API_BOOLEAN_TRUE;
        detailedContent->synopsis               = SYSTEMSTRING_NULL_HANDLE;
        detailedContent->starRating             = CMDC_API_CONTENT_STAR_RATING_NOT_SET;
        detailedContent->audioType              = CMDC_API_AUDIO_TYPE_UNDEF;
        detailedContent->macrovision            = CMDC_API_BOOLEAN_TRUE;
        detailedContent->aspectRatio            = CMDC_API_ASPECT_RATIO_UNDEF;
        detailedContent->videoFormat            = CMDC_API_CONTENT_VIDEO_FORMAT_UNDEF;
        detailedContent->broadcaster            = SYSTEMSTRING_NULL_HANDLE;
        detailedContent->endAvailability        = CMDC_API_CONTENT_END_AVAILABILITY_INVALID;
        detailedContent->copyProtection         = CMDC_API_COPY_PROTECTION_TYPE_UNDEF;
        detailedContent->productionYear         = -1;
        detailedContent->num_of_audio_langs     = 0U;
        detailedContent->audioLangList          = NULL;
        detailedContent->audioDescription       = CMDC_API_BOOLEAN_FALSE;
        detailedContent->num_of_subtitle_langs  = 0U;
        detailedContent->subtitleLangList       = NULL;
        detailedContent->productionLocation     = SYSTEMSTRING_NULL_HANDLE;
        detailedContent->num_of_credits         = 0U;
        detailedContent->credits                = NULL;
        detailedContent->classificationList.num_of_classifications = 0U;
        detailedContent->classificationList.classifications = NULL;
        detailedContent->marketingMessage       = SYSTEMSTRING_NULL_HANDLE;
        detailedContent->relatedMaterialList.num_of_media = 0U;
        detailedContent->relatedMaterialList.media = NULL;
        detailedContent->shortSynopsis          = SYSTEMSTRING_NULL_HANDLE;
        detailedContent->longSynopsis           = SYSTEMSTRING_NULL_HANDLE;
        detailedContent->webKeyList.num_of_webKey = 0U;
        detailedContent->webKeyList.webKey_list = NULL;
        detailedContent->num_of_keywords        = 0U;
        detailedContent->keywordList            = SYSTEMSTRING_NULL_HANDLE;
        detailedContent->num_of_awards          = 0U;
        detailedContent->awardList              = SYSTEMSTRING_NULL_HANDLE;
        detailedContent->num_of_critic_reviews  = 0U;
        detailedContent->criticReviewList       = SYSTEMSTRING_NULL_HANDLE;
        detailedContent->isCatchup              = CMDC_API_BOOLEAN_UNDEF;
        detailedContent->parentDetailedContent  = NULL;
    }
}

void initContent(CMDC_API_Content_t *content)
{
    if (content != NULL)
    {
        content->uri                = SYSTEMSTRING_NULL_HANDLE;
        content->title              = SYSTEMSTRING_NULL_HANDLE;
        content->score              = 0;
        content->genre              = SYSTEMSTRING_NULL_HANDLE;
        content->userNibbles[0]     = 0U;
        content->userNibbles[1]     = 0U;
        content->locator            = SYSTEMSTRING_NULL_HANDLE;
        content->seriesId           = CMDC_API_CONTENT_SERIES_ID_NOT_SET;
        content->channel            = SYSTEMLOCATOR_NULL_HANDLE;
        content->duration           = CMDC_API_CONTENT_DURATION_INVALID;
        content->mixSource          = CMDC_API_BOOLEAN_FALSE;
        content->groupType          = CMDC_API_CONTENT_GROUP_TYPE_UNDEF;
        content->episodeTitle       = SYSTEMSTRING_NULL_HANDLE;
        content->seasonNumber       = CMDC_API_CONTENT_SEASON_NUMBER_INVALID;
        content->episodeNumber      = CMDC_API_CONTENT_EPISODE_NUMBER_INVALID;
        content->mixContentId       = CMDC_API_BOOLEAN_FALSE;
        content->channelLogoURL     = SYSTEMSTRING_NULL_HANDLE;
        content->numOfMembers       = -1;
        content->collapsingLocator  = SYSTEMSTRING_NULL_HANDLE;
        content->broadcastDateTime  = CMDC_API_BROADCAST_DATE_TIME_INVALID;
        content->broadcasterLogoURL = SYSTEMSTRING_NULL_HANDLE;
        content->parentGroupId      = SYSTEMLOCATOR_NULL_HANDLE;
        initDefaultProduct(&content->defaultProduct);
        content->num_of_products    = 0U;
        content->products           = NULL;
        content->groupCategory      = CMDC_API_CONTENT_GROUP_CATEGORY_UNDEF;
        content->seriesExpiryTime   = 0U;
        content->nds_drm_flgs       = NULL;
    }
}

void initBasicContent(CMDC_API_Basic_Content_t *basicContent)
{
    if (basicContent != NULL)
    {
        basicContent->id              = SYSTEMLOCATOR_NULL_HANDLE;
        basicContent->idExpiry        = 0;
        basicContent->type            = CMDC_API_CONTENT_TYPE_UNDEF;
        basicContent->adult           = CMDC_API_BOOLEAN_FALSE;
        basicContent->source          = CMDC_API_CONTENT_SOURCE_UNDEF;
        basicContent->instanceId      = SYSTEMLOCATOR_NULL_HANDLE;
        basicContent->parentalRating  = CMDC_API_PARENTAL_RATING_INVALID;
        basicContent->num_of_media    = 0U;
        basicContent->media           = NULL;
    }
}

void initCredit(CMDC_API_Credit_t *credit)
{
    if (credit != NULL)
    {
        credit->creditClassification    = CMDC_API_CREDIT_TYPE_UNDEF;
        credit->personTitle             = SYSTEMSTRING_NULL_HANDLE;
        credit->personGivenName         = SYSTEMSTRING_NULL_HANDLE;
        credit->personFamilyName        = SYSTEMSTRING_NULL_HANDLE;
        credit->organisationName        = SYSTEMSTRING_NULL_HANDLE;
        credit->creditMediaList.num_of_media = 0U;
        credit->creditMediaList.media  = NULL;
    }
}

void initWebKey(CMDC_API_WebKey_t *webkey)
{
    if (NULL != webkey)
    {
        webkey->key = SYSTEMSTRING_NULL_HANDLE;
        webkey->sourceName = SYSTEMSTRING_NULL_HANDLE;
        webkey->sourceLogo = SYSTEMSTRING_NULL_HANDLE;
        webkey->sourceHomePage = SYSTEMSTRING_NULL_HANDLE;
        webkey->uri = SYSTEMSTRING_NULL_HANDLE;
    }
    return;
}

void initMedia(CMDC_API_Media_t *media)
{
    if (media != NULL)
    {
        media->mediaUri     = SYSTEMSTRING_NULL_HANDLE;
        media->trailer      = SYSTEMLOCATOR_NULL_HANDLE;
        media->mediaType    = CMDC_API_MEDIA_TYPE_UNDEF;
        media->promoText    = SYSTEMSTRING_NULL_HANDLE;
        media->mimeType     = SYSTEMSTRING_NULL_HANDLE;
    }
}

void initDefaultProduct(CMDC_API_Default_Product_t *defaultProduct)
{
    if (defaultProduct != NULL)
    {
        initProduct(&defaultProduct->product);
        initProposal(&defaultProduct->proposal);
    }
}

void initProduct(CMDC_API_Product_t *product)
{
    if (product != NULL)
    {
        product->id                 = SYSTEMLOCATOR_NULL_HANDLE;
        product->type               = CMDC_API_PRODUCT_TYPE_UNDEF;
        product->price              = CMDC_API_PRICE_NOT_SET;
        product->name               = SYSTEMSTRING_NULL_HANDLE;
        product->isDefaultProduct   = CMDC_API_BOOLEAN_FALSE;
        product->entitled           = CMDC_API_BOOLEAN_FALSE;
        product->description        = SYSTEMSTRING_NULL_HANDLE;
        product->rentalDuration     = CMDC_API_RENTAL_DURATION_NOT_SET;
        product->entitlementEnd     = CMDC_API_PRODUCT_ENTITLEMENT_END_INVALID;
        product->currencySymbol     = SYSTEMSTRING_NULL_HANDLE;
        product->num_of_media       = 0U;
        product->media              = NULL;
    }
}

void initProposalCondition(CMDC_API_Proposal_Condition_t *proposalCondition)
{
    if (proposalCondition != NULL)
    {
        proposalCondition->propConditionType                         = CMDC_API_PROPOSAL_CONDITION_TYPE_UNDEF;
        proposalCondition->propConditionInstance.bundlePropCondition = NULL;
    }
}

void initBundleProposalCondition(CMDC_API_Bundle_Proposal_Condition_t *bundleProposalCondition)
{
    if (bundleProposalCondition != NULL)
    {
        bundleProposalCondition->bundlePrice        = -1;
        bundleProposalCondition->bundleProductId    = SYSTEMLOCATOR_NULL_HANDLE;
        bundleProposalCondition->bundleDescription  = SYSTEMSTRING_NULL_HANDLE;
        bundleProposalCondition->currencySymbol     = SYSTEMSTRING_NULL_HANDLE;
    }
}

void initProposal(CMDC_API_Proposal_t *proposal)
{
    if (proposal != NULL)
    {
        proposal->id                    = SYSTEMLOCATOR_NULL_HANDLE;
        proposal->name                  = SYSTEMSTRING_NULL_HANDLE;
        proposal->isDefault             = CMDC_API_BOOLEAN_FALSE;
        proposal->finalPrice            = CMDC_API_PROPASAL_FINAL_PRICE_NOT_SET;
        proposal->graphicUrl            = SYSTEMSTRING_NULL_HANDLE;
        proposal->priceDescription      = SYSTEMSTRING_NULL_HANDLE;
        proposal->discountAmount        = CMDC_API_PROPASAL_DISCOUNT_AMOUNT_NOT_SET;
        proposal->discountPercentage    = CMDC_API_PROPASAL_DISCOUNT_PERCENTAGE_NOT_SET;
        proposal->currencySymbol        = SYSTEMSTRING_NULL_HANDLE;
        initProposalCondition(&proposal->proposalCondition);
        proposal->numOfTriggerElements  = 0U;
        proposal->triggers              = NULL;
    }
}
void initDetailedProduct(CMDC_API_Detailed_Product_t *detailedProduct)
{
    if (detailedProduct != NULL)
    {
        initProduct(&detailedProduct->product);
        detailedProduct->num_of_proposals   = 0U;
        detailedProduct->proposals          = NULL;
    }
}

void initNdsDrmFlags(CMDC_API_NdsDrmFlags_t *flags)
{
    if(NULL != flags)
    {
        flags->isIppv           = CMDC_API_BOOLEAN_UNDEF;
        flags->isOppv           = CMDC_API_BOOLEAN_UNDEF;
        flags->isSubscription   = CMDC_API_BOOLEAN_UNDEF;
        flags->isDrmFree        = CMDC_API_BOOLEAN_UNDEF;
        flags->hasFecm          = CMDC_API_BOOLEAN_UNDEF;
        flags->price            = 0;
        flags->currencySymbol   = SYSTEMSTRING_NULL_HANDLE;
    }
    return;
}

void initTrigger(CMDC_API_Trigger_t *trigger)
{
    if (trigger != NULL)
    {
        trigger->name       = SYSTEMSTRING_NULL_HANDLE;
        trigger->threshold  = CMDC_API_BOOLEAN_FALSE;
    }
}

void initExpandedClassification(CMDC_API_Expanded_Classification_t *expandedClassification)
{
    if (expandedClassification != NULL)
    {
        initClassification(&expandedClassification->classification);
        expandedClassification->num_of_expanded_classifications = 0U;
        expandedClassification->expanded_classifications        = NULL;
    }
}

void initClassification(CMDC_API_Classification_t *classification)
{
    if (classification != NULL)
    {
        classification->id                      = SYSTEMLOCATOR_NULL_HANDLE;
        classification->type                    = CMDC_API_CLASSIFCATION_TYPE_UNDEF;
        classification->sort                    = CMDC_API_SORT_TYPE_UNDEF;
        classification->sortDirection           = CMDC_API_DIRECTION_UNDEF;
        classification->num_of_filters          = 0U;
        classification->filters                 = NULL;
        classification->rootType                = CMDC_API_CLASSIFICATION_ROOT_TYPE_UNDEF;
        classification->name                    = SYSTEMSTRING_NULL_HANDLE;
        classification->num_of_barker_channels  = 0U;
        classification->barkerChannelList       = NULL;
        classification->numOfContents           = 0U;
        classification->description             = SYSTEMSTRING_NULL_HANDLE;
        classification->parentalRating          = CMDC_API_PARENTAL_RATING_INVALID;
        classification->parentClassificationId  = SYSTEMLOCATOR_NULL_HANDLE;
        classification->num_of_media            = 0U;
        classification->media                   = NULL;
        classification->leaf                    = CMDC_API_BOOLEAN_FALSE;
        classification->adult                   = CMDC_API_BOOLEAN_FALSE;
        classification->hidden                  = CMDC_API_BOOLEAN_FALSE;
        classification->isDefault               = CMDC_API_BOOLEAN_FALSE;
    }
}

void initFilter(CMDC_API_Classification_Filter_t *filter)
{
    if(filter != NULL)
    {
        filter->displayName                               = SYSTEMSTRING_NULL_HANDLE;
        filter->queryParameter.queryParamType             = CMDC_API_QUERY_PARAM_TYPE_UNDEF;
        filter->queryParameter.queryParam.facet.facetType = CMDC_API_CONTENT_FACET_UNDEF;
    }
}


void initAbrNdsDeliveryObject(CMDC_API_AbrNdsDelivery_t *abrNdsDelivery)
{
    abrNdsDelivery->uri = SYSTEMSTRING_NULL_HANDLE;
    abrNdsDelivery->restartType = CMDC_API_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_UNDEF;
    abrNdsDelivery->restartWindow = 0U;

    return;
}


void initServiceGenre(CMDC_API_ServiceGenre_t *serviceGenre)
{
    serviceGenre->id = 0U;
    serviceGenre->type = SYSTEMSTRING_NULL_HANDLE;

    return;
}


void initService(CMDC_API_Service_t *service)
{
    service->id = SYSTEMSTRING_NULL_HANDLE;
    service->name = SYSTEMSTRING_NULL_HANDLE;
    service->description = SYSTEMSTRING_NULL_HANDLE;
    service->serviceProvider = SYSTEMSTRING_NULL_HANDLE;
    service->logicalChannelNumber = 0U;
    service->dvbTriplet = SYSTEMLOCATOR_NULL_HANDLE;
    service->uri = SYSTEMSTRING_NULL_HANDLE;
    service->runningStatus = CMDC_API_BOOLEAN_TRUE;
    service->drmProtected = CMDC_API_BOOLEAN_TRUE;
    service->scheduleAvailale = CMDC_API_BOOLEAN_TRUE;
    service->nowNextAvailale = CMDC_API_BOOLEAN_TRUE;
    service->hidden = CMDC_API_BOOLEAN_FALSE;
    service->recordControl = CMDC_API_SERVICE_RECORD_CONTROL_ALL;
    service->replayControl = CMDC_API_SERVICE_REPLAY_CONTROL_STARTBOTH;
    service->serviceType = SYSTEMSTRING_NULL_HANDLE;
    service->mediaList.num_of_media = 0U;
    service->mediaList.media = NULL;
    service->genresList.numServiceGenre = 0U;
    service->genresList.serviceGenres = NULL;
    service->abrNdsDeliveryList.numAbrNdsDelivery = 0U;
    service->abrNdsDeliveryList.delivery = NULL;
    service->locator = SYSTEMSTRING_NULL_HANDLE;

    return;
}


void initServiceSchedule(CMDC_API_Service_Schedule_t *serviceSchedule)
{
    serviceSchedule->numOfContent = 0U;
    serviceSchedule->detailedContent = NULL;
    serviceSchedule->gridLocator = SYSTEMSTRING_NULL_HANDLE;

    return;
}


void initTimeOffsetObject(CMDC_API_Time_Offset_Info *ptrTimeOffset)
{
    ptrTimeOffset->countryCode.country[0] = 0U;
    ptrTimeOffset->countryCode.country[1] = 0U;
    ptrTimeOffset->countryCode.country[2] = 0U;
    ptrTimeOffset->region = 0U;
    ptrTimeOffset->localTimeOffset = 0;
    ptrTimeOffset->timeOfChange = 0U;

    return;
}


void setLocatorType(void *object)
{
    uint8_t                         *lStr   = NULL;
    CMDC_API_Content_Source_Type_t  lSource = CMDC_API_CONTENT_SOURCE_UNDEF;
    uint16_t                        lCount;

    CMDC_FN_ENTRY("setLocatorType");

    /* Get "source" */
    lStr = (uint8_t *)extractString(object, "source");
    if (lStr)
    {
        for (lCount = 0U; lCount < MAX_CONTENT_SOURCE_TYPE; lCount++)
        {
            if (strcmp((char *)lStr, (char *)contentSourceTypeString[lCount]) == 0)
            {
                lSource = (CMDC_API_Content_Source_Type_t)lCount;
                break;
            }
        }

        if(lSource == CMDC_API_CONTENT_SOURCE_VOD)
        {
            g_locatorType = SYSTEMLOCATOR_TYPE_VOD_ASSET;
        }
        else if(lSource == CMDC_API_CONTENT_SOURCE_LTV)
        {
            g_locatorType = SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE;
        }
        else
        {
            CMDC_LOG_ERROR(("setLocatorType failed"));
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"source\" property not present"));
    }

    CMDC_FN_EXIT(0);
}

SYSTEM_STATUS decode_Detailed_Content_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Detailed_Content_t *detailedContent)
{
    SYSTEM_STATUS           lStatus         = CMDC_API_STATUS_OK;
    uint32_t                lArraySize      = 0U, i = 0U;
    void                    *lArray         = NULL, *lObject = NULL;
    uint8_t                 *lStr           = NULL;
    CMDC_API_Credit_t       *lCredit        = NULL;
    parserBool_t            lParserBool     = PB_BOOL_UNDEF;
    uint8_t                 lUInt           = 0U;
    xint64_t                lLLInt          = 0;
    int32_t                 lInt            = -1;
    CMDC_API_WebKey_t       *lwebKey        = NULL;

    CMDC_FN_ENTRY("decode_Detailed_Content_Object");

    /* Initialize "detailedContent" */
    initDetailedContent(detailedContent);

    /* Decode "content" */
    if (decode_Content_Object(object, lang, locatorType, &detailedContent->content) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("decode_Content_Object failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {
        /* Get "hdcp" */
        lParserBool = extractBoolean(object, "hdcp");
        if (lParserBool == PB_TRUE)
        {
            detailedContent->hdcp = CMDC_API_BOOLEAN_TRUE;
        }
        else if (lParserBool == PB_FALSE)
        {
            detailedContent->hdcp = CMDC_API_BOOLEAN_FALSE;
        }
        else
        {
            CMDC_LOG_INFO(("\"hdcp\" property not present"));
        }

        /* Get "synopsis" */
        lStr = (uint8_t *)extractString(object, "synopsis");
        if (lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &detailedContent->synopsis) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"synopsis\" property not present"));
        }

        /* Get "short-synopsis" */
        lStr = (uint8_t *)extractString(object, "shortSynopsis");
        if(lStr)
        {
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &detailedContent->shortSynopsis) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"shortSynopsis\" property not present"));
        }

        /* Get "long-synopsis" */
        lStr = (uint8_t *)extractString(object, "longSynopsis");
        if(lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &detailedContent->longSynopsis) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"longSynopsis\" property not present"));
        }

        /* Get "starRating" */
        lUInt = (uint8_t)extractInteger(object, "starRating");
        if ((lUInt >= 1U) && (lUInt <= 5U))
        {
            detailedContent->starRating = lUInt;
        }
        else
        {
            CMDC_LOG_INFO(("\"starRating\" property not present"));
        }

        /* Get "audioType" */
        lStr = (uint8_t *)extractString(object, "audioType");
        if (lStr)
        {
            for (i = 0U; i < MAX_AUDIO_TYPE; i++)
            {
                if (strcmp((char *)lStr, (char *)audioTypeString[i]) == 0)
                {
                    detailedContent->audioType = (CMDC_API_Audio_Type_t)i;
                    break;
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"audioType\" property not present"));
        }

        /* Get "macrovision" */
        lParserBool = extractBoolean(object, "macrovision");
        if (lParserBool == PB_TRUE)
        {
            detailedContent->macrovision = CMDC_API_BOOLEAN_TRUE;
        }
        else if (lParserBool == PB_FALSE)
        {
            detailedContent->macrovision = CMDC_API_BOOLEAN_FALSE;
        }
        else
        {
            CMDC_LOG_INFO(("\"macrovision\" property not present"));
        }

        /* Get "aspectRatio" */
        lStr = (uint8_t *)extractString(object, "aspectRatio");
        if (lStr)
        {
            for (i = 0U; i < MAX_ASPECT_RATIO; i++)
            {
                if (strcmp((char *)lStr, (char *)aspectRatioString[i]) == 0)
                {
                    detailedContent->aspectRatio = (CMDC_API_Aspect_Ratio_t)i;
                    break;
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"aspectRatio\" property not present"));
        }

        /* Get "videoFormat" */
        lStr = (uint8_t *)extractString(object, "videoFormat");
        if (lStr)
        {
            for (i = 0U; i < MAX_CONTENT_VIDEO_FORMAT_TYPE; i++)
            {
                if (strcmp((char *)lStr, (char *)contentVideoFormatTypeString[i]) == 0)
                {
                    detailedContent->videoFormat = (CMDC_API_Content_Video_Format_Type_t)i;
                    break;
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"videoFormat\" property not present"));
        }

        /* Get "broadcaster" */
        lStr = (uint8_t *)extractString(object, "broadcaster");
        if (lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) ,SYSTEMSTRING_ENCODING_UTF8, lang, true, &detailedContent->broadcaster) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"broadcaster\" property not present"));
        }

        /* Get "endAvailability" */
        lLLInt = extractDouble(object, "endAvailability");
        if ((-1) != lLLInt)
        {
            lLLInt /= 1000;
            detailedContent->endAvailability = (SYSTEMTIME_TIMEDATE)lLLInt;
        }
        else
        {
            CMDC_LOG_INFO(("\"endAvailability\" property not present"));
        }

        /* Get "copyProtection" */
        lStr = (uint8_t *)extractString(object, "copyProtection");
        if (lStr)
        {
            for (i = 0U; i < MAX_COPY_PROTECTION; i++)
            {
                if (strcmp((char *)lStr, (char *)copyProtectionString[i]) == 0)
                {
                    detailedContent->copyProtection = (CMDC_API_Copy_Protection_Type_t)i;
                    break;
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"copyProtection\" property not present"));
        }

        /* Get "productionYear" */
        lInt = (int32_t)extractInteger(object, "productionYear");
        if (lInt >= 0)
        {
            detailedContent->productionYear = lInt;
        }
        else
        {
            CMDC_LOG_INFO(("\"productionYear\" property not present"));
        }

        /* Get "audioLanguages" */
        lArray = GetArray(object, "audioLanguages");
        lArraySize = (uint32_t)GetArraySize(lArray);
        if (lArraySize > 0U)
        {
            detailedContent->num_of_audio_langs = lArraySize;
            detailedContent->audioLangList = (SYSTEMSTRING_Handle *)CMDC_MALLOC((size_t)lArraySize * sizeof(SYSTEMSTRING_Handle));
            if (detailedContent->audioLangList == NULL)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                for (i = 0U; i < lArraySize; i++)
                {
                    /* Initialize "audioLang" */
                    detailedContent->audioLangList[i] = SYSTEMSTRING_NULL_HANDLE;

                    lObject = GetArrayItem(lArray, i);
                    if(lObject)
                    {
                        lStr = extractString(lObject, NULL);
                        if (lStr)
                        {
                            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &detailedContent->audioLangList[i]) != SYSTEMSTRING_STATUS_OK)
                            {
                                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                                lStatus = CMDC_API_STATUS_FAILED;
                            }
                        }
                        else
                        {
                            CMDC_LOG_ERROR(("NULL string; i = %d", i));
                            lStatus = CMDC_API_STATUS_FAILED;
                        }
                    }
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"audioLanguages\" property not present"));
        }

        /* Get "audioDescription" */
        lParserBool = extractBoolean(object, "audioDescription");
        if (lParserBool == PB_TRUE)
        {
            detailedContent->audioDescription = CMDC_API_BOOLEAN_TRUE;
        }
        else if (lParserBool == PB_FALSE)
        {
            detailedContent->audioDescription = CMDC_API_BOOLEAN_FALSE;
        }
        else
        {
            CMDC_LOG_INFO(("\"audioDescription\" property not present"));
        }

        /* Get "subtitleLanguages" */
        lArray = GetArray(object, "subtitleLanguages");
        lArraySize = (uint32_t)GetArraySize(lArray);
        if (lArraySize > 0U)
        {
            detailedContent->num_of_subtitle_langs = lArraySize;
            detailedContent->subtitleLangList = (SYSTEMSTRING_Handle *)CMDC_MALLOC((size_t)lArraySize * sizeof(SYSTEMSTRING_Handle));
            if (detailedContent->subtitleLangList == NULL)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                for (i = 0U; i < lArraySize; i++)
                {
                    /* Initialize "subtitleLanguages" */
                    detailedContent->subtitleLangList[i] = SYSTEMSTRING_NULL_HANDLE;

                    lObject = GetArrayItem(lArray, i);
                    if(lObject)
                    {
                        lStr = extractString(lObject, NULL);
                        if (lStr)
                        {
                            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &detailedContent->subtitleLangList[i]) != SYSTEMSTRING_STATUS_OK)
                            {
                                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                                lStatus = CMDC_API_STATUS_FAILED;
                            }
                        }
                        else
                        {
                            CMDC_LOG_ERROR(("NULL string; i = %d", i));
                            lStatus = CMDC_API_STATUS_FAILED;
                        }
                    }
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"subtitleLanguages\" property not present"));
        }

        /* Get "productionLocation" */
        lStr = (uint8_t *)extractString(object, "productionLocation");
        if (lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &detailedContent->productionLocation) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"productionLocation\" property not present"));
        }

        /* Get "credits" */
        lArray = GetArray(object, "credits");
        lArraySize = GetArraySize(lArray);
        if(lArraySize > 0U)
        {
            detailedContent->num_of_credits = lArraySize;
            detailedContent->credits = (CMDC_API_Credit_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Credit_t));
            if(NULL == detailedContent->credits)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                for(i = 0U; i < lArraySize; i++)
                {
                    lCredit = &detailedContent->credits[i];
                    lObject = GetArrayItem(lArray, i);
                    if (decode_Credit_Object(lObject, lang, lCredit) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("decode_Credit_Object failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                    }
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"credits\" property not present"));
        }

        lArray = GetArray(object, "webContent");
        lArraySize = GetArraySize(lArray);
        if(lArraySize > 0U)
        {
            detailedContent->webKeyList.num_of_webKey = lArraySize;
            detailedContent->webKeyList.webKey_list = (CMDC_API_WebKey_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_WebKey_t));

            if(NULL == detailedContent->webKeyList.webKey_list)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                for(i = 0U; i < lArraySize; i++)
                {
                    lwebKey = &detailedContent->webKeyList.webKey_list[i];
                    lObject = GetArrayItem(lArray, i);
                    if(decode_WebKey_Object(lObject, lang, lwebKey) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("decode_WebKey_Object failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                    }
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"webContent\" property not present"));
        }

        /* Get "keywords" */
        lArray = GetArray(object, "keywords");
        lArraySize = GetArraySize(lArray);
        if(lArraySize > 0U)
        {
            detailedContent->num_of_keywords = lArraySize;
            detailedContent->keywordList = (SYSTEMSTRING_Handle *)CMDC_MALLOC((size_t)lArraySize * sizeof(SYSTEMSTRING_Handle));

            if(NULL == detailedContent->keywordList)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                for(i = 0U; i < lArraySize; i++)
                {
                    /* Initialize "keyword list" */
                    detailedContent->keywordList[i] = SYSTEMSTRING_NULL_HANDLE;

                    lObject = GetArrayItem(lArray, i);
                    if(lObject)
                    {
                        lStr = extractString(lObject, NULL);
                        if(lStr)
                        {
                            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &detailedContent->keywordList[i]) != SYSTEMSTRING_STATUS_OK)
                            {
                                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                                lStatus = CMDC_API_STATUS_FAILED;
                            }
                        }
                        else
                        {
                            CMDC_LOG_ERROR(("NULL string; i = %d", i));
                            lStatus = CMDC_API_STATUS_FAILED;
                        }
                    }
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"keywords\" property not present"));
        }

        /* Get "awardsInfo" */
        lArray = GetArray(object, "awardsInfo");
        lArraySize = GetArraySize(lArray);
        if(lArraySize > 0U)
        {
            detailedContent->num_of_awards = lArraySize;
            detailedContent->awardList = (SYSTEMSTRING_Handle *)CMDC_MALLOC((size_t)lArraySize * sizeof(SYSTEMSTRING_Handle));

            if(NULL == detailedContent->awardList)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                for(i = 0U; i < lArraySize; i++)
                {
                    /* Initialize "awardsInfo list" */
                    detailedContent->awardList[i] = SYSTEMSTRING_NULL_HANDLE;

                    lObject = GetArrayItem(lArray, i);
                    if(lObject)
                    {
                        lStr = extractString(lObject, NULL);
                        if(lStr)
                        {
                            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &detailedContent->awardList[i]) != SYSTEMSTRING_STATUS_OK)
                            {
                                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                                lStatus = CMDC_API_STATUS_FAILED;
                            }
                        }
                        else
                        {
                            CMDC_LOG_ERROR(("NULL string; i = %d", i));
                            lStatus = CMDC_API_STATUS_FAILED;
                        }
                    }
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"awardsInfo\" property not present"));
        }

        /* Get "criticsReview" */
        lArray = GetArray(object, "criticsReview");
        lArraySize = GetArraySize(lArray);
        if(lArraySize > 0U)
        {
            detailedContent->num_of_critic_reviews = lArraySize;
            detailedContent->criticReviewList = (SYSTEMSTRING_Handle *)CMDC_MALLOC((size_t)lArraySize * sizeof(SYSTEMSTRING_Handle));

            if(NULL == detailedContent->criticReviewList)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                for(i = 0U; i < lArraySize; i++)
                {
                    /* Initialize "criticsReview list" */
                    detailedContent->criticReviewList[i] = SYSTEMSTRING_NULL_HANDLE;

                    lObject = GetArrayItem(lArray, i);
                    if(lObject)
                    {
                        lStr = extractString(lObject, NULL);
                        if(lStr)
                        {
                            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &detailedContent->criticReviewList[i]) != SYSTEMSTRING_STATUS_OK)
                            {
                                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                                lStatus = CMDC_API_STATUS_FAILED;
                            }
                        }
                        else
                        {
                            CMDC_LOG_ERROR(("NULL string; i = %d", i));
                            lStatus = CMDC_API_STATUS_FAILED;
                        }
                    }
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"criticsReview\" property not present"));
        }

        /* Get "marketingMsg" */
        lStr = extractString(object, "marketingMsg");
        if(lStr)
        {
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &detailedContent->marketingMessage) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"marketingMsg\" property not present"));
        }

        /* Get "isCatchUp" */
        lParserBool = extractBoolean(object, "isCatchUp");
        if(PB_TRUE == lParserBool)
        {
            detailedContent->isCatchup = CMDC_API_BOOLEAN_TRUE;
        }
        else if(PB_FALSE == lParserBool)
        {
            detailedContent->isCatchup = CMDC_API_BOOLEAN_FALSE;
        }
        else
        {
            CMDC_LOG_INFO(("\"isCatchUp\" property not present"));
        }

    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_Content_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Content_t *content)
{
    SYSTEM_STATUS                   lStatus     = CMDC_API_STATUS_OK;
    int32_t                         lInt        = 0;
    uint8_t                         *lStr       = NULL;
    xint64_t                        lLLInt      = 0;
    parserBool_t                    lParserBool = PB_BOOL_UNDEF;
    void                            *lArray     = NULL, *lObject = NULL;
    uint32_t                        lArraySize  = 0U, i = 0U;
    CMDC_API_Detailed_Product_t     *lProduct   = NULL;
    uint16_t                        lOnid       = 0U, lTsid = 0U, lSid = 0U;
    SYSTEMTIME_TIMEDATE                         extra_sec;

    CMDC_FN_ENTRY("decode_Content_Object");

    /* Initialize "content" */
    initContent(content);

    /* Decode "Basic content" */
    if (decode_Basic_Content_Object(object, lang, locatorType, &content->basicContent) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("decode_Basic_Content_Object failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {
        /* Get "uri" */
        lStr = (uint8_t *)extractString(object, "uri");
        if (lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) ,SYSTEMSTRING_ENCODING_UTF8 , lang, true, &content->uri) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"uri\" property not present"));
        }

        /* Get "title" */
        lStr = (uint8_t *)extractString(object, "title");
        if (lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &content->title) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"title\" property not present"));
        }

        /* Get "score" */
        lInt = (int32_t)extractInteger(object, "score");
        if (lInt >= 0)
        {
            content->score = lInt;
        }
        else
        {
            CMDC_LOG_INFO(("\"score\" property not present"));
        }

        /* Get "genre" */
        lStr = (uint8_t *)extractString(object, "genre");
        if (lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &content->genre) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"genre\" property not present"));
        }

        /* Get "userNibbles" */
        lStr = (uint8_t *)extractString(object, "userNibbles");
        if(lStr)
        {
            /* we are interested in only 2bytes */
            content->userNibbles[0] = lStr[0];
            content->userNibbles[1] = lStr[1];
        }
        else
        {
            CMDC_LOG_INFO(("\"userNibbles\" property not present"));
        }

        /* Get "locator" */
        lStr = (uint8_t *)extractString(object, "locator");
        if (lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &content->locator) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"locator\" property not present"));
        }

        /* Get "seriesId" */
        lInt = (int32_t)extractInteger(object, "seriesId");
        if (lInt >= 0)
        {
            content->seriesId = lInt;
        }
        else
        {
            CMDC_LOG_INFO(("\"seriesId\" property not present"));
        }

        /* Get "seriesIdExpiry" */
        lLLInt = extractDouble(object, "seriesIdExpiry");
        if (lLLInt >= 0)
        {
            content->seriesExpiryTime = (uint32_t)(lLLInt)/1000U; /* seconds */
        }
        else
        {
            CMDC_LOG_INFO(("\"seriesIdExpiry\" property not present"));
        }

        /* Get "channel" */
        lStr = (uint8_t *)extractString(object, "channel");
        if (lStr)
        {
            if (Cmdc_GetDvbTripletFromString(lStr, &lOnid, &lTsid, &lSid) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetDvbTripletFromString failed"));
            }
            else if (Cmdc_CreateSysLocHdlFromDvbTriplet(lOnid, lTsid, lSid, &content->channel) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_CreateSysLocHdlFromDvbTriplet failed"));
            }
            else
            {
                 CMDC_LOG_INFO(("content->channel created successfully"));
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"channel\" property not present"));
        }

        /* Get "duration" */
        lLLInt = extractDouble(object, "duration");
        if(lLLInt >= 0)
        {
            /* need a better way */
            extra_sec = ((lLLInt % 1000) >= 500)?1U:0U;
            lLLInt /= 1000;
            content->duration = (SYSTEMTIME_TIMEDATE)(lLLInt) + extra_sec;
        }
        else
        {
            CMDC_LOG_INFO(("\"duration\" property not present"));
        }

        /* Get "mixSource" */
        lParserBool = extractBoolean(object, "mixSource");
        if (lParserBool == PB_TRUE)
        {
            content->mixSource = CMDC_API_BOOLEAN_TRUE;
        }
        else if (lParserBool == PB_FALSE)
        {
            content->mixSource = CMDC_API_BOOLEAN_FALSE;
        }
        else
        {
            CMDC_LOG_INFO(("\"mixSource\" property not present"));
        }

        /* Get "groupType" */
        lStr = (uint8_t *)extractString(object, "groupType");
        if (lStr)
        {
            for (i = 0U; i < MAX_CONTENT_GROUP_TYPE; i++)
            {
                if (strcmp((char *)lStr, (char *)contentGroupTypeString[i]) == 0)
                {
                    content->groupType = (CMDC_API_Content_Group_Type_t)i;
                    break;
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"groupType\" property not present"));
        }

        /* Get "episodeTitle" */
        lStr = (uint8_t *)extractString(object, "episodeTitle");
        if (lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &content->episodeTitle) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"episodeTitle\" property not present"));
        }

        /* Get "seasonNumber" */
        lInt = (int32_t)extractInteger(object, "seasonNumber");
        if (lInt >= 0)
        {
            content->seasonNumber = lInt;
        }
        else
        {
            CMDC_LOG_INFO(("\"seasonNumber\" property not present"));
        }

        /* Get "mixContentId" */
        lParserBool = extractBoolean(object, "mixContentId");
        if (lParserBool == PB_TRUE)
        {
            content->mixContentId = CMDC_API_BOOLEAN_TRUE;
        }
        else if (lParserBool == PB_FALSE)
        {
            content->mixContentId = CMDC_API_BOOLEAN_FALSE;
        }
        else
        {
            CMDC_LOG_INFO(("\"mixContentId\" property not present"));
        }

        /* Get "episodeNumber" */
        lInt = (int32_t)extractInteger(object, "episodeNumber");
        if (lInt >= 0)
        {
            content->episodeNumber = lInt;
        }
        else
        {
            CMDC_LOG_INFO(("\"episodeNumber\" property not present"));
        }

        /* Get "channelLogoUrl" */
        lStr = (uint8_t *)extractString(object, "channelLogoUrl");
        if (lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &content->channelLogoURL) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"channelLogoUrl\" property not present"));
        }

        /* Get "numOfMembers" */
        lInt = (int32_t)extractInteger(object, "numOfMembers");
        if (lInt >= 0)
        {
            content->numOfMembers = lInt;
        }
        else
        {
            CMDC_LOG_INFO(("\"numOfMembers\" property not present"));
        }

        /* Get "collapsingLocator" */
        lStr = (uint8_t *)extractString(object, "collapsingLocator");
        if (lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &content->collapsingLocator) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"collapsingLocator\" property not present"));
        }

        /* Get "broadcastDateTime" */
        lLLInt = extractDouble(object, "broadcastDateTime");
        if (lLLInt >= 0)
        {
            extra_sec = ((lLLInt % 1000) >= 500)?1U:0U;
            lLLInt /= 1000;
            content->broadcastDateTime = (SYSTEMTIME_TIMEDATE)(lLLInt) +(extra_sec);
        }
        else
        {
            CMDC_LOG_INFO(("\"broadcastDateTime\" property not present"));
        }

        /* Get "broadcasterLogoUrl" */
        lStr = (uint8_t *)extractString(object, "broadcasterLogoUrl");
        if (lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) ,SYSTEMSTRING_ENCODING_UTF8, lang, true, &content->broadcasterLogoURL) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"broadcasterLogoUrl\" property not present"));
        }

        /* Get "parentGroupId" */
        lStr = (uint8_t *)extractString(object, "parentGroupId");
        if (lStr)
        {
            if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_COLLECTION, &content->parentGroupId) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else if (SYSTEMLOCATOR_SetStringProperty(content->parentGroupId, SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID, lStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                /* To keep Misra happy */
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"parentGroupId\" property not present"));
        }
    }

    /* Get "product" */
    lObject = extractObject(object, "product");
    if (lObject)
    {
        if (decode_Default_Product_Object(lObject, lang, g_locatorType, &content->defaultProduct) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("decode_Default_Product_Object failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"product\" property not present"));
    }

    /* Get "products" */
    lArray = GetArray(object, "products");
    lArraySize = (uint32_t)GetArraySize(lArray);
    if (lArraySize > 0U)
    {
        content->num_of_products = lArraySize;
        content->products = (CMDC_API_Detailed_Product_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Detailed_Product_t));
        if (content->products == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            for (i = 0U; i < lArraySize; i++)
            {
                lProduct = &content->products[i];
                lObject = GetArrayItem(lArray, i);
                if (decode_Detailed_Product_Object(lObject, lang, g_locatorType, lProduct) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("decode_Detailed_Product_Object failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"products\" property not present"));
    }

    /* Get "ndsDrmFlags" */
    lObject = extractObject(object, "ndsDrmFlags");
    if(lObject)
    {
        content->nds_drm_flgs = (CMDC_API_NdsDrmFlags_t *)CMDC_MALLOC(sizeof(CMDC_API_NdsDrmFlags_t));
        if(content->nds_drm_flgs == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            if(decode_Nds_Drm_Flags_Object(lObject, lang, content->nds_drm_flgs) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("decode_Nds_Drm_Flags_Object failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"ndsDrmFlags\" property not present"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_Basic_Content_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Basic_Content_t *basicContent)
{
    SYSTEM_STATUS       lStatus         = CMDC_API_STATUS_OK;
    uint8_t             *lStr           = NULL;
    parserBool_t        lParserBool     = PB_BOOL_UNDEF;
    int8_t              lInt            = 0;
    void                *lArray         = NULL, *lObject = NULL;
    uint32_t            lArraySize      = 0U, i = 0U;
    CMDC_API_Media_t    *lMedia         = NULL;
    xint64_t                lLLInt      = 0;
    uint16_t lOnid, lTsid, lSid, lEventId;

    CMDC_FN_ENTRY("decode_Basic_Content_Object");

    /* Initialize "basicContent" */
    initBasicContent(basicContent);

    setLocatorType(object);

    /* Get "id" */
    /* NEED TO REVISIT THE CODE */
    lStr = (uint8_t *)extractString(object, "id");
    if (lStr)
    {
        if(g_locatorType == SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE)
        {
            if(strstr((char *)lStr, (char*)"dvb://") != NULL)
            {
                if(Cmdc_GetDvbQuadrupletFromString(lStr, &lOnid, &lTsid, &lSid, &lEventId) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_GetDvbQuadrupletFromString failed"));
                }
                else if(Cmdc_CreateSysLocHdlFromDvbQuadruplet(SYSTEMLOCATOR_TYPE_PROGRAMME, lOnid, lTsid, lSid, lEventId, &basicContent->id) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("Cmdc_CreateSysLocHdlFromDvbTriplet failed"));
                }
                else
                {
                    /* To keep Misra happy */
                }
            }
            else
            {
                if(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &basicContent->id) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
                else if(SYSTEMLOCATOR_SetStringProperty(basicContent->id, SYSTEMLOCATOR_PROPID_S_CRID_URI, lStr) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
                else
                {
                    /* To keep Misra happy */
                }
            }
        }
        else if(g_locatorType == SYSTEMLOCATOR_TYPE_VOD_ASSET)
        {
            if(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &basicContent->id) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else if(SYSTEMLOCATOR_SetStringProperty(basicContent->id, SYSTEMLOCATOR_PROPID_S_CRID_URI, lStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                /* To keep Misra happy */
            }
        }
        else
        {
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"id\" property not present"));
    }


    /* Get "idExpiry" */
    lLLInt = extractDouble(object, "idExpiry");
    if (lLLInt >= 0)
    {
        basicContent->idExpiry = lLLInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"idExpiry\" property not present"));
    }

    /* Get "type" */
    lStr = (uint8_t *)extractString(object, "type");
    if (lStr)
    {
        for (i = 0U; i < MAX_CONTENT_TYPE; i++)
        {
            if (strcmp((char *)lStr, (char *)contentTypeString[i]) == 0)
            {
                basicContent->type = (CMDC_API_Content_Type_t)i;
                break;
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"type\" property not present"));
    }

    /* Get "adult" */
    lParserBool = extractBoolean(object, "adult");
    if (lParserBool == PB_TRUE)
    {
        basicContent->adult= CMDC_API_BOOLEAN_TRUE;
    }
    else if (lParserBool == PB_FALSE)
    {
        basicContent->adult= CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"adult\" property not present"));
    }

    /* Get "source" */
    lStr = (uint8_t *)extractString(object, "source");
    if (lStr)
    {
        for (i = 0U; i < MAX_CONTENT_SOURCE_TYPE; i++)
        {
            if (strcmp((char *)lStr, (char *)contentSourceTypeString[i]) == 0)
            {
                basicContent->source = (CMDC_API_Content_Source_Type_t)i;
                break;
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"source\" property not present"));
    }

   /* Get "instanceId" */
    lStr = (uint8_t *)extractString(object, "instanceId");
    if(lStr)
    {
        if((g_locatorType == SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE) && (strstr((char *)lStr, "dvb://") != NULL))
        {
            if(Cmdc_GetDvbQuadrupletFromString(lStr, &lOnid, &lTsid, &lSid, &lEventId) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetDvbQuadrupletFromString failed"));
            }
            else if(Cmdc_CreateSysLocHdlFromDvbQuadruplet(SYSTEMLOCATOR_TYPE_PROGRAMME, lOnid, lTsid, lSid, lEventId, &basicContent->instanceId) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_CreateSysLocHdlFromDvbTriplet failed"));
            }
            else
            {
                /* To keep Misra happy */
            }
        }
        else
        {
            if(SYSTEMLOCATOR_SetStringProperty(basicContent->id, SYSTEMLOCATOR_PROPID_S_IMI_URI, lStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                /* To keep Misra happy */
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"instanceId\" property not present"));
    }


    /* Get "parentalRating" */
    lInt = (int8_t)extractInteger(object, "parentalRating");
    if ((lInt >= 0) && (lInt <= 15))
    {
        basicContent->parentalRating = lInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"parentalRating\" property not present"));
    }

    /* Get "media" */
    lArray = GetArray(object, "media");
    lArraySize = (uint32_t)GetArraySize(lArray);
    if (lArraySize > 0U)
    {
        basicContent->num_of_media = lArraySize;
        basicContent->media = (CMDC_API_Media_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Media_t));
        if (basicContent->media == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            for (i = 0U; i < lArraySize; i++)
            {
                lMedia = &basicContent->media[i];
                lObject = GetArrayItem(lArray, i);
                if (decode_Media_Object(lObject, lang, lMedia) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("decode_Media_Object failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_Media_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_Media_t *media)
{
    SYSTEM_STATUS   lStatus     = CMDC_API_STATUS_OK;
    uint8_t         *lStr       = NULL;
    uint32_t        i           = 0U;

    CMDC_FN_ENTRY("decode_Media_Object");

    /* Initialize "media" */
    initMedia(media);

    /* Get "classfication" */
    lStr = (uint8_t *)extractString(object, "classification");
    if (lStr)
    {
        for (i = 0U; i < MAX_MEDIA_TYPE; i++)
        {
            if (strstr((char *)lStr, (char *)mediaTypeString[i]) != NULL)
            {
                media->mediaType = (CMDC_API_Media_Type_t)i;
                break;
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"classification\" property not present"));
    }

    /* Get "uri" */
    lStr = (uint8_t *)extractString(object, "uri");

    if(lStr)
    {
        /* check for trailer or not */
        if(media->mediaType == CMDC_API_MEDIA_TYPE_TRAILER)
        {
            if(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_TRAILER, &media->trailer) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed for media trailer"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else if(SYSTEMLOCATOR_SetStringProperty(media->trailer, SYSTEMLOCATOR_PROPID_S_MEDIA_URI, (uint8_t *)lStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed for media trailer lStatus = 0x%X", lStatus));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                /* to keep MISRA happy */
            }
        }
        else if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) ,SYSTEMSTRING_ENCODING_UTF8, lang, true, &media->mediaUri) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            /* to keep MISRA happy */
        }

    }
    else
    {
        CMDC_LOG_INFO(("\"uri\" property not present"));
    }

    /* Get "promotionalText" */
    lStr = NULL;
    lStr = (uint8_t *)extractString(object, "promotionalText");

    if(lStr)
    {
        if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) ,SYSTEMSTRING_ENCODING_UTF8, lang, true, &media->promoText) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"promotionalText\" property not present"));
    }

    /* Get "mimeType" */
    lStr = NULL;
    lStr = (uint8_t *)extractString(object, "mimeType");

    if(lStr)
    {
        if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) ,SYSTEMSTRING_ENCODING_UTF8, lang, true, &media->mimeType) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"mimeType\" property not present"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_Credit_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_Credit_t *credit)
{
    SYSTEM_STATUS       lStatus     = CMDC_API_STATUS_OK;
    uint8_t             *lStr       = NULL;
    uint32_t            i           = 0U;
    void                *lArray     = NULL, *lObject = NULL;
    CMDC_API_Media_t    *lMedia     = NULL;
    uint32_t            lArraySize  = 0U;

    CMDC_FN_ENTRY("decode_Credit_Object");

    /* Initialize "credit" */
    initCredit(credit);

    /* Get "classification" */
    lStr = (uint8_t *)extractString(object, "classification");
    if (lStr)
    {
        for (i = 0U; i < MAX_CREDIT_TYPE; i++)
        {
            if (strstr((char *)lStr, (char *)creditTypeString[i]) != NULL)
            {
                credit->creditClassification = (CMDC_API_Credit_Type_t)i;
                break;
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"classification\" property not present"));
    }

    /* Get "personTitle" */
    lStr = (uint8_t *)extractString(object, "personTitle");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &credit->personTitle) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"personTitle\" property not present"));
    }

    /* Get "personGivenName" */
    lStr = (uint8_t *)extractString(object, "personGivenName");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &credit->personGivenName) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"personGivenName\" property not present"));
    }

    /* Get "personFamilyName" */
    lStr = (uint8_t *)extractString(object, "personFamilyName");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &credit->personFamilyName) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"personFamilyName\" property not present"));
    }

    /* Get "organisation" */
    lStr = (uint8_t *)extractString(object, "organisation");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &credit->organisationName)!= SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"organisation\" property not present"));
    }

    /* Get "media" */
    lArray = GetArray(object, "media");
    lArraySize = (uint32_t)GetArraySize(lArray);
    if (lArraySize > 0U)
    {
        credit->creditMediaList.num_of_media = lArraySize;
        credit->creditMediaList.media = (CMDC_API_Media_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Media_t));
        if (credit->creditMediaList.media == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            for (i = 0U; i < lArraySize; i++)
            {
                lMedia = &credit->creditMediaList.media[i];
                lObject = GetArrayItem(lArray, i);
                if (decode_Media_Object(lObject, lang, lMedia) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("decode_Media_Object failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"media\" property not present"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS decode_WebKey_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_WebKey_t *webkey)
{
    SYSTEM_STATUS   lStatus     = CMDC_API_STATUS_OK;
    uint8_t         *lStr       = NULL;

    CMDC_FN_ENTRY("decode_WebKey_Object");

    /* Initialize "webkey" data structures */
    initWebKey(webkey);

    /* Get "key" */
    lStr = (uint8_t *)extractString(object, "key");
    if(lStr)
    {
        if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &webkey->key) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"key\" property not present"));
    }

    /* Get "source name" */
    lStr = (uint8_t *)extractString(object, "sourcename");
    if(lStr)
    {
        if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &webkey->sourceName) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"sourcename\" property not present"));
    }

    /* Get "source logo" */
    lStr = (uint8_t *)extractString(object, "sourcelogo");
    if(lStr)
    {
        if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &webkey->sourceLogo) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"sourcelogo\" property not present"));
    }

    /* Get "source homepage" */
    lStr = (uint8_t *)extractString(object, "sourcehomepage");
    if(lStr)
    {
        if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &webkey->sourceHomePage) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"sourcehomepage\" property not present"));
    }

    /* Get "uri" */
    lStr = (uint8_t *)extractString(object, "resourceuri");
    if(lStr)
    {
        if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &webkey->uri) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"resourceuri\" property not present"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_Default_Product_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Default_Product_t *defaultProduct)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    void          *lProposal;

    CMDC_FN_ENTRY("decode_Default_Product_Object");

    /* Initialize "default product" */
    initDefaultProduct(defaultProduct);

    /* Decode "product" */
    if (decode_Product_Object(object, lang, locatorType, &defaultProduct->product) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("decode_Product_Object failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    /* Decode "proposal" */
    else
    {
        /* Extract "proposal" object*/
        lProposal = extractObject(object, "proposal");
        if(lProposal != NULL)
        {
            if (decode_Proposal_Object(object, lProposal, lang, locatorType, &defaultProduct->proposal) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("decode_Proposal_Object failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_Product_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Product_t *product)
{
    SYSTEM_STATUS       lStatus         = CMDC_API_STATUS_OK;
    uint8_t             *lStr           = NULL;
    uint32_t            i               = 0U;
    parserBool_t        lParserBool     = PB_BOOL_UNDEF;
    xint64_t            lLLInt          = 0;
    void                *lArray         = NULL, *lObject = NULL;
    uint32_t            lArraySize      = 0U;
    CMDC_API_Media_t    *lMedia         = NULL;

    CMDC_FN_ENTRY("decode_Product_Object");

    /* Initialize "product" */
    initProduct(product);

    /* Get "id" */
    lStr = (uint8_t *)extractString(object, "id");
    if (lStr)
    {
        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_PRODUCT, &product->id) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else if (SYSTEMLOCATOR_SetStringProperty(product->id, SYSTEMLOCATOR_PROPID_S_PRODUCT_ID, lStr) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            /* To keep Misra happy */
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"id\" property not present"));
    }

    /* Get "type" */
    lStr = (uint8_t *)extractString(object, "type");
    if (lStr)
    {
        for (i = 0U; i < MAX_PRODUCT_TYPE; i++)
        {
            if (strcmp((char *)lStr, (char *)productTypeString[i]) == 0)
            {
                product->type = (CMDC_API_Product_Type_t)i;
                break;
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"type\" property not present"));
    }

    /* Get "price" */
    lLLInt = extractDouble(object, "price");
    if (lLLInt >= 0)
    {
        product->price = lLLInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"price\" property not present"));
    }

    /* Get "currencySymbol" */
    lStr = (uint8_t *)extractString(object, "currencySymbol");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &product->currencySymbol) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"currencySymbol\" property not present"));
    }

    /* Get "name" */
    lStr = (uint8_t *)extractString(object, "name");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &product->name) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"name\" property not present"));
    }

    /* Get "default" */
    lParserBool = extractBoolean(object, "default");
    if (lParserBool == PB_TRUE)
    {
        product->isDefaultProduct = CMDC_API_BOOLEAN_TRUE;
    }
    else if (lParserBool == PB_FALSE)
    {
        product->isDefaultProduct = CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"default\" property not present"));
    }

    /* Get "entitled" */
    lParserBool = extractBoolean(object, "entitled");
    if (lParserBool == PB_TRUE)
    {
        product->entitled = CMDC_API_BOOLEAN_TRUE;
    }
    else if (lParserBool == PB_FALSE)
    {
        product->entitled = CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"entitled\" property not present"));
    }

    /* Get "description" */
    lStr = (uint8_t *)extractString(object, "description");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) ,SYSTEMSTRING_ENCODING_UTF8, lang, true, &product->description) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"description\" property not present"));
    }

    /* Get "rentalDuration" */
    lLLInt = extractDouble(object, "rentalDuration");
    if ((-1) != lLLInt)
    {
        lLLInt /= 1000;
        product->rentalDuration = (SYSTEMTIME_TIMEDATE)lLLInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"rentalDuration\" property not present"));
    }

    /* Get "entitlementEnd" */
    lLLInt = extractDouble(object, "entitlementEnd");
    if (lLLInt >= 0)
    {
        lLLInt /= 1000;
        product->entitlementEnd = (SYSTEMTIME_TIMEDATE)lLLInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"entitlementEnd\" property not present"));
    }

    /* Get "media" */
    lArray = GetArray(object, "media");
    lArraySize = (uint32_t)GetArraySize(lArray);
    if (lArraySize > 0U)
    {
        product->num_of_media = lArraySize;
        product->media = (CMDC_API_Media_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Media_t));
        if (product->media == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            for (i = 0U; i < lArraySize; i++)
            {
                lMedia = &product->media[i];
                lObject = GetArrayItem(lArray, i);
                if (decode_Media_Object(lObject, lang, lMedia) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("decode_Media_Object failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_Proposal_Object(void *productObj, void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Proposal_t *proposal)
{
    SYSTEM_STATUS       lStatus         = CMDC_API_STATUS_OK;
    void                *bundlePropCond = NULL;
    uint8_t             *lStr           = NULL;
    uint32_t            lArraySize      = 0U, i = 0U;
    parserBool_t        lParserBool     = PB_BOOL_UNDEF;
    void                *lArray         = NULL, *lObject = NULL;
    CMDC_API_Trigger_t  *lTrigger       = NULL;
    xint64_t            lLLInt          = 0;

    CMDC_FN_ENTRY("decode_Proposal_Object");

    /* Initialize "proposal" */
    initProposal(proposal);

    /* Get "id" */
    lStr = (uint8_t *)extractString(object, "id");
    if (lStr)
    {
        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_PROPOSAL, &proposal->id) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else if (SYSTEMLOCATOR_SetStringProperty(proposal->id, SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID, lStr) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty for SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            /*To keep misra happy*/
        }

        lStr = (uint8_t *)extractString(productObj, "id");
        if (lStr)
        {
            if(SYSTEMLOCATOR_SetStringProperty(proposal->id, SYSTEMLOCATOR_PROPID_S_PRODUCT_ID, lStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty for SYSTEMLOCATOR_PROPID_S_PRODUCT_ID failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }

    }
    else
    {
        CMDC_LOG_INFO(("\"id\" property not present"));
    }

    /* Get "name" */
    lStr = (uint8_t *)extractString(object, "name");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &proposal->name) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"name\" property not present"));
    }

    /* Get "default" */
    lParserBool = extractBoolean(object, "default");
    if (lParserBool == PB_TRUE)
    {
        proposal->isDefault = CMDC_API_BOOLEAN_TRUE;
    }
    else if (lParserBool == PB_FALSE)
    {
        proposal->isDefault = CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"default\" property not present"));
    }

    /* Get "finalPrice" */
    lLLInt = extractDouble(object, "finalPrice");
    if (lLLInt >= 0)
    {
        proposal->finalPrice = lLLInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"finalPrice\" property not present"));
    }

    /* Get "currencySymbol" */
    lStr = (uint8_t *)extractString(object, "currencySymbol");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &proposal->currencySymbol) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"currencySymbol\" property not present"));
    }

    /* Get "graphicUrl" */
    lStr = (uint8_t *)extractString(object, "graphicUrl");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &proposal->graphicUrl) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"graphicUrl\" property not present"));
    }

    /* Get "priceDescription" */
    lStr = (uint8_t *)extractString(object, "priceDescription");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &proposal->priceDescription) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"priceDescription\" property not present"));
    }

    /* Get "discountAmount" */
    lLLInt = extractDouble(object, "discountAmount");
    if (lLLInt >= 0)
    {
        proposal->discountAmount = lLLInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"discountAmount\" property not present"));
    }

    /* Get "discountPercentage" */
    lLLInt = extractDouble(object, "discountPercentage");
    if (lLLInt >= 0)
    {
        proposal->discountPercentage = lLLInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"discountPercentage\" property not present"));
    }

    /* Get "condition" */
    bundlePropCond = extractObject(object, "condition");
    if(bundlePropCond != NULL)
    {
        proposal->proposalCondition.propConditionType = CMDC_API_PROPOSAL_CONDITION_TYPE_BUNDLE;
        if(decode_Bundle_Proposal_Condition_Object(bundlePropCond, lang, locatorType, &(proposal->proposalCondition.propConditionInstance.bundlePropCondition)) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("decode_Bundle_Proposal_Condition_Object failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }

    /* Get "triggers" */
    lArray = GetArray(object, "triggers");
    lArraySize = (uint32_t)GetArraySize(lArray);
    if (lArraySize > 0U)
    {
        proposal->numOfTriggerElements = lArraySize;
        proposal->triggers = (CMDC_API_Trigger_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Trigger_t));

        if (proposal->triggers == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            for (i = 0U; i < lArraySize; i++)
            {
                lTrigger = &proposal->triggers[i];
                lObject = GetArrayItem(lArray, i);
                if (decode_Trigger_Object(lObject, lang, lTrigger) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("decode_Trigger_Object failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"triggers\" property not present"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_Trigger_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_Trigger_t *trigger)
{
    SYSTEM_STATUS   lStatus         = CMDC_API_STATUS_OK;
    uint8_t         *lStr           = NULL;
    parserBool_t    lParserBool     = PB_BOOL_UNDEF;

    CMDC_FN_ENTRY("decode_Trigger_Object");

    /* Initialize "trigger" */
    initTrigger(trigger);

    /* Get "name" */
    lStr = (uint8_t *)extractString(object, "name");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &trigger->name) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"name\" property not present"));
    }

    /* Get "threshold" */
    lParserBool = extractBoolean(object, "threshold");
    if (lParserBool == PB_TRUE)
    {
        trigger->threshold = CMDC_API_BOOLEAN_TRUE;
    }
    else if (lParserBool == PB_FALSE)
    {
        trigger->threshold = CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"threshold\" property not present"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_Detailed_Product_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Detailed_Product_t *detailedProduct)
{
    SYSTEM_STATUS           lStatus         = CMDC_API_STATUS_OK;
    uint32_t                lArraySize      = 0U, i = 0U;
    void                    *lArray         = NULL, *lObject = NULL;
    CMDC_API_Proposal_t     *lProposal      = NULL;

    CMDC_FN_ENTRY("decode_Detailed_Product_Object");

    /* Initialize "detailedProduct" */
    initDetailedProduct(detailedProduct);

    /* Decode "product" */
    if (decode_Product_Object(object, lang, locatorType, &detailedProduct->product) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("decode_Product_Object failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {
        /* Get "proposals" */
        lArray = GetArray(object, "proposals");
        lArraySize = GetArraySize(lArray);
        if (lArraySize > 0U)
        {
            detailedProduct->num_of_proposals = lArraySize;
            detailedProduct->proposals = (CMDC_API_Proposal_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Proposal_t));

            if (detailedProduct->proposals == NULL)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                for (i = 0U; i < lArraySize; i++)
                {
                    lProposal = &detailedProduct->proposals[i];
                    lObject = GetArrayItem(lArray, i);
                    if (decode_Proposal_Object(object, lObject, lang, locatorType, lProposal) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("decode_Proposal_Object failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                    }
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"proposals\" property not present"));
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS decode_Nds_Drm_Flags_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_NdsDrmFlags_t *drmFlags)
{
    SYSTEM_STATUS lStatus       = CMDC_API_STATUS_OK;
    parserBool_t  lParserBool   = PB_BOOL_UNDEF;
    xint64_t      lLLInt        = 0;
    uint8_t       *lStr         = NULL;

    CMDC_FN_ENTRY("decode_Nds_Drm_Flags_Object");

    /* initialize "drmFlags" */
    initNdsDrmFlags(drmFlags);

    /* Get "isIppv" */
    lParserBool = extractBoolean(object, "isIppv");
    if(lParserBool == PB_TRUE)
    {
        drmFlags->isIppv = CMDC_API_BOOLEAN_TRUE;
    }
    else if(lParserBool == PB_FALSE)
    {
        drmFlags->isIppv = CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"isIppv\" property not present"));
    }

    /* Get "isOppv" */
    lParserBool = extractBoolean(object, "isOppv");
    if(lParserBool == PB_TRUE)
    {
        drmFlags->isOppv = CMDC_API_BOOLEAN_TRUE;
    }
    else if(lParserBool == PB_FALSE)
    {
        drmFlags->isOppv = CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"isOppv\" property not present"));
    }

    /* Get "isSubscription" */
    lParserBool = extractBoolean(object, "isSubscription");
    if(lParserBool == PB_TRUE)
    {
        drmFlags->isSubscription = CMDC_API_BOOLEAN_TRUE;
    }
    else if(lParserBool == PB_FALSE)
    {
        drmFlags->isSubscription = CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"isSubscription\" property not present"));
    }

    /* Get "isDrmFree" */
    lParserBool = extractBoolean(object, "isDrmFree");
    if(lParserBool == PB_TRUE)
    {
        drmFlags->isDrmFree = CMDC_API_BOOLEAN_TRUE;
    }
    else if(lParserBool == PB_FALSE)
    {
        drmFlags->isDrmFree = CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"isDrmFree\" property not present"));
    }

    /* Get "hasFecm" */
    lParserBool = extractBoolean(object, "hasFecm");
    if(lParserBool == PB_TRUE)
    {
        drmFlags->hasFecm = CMDC_API_BOOLEAN_TRUE;
    }
    else if(lParserBool == PB_FALSE)
    {
        drmFlags->hasFecm = CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"hasFecm\" property not present"));
    }

    /* Get "price" */
    lLLInt = (xint64_t)extractInteger(object, "price");
    if(lLLInt >= 0)
    {
        drmFlags->price = lLLInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"price\" property not present"));
    }

    /* Get "currencySymbol" */
    lStr = (uint8_t *)extractString(object, "currencySymbol");
    if(lStr)
    {
        if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &drmFlags->currencySymbol) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"currencySymbol\" property not present"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS decode_Expanded_Classification_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Expanded_Classification_t *expandedClassification)
{
    SYSTEM_STATUS                       lStatus                     = CMDC_API_STATUS_OK;
    uint32_t                            lArraySize                  = 0U, i = 0U;
    void                                *lExpandedClassificationObj = NULL, *lArrayObj = NULL;
    CMDC_API_Expanded_Classification_t  *lExpandedClassification    = NULL;

    CMDC_FN_ENTRY("decode_Expanded_Classification_Object");

    /* Initialize "expandedClassification" */
    initExpandedClassification(expandedClassification);

    /* Decode "classification" */
    if (decode_Classification_Object(object, lang, locatorType, &expandedClassification->classification) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("decode_Classification_Object failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {
        /* Get "classifications" */
        lArrayObj = GetArray(object, "classifications");
        lArraySize = GetArraySize(lArrayObj);
        if (lArraySize > 0U)
        {
            expandedClassification->num_of_expanded_classifications = lArraySize;
            expandedClassification->expanded_classifications = (CMDC_API_Expanded_Classification_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Expanded_Classification_t));
            if (expandedClassification->expanded_classifications == NULL)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                for (i = 0U; i < lArraySize; i++)
                {
                    lExpandedClassification = &expandedClassification->expanded_classifications[i];
                    lExpandedClassificationObj = GetArrayItem(lArrayObj, i);

                    if (decode_Expanded_Classification_Object(lExpandedClassificationObj, lang, locatorType, lExpandedClassification) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("decode_Expanded_Classification_Object failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                    }
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"classifications\" property not present"));
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_Classification_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Classification_t *classification)
{
    SYSTEM_STATUS                       lStatus         = CMDC_API_STATUS_OK;
    uint32_t                            lArraySize      = 0U, i = 0U;
    void                                *lArray         = NULL, *lObject = NULL;
    void                                *lBarkerUrlObj  = NULL;
    void                                *lFilterObj     = NULL;
    uint8_t                             *lStr           = NULL;
    int32_t                             lInt            = 0;
    uint32_t                            lUInt           = 0U;
    parserBool_t                        lParserBool     = PB_BOOL_UNDEF;
    CMDC_API_Classification_Filter_t    *lFilter        = NULL;
    uint8_t                             *lDisplayName   = NULL, *lQueryParam = NULL, *lComma = NULL;
    CMDC_API_Media_t                    *lMedia         = NULL;
    uint16_t                            lOnid           = 0U, lTsid = 0U, lSid = 0U;
    uint32_t                            lCount;
    uint32_t                            lFacet;

    CMDC_FN_ENTRY("decode_Classification_Object");

    /* Initialize "classification" */
    initClassification(classification);

    /* Get "id" */
    lStr = (uint8_t *)extractString(object, "id");
    if (lStr)
    {
        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &classification->id) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else if (SYSTEMLOCATOR_SetStringProperty(classification->id, SYSTEMLOCATOR_PROPID_S_CRID_URI, lStr) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            /* To keep Misra happy */
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"id\" property not present"));
    }

    /* Get "type" */
    lInt = (int32_t)extractInteger(object, "type");
    if (lInt >= 1)
    {
        classification->type = (CMDC_API_Classification_Type_t)lInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"type\" property not present"));
    }

    /* Get "sort" */
    lStr = (uint8_t *)extractString(object, "sort");
    if (lStr)
    {
        for (i = 0U; i < MAX_SORT_TYPE; i++)
        {
            if (strstr((char *)lStr, (char *)sortTypeString[i]) != NULL)
            {
                classification->sort = (CMDC_API_Sort_Type_t)i;
                break;
            }
        }

        for (i = 0U; i < MAX_DIRECTION; i++)
        {
            if (strstr((char *)lStr, (char *)directionString[i]) != NULL)
            {
                classification->sortDirection = (CMDC_API_Direction_t)i;
                break;
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"sort\" property not present"));
    }

    /* Get "filters" */
    lArray = GetArray(object, "filters");
    lArraySize = GetArraySize(lArray);
    if(lArraySize > 0U)
    {
        classification->num_of_filters = lArraySize;
        classification->filters = (CMDC_API_Classification_Filter_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Classification_Filter_t));
        if (classification->filters == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            for (i = 0U; i < lArraySize; i++)
            {
                /* Initialize "filters" */
                lFilter = &classification->filters[i];
                initFilter(lFilter);

                lFilterObj = GetArrayItem(lArray, i);
                if (lFilterObj)
                {
                    lStr = extractString(lFilterObj, NULL);
                    if(lStr)
                    {
                        lDisplayName = (uint8_t *)CMDC_MALLOC((uint32_t)(strlen((char *)lStr) + 1U));
                        lQueryParam = (uint8_t *)CMDC_MALLOC((uint32_t)(strlen((char *)lStr) + 1U));

                        if ((lDisplayName == NULL) || (lQueryParam == NULL))
                        {
                            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                            lStatus = CMDC_API_STATUS_FAILED;
                        }
                        else
                        {
                            if((lComma = (uint8_t *)strchr((char *)lStr, ',')) == NULL)
                            {
                                CMDC_LOG_ERROR(("Invalid filter string"));
                                lStatus = CMDC_API_STATUS_FAILED;
                            }
                            else
                            {
                                strncpy((char *)lDisplayName, (char *)lStr, (strlen((char *)lStr) - strlen((char *)lComma)));
                                lDisplayName[strlen((char *)lStr) - strlen((char *)lComma)] = 0U;
                                strcpy((char *)lQueryParam, (char *)(lComma + 1));

                                if (SYSTEMSTRING_CreateLong(lDisplayName, (uint16_t)strlen((char *)lDisplayName), SYSTEMSTRING_ENCODING_UTF8, lang, true, &lFilter->displayName) != SYSTEMSTRING_STATUS_OK)
                                {
                                    CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                                    lStatus = CMDC_API_STATUS_FAILED;
                                }

                                lFilter->queryParameter.queryParamType = CMDC_API_QUERY_PARAM_TYPE_FACET;
                                for((lCount = 0U), (lFacet = 1U); lFacet < CMDC_API_CONTENT_FACET_ALL; lCount++, (lFacet *= 2U))
                                {
                                    if(!strcmp((const char *)lQueryParam, (const char *)gFacetStrings[lCount]))
                                    {
                                        lFilter->queryParameter.queryParam.facet.facetType = lFacet;
                                    }
                                }
                            }
                            CMDC_FREE(lDisplayName);
                            CMDC_FREE(lQueryParam);
                        }

                    }
                }
                else
                {
                    CMDC_LOG_ERROR(("NULL string; i = %d", i));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"filters\" property not present"));
    }

    /* Get "rootType" */
    lStr = (uint8_t *)extractString(object, "rootType");
    if (lStr)
    {
        for (i = 0U; i < MAX_ROOT_TYPE; i++)
        {
            if (strstr((char *)lStr, (char *)rootTypeString[i]) != NULL)
            {
                classification->rootType = (CMDC_API_Classification_Root_Type_t)i;
                break;
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"rootType\" property not present"));
    }

    /* Get "name" */
    lStr = (uint8_t *)extractString(object, "name");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &classification->name) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"name\" property not present"));
    }

    /* Get "barkerURL" */
    lArray = GetArray(object, "barkerURL");
    lArraySize = GetArraySize(lArray);
    if (lArraySize > 0U)
    {
        classification->num_of_barker_channels = lArraySize;
        classification->barkerChannelList = (SYSTEMLOCATOR_Handle *)CMDC_MALLOC((size_t)lArraySize * sizeof(SYSTEMLOCATOR_Handle));
        if (classification->barkerChannelList == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            for (i = 0U; i < lArraySize; i++)
            {
                classification->barkerChannelList[i] = SYSTEMLOCATOR_NULL_HANDLE;

                lBarkerUrlObj = GetArrayItem(lArray, i);
                if (lBarkerUrlObj)
                {
                    lStr = extractString(lBarkerUrlObj, NULL);
                    if(lStr)
                    {
                        /* barkerURL is a string represented as "dvb://onid.tsid.sid". Create a SYSTEMLOCATOR from this. */
                        if (Cmdc_GetDvbTripletFromString(lStr, &lOnid, &lTsid, &lSid) != CMDC_API_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("Cmdc_GetDvbTripletFromString failed"));
                        }
                        else if (Cmdc_CreateSysLocHdlFromDvbTriplet(lOnid, lTsid, lSid, &classification->barkerChannelList[i]) != CMDC_API_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("Cmdc_CreateSysLocHdlFromDvbTriplet failed"));
                        }
                        else
                        {
                            /* To keep Misra happy */
                        }
                    }
                }
                else
                {
                    CMDC_LOG_ERROR(("NULL string; i = %d", i));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"barkerURL\" property not present"));
    }

    /* Get "numOfContents" */
    lUInt = (uint32_t)extractInteger(object, "numOfContents");
    if (lUInt > 0U)
    {
        classification->numOfContents = lUInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"numOfContents\" property not present"));
    }

    /* Get "description" */
    lStr = (uint8_t *)extractString(object, "description");
    if (lStr)
    {
        if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &classification->description) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"description\" property not present"));
    }

    /* Get "parentalRating" */
    lInt = (int32_t)extractInteger(object, "parentalRating");
    if ((lInt >= 0) && (lInt <= 15))
    {
        classification->parentalRating = (int8_t)lInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"parentalRating\" property not present"));
    }

    /* Get "parentClassificationId" */
    lStr = (uint8_t *)extractString(object, "parentClassificationId");
    if (lStr)
    {
        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_ASSET, &classification->parentClassificationId) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else if (SYSTEMLOCATOR_SetStringProperty(classification->parentClassificationId, SYSTEMLOCATOR_PROPID_S_CRID_URI, lStr) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            /* To keep Misra happy */
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"parentClassificationId\" property not present"));
    }

    /* Get "media" */
    lArray = GetArray(object, "media");
    lArraySize = GetArraySize(lArray);
    if (lArraySize > 0U)
    {
        classification->num_of_media = (uint16_t)lArraySize;
        classification->media = (CMDC_API_Media_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Media_t));
        if (classification->media == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            for (i = 0U; i < lArraySize; i++)
            {
                lMedia = &classification->media[i];
                lObject = GetArrayItem(lArray, i);
                if (decode_Media_Object(lObject, lang, lMedia) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("decode_Media_Object failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"media\" property not present"));
    }

    /* Get "leaf" */
    lParserBool = extractBoolean(object, "leaf");
    if (lParserBool == PB_TRUE)
    {
        classification->leaf = CMDC_API_BOOLEAN_TRUE;
    }
    else if (lParserBool == PB_FALSE)
    {
        classification->leaf = CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"leaf\" property not present"));
    }

    /* Get "adult" */
    lParserBool = extractBoolean(object, "adult");
    if (lParserBool == PB_TRUE)
    {
        classification->adult = CMDC_API_BOOLEAN_TRUE;
    }
    else if (lParserBool == PB_FALSE)
    {
        classification->adult = CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"adult\" property not present"));
    }

    /* Get "hidden" */
    lParserBool = extractBoolean(object, "hidden");
    if (lParserBool == PB_TRUE)
    {
        classification->hidden = CMDC_API_BOOLEAN_TRUE;
    }
    else if (lParserBool == PB_FALSE)
    {
        classification->hidden = CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"hidden\" property not present"));
    }

    /* Get "default" */
    lParserBool = extractBoolean(object, "default");
    if (lParserBool == PB_TRUE)
    {
        classification->isDefault = CMDC_API_BOOLEAN_TRUE;
    }
    else if (lParserBool == PB_FALSE)
    {
        classification->isDefault = CMDC_API_BOOLEAN_FALSE;
    }
    else
    {
        CMDC_LOG_INFO(("\"default\" property not present"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS decode_Bundle_Proposal_Condition_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Bundle_Proposal_Condition_t **bundleProposalCondition)
{
    SYSTEM_STATUS                        lStatus     = CMDC_API_STATUS_OK;
    xint64_t                             lLLInt      = 0;
    uint8_t                              *lStr       = NULL;
    CMDC_API_Bundle_Proposal_Condition_t *lBundleProposalCondition;

    CMDC_FN_ENTRY("decode_Bundle_Proposal_Condition_Object");

    *bundleProposalCondition = CMDC_MALLOC(sizeof(CMDC_API_Bundle_Proposal_Condition_t));
    if(*bundleProposalCondition != NULL)
    {
        lBundleProposalCondition = *bundleProposalCondition;

        /* Initialize "bundleProposalCondition" */
        initBundleProposalCondition(lBundleProposalCondition);

        /* Get "bundlePrice" */
        lLLInt = extractDouble(object, "bundlePrice");
        if (lLLInt >= 0)
        {
            lBundleProposalCondition->bundlePrice = lLLInt;
        }
        else
        {
            CMDC_LOG_INFO(("\"bundlePrice\" property not present"));
        }

        /* Get "currencySymbol" */
        lStr = (uint8_t *)extractString(object, "currencySymbol");
        if (lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &lBundleProposalCondition->currencySymbol) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"currencySymbol\" property not present"));
        }

        /* Get "bundleProductId" */
        lStr = (uint8_t *)extractString(object, "bundleProductId");
        if (lStr)
        {
            if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, SYSTEMLOCATOR_TYPE_VOD_PRODUCT, &lBundleProposalCondition->bundleProductId) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else if (SYSTEMLOCATOR_SetStringProperty(lBundleProposalCondition->bundleProductId, SYSTEMLOCATOR_PROPID_S_PRODUCT_ID, lStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                /* To keep Misra happy */
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"bundleProductId\" property not present"));
        }

        /* Get "bundleDescription" */
        lStr = (uint8_t *)extractString(object, "bundleDescription");
        if (lStr)
        {
            if (SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) , SYSTEMSTRING_ENCODING_UTF8, lang, true, &lBundleProposalCondition->bundleDescription) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"bundleDescription\" property not present"));
        }
    }
    else
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS decode_abrNdsDelivery_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_AbrNdsDelivery_t *abrNdsDelivery)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint8_t *lStr = NULL;
    uint8_t zero = 0U;

    CMDC_FN_ENTRY("decode_abrNdsDelivery_Object");

    initAbrNdsDeliveryObject(abrNdsDelivery);

    do
    {
        /* Extract Uri */
        lStr = extractString(object, "uri");
        if(NULL != lStr)
        {
            /* Create the system string handle to hold this */
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &(abrNdsDelivery->uri)) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
                break; /* Break out of do-while(0); */
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present","uri"));
            break;
        }

#if 0
        /* Extract restartType */
        lStr = (uint8_t *)extractString(object, "restartType");
        if(NULL != lStr)
        {
            if(strcasecmp(lStr, "event") == 0)
            {
                abrNdsDelivery->restartType = CMDC_API_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_EVENT;
            }
            else if(strcasecmp(lStr, "window") == 0)
            {
                abrNdsDelivery->restartType = CMDC_API_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_WINDOW;
            }
            else
            {
                abrNdsDelivery->restartType = CMDC_API_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_DEFAULT;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"restartType\" property not present"));
            break;
        }

        /* Extract restartWindow */
        lInt = 0;
        lInt = (xint64_t)extractInteger(object, "restartWindow");
        abrNdsDelivery->restartWindow = lInt;
#else
        /* SHALL BE REMOVED LATER: Temporary hack to handle server deviation */
        abrNdsDelivery->restartType = CMDC_API_SERVICE_ABR_NDS_DELIVERY_RESTART_TYPE_WINDOW;
        abrNdsDelivery->restartWindow = SERVICE_RESTART_DURATION; /* in minutes */
#endif

    }while(zero);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS decode_Service_Genre_Object(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_ServiceGenre_t *serviceGenre)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint8_t *lStr = NULL;
    uint32_t lInt = 0U;

    CMDC_FN_ENTRY("decode_Service_Genre_Object");

    initServiceGenre(serviceGenre);

    do
    {
        /* Extract the Id */
        lInt = extractInteger(object, "id");
        if(lInt <= 255U)
        {
            serviceGenre->id = (uint8_t)lInt;
        }
        else
        {
            CMDC_LOG_INFO(("\"id\" property not present"));
            break;
        }

        /* Extract the Type */
        lStr = extractString(object, "type");
        if(NULL != lStr)
        {
            /* Create the system string handle to hold this */
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &serviceGenre->type) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
                break;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"type\" property not present"));
            break;
        }

    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS decode_Service_Object(void *object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, CMDC_API_Service_t *service)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint8_t *lStr = NULL;
    parserBool_t lParserBool = PB_BOOL_UNDEF;
    uint32_t lInt = 0U;
    void *lArray = NULL;
    uint32_t lArraySize = 0U;
    CMDC_API_Media_t *lMedia = NULL;
    CMDC_API_ServiceGenre_t *lServiceGenre = NULL;
    CMDC_API_AbrNdsDelivery_t *lAbrNdsDelivery = NULL;
    void *lObject = NULL;
    uint16_t lOnid = 0U, lTsid = 0U, lSid = 0U;
    uint32_t indx = 0U;
    uint32_t totalSize = 0U;

    CMDC_FN_ENTRY("decode_Service_Object");

    initService(service);

    do
    {
        /* Extract ServiceID */
        lStr = extractString(object, SERVICE_FIELD_ID);
        if(NULL != lStr)
        {
            /* Create system-string handle to hold this */
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &service->id) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
                break; /* break out of do-while(0); */
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_ID));
        }

        /* Extract ServiceName */
        lStr = extractString(object, SERVICE_FIELD_NAME);
        if(NULL != lStr)
        {
            /* Create system-string handle to hold this */
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &service->name) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
                break; /* break out of do-while(0); */
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_NAME));
        }

        /* Extract serviceProvider */
        lStr = extractString(object, SERVICE_FIELD_PROVIDER);
        if(NULL != lStr)
        {
            /* Create system-string handle to hold this */
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &service->serviceProvider) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
                break; /* break out of do-while(0); */
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_PROVIDER));
        }

        /* Extract logicalChannelNumber */
        lInt = extractInteger(object, SERVICE_FIELD_LOGICALCHANNELNUMBER);
        if(lInt <= 65535U)
        {
            service->logicalChannelNumber = lInt;
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_LOGICALCHANNELNUMBER));
        }

        /* Extract DVB Triplet */
        lStr = extractString(object, SERVICE_FIELD_DVBTRIPLET);
        if(lStr)
        {
            if(Cmdc_GetDvbTripletFromString(lStr, &lOnid, &lTsid, &lSid) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetDvbTripletFromString failed"));
            }
            else if(Cmdc_CreateSysLocHdlFromDvbTriplet(lOnid, lTsid, lSid, &service->dvbTriplet) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_CreateSysLocHdlFromDvbTriplet failed"));
            }
            else
            {
                /* To keep Misra happy */
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_DVBTRIPLET));
        }

        /* Extract running status */
        lParserBool = extractBoolean(object, SERVICE_FIELD_RUNNINGSTATUS);
        if(PB_TRUE == lParserBool)
        {
            service->runningStatus = CMDC_API_BOOLEAN_TRUE;
        }
        else if(PB_FALSE == lParserBool)
        {
            service->runningStatus = CMDC_API_BOOLEAN_FALSE;
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_RUNNINGSTATUS));
        }

        /* Extract drmprotected */
        lParserBool = extractBoolean(object, SERVICE_FIELD_DRMPROTECTED);
        if(PB_TRUE == lParserBool)
        {
            service->drmProtected= CMDC_API_BOOLEAN_TRUE;
        }
        else if(PB_FALSE == lParserBool)
        {
            service->drmProtected = CMDC_API_BOOLEAN_FALSE;
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_DRMPROTECTED));
        }

        /* Extract schedule-available flag */
        lParserBool = extractBoolean(object, SERVICE_FIELD_SCHEDULEAVAILABLE);
        if(PB_TRUE == lParserBool)
        {
            service->scheduleAvailale = CMDC_API_BOOLEAN_TRUE;
        }
        else if(PB_FALSE == lParserBool)
        {
            service->scheduleAvailale = CMDC_API_BOOLEAN_FALSE;
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_SCHEDULEAVAILABLE));
        }

        /* Extract now-next-available flag */
        lParserBool = extractBoolean(object, SERVICE_FIELD_NOWNEXTAVAILABLE);
        if(PB_TRUE == lParserBool)
        {
            service->nowNextAvailale = CMDC_API_BOOLEAN_TRUE;
        }
        else if(PB_FALSE == lParserBool)
        {
            service->nowNextAvailale = CMDC_API_BOOLEAN_FALSE;
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_NOWNEXTAVAILABLE));
        }

        /* Extract ServiceType */
        lStr = extractString(object, SERVICE_FIELD_TYPE);
        if(NULL != lStr)
        {
            /* Create system-string handle to hold this */
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &service->serviceType) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
                break; /* break out of do-while(0); */
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_TYPE));
        }

        /* Get "media" */
        lArray = GetArray(object, SERVICE_FIELD_MEDIA);
        lArraySize = GetArraySize(lArray);
        if(lArraySize > 0U)
        {
            totalSize = (lArraySize * sizeof(CMDC_API_Media_t));

            service->mediaList.media = (CMDC_API_Media_t *)CMDC_MALLOC((size_t)totalSize);
            if(NULL == service->mediaList.media)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed while allocating memory for media"));
                lStatus = CMDC_API_STATUS_FAILED;
                break;
            }
            else
            {
                service->mediaList.num_of_media = lArraySize;
                memset((void *)service->mediaList.media, 0, (size_t)totalSize);

                for(indx = 0U; indx < lArraySize; indx++)
                {
                    lMedia = &service->mediaList.media[indx];
                    lObject = GetArrayItem(lArray, indx);

                    if(decode_Media_Object(lObject, lang, lMedia) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("decode_Media_Object failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                        break;
                    }
                }

                if(lStatus == CMDC_API_STATUS_FAILED)
                {
                    break; /* break out of do-while(0); */
                }
            }
        }

        /* Get Genres */
        lArray = GetArray(object, SERVICE_FIELD_GENRES);
        lArraySize = GetArraySize(lArray);
        if(lArraySize > 0U)
        {
            totalSize = (lArraySize * sizeof(CMDC_API_ServiceGenre_t));

            service->genresList.serviceGenres = (CMDC_API_ServiceGenre_t *)CMDC_MALLOC((size_t)totalSize);
            if(NULL == service->genresList.serviceGenres)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed while allocating memory for service-genre"));
                lStatus = CMDC_API_STATUS_FAILED;
                break; /* break out of do-while(0); */
            }
            else
            {
                service->genresList.numServiceGenre = lArraySize;
                memset((void *)service->genresList.serviceGenres, 0, (size_t)totalSize);

                for(indx = 0U; indx < lArraySize; indx++)
                {
                    lServiceGenre = &service->genresList.serviceGenres[indx];
                    lObject = GetArrayItem(lArray, indx);

                    if(decode_Service_Genre_Object(lObject, lang, lServiceGenre) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("decode_Service_Genre_Object failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                        break;
                    }
                }

                if(lStatus == CMDC_API_STATUS_FAILED)
                {
                    break; /* Break out of do-while(0); */
                }
            }
        }

        /* Extract the locator */
        lStr = extractString(object, SERVICE_FIELD_LOCATOR);
        if(NULL != lStr)
        {
            /* Create system-string handle to hold this */
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &service->locator) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
                break; /* break out of do-while(0); */
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_LOCATOR));
        }

        /* Extract uri */
        lStr = extractString(object, SERVICE_FIELD_URI);
        if(NULL != lStr)
        {
            /* Create system-string handle to hold this */
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &service->uri) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
                break; /* break out of do-while(0); */
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_URI));
        }

        /* Extract ServiceDescription */
        lStr = extractString(object, SERVICE_FIELD_DESCRIPTION);
        if(NULL != lStr)
        {
            /* Create system-string handle to hold this */
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &service->description) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
                break; /* break out of do-while(0); */
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_DESCRIPTION));
        }

        /* Extract hidden field */
        lParserBool = extractBoolean(object, SERVICE_FIELD_HIDDEN);
        if(PB_TRUE == lParserBool)
        {
            service->hidden = CMDC_API_BOOLEAN_TRUE;
        }
        else if(PB_FALSE == lParserBool)
        {
            service->hidden = CMDC_API_BOOLEAN_FALSE;
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_HIDDEN));
        }

        /* Get abrNdsDelivery */
        lArray = GetArray(object, SERVICE_FIELD_ABRNDSDELIVERY);
        lArraySize = (uint32_t)GetArraySize(lArray);
        if(lArraySize > 0U)
        {
            totalSize = (lArraySize * sizeof(CMDC_API_AbrNdsDelivery_t));

            service->abrNdsDeliveryList.delivery = (CMDC_API_AbrNdsDelivery_t *)CMDC_MALLOC((size_t)totalSize);
            if(NULL == service->abrNdsDeliveryList.delivery)
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed while allocating memory for abrNDSDelivery"));
                lStatus = CMDC_API_STATUS_FAILED;
                break; /* break out of do-while(0); */
            }
            else
            {
                service->abrNdsDeliveryList.numAbrNdsDelivery = lArraySize;
                memset(service->abrNdsDeliveryList.delivery, 0, (size_t)totalSize);

                for(indx = 0U; indx < lArraySize; indx++)
                {
                    lAbrNdsDelivery = &service->abrNdsDeliveryList.delivery[indx];
                    lObject = GetArrayItem(lArray, indx);

                    if(decode_abrNdsDelivery_Object(lObject, lang, lAbrNdsDelivery) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("decode_AbrNdsDelivery_Object failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                        break;
                    }
                }

                if(lStatus == CMDC_API_STATUS_FAILED)
                {
                    break; /* break out of do-while(0); */
                }
            }
        }

        /* recordControl is of type enum. So extract string and map to an enum */
        lStr = extractString(object, SERVICE_FIELD_RECORDCONTROL);
        if(NULL != lStr)
        {
            if(strcasecmp((const char *)lStr, "avOnly") == 0)
            {
                service->recordControl = CMDC_API_SERVICE_RECORD_CONTROL_AVONLY;
            }
            else if(strcasecmp((const char *)lStr, "bookingOnly") == 0)
            {
                service->recordControl = CMDC_API_SERVICE_RECORD_CONTROL_BOOKINGONLY;
            }
            else if(strcasecmp((const char *)lStr, "all") == 0)
            {
                service->recordControl = CMDC_API_SERVICE_RECORD_CONTROL_ALL;
            }
            else if(strcasecmp((const char *)lStr, "noRecording") == 0)
            {
                service->recordControl = CMDC_API_SERVICE_RECORD_CONTROL_NORECORDING;
            }
            else
            {
                service->recordControl = CMDC_API_SERVICE_RECORD_CONTROL_DEFAULT;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_RECORDCONTROL));
        }

        /* replayControl is of type enum. So extract string and map to an enum */
        lStr = extractString(object, SERVICE_FIELD_REPLAYCONTROL);
        if(NULL != lStr)
        {
            if(strcasecmp((const char *)lStr, "startBoth") == 0)
            {
                service->replayControl = CMDC_API_SERVICE_REPLAY_CONTROL_STARTBOTH;
            }
            else if(strcasecmp((const char *)lStr, "avFirst") == 0)
            {
                service->replayControl = CMDC_API_SERVICE_REPLAY_CONTROL_AVFIRST;
            }
            else if(strcasecmp((const char *)lStr, "itvFirst") == 0)
            {
                service->replayControl = CMDC_API_SERVICE_REPLAY_CONTROL_ITVFIRST;
            }
            else
            {
                service->replayControl = CMDC_API_SERVICE_REPLAY_CONTROL_DEFAULT;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", SERVICE_FIELD_REPLAYCONTROL));
        }

    }while(0); /* end of do-while(0); */

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS decode_Service_Schdeule_Object(void *object, SYSTEMLANG_ISO639 lang,SYSTEMLOCATOR_Type locatorType, CMDC_API_Service_Schedule_t *serviceSchedule)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    void *scheduleArrayObjects = NULL;
    uint8_t *lStr = NULL;
    uint32_t counter = 0U;
    uint32_t noOfEvents = 0U;
    void *scheduleObject = NULL;
    CMDC_API_Detailed_Content_t *ptrDetailedContentStruct = NULL;
    uint32_t totalSize;

    CMDC_FN_ENTRY("decode_Service_Schdeule_Object");

    initServiceSchedule(serviceSchedule);

    do
    {
        /* decode service-object first */
        lStatus = decode_Service_Object(object, lang, locatorType, &serviceSchedule->service);
        if(CMDC_API_STATUS_OK != lStatus)
        {
            CMDC_LOG_ERROR(("decode_Service_Object failed while decoding schedule response"));
            break;
        }

        /* Get the "content" array */
        scheduleArrayObjects = GetArray(object, "content");
        noOfEvents = GetArraySize(scheduleArrayObjects);

        if(noOfEvents > 0U)
        {
            /* Allocate the memory required for all the content */
            totalSize = (noOfEvents * sizeof(CMDC_API_Detailed_Content_t));

            serviceSchedule->detailedContent = (CMDC_API_Detailed_Content_t *)CMDC_MALLOC((size_t)totalSize);
            if(NULL == serviceSchedule->detailedContent)
            {
                lStatus = CMDC_API_STATUS_FAILED;
                CMDC_LOG_ERROR(("CMDC_MALLOC failed while allocating %u bytes of detailed-content memory",
                                totalSize));
            }
            else
            {
                serviceSchedule->numOfContent = noOfEvents;
                memset((void *)serviceSchedule->detailedContent, 0, (size_t)totalSize);

                /* decode detailed-content for all the services */
                for(counter = 0U; counter < noOfEvents; counter++)
                {
                    ptrDetailedContentStruct = &serviceSchedule->detailedContent[counter];
                    scheduleObject = GetArrayItem(scheduleArrayObjects, counter);

                    lStatus = decode_Detailed_Content_Object(scheduleObject,
                                                             lang,
                                                             locatorType,
                                                             ptrDetailedContentStruct);

                    if(CMDC_API_STATUS_OK != lStatus)
                    {
                        CMDC_LOG_ERROR(("decode_Detailed_Content_Object FAILED"));
                        break; /* break out of for() */
                    }

                }

            }

            if(CMDC_API_STATUS_OK != lStatus)
            {
                break; /* break out of do-while(0) */
            }
        }
        else
        {
            CMDC_LOG_ERROR(("No event objects returned in service schedule response"));
            break;
        }

        /* Extract the GridLocator */
        /* Please note locator is already extracted as part of service-object
         * decoding, here same locator is being extracted again.
         */
        lStr = extractString(object, "locator");
        if(NULL != lStr)
        {
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &serviceSchedule->gridLocator) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
                break;
            }
        }
        else
        {
            CMDC_LOG_INFO(("\"%s\" property not present", "locator"));
        }

    }while(0); /* end of do-while(0); */

    CMDC_FN_EXIT(lStatus);
    return (lStatus);
}


SYSTEM_STATUS decode_Time_Offset_Object(void *object,
                                        SYSTEMLANG_ISO639 lang,
                                        SYSTEMLOCATOR_Type locatorType,
                                        CMDC_API_Time_Offset_Info *timeOffset)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint8_t *lStr = NULL;
    int32_t lInt = 0;
    xuint64_t lLLInt = 0U;
    uint8_t lShortInt = 0U;

    CMDC_FN_ENTRY("decode_Time_Offset_Object");

    initTimeOffsetObject(timeOffset);

    lStr = extractString(object, "country");
    if(NULL != lStr)
    {
        timeOffset->countryCode.country[0] = lStr[0];
        timeOffset->countryCode.country[1] = lStr[1];
        timeOffset->countryCode.country[2] = lStr[2];
    }
    else
    {
        CMDC_LOG_INFO(("\"country\" property not present"));
    }

    lShortInt = (uint8_t)extractInteger(object, "countryRegion");
    if(lShortInt <= CMDC_API_COUNTRY_REGION_CODE_MAX)
    {
        timeOffset->region = lShortInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"countryRegion\" property not present"));
    }

    lInt = (int32_t)extractInteger(object, "localTimeOffset");
    if(lInt != 0)
    {
        /**
         * timeOffset received from server is milli-seconds.
         * But to clients offset is sent in seconds.
         */
        timeOffset->localTimeOffset = (lInt / 1000);
    }
    else
    {
        CMDC_LOG_INFO(("\"localTimeOffset\" property not present"));
    }

    lLLInt = extractDouble(object, "timeOfChange");
    if(lLLInt >= 0U)
    {
        timeOffset->timeOfChange = lLLInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"timeOfChange\" property not present"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS decode_Time_Detail_Object(void *object,
                                        SYSTEMLANG_ISO639 lang,
                                        SYSTEMLOCATOR_Type locatorType,
                                        CMDC_API_Time_Detail_Response_t *timeResponse)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint8_t noOfOffsets = 0U, counter = 0U;
    CMDC_API_Time_Offset_Info *ptrTimeOffsetStruct = NULL;
    void *OffsetArrayObjects = NULL, *offsetObject = NULL;
    xuint64_t lLLInt = 0U;
    uint32_t totalSize = 0U;

    CMDC_FN_ENTRY("decode_Time_Detail_Object");

    /* Get "utcTime" */
    lLLInt = extractDouble(object, "utcTime");
    if(lLLInt >= 0U)
    {
        timeResponse->utcTime = lLLInt;
    }
    else
    {
        CMDC_LOG_INFO(("\"utcTime\" property not present"));
    }

    /* Get the array of time-offsets */
    OffsetArrayObjects = GetArray(object, "timeOffsets");
    noOfOffsets = (uint8_t)GetArraySize(OffsetArrayObjects);

    if(noOfOffsets > 0U)
    {
        /* Allocate the memory needed for entire response */
        totalSize = (uint32_t)(noOfOffsets * sizeof(CMDC_API_Time_Offset_Info));

        timeResponse->offsetInfo = (CMDC_API_Time_Offset_Info *)CMDC_MALLOC(totalSize);
        if(NULL == timeResponse->offsetInfo)
        {
            lStatus = CMDC_API_STATUS_FAILED;
            CMDC_LOG_ERROR(("CMDC_MALLOC failed while allocating %u bytes of time_offset memory",
                            totalSize));
        }
        else
        {
            timeResponse->numOfOffsets = noOfOffsets;
            memset((void *)timeResponse->offsetInfo, 0, (size_t)totalSize);

            /* For each region, parse time offset information */
            for(counter = 0U; counter < noOfOffsets; counter++)
            {
                ptrTimeOffsetStruct = &timeResponse->offsetInfo[counter];
                offsetObject = GetArrayItem(OffsetArrayObjects, (uint32_t)counter);

                lStatus = decode_Time_Offset_Object(offsetObject,
                                                    lang,
                                                    locatorType,
                                                    ptrTimeOffsetStruct);

                if(CMDC_API_STATUS_OK != lStatus)
                {
                    break; /* no need to process further */
                }
            }
        }
    }
    else
    {
        CMDC_LOG_ERROR(("No timeOffsets objects returned in response"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

