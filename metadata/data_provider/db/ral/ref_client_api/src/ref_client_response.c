/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : REF Client
*  File Name        : ref_client_response.c
*  Author           : Logeshkumar D
*  Originated       : 07/02/2017
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#ifdef IP_REF_SI_CLIENT

#include <stdio.h>
#include <string.h>
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <systemlocator.h>
#include <systemalarm.h>
#include <system_common.h>
#include <systemutil_thread.h>
#include <systemutil_dlist.h>
#include <systemutil_handle.h>
#include <systemutil_json.h>
#include <http_api.h>
#include <http_api_async.h>

#include "ref_client_api.h"
#include "ref_client_statemachine.h"
#include "ref_client_internal.h"
#include "ref_client_req_resp.h"
#include "ref_client_http_comm.h"
#include "ref_client_registration.h"

static const uint8_t *errorIdString[REF_API_ERROR_ID_LAST] =
{
    (uint8_t *)"EGeneralError",
    (uint8_t *)"BAD_REQUEST",
    (uint8_t *)"EDataCommsError",
    (uint8_t *)"NOT_FOUND",
    (uint8_t *)"EServerBusy"
};

static SYSTEM_STATUS REF_HandleHTTPSuccessResponse(SYSTEMUTIL_JSON_Item object,
                                                     REF_Request_Data_Instance *pReqDataInfo,
                                                     REF_API_Notify_Response_t *pNotifyResponse);
static void initService(REF_API_Service_t *service);
static void initMedia(REF_API_Media_t *media);
static SYSTEM_STATUS decode_Service_List_Response(SYSTEMUTIL_JSON_Item object,
                                           const REF_Request_Params_t *requestParams,
                                           REF_API_Service_List_Response_t *refServiceListResponse);
static SYSTEM_STATUS decode_Service_Object(SYSTEMUTIL_JSON_Item object, SYSTEMLANG_ISO639 lang,
                                           SYSTEMLOCATOR_Type locatorType,
                                           REF_API_Service_t *service);
static void decode_header_totalChannels(const SYSTEMUTIL_JSON_Item object, uint32_t *total);
static SYSTEM_STATUS decode_Error_object(const SYSTEMUTIL_JSON_Item object,
                                           REF_API_Error_Response_t *errorResponse,
                                           SYSTEMLANG_ISO639 lang);
static SYSTEM_STATUS decode_Media_Object(void *object, SYSTEMLANG_ISO639 lang, REF_API_Media_t *media);
static void FreeService(REF_API_Service_t *service);
static void FreeMedia(const REF_API_Media_t *media);
static uint32_t extractInteger (const SYSTEMUTIL_JSON_Item object, const char *string);
static uint8_t *extractString (const SYSTEMUTIL_JSON_Item object, const char *string);


void initRefErrorResponse(REF_API_Error_Response_t *errorResponse)
{
    if (errorResponse != NULL)
    {
        errorResponse->errorId             = REF_API_ERROR_ID_UNDEF;
        errorResponse->num_of_description  = 0U;
        errorResponse->description         = NULL;
    }
}


/*!
 * @brief
 *  This is responsible for paring the JSON object and populating REF C datastructure.
 *
 * @param[in]
 * pReqDataInfo - request node information is passed
 * buffer       - JSON buffer received from HTTP callback.
 * pNotifyResponse[o/p] - To be filled by the response module , with response handle , status ... Which
 *                         will be send back to clients.
 *
 * @retval REF_API_STATUS_OK                   if decoding of JSON object is success.
 * @retval REF_API_STATUS_FAILED               if decoding of JSON object failed.
 * @retval REF_API_STATUS_PARSER_ERROR         if JSON parsing is failed.
 * @retval REF_API_STATUS_MEMORY_UNAVAILABLE   if memory is unavailble in REF memory pool
 */

