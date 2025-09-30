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

/* ANSI includes */
#include <string.h>

/* Inter-module includes */
#include "parser_api.h"
#include "cmdc_api.h"
#include "cmdc_internal.h"
#include "cmdc_response.h"
#include "cmdc_resources.h"


extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;


SYSTEM_STATUS decode_Schedule_Response(void *object,
                                       const Cmdc_Request_Params_t *requestParams,
                                       CMDC_API_Response_t *cmdcResponse)
{
    CMDC_API_Schedule_Response_t *scheduleResponse = NULL;
    uint32_t noOfServices = 0U, counter = 0U;
    CMDC_API_Service_Schedule_t  *ptrServiceScheduleStruct = NULL;
    void *serviceArrayObject = NULL, *serviceObject = NULL;
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint32_t totalScheduleSize;

    CMDC_FN_ENTRY("decode_Schedule_Response");

    cmdcResponse->responseType = CMDC_API_RETRIEVAL_TYPE_SCHEDULE_INFO;
    scheduleResponse = &cmdcResponse->response_tag.schedule_response;

    /* init schedule response structure */
    scheduleResponse->numOfServiceSchedule = 0U;
    scheduleResponse->serviceSchedule = NULL;

    /* Get the array of services */
    serviceArrayObject = GetArray(object, "services");
    noOfServices = GetArraySize(serviceArrayObject);

    if(noOfServices > 0U)
    {
        /* Allocate the memory needed for entire response */
        totalScheduleSize = (noOfServices * sizeof(CMDC_API_Service_Schedule_t));

        scheduleResponse->serviceSchedule = (CMDC_API_Service_Schedule_t *)CMDC_MALLOC(totalScheduleSize);
        if(NULL == scheduleResponse->serviceSchedule)
        {
            lStatus = CMDC_API_STATUS_FAILED;
            CMDC_LOG_ERROR(("CMDC_MALLOC failed while allocating %u bytes of service-schedule memory",
                            totalScheduleSize));
        }
        else
        {
             scheduleResponse->numOfServiceSchedule = noOfServices;
             memset((void *)scheduleResponse->serviceSchedule, 0, (size_t)totalScheduleSize);

            /* For each service in the response, lets parse and fill the output structure */
            for(counter = 0U; counter < noOfServices; counter++)
            {
                ptrServiceScheduleStruct = &scheduleResponse->serviceSchedule[counter];
                serviceObject = GetArrayItem(serviceArrayObject, counter);

                lStatus = decode_Service_Schdeule_Object(serviceObject,
                                                         requestParams->lang,
                                                         requestParams->locatorType,
                                                         ptrServiceScheduleStruct);

                if(CMDC_API_STATUS_OK != lStatus)
                {
                    break; /* break out of for() */
                }

            }

        }

    }
    else
    {
        CMDC_LOG_ERROR(("No service objects returned in the response"));
    }

    CMDC_LOG_INFO(("decode_Schedule_Response returns status = 0x%X", lStatus));
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

