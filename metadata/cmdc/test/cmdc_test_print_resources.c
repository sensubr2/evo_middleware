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

#include "cmdc_api.h"
#include "diag_log.h"
#include "CUnit.h"
#include "cmdc_test.h"

#define CMDC_TEST_MAX_SYSLOC_STRING_SIZE         128U
extern DIAG_LOG_uiSegmentId_t g_cmdc_diag_test_id;


#define CMDC_TEST_CHECK_BOOLEAN(x) (x == CMDC_API_BOOLEAN_TRUE)? "True": "False"

SYSTEM_STATUS test_cmdc_GetChannelStrFromLocator(const SYSTEMLOCATOR_Handle channel, uint8_t **string)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint32_t        lOnid, lTsid, lSvcid, lCnid;
    uint8_t         *lStr = NULL;

    CMDC_TEST_DECLARE_FUNC("test_cmdc_GetChannelStrFromLocator");

    if(channel == SYSTEMLOCATOR_NULL_HANDLE)
    {
        CMDC_TEST_ERROR(("Invalid input param"));
        return lStatus;
    }

    lStr = (uint8_t *)malloc(32);

    if (SYSTEMLOCATOR_GetIntegerProperty(channel,
                                         SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                         &lOnid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID) FAILED"));
    }
    else if (SYSTEMLOCATOR_GetIntegerProperty(channel,
                                              SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                              &lTsid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR (("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID) FAILED"));
    }
    else if (SYSTEMLOCATOR_GetIntegerProperty(channel,
                                              SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                              &lSvcid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_SERVICE_ID) FAILED"));
    }
    else if (SYSTEMLOCATOR_GetIntegerProperty(channel,
                                          SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,
                                          &lCnid) != SYSTEMLOCATOR_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID) FAILED"));
    }
    else
    {
        CMDC_TEST_DEBUG(("tsId = %d onId = %d, sId = %d lCnid = %d", lOnid, lTsid, lSvcid, lCnid));
        sprintf((char *)lStr, "dvb://%04x.%04x.%04x", lOnid, lTsid, lSvcid);
        CMDC_TEST_DEBUG(("%s", lStr));
    }

    if (lStr)
    {
        *string = lStr;
        lStatus = CMDC_API_STATUS_OK;
    }

    CMDC_TEST_FUNC_EXIT(lStatus);
    return lStatus;
}


static SYSTEM_STATUS Cmdc_GetStringFromHandle(SYSTEMSTRING_Handle hdl, uint8_t **string)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint32_t        lBytelength = 0U, lActualLength = 0U;
    uint8_t         *lStr = NULL;

    CMDC_TEST_DECLARE_FUNC(("Cmdc_GetStringFromHandle"));

    if (SYSTEMSTRING_GetByteLength(hdl, SYSTEMSTRING_ENCODING_UTF8, &lBytelength) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_TEST_ERROR(("SYSTEMSTRING_GetByteLength failed"));
    }
    else if (lBytelength == 0)
    {
        CMDC_TEST_ERROR(("String is NULL"));
    }
    else
    {
        if ((lStr = (uint8_t*)malloc((lBytelength + 1))) == NULL)
        {
            CMDC_TEST_ERROR(("malloc failed; size = %d", (lBytelength + 1)));
        }
        else
        {
            if (SYSTEMSTRING_GetBytes(hdl, SYSTEMSTRING_ENCODING_UTF8, lBytelength, &lActualLength, lStr) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_TEST_ERROR(("SYSTEMSTRING_GetBytes failed"));
                free(lStr);
                lStr = NULL;
            }
            else
            {
                if(*(lStr + lActualLength) != '\0')
                {
                    *(lStr + lActualLength) = '\0';
                }
                *string = lStr;
                lStatus = CMDC_API_STATUS_OK;
            }
        }
    }

    CMDC_TEST_FUNC_EXIT (lStatus);
    return lStatus;
}

