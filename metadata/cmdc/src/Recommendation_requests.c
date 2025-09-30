/*
   Copyright (c) NDS Limited 2006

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

#include "cmdc_api.h"
#include "cmdc_internal.h"
#include "memman_api.h"
#include "cmdc_request.h"

#define CMDC_MAX_SYSLOC_STRING_SIZE         128U

extern DIAG_LOG_uiSegmentId_t   cmdcDiagSegId;

#define CMDC_CLIENT_STR             "client"
#define CMDC_CLIENT_TYPE_STR        "clientType"
#define CMDC_GENRE_STR              "genre"
#define CMDC_CLASSIFICATION_STR     "classification"
#define CMDC_CHANNEL_STR            "channel"
#define CMDC_WINDOW_STR             "window"
#define CMDC_CHANNEL_CONTENT_STR    "channelAndContent"
#define CMDC_SOURCE_CONTENT_STR     "sourceAndContent"
#define CMDC_SOURCE_STR             "source"
#define CMDC_CONTENT_STR            "content"
#define CMDC_CON_PREF_REC_STR       "/content/preference/recommend?"
#define CMDC_CON_COX_REC_STR        "/content/context/recommend?"
#define CMDC_RATING_STR             "rating"
#define CMDC_PRODUCT_STR            "product"

#define CMDC_BRODCASTER_STR         "broadcaster"
#define CMDC_CONTENT_SIZE_STR       "contentSize"

#define CMDC_RATING_START           1
#define CMDC_RATING_END             5

#define CMDC_COMMA_SEPERATED                ","
#define CMDC_APPEND_NULL                    (uint8_t)'\0'
#define CMDC_BACK_SLASH                     '/'
#define CMDC_TILDE                          "~"
#define CMDC_OPEN_BRACE                     "["
#define CMDC_CLOSE_BRACE                    "]"
#define CMDC_HTTP_VER                       " HTTP/1.1"
#define CMDC_TRUE                           "true"
#define CMDC_FALSE                          "false"

char gacSource     [3][12]  = {"vod", "ltv", "widget"};
char gacdirection  [2][12]  = {"forward", "backward"};
char gacContentSize[3][12]  = {"basic", "standard", "detailed"};
char gacProduct    [3][12]  = {"default", "all"};

SYSTEM_STATUS Cmdc_GetUrlForContentPrefRecommendationReq(CMDC_API_Recommend_Content_By_Preference_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS                                       lStatus = CMDC_API_STATUS_FAILED;
    uint8_t                                             lAppendString[CMDC_CONST_512_BYTES] = "";
    SYSTEMLANG_ISO639_CODE                              lSysLangCode;
    CMDC_API_Recommend_Content_By_Preference_Request_t  *lRecommendedContent;
    uint8_t                                             *lStr = NULL;
    uint16_t                                            i = 0U;

    CMDC_FN_ENTRY("Cmdc_GetUrlForContentPrefRecommendationReq");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

    sprintf ((char *) lAppendString , "/%s/" , CMDC_CLIENT_STR);
    CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

    lRecommendedContent = (CMDC_API_Recommend_Content_By_Preference_Request_t *)request;
    if((lRecommendedContent->profileId == SYSTEMSTRING_NULL_HANDLE) ||
       (lRecommendedContent->num_of_windows == 0U) ||
       (lRecommendedContent->windows == NULL) ||
       (lRecommendedContent->clientType == 0U))
    {
        CMDC_LOG_ERROR(("Mandatory params are missing"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if(((lRecommendedContent->clientType == 100U) || (lRecommendedContent->clientType == 106U))
            &&((lRecommendedContent->num_of_channels == 0U) ||
               (lRecommendedContent->channelList == NULL)))
    {
        CMDC_LOG_ERROR(("Params required to form the request are missing"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if((lRecommendedContent->clientType == 104U) &&
           ((lRecommendedContent->num_of_classifIds == 0U) ||
            (lRecommendedContent->classificationIdList == NULL)))
    {
        CMDC_LOG_ERROR(("Params required to form the request are missing"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (Cmdc_FormClientId(lRecommendedContent->profileId, lAppendString, CMDC_CONST_512_BYTES) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
        }
        else
        {
            /*Append ProfileId*/
            CMDC_URL_Strcat((char *)url, (const char*)lAppendString);

            /*Append Clienttype */
            sprintf((char *)lAppendString, "/%s/", CMDC_CLIENT_TYPE_STR);
            CMDC_URL_Strcat((char*)url, (const char *)lAppendString);

            sprintf((char *)lAppendString, "%d", lRecommendedContent->clientType);
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            if(lRecommendedContent->num_of_classifIds != 0U)
            {
                /*Append ClassificationList*/
                sprintf((char *)lAppendString, "/%s/", CMDC_CLASSIFICATION_STR);
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

                lAppendString[0] = CMDC_APPEND_NULL;

                /*Append ClassificationId[]*/

                for (i = 0U; i < lRecommendedContent->num_of_classifIds; i++)
                {
                    if(Cmdc_AppendSysLocStringToUrl(lRecommendedContent->classificationIdList[i],
                                                    SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                    (uint8_t *)"",
                                                    url) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
                    }
                    else
                    {
                        /* Add "comma" after each contentId except for the last one */
                        if (i != (lRecommendedContent->num_of_classifIds - 1U))
                        {
                            CMDC_URL_Strcat((char *)url, ",");
                        }
                    }
                }
            } /* ClassificationId If*/
            else if(lRecommendedContent->num_of_channels != 0U)
            {
                /*Append ChannelList */
                sprintf ((char *)lAppendString , "/%s/" , CMDC_CHANNEL_STR);
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

                lAppendString[0] = CMDC_APPEND_NULL;

                /*Append ChannelList[]*/
                lStr = NULL;
                if(Cmdc_GetChannelStrFromLocator(lRecommendedContent->channelList,
                                              lRecommendedContent->num_of_channels,
                                              &lStr) != CMDC_API_STATUS_OK)
                {

                    CMDC_LOG_ERROR(("Cmdc_GetChannelStrFromLocator failed")) ;
                }
                else
                {
                    CMDC_URL_Strcat((char *)url, (const char *)lStr);
                    CMDC_FREE(lStr);
                    lStr = NULL;
                }
            } /* ChannelList If*/
            else
            {
                CMDC_LOG_INFO(("To Keep Misra Happy"));
            }

            if(lRecommendedContent->num_of_windows != 0U)
            {
                /*Append window */
                sprintf ((char *)lAppendString, "/%s/", CMDC_WINDOW_STR);
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

                lAppendString[0] = CMDC_APPEND_NULL;

                /*Append window[]*/
                sprintf((char *)lAppendString, "%lld~%lld", ((xuint64_t)lRecommendedContent->windows[0].startDateTime * 1000U),
                                                            ((xuint64_t)lRecommendedContent->windows[0].endDateTime * 1000U));
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

                for(i = 1U; i < lRecommendedContent->num_of_windows; i++)
                {

                    sprintf((char *)lAppendString, ",%lld~%lld", ((xuint64_t)lRecommendedContent->windows[i].startDateTime * 1000U),
                                                               ((xuint64_t)lRecommendedContent->windows[i].endDateTime * 1000U));
                    CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
                }
            } /* window If*/

            CMDC_URL_Strcat((char *)url, CMDC_CON_PREF_REC_STR);

            /* Append the language */
            if(lRecommendedContent->lang != SYSTEMLANG_NONE)
            {
                if (SYSTEMLANG_GetIso639Code(lRecommendedContent->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
                }
                else
                {
                    sprintf((char *)lAppendString, "lang=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
                    CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
                }
            }

            /* Genre */
            (void)Cmdc_AppendSysStringToUrl(lRecommendedContent->genre, (const uint8_t *)"&genre=", url);

            /*Broadcaster*/
            (void)Cmdc_AppendSysStringToUrl(lRecommendedContent->broadcaster, (const uint8_t *)"&broadcaster=", url);

            if(lRecommendedContent->contentSize != CMDC_API_CONTENT_SIZE_UNDEF)
            {
                sprintf((char *)lAppendString, "&%s=%s", CMDC_CONTENT_SIZE_STR, gacContentSize[lRecommendedContent->contentSize]);
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
            }

            /* Append productRetrievalType */
            lAppendString[0] = CMDC_APPEND_NULL;

            /* Get Product retrieval type if present*/
            if (request->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT)
            {
                CMDC_URL_Strcat((char *)url, "&product=default");
                /* Default product Classification ID */
                (void)Cmdc_AppendSysLocStringToUrl(lRecommendedContent->defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                   (const uint8_t *)"~", url);
            }
            else if (request->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL)
            {
                CMDC_URL_Strcat((char *)url, "&product=all");
            }
            else
            {
                /* To keep Misra happy */
            }

            /* Append the count*/
            if(lRecommendedContent->count != CMDC_API_CONTENT_COUNT_INVALID)
            {
                if ((lRecommendedContent->count >= 1U) && (lRecommendedContent->count <= 255U))
                {
                    sprintf((char *)lAppendString, "&count=%d", lRecommendedContent->count);
                    CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
                }
                else
                {
                    CMDC_LOG_WARN(("Count value is not in the range 1 to 255, value = %d", lRecommendedContent->count));
                }
            }

            lStatus = CMDC_API_STATUS_OK;

        }/*if(lRecommendedContent->profileId == SYSTEMSTRING_NULL_HANDLE)*/

    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;

}

