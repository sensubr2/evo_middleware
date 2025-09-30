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

#include <http_api.h>
#include <http_api_async.h>
#include <string.h>

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_request.h"
#include "cmdc_communication.h"

#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_req_perf.h"
#include "cmdc_idman_pcm.h"
#include "cmdc_urlgenerator.h"
#include "parser_api.h"

extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;

static SYSTEM_STATUS CMDC_Request_Performer_IsRequestRandomized(CMDC_API_Request_Handle request_handle,bool *isRandomized,uint32_t *randomPeriod);


#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
static SYSTEM_STATUS CMDC_isOfferCookieNeedToBeSet(CMDC_Request_Data_Instance *requestDataInstance);
#endif

extern void CMDC_setCurrentState(CMDC_API_AvailabilityStatus_t value);
extern void CMDC_getCurrentState(CMDC_API_AvailabilityStatus_t *value);

static SYSTEM_STATUS Cmdc_GetCommOptionHttpHostEntityHeader(uint32_t numCommOptions,
                                                            const CMDC_API_Comm_Options_t *commOptions,
                                                            HTTP_API_Slist_t **headList)
{
    uint8_t *hostHeader = NULL;
    SYSTEMSTRING_Handle sysHndl = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;

    CMDC_FN_ENTRY("Cmdc_GetCommOptionHttpHostEntityHeader");

    status = CMDC_RCM_GetCommOptionHostHeaderValue(numCommOptions,
                                                   commOptions,
                                                   &sysHndl);

    if((CMDC_API_STATUS_OK == status) && (SYSTEMSTRING_NULL_HANDLE != sysHndl))
    {
        status = Cmdc_GetStringFromHandle(sysHndl, &hostHeader);

        if((CMDC_API_STATUS_OK == status) && (NULL != hostHeader))
        {
            status = Cmdc_FrameHttpHostEntityHeader(hostHeader,
                                                    headList);

            if(CMDC_API_STATUS_OK == status)
            {
                CMDC_LOG_INFO(("HTTP Host entity header is framed succesfully"));
            }

            CMDC_FREE(hostHeader);
            hostHeader = NULL;
        }
        else
        {
            CMDC_LOG_ERROR(("Unable to get the string from system-string"));
        }
    }
    else
    {
        CMDC_LOG_INFO(("Unable to get the Host entity header communication option"));
    }

    CMDC_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS CMDC_API_Perform_Request(CMDC_API_Request_Handle request_handle)
{

    SYSTEM_STATUS                   status = CMDC_API_STATUS_FAILED;
    CMDC_API_AvailabilityStatus_t   lCmdcCurrentState = CMDC_API_AVAILABLE;

    CMDC_FN_ENTRY("CMDC_API_Perform_Request");

    CMDC_getCurrentState((CMDC_API_AvailabilityStatus_t *)&lCmdcCurrentState);

    if(CMDC_API_UNAVAILABLE == lCmdcCurrentState)
    {
        CMDC_LOG_ERROR(("CMDC is UNAVAILABLE"));
        status = CMDC_API_STATUS_UNAVAILABLE;
    }
    else if(CMDC_API_STATUS_OK != CMDC_Perform_Request(request_handle))
    {
        CMDC_LOG_ERROR(("CMDC_API_Perform_Request Failed"));
    }
    else
    {
        status = CMDC_API_STATUS_OK;
    }
    CMDC_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS CMDC_Perform_Request(CMDC_API_Request_Handle request_handle)
{

    SYSTEM_STATUS                   uiStatus = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS                   uiStateChangeStatus = CMDC_API_STATUS_FAILED;
    bool                            isRandomized;
    uint32_t                        randomPeriod;
    SYSTEMTIME_TIMEDATE             executionTime;
    CMDC_STATE previous_state = CMDC_STATE_INVALID;

    CMDC_FN_ENTRY("CMDC_Perform_Request");

/*Request is in progress of parsing and trying to reset the filters
  So, locking and making things to wait till response thread is done */
    uiStateChangeStatus = attempt_to_state_Change(request_handle,
                                                  NULL,
                                                  CMDC_EVENT_PERFORM_REQUEST,
                                                  &previous_state);

    if(CMDC_API_STATUS_OK == uiStateChangeStatus)
    {
        if (CMDC_Request_Performer_IsRequestRandomized(request_handle,&isRandomized,&randomPeriod) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_Request_Performer_IsRequestRandomized failed"));
        }
        else if (isRandomized == false)
        {
            uiStatus = CMDC_Request_Perfomer_Request_Perform(request_handle);
        }
        else if(CMDC_RCM_AddRequest_To_Delay_List(request_handle,randomPeriod,&executionTime) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_RCM_AddRequest_To_Delay_List failed"));
        }
        else
        {
            uiStatus = CMDC_API_STATUS_OK;
        }
    }
    else
    {
        CMDC_LOG_ERROR(("attempt_to_state_Change failed"));
        uiStatus = CMDC_API_STATUS_FAILED;
    }


/* Put the state back to READY if there is an error apart from State Machine */
    if( (CMDC_API_STATUS_OK != uiStatus) &&
        (CMDC_API_STATUS_OK == uiStateChangeStatus) )
    {
        attempt_to_state_Change(request_handle,
                                NULL,
                                CMDC_EVENT_CANCEL,
                                &previous_state);

        uiStatus = CMDC_API_STATUS_FAILED;
    }


    CMDC_FN_EXIT(uiStatus);
    return uiStatus;

}

/*!
 * @brief
 * Causes tha actual request to be performed.
 * 1) CMDC-C takes all the properties associated in the CMDC_RCM_Request_Configure()
 * 2) CMDC-C gets filter and sort params associated to the request handle.
 * 3) Validate all the above parameters at each API level and here as well - if required
 * 4) Build the request string for CMDC Server using the above (1) to (3)
 * 5) Perform the request - which is: Send the request to CMDC Server.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 *
 *
 * @retval CMDC_API_STATUS_OK - if request is performed successfully.
 * @retval CMDC_API_STATUS_FAILED - if request is failed, because if parameters are not good or if CMDC is sleeping
 *                                or if a request is already going on for the same request_handle.
 * @retval CMDC_API_STATUS_REQUEST_IN_PROGRESS - if the same request_handle is already requested to 'Perform' and in progress for send / receive.
 */

SYSTEM_STATUS CMDC_Request_Perfomer_Request_Perform(CMDC_API_Request_Handle request_handle)
{
    CMDC_Request_Data_Instance tReqDataInfo1 = {0U};
    CMDC_Request_Data_Instance *pReqDataInfo2 = NULL;
    uint8_t                    *pReqUrl = NULL;
    Cmdc_Http_Request_Method_t tHTTPReqMethod = CMDC_HTTP_REQUEST_METHOD_UNDEFINED;
    Cmdc_Http_UserData_t       userData;
    SYSTEM_STATUS              httpStatus = HTTP_API_E_OK;
    SYSTEM_STATUS              retStatus = CMDC_API_STATUS_FAILED;
    SYSTEM_STATUS              cmdcIntStatus = CMDC_API_STATUS_FAILED;
    Cmdc_Post_Payload_t        *postBodyData = NULL;
    uint8_t                    *jsonbody = NULL;

    CMDC_FN_ENTRY("CMDC_Request_Perfomer_Request_Perform");

    do
    {
        if(CMDC_RCM_GetRequestInfo(request_handle, &pReqDataInfo2) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_RCM_GetRequestInfo failed"));
            break;
        }

        CMDC_RCM_InitializeRequestInfo(&tReqDataInfo1);

        /* Free the error response if any associated with previous perform */
        if(NULL != pReqDataInfo2->ExtndErrorInfo)
        {
            (void)CMDC_RCM_Free_ExtndErrorInfo(pReqDataInfo2->ExtndErrorInfo);
            pReqDataInfo2->ExtndErrorInfo = NULL;
        }

        if((tReqDataInfo1.httpSessionHdl = HTTP_API_SessionCreate()) == NULL)
        {
            httpStatus = HTTP_API_E_INTERNAL_ERROR;
            CMDC_LOG_ERROR(("HTTP_API_SessionCreate failed"));
            break;
        }

        if(CMDC_RCM_UpdateRequestInfo(request_handle, &tReqDataInfo1) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_RCM_UpdateRequestInfo failed"));
            break;
        }

        if(CMDC_URLG_GenerateRequestURL(pReqDataInfo2, &pReqUrl) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_URLG_GenerateRequestURL failed"));
            break;
        }

        Cmdc_GetHttpRequestMethod(pReqDataInfo2->req_config_params.reqId, &tHTTPReqMethod);

#if PRINT_FULL_BUFFER
        CMDC_LOG_MIL(("Request handle = %0x %s", request_handle, tHTTPReqMethod==CMDC_HTTP_REQUEST_METHOD_GET?"GET":"POST"));
        CMDC_PRINT_FULL_BUFFER("Request Url", pReqUrl);
#else
        CMDC_LOG_MIL(("Request handle = %0x, Request Url: %s %s", request_handle, tHTTPReqMethod==CMDC_HTTP_REQUEST_METHOD_GET?"GET":"POST", pReqUrl));
#endif


        userData.uiUserDataType = CMDC_HTTP_USERDATA_V2;

        userData.tUserData.tRequestHdl = pReqDataInfo2->request_handle;

        if(NULL != pReqDataInfo2->commOptionsHeaderList )
        {
            HTTP_API_SlistFreeAll(pReqDataInfo2->commOptionsHeaderList);
            pReqDataInfo2->commOptionsHeaderList = NULL;
        }

        /* append host header if-any */
        (void)Cmdc_GetCommOptionHttpHostEntityHeader(pReqDataInfo2->numCommOptions,
                                                     pReqDataInfo2->commOptions,
                                                     &(pReqDataInfo2->commOptionsHeaderList));

#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
        /*As per the present requirment, content list request need to set cookie option,
          if the CMDC_API_FILTER_B_IS_ENTITLED filter is set.
          TODO: functionality to configure multipele cookie types need to be included,
          As CMDC_configureCookie with the request.
          For present use case/need setting offercookieoption serves the purpose.
          */
        if(CMDC_API_STATUS_OK == CMDC_isOfferCookieNeedToBeSet(pReqDataInfo2))
        {
            /*Include cookie header in HTTP Request if offerCookie is required*/
            if(CMDC_API_STATUS_OK != Cmdc_SetCookieHeaderToHTTPRequest(pReqDataInfo2->httpSessionHdl,
                                                                       pReqDataInfo2->cookie))
            {
                CMDC_LOG_INFO(("Offer CookieHeader has not been set"));
            }
        }
#endif
        userData.postBodyData = NULL;

        if(pReqDataInfo2->rootNode != NULL)
        {
            jsonbody = renderObjectToText(pReqDataInfo2->rootNode, 0, 1);
            postBodyData = CMDC_MALLOC(sizeof(Cmdc_Post_Payload_t));
            if(postBodyData != NULL)
            {
                postBodyData->payload = jsonbody;
                postBodyData->payloadSize = strlen((char *)jsonbody);
                userData.postBodyData = postBodyData;
            }
            else
            {
                CMDC_LOG_ERROR(("malloc failed for size %d", sizeof(Cmdc_Post_Payload_t)));
            }
        }

        cmdcIntStatus = Cmdc_SendRequestToHttp(userData,
                                               tReqDataInfo1.httpSessionHdl,
                                               tHTTPReqMethod,
                                               pReqUrl,
                                               &httpStatus,
                                               pReqDataInfo2->commOptionsHeaderList,
                                               CMDC_CLIENT_VERSION_v2);
    }while(0);

    /* If Status is NOT OK and httpSession has been created, we need to destroy it */
    /* and also update the request data info */
    /* CQ1150519, CQ1149764  */
    if(CMDC_API_STATUS_OK != cmdcIntStatus)
    {
        if(NULL != tReqDataInfo1.httpSessionHdl)
        {
            HTTP_API_SessionDestroy(tReqDataInfo1.httpSessionHdl);
            tReqDataInfo1.httpSessionHdl = NULL;
            if(CMDC_RCM_UpdateRequestInfo(request_handle, &tReqDataInfo1) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("CMDC_RCM_UpdateRequestInfo failed"));
            }
        }

        if (NULL != pReqDataInfo2->commOptionsHeaderList)
        {
            HTTP_API_SlistFreeAll(pReqDataInfo2->commOptionsHeaderList);
            pReqDataInfo2->commOptionsHeaderList = NULL;
        }
    }

    if(CMDC_API_STATUS_OK != cmdcIntStatus)
    {
        if(HTTP_API_E_OK != httpStatus)
        {
            (void)CMDC_RCM_Set_ExtndComunicationError(pReqDataInfo2, httpStatus);
            retStatus = CMDC_API_STATUS_HTTP_COMM_ERROR;
        }
        else
        {
            (void)CMDC_RCM_Set_ExtndInternalError(pReqDataInfo2, cmdcIntStatus);
            retStatus = cmdcIntStatus;
        }
    }
    else
    {
        retStatus = cmdcIntStatus;
    }

    if(NULL != pReqUrl)
    {
        CMDC_FREE(pReqUrl);
        pReqUrl = NULL;
    }

    CMDC_FN_EXIT(retStatus);
    return retStatus;
}
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Cancels a created/performed request.
 *
 * 1) Canceling the request can be done - only if 'Perform' is failed.
 * 2) After CMDC Client notified of the response, Cancelling the request does not make any sense, so Cancel will be failed.
 * 3) Cancelling the performed 'In Progress' request_handle will eventually free up the response being received / processed in the CMDC Client.
 *  So, CMDC Client will not notify (CMDC_API_ResponseListenerCb) any response, if Cancel is done.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with CMDC
 *
 *
 * @retval CMDC_API_STATUS_OK - if request is cancelled successfully.
 * @retval CMDC_API_STATUS_FAILED - if cancellation is failed, because if the request is not yet performed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS CMDC_Request_Perfomer_Request_Cancel(CMDC_API_Request_Handle request_handle)
{
    SYSTEM_STATUS uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance *pReqDataInfo;

    CMDC_FN_ENTRY("CMDC_Request_Perfomer_Request_Cancel");

    do
    {
        if(CMDC_RCM_RemoveRequestFromDelayList(request_handle) == CMDC_API_STATUS_OK)
        {
            CMDC_LOG_INFO(("Request removed from list of delayed requests"));
            uiStatus = CMDC_API_STATUS_OK;
            break;
        }

        if(CMDC_RCM_GetRequestInfo(request_handle, &pReqDataInfo) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("CMDC_RCM_GetRequestInfo failed"));
            break;
        }

        if(pReqDataInfo->httpSessionHdl == NULL)
        {
            break;
        }

        if(CMDC_API_STATUS_OK != Cmdc_CancelDownload(pReqDataInfo->httpSessionHdl))
        {
            CMDC_LOG_ERROR(("Cmdc_CancelDownload failed"));
            /*Cmdc_CancelDownload() will fail even if one chunk of response has obtained*/
            /*If client to cmdc call cancel_request() at this point then cancel downl;oad wil fail*/
            /*but cancel_request_should not fail*/
            /*break;*/
        }
        uiStatus = CMDC_API_STATUS_OK;
    }while(0);

    CMDC_FN_EXIT(uiStatus);
    return uiStatus;
}
/** @endcond */