static SYSTEM_STATUS REF_HandleHTTPSuccessResponse(SYSTEMUTIL_JSON_Item object,
                                                     REF_Request_Data_Instance *pReqDataInfo,
                                                     REF_API_Notify_Response_t *pNotifyResponse)
{
    REF_Request_Params_t         lRequestParams = {(SYSTEMLANG_ISO639)SYSTEMLANG_ANY,0};
    SYSTEM_STATUS                lStatus = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_HandleHTTPSuccessResponse");

    decode_header_totalChannels(object, &pNotifyResponse->total);

    switch (pNotifyResponse->responseType)
    {
        case REF_API_RETRIEVAL_TYPE_SERVICE_LIST:
            lStatus = decode_Service_List_Response(object, &lRequestParams, &pNotifyResponse->response_tag.service_list_response);
            break;

        default:
            lStatus = REF_API_STATUS_FAILED;
            REF_LOG_INFO(("%d request not handled", pNotifyResponse->responseType));
    }

    if(lStatus == REF_API_STATUS_FAILED)
    {
        REF_LOG_ERROR(("Decode Response failed"));
    }
    else
    {
       /* TODO : Fill the response handle here */
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}


/*!
 * @brief REF_HandleResponseV2 is the entry point to the response module from Communcation module.
 *  This is responsible for Parsing the JSON DSata structure to REF-C Data structure and returning
 * back to the communcation module with valid data or error information to be called via callback to the clients.
 *
 * @param[in]
 * pReqDataInfo - request node information is passed
 * buffer       - JSON buffer received from HTTP callback.
 * pNotifyResponse[o/p] - To be filled by the response module , with response handle , status ... Which
 *                          will be send back to clients.
 * http_code- Status code of http
 *
 * @retval REF_API_STATUS_OK - if response is decoded successfully.
 * @retval REF_API_STATUS_FAILED - if response is not decoded successfully
 * @retval REF_API_STATUS_MEMORY_UNAVAILABLE - if memory is unavailble in REF memory pool
 * @retval REF_API_STATUS_PARSER_ERROR - if JSON parsing failed.
 */

SYSTEM_STATUS REF_HandleResponseV2(REF_Request_Data_Instance *pReqDataInfo,
                                    uint8_t                    *buffer,
                                    REF_API_Notify_Response_t *pNotifyResponse,
                                    uint32_t                   http_code)
{
    SYSTEMUTIL_JSON_Item object = NULL;
    SYSTEM_STATUS  lStatus = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_HandleResponseV2");
    buffer = buffer; /* MISRA */
    pReqDataInfo = pReqDataInfo; /* MISRA */

    if(NULL != buffer)
    {
        object = SYSTEMUTIL_JSON_Parse((const char *)buffer, refSysUtilCtx);
        if(object)
        {
            if(http_code != 200U)
            {
                pNotifyResponse->error_response = (REF_API_Error_Response_t*)REF_MALLOC(sizeof(REF_API_Error_Response_t));
                if(NULL == pNotifyResponse->error_response)
                {
                    REF_LOG_ERROR(("REF_MALLOC failed for error_response"));
                    pNotifyResponse->status = REF_API_STATUS_MEMORY_UNAVAILABLE;
                    pNotifyResponse->response_handle = 0U;
                    lStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
                }
                else
                {
                    initRefErrorResponse(pNotifyResponse->error_response);
                    if((lStatus = decode_Error_object(object, pNotifyResponse->error_response, SYSTEMLANG_ANY)) != REF_API_STATUS_OK)
                    {
                        REF_LOG_ERROR(("decode_Error_object failed"));
                    }
                }
            }
            else
            {
                lStatus = REF_HandleHTTPSuccessResponse(object, pReqDataInfo, pNotifyResponse);
            }
        }
        else
        {
            pNotifyResponse->status = REF_API_STATUS_PARSER_ERROR;
            pNotifyResponse->response_handle = 0U;
            lStatus = REF_API_STATUS_PARSER_ERROR;
        }

    }
    else
    {
        /** There wont be any HTTP response payload in the case of 204 HTTP code.
         * Normally for POST queries and some GET queries server responds with this code.
         * We need to notify the client with SUCCESS status as server acknowleged the request.
         */
        if(204U == http_code)
        {
            pNotifyResponse->status = REF_API_STATUS_OK;
            lStatus = REF_API_STATUS_OK;
        }
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS REF_HandleResponse(REF_API_Retrieval_Type_t     requestType,
                                  const REF_Request_Params_t   *requestParams,
                                  const uint8_t                 *buffer,
                                  REF_API_Response_t           *response,
                                  uint32_t                      responseCode)
{
    SYSTEMUTIL_JSON_Item object = NULL;
    SYSTEM_STATUS   lStatus = REF_API_STATUS_OK;

    REF_FN_ENTRY("REF_HandleResponse");

    object = SYSTEMUTIL_JSON_Parse((const char *)buffer, refSysUtilCtx);
    if (object)
    {
        initRefErrorResponse(&response->error_response);
        if(responseCode != 200U)
        {
            if(decode_Error_object(object, &(response->error_response), requestParams->lang) != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("decode_Error_object failed"));
            }
        }

        if((responseCode == 200U) || (responseCode == 206U))
        {
            decode_header_totalChannels(object, &response->total);

            switch (requestType)
            {
                case REF_API_RETRIEVAL_TYPE_SERVICE_LIST:
                    response->responseType = requestType;
                    lStatus = decode_Service_List_Response(object, requestParams, &response->response_tag.service_list_response);
                    break;

                default:
                    lStatus = REF_API_STATUS_FAILED;
                    REF_LOG_INFO(("%d request not handled", requestType));
            }

            if(lStatus == REF_API_STATUS_FAILED)
            {
                REF_LOG_ERROR(("Decode Response failed"));
            }
        }

        if(lStatus == REF_API_STATUS_OK)
        {
            switch(responseCode)
            {
                case 200:
                    lStatus = REF_API_STATUS_OK;
                    break;

                case 206:
                    lStatus = REF_API_STATUS_PARTIAL;
                    break;

                default:
                    lStatus = REF_API_STATUS_FAILED;
            }
        }
    }
    else
    {
        REF_LOG_ERROR(("ParseString failed"));
        lStatus = REF_API_STATUS_FAILED;
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

static void initService(REF_API_Service_t *service)
{
    service->id = SYSTEMSTRING_NULL_HANDLE;
    service->name = SYSTEMSTRING_NULL_HANDLE;
    service->logicalChannelNumber = 0U;
    return;
}

static void initMedia(REF_API_Media_t *media)
{
    if (media != NULL)
    {
        media->mediaType    = REF_API_MEDIA_TYPE_UNDEF;
        media->mediaUrl     = SYSTEMSTRING_NULL_HANDLE;
        media->mimeType     = SYSTEMSTRING_NULL_HANDLE;
    }
}

static SYSTEM_STATUS decode_Service_List_Response(SYSTEMUTIL_JSON_Item object,
                                           const REF_Request_Params_t *requestParams,
                                           REF_API_Service_List_Response_t *refServiceListResponse)
{
    REF_API_Service_t *ptrServiceStruct = NULL;
    SYSTEMUTIL_JSON_Item serviceArrayObject = NULL, serviceObject = NULL;
    SYSTEM_STATUS lStatus = REF_API_STATUS_OK;
    uint32_t noOfServices = 0U;
    uint32_t counter = 0U;
    uint32_t totalListSize = 0U;

    REF_FN_ENTRY("decode_Service_List_Response");

    /* init service-list response */
    refServiceListResponse->numServices = 0U;
    refServiceListResponse->services = NULL;

    /* Get the array of services from JSON */
    serviceArrayObject = SYSTEMUTIL_JSON_Object_GetItem(object, REF_API_JSON_FIELD_CHANNELS);
    noOfServices = SYSTEMUTIL_JSON_Array_GetSize(serviceArrayObject);
    refServiceListResponse->numServices = noOfServices;
    if(noOfServices > 0U)
    {
        /* Allocate the memory needed for entire response */
        totalListSize = (noOfServices * sizeof(REF_API_Service_t));
        refServiceListResponse->services = (REF_API_Service_t *)REF_MALLOC(totalListSize);
        if(NULL == refServiceListResponse->services)
        {
            lStatus = REF_API_STATUS_FAILED;
            REF_LOG_ERROR(("REF_MALLOC failed when allocating %u bytes of service-list memory",
                             totalListSize));
        }
        else
        {
            memset((void *)refServiceListResponse->services, 0, (size_t)totalListSize);

            /* Parse each service object and fill service data-structure */
            for(counter = 0U; counter < noOfServices; counter++)
            {
                ptrServiceStruct = &refServiceListResponse->services[counter];
                serviceObject = SYSTEMUTIL_JSON_Array_GetItem(serviceArrayObject, counter);

                lStatus = decode_Service_Object(serviceObject,
                                                requestParams->lang,
                                                requestParams->locatorType,
                                                ptrServiceStruct);

                if(REF_API_STATUS_OK != lStatus)
                {
                    break; /* break out of for() */
                }
            }
        }
    }
    else
    {
        REF_LOG_ERROR(("No services returned in service-list response"));
    }

    REF_LOG_INFO(("decode_Service_List_Response returns status = 0x%X", lStatus));
    REF_FN_EXIT(lStatus);
    return lStatus;
}


static SYSTEM_STATUS decode_Media_Object(void *object, SYSTEMLANG_ISO639 lang, REF_API_Media_t *media)
{
    SYSTEM_STATUS   lStatus     = REF_API_STATUS_OK;
    uint8_t         *lStr       = NULL;
    uint32_t        lInt        = 0U;
    uint32_t        i           = 0U;

    REF_FN_ENTRY("decode_Media_Object");
    /* Initialize "media" */
    initMedia(media);

    /* Get "media type" */
    lStr = (uint8_t *)extractString(object, REF_API_JSON_FIELD_MEDIA_TYPE);
    if (lStr)
    {
        for (i = 0U; i < REF_API_MEDIA_TYPE_LAST; i++)
        {
            if (strstr((char *)lStr, (char *)getMediaTypeString((REF_API_Media_Type_t)i)) != NULL)
            {
                media->mediaType = (REF_API_Media_Type_t)i;
                break;
            }
        }
    }
    else
    {
        REF_LOG_INFO(("\"%s\" property not present", REF_API_JSON_FIELD_MEDIA_TYPE));
    }

    /* Get "uri" */
    lStr = (uint8_t *)extractString(object, REF_API_JSON_FIELD_MEDIA_URI);

    if(lStr)
    {
        if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) ,SYSTEMSTRING_ENCODING_UTF8, lang, true, &media->mediaUrl) != SYSTEMSTRING_STATUS_OK)
        {
            REF_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = REF_API_STATUS_FAILED;
        }
        else
        {
            /* to keep MISRA happy */
        }

    }
    else
    {
        REF_LOG_INFO(("\"%s\" property not present", REF_API_JSON_FIELD_MEDIA_URI));
    }

    /* Get "mimeType" */
    lStr = NULL;
    lStr = (uint8_t *)extractString(object, REF_API_JSON_FIELD_MEDIA_MIMETYPE);

    if(lStr)
    {
        if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr) ,SYSTEMSTRING_ENCODING_UTF8, lang, true, &media->mimeType) != SYSTEMSTRING_STATUS_OK)
        {
            REF_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
            lStatus = REF_API_STATUS_FAILED;
        }
    }
    else
    {
        REF_LOG_INFO(("\"%s\" property not present", REF_API_JSON_FIELD_MEDIA_MIMETYPE));
    }

    /* Get "height" */
    lInt = extractInteger(object, REF_API_JSON_FIELD_MEDIA_HEIGHT);
    if(lInt <= 65535U)
    {
        media->height = lInt;
    }
    else
    {
        REF_LOG_INFO(("\"%s\" property not present", REF_API_JSON_FIELD_MEDIA_HEIGHT));
    }

    /* Get "width" */
    lInt = extractInteger(object, REF_API_JSON_FIELD_MEDIA_WIDTH);
    if(lInt <= 65535U)
    {
        media->width = lInt;
    }
    else
    {
        REF_LOG_INFO(("\"%s\" property not present", REF_API_JSON_FIELD_MEDIA_WIDTH));
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS decode_Service_Object(SYSTEMUTIL_JSON_Item object, SYSTEMLANG_ISO639 lang, SYSTEMLOCATOR_Type locatorType, REF_API_Service_t *service)
{
    SYSTEM_STATUS lStatus = REF_API_STATUS_OK;
    uint8_t *lStr = NULL;
    uint32_t lInt = 0U;
    void *lArray = NULL;
    uint32_t lArraySize = 0U;
    REF_API_Media_t *lMedia = NULL;
    void *lObject = NULL;
    uint32_t indx = 0U;
    uint32_t totalSize = 0U;

    REF_FN_ENTRY("decode_Service_Object");

    initService(service);

    do
    {
        /* Extract ServiceID */
        lStr = extractString(object, REF_API_JSON_FIELD_ID);
        if(NULL != lStr)
        {
            /* Create system-string handle to hold this */
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &service->id) != SYSTEMSTRING_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = REF_API_STATUS_FAILED;
                break; /* break out of do-while(0); */
            }
        }

        /* Extract ServiceName */
        lStr = extractString(object, REF_API_JSON_FIELD_NAME);
        if(NULL != lStr)
        {
            /* Create system-string handle to hold this */
            if(SYSTEMSTRING_CreateLong(lStr, (uint16_t)strlen((char *)lStr), SYSTEMSTRING_ENCODING_UTF8, lang, true, &service->name) != SYSTEMSTRING_STATUS_OK)
            {
                REF_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                lStatus = REF_API_STATUS_FAILED;
                break; /* break out of do-while(0); */
            }
        }

        /* Extract logicalChannelNumber */
        lInt = extractInteger(object, REF_API_JSON_FIELD_LOGICALCHANNELNUMBER);
        if(lInt <= 65535U)
        {
            service->logicalChannelNumber = lInt;
        }

        /* Get "media" */
        lArray = SYSTEMUTIL_JSON_Object_GetItem(object, REF_API_JSON_FIELD_MEDIA);
        lArraySize = SYSTEMUTIL_JSON_Array_GetSize(lArray);
        if(lArraySize > 0U)
        {
            totalSize = (lArraySize * sizeof(REF_API_Media_t));

            service->mediaList.media = (REF_API_Media_t *)REF_MALLOC((size_t)totalSize);
            if(NULL == service->mediaList.media)
            {
                REF_LOG_ERROR(("REF_MALLOC failed while allocating memory for media"));
                lStatus = REF_API_STATUS_FAILED;
                break;
            }
            else
            {
                service->mediaList.num_of_media = lArraySize;
                memset((void *)service->mediaList.media, 0, (size_t)totalSize);

                for(indx = 0U; indx < lArraySize; indx++)
                {
                    lMedia = &service->mediaList.media[indx];
                    lObject = SYSTEMUTIL_JSON_Array_GetItem(lArray, indx);

                    if(decode_Media_Object(lObject, lang, lMedia) != REF_API_STATUS_OK)
                    {
                        REF_LOG_ERROR(("decode_Media_Object failed"));
                        lStatus = REF_API_STATUS_FAILED;
                        break;
                    }
                }

                if(lStatus == REF_API_STATUS_FAILED)
                {
                    break; /* break out of do-while(0); */
                }
            }
        }
    }while(0); /* end of do-while(0); */

    REF_FN_EXIT(lStatus);
    return lStatus;
}

