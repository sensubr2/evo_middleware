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

/* Intramodule includes */
#include "parser_api.h"
#include "cmdc_api.h"
#include "cmdc_internal.h"
#include "cmdc_response.h"
#include "cmdc_resources.h"


extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;


SYSTEM_STATUS decode_Time_Detail_Response(void *object,
                                          const Cmdc_Request_Params_t *requestParams,
                                          CMDC_API_Response_t *cmdcResponse)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    CMDC_API_Time_Detail_Response_t *timeResponse = NULL;
    void *timeObject = NULL;

    CMDC_FN_ENTRY("decode_Time_Detail_Response");

    cmdcResponse->responseType = CMDC_API_RETRIEVAL_TYPE_TIME_DETAIL_INFO;
    timeResponse = &cmdcResponse->response_tag.time_detail_response;

    /* init timeResponse structure */
    timeResponse->utcTime = 0U;
    timeResponse->numOfOffsets = 0U;
    timeResponse->offsetInfo = NULL;

    timeObject = extractObject(object, "timeDetail");
    if(NULL != timeObject)
    {
        lStatus = decode_Time_Detail_Object(timeObject,
                                            requestParams->lang,
                                            requestParams->locatorType,
                                            timeResponse);
    }
    else
    {
        CMDC_LOG_ERROR(("No timeDetail objects returned in time response"));
    }

    CMDC_LOG_INFO(("decode_Time_Detail_Response returns status = 0x%X", lStatus));
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

