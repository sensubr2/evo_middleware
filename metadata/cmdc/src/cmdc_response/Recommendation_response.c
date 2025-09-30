#include <stdio.h>
#include "parser_api.h"
#include "cmdc_api.h"
#include "cmdc_resources.h"
#include "cmdc_response.h"
#include "cmdc_internal.h"

extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;

static void initialize_Recommendation_response(CMDC_API_Recommend_Response_Type_t responseType,
                                               CMDC_API_Recommend_Content_Response_t *recommend_content_response)
{
    CMDC_FN_ENTRY("initialize_Recommendation_response");

    recommend_content_response->responseType = responseType;

    if(responseType == CMDC_API_RECOMMEND_RESPONSE_TYPE_STANDARD)
    {
        recommend_content_response->responseTag.standardResponse.contentSize = CMDC_API_CONTENT_SIZE_UNDEF;
        recommend_content_response->responseTag.standardResponse.contents = NULL;
        recommend_content_response->responseTag.standardResponse.num_of_contents = 0U;
    }
    else if(responseType == CMDC_API_RECOMMEND_RESPONSE_TYPE_KEYED)
    {
        recommend_content_response->responseTag.keyedResponse.recommendedContents = NULL;
        recommend_content_response->responseTag.keyedResponse.num_of_recommended_contents = 0U;
    }
    else
    {
        CMDC_LOG_INFO(("To Keep Misra Happy"));
    }

    CMDC_FN_EXIT(0);
}