static void decode_header_totalChannels(const SYSTEMUTIL_JSON_Item object, uint32_t *total)
{
    REF_FN_ENTRY("decode_header_totalChannels");

    *total = extractInteger(object, REF_API_JSON_FIELD_TOTAL);

    REF_FN_EXIT(REF_API_STATUS_OK);
}

static SYSTEM_STATUS decode_Error_object(const SYSTEMUTIL_JSON_Item object, REF_API_Error_Response_t *errorResponse, SYSTEMLANG_ISO639 lang)
{
    SYSTEM_STATUS lStatus  = REF_API_STATUS_OK;
    SYSTEMUTIL_JSON_Item lObject = NULL;
    uint8_t       *lStr = NULL;
    uint8_t       count;
    uint8_t       *errorDescription;
    uint32_t      lArraySize = 0U, i = 0U;
    SYSTEMUTIL_JSON_Item lObj = NULL;

    REF_FN_ENTRY("decode_Error_object");

    initRefErrorResponse(errorResponse);

    /*
      Note : Sample error response is below
      {"id":"BAD_REQUEST","errors":[{"description":"Some part of the request is missing or malformed"}]}
      If the error response is diff, below implementation has to be modified accordingly.
       */
    lObject = SYSTEMUTIL_JSON_Object_GetItem(object, (char *)REF_API_JSON_FIELD_ERROR);
    if(lObject != NULL)
    {
        lArraySize = (uint32_t)SYSTEMUTIL_JSON_Array_GetSize(lObject);
        REF_LOG_INFO(("Error Array size = %d", lArraySize));
        if (lArraySize > 0U)
        {
            errorResponse->num_of_description = lArraySize;
            errorResponse->description = (SYSTEMSTRING_Handle *)REF_MALLOC((size_t)lArraySize * sizeof(SYSTEMSTRING_Handle));
            if (errorResponse->description == NULL)
            {
                errorResponse->num_of_description = 0U;
                REF_LOG_ERROR(("REF_MALLOC failed"));
                lStatus = REF_API_STATUS_MEMORY_UNAVAILABLE;
            }
            else
            {
                memset(errorResponse->description, 0x0, (lArraySize * sizeof(SYSTEMSTRING_Handle)));

                for(i = 0U; i < lArraySize; i++)
                {
                    lObj = SYSTEMUTIL_JSON_Array_GetItem(lObject, i);
                    if(lObj)
                    {
                        errorDescription = (uint8_t *)extractString(lObj, REF_API_JSON_FIELD_ERROR_DESC);
                        REF_LOG_INFO(("Error Desc = %s", errorDescription));
                        if(errorDescription != NULL)
                        {
                            if(SYSTEMSTRING_CreateLong(errorDescription, (uint16_t)strlen((char *)errorDescription), SYSTEMSTRING_ENCODING_UTF8, lang, true, &errorResponse->description[i]) != SYSTEMSTRING_STATUS_OK)
                            {
                                REF_LOG_ERROR(("SYSTEMSTRING_CreateLong failed"));
                            }
                        }
                        else
                        {
                            REF_LOG_WARN(("errorDescription is NULL"));
                        }
                    }
                }
            }
        }

        lStr = (uint8_t *)extractString(object, (char *)REF_API_JSON_FIELD_ERROR_ID);
        REF_LOG_INFO(("Error ID = %s", lStr));
        if (lStr)
        {
            for (count = 0U; count < REF_API_ERROR_ID_LAST; count++)
            {
                if (strcmp((char *)lStr, (char *)errorIdString[count]) == 0)
                {
                    errorResponse->errorId = (REF_API_Error_Id_t)count;
                    break;
                }
            }
        }
    }

    REF_FN_EXIT(lStatus);
    return lStatus;
}

