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

SYSTEM_STATUS decode_Content_Detail_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse)
{
    SYSTEM_STATUS                   lStatus             = CMDC_API_STATUS_OK;
    uint32_t                        lArraySize          = 0U, i = 0U;
    void                            *lArrayObj          = NULL, *lObj = NULL;
    CMDC_API_Content_Response_t     *lContentResponse   = NULL;
    CMDC_API_Detailed_Content_t     *lDetailedContent   = NULL;
    CMDC_API_Content_t              *lContent           = NULL;

    CMDC_FN_ENTRY("decode_Content_Detail_Response");

    lContentResponse            = &cmdcResponse->response_tag.content_response;

    lArrayObj = GetArray(object, "contents");
    lArraySize = (uint32_t)GetArraySize(lArrayObj);
    if (lArraySize > 0U)
    {
        if (requestParams->contentSize == CMDC_API_CONTENT_SIZE_DETAILED)
        {
            lContentResponse->contentSize = CMDC_API_CONTENT_SIZE_DETAILED;
        }
        else
        {
            lContentResponse->contentSize = CMDC_API_CONTENT_SIZE_STANDARD;
        }

        lContentResponse->num_of_contents = lArraySize;
        lContentResponse->contents = (CMDC_API_Response_Contents_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Response_Contents_t));

        if (lContentResponse->contents == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            for(i = 0U; i < lArraySize; i++)
            {
                lObj = GetArrayItem(lArrayObj, i);
                if (requestParams->contentSize == CMDC_API_CONTENT_SIZE_DETAILED)
                {
                    lDetailedContent = &lContentResponse->contents[i].detailedContent;
                    if (decode_Detailed_Content_Object(lObj, requestParams->lang, requestParams->locatorType, lDetailedContent) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("decode_Detailed_Content_Object failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                    }
                }
                else
                {
                    lContent = &lContentResponse->contents[i].content;
                    if (decode_Content_Object(lObj, requestParams->lang, requestParams->locatorType, lContent) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("decode_Content_Object failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                    }
                }
            }
        }
    }
    else
    {
        CMDC_LOG_WARN(("\"contents\" not present. Nothing to decode"));
        lContentResponse->contentSize       = CMDC_API_CONTENT_SIZE_UNDEF;
        lContentResponse->num_of_contents   = 0U;
        lContentResponse->contents          = NULL;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS convertNPTtomillisecs(const uint8_t *bookMarkStr, CMDC_API_Content_BookMark_Response_t *content_bookmark_response)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint32_t      lHours = 0U, lMinutes = 0U;
    uint32_t      lSeconds = 0U, lMilliSeconds = 0U;

    CMDC_FN_ENTRY("convertNPTtomillisecs");

    /*checking for format of NPT */
    if(strchr((const char*)bookMarkStr, ':') != NULL)
    {
        /* Note: only fetch first three digits which is in milliseconds; ignore remaining fraction digits */
        sscanf((const char*)bookMarkStr, "%u:%u:%u.%3u", &lHours, &lMinutes, &lSeconds, &lMilliSeconds);
        content_bookmark_response->bookmark = ((lHours * 60U * 60U * 1000U) \
                                                + (lMinutes * 60U * 1000U) \
                                                + (lSeconds * 1000U) \
                                                + lMilliSeconds);
    }
    else if(strchr((const char*)bookMarkStr, '.') != NULL)
    {
        /* Note: only fetch first three digits which is in milliseconds; ignore remaining fraction digits */
        sscanf((const char*)bookMarkStr, "%u.%3u", &lSeconds, &lMilliSeconds);
        content_bookmark_response->bookmark = (lSeconds * 1000U) + lMilliSeconds;
    }
    else
    {
        /* Note: CQ1011340 It has only seconds SS */
        sscanf((const char*)bookMarkStr, "%u", &lSeconds);
        content_bookmark_response->bookmark = (lSeconds * 1000U);
        CMDC_LOG_INFO(("lSeconds = %d", lSeconds));
    }
    CMDC_LOG_INFO(("content_bookmark_response->bookmark = %d", content_bookmark_response->bookmark));
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS decode_Content_BookMark(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;
    uint8_t         *lStr   = NULL;

    CMDC_FN_ENTRY("decode_Content_BookMark");

    cmdcResponse->responseType = CMDC_API_RETRIEVAL_TYPE_CONTENT_BOOKMARK;

    lStr = (uint8_t *)extractString(object, "bookmark");

    if(lStr)
    {
        CMDC_LOG_INFO(("lStr = %s", lStr));
        if(convertNPTtomillisecs(lStr, &cmdcResponse->response_tag.content_bookmark_response) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("cmdc_NPTtomillisecs failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("\"bookmark\" property not present"));
        lStatus = CMDC_API_STATUS_FAILED;
    }

    CMDC_FN_EXIT(lStatus);

    return lStatus;
}



