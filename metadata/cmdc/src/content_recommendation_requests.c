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

extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;

SYSTEM_STATUS Cmdc_GetUrlForContentRatingRequest(const CMDC_API_Content_Rating_Request_t*request, uint8_t *url)
{
    SYSTEM_STATUS       lStatus = CMDC_API_STATUS_FAILED;
    uint8_t             lAppendString[CMDC_CONST_512_BYTES] = "";

    CMDC_FN_ENTRY("Cmdc_GetUrlForContentRatingRequest");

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

            sprintf((char *)lAppendString, "%d", (int32_t)request->clientType);
            CMDC_URL_Strcat((char *)url, "/clientType/");
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            CMDC_LOG_INFO(("contentSource = %d", request->contentSource));

            if ((request->contentSource <= CMDC_API_CONTENT_SOURCE_UNDEF)
                    || (request->contentSource >= CMDC_API_CONTENT_SOURCE_LAST_VALUE))
            {
                CMDC_LOG_ERROR(("Invalid contentSource"));
                lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            }
            else
            {
                switch (request->contentSource)
                {
                    case CMDC_API_CONTENT_SOURCE_VOD:
                        strcpy((char *)lAppendString, "vod");
                        break;

                    case CMDC_API_CONTENT_SOURCE_LTV:
                        strcpy((char *)lAppendString, "ltv");
                        break;

                    case CMDC_API_CONTENT_SOURCE_WIDGET:
                        strcpy((char *)lAppendString, "widget");
                        break;

                    default:
                        break;
                }

                CMDC_URL_Strcat((char *)url, (const char *) "/source/");
                CMDC_URL_Strcat((char *)url, (const char *) lAppendString);

                CMDC_URL_Strcat((char *)url, "/content/");
                if (Cmdc_AppendSysLocStringToUrl(request->contentId,
                                                                                            SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                                                            (uint8_t *)"",
                                                                                            url) != CMDC_API_STATUS_OK)
                {
                        CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
                }
                else
                {
                    if ( (((uint32_t)request->rating) < 1U) || (((uint32_t)request->rating) > 5U))
                    {
                        CMDC_LOG_ERROR(("Invalid rating"));
                        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
                    }
                    else
                    {
                        sprintf((char *)lAppendString, "%d", (uint32_t)request->rating);
                        CMDC_URL_Strcat((char *)url, (const char *)"/rating/");
                        CMDC_URL_Strcat((char *)url, (const char *) lAppendString);

                        CMDC_LOG_INFO(("URL for content rating request = %s", url));
                        lStatus = CMDC_API_STATUS_OK;
                    }
                }
            }
        }
    }
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


SYSTEM_STATUS Cmdc_GetUrlForContentRatingPostRequest(const CMDC_API_Content_Rating_Post_Request_t*request, uint8_t *url)
{
    SYSTEM_STATUS       lStatus = CMDC_API_STATUS_FAILED;
    uint8_t             lAppendString[CMDC_CONST_512_BYTES] = "";

    CMDC_FN_ENTRY("Cmdc_GetUrlForContentRatingPostRequest");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

    if(request->panelId== SYSTEMSTRING_NULL_HANDLE)
    {
        CMDC_LOG_ERROR(("Invalid profileId"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        {
           if (Cmdc_AppendSysLocStringToUrl(request->contentId,
                                             SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                             (uint8_t *)"",
                                             url) != CMDC_API_STATUS_OK)
           {
                CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
           }
            CMDC_URL_Strcat((char *)url, "/client/");

            if(Cmdc_FormClientId(request->clientId, lAppendString, CMDC_CONST_512_BYTES) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_FormClientId failed"));
            }

            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            CMDC_URL_Strcat((char *)url, "/rate?");

            if (request->rating > 0 )
            {
               sprintf((char *)lAppendString, "%d", (uint32_t)request->rating);
               CMDC_URL_Strcat((char *)url, (const char *) lAppendString);
            }

            if (request->panelId != NULL )
            {
               if (Cmdc_AppendSysLocStringToUrl(request->panelId,
                                              SYSTEMLOCATOR_PROPID_I_CLASSIFICATION_ID,
                                              (uint8_t *)"",
                                              url) != CMDC_API_STATUS_OK)
               {
                    CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
               }
            }

            if (request->likeOrDislike == TRUE)
            {
               sprintf((char *)lAppendString, "like=%s", "true");
               CMDC_URL_Strcat((char *)url, (const char *) lAppendString);
            }
            else if (request->likeOrDislike == FALSE )
            {
               sprintf((char *)lAppendString, "like=%s", "false");
               CMDC_URL_Strcat((char *)url, (const char *) lAppendString);
            }

            CMDC_LOG_INFO(("contentSource = %d", request->contentSource));

            if ((request->contentSource <= CMDC_API_CONTENT_SOURCE_UNDEF)
                    || (request->contentSource >= CMDC_API_CONTENT_SOURCE_LAST_VALUE))
            {
                CMDC_LOG_ERROR(("Invalid contentSource"));
                lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
            }
            else
            {
                switch (request->contentSource)
                {
                    case CMDC_API_CONTENT_SOURCE_VOD:
                        strcpy((char *)lAppendString, "filter=source~vod");
                        lStatus = CMDC_API_STATUS_OK;
                        break;
                    default:
                        break;
                }
            }
        }
    }
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


