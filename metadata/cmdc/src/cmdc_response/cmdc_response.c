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
#include <stdio.h>

#include "cmdc_api.h"
#include "cmdc_request.h"
#include "cmdc_response.h"
#include "cmdc_resources.h"
#include "cmdc_response.h"
#include "cmdc_internal.h"
#include "parser_api.h"


extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;
extern MEMMAN_API_MemoryPoolHandle  *cmdcMemPoolHandle;

SYSTEM_STATUS Cmdc_HandleResponse(CMDC_API_Retrieval_Type_t     requestType,
                                  const Cmdc_Request_Params_t   *requestParams,
                                  const uint8_t                 *buffer,
                                  CMDC_API_Response_t           *response,
                                  uint32_t                      responseCode)
{
    void            *object = NULL;
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("Cmdc_HandleResponse");

    object = ParseString((char *)buffer);
    if (object)
    {
        initErrorResponse(&response->error_response);
        if(responseCode != 200U)
        {
            if(decode_Error_object(object, &(response->error_response), requestParams->lang) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("decode_Error_object failed"));
            }
        }

        if((responseCode == 200U) || (responseCode == 206U))
        {
            decode_header(object, &response->total);

            switch (requestType)
            {
                case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY:
                    lStatus = decode_Classification_Hierarchy_Response(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH:
                    lStatus = decode_Classification_Search_Response(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_POPULAR_SEARCHES:
                    lStatus = decode_Popular_Search_Response(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_PRODUCT_CONTENT_LIST:
                case CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL:
                case CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER:
                case CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER:
                    lStatus = decode_Content_Detail_Response(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST:
                case CMDC_API_RETRIEVAL_TYPE_CONTENT_SEARCH:
                    response->responseType = requestType;
                    lStatus = decode_Content_Search_Response(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION:
                    lStatus = decode_Content_Suggestion_Response(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE:
                case CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT:
                    lStatus = decode_Recommendation_Response(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_CONTENT_PRODUCT_LIST:
                    lStatus = decode_Product_List_Response(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_PRODUCT_DETAIL:
                    lStatus = decode_Product_Detail_Response(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT :
                    response->responseType = requestType;
                    lStatus = decode_Reserve_Product_Response(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_GET_MESSAGE:
                    lStatus = decode_Get_Message_Response(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_CONTENT_BOOKMARK:
                    lStatus = decode_Content_BookMark(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST:
                    lStatus = decode_Service_List_Response(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_SCHEDULE_INFO:
                    lStatus = decode_Schedule_Response(object, requestParams, response);
                    break;

                case CMDC_API_RETRIEVAL_TYPE_TIME_DETAIL_INFO:
                    lStatus = decode_Time_Detail_Response(object, requestParams, response);
                    break;

                default:
                    lStatus = CMDC_API_STATUS_FAILED;
                    CMDC_LOG_INFO(("%d request not handled", requestType));
            }

            if(lStatus == CMDC_API_STATUS_FAILED)
            {
                CMDC_LOG_ERROR(("Decode Response failed"));
            }
        }

        if(lStatus == CMDC_API_STATUS_OK)
        {
            switch(responseCode)
            {
                case 200:
                    lStatus = CMDC_API_STATUS_OK;
                    break;

                case 206:
                    lStatus = CMDC_API_STATUS_PARTIAL;
                    break;

                default:
                    lStatus = CMDC_API_STATUS_FAILED;
            }
        }

        FreeObject(object);
    }
    else
    {
        CMDC_LOG_ERROR(("ParseString failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_Keyword_object(void *object, CMDC_API_Contents_Per_Keyword_t *facetValuePerFacetField, SYSTEMLANG_ISO639 lang)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;
    uint8_t         *keyStr;
    void            *keyObj;

    CMDC_FN_ENTRY("decode_Keyword_object");

    keyObj = GetChildNodeAtIndex(object, 0U);
    keyStr = GetObjectKey(keyObj);
    if (keyStr)
    {
        if (SYSTEMSTRING_CreateLong(keyStr, (uint16_t)strlen((char *)keyStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &facetValuePerFacetField->keyword) != SYSTEMSTRING_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }
    else
    {
        CMDC_LOG_INFO(("extracting the key failed"));
    }

    facetValuePerFacetField->number_of_contents = extractInteger(object, (char *)keyStr);

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
