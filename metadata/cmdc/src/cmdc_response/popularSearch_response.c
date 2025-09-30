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

#include "parser_api.h"
#include "cmdc_api.h"
#include "cmdc_internal.h"
#include "cmdc_response.h"


extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;

static SYSTEM_STATUS decode_Search_Response(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_Search_Response_t *search);

SYSTEM_STATUS decode_Popular_Search_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t  *cmdcResponse)
{
    CMDC_API_Popular_Searches_Response_t    *popular_searches_response = NULL;
    uint32_t                                noOfElements = 0U, counter = 0U;
    CMDC_API_Search_Response_t              *ptr_search;
    void                                    *lObject, *search_object;

    CMDC_FN_ENTRY("decode_Popular_Search_Response");

    popular_searches_response   =  &cmdcResponse->response_tag.popular_searches_response;

    lObject = extractObject(object, "header");
    noOfElements = (uint32_t)extractInteger(lObject, "total");

    lObject = GetArray(object, "searches");
    noOfElements = (uint32_t)GetArraySize(lObject);

    popular_searches_response->num_of_searches = noOfElements;
    popular_searches_response->searches = (CMDC_API_Search_Response_t *)CMDC_MALLOC((size_t)noOfElements * sizeof(CMDC_API_Search_Response_t));
    if (!popular_searches_response->searches)
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
        return CMDC_API_STATUS_FAILED;
    }

    for(counter = 0U; counter < noOfElements; counter++)
    {
        ptr_search = &popular_searches_response->searches[counter];
        memset(ptr_search, 0, sizeof(CMDC_API_Search_Response_t));
        search_object = GetArrayItem(lObject, counter);
        (void)decode_Search_Response(search_object, requestParams->lang, ptr_search);
    }

    CMDC_FN_EXIT(CMDC_API_STATUS_OK);
    return CMDC_API_STATUS_OK;
}

static SYSTEM_STATUS decode_Search_Response(void *object, SYSTEMLANG_ISO639 lang, CMDC_API_Search_Response_t *search)
{
    uint8_t         *name   = NULL;
    uint8_t         *query  = NULL;
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_OK;

    CMDC_FN_ENTRY("decode_Search_Response");

    name = (uint8_t *)extractString(object, "name");
    query = (uint8_t *)extractString(object, "query");

    if(name)
    {
        if (SYSTEMSTRING_CreateLong(name, (uint16_t)strlen((char *)name), SYSTEMSTRING_ENCODING_UTF8, lang, true, &search -> name) != SYSTEMSTRING_STATUS_OK)
        {
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }

    if(query)
    {
        if(SYSTEMSTRING_CreateLong(query, (uint16_t)strlen((char *)query), SYSTEMSTRING_ENCODING_UTF8, lang, true, &search -> query) != SYSTEMSTRING_STATUS_OK)
        {
            lStatus = CMDC_API_STATUS_FAILED;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

