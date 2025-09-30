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
#include <stdio.h>
#include <string.h>
#include <memman_api.h>

#include "cmdc_api.h"
#include "cmdc_internal.h"
#include "cmdc_request.h"
#include "http_api.h"

extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;

SYSTEM_STATUS Cmdc_GetUrlForRedeemCouponRequest(const CMDC_API_Redeem_Coupon_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS   lStatus = CMDC_API_STATUS_FAILED;
    uint8_t         lAppendString[CMDC_CONST_512_BYTES] = "";
    uint8_t         *lCouponId = NULL;
    uint8_t         *lStr = NULL;

    CMDC_FN_ENTRY("Cmdc_GetUrlForRedeemCouponRequest");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

     if(request->profileId == SYSTEMSTRING_NULL_HANDLE)
     {
         CMDC_LOG_ERROR(("Invalid profileId"));
         lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
     }
     else
     {
        if(Cmdc_FormClientId(request->profileId, lAppendString, CMDC_CONST_512_BYTES) != CMDC_API_STATUS_OK)
        {
                CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
        }
        else
        {
            CMDC_URL_Strcat((char *)url, "/client/");
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            if (Cmdc_GetStringFromHandle(request->couponId, &lCouponId) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
                lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            }
            else
            {
                if(CMDC_API_STATUS_OK != CMDC_EncodeUri((const char *)lCouponId,
                                                        (char **)&lStr))
                {
                    CMDC_LOG_ERROR(("CMDC_EncodeUri failed"));
                }

                if(NULL != lStr)
                {
                    strcpy((char *)lAppendString, (const char *)lStr);
                    HTTP_API_Free((char *)lStr);
                }

                CMDC_URL_Strcat((char *)url, "/coupon/");
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

                CMDC_FREE(lCouponId);

                CMDC_LOG_INFO(("URL for redeem coupon request = %s", url));
                lStatus = CMDC_API_STATUS_OK;
            }
        }
     }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS Cmdc_GetUrlForGetMessageRequest(const CMDC_API_Get_Message_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS           lStatus = CMDC_API_STATUS_FAILED;
    uint8_t                 lAppendString[CMDC_CONST_512_BYTES]  = "";
    uint32_t                lCmdcCridImiLoop_Status = 0U;
    uint32_t                i = 0U;
    SYSTEMLANG_ISO639_CODE  lSysLangCode;

    CMDC_FN_ENTRY("Cmdc_GetUrlForGetMessageRequest");

        /* Initialize url to empty string */
    strcpy((char *)url, "");

     if(request->profileId == SYSTEMSTRING_NULL_HANDLE)
     {
         CMDC_LOG_ERROR(("Invalid profileId"));
         lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
     }
     else
     {
        if(Cmdc_FormClientId(request->profileId, lAppendString, CMDC_CONST_512_BYTES) != CMDC_API_STATUS_OK)
        {
                CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
        }
        else
        {
            CMDC_URL_Strcat((char *)url, "/client/");
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            /* Get classificationList */
            if ((request->num_of_classifIds > 0U) && (request->classificationIdList != NULL))
            {
                CMDC_URL_Strcat((char *)url, "/classification/");
                for (i = 0U; i < request->num_of_classifIds; i++)
                {
                    if(Cmdc_AppendSysLocStringToUrl(request->classificationIdList[i],
                                                                                    SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                                                    (uint8_t *)"",
                                                                                    url) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
                    }
                    else
                    {
                        lCmdcCridImiLoop_Status++;
                        /* Add "comma" after each contentId except for the last one */
                        if (i != (request->num_of_classifIds - 1U))
                        {
                            CMDC_URL_Strcat((char *)url, ",");
                        }
                    }
                }

                if(lCmdcCridImiLoop_Status <=   0U)
                {
                        CMDC_LOG_ERROR(("CRID and IMI array is zero"));
                        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
                }
            }
            else
            {
                CMDC_LOG_ERROR(("Classification list not present"));
                lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            }

            if (lStatus != CMDC_API_STATUS_INVALID_PARAMETER)
            {

                CMDC_URL_Strcat((char *)url, "/message?");

                if (request->lang != SYSTEMLANG_NONE)
                {
                    if (SYSTEMLANG_GetIso639Code(request->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
                    }
                    else
                    {
                        sprintf((char *)lAppendString, "lang=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
                        CMDC_URL_Strcat((char *)url, (char *)lAppendString);
                    }
                }
                else
                {
                    CMDC_LOG_INFO(("Language not present"));
                }
                CMDC_LOG_INFO(("URL for Promotion Message request = %s", url));
                lStatus = CMDC_API_STATUS_OK;
            }
        }
     }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


