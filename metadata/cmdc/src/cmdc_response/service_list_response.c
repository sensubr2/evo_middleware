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

/* Intermodule includes */
#include "parser_api.h"
#include "cmdc_api.h"
#include "cmdc_internal.h"
#include "cmdc_response.h"
#include "cmdc_resources.h"


extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;


SYSTEM_STATUS decode_Service_List_Response(void *object,
                                           const Cmdc_Request_Params_t *requestParams,
                                           CMDC_API_Response_t *cmdcResponse)
{
    CMDC_API_Service_List_Response_t *serviceListResponse = NULL;
    CMDC_API_Service_t *ptrServiceStruct = NULL;
    void *serviceArrayObject = NULL, *serviceObject = NULL;
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint32_t noOfServices = 0U;
    uint32_t counter = 0U;
    uint32_t totalListSize = 0U;

    CMDC_FN_ENTRY("decode_Service_List_Response");

    cmdcResponse->responseType = CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST;
    serviceListResponse = &cmdcResponse->response_tag.service_list_response;

    /* init service-list response */
    serviceListResponse->numServices = 0U;
    serviceListResponse->services = NULL;

    /* Get the array of services from JSON */
    serviceArrayObject = GetArray(object, "services");
    noOfServices = GetArraySize(serviceArrayObject);

    if(noOfServices > 0U)
    {
        /* Allocate the memory needed for entire response */
        totalListSize = (noOfServices * sizeof(CMDC_API_Service_t));

        serviceListResponse->services = (CMDC_API_Service_t *)CMDC_MALLOC(totalListSize);
        if(NULL == serviceListResponse->services)
        {
            lStatus = CMDC_API_STATUS_FAILED;
            CMDC_LOG_ERROR(("CMDC_MALLOC failed when allocating %u bytes of service-list memory",
                             totalListSize));
        }
        else
        {
            serviceListResponse->numServices = noOfServices;
            memset((void *)serviceListResponse->services, 0, (size_t)totalListSize);

            /* Parse each service object and fill service data-structure */
            for(counter = 0U; counter < noOfServices; counter++)
            {
                ptrServiceStruct = &serviceListResponse->services[counter];
                serviceObject = GetArrayItem(serviceArrayObject, counter);

                lStatus = decode_Service_Object(serviceObject,
                                                requestParams->lang,
                                                requestParams->locatorType,
                                                ptrServiceStruct);

                if(CMDC_API_STATUS_OK != lStatus)
                {
                    break; /* break out of for() */
                }
            }
        }
    }
    else
    {
        CMDC_LOG_ERROR(("No services returned in service-list response"));
    }

    CMDC_LOG_INFO(("decode_Service_List_Response returns status = 0x%X", lStatus));
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

