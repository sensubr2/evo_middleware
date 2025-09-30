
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
#include <string.h>
#include <stdio.h>
#include "cmdc_api.h"
#include "cmdc_internal.h"
#include "cmdc_resources.h"
#include "cmdc_request.h"


#define DVB_SERVICE_STR_LEN 32U

#define ENCODED_DVB_SERVICE_STR_LEN (DVB_SERVICE_STR_LEN + 16U)   /* :// -> %3A%21%212F%21%212F */

extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;

void Cmdc_GetHttpRequestMethod(CMDC_API_Retrieval_Type_t requestType,
                               Cmdc_Http_Request_Method_t *httpRequestMethod)
{
    /* HTTP methods are different in V1 and V2 API specs */
#ifdef HEADEND_METADATA_CMDC_LEGACY /* V1 spec */

    switch(requestType)
    {
        case CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING:
        case CMDC_API_RETRIEVAL_TYPE_REDEEM_COUPON:
        case CMDC_API_RETRIEVAL_TYPE_CLICK_MESSAGE:
        case CMDC_API_RETRIEVAL_TYPE_PURCHASE_PRODUCT:
        case CMDC_API_RETRIEVAL_TYPE_RESERVE_PRODUCT:
        {
            *httpRequestMethod = CMDC_HTTP_REQUEST_METHOD_POST;
        }
        break;

        default:
        {
            *httpRequestMethod = CMDC_HTTP_REQUEST_METHOD_GET;
        }
        break;
    }

#else

    /** At present APIs supported from V2 code uses GET method only.
     * This shall be changed once V2 code supports any POST method API.
     */
    *httpRequestMethod = CMDC_HTTP_REQUEST_METHOD_GET;

    switch(requestType)
    {
        case CMDC_API_RETRIEVAL_TYPE_CONTENT_RATING_POST:
        {
            *httpRequestMethod = CMDC_HTTP_REQUEST_METHOD_POST;
        }
        break;
    }
#endif

    return;
}


SYSTEM_STATUS Cmdc_GetChannelStrFromLocator(const SYSTEMLOCATOR_Handle *channels, uint32_t number_of_channels,
                                            uint8_t **string)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint32_t        lCount = 0U, lOnid = 0U, lTsid = 0U, lSvcid = 0U;
    uint8_t         *lStr = NULL;
    uint8_t         *lEscStr = NULL;
    uint8_t         lTempStr[CMDC_CONST_32_BYTES] = "";
    uint32_t        lMaxStrLen = 0U;

    CMDC_FN_ENTRY("Cmdc_GetChannelStrFromLocator");

    if((channels == NULL) || (number_of_channels == 0U))
    {
        CMDC_LOG_ERROR(("Invalid input params"));
    }
    else
    {
        lMaxStrLen = number_of_channels * ENCODED_DVB_SERVICE_STR_LEN;
        lStr = (uint8_t *)MEMMAN_API_AllocStaticP(cmdcMemPoolHandle, (number_of_channels * ENCODED_DVB_SERVICE_STR_LEN));
        strcpy((char *)lStr, "");
        for(lCount = 0U; lCount < number_of_channels; lCount++)
        {
            if (SYSTEMLOCATOR_GetIntegerProperty(channels[lCount],
                                                 SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                                 &lOnid) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID) FAILED"));
            }
            else if (SYSTEMLOCATOR_GetIntegerProperty(channels[lCount],
                                                      SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                                      &lTsid) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR (("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID) FAILED"));
            }
            else if (SYSTEMLOCATOR_GetIntegerProperty(channels[lCount],
                                                      SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                                      &lSvcid) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetIntegerProperty(SYSTEMLOCATOR_PROPID_I_SERVICE_ID) FAILED"));
            }
            else
            {
                CMDC_LOG_INFO(("tsId = %d onId = %d, sId = %d", lOnid, lTsid, lSvcid));
                /* X = "dvb://onid.tsid.sid" is encoded as
                for multiple channels it will be formated like X,X,X .... */
                (void)snprintf((char *)lTempStr, CMDC_CONST_32_BYTES, "dvb://%04x.%04x.%04x", lOnid, lTsid, lSvcid);
                if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)lTempStr,
                                                        (char **)&lEscStr))
                {
                    CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
                }
                else
                {
                    (void)snprintf((char *)lStr, lMaxStrLen, "%s%s%s", (char *)lStr, lCount?",":"", lEscStr);
                    HTTP_API_Free((char *)lEscStr);
                }
                CMDC_LOG_INFO(("%s", lStr));
            }
        }

        if(lStr)
        {
            *string = lStr;
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

#if !defined (HEADEND_METADATA_CMDC_CMC) && !defined (BSKYB_SUPPORT_HEP_WITH_OIG)
SYSTEM_STATUS Cmdc_AppendSysStringToUrl(SYSTEMSTRING_Handle sysStrHandle, const uint8_t *preStr, uint8_t *url)
{
    SYSTEM_STATUS lStatus   = CMDC_API_STATUS_FAILED;
    uint8_t       *lStr     = NULL;
    uint8_t       *lEscStr  = NULL;

    CMDC_FN_ENTRY("Cmdc_AppendSysStringToUrl");

    if(sysStrHandle != SYSTEMSTRING_NULL_HANDLE)
    {
        if (Cmdc_GetStringFromHandle(sysStrHandle, &lStr) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
        }
        else
        {
            strcat((char *)url, (const char *)preStr);
            if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)lStr,
                                                    (char **)&lEscStr))
            {
                CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
            }
            else
            {
                strcat((char *)url, (const char *)lEscStr);
                HTTP_API_Free((char *)lEscStr);
            }
            CMDC_FREE(lStr);
            lStr = NULL;
            lStatus = CMDC_API_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
#endif


SYSTEM_STATUS Cmdc_FormClientId(SYSTEMSTRING_Handle profileId, uint8_t *clientId, uint32_t maxLength)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_FAILED;
    uint8_t       *lProfileId = NULL;
    uint8_t       *lStr = NULL;
    uint8_t       *lStbId = NULL;
    uint8_t       *lHouseHoldId = NULL;

    CMDC_FN_ENTRY("Cmdc_FormClientId");

    if (Cmdc_GetStringFromHandle(profileId, &lProfileId) != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
    }
    else
    {
        if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)lProfileId,
                                                (char **)&lStr))
        {
            CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
        }

        if(CMDC_API_STATUS_OK != CMDC_getStbId(&lStbId))
        {
            CMDC_LOG_WARN(("CMDC_getStbId failed"));
        }

        if(CMDC_API_STATUS_OK != CMDC_getHouseHoldId(&lHouseHoldId))
        {
            CMDC_LOG_WARN(("CMDC_getHouseHoldId failed"));
        }

        (void)snprintf((char *)clientId, (maxLength - 1), "%s~%s~%s", (lStbId != NULL)? (char *)lStbId: (char *)"",
                (lStr != NULL)? (char *)lStr: "",
                        (lHouseHoldId!= NULL)? (char *)lHouseHoldId: "");

        if(lStr != NULL)
        {
            HTTP_API_Free((char *)lStr);
        }

        if(lStbId != NULL)
        {
            CMDC_FREE(lStbId);
        }

        if(lHouseHoldId != NULL)
        {
            CMDC_FREE(lHouseHoldId);
        }

        CMDC_FREE(lProfileId);
        lStatus = CMDC_API_STATUS_OK;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

