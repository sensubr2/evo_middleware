#include "parser_api.h"
#include "cmdc_internal.h"
#include "cmdc_resources.h"

extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;

SYSTEM_STATUS decode_Content_Group_Response(void *object, Cmdc_Request_Params_t  requestParams, CMDC_API_Response_t *cmdcResponse)
{
    SYSTEM_STATUS                                   lStatus                         = CMDC_API_STATUS_OK;
    uint32_t                                        lArraySize                      = 0U, i = 0U;
    void                                            *lObject                        = NULL;
    void                                            *lContentObj                    = NULL;
    CMDC_API_Content_Response_t                     *lContentResponse               = NULL;
    CMDC_API_Content_t                              *lcontent                       = NULL;
    CMDC_API_Content_With_Product_t                 *lcontentWithProduct            = NULL;
    CMDC_API_Detailed_Content_t                     *ldetailedContent               = NULL;
    CMDC_API_Detailed_Content_With_Products_t       *ldetailedContentWithProducts   = NULL;
    CMDC_API_Response_Content_Type_t                contentType                     = 0;



    CMDC_FN_ENTRY("decode_Content_Group_Response");

    cmdcResponse->responseType  = CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER;
    lContentResponse = &cmdcResponse->response_tag.content_response;

    /* TO DO: Logic to identify the type of content detail should be wriiten. Now assuming it is detailed content */
    lObject = GetArray(object, "contents");
    lArraySize = (uint32_t)GetArraySize(lObject);

    get_RecommendationType(requestParams.detailed,requestParams.product,&contentType);
    lContentResponse->contentType  = contentType;

    if (0 == contentType)
    {
        CMDC_LOG_ERROR(("contentType 0 : Not supported in the  content gropu member "));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    lContentResponse->num_of_contents = lArraySize;
    lContentResponse->contents = (CMDC_API_Response_Contents_t *)CMDC_MALLOC((size_t)lArraySize * sizeof(CMDC_API_Response_Contents_t));
    if (!lContentResponse->contents)
    {
        CMDC_LOG_ERROR(("CMDC_MALLOC failed"));
        lStatus = CMDC_API_STATUS_FAILED;
    }
    else
    {
        switch (lContentResponse->contentType)
        {

            case CMDC_API_CONTENT:

                for(i = 0U; i < lArraySize; i++)
                {
                    lcontent = &lContentResponse->contents[i].content;
                    initContent(lcontent);
                    lContentObj = GetArrayItem(lObject, (int)i);
                    if (decode_Content_Object(lContentObj, requestParams.lang, requestParams.locatorType, lcontent) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("decode_Content_Object failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                    }
                }
            break;

            case CMDC_API_CONTENT_WITH_PRODUCT:

                for(i = 0U; i < lArraySize; i++)
                {
                    lcontentWithProduct = &lContentResponse->contents[i].contentWithProduct;
                    initContentWithProduct (lcontentWithProduct);
                    lContentObj = GetArrayItem(lObject, (int)i);
                    if (decode_Content_With_Product_Object (lContentObj, requestParams.lang, requestParams.locatorType, lcontentWithProduct) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("decode_Content_Object failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                    }
                }
            break;


            case CMDC_API_DETAILED_CONTENT:

                for(i = 0U; i < lArraySize; i++)
                {
                    ldetailedContent = &lContentResponse->contents[i].detailedContent;
                    initDetailedContent(ldetailedContent);
                    lContentObj = GetArrayItem(lObject, (int)i);
                    if (decode_Detailed_Content_Object(lContentObj, requestParams.lang, requestParams.locatorType, ldetailedContent) != CMDC_API_STATUS_OK)
                    {
                        CMDC_LOG_ERROR(("decode_Detailed_Content_Object failed"));
                        lStatus = CMDC_API_STATUS_FAILED;
                    }
                }
            break;

        case CMDC_API_DETAILED_CONTENT_WITH_PRODUCT:

            for(i = 0U; i < lArraySize; i++)
            {
                ldetailedContentWithProducts =  &lContentResponse->contents[i].detailedContentWithProducts;

                initDetailedContentWithProducts (ldetailedContentWithProducts);

                lContentObj = GetArrayItem(lObject, (int)i);
                if (decode_Detailed_Content_With_Products_Object (lContentObj, requestParams.lang, requestParams.locatorType, ldetailedContentWithProducts) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("decode_Detailed_Content_Object failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        break;

        default:

        CMDC_LOG_ERROR (("How come it will ???? "));
        break;

        }
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

