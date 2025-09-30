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
*  File Name        : ref_client_request.c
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

#define REF_MAX_URL_STR_LEN (100)

static SYSTEM_STATUS REF_GetCommOptionHttpHostEntityHeader(uint32_t numCommOptions,
                                                            const REF_API_Comm_Options_t *commOptions,
                                                            HTTP_API_Slist_t **headList)
{
    uint8_t *hostHeader = NULL;
    SYSTEMSTRING_Handle sysHndl = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_GetCommOptionHttpHostEntityHeader");

    status = REF_GetCommOptionHostHeaderValue(numCommOptions,
                                                   commOptions,
                                                   &sysHndl);

    if((REF_API_STATUS_OK == status) && (SYSTEMSTRING_NULL_HANDLE != sysHndl))
    {
        status = REF_GetStringFromHandle(sysHndl, &hostHeader);

        if((REF_API_STATUS_OK == status) && (NULL != hostHeader))
        {
            status = REF_FrameHttpHostEntityHeader(hostHeader,
                                                    headList);

            if(REF_API_STATUS_OK == status)
            {
                REF_LOG_INFO(("HTTP Host entity header is framed succesfully"));
            }

            REF_FREE(hostHeader);
            hostHeader = NULL;
        }
        else
        {
            REF_LOG_ERROR(("Unable to get the string from system-string"));
        }
    }
    else
    {
        REF_LOG_INFO(("Unable to get the Host entity header communication option"));
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_ClientRequestHandleDestroy(REF_API_Request_Handle requestHdl)
{
    SYSTEM_STATUS status = REF_API_STATUS_FAILED;

    REF_FN_ENTRY("REF_ClientRequestHandleDestroy");

    if(REF_HandleDestroy(requestHdl) != REF_API_STATUS_OK)
    {
        REF_LOG_ERROR(("REF_HandleCreate failed"));
    }
    else
    {
        REF_LOG_INFO(("Client request handle 0x%x successfully destroyed", requestHdl));
        status = REF_API_STATUS_OK;
    }

    REF_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS REF_Perform_Request(REF_API_Request_Handle request_handle)
{

    SYSTEM_STATUS                   uiStatus = REF_API_STATUS_FAILED;
    SYSTEM_STATUS                   uiStateChangeStatus = REF_API_STATUS_FAILED;
    REF_STATE previous_state = REF_STATE_INVALID;

    REF_FN_ENTRY("REF_Perform_Request");

/*Request is in progress of parsing and trying to reset the filters
  So, locking and making things to wait till response thread is done */
    uiStateChangeStatus = attempt_to_state_Change(request_handle,
                                                  NULL,
                                                  REF_EVENT_PERFORM_REQUEST,
                                                  &previous_state);

    if(REF_API_STATUS_OK == uiStateChangeStatus)
    {
        uiStatus = REF_Request_Perfomer_Request_Perform(request_handle);
    }
    else
    {
        REF_LOG_ERROR(("attempt_to_state_Change failed"));
        uiStatus = REF_API_STATUS_FAILED;
    }


/* Put the state back to READY if there is an error apart from State Machine */
    if( (REF_API_STATUS_OK != uiStatus) &&
        (REF_API_STATUS_OK == uiStateChangeStatus) )
    {
        attempt_to_state_Change(request_handle,
                                NULL,
                                REF_EVENT_CANCEL,
                                &previous_state);

        uiStatus = REF_API_STATUS_FAILED;
    }


    REF_FN_EXIT(uiStatus);
    return uiStatus;

}

/*!
 * @brief
 * Causes tha actual request to be performed.
 * 1) REF-C takes all the properties associated in the REF_Request_Configure()
 * 2) REF-C gets filter and sort params associated to the request handle.
 * 3) Validate all the above parameters at each API level and here as well - if required
 * 4) Build the request string for REF Server using the above (1) to (3)
 * 5) Perform the request - which is: Send the request to REF Server.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with REF
 *
 *
 * @retval REF_API_STATUS_OK - if request is performed successfully.
 * @retval REF_API_STATUS_FAILED - if request is failed, because if parameters are not good or if REF is sleeping
 *                                or if a request is already going on for the same request_handle.
 * @retval REF_API_STATUS_REQUEST_IN_PROGRESS - if the same request_handle is already requested to 'Perform' and in progress for send / receive.
 */

SYSTEM_STATUS REF_Request_Perfomer_Request_Perform(REF_API_Request_Handle request_handle)
{
    REF_Request_Data_Instance tReqDataInfo1 = {0U};
    REF_Request_Data_Instance *pReqDataInfo2 = NULL;
    uint8_t                    *pReqUrl = NULL;
    REF_Http_Request_Method_t tHTTPReqMethod = REF_HTTP_REQUEST_METHOD_UNDEFINED;
    REF_Http_UserData_t       userData;
    SYSTEM_STATUS              httpStatus = HTTP_API_E_OK;
    SYSTEM_STATUS              retStatus = REF_API_STATUS_FAILED;
    SYSTEM_STATUS              refIntStatus = REF_API_STATUS_FAILED;
    HTTP_API_Slist_t           *headerList = NULL;
    REF_Post_Payload_t        *postBodyData = NULL;
    uint8_t                    *jsonbody = NULL;

    REF_FN_ENTRY("REF_Request_Perfomer_Request_Perform");

    do
    {
        if(REF_GetRequestInfo(request_handle, &pReqDataInfo2) != REF_API_STATUS_OK)
        {
            REF_LOG_ERROR(("REF_GetRequestInfo failed"));
            break;
        }

        REF_InitializeRequestInfo(&tReqDataInfo1);

        /* Free the error response if any associated with previous perform */
        if(NULL != pReqDataInfo2->ExtndErrorInfo)
        {
            (void)REF_Free_ExtndErrorInfo(pReqDataInfo2->ExtndErrorInfo);
            pReqDataInfo2->ExtndErrorInfo = NULL;
        }

        if((tReqDataInfo1.httpSessionHdl = HTTP_API_SessionCreate()) == NULL)
        {
            httpStatus = HTTP_API_E_INTERNAL_ERROR;
            REF_LOG_ERROR(("HTTP_API_SessionCreate failed"));
            break;
        }

        if(REF_UpdateRequestInfo(request_handle, &tReqDataInfo1) != REF_API_STATUS_OK)
        {
            REF_LOG_ERROR(("REF_UpdateRequestInfo failed"));
            break;
        }

        /* Need to be configured generically */
        pReqUrl = (uint8_t *)REF_MALLOC(REF_MAX_URL_STR_LEN);
        memset((void *)pReqUrl, '\0', REF_MAX_URL_STR_LEN);

        if(REF_GenerateRequestURL(pReqDataInfo2->req_config_params.query, pReqDataInfo2->req_config_params.reqId, &pReqUrl) != REF_API_STATUS_OK)
        {
            REF_LOG_ERROR(("REF_GenerateRequestURL failed"));
            break;
        }

        REF_GetHttpRequestMethod(pReqDataInfo2->req_config_params.reqId, &tHTTPReqMethod);

        REF_LOG_MIL(("Request handle = %0x, Request Url: %s %s", request_handle, tHTTPReqMethod==REF_HTTP_REQUEST_METHOD_GET?"GET":"POST", pReqUrl));

        userData.uiUserDataType = REF_HTTP_USERDATA_V2;

        userData.tUserData.tRequestHdl = pReqDataInfo2->request_handle;

        /* append host header if-any */
        (void)REF_GetCommOptionHttpHostEntityHeader(pReqDataInfo2->numCommOptions,
                                                     pReqDataInfo2->commOptions,
                                                     &headerList);


        userData.postBodyData = NULL;

        if(pReqDataInfo2->rootNode != NULL)
        {
            jsonbody = SYSTEMUTIL_JSON_Print(pReqDataInfo2->rootNode, refSysUtilCtx);
            postBodyData = REF_MALLOC(sizeof(REF_Post_Payload_t));
            if(postBodyData != NULL)
            {
                postBodyData->payload = jsonbody;
                postBodyData->payloadSize = strlen((char *)jsonbody);
                userData.postBodyData = postBodyData;
            }
            else
            {
                REF_LOG_ERROR(("malloc failed for size %d", sizeof(REF_Post_Payload_t)));
            }
        }

        refIntStatus = REF_SendRequestToHttp(userData,
                                               tReqDataInfo1.httpSessionHdl,
                                               tHTTPReqMethod,
                                               pReqUrl,
                                               &httpStatus,
                                               headerList,
                                               REF_CLIENT_VERSION_v2);
        if(NULL != headerList)
        {
            HTTP_API_SlistFreeAll(headerList);
            headerList = NULL;
        }

    }while(0);

    /* If Status is NOT OK and httpSession has been created, we need to destroy it */
    /* and also update the request data info */
    if(REF_API_STATUS_OK != refIntStatus)
    {
        if(NULL != tReqDataInfo1.httpSessionHdl)
        {
            HTTP_API_SessionDestroy(tReqDataInfo1.httpSessionHdl);
            tReqDataInfo1.httpSessionHdl = NULL;
            if(REF_UpdateRequestInfo(request_handle, &tReqDataInfo1) != REF_API_STATUS_OK)
            {
                REF_LOG_ERROR(("REF_UpdateRequestInfo failed"));
            }
        }
    }

    if(REF_API_STATUS_OK != refIntStatus)
    {
        if(HTTP_API_E_OK != httpStatus)
        {
            (void)REF_Set_ExtndComunicationError(pReqDataInfo2, httpStatus);
            retStatus = REF_API_STATUS_HTTP_COMM_ERROR;
        }
        else
        {
            (void)REF_Set_ExtndInternalError(pReqDataInfo2, refIntStatus);
            retStatus = refIntStatus;
        }
    }
    else
    {
        retStatus = refIntStatus;
    }

    if(NULL != pReqUrl)
    {
        REF_FREE(pReqUrl);
        pReqUrl = NULL;
    }

    REF_FN_EXIT(retStatus);
    return retStatus;
}
/** @endcond */


/** @cond PUBLIC_API */
/*!
 * @brief
 * Cancels a created/performed request.
 *
 * 1) Canceling the request can be done - only if 'Perform' is failed.
 * 2) After REF Client notified of the response, Cancelling the request does not make any sense, so Cancel will be failed.
 * 3) Cancelling the performed 'In Progress' request_handle will eventually free up the response being received / processed in the REF Client.
 *  So, REF Client will not notify (REF_API_ResponseListenerCb) any response, if Cancel is done.
 *
 * @param[in]
 * request_handle - Client's request Handle registered with REF
 *
 *
 * @retval REF_API_STATUS_OK - if request is cancelled successfully.
 * @retval REF_API_STATUS_FAILED - if cancellation is failed, because if the request is not yet performed
 *                                or if a request handle is invalid.
 */

SYSTEM_STATUS REF_Request_Perfomer_Request_Cancel(REF_API_Request_Handle request_handle)
{
    SYSTEM_STATUS uiStatus = REF_API_STATUS_FAILED;
    REF_Request_Data_Instance *pReqDataInfo;

    REF_FN_ENTRY("REF_Request_Perfomer_Request_Cancel");

    do
    {
        if(REF_GetRequestInfo(request_handle, &pReqDataInfo) != REF_API_STATUS_OK)
        {
            REF_LOG_ERROR(("REF_GetRequestInfo failed"));
            break;
        }

        if(pReqDataInfo->httpSessionHdl == NULL)
        {
            break;
        }

        if(REF_API_STATUS_OK != REF_CancelDownload(pReqDataInfo->httpSessionHdl))
        {
            REF_LOG_ERROR(("REF_CancelDownload failed"));
            /*REF_CancelDownload() will fail even if one chunk of response has obtained*/
            /*If client to ref call cancel_request() at this point then cancel downl;oad wil fail*/
            /*but cancel_request_should not fail*/
            /*break;*/
        }
        uiStatus = REF_API_STATUS_OK;
    }while(0);

    REF_FN_EXIT(uiStatus);
    return uiStatus;
}
/** @endcond */

#endif /* IP_REF_SI_CLIENT */

