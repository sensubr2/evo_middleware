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


#include "parser_api.h"
#include "cmdc_internal.h"
#include "cmdc_resources.h"
#include "cmdc_response.h"

extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;

SYSTEM_STATUS decode_Classification_Hierarchy_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse)
{
    SYSTEM_STATUS                                   lStatus                     = CMDC_API_STATUS_OK;
    uint32_t                                        lArraySize                  = 0U, i = 0U;
    void                                            *lExpandedClassificationObj = NULL, *lArrayObj = NULL;
    CMDC_API_Classification_Hierarchy_Response_t    *lClassHierarchyResponse    = NULL;
    CMDC_API_Expanded_Classification_t              *lExpandedClassification    = NULL;

    CMDC_FN_ENTRY("decode_Classification_Hierarchy_Response");

    lClassHierarchyResponse = &cmdcResponse->response_tag.classification_hierarchy_response;

    lArrayObj = GetArray(object, "classifications");
    lArraySize = (uint32_t)GetArraySize(lArrayObj);
    if (lArraySize > 0U)
    {
        lClassHierarchyResponse->number_of_hierarchy_classification = lArraySize;
        lClassHierarchyResponse->hierarchy_classification = (CMDC_API_Expanded_Classification_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Expanded_Classification_t));

        if (lClassHierarchyResponse->hierarchy_classification == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            for(i = 0U; i < lArraySize; i++)
            {
                lExpandedClassification = &lClassHierarchyResponse->hierarchy_classification[i];
                lExpandedClassificationObj = GetArrayItem(lArrayObj, i);
                if (decode_Expanded_Classification_Object(lExpandedClassificationObj, requestParams->lang, requestParams->locatorType, lExpandedClassification) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("decode_Expanded_Classification_Object failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }
    else
    {
        CMDC_LOG_WARN(("Nothing to decode"));
        lClassHierarchyResponse->number_of_hierarchy_classification = 0U;
        lClassHierarchyResponse->hierarchy_classification           = NULL;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_Classification_Search_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse)
{
    SYSTEM_STATUS                      lStatus                     = CMDC_API_STATUS_OK;
    uint32_t                           lArraySize                  = 0U, i = 0U;
    void                               *lClassificationObj         = NULL, *lArrayObj = NULL;
    CMDC_API_Classification_Response_t *lClassificationResponse    = NULL;
    CMDC_API_Classification_t          *lClassification            = NULL;

    CMDC_FN_ENTRY("decode_Classification_Search_Response");

    cmdcResponse->responseType  = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH;
    lClassificationResponse = &cmdcResponse->response_tag.classification_response;

    lArrayObj = GetArray(object, "classifications");
    lArraySize = (uint32_t)GetArraySize(lArrayObj);
    if (lArraySize > 0U)
    {
        lClassificationResponse->num_of_classifications = lArraySize;
        lClassificationResponse->classifications = (CMDC_API_Classification_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Classification_t));

        if (lClassificationResponse->classifications == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            for(i = 0U; i < lArraySize; i++)
            {
                lClassification = &lClassificationResponse->classifications[i];
                lClassificationObj = GetArrayItem(lArrayObj, i);
                if (decode_Classification_Object(lClassificationObj, requestParams->lang, requestParams->locatorType, lClassification) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("decode_Classification_Object failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }
    else
    {
        CMDC_LOG_WARN(("Nothing to decode"));
        lClassificationResponse->num_of_classifications    = 0U;
        lClassificationResponse->classifications           = NULL;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