static SYSTEM_STATUS decode_Recommend_Response_Key(void *contentObj, const Cmdc_Request_Params_t *requestParams, CMDC_API_Recommend_Content_t *recommendedContent)
{
    SYSTEM_STATUS        lStatus = CMDC_API_STATUS_OK;
    uint8_t              *recommendRespKeyStr;
    uint16_t             lOnid = 0U, lTsid = 0U, lSid = 0U;

    CMDC_FN_ENTRY("decode_Recommend_Response_Key");

    recommendRespKeyStr = GetObjectKey(contentObj);

    switch(requestParams->recommendRespKeyType)
    {
        case CMDC_API_RECOMMEND_KEY_TYPE_CLASSIFICATION_ID:
            if(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, requestParams->locatorType, &recommendedContent->recommendedKey.classificationId) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else if(SYSTEMLOCATOR_SetStringProperty(recommendedContent->recommendedKey.classificationId, SYSTEMLOCATOR_PROPID_S_CRID_URI, recommendRespKeyStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                /* To keep Misra happy */
            }
            break;

        case CMDC_API_RECOMMEND_KEY_TYPE_CHANNEL:
            if(Cmdc_GetDvbTripletFromString(recommendRespKeyStr, &lOnid, &lTsid, &lSid) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_GetDvbTripletFromString failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else if(Cmdc_CreateSysLocHdlFromDvbTriplet(lOnid, lTsid, lSid, &recommendedContent->recommendedKey.channel) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("Cmdc_CreateSysLocHdlFromDvbTriplet failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                 /* To keep Misra happy */
            }
            break;

        case CMDC_API_RECOMMEND_KEY_TYPE_CONTENT_ID:
            if(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, requestParams->locatorType, &recommendedContent->recommendedKey.contentId) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else if(SYSTEMLOCATOR_SetStringProperty(recommendedContent->recommendedKey.contentId, SYSTEMLOCATOR_PROPID_S_CRID_URI, recommendRespKeyStr) != SYSTEMLOCATOR_STATUS_OK)
            {
                CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                lStatus = CMDC_API_STATUS_FAILED;
            }
            else
            {
                /* To keep Misra happy */
            }
            break;

        default:
            break;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS decode_Keyed_Recommendation_Response(void *object,
                                                          const Cmdc_Request_Params_t *requestParams,
                                                          CMDC_API_Recommend_Content_Response_t *recommend_content_response)
{
    SYSTEM_STATUS                                   lStatus             = CMDC_API_STATUS_OK;
    void                                            *OContentArr        = NULL;
    void                                            *OContent           = NULL;
    void                                            *lContentObj        = NULL;
    uint32_t                                        number_of_fields    = 0U;
    uint32_t                                        lCounter1 = 0U, lCounter2 = 0U;
    CMDC_API_Keyed_Recommend_Content_Response_t     *lKeyedResponse     = NULL;

    CMDC_FN_ENTRY("decode_Keyed_Recommendation_Response");

    initialize_Recommendation_response(CMDC_API_RECOMMEND_RESPONSE_TYPE_KEYED, recommend_content_response);

    OContentArr = extractObject(object, "contents");

    number_of_fields = GetNumberofChildNodes(OContentArr);

    lKeyedResponse = &recommend_content_response->responseTag.keyedResponse;
    lKeyedResponse->num_of_recommended_contents = number_of_fields;

    lKeyedResponse->recommendedContents = (CMDC_API_Recommend_Content_t *)CMDC_MALLOC(number_of_fields * sizeof(CMDC_API_Recommend_Content_t));
    if(lKeyedResponse->recommendedContents == NULL)
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {
        memset(lKeyedResponse->recommendedContents, 0, number_of_fields * sizeof(CMDC_API_Recommend_Content_t));

        for(lCounter1 = 0U; lCounter1 < number_of_fields; ++lCounter1)
        {
            lKeyedResponse->recommendedContents[lCounter1].recommendKeyType = requestParams->recommendRespKeyType;

            OContent = GetChildNodeAtIndex(OContentArr, lCounter1);

            if(decode_Recommend_Response_Key(OContent, requestParams, &lKeyedResponse->recommendedContents[lCounter1]) != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("decode_Recommend_Response_Key failed"));
                lStatus = CMDC_API_STATUS_FAILED;
                break;
            }

            lKeyedResponse->recommendedContents[lCounter1].num_of_contents = GetArraySize(OContent);
            lKeyedResponse->recommendedContents[lCounter1].contentSize = requestParams->contentSize;

            CMDC_LOG_INFO(("lKeyedResponse->recommendedContents[lCounter1]->contentSize = %d", lKeyedResponse->recommendedContents[lCounter1].contentSize));

            lKeyedResponse->recommendedContents[lCounter1].contents = (CMDC_API_Response_Contents_t *)CMDC_MALLOC((uint32_t)(lKeyedResponse->recommendedContents[lCounter1].num_of_contents * sizeof(CMDC_API_Response_Contents_t)));
            if (lKeyedResponse->recommendedContents[lCounter1].contents != NULL)
            {
                memset(lKeyedResponse->recommendedContents[lCounter1].contents ,
                       0,
                       lKeyedResponse->recommendedContents[lCounter1].num_of_contents * sizeof(CMDC_API_Response_Contents_t));

                for(lCounter2 = 0U; lCounter2 < lKeyedResponse->recommendedContents[lCounter1].num_of_contents; lCounter2++)
                {
                    lContentObj = GetArrayItem(OContent, lCounter2);
                    switch(lKeyedResponse->recommendedContents[lCounter1].contentSize)
                    {
                        case CMDC_API_CONTENT_SIZE_BASIC:
                            lStatus = decode_Basic_Content_Object(lContentObj, requestParams->lang, requestParams->locatorType, &lKeyedResponse->recommendedContents[lCounter1].contents[lCounter2].basicContent);
                            break;

                        case CMDC_API_CONTENT_SIZE_STANDARD:
                            lStatus = decode_Content_Object(lContentObj, requestParams->lang, requestParams->locatorType, &lKeyedResponse->recommendedContents[lCounter1].contents[lCounter2].content);
                            break;

                        case CMDC_API_CONTENT_SIZE_DETAILED:
                            lStatus = decode_Detailed_Content_Object(lContentObj, requestParams->lang, requestParams->locatorType, &lKeyedResponse->recommendedContents[lCounter1].contents[lCounter2].detailedContent);
                            break;

                        default:
                            CMDC_LOG_ERROR(("invalid Content Size"));
                            break;
                    }

                    if(lStatus != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("decoding content response failed lStatus = %0x ", lStatus));
                        break;
                    }
                }
            }
            else
            {
                CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
                lStatus = CMDC_API_STATUS_FAILED;

                break;
            }
        }
    }

    if ((lStatus == CMDC_API_STATUS_FAILED) && (lKeyedResponse->recommendedContents != NULL))
    {
        /* Free previously allocated elements if any */
        lKeyedResponse->num_of_recommended_contents = lCounter1;
        Free_Recommended_Content_Response(recommend_content_response);
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

static SYSTEM_STATUS decode_Standard_Recommendation_Response(void *object,
                                                             const Cmdc_Request_Params_t  *requestParams,
                                                             CMDC_API_Recommend_Content_Response_t *recommend_content_response)
{
    SYSTEM_STATUS                  lStatus              = CMDC_API_STATUS_OK;
    uint32_t                       lCount               = 0U;
    void                           *lContentArr         = NULL;
    void                           *lContentObj         = NULL;
    CMDC_API_Content_Response_t    *lContentResponse    = NULL;

    CMDC_FN_ENTRY("decode_Standard_Recommendation_Response");

    initialize_Recommendation_response(CMDC_API_RECOMMEND_RESPONSE_TYPE_STANDARD, recommend_content_response);
    lContentResponse = &recommend_content_response->responseTag.standardResponse;

    lContentArr = GetArray(object, "contents");
    lContentResponse->num_of_contents = GetArraySize(lContentArr);
    lContentResponse->contentSize = requestParams->contentSize;

    CMDC_LOG_INFO(("lContentResponse->contentSize = %d", lContentResponse->contentSize));

    lContentResponse->contents = (CMDC_API_Response_Contents_t *)CMDC_MALLOC((uint32_t)(lContentResponse->num_of_contents * sizeof(CMDC_API_Response_Contents_t)));
    if(lContentResponse->contents == NULL)
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {
        memset(lContentResponse->contents, 0, lContentResponse->num_of_contents * sizeof(CMDC_API_Response_Contents_t));
        for(lCount = 0U; lCount < lContentResponse->num_of_contents; lCount++)
        {
            lContentObj = GetArrayItem(lContentArr, lCount);
            switch(lContentResponse->contentSize)
            {
            case CMDC_API_CONTENT_SIZE_BASIC:
                lStatus = decode_Basic_Content_Object(lContentObj, requestParams->lang, requestParams->locatorType, &lContentResponse->contents[lCount].basicContent);
                break;

            case CMDC_API_CONTENT_SIZE_STANDARD:
                lStatus = decode_Content_Object(lContentObj, requestParams->lang, requestParams->locatorType, &lContentResponse->contents[lCount].content);
                break;

            case CMDC_API_CONTENT_SIZE_DETAILED:
                lStatus = decode_Detailed_Content_Object(lContentObj, requestParams->lang, requestParams->locatorType, &lContentResponse->contents[lCount].detailedContent);
                break;

            default:
                CMDC_LOG_ERROR(("invalid Content Size"));
                break;
            }

            if(lStatus != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("decoding content response failed lStatus = %0x ", lStatus));
                break;
            }
        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_Recommendation_Response(void *object,
                                             const Cmdc_Request_Params_t *requestParams,
                                             CMDC_API_Response_t  *cmdcResponse)
{
    SYSTEM_STATUS   lStatus  = CMDC_API_STATUS_OK;
    uint32_t        objectType = 0U;

    CMDC_FN_ENTRY("decode_Recommendation_Response");

    objectType = (uint32_t)getType(object, "contents");
    switch(objectType)
    {
        case PV_OBJECT:
        lStatus = decode_Keyed_Recommendation_Response(object, requestParams, &cmdcResponse->response_tag.recommend_content_response);
        break;

        case PV_ARRAY:
        lStatus = decode_Standard_Recommendation_Response(object, requestParams, &cmdcResponse->response_tag.recommend_content_response);
        break;

        default:
        CMDC_LOG_ERROR (("Invalid object type objectType = %d", objectType));
        break;
    }

    if(lStatus != CMDC_API_STATUS_OK)
    {
        CMDC_LOG_ERROR (("decode recommendation response failed"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
