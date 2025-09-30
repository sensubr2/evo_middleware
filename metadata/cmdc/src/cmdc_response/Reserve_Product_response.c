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
#include "cmdc_resources.h"
#include "cmdc_response.h"
#include "cmdc_internal.h"

extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;


SYSTEM_STATUS decode_Reserve_Product_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t  *cmdcResponse)
{
    SYSTEM_STATUS  lStatus = CMDC_API_STATUS_OK;
    uint8_t *      lStr = NULL;
    CMDC_FN_ENTRY("decode_Reserve_Product_Response");

    lStr = extractString(object, "emm");
    if(lStr)
    {

        if ((cmdcResponse->response_tag.reserve_product_response = (uint8_t *)CMDC_MALLOC((uint32_t)strlen((const char*)lStr)+1U)) == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            strcpy((char *)cmdcResponse->response_tag.reserve_product_response, (const char *)lStr);
            CMDC_LOG_INFO(("reserve_product_response = %s", cmdcResponse->response_tag.reserve_product_response));
        }
    }
    else
    {
        CMDC_LOG_ERROR(("EMM is NULL failed"));
        lStatus = CMDC_API_STATUS_FAILED;

    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