SYSTEM_STATUS Cmdc_GetUrlForContentContextRecommendationReq(CMDC_API_Recommend_Content_By_Context_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS                                   lStatus = CMDC_API_STATUS_FAILED;
    uint8_t                                         lAppendString[CMDC_CONST_512_BYTES] = "";
    SYSTEMLANG_ISO639_CODE                          lSysLangCode;
    CMDC_API_Recommend_Content_By_Context_Request_t *lRecommendedContent;
    uint8_t                                         *lStrT = NULL;
    uint16_t                                        i = 0U;

    CMDC_FN_ENTRY("Cmdc_GetUrlForContentContextRecommendationReq");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

    sprintf ((char *)lAppendString , "/%s/" , CMDC_CLIENT_STR);
    CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

    lRecommendedContent = (CMDC_API_Recommend_Content_By_Context_Request_t *)request;
    if((lRecommendedContent->profileId == SYSTEMSTRING_NULL_HANDLE) ||
       (lRecommendedContent->num_of_windows == 0U) ||
       (lRecommendedContent->windows == NULL) ||
       (lRecommendedContent->clientType == 0U))
    {
        CMDC_LOG_ERROR(("Mandatory params are missing"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if((lRecommendedContent->clientType == 101U) &&
            (lRecommendedContent->genre == SYSTEMSTRING_NULL_HANDLE))
    {
        CMDC_LOG_ERROR(("Params required to form the request are missing"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if((lRecommendedContent->clientType == 102U) &&
            ((lRecommendedContent->num_of_channelAndContentId == 0U) ||
             (lRecommendedContent->channelAndContentIdList == NULL)))
    {
        CMDC_LOG_ERROR(("Params required to form the request are missing"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else if((lRecommendedContent->clientType == 103U) &&
           ((lRecommendedContent->num_of_sourceAndContentId == 0U) ||
            (lRecommendedContent->sourceAndContentIdList == NULL)))
    {
        CMDC_LOG_ERROR(("Params required to form the request are missing"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if(Cmdc_FormClientId(lRecommendedContent->profileId, lAppendString, CMDC_CONST_512_BYTES) != CMDC_API_STATUS_OK)
        {
            CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
        }
        else
        {
            /*Append ProfileId*/
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            /*Append Clienttype */
            sprintf ((char *)lAppendString, "/%s/", CMDC_CLIENT_TYPE_STR);
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            sprintf((char *)lAppendString, "%d", lRecommendedContent->clientType);
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            /* Genre */
            if(lRecommendedContent->clientType == 101U)
            {
                (void)Cmdc_AppendSysStringToUrl(lRecommendedContent->genre, (const uint8_t *)"/genre/", url);
            }

            if(lRecommendedContent->num_of_channelAndContentId > 0U)
            {
                /*Append channel&ContentIdList*/
                sprintf ((char *)lAppendString, "/%s/", CMDC_CHANNEL_CONTENT_STR);
                CMDC_URL_Strcat((char *) url, (const char *)lAppendString);

                lAppendString[0] = CMDC_APPEND_NULL;

                /*Append channel&ContentIdList[]*/
                for (i = 0U; i < lRecommendedContent->num_of_channelAndContentId; i++)
                {
                    if(Cmdc_GetChannelStrFromLocator(&lRecommendedContent->channelAndContentIdList[i].channel,
                                                     1U, &lStrT) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("Cmdc_GetChannelStrFromLocator failed"));
                    }
                    else
                    {
                        sprintf((char *)lAppendString, "%s~", lStrT);
                        if(Cmdc_AppendSysLocStringToUrl(lRecommendedContent->channelAndContentIdList[i].contentId,
                                                        SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                        lAppendString,
                                                        url) != CMDC_API_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
                        }
                        else
                        {
                            lStrT = NULL;
                            /* Add "comma" after each contentId except for the last one */
                            if (i != (lRecommendedContent->num_of_channelAndContentId - 1U))
                            {
                                CMDC_URL_Strcat((char *)url, ",");
                            }
                        }
                    }
                } /*End for*/

            } /* channel&ContentIdList If*/
            else if(lRecommendedContent->num_of_sourceAndContentId > 0U)
            {
                /*Append source&ContentIDlist */
                sprintf ((char *)lAppendString , "/%s/" , CMDC_SOURCE_CONTENT_STR);
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

                lAppendString[0] = CMDC_APPEND_NULL;

                /*Append source&ContentIDlist */
                for (i = 0U; i < lRecommendedContent->num_of_sourceAndContentId; i++)
                {
                    if (CMDC_API_CONTENT_SOURCE_UNDEF == lRecommendedContent->sourceAndContentIdList[i].contentSource)
                    {
                        CMDC_LOG_ERROR(("Source Content UNDEF failed"));
                    }
                    else
                    {
                        sprintf((char *)lAppendString, "%s~", gacSource[lRecommendedContent->sourceAndContentIdList[i].contentSource]);
                        if(Cmdc_AppendSysLocStringToUrl(lRecommendedContent->sourceAndContentIdList[i].contentId,
                                                        SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                        lAppendString,
                                                        url) != CMDC_API_STATUS_OK)
                        {
                            CMDC_LOG_ERROR(("Cmdc_AppendSysLocStringToUrl failed"));
                        }
                        else
                        {
                            /* Add "comma" after each contentId except for the last one */
                            if(i != (lRecommendedContent->num_of_sourceAndContentId - 1U))
                            {
                                CMDC_URL_Strcat((char *)url, ",");
                            }
                        }
                    }
                } /*End for*/
            } /* ChannelList If*/
            else
            {
                CMDC_LOG_INFO(("To Keep Misra Happy"));
            }

            if(lRecommendedContent->num_of_windows > 0U)
            {
                /*Append window */
                sprintf ((char *)lAppendString , "/%s/" , CMDC_WINDOW_STR);
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

                lAppendString[0] = CMDC_APPEND_NULL;

                /*Append window[]*/
                sprintf((char *)lAppendString, "%lld~%lld", ((xuint64_t)lRecommendedContent->windows[0].startDateTime * 1000U),
                                                            ((xuint64_t)lRecommendedContent->windows[0].endDateTime * 1000U));
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

                for(i = 1U; i < lRecommendedContent->num_of_windows; i++)
                {
                    sprintf((char *)lAppendString, ",%lld~%lld", ((xuint64_t)lRecommendedContent->windows[i].startDateTime * 1000U),
                                                               ((xuint64_t)lRecommendedContent->windows[i].endDateTime * 1000U));
                    CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
                }

            } /* window If*/

            CMDC_URL_Strcat((char *)url, CMDC_CON_COX_REC_STR);

            /* Append the language */
            if (lRecommendedContent->lang != SYSTEMLANG_NONE)
            {
                if (SYSTEMLANG_GetIso639Code(lRecommendedContent->lang, &lSysLangCode) != SYSTEMLANG_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLANG_GetIso639Code failed"));
                }
                else
                {
                    sprintf((char *) lAppendString, "lang=%c%c%c", lSysLangCode.code[0], lSysLangCode.code[1], lSysLangCode.code[2]);
                    CMDC_URL_Strcat((char *) url, (const char *)lAppendString);
                }
            }

            /* Genre */
            if(lRecommendedContent->clientType == 103U)
            {
                (void)Cmdc_AppendSysStringToUrl(lRecommendedContent->genre, (const uint8_t *)"&genre=", url);
            }

             /* Append ContentSize */
            lAppendString[0] = CMDC_APPEND_NULL;

            if (lRecommendedContent->contentSize != CMDC_API_CONTENT_SIZE_UNDEF)
            {
                sprintf((char *)lAppendString, "&%s=%s", CMDC_CONTENT_SIZE_STR, gacContentSize[lRecommendedContent->contentSize]);
                CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
            }

            /* Append productRetrievalType */
            lAppendString[0] = CMDC_APPEND_NULL;

            /* Get Product retrieval type if present*/
            if (request->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_DEFAULT)
            {
                CMDC_URL_Strcat((char *)url, "&product=default");
                /* Default product Classification ID */
                (void)Cmdc_AppendSysLocStringToUrl(lRecommendedContent->defaultProductClassifId, SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                   (const uint8_t *)"~", url);
            }
            else if (request->productRetrievalType == CMDC_API_PRODUCT_RETRIEVEL_TYPE_ALL)
            {
                CMDC_URL_Strcat((char *)url, "&product=all");
            }
            else
            {
                /* To keep Misra happy */
            }

            /* Append the count*/
            if(lRecommendedContent->count != CMDC_API_CONTENT_COUNT_INVALID)
            {
                if ((lRecommendedContent->count >= 1U) && (lRecommendedContent->count <= 255U))
                {
                    sprintf((char *)lAppendString, "&count=%d", lRecommendedContent->count);
                    CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
                }
                else
                {
                    CMDC_LOG_WARN(("Count value is not in the range 1 to 255, value = %d", lRecommendedContent->count));
                }
            }

            lStatus = CMDC_API_STATUS_OK;

        }/*if (lRecommendedContent->profileId == SYSTEMSTRING_NULL_HANDLE)*/
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}


#if 0
SYSTEM_STATUS Cmdc_GetUrlForContentRatingReq(CMDC_API_Content_Rating_Request_t *request, uint8_t *url)
{
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_FAILED;
    uint8_t                             lAppendString[CMDC_CONST_512_BYTES] = "";
    CMDC_API_Content_Rating_Request_t   *lContentRatingReq;
    uint8_t                             lContentIdStr[CMDC_MAX_SYSLOC_STRING_SIZE];

    CMDC_FN_ENTRY("Cmdc_GetUrlForContentRatingReq");

    /* Initialize url to empty string */
    strcpy((char *)url, "");

    sprintf ((char *)lAppendString , "/%s/" , CMDC_CLIENT_STR);
    CMDC_URL_Strcat((char *) url, (const char *)lAppendString);

    lContentRatingReq = (CMDC_API_Content_Rating_Request_t *)request;
    if((lContentRatingReq->profileId == SYSTEMSTRING_NULL_HANDLE)           ||
       (lContentRatingReq->contentSource == CMDC_API_CONTENT_SOURCE_UNDEF)  ||
       (lContentRatingReq->contentId == SYSTEMLOCATOR_NULL_HANDLE)          ||
       (lContentRatingReq->rating < 1U)                                     ||
       (lContentRatingReq->rating > 5U))
    {
        CMDC_LOG_ERROR(("Invalid parameters"));
        lStatus = CMDC_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        do
        {
            if (Cmdc_FormClientId(lContentRatingReq->profileId, lAppendString, CMDC_CONST_512_BYTES) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetStringFromHandle failed"));
                break;
            }

            /*Append ProfileId*/
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            /*Append Clienttype */
            /*sprintf ((char *)lAppendString, "/%s/", CMDC_CLIENT_TYPE_STR);
            CMDC_URL_Strcat((char *) url, (const char *)lAppendString);

            sprintf((char *)lAppendString,"%d", lContentRatingReq->clientType);
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);*/

            /*Append content source */
            sprintf ((char *)lAppendString, "/%s/%s", CMDC_SOURCE_STR, (const char *)gacSource[lContentRatingReq->contentSource]);
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);
            lAppendString[0] = CMDC_APPEND_NULL;

            /*Append content ID*/
            sprintf ((char *) lAppendString, "/%s/", CMDC_CONTENT_STR);
            CMDC_URL_Strcat((char *) url, (const char *)lAppendString);
            lAppendString[0] = CMDC_APPEND_NULL;

            if (SYSTEMLOCATOR_GetStringProperty(lContentRatingReq->contentId,
                                                SYSTEMLOCATOR_PROPID_S_CRID_URI,
                                                CMDC_MAX_SYSLOC_STRING_SIZE,
                                                lContentIdStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_GetStringProperty failed"));
                break;
            }

            sprintf((char *)lAppendString, "%s", lContentIdStr);
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            /*Append Rating*/
            sprintf ((char *)lAppendString, "/%s/", CMDC_RATING_STR);
            CMDC_URL_Strcat((char *)url, (const char *)lAppendString);

            lAppendString[0] = CMDC_APPEND_NULL;
            sprintf((char *)lAppendString,"%d",lContentRatingReq->rating);
            CMDC_URL_Strcat((char *) url,(const char *)lAppendString);

            lStatus = CMDC_API_STATUS_OK;

        }while(0);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
#endif /* if 0 */