void printSystemString(char *str, SYSTEMSTRING_Handle hdl)
{
    uint8_t *lTempStr;

    CMDC_TEST_DECLARE_FUNC(("printSystemString"));

    if(Cmdc_GetStringFromHandle(hdl, &lTempStr) != CMDC_API_STATUS_OK)
    {
        CMDC_TEST_ERROR(("Cmdc_GetStringFromHandle failed"));
    }
    else
    {
        CMDC_TEST_DEBUG(("%s:%s", str, lTempStr));
        free(lTempStr);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void PrintMedia(CMDC_API_Media_t *media)
{
    uint8_t *lTempStr;
    CMDC_TEST_DECLARE_FUNC(("PrintMedia"));

    if(media->mediaUri != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("mediaUri", media->mediaUri);
    }

    if(media->promoText!= SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("promoText", media->promoText);
    }

    if(media->mediaUri != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("mimeType", media->mimeType);
    }

    if(media->mediaType != CMDC_API_MEDIA_TYPE_UNDEF)
    {
        CMDC_TEST_DEBUG(("mediaType: %d", media->mediaType));

        /* print if it is trailer */
        if( media->mediaType == CMDC_API_MEDIA_TYPE_TRAILER)
        {

            /* allocate memory for temp. buffer */
            if ((lTempStr = (uint8_t*)malloc((SYSTEMLOCATOR_MAX_SIZE_VOD_TRAILER + 1))) == NULL)
            {
                CMDC_TEST_ERROR(("malloc failed; size = %d", (SYSTEMLOCATOR_MAX_SIZE_VOD_TRAILER + 1)));
            }
            else
            {
                SYSTEMLOCATOR_GetStringProperty(media->trailer,
                                                SYSTEMLOCATOR_PROPID_S_MEDIA_URI,
                                                SYSTEMLOCATOR_MAX_SIZE_VOD_TRAILER,
                                                lTempStr);
                CMDC_TEST_DEBUG((" Media Trailer : %s", lTempStr));
            }

            /* free the memory */
            free(lTempStr);
        }
    }
    else
    {
        printSystemString("Media Uri", media->mediaUri);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void PrintErrorResponse(CMDC_API_Error_Response_t *errorResponse)
{
    uint32_t lCount;
    uint8_t  lTempStr[100];

    CMDC_TEST_DECLARE_FUNC(("PrintErrorResponse"));

    CMDC_TEST_DEBUG(("errorId: %d", errorResponse->errorId));
    CMDC_TEST_DEBUG(("errorSource: %d", errorResponse->errorSource));
    CMDC_TEST_DEBUG(("num_of_description: %d", errorResponse->num_of_description));
    for(lCount = 0U; lCount < errorResponse->num_of_description; lCount++)
    {
        sprintf((char *)lTempStr, "errorDescription[%d]:", lCount);
        printSystemString((char *)lTempStr, errorResponse->description[lCount]);
    }
}

void PrintClassification(CMDC_API_Classification_t *classification)
{
    uint16_t counter = 0;
    uint8_t  lClassificationId[CMDC_TEST_MAX_SYSLOC_STRING_SIZE];
    uint8_t  lParentClassificationId[CMDC_TEST_MAX_SYSLOC_STRING_SIZE];
    uint8_t  lTempStr[100];
    uint8_t  *lBarkerChannelURI;
  
    CMDC_TEST_DECLARE_FUNC(("PrintClassification"));
    
    if(classification->id != SYSTEMLOCATOR_NULL_HANDLE)
    {
       if(SYSTEMLOCATOR_GetStringProperty(classification->id,
                                           SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                           CMDC_TEST_MAX_SYSLOC_STRING_SIZE,
                                           lClassificationId))
        {
            CMDC_TEST_DEBUG(("id:%s", lClassificationId));
        }
    }

    if(classification->type != CMDC_API_CLASSIFCATION_TYPE_UNDEF)
    {
        CMDC_TEST_DEBUG(("type:%d", classification->type));
    }
    
    if(classification->sort != CMDC_API_SORT_TYPE_UNDEF)
    {
        CMDC_TEST_DEBUG(("sort:%d", classification->sort));

    }

    if(classification->sortDirection != CMDC_API_DIRECTION_UNDEF)
    {
        CMDC_TEST_DEBUG(("sortDirection:%d", classification->sortDirection));
    }

    if(classification->num_of_filters != 0)
    {
        CMDC_TEST_DEBUG(("number of filters:%d", classification->num_of_filters));
    }

    if(classification->num_of_filters > 0)
    {
        for(counter = 0; counter < classification->num_of_filters; counter++)
        {
            sprintf((char *)lTempStr, "filters[%d].displayName", counter);
            printSystemString((char *)lTempStr, classification->filters[counter].displayName);
            CMDC_TEST_DEBUG(("filters[%d].queryParameter.queryParamType = %d", counter, classification->filters[counter].queryParameter.queryParamType));
            if(classification->filters[counter].queryParameter.queryParamType == CMDC_API_QUERY_PARAM_TYPE_FACET)
            {
                CMDC_TEST_DEBUG(("filters[%d].queryParameter.facet = %d", counter, classification->filters[counter].queryParameter.queryParam.facet.facetType));
            }
        }
    }

    if(classification->rootType != CMDC_API_CLASSIFICATION_ROOT_TYPE_UNDEF)
    {
        CMDC_TEST_DEBUG(("rootType:%d", classification->rootType));
    }

    if(classification->name != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("Name", classification->name);
    }
   
    if(classification->num_of_barker_channels != -1)
    {
        CMDC_TEST_DEBUG(("number of barker channels:%d", classification->num_of_barker_channels));
    }
    
    if(classification->num_of_barker_channels > 0)
    {
        for(counter = 0; counter < classification->num_of_barker_channels; counter++)
        if(classification->num_of_barker_channels > 0)
        {
            for(counter = 0; counter < classification->num_of_barker_channels; counter++)
            {
                if(classification->barkerChannelList[counter] != SYSTEMLOCATOR_NULL_HANDLE)
                {
                    sprintf((char *)lTempStr, "barkerChannelList[%d]=", counter);
                    if(test_cmdc_GetChannelStrFromLocator(classification->barkerChannelList[counter], &lBarkerChannelURI))
                    {
                        CMDC_TEST_DEBUG(("%s:%s", lTempStr,lBarkerChannelURI));
                    }
                }
             }
        }
    }
    if(classification->numOfContents != 0)
    {
        CMDC_TEST_DEBUG(("number of contents:%d", classification->numOfContents));
    }

    if(classification->description != SYSTEMSTRING_NULL_HANDLE)
    {
        CMDC_TEST_DEBUG(("description:%s", classification->description));
    }

    if(classification->parentalRating != CMDC_API_PARENTAL_RATING_INVALID)
    {
        CMDC_TEST_DEBUG(("parentalRating:%d", classification->parentalRating));
    }

    if(classification->parentClassificationId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        if(SYSTEMLOCATOR_GetStringProperty(classification->parentClassificationId ,
                                          SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                          CMDC_TEST_MAX_SYSLOC_STRING_SIZE,
                                          lParentClassificationId))
        {
            CMDC_TEST_DEBUG(("parentClassificationId:%s", lParentClassificationId));
        }
    }

   if(classification->num_of_media != 0)
    {
        CMDC_TEST_DEBUG(("number of media:%d", classification->num_of_media));
    }

    if(classification->num_of_media > 0)
    {
        for(counter = 0; counter < classification->num_of_media; counter++)
        {
            PrintMedia(&classification->media[0]);
        }
    }

    if(classification->leaf != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("leaf:%s", CMDC_TEST_CHECK_BOOLEAN(classification->leaf)));
    }

    if(classification->adult != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("adult:%s", CMDC_TEST_CHECK_BOOLEAN(classification->adult)));
    }

    if(classification->hidden != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("hidden:%d", CMDC_TEST_CHECK_BOOLEAN(classification->hidden)));
    }

    if(classification->isDefault != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("isDefault:%d", CMDC_TEST_CHECK_BOOLEAN(classification->isDefault)));
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void PrintExpandedClassification(CMDC_API_Expanded_Classification_t *expandedClassification)
{
    uint16_t num_of_expanded_classifications = 0;
    uint16_t counter = 0;
    CMDC_API_Expanded_Classification_t *ptr_Expanded_Response2 = NULL;

    CMDC_TEST_DECLARE_FUNC(("PrintExpandedClassification"));

    if(expandedClassification != NULL)
    {
        PrintClassification(&expandedClassification->classification);

        if(expandedClassification->num_of_expanded_classifications != 0)
        {
            num_of_expanded_classifications = expandedClassification->num_of_expanded_classifications;
            for(counter = 0; counter < num_of_expanded_classifications; counter++)
            {
                ptr_Expanded_Response2 = &expandedClassification->expanded_classifications[counter];
                CU_ASSERT_NOT_EQUAL(ptr_Expanded_Response2, NULL);
                PrintExpandedClassificationResponse(ptr_Expanded_Response2);
            }
        }
    }
    CMDC_TEST_FUNC_EXIT (0);
}

void PrintBasicContent(CMDC_API_Basic_Content_t *basicContent)
{
    uint16_t counter = 0;
    uint8_t  lContentId[CMDC_TEST_MAX_SYSLOC_STRING_SIZE];
    uint8_t  lContentInstanceId[CMDC_TEST_MAX_SYSLOC_STRING_SIZE];

    CMDC_TEST_DECLARE_FUNC(("PrintBasicContent"));

    if(basicContent->id != SYSTEMLOCATOR_NULL_HANDLE)
    {
       if(SYSTEMLOCATOR_GetStringProperty(basicContent->id,
                                          SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                          CMDC_TEST_MAX_SYSLOC_STRING_SIZE,
                                          lContentId))
            CMDC_TEST_DEBUG(("id:%s", lContentId));
    }

    if(basicContent->type != CMDC_API_CONTENT_TYPE_UNDEF)
    {
        CMDC_TEST_DEBUG(("content type:%s", (basicContent->type == CMDC_API_CONTENT_TYPE_INSTANCE)? "Instance":"Group"));
    }

    if(basicContent->adult != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("adult:%s", CMDC_TEST_CHECK_BOOLEAN(basicContent->adult)));
    }

    if(basicContent->source != CMDC_API_CONTENT_SOURCE_UNDEF)
    {
        CMDC_TEST_DEBUG(("content source:%d", basicContent->source));
    }

    if(basicContent->parentalRating != CMDC_API_PARENTAL_RATING_INVALID)
    {
        CMDC_TEST_DEBUG(("parentalRating:%d", basicContent->parentalRating));
    }

    if(basicContent->id != SYSTEMLOCATOR_NULL_HANDLE)
    {
       if(SYSTEMLOCATOR_GetStringProperty(basicContent->id,
                                          SYSTEMLOCATOR_PROPID_S_IMI_URI,
                                          CMDC_TEST_MAX_SYSLOC_STRING_SIZE,
                                          lContentInstanceId))
       CMDC_TEST_DEBUG(("instanceId:%s", lContentInstanceId));
    }

    if(basicContent->num_of_media > 0)
    {
        for(counter = 0; counter < basicContent->num_of_media; counter++)
        {
            PrintMedia(&basicContent->media[0]);
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
}


void PrintContent(CMDC_API_Content_t *content)
{
    uint16_t counter = 0;
    uint8_t  *lChannelURI;
    uint8_t  lParentGroupId[CMDC_TEST_MAX_SYSLOC_STRING_SIZE];

    CMDC_TEST_DECLARE_FUNC(("PrintContent"));

    PrintBasicContent(&content->basicContent);

    if(content->uri != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("uri", content->title);
    }

    if(content->title != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("title", content->title);
    }

    if(content->score != CMDC_API_CONTENT_GROUP_TYPE_UNDEF)
    {
        CMDC_TEST_DEBUG(("score:%d", content->score));
    }

    if(content->genre != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("genre", content->genre);
    }

    if(content->locator != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("locator", content->locator);
    }

    if(content->seriesId != CMDC_API_CONTENT_GROUP_TYPE_UNDEF)
    {
        CMDC_TEST_DEBUG(("seriesId:%d", content->seriesId));
    }

    if(content->channel != SYSTEMLOCATOR_NULL_HANDLE)
    {
        if(test_cmdc_GetChannelStrFromLocator(content->channel, &lChannelURI))
        {
            CMDC_TEST_DEBUG(("channel:%s", lChannelURI));
        }
    }

    CMDC_TEST_DEBUG(("duration:%d", content->duration));

    if(content->mixSource != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("mixSource:%s", CMDC_TEST_CHECK_BOOLEAN(content->mixSource)));
    }

    if(content->groupType != CMDC_API_CONTENT_GROUP_TYPE_UNDEF)
    {
        CMDC_TEST_DEBUG(("groupType:%d", content->groupType));
    }

    if(content->episodeTitle != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("episodeTitle", content->episodeTitle);
    }

    CMDC_TEST_DEBUG(("seasonNumber:%d", content->seasonNumber));

    CMDC_TEST_DEBUG(("episodeNumber:%d", content->episodeNumber));

    if(content->mixContentId != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("mixContentId:%s", CMDC_TEST_CHECK_BOOLEAN(content->mixContentId)));
    }
    if(content->channelLogoURL != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("channelLogoURL", content->channelLogoURL);
    }

    CMDC_TEST_DEBUG(("numOfMembers:%d", content->numOfMembers));

    if(content->collapsingLocator != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("collapsingLocator", content->collapsingLocator);
    }

    CMDC_TEST_DEBUG(("broadcastDateTime:%d", content->broadcastDateTime));

    if(content->broadcasterLogoURL != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("broadcasterLogoURL", content->broadcasterLogoURL);
    }

    if(content->parentGroupId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        if(SYSTEMLOCATOR_GetStringProperty(content->channel,
                                          SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                          CMDC_TEST_MAX_SYSLOC_STRING_SIZE,
                                          lParentGroupId))
            CMDC_TEST_DEBUG(("parentGroupId:%s", lParentGroupId));
    }

    PrintDefaultProduct(&content->defaultProduct);

    if(content->num_of_products != 0)
    {
        CMDC_TEST_DEBUG(("number of products:%d", content->num_of_products));
    }

    for(counter = 0; counter < content->num_of_products; counter++)
    {
       PrintDetailedProduct(&content->products[counter]);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void PrintCredit(CMDC_API_Credit_t *credit)
{
    CMDC_TEST_DECLARE_FUNC(("PrintCredit"));

    if(credit->creditClassification != CMDC_API_CREDIT_TYPE_UNDEF)
    {
        CMDC_TEST_DEBUG(("creditClassification:%d", credit->creditClassification));
    }

    if(credit->personTitle != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("personTitle", credit->personTitle);
    }

    if(credit->personGivenName != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("personGivenName", credit->personGivenName);
    }

    if(credit->personFamilyName != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("personFamilyName", credit->personFamilyName);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void PrintDetailedContent(CMDC_API_Detailed_Content_t *detailedContent)
{
    uint16_t counter = 0;
    uint8_t  lTemp[100];

    CMDC_TEST_DECLARE_FUNC(("PrintDetailedContent"));

    PrintContent(&detailedContent->content);

    if(detailedContent->hdcp != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("hdcp:%s", CMDC_TEST_CHECK_BOOLEAN(detailedContent->hdcp)));
    }

    if(detailedContent->synopsis != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("synopsis", detailedContent->synopsis);
    }

    CMDC_TEST_DEBUG(("starRating:%d", detailedContent->starRating));

    if(detailedContent->audioType != CMDC_API_AUDIO_TYPE_UNDEF)
    {
        CMDC_TEST_DEBUG(("audioType:%d", detailedContent->audioType));
    }

    if(detailedContent->macrovision != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("macrovision:%s", CMDC_TEST_CHECK_BOOLEAN(detailedContent->macrovision)));
    }

    if(detailedContent->aspectRatio != CMDC_API_ASPECT_RATIO_UNDEF)
    {
        CMDC_TEST_DEBUG(("aspectRatio:%d", detailedContent->aspectRatio));
    }

    if(detailedContent->videoFormat != CMDC_API_CONTENT_VIDEO_FORMAT_UNDEF)
    {
        CMDC_TEST_DEBUG(("videoFormat:%d", detailedContent->videoFormat));
    }

    if(detailedContent->broadcaster != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("broadcaster", detailedContent->broadcaster);
    }

    CMDC_TEST_DEBUG(("endAvailability:%d", detailedContent->endAvailability));

    if(detailedContent->copyProtection != CMDC_API_COPY_PROTECTION_TYPE_UNDEF)
    {
        CMDC_TEST_DEBUG(("copyProtection:%d", detailedContent->copyProtection));
    }

    CMDC_TEST_DEBUG(("productionYear:%d", detailedContent->productionYear));

    CMDC_TEST_DEBUG(("num_of_audio_langs:%d", detailedContent->num_of_audio_langs));

    for(counter = 0; counter < detailedContent->num_of_audio_langs; counter++)
    {
        sprintf((char *)lTemp, "audioLanguages[%d]", counter);
        printSystemString((char *)lTemp, detailedContent->audioLangList[counter]);
    }

    if(detailedContent->audioDescription != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("audioDescription:%s", CMDC_TEST_CHECK_BOOLEAN(detailedContent->audioDescription)));
    }

    CMDC_TEST_DEBUG(("num_of_subtitle_lang:%d", detailedContent->num_of_subtitle_langs));

    for(counter = 0; counter < detailedContent->num_of_subtitle_langs; counter++)
    {
        sprintf((char *)lTemp, "subtitleLanguages[%d]", counter);
        printSystemString((char *)lTemp, detailedContent->subtitleLangList[counter]);
    }

    if(detailedContent->productionLocation != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("productionLocation", detailedContent->productionLocation);
    }

    CMDC_TEST_DEBUG(("num_of_credits:%d", detailedContent->num_of_credits));

    for(counter = 0; counter < detailedContent->num_of_credits; counter++)
    {
        PrintCredit(&detailedContent->credits[counter]);
    }
    CMDC_TEST_FUNC_EXIT (0);
}



void PrintTrigger(CMDC_API_Trigger_t *trigger)
{
    CMDC_TEST_DECLARE_FUNC(("PrintTrigger"));

    if(trigger->name != SYSTEMSTRING_NULL_HANDLE)
    {
        printSystemString("name", trigger->name);
    }

    if(trigger->threshold != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("threshold:%s", CMDC_TEST_CHECK_BOOLEAN(trigger->threshold)));
    }
    CMDC_TEST_FUNC_EXIT (0);
}

void PrintProposalCondition(CMDC_API_Proposal_Condition_t *proposalCond)
{
    CMDC_TEST_DECLARE_FUNC(("PrintProposalCondition"));

    CMDC_TEST_DEBUG(("proposalCond:%d", proposalCond->propConditionType));

    if(proposalCond->propConditionType == CMDC_API_PROPOSAL_CONDITION_TYPE_BUNDLE)
    {
        PrintBundleProposalCondition(proposalCond->propConditionInstance.bundlePropCondition);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void PrintBundleProposalCondition(CMDC_API_Bundle_Proposal_Condition_t *bundleProposalCond)
{
    uint8_t  lBundleProductId[CMDC_TEST_MAX_SYSLOC_STRING_SIZE];

    CMDC_TEST_DECLARE_FUNC(("PrintBundleProposalCondition"));

    if(bundleProposalCond->bundlePrice != (-1))
    {
        CMDC_TEST_DEBUG(("bundlePrice:%lld", bundleProposalCond->bundlePrice));
    }

    if(bundleProposalCond->bundleProductId != SYSTEMLOCATOR_NULL_HANDLE)
    {
        if(SYSTEMLOCATOR_GetStringProperty(bundleProposalCond->bundleProductId,
                                          SYSTEMLOCATOR_PROPID_S_PRODUCT_ID,
                                          CMDC_TEST_MAX_SYSLOC_STRING_SIZE,
                                          lBundleProductId))
        {
            CMDC_TEST_DEBUG(("lBundleProductId:%s", lBundleProductId));
        }
    }

    if(bundleProposalCond->bundleDescription != SYSTEMSTRING_NULL_HANDLE)
    {
       printSystemString("bundleDescription", bundleProposalCond->bundleDescription);
    }

    if(bundleProposalCond->currencySymbol != SYSTEMSTRING_NULL_HANDLE)
    {
       printSystemString("currencySymbol", bundleProposalCond->currencySymbol);
    }


    CMDC_TEST_FUNC_EXIT (0);
}

void PrintProposal(CMDC_API_Proposal_t *proposal)
{
    uint16_t counter = 0;
    uint8_t  lProductProposalId[CMDC_TEST_MAX_SYSLOC_STRING_SIZE];

    CMDC_TEST_DECLARE_FUNC(("PrintProposal"));

    if(proposal->id != SYSTEMLOCATOR_NULL_HANDLE)
    {

      if(SYSTEMLOCATOR_GetStringProperty(proposal->id,
                                          SYSTEMLOCATOR_PROPID_S_PRODUCT_ID,
                                          CMDC_TEST_MAX_SYSLOC_STRING_SIZE,
                                          lProductProposalId))
       {
           CMDC_TEST_DEBUG(("ProductId:%s", lProductProposalId));
       }

       if(SYSTEMLOCATOR_GetStringProperty(proposal->id,
                                           SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID,
                                           CMDC_TEST_MAX_SYSLOC_STRING_SIZE,
                                           lProductProposalId))
        {
            CMDC_TEST_DEBUG(("ProposalId:%s", lProductProposalId));
        }
    }

    if(proposal->name != SYSTEMSTRING_NULL_HANDLE)
    {
       printSystemString("name", proposal->name);
    }

    if(proposal->isDefault != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("isDefault:%s", CMDC_TEST_CHECK_BOOLEAN(proposal->isDefault)));
    }

    if(proposal->finalPrice != CMDC_API_PROPASAL_FINAL_PRICE_NOT_SET)
    {
        CMDC_TEST_DEBUG(("finalPrice:%lld", proposal->finalPrice));
    }

    if(proposal->priceDescription != SYSTEMSTRING_NULL_HANDLE)
    {
       printSystemString("priceDescription", proposal->priceDescription);
    }

    if(proposal->graphicUrl != SYSTEMSTRING_NULL_HANDLE)
    {
       printSystemString("graphicUrl", proposal->graphicUrl);
    }

    if(proposal->discountAmount != CMDC_API_PROPASAL_DISCOUNT_AMOUNT_NOT_SET)
    {
        CMDC_TEST_DEBUG(("discountAmount:%lld", proposal->discountAmount));
    }
    else if(proposal->discountPercentage != CMDC_API_PROPASAL_DISCOUNT_PERCENTAGE_NOT_SET)
    {
        CMDC_TEST_DEBUG(("discountPercentage:%lld", proposal->discountPercentage));
    }

    if(proposal->currencySymbol != SYSTEMSTRING_NULL_HANDLE)
    {
       printSystemString("currencySymbol", proposal->currencySymbol);
    }

    PrintProposalCondition(&proposal->proposalCondition);

    for(counter = 0; counter < proposal->numOfTriggerElements; counter++)
    {
        PrintTrigger(&proposal->triggers[counter]);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void PrintProduct(CMDC_API_Product_t *product)
{
    uint8_t  lProductId[CMDC_TEST_MAX_SYSLOC_STRING_SIZE];
    uint32_t counter = 0U;

    CMDC_TEST_DECLARE_FUNC(("PrintProduct"));

    if(product->id != SYSTEMLOCATOR_NULL_HANDLE)
    {
        if(SYSTEMLOCATOR_GetStringProperty(product->id,
                                           SYSTEMLOCATOR_PROPID_S_PRODUCT_ID,
                                           CMDC_TEST_MAX_SYSLOC_STRING_SIZE,
                                           lProductId))
        {
            CMDC_TEST_DEBUG(("ProductId:%s", lProductId));
        }
    }

    if(product->type != CMDC_API_PRODUCT_TYPE_UNDEF)
    {
        CMDC_TEST_DEBUG(("type:%d", product->type));
    }

    if(product->price != CMDC_API_PRICE_NOT_SET)
    {
        CMDC_TEST_DEBUG(("price:%lld", product->price));
    }

    if(product->name != SYSTEMSTRING_NULL_HANDLE)
    {
       printSystemString("name", product->name);
    }

    if(product->isDefaultProduct != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("defaultProduct:%s", CMDC_TEST_CHECK_BOOLEAN(product->isDefaultProduct)));
    }

    if(product->entitled != CMDC_API_BOOLEAN_UNDEF)
    {
        CMDC_TEST_DEBUG(("entitled:%s", CMDC_TEST_CHECK_BOOLEAN(product->entitled)));
    }
    if(product->description != SYSTEMSTRING_NULL_HANDLE)
    {
       printSystemString("description", product->description);
    }

    if(product->rentalDuration != CMDC_API_RENTAL_DURATION_NOT_SET)
    {
        CMDC_TEST_DEBUG(("rentalDuration:%d", product->rentalDuration));
    }

    if(product->entitlementEnd != CMDC_API_PRODUCT_ENTITLEMENT_END_INVALID)
    {
        CMDC_TEST_DEBUG(("entitlementEnd:%d", product->entitlementEnd));
    }

    if(product->currencySymbol != SYSTEMSTRING_NULL_HANDLE)
    {
       printSystemString("currencySymbol", product->currencySymbol);
    }

    if(product->num_of_media > 0)
    {
        for(counter = 0; counter < product->num_of_media; counter++)
        {
            PrintMedia(&product->media[counter]);
        }
    }

    CMDC_TEST_FUNC_EXIT (0);
}

void PrintDefaultProduct(CMDC_API_Default_Product_t *defaultProduct)
{
    CMDC_TEST_DECLARE_FUNC(("PrintDefaultProduct"));

    PrintProduct(&defaultProduct->product);
    PrintProposal(&defaultProduct->proposal);

    CMDC_TEST_FUNC_EXIT (0);
}

void PrintDetailedProduct(CMDC_API_Detailed_Product_t *detailedProduct)
{
    uint16_t counter;

    CMDC_TEST_DECLARE_FUNC(("PrintDetailedProduct"));

    PrintProduct(&detailedProduct->product);

    for(counter = 0; counter < detailedProduct->num_of_proposals; counter++)
    {
        PrintProposal(&detailedProduct->proposals[counter]);
    }

    CMDC_TEST_FUNC_EXIT (0);
}