static uint8_t *extractString (const SYSTEMUTIL_JSON_Item object, const char *string)
{
    SYSTEM_STATUS lStatus  = REF_API_STATUS_OK;
    char *retStr = NULL;
    SYSTEMUTIL_JSON_Item localObject = NULL;

    REF_FN_ENTRY(("extractString"));

    if(NULL != (localObject = SYSTEMUTIL_JSON_Object_GetItem(object, string)))
    {
        retStr = SYSTEMUTIL_JSON_Item_GetString(localObject);
    }
    else
    {
        lStatus = REF_API_STATUS_FAILED;
        REF_LOG_ERROR(("\"%s\" property not present", string));
    }

    REF_FN_EXIT(lStatus);
    return (uint8_t *)retStr;
}


static uint32_t extractInteger (const SYSTEMUTIL_JSON_Item object, const char *string)
{
    SYSTEM_STATUS lStatus  = REF_API_STATUS_OK;
    uint32_t retInt = 0;
    SYSTEMUTIL_JSON_Item localObject = NULL;

    REF_FN_ENTRY(("extractInteger"));

    if(NULL != (localObject = SYSTEMUTIL_JSON_Object_GetItem(object, string)))
    {
        retInt = SYSTEMUTIL_JSON_Item_GetUInt32(localObject);
    }
    else
    {
        lStatus = REF_API_STATUS_FAILED;
        REF_LOG_ERROR(("\"%s\" property not present", string));
    }

    REF_FN_EXIT(lStatus);
    return retInt;
}

