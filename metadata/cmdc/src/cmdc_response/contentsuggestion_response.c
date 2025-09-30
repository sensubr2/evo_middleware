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
#include "cmdc_internal.h"
#include "cmdc_resources.h"
#include "cmdc_response.h"

extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;

SYSTEM_STATUS decode_Content_Suggestion_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse)
{
    SYSTEM_STATUS                           lStatus             = CMDC_API_STATUS_OK;
    CMDC_API_Content_Suggestion_Response_t  *lContentSuggestionResponse;
    void                                    *lSuggestionObj;
    void                                    *lLettersArr;
    void                                    *lLetterObj;
    uint8_t                                 *lLetter;
    void                                    *lKeywordArr;
    uint8_t                                 *lKeyword;
    uint32_t                                lNumber_of_letters;
    uint32_t                                lNumber_of_keywords;
    uint32_t                                lCount;

    CMDC_FN_ENTRY("decode_Content_Suggestion_Response");
    
    lContentSuggestionResponse = &cmdcResponse->response_tag.content_suggestion_response;

    lSuggestionObj = extractObject(object, "Suggestions");
    if(lSuggestionObj)
    {
        lLettersArr = GetArray(lSuggestionObj, "letters");
        if(lLettersArr)
        {
            lNumber_of_letters = GetArraySize(lLettersArr);
            
            lContentSuggestionResponse->num_of_letters = lNumber_of_letters;

            if(lNumber_of_letters > 0U)
            {
                lContentSuggestionResponse->letters = CMDC_MALLOC(lNumber_of_letters * sizeof(SYSTEMSTRING_Handle));
            }

            for(lCount = 0U; lCount < lNumber_of_letters; lCount++)
            {
                lLetterObj = GetArrayItem(lLettersArr, lCount);
                if (lLetterObj)
                {
                    lLetter = extractString(lLetterObj, NULL);
                    if (lLetter)
                    {    
                        if (SYSTEMSTRING_CreateLong(lLetter, (uint16_t)strlen((char *)lLetter), SYSTEMSTRING_ENCODING_UTF8, requestParams->lang, true, &lContentSuggestionResponse->letters[lCount]) != SYSTEMSTRING_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                            lStatus = CMDC_API_STATUS_FAILED;
                        }
                    }
                }
                else
                {
                    CMDC_LOG_ERROR(("extracting the key failed"));
                }
             }
        }

        lKeywordArr = extractObject(lSuggestionObj, "keywords");

        if(lKeywordArr)
        {
            lNumber_of_keywords = GetArraySize(lKeywordArr);
            lContentSuggestionResponse->num_of_keywords = lNumber_of_keywords;
            
            lContentSuggestionResponse->keywords = (CMDC_API_Contents_Per_Keyword_t *)
                                                                  CMDC_MALLOC(lNumber_of_keywords * sizeof(CMDC_API_Contents_Per_Keyword_t));

            for(lCount= 0U; lCount < lNumber_of_keywords; lCount++)
            {
                lKeyword = GetArrayItem(lKeywordArr, lCount);

                if (decode_Keyword_object(lKeyword, &lContentSuggestionResponse->keywords[lCount], requestParams->lang) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("decode_Keyword_object failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }
    else
    {
        CMDC_LOG_ERROR(("No Suggestion Object Present"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