static SYSTEM_STATUS CMDC_Request_Performer_IsRequestRandomized(CMDC_API_Request_Handle request_handle,bool *isRandomized,uint32_t *randomPeriod)
{
    SYSTEM_STATUS               uiStatus = CMDC_API_STATUS_FAILED;
    CMDC_Request_Data_Instance  *cmdcReqDataInstance;

    CMDC_FN_ENTRY("CMDC_Request_Performer_IsRequestRandomized");

    *isRandomized = false;
    *randomPeriod = 0U;

    if(CMDC_RCM_GetRequestInfo(request_handle, &cmdcReqDataInstance) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("CMDC_RCM_GetRequestInfo failed"));
    }
    else if (cmdcReqDataInstance == NULL)
    {
        CMDC_LOG_ERROR(("NULL parameters"));
    }
    else if (cmdcReqDataInstance->req_config_params.reqId != CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL)
    {
        /*this is not a Content Detail request. No randomization reuired */
        uiStatus = CMDC_API_STATUS_OK;
    }
    else
    {
        *isRandomized = cmdcReqDataInstance->req_random_config_params.useRandom;
        *randomPeriod = cmdcReqDataInstance->req_random_config_params.randomValue;
        uiStatus = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(uiStatus);
    return uiStatus;
}

#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG) 
/*
@brief
    To set offer cookie option with the HTTP header, we need to set cookie type for the
  content request with the request data instance, presently we are doing this for specifically
  for offer cookie, later we need to configure cookie for multiple use cases at that time we
  will be required with an interface which will configure cookie for multiple srequest
*/
static SYSTEM_STATUS CMDC_isOfferCookieNeedToBeSet(CMDC_Request_Data_Instance *requestDataInstance)
{
    SYSTEM_STATUS status = CMDC_API_STATUS_FAILED;
    CMDC_ParamBag_Parameter_t *pParam = NULL;

    CMDC_FN_ENTRY("CMDC_isOfferCookieNeedToBeSet");

    if(CMDC_API_STATUS_OK == CMDC_ParamBag_GetParameter(requestDataInstance->filter_param_handle,
                                                    (CMDC_PARAMBAG_PARAM_ID)CMDC_API_FILTER_B_IS_ENTITLED,
                                                    &pParam))
    {
        requestDataInstance->cookie = CMDC_COOKIE_TYPE_OFFER;
        status = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(status);
    return status;
}
#endif