void REF_FreeResponse(REF_API_Response_t *refResponse)
{
    REF_FN_ENTRY(("REF_FreeResponse"));

    refResponse = refResponse; /* To keep Misra happy */

    freeRefErrorResponse(&refResponse->error_response);
    switch(refResponse->responseType)
    {
        case REF_API_RETRIEVAL_TYPE_SERVICE_LIST:
            Free_ServiceListResponse(&(refResponse->response_tag.service_list_response));
            break;

        default:
            break;
    }

    REF_FN_EXIT (0);
}

void freeRefErrorResponse(const REF_API_Error_Response_t *error_response)
{
    uint32_t lCount;

    if(error_response->description != NULL)
    {
        for(lCount = 0U; lCount < error_response->num_of_description; lCount++)
        {
           (void)SYSTEMSTRING_Destroy(error_response->description[lCount]);
        }

        REF_FREE(error_response->description);
    }

}

static void FreeService(REF_API_Service_t *service)
{
    uint32_t lCount = 0U;
    service = service;
    (void)SYSTEMSTRING_Destroy(service->id);
    (void)SYSTEMSTRING_Destroy(service->name);

    if(NULL != service->mediaList.media)
    {
        for(lCount = 0U; lCount < service->mediaList.num_of_media; lCount++)
        {
            FreeMedia(&service->mediaList.media[lCount]);
        }
        REF_FREE(service->mediaList.media);
    }
    return;
}


