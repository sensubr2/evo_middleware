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

#include "parser_api.h"
#include "cmdc_internal.h"
#include "cmdc_resources.h"
#include "cmdc_response.h"

extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;
extern char *gFacetStrings[];
extern SYSTEMLOCATOR_Type g_locatorType;
#define MAX_CONTENT_SOURCE_TYPE         3U
#define MAX_CONTENT_SOURCE_STRING_SIZE  sizeof("widget")
#define MAX_CONTENT_VIDEO_FORMAT_TYPE           3U
#define MAX_CONTENT_VIDEO_FORMAT_STRING_SIZE    sizeof("sd")

#define MAX_PRICE_FILTER_TYPE           2U
const uint8_t *priceFilterString[MAX_PRICE_FILTER_TYPE] =
{
    (uint8_t *)"free",
    (uint8_t *)"pay"
};

extern const uint8_t contentSourceTypeString[MAX_CONTENT_SOURCE_TYPE][MAX_CONTENT_SOURCE_STRING_SIZE];
extern const uint8_t contentVideoFormatTypeString[MAX_CONTENT_VIDEO_FORMAT_TYPE][MAX_CONTENT_VIDEO_FORMAT_STRING_SIZE];

static void init_ContentSearch_Response(CMDC_API_Content_List_Response_t *lContentResponse)
{
    CMDC_FN_ENTRY("init_ContentSearch_Response");

    lContentResponse->number_of_facet_types           = 0U;
    lContentResponse->facetsArray                     = NULL;
    lContentResponse->contentResponse.contentSize     = CMDC_API_CONTENT_SIZE_UNDEF;
    lContentResponse->contentResponse.num_of_contents = 0U;
    lContentResponse->contentResponse.contents        = NULL;

    CMDC_FN_EXIT(0);
}

