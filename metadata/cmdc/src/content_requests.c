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
#include <string.h>
#include <memman_api.h>

#include "cmdc_api.h"
#include "cmdc_internal.h"
#include "cmdc_request.h"


#define CMDC_MAX_SYSLOC_STRING_SIZE         128U

extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;

static SYSTEM_STATUS Cmdc_FormContentFilterStr(CMDC_API_Retrieval_Type_t requestType, const CMDC_API_Content_Filter_Parameters_t *filterParameters, uint8_t *contentFilterStr);
static SYSTEM_STATUS Cmdc_FormSearchCriterionStr(const CMDC_API_Content_Search_Criterion_Type_t *searchCriterion, uint8_t *searchCriterionStr);
static bool Cmdc_CheckIfEmptyString(SYSTEMSTRING_Handle hdl);


SYSTEM_STATUS Cmdc_GetUrlForContentDetailRequest(const CMDC_API_Content_Detail_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_FAILED;
    uint16_t                    i = 0U;
    SYSTEMLANG_ISO639_CODE      lSysLangCode;
    uint32_t                    lCmdcCridImiLoop_Status = 0U;
    uint8_t                     lAppendString[CMDC_CONST_256_BYTES] = "";

    CMDC_FN_ENTRY("Cmdc_GetUrlForContentDetailRequest");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

    if((request->num_of_contentInstanceIds == 0U) || (request->profileId == SYSTEMSTRING_NULL_HANDLE))
    {
        CMDC_LOG_ERROR(("ContentInstanceIdList and profile id should be present"));
    }
    else
    {
        /*set  client ID */
        CMDC_URL_Strcat((char *)url, "/client/");
        if(Cmdc_FormClientId(request->profileId, lAppendString, CMDC_CONST_256_BYTES) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
        }
        CMDC_URL_Strcat((char *)url, (char *)lAppendString);

        /* Get contentIdList */
        CMDC_URL_Strcat((char *)url, "/content/");
        for (i = 0U; i < request->num_of_contentInstanceIds; i++)
        {
            if(Cmdc_AppendSysLocStringToUrl(request->contentInstanceIdList[i],
                                            SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                            (uint8_t *)"",
                                            url) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
            }
            else if(Cmdc_AppendSysLocStringToUrl(request->contentInstanceIdList[i],
                                                 SYSTEMLOCATOR_PROPID_S_IMI_URI,
                                                 (uint8_t *)"~",
                                                 url) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
            }
            else
            {
                  lCmdcCridImiLoop_Status++;
                /* Add "comma" after each contentId except for the last one */
                if (i != (request->num_of_contentInstanceIds - 1U))
                {
                    CMDC_URL_Strcat((char *)url, ",");
                }
            }
        }
        if(lCmdcCridImiLoop_Status <=  0U)
        {
            CMDC_LOG_ERROR(("CRID and IMI array is zero"));
        }
        else
        {
            CMDC_URL_Strcat((char *)url, "?");

            /* Get language if present*/
            if (request->lang != SYSTEMLANG_NONE)
            {
                if (SYSTEMLANG_GetIso639Code(request->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
                }
                else
                {
                    sprintf((char *)lAppendString, "lang=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
                    CMDC_URL_Strcat((char *)url, (char *)lAppendString);
                }
            }
            else
            {
                CMDC_LOG_INFO(("Language not present"));
            }

            /* Get Content size if present*/
            if (request->contentSize == CMDC_API_CONTENT_SIZE_STANDARD)
            {
                CMDC_URL_Strcat((char *)url, "&contentSize=standard");
            }
            else if(request->contentSize == CMDC_API_CONTENT_SIZE_DETAILED)
            {
                CMDC_URL_Strcat((char *)url, "&contentSize=detailed");
            }
            else
            {
                /* To keep Misra happy*/
            }

            /* Get Product retrieval type if present*/
            if (request->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT)
            {
                CMDC_URL_Strcat((char *)url, "&product=default");
                /* Default product Classification ID */
                (void)Cmdc_AppendSysLocStringToUrl(request->defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                   (const uint8_t *)"~", url);
            }
            else if (request->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL)
            {
                CMDC_URL_Strcat((char *)url, "&product=all");
            }
            else
            {
                /* To keep Misra happy */
            }

            CMDC_LOG_INFO(("URL for content detail request = %s", url));
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


static SYSTEM_STATUS Cmdc_FormSearchCriterionStr(const CMDC_API_Content_Search_Criterion_Type_t *searchCriterion, uint8_t *searchCriterionStr)
{
    SYSTEM_STATUS           lStatus   = CMDC_API_STATUS_OK;
    CMDC_API_Boolean_Type_t lCommaFlag = CMDC_API_BOOLEAN_FALSE;

    CMDC_FN_ENTRY("Cmdc_FormSearchCriterionStr");
    strcpy((char *)searchCriterionStr, "");

    if((searchCriterion->searchFieldType != CMDC_API_CONTENT_SEARCH_UNDEF)
        && (searchCriterion->searchString != SYSTEMSTRING_NULL_HANDLE))
    {
        if(searchCriterion->searchFieldType & CMDC_API_CONTENT_SEARCH_TITLE)
        {
            CMDC_URL_Strcat((char *)searchCriterionStr, "title");
            lCommaFlag = CMDC_API_BOOLEAN_TRUE;
        }

        if(searchCriterion->searchFieldType & CMDC_API_CONTENT_SEARCH_CAST)
        {
            if(lCommaFlag == CMDC_API_BOOLEAN_TRUE)
            {
                CMDC_URL_Strcat((char *)searchCriterionStr, ",cast");
            }
            else
            {
                CMDC_URL_Strcat((char *)searchCriterionStr, "cast");
                lCommaFlag = CMDC_API_BOOLEAN_TRUE;
            }
        }

        if(searchCriterion->searchFieldType & CMDC_API_CONTENT_SEARCH_SYNOPSIS)
        {
            if(lCommaFlag == CMDC_API_BOOLEAN_TRUE)
            {
                CMDC_URL_Strcat((char *)searchCriterionStr, ",synopsis");
            }
            else
            {
                CMDC_URL_Strcat((char *)searchCriterionStr, "synopsis");
            }
        }

        if(Cmdc_AppendSysStringToUrl(searchCriterion->searchString, (const uint8_t *)"~", searchCriterionStr) != CMDC_API_STATUS_OK)
        {
            if(Cmdc_CheckIfEmptyString(searchCriterion->searchString) == true)
            {
                CMDC_LOG_ERROR(("Appending only ~"));
                CMDC_URL_Strcat((char *)searchCriterionStr, "~");
            }
            else
            {
                CMDC_LOG_ERROR(("Cmdc_AppendSysStringToUrl failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
        }
    }
    else
    {
        lStatus = CMDC_API_STATUS_FAILED;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static bool Cmdc_CheckIfEmptyString(SYSTEMSTRING_Handle hdl)
{
    uint32_t lBytelength = 0U;
    bool     isEmpty = false;

    CMDC_FN_ENTRY("Cmdc_CheckIfEmptyString");

    if (SYSTEMSTRING_GetByteLength(hdl, SYSTEMSTRING_ENCODING_UTF8, &lBytelength) != SYSTEMSTRING_STATUS_OK)
    {
        CMDC_LOG_INFO(("SYSTEMSTRING_GetByteLength failed"));
    }
    else if(lBytelength == 0U)
    {
        isEmpty = true;
    }
    else
    {
        /*To keep misra happy */
    }

    CMDC_FN_EXIT(0);
    return isEmpty;
}

uint8_t *gFacetStrings[] =
{
    (uint8_t *)"source",
    (uint8_t *)"channel",
    (uint8_t *)"broadcaster",
    (uint8_t *)"genre",
    (uint8_t *)"price",
    (uint8_t *)"videoFormat",
    (uint8_t *)"broadcastDateTime",
    (uint8_t *)"audioLanguage"
};

static SYSTEM_STATUS Cmdc_FormContentFilterStr(CMDC_API_Retrieval_Type_t requestType,
                                               const CMDC_API_Content_Filter_Parameters_t *filterParameters,
                                               uint8_t *contentFilterStr)
{
    SYSTEM_STATUS               lStatus = CMDC_API_STATUS_OK;
    SYSTEMLANG_ISO639_CODE      lSysLangCode;
    uint8_t                     lAppendString[300];
    uint8_t                     *lChannelStr = NULL;
    uint32_t                    lCount = 0U;
    uint32_t                    lFacet;
    CMDC_API_Boolean_Type_t     lCommaFlag = CMDC_API_BOOLEAN_FALSE;
    uint8_t                     *lRegionId = NULL;
    uint8_t                     *lCatalogueId = NULL;

    CMDC_FN_ENTRY("Cmdc_FormContentFilterStr");

    strcpy((char *)contentFilterStr, (const char *)"");

    /* Language if present */
    if (filterParameters->lang != SYSTEMLANG_NONE)
    {
        if (SYSTEMLANG_GetIso639Code(filterParameters->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
        }
        else
        {
            sprintf((char *)lAppendString, "lang=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
            CMDC_URL_Strcat((char *)contentFilterStr, (const char *)lAppendString);
        }
    }

    /* Collapsing locator */
    (void)Cmdc_AppendSysStringToUrl(filterParameters->collapsingLocator, (const uint8_t *)"&collapsingLocator=", contentFilterStr);

    /* Classification ID */
    (void)Cmdc_AppendSysLocStringToUrl(filterParameters->classificationId, SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                       (const uint8_t *)"&classification=", contentFilterStr);

    /* Region Id */

    if(CMDC_API_STATUS_OK == CMDC_getRegionId(&lRegionId))
    {
        if(filterParameters->setRegionId == CMDC_API_BOOLEAN_TRUE)
        {
            CMDC_URL_Strcat((char *)contentFilterStr, "&region=");
            CMDC_URL_Strcat((char *)contentFilterStr, (char *)lRegionId);

        }

        CMDC_FREE(lRegionId);
    }

    if(CMDC_API_STATUS_OK == CMDC_getCatalogueId(&lCatalogueId))
    {
        if(strcmp((char *)lCatalogueId, "") != 0)
        {
            CMDC_URL_Strcat((char *)contentFilterStr, "&catalogueId=" );
            CMDC_URL_Strcat((char *)contentFilterStr, (char *)lCatalogueId);
        }
        
        CMDC_FREE(lCatalogueId);
    }
    /* Adult flag*/
    if(filterParameters->adult == CMDC_API_BOOLEAN_TRUE)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&adult=true");
    }
    else if(filterParameters->adult == CMDC_API_BOOLEAN_FALSE)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&adult=false");
    }
    else
    {
        CMDC_LOG_INFO(("\"adult\" flag not present"));
    }

    /*Parental rating*/
    if(filterParameters->parentalRating != CMDC_API_PARENTAL_RATING_INVALID)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&parentalRating=");
        sprintf((char *)lAppendString, "%d", filterParameters->parentalRating);
        CMDC_URL_Strcat((char *)contentFilterStr, (const char *)lAppendString);
    }

    /* Source */
    if(filterParameters->source != CMDC_API_CONTENT_SOURCE_UNDEF)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&source=");
        switch(filterParameters->source)
        {
            case CMDC_API_CONTENT_SOURCE_VOD:
                CMDC_URL_Strcat((char *)contentFilterStr, "vod");
                break;

            case CMDC_API_CONTENT_SOURCE_WIDGET:
                CMDC_URL_Strcat((char *)contentFilterStr, "widget");
                break;

            case CMDC_API_CONTENT_SOURCE_LTV:
                CMDC_URL_Strcat((char *)contentFilterStr, "ltv");
                break;

            default:
                break;
        }
    }

    /* channel */
    if(filterParameters->channel != SYSTEMLOCATOR_NULL_HANDLE)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&channel=");

        if(Cmdc_GetChannelStrFromLocator(&filterParameters->channel, 1U, &lChannelStr) == CMDC_API_STATUS_OK)
        {
            CMDC_URL_Strcat((char *)contentFilterStr, (char *)lChannelStr);
            CMDC_FREE(lChannelStr);
        }
        else
        {
            CMDC_LOG_ERROR(("Cmdc_GetChannelStrFromLocator failed"));
        }
    }

    /*Broadcaster*/
    (void)Cmdc_AppendSysStringToUrl(filterParameters->broadcaster, (const uint8_t *)"&broadcaster=", contentFilterStr);

    /* Genre */
    (void)Cmdc_AppendSysStringToUrl(filterParameters->genre, (const uint8_t *)"&genre=", contentFilterStr);

    if(filterParameters->starRating != CMDC_API_CONTENT_STAR_RATING_INVALID)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&starRating=");
        sprintf((char *)lAppendString, "%d", filterParameters->starRating);
        CMDC_URL_Strcat((char *)contentFilterStr, (const char *)lAppendString);
    }

    /* Video Format */
    if(filterParameters->videoFormat != CMDC_API_CONTENT_VIDEO_FORMAT_UNDEF)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&videoFormat=");
        switch(filterParameters->videoFormat)
        {
            case CMDC_API_CONTENT_VIDEO_FORMAT_SD:
                CMDC_URL_Strcat((char *)contentFilterStr, "sd");
                break;

            case CMDC_API_CONTENT_VIDEO_FORMAT_HD:
                CMDC_URL_Strcat((char *)contentFilterStr, "hd");
                break;

            case CMDC_API_CONTENT_VIDEO_FORMAT_3D:
                CMDC_URL_Strcat((char *)contentFilterStr, "3d");
                break;
            
            default:
                break;
        }
    }

    /* Broadcast date time windows */
    if(filterParameters->num_of_broadcastDateTimes > 0U)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&broadcastDateTime=");
        sprintf((char *)lAppendString, "%lld~%lld", ((xuint64_t)filterParameters->broadcastDateTimeArr[0].startDateTime * 1000U),
                                                    ((xuint64_t)filterParameters->broadcastDateTimeArr[0].endDateTime * 1000U));
        CMDC_URL_Strcat((char *)contentFilterStr, (const char *)lAppendString);

        for(lCount = 1U; lCount < filterParameters->num_of_broadcastDateTimes; lCount++)
        {
            sprintf((char *)lAppendString, ",%lld~%lld", ((xuint64_t)filterParameters->broadcastDateTimeArr[lCount].startDateTime * 1000U),
                                                       ((xuint64_t)filterParameters->broadcastDateTimeArr[lCount].endDateTime * 1000U));
            CMDC_URL_Strcat((char *)contentFilterStr, (const char *)lAppendString);
        }
    }

    if(filterParameters->priceFilter != CMDC_API_PRICE_FILTER_UNDEF)
    {
        if(filterParameters->priceFilter == CMDC_API_PRICE_FILTER_PAY)
        {
            CMDC_URL_Strcat((char *)contentFilterStr, "&price=pay");
        }
        else if(filterParameters->priceFilter == CMDC_API_PRICE_FILTER_FREE)
        {
            CMDC_URL_Strcat((char *)contentFilterStr, "&price=free");
        }
        else
        {
            /*To keep Misra happy*/
        }
    }

    if((requestType == CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH) ||
       (requestType == CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST))
    {
        /* Facets */
        if(filterParameters->facetType != CMDC_API_CONTENT_FACET_UNDEF)
        {
            CMDC_URL_Strcat((char *)contentFilterStr, "&facet=");
            lCommaFlag = CMDC_API_BOOLEAN_FALSE;
            for(lCount = 0U, (lFacet = 1U); lFacet < CMDC_API_CONTENT_FACET_ALL; lCount++, (lFacet *= 2U))
            {
                if(lFacet != CMDC_API_CONTENT_FACET_BROADCAST_DATETIME)
                {
                    if(filterParameters->facetType & lFacet)
                    {
                        if(lCommaFlag == CMDC_API_BOOLEAN_TRUE)
                        {
                            CMDC_URL_Strcat((char *)contentFilterStr, ",");
                        }
                        else
                        {
                            lCommaFlag = CMDC_API_BOOLEAN_TRUE;
                        }
                        CMDC_URL_Strcat((char *)contentFilterStr, (const char *)gFacetStrings[lCount]);
                    }
                }
            }
        }

        if(filterParameters->facetType & CMDC_API_CONTENT_FACET_BROADCAST_DATETIME)
        {
            if((filterParameters->num_of_facet_broadcastDateTimes > 0U) &&
               (filterParameters->facetBroadcastDateTimeArr != NULL))
            {
                if(lCommaFlag == CMDC_API_BOOLEAN_TRUE)
                {
                    CMDC_URL_Strcat((char *)contentFilterStr, ",broadcastDateTime~");
                }
                else
                {
                    CMDC_URL_Strcat((char *)contentFilterStr, "broadcastDateTime~");
                }

                sprintf((char *)lAppendString, "%lld~%lld", ((xuint64_t)filterParameters->facetBroadcastDateTimeArr[0].startDateTime * 1000U),
                                                            ((xuint64_t)filterParameters->facetBroadcastDateTimeArr[0].endDateTime * 1000U));
                CMDC_URL_Strcat((char *)contentFilterStr, (const char *)lAppendString);

                for(lCount = 1U; lCount < filterParameters->num_of_facet_broadcastDateTimes; lCount++)
                {
                    sprintf((char *)lAppendString, ",%lld~%lld", ((xuint64_t)filterParameters->facetBroadcastDateTimeArr[lCount].startDateTime * 1000U),
                                                                 ((xuint64_t)filterParameters->facetBroadcastDateTimeArr[lCount].endDateTime * 1000U));
                    CMDC_URL_Strcat((char *)contentFilterStr, (const char *)lAppendString);
                }
            }
            else
            {
                CMDC_LOG_ERROR(("facetBroadcastDateTimeArr is NULL"));
            }
        }

        /* Sort type */
        if(filterParameters->sort != CMDC_API_SORT_TYPE_UNDEF)
        {
            switch(filterParameters->sort)
            {
                case CMDC_API_SORT_TYPE_ALPHA:
                    CMDC_URL_Strcat((char *)contentFilterStr, "&sort=alpha");
                    break;

                case CMDC_API_SORT_TYPE_RELEVANCY:
                    if (filterParameters->relevancyRules != SYSTEMSTRING_NULL_HANDLE )
                    {
                        (void)Cmdc_AppendSysStringToUrl(filterParameters->relevancyRules, (const uint8_t *)"&sort=relevancy~", contentFilterStr);
                    }
                    else
                    {
                        CMDC_LOG_ERROR(("RelevancyRules are empty"));
                    }
                    break;

                case CMDC_API_SORT_TYPE_SEQ:
                    CMDC_URL_Strcat((char *)contentFilterStr, "&sort=seq");
                    break;


                case CMDC_API_SORT_TYPE_BROADCASTDATETIME:
                    CMDC_URL_Strcat((char *)contentFilterStr, "&sort=broadcastDateTime");
                    break;

                default:
                    CMDC_LOG_ERROR(("Default: Sort type is wrong"));
                    break;
            }
        }

        /* Content size */
        if(filterParameters->contentSize != CMDC_API_CONTENT_SIZE_UNDEF)
        {
            if(filterParameters->contentSize == CMDC_API_CONTENT_SIZE_STANDARD)
            {
                CMDC_URL_Strcat((char *)contentFilterStr, "&contentSize=standard");
            }
            else if(filterParameters->contentSize == CMDC_API_CONTENT_SIZE_DETAILED)
            {
                CMDC_URL_Strcat((char *)contentFilterStr, "&contentSize=detailed");
            }
            else
            {
                /*To keep misra happy */
            }
        }

        /* Product retrieval type */
        if(filterParameters->productRetrievalType != CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF)
        {
            if(filterParameters->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT)
            {
                CMDC_URL_Strcat((char *)contentFilterStr, "&product=default");
            }
            else if(filterParameters->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL)
            {
                CMDC_URL_Strcat((char *)contentFilterStr, "&product=all");
            }
            else
            {
                /*To keep misra happy */
            }

            /* Add the "set listing" property if needed */
            if(filterParameters->productRetrievalPropertySet == CMDC_API_PRODUCT_PROPERTY_SET_LISTING)
            {
                CMDC_URL_Strcat((char *)contentFilterStr, ",listing");
            }

            if(filterParameters->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT)
            {
                /* Default product Classification ID */
                (void)Cmdc_AppendSysLocStringToUrl(filterParameters->defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                   (const uint8_t *)"~", contentFilterStr);
            }
        }
    }

    /* Locator */
    (void)Cmdc_AppendSysStringToUrl(filterParameters->locator, (const uint8_t *)"&locator=", contentFilterStr);

    if(filterParameters->direction == CMDC_API_DIRECTION_BACKWARD)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&direction=backward");
    }

    /* skip index */
    if(filterParameters->skipIndex != CMDC_API_CONTENT_SKIP_INDEX_INVALID)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&skipIndex=");
        sprintf((char *)lAppendString, "%d", filterParameters->skipIndex);
        CMDC_URL_Strcat((char *)contentFilterStr, (const char *)lAppendString);
    }

    if(filterParameters->count != CMDC_API_CONTENT_COUNT_INVALID)
    {
        if(filterParameters->count <= 255U)
        {
            CMDC_URL_Strcat((char *)contentFilterStr, "&count=");
            sprintf((char *)lAppendString, "%d", filterParameters->count);
            CMDC_URL_Strcat((char *)contentFilterStr, (const char *)lAppendString);
        }
        else
        {
            CMDC_LOG_WARN(("Count value is not in the range 0 to 255, value = %d", filterParameters->count));
        }
    }


    /*append search criterion */
    if(filterParameters->searchCriterion != NULL)
    {
        if(Cmdc_FormSearchCriterionStr(filterParameters->searchCriterion, lAppendString) != CMDC_API_STATUS_FAILED)
        {
            CMDC_URL_Strcat((char *)contentFilterStr, "&searchCriterion=");
            CMDC_URL_Strcat((char *)contentFilterStr, (const char *)lAppendString);
        }
    }

    if(filterParameters->excludeGroups == CMDC_API_BOOLEAN_TRUE)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&excludeGroups=true");
    }
    else if(filterParameters->excludeGroups == CMDC_API_BOOLEAN_FALSE)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&excludeGroups=false");
    }
    else
    {
        CMDC_LOG_INFO(("excludeGroups property not present"));
    }

    if(filterParameters->audioLang != SYSTEMLANG_NONE)
    {
        if (SYSTEMLANG_GetIso639Code(filterParameters->audioLang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
        }
        else
        {
            sprintf((char *)lAppendString, "&audioLanguage=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
            CMDC_URL_Strcat((char *)contentFilterStr, (const char *)lAppendString);
        }
    }
    
    if(filterParameters->collapse == CMDC_API_BOOLEAN_FALSE)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&collapse=false");
    }
    else if(filterParameters->collapse == CMDC_API_BOOLEAN_TRUE)
    {
        CMDC_URL_Strcat((char *)contentFilterStr, "&collapse=true");
    }
    else
    {
        CMDC_LOG_INFO(("collapse property not present"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_GetUrlForContentSearchRequest(const CMDC_API_Content_Search_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint8_t         *lAppendString = NULL;

    CMDC_FN_ENTRY("Cmdc_GetUrlForContentSearchRequest");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

    lAppendString = CMDC_MALLOC(CMDC_MAX_URL_LEN);

    if (lAppendString == NULL)
    {
        CMDC_LOG_ERROR(("Cannot allocate buffer"));
    }
    /*check clientId if it exists */
    else if(request->profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        if(Cmdc_FormClientId(request->profileId, lAppendString, CMDC_MAX_URL_LEN) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
        }
        else
        {
            CMDC_URL_Strcat((char *)url, "/client/");
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            /*append search criterion */
            if(Cmdc_FormSearchCriterionStr(&request->searchCriterion, lAppendString) != CMDC_API_STATUS_FAILED)
            {
                CMDC_URL_Strcat((char *)url, "/content/search/");
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
                CMDC_URL_Strcat((char *)url, "?");
            }
            else
            {
                /*Becomes Content List request */
                CMDC_URL_Strcat((char *)url, "/content?");
            }

            if(Cmdc_FormContentFilterStr(CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH,
                                         &request->filterParameters,
                                         lAppendString) != CMDC_API_STATUS_FAILED)
            {
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
                lStatus = CMDC_API_STATUS_OK;
            }
            else
            {
                CMDC_LOG_ERROR(("Cmdc_FormContentFilterStr failed"));
            }
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Profile Id is missing"));
    }

    if (lAppendString != NULL)
    {
        CMDC_FREE(lAppendString);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_GetUrlForContentSuggestionRequest(const CMDC_API_Content_Suggestion_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint8_t       lAppendString[512];

    CMDC_FN_ENTRY("Cmdc_GetUrlForContentSuggestionRequest");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

    /*append search criterion */
    if(Cmdc_FormSearchCriterionStr(&request->searchCriterion, lAppendString) != CMDC_API_STATUS_FAILED)
    {
        CMDC_URL_Strcat((char *)url, "/search/");
        CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
        CMDC_URL_Strcat((char *)url, "/content/suggest?");

        if(Cmdc_FormContentFilterStr(CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION,
                                     &request->filterParameters,
                                     lAppendString) != CMDC_API_STATUS_FAILED)
        {
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
            CMDC_LOG_INFO(("URL for content suggestion request = %s", url));
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}



SYSTEM_STATUS Cmdc_FormUrlForContentListRequest(const CMDC_API_Content_List_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint8_t         *lAppendString = NULL;

    CMDC_FN_ENTRY("Cmdc_GetUrlForContentListRequest");

    lAppendString = CMDC_MALLOC(CMDC_MAX_URL_LEN);
     /* Initialize url to empty string */
    strcpy((char *)url, "");

    if (lAppendString == NULL)
    {
        CMDC_LOG_ERROR(("Cannot allocate buffer"));
    }
    /*check clientId if it exists */
    else if(request->profileId != SYSTEMSTRING_NULL_HANDLE)
    {
        if(Cmdc_FormClientId(request->profileId, lAppendString, CMDC_MAX_URL_LEN) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
        }
        else
        {
            CMDC_URL_Strcat((char *)url, "/client/");
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            CMDC_URL_Strcat((char *)url, "/content");
            /*append content id*/
            if(request->contentId != SYSTEMLOCATOR_NULL_HANDLE)
            {
                (void)Cmdc_AppendSysLocStringToUrl(request->contentId, SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                   (const uint8_t *)"/", url);
                CMDC_URL_Strcat((char *)url, "/content");
            }

            CMDC_URL_Strcat((char *)url, "?");

            if(Cmdc_FormContentFilterStr(CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST,
                                         &request->filterParameters,
                                         lAppendString) != CMDC_API_STATUS_FAILED)
            {
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
            }
            else
            {
                CMDC_LOG_ERROR(("Cmdc_FormContentFilterStr failed"));
            }
            lStatus = CMDC_API_STATUS_OK;
        }
    }
    else
    {
        CMDC_LOG_ERROR(("Profile Id is invalid"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }

    if (lAppendString != NULL)
    {
        CMDC_FREE(lAppendString);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS Cmdc_GetUrlForContentGroupReq(const CMDC_API_Content_Group_Member_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS                                   lStatus = CMDC_API_STATUS_FAILED;
    uint8_t                                         lAppendString[CMDC_CONST_512_BYTES] = {0U};
    SYSTEMLANG_ISO639_CODE                          lSysLangCode;
    CMDC_API_Content_Group_Member_Request_t         *lContentGroupReq;
    uint8_t                                         *lRegionId = NULL;

    CMDC_FN_ENTRY("Cmdc_GetUrlForContentGroupReq");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

    do
    {
        lContentGroupReq = (CMDC_API_Content_Group_Member_Request_t *)request;
        if((lContentGroupReq->profileId == SYSTEMSTRING_NULL_HANDLE) ||
           (lContentGroupReq->groupId == SYSTEMLOCATOR_NULL_HANDLE))
        {
            CMDC_LOG_ERROR(("Mandatory params are missing"));
            break;
        }

        CMDC_URL_Strcat((char *)url, "/client/");
        if(Cmdc_FormClientId(lContentGroupReq->profileId, lAppendString, CMDC_CONST_512_BYTES) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
            break;
        }

        /*Append ProfileId*/
        CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

        /*Append group ID*/
        if(Cmdc_AppendSysLocStringToUrl(lContentGroupReq->groupId, SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID,
                                           (const uint8_t *)"/group/", url) != CMDC_API_STATUS_OK)
        {
            /* MSCQ1354003 if it's invalid group id then we appending the content id */
            if(Cmdc_AppendSysLocStringToUrl(lContentGroupReq->groupId, SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                               (const uint8_t *)"/group/", url) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl for classification failed[Invalid group/content id]"));
                break;
            }
        }

        CMDC_URL_Strcat((char *)url, "/content?");

        /* Append the language */
        if(lContentGroupReq->lang != SYSTEMLANG_NONE)
        {
            if (SYSTEMLANG_GetIso639Code(lContentGroupReq->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
            }
            else
            {
                sprintf((char *)lAppendString, "lang=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
            }
        }

        /* Append the setregion ID*/

        if(CMDC_API_STATUS_OK == CMDC_getRegionId(&lRegionId))
        {
            if(lContentGroupReq->setRegionId == CMDC_API_BOOLEAN_TRUE )
            {
                sprintf((char *)lAppendString, "&region=%s", lRegionId);
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
            }
            CMDC_FREE(lRegionId);
        }
        
        /* Content size */
        if(lContentGroupReq->contentSize != CMDC_API_CONTENT_SIZE_UNDEF)
        {
            if(lContentGroupReq->contentSize == CMDC_API_CONTENT_SIZE_STANDARD)
            {
                CMDC_URL_Strcat((char *)url, "&contentSize=standard");
            }
            else if(lContentGroupReq->contentSize == CMDC_API_CONTENT_SIZE_DETAILED)
            {
                CMDC_URL_Strcat((char *)url, "&contentSize=detailed");
            }
            else
            {
                /*To keep misra happy */
            }
        }

        /* Product retrieval type */
        if(lContentGroupReq->productRetrievalType != CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF)
        {
            if(lContentGroupReq->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT)
            {
                CMDC_URL_Strcat((char *)url, "&product=default");
            }
            else if(lContentGroupReq->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL)
            {
                CMDC_URL_Strcat((char *)url, "&product=all");
            }
            else
            {
                /*To keep misra happy */
            }

            /* Add the "set listing" property if needed */
            if(lContentGroupReq->productRetrievalPropertySet == CMDC_API_PRODUCT_PROPERTY_SET_LISTING)
            {
                CMDC_URL_Strcat((char *)url, ",listing");
            }

            if(lContentGroupReq->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT)
            {
                /* Default product Classification ID */
                (void)Cmdc_AppendSysLocStringToUrl(request->defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                   (const uint8_t *)"~", url);
            }
        }

        /* Locator */
        (void)Cmdc_AppendSysStringToUrl(lContentGroupReq->locator, (const uint8_t *)"&locator=", url);

        if(lContentGroupReq->direction == CMDC_API_DIRECTION_BACKWARD)
        {
            CMDC_URL_Strcat((char *)url, "&direction=backward");
        }

        /* skip index */
        if(lContentGroupReq->skipIndex != CMDC_API_CONTENT_SKIP_INDEX_INVALID)
        {
            CMDC_URL_Strcat((char *)url, "&skipIndex=");
            sprintf((char *)lAppendString, "%d", lContentGroupReq->skipIndex);
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
        }

        /* count */
        if(lContentGroupReq->count != CMDC_API_CONTENT_COUNT_INVALID)
        {
            CMDC_URL_Strcat((char *)url, "&count=");
            sprintf((char *)lAppendString, "%d", lContentGroupReq->count);
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
        }
        CMDC_LOG_INFO(("reached end"));
        lStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS Cmdc_GetUrlForContentNextGroupMemberRequest(const CMDC_API_Content_Next_Group_Member_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS             lStatus     = CMDC_API_STATUS_FAILED;
    uint8_t                   lAppendString[CMDC_CONST_256_BYTES] = {0U};
    SYSTEMLANG_ISO639_CODE    lSysLangCode;
    uint8_t                   *lRegionId = NULL;

    CMDC_FN_ENTRY("Cmdc_GetUrlForContentNextGroupMemberRequest");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

    if(request->profileId == SYSTEMSTRING_NULL_HANDLE)
    {
        CMDC_LOG_ERROR(("ContentInstanceIdList and profile id should be present"));
    }
    else
    {
        /*set  client ID */
        if(Cmdc_FormClientId(request->profileId, lAppendString, CMDC_CONST_256_BYTES) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
        }
        else
        {
            CMDC_URL_Strcat((char *)url, "/client/");
            CMDC_URL_Strcat((char *)url, (char *)lAppendString);

            if ((request->groupId == SYSTEMLOCATOR_ILLEGAL_HANDLE)
                    || (request->groupId == SYSTEMLOCATOR_NULL_HANDLE))
            {
                CMDC_LOG_ERROR(("Illegal handle = %d", request->groupId));
                lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            }
            else if(Cmdc_AppendSysLocStringToUrl(request->groupId, SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID,
                                                                                        (const uint8_t *)"/group/", url) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl for groupId failed"));
            }
            else
            {
                sprintf((char*)(url+strlen((char *)url)), "/memberNumber/%d/next/content?", request->memberNumber);

                /* Language if present */
                if (request->lang != SYSTEMLANG_NONE)
                {
                    if (SYSTEMLANG_GetIso639Code(request->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
                    }
                    else
                    {
                        sprintf((char *)lAppendString, "lang=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
                        CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
                    }
                }

                /* Region Id */
                if(request->setRegionId == CMDC_API_BOOLEAN_TRUE)
                {
                    CMDC_URL_Strcat((char *)url, "&region=");
                    if(CMDC_API_STATUS_OK == CMDC_getRegionId(&lRegionId))
                    {
                        CMDC_URL_Strcat((char *)url, (char *)lRegionId);
                        CMDC_FREE(lRegionId);
                    }
                }

                /* Content size */
                if(request->contentSize != CMDC_API_CONTENT_SIZE_UNDEF)
                {
                    if(request->contentSize == CMDC_API_CONTENT_SIZE_STANDARD)
                    {
                        CMDC_URL_Strcat((char *)url, "&contentSize=standard");
                    }
                    else if(request->contentSize == CMDC_API_CONTENT_SIZE_DETAILED)
                    {
                        CMDC_URL_Strcat((char *)url, "&contentSize=detailed");
                    }
                    else
                    {
                        /*To keep misra happy */
                    }
                }

                /* Product retrieval type */
                if(request->productRetrievalType != CMDC_API_PRODUCT_RETRIEVEL_TYPE_UNDEF)
                {
                    if(request->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT)
                    {
                        CMDC_URL_Strcat((char *)url, "&product=default");
                        /* Default product Classification ID */
                        (void)Cmdc_AppendSysLocStringToUrl(request->defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                           (const uint8_t *)"~", url);
                    }
                    else if(request->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL)
                    {
                        CMDC_URL_Strcat((char *)url, "&product=all");
                    }
                    else
                    {
                        /*To keep misra happy */
                    }
                }

                /* Locator */
                (void)Cmdc_AppendSysStringToUrl(request->locator, (const uint8_t *)"&locator=", url);

                /* Direction */
                if(request->direction == CMDC_API_DIRECTION_BACKWARD)
                {
                    CMDC_URL_Strcat((char *)url, "&direction=backward");
                }

                /* skip index */
                if(request->skipIndex != CMDC_API_CONTENT_SKIP_INDEX_INVALID)
                {
                    CMDC_URL_Strcat((char *)url, "&skipIndex=");
                    sprintf((char *)lAppendString, "%d", request->skipIndex);
                    CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
                }

                /* count */
                if(request->count != CMDC_API_CONTENT_COUNT_INVALID)
                {
                    CMDC_URL_Strcat((char *)url, "&count=");
                    sprintf((char *)lAppendString, "%d", request->count);
                    CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
                }
                lStatus = CMDC_API_STATUS_OK;
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_FormUrlForProductContentListRequest(const CMDC_API_Product_Content_List_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_FAILED;
    uint8_t                 *lAppendString = NULL;
    SYSTEMLANG_ISO639_CODE  lSysLangCode;


    CMDC_FN_ENTRY("Cmdc_GetUrlForContentListRequest");

    lAppendString = CMDC_MALLOC(CMDC_MAX_URL_LEN);
     /* Initialize url to empty string */
    strcpy((char *)url, "");

    if (lAppendString == NULL)
    {
        CMDC_LOG_ERROR(("Cannot allocate buffer"));
    }
    /*check clientId if it exists */
    else if(request->profileId == SYSTEMSTRING_NULL_HANDLE)
    {
        CMDC_LOG_ERROR(("Profile Id is invalid"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if(Cmdc_FormClientId(request->profileId, lAppendString, CMDC_MAX_URL_LEN) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
    }
    else
    {
        CMDC_URL_Strcat((char *)url, "/client/");
        CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

        if(request->productId == SYSTEMLOCATOR_NULL_HANDLE)
        {
            CMDC_LOG_ERROR(("productId is NULL"));
        }
        else if (Cmdc_AppendSysLocStringToUrl(request->productId, SYSTEMLOCATOR_PROPID_S_PRODUCT_ID,(const uint8_t *)"/product/", url)!= CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
        }
        else
        {
            CMDC_URL_Strcat((char *)url, "/content?");

            /* Language if present */
            if (request->lang != SYSTEMLANG_NONE)
            {
                if (SYSTEMLANG_GetIso639Code(request->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
                }
                else
                {
                    sprintf((char *)lAppendString, "lang=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
                    CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
                }
            }

            /* Content size */
            if(request->contentSize != CMDC_API_CONTENT_SIZE_UNDEF)
            {
                if(request->contentSize == CMDC_API_CONTENT_SIZE_STANDARD)
                {
                    CMDC_URL_Strcat((char *)url, "&contentSize=standard");
                }
                else if(request->contentSize == CMDC_API_CONTENT_SIZE_DETAILED)
                {
                    CMDC_URL_Strcat((char *)url, "&contentSize=detailed");
                }
                else
                {
                    /*To keep misra happy */
                }
            }
            lStatus = CMDC_API_STATUS_OK;
        }

    }

    if (lAppendString != NULL)
    {
        CMDC_FREE(lAppendString);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_GetUrlForContentBookMarkReq(const CMDC_API_Content_Bookmark_Request_t*request, uint8_t *url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint8_t         *lAppendString = NULL;

    CMDC_FN_ENTRY("Cmdc_GetUrlForContentBookMarkReq");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

    lAppendString = CMDC_MALLOC(CMDC_MAX_URL_LEN);

    /* set  client ID */
    CMDC_URL_Strcat((char *)url, "/client/");

    if (lAppendString == NULL)
    {
        CMDC_LOG_ERROR(("Cannot allocate buffer"));
    }
    else
    {
        do
        {
            if(Cmdc_FormClientId(request->profileId, lAppendString, CMDC_MAX_URL_LEN) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
                break;
            }
            CMDC_URL_Strcat((char *)url, (char *)lAppendString);

            /* Get contentIdList */
            CMDC_URL_Strcat((char *)url, "/content/");

            /* Form contentInstanceId string */
            if(Cmdc_AppendSysLocStringToUrl(request->contentInstanceId,
                                        SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                        (uint8_t *)"",
                                        url) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
                break;
            }

            if(Cmdc_AppendSysLocStringToUrl(request->contentInstanceId,
                                             SYSTEMLOCATOR_PROPID_S_IMI_URI,
                                             (uint8_t *)"~",
                                             url) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
                break;
            }
            CMDC_URL_Strcat((char *)url, "/bookmark");
            lStatus = CMDC_API_STATUS_OK;
        }while(0);

        CMDC_FREE(lAppendString);
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}