static void FreeMedia(const REF_API_Media_t *media)
{
    if(media->mediaUrl != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(media->mediaUrl);
    }
    if(media->mimeType != SYSTEMSTRING_NULL_HANDLE)
    {
        (void)SYSTEMSTRING_Destroy(media->mimeType);
    }
    return;
}

void Free_ServiceListResponse(const REF_API_Service_List_Response_t *serviceList)
{
    uint32_t lCount = 0U;

    REF_FN_ENTRY("Free_ServiceListResponse");

    if(NULL != serviceList->services)
    {
        for(lCount = 0U; lCount < serviceList->numServices; lCount++)
        {
            FreeService(&(serviceList->services[lCount]));
        }
        REF_FREE(serviceList->services);
    }

    REF_FN_EXIT(0);
    return;
}

char *getMediaTypeString(REF_API_Media_Type_t media_type)
{
    char *mediaTypeStr = NULL;

    switch(media_type)
    {
        case REF_API_MEDIA_TYPE_REGULAR:
            mediaTypeStr = REF_API_MEDIA_TYPE_REGULAR_STR;
            break;

        case REF_API_MEDIA_TYPE_INVERTED:
            mediaTypeStr = REF_API_MEDIA_TYPE_INVERTED_STR;
            break;

        default:
            mediaTypeStr = "";
            break;
    }

    return mediaTypeStr;
}

#endif /* IP_REF_SI_CLIENT */