static SYSTEM_STATUS set_Facet_Key(uint32_t facetType, const uint8_t *keyStr, CMDC_API_Contents_Per_Facet_Value_t *facetValueAndContent, SYSTEMLANG_ISO639 lang)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;
    uint32_t        lCounter;
    xuint64_t       lStartTime, lEndTime;
    uint16_t        lOnid = 0U, lTsid = 0U, lSid = 0U;

    CMDC_FN_ENTRY("set_Facet_Key");

    switch(facetType)
    {
        case CMDC_API_CONTENT_FACET_SOURCE:
            for(lCounter = 0U; lCounter < MAX_CONTENT_SOURCE_TYPE; lCounter++)
            {
                if(strcmp((char *)keyStr, (char *)contentSourceTypeString[lCounter]) == 0)
                {
                    facetValueAndContent->facetKey.source = (CMDC_API_Content_Source_Type_t)lCounter;
                }
            }
            break;

        case CMDC_API_CONTENT_FACET_CHANNEL:
            if(Cmdc_GetDvbTripletFromString(keyStr, &lOnid, &lTsid, &lSid) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetDvbTripletFromString failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else if(Cmdc_CreateSysLocHdlFromDvbTriplet(lOnid, lTsid, lSid, &facetValueAndContent->facetKey.channel) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_CreateSysLocHdlFromDvbTriplet failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                 /* To keep Misra happy */
            }
            break;

        case CMDC_API_CONTENT_FACET_BROADCASTER:
            if(SYSTEMSTRING_CreateLong(keyStr, (uint16_t)strlen((char *)keyStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &facetValueAndContent->facetKey.broadcaster) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            break;

        case CMDC_API_CONTENT_FACET_GENRE:
            if(SYSTEMSTRING_CreateLong(keyStr, (uint16_t)strlen((char *)keyStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &facetValueAndContent->facetKey.genre) != SYSTEMSTRING_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            break;

        case CMDC_API_CONTENT_FACET_PRICE:
            for(lCounter = 0U; lCounter < MAX_PRICE_FILTER_TYPE; lCounter++)
            {
                if(strcmp((char *)keyStr, (char *)priceFilterString[lCounter]) == 0)
                {
                    facetValueAndContent->facetKey.price = (CMDC_API_Price_Filter_t)lCounter;
                }
            }
           break;

        case CMDC_API_CONTENT_FACET_VIDEO_FORMAT:
            for(lCounter = 0U; lCounter < MAX_CONTENT_VIDEO_FORMAT_TYPE; lCounter++)
            {
                if(strcmp((char *)keyStr, (char *)contentVideoFormatTypeString[lCounter]) == 0)
                {
                    facetValueAndContent->facetKey.videoFormat = (CMDC_API_Content_Video_Format_Type_t)lCounter;
                }
            }
            break;

        case CMDC_API_CONTENT_FACET_BROADCAST_DATETIME:
            if(strchr((char *)keyStr, '~') != NULL)
            {
                sscanf((char *)keyStr, "%lld~%lld", &lStartTime, &lEndTime);
                lStartTime /= 1000U;
                facetValueAndContent->facetKey.broadcastDatetime.startDateTime = (SYSTEMTIME_TIMEDATE)lStartTime;
                lEndTime /= 1000U;
                facetValueAndContent->facetKey.broadcastDatetime.endDateTime = (SYSTEMTIME_TIMEDATE)lEndTime;
            }
            else
            {
                CMDC_LOG_ERROR(("BroadcastDateTime facet format is wrong"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            break;

        case CMDC_API_CONTENT_FACET_AUDIO_LANGUAGE:
            if(SYSTEMLANG_MapIso639(keyStr, &facetValueAndContent->facetKey.audioLang) != SYSTEMLANG_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLANG_MapIso639 failed"));
            }
            break;

          default:
            break;
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}

SYSTEM_STATUS decode_Facet_Object(void *object, CMDC_API_FacetValues_Per_FacetType_t *facetValuePerFacetType, SYSTEMLANG_ISO639 lang)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;
    uint8_t         *facetType;
    void            *keyword;
    uint8_t         *keyStr;
    void            *keyObj;
    uint32_t        number_of_Keywords;
    uint32_t        lCount;
    uint16_t        lFacet;
    uint32_t        memSize;
    uint32_t        valid_facet_key_status = 0U;

    CMDC_FN_ENTRY("decode_Facet_Object");

    facetType= GetObjectKey(object);

    CMDC_LOG_INFO(("facetType = %s", facetType));

    if(facetType)
    {
        for((lCount = 0U), (lFacet = 1U); lFacet < CMDC_API_CONTENT_FACET_ALL; lCount++, (lFacet *= 2U))
        {
            if(!strcmp((const char *)facetType,(const char *)gFacetStrings[lCount]))
            {
                facetValuePerFacetType->facetType = lFacet;
                valid_facet_key_status = 1U;
                CMDC_LOG_INFO(("the facet key is -> %u\n",lFacet));
            }
        }
        if(valid_facet_key_status)
        {
            number_of_Keywords = (uint32_t)GetArraySize(object);
            facetValuePerFacetType->number_of_facet_values = number_of_Keywords;

            memSize = (uint32_t )(number_of_Keywords * sizeof(CMDC_API_Contents_Per_Facet_Value_t));
            facetValuePerFacetType->facetValueAndContentCountArray = (CMDC_API_Contents_Per_Facet_Value_t *)CMDC_MALLOC(memSize);

            if (NULL == facetValuePerFacetType->facetValueAndContentCountArray)
            {
                CMDC_LOG_ERROR(("Failed to allocate memory"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                for(lCount = 0U; lCount < number_of_Keywords; lCount++)
                {
                    if(( keyword = GetArrayItem(object, lCount)) == NULL)
                    {
                        facetValuePerFacetType->facetValueAndContentCountArray[lCount].number_of_contents = 0U;
                        CMDC_LOG_ERROR(("facet extracting the keyword failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                    }
                    else if( (keyObj = GetChildNodeAtIndex(keyword, 0U)) == NULL)
                    {
                        facetValuePerFacetType->facetValueAndContentCountArray[lCount].number_of_contents = 0U;
                        CMDC_LOG_ERROR(("extracting the key Child Nodeat Index failed"));

                        lStatus = CMDC_API_STATUS_FAILED;
                    }
                    else if((keyStr = GetObjectKey(keyObj)) == NULL)
                    {
                        facetValuePerFacetType->facetValueAndContentCountArray[lCount].number_of_contents = 0U;facetValuePerFacetType->facetValueAndContentCountArray[lCount].number_of_contents = 0U;
                        CMDC_LOG_ERROR(("extracting the object key failed failed"));

                        lStatus = CMDC_API_STATUS_FAILED;
                    }
                    else
                    {
                        if(set_Facet_Key(facetValuePerFacetType->facetType, (const uint8_t *)keyStr, &facetValuePerFacetType->facetValueAndContentCountArray[lCount], lang) != CMDC_API_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("set_Facet_Key failed"));
                            lStatus = CMDC_API_STATUS_FAILED;
                        }
                        facetValuePerFacetType->facetValueAndContentCountArray[lCount].number_of_contents = extractInteger(keyword, (char *)keyStr);
                    }
                }
            }
        }
        else
        {
            CMDC_LOG_INFO(("top level key of facet  extracting  failed"));
            facetValuePerFacetType->facetType = CMDC_API_CONTENT_FACET_UNDEF;
            facetValuePerFacetType->number_of_facet_values = 0U;
            facetValuePerFacetType->facetValueAndContentCountArray = NULL;
        }
    }
    else
    {
    CMDC_LOG_INFO(("top level key of facet  extracting  failed"));
    facetValuePerFacetType->facetType = CMDC_API_CONTENT_FACET_UNDEF;
    facetValuePerFacetType->number_of_facet_values = 0U;
    facetValuePerFacetType->facetValueAndContentCountArray = NULL;

    }

  CMDC_FN_EXIT(lStatus);
  return lStatus;
}

SYSTEM_STATUS decode_Content_Search_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse)
{
    SYSTEM_STATUS                           lStatus             = CMDC_API_STATUS_OK;
    CMDC_API_Content_List_Response_t        *lContentListResponse;
    uint32_t                                number_of_facet_Types;
    uint32_t                                lCount;
    void                                    *lFacetsObj;
    void                                    *lFacetsArrObj;
    void                                    *lContentArr;
    void                                    *lContent;
    uint32_t                                lMemSize;

    CMDC_FN_ENTRY("decode_Content_Search_Response");

    lContentListResponse = &(cmdcResponse->response_tag.content_list_response);

    init_ContentSearch_Response(lContentListResponse);

    lContentListResponse->contentResponse.contentSize = requestParams->contentSize;

    lContentArr = GetArray(object, "contents");
    if(lContentArr)
    {
        lContentListResponse->contentResponse.num_of_contents = GetArraySize(lContentArr);

        lMemSize = (uint32_t)(lContentListResponse->contentResponse.num_of_contents * sizeof(CMDC_API_Response_Contents_t));
        lContentListResponse->contentResponse.contents = (CMDC_API_Response_Contents_t *)CMDC_MALLOC(lMemSize);

        if (NULL == lContentListResponse->contentResponse.contents)
        {
            CMDC_LOG_ERROR(("Failed to allocate memory"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            for(lCount = 0U; lCount < lContentListResponse->contentResponse.num_of_contents; lCount++)
            {
                lContent = GetArrayItem(lContentArr, lCount);

                switch(lContentListResponse->contentResponse.contentSize)
                {
                    case CMDC_API_CONTENT_SIZE_BASIC:
                        lStatus = decode_Basic_Content_Object(lContent, requestParams->lang, requestParams->locatorType, &lContentListResponse->contentResponse.contents[lCount].basicContent);
                        break;

                    case CMDC_API_CONTENT_SIZE_STANDARD:
                        lStatus = decode_Content_Object(lContent, requestParams->lang, requestParams->locatorType, &lContentListResponse->contentResponse.contents[lCount].content);
                        break;

                    case CMDC_API_CONTENT_SIZE_DETAILED:
                        lStatus = decode_Detailed_Content_Object(lContent, requestParams->lang, requestParams->locatorType, &lContentListResponse->contentResponse.contents[lCount].detailedContent);
                        break;

                    default:
                        CMDC_LOG_ERROR(("invalid Content Size"));
                        break;
                }

                if(lStatus != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("decoding content response failed lStatus = %0x ", lStatus));
                    break;
                }
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("Contents not available"));
    }

    if(lStatus != CMDC_API_STATUS_FAILED)
    {
        lFacetsArrObj = extractObject(object, "facets");
        if(lFacetsArrObj)
        {
            number_of_facet_Types = GetNumberofChildNodes(lFacetsArrObj);

            if(number_of_facet_Types > 0U)
            {
                lContentListResponse->number_of_facet_types = number_of_facet_Types;

                lMemSize = (uint32_t)(number_of_facet_Types * sizeof(CMDC_API_FacetValues_Per_FacetType_t));
                lContentListResponse->facetsArray = (CMDC_API_FacetValues_Per_FacetType_t *)CMDC_MALLOC(lMemSize);

                if (NULL == lContentListResponse->facetsArray)
                {
                    CMDC_LOG_ERROR(("Failed to allocate memory"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
                else
                {
                    for(lCount = 0U; lCount < number_of_facet_Types; lCount++)
                    {
                        lFacetsObj = GetChildNodeAtIndex(lFacetsArrObj, lCount);
                        if(decode_Facet_Object(lFacetsObj, &lContentListResponse->facetsArray[lCount], requestParams->lang) != CMDC_API_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("decode_Facet_Objecte failed lStatus = %0x ", lStatus));
                            lStatus = CMDC_API_STATUS_FAILED;
                            break;
                        }
                    }
                }
            }
            else
            {
                CMDC_LOG_INFO(("Empty facet array"));
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
