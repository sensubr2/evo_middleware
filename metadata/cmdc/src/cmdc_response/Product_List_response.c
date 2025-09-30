#include <string.h>

#include "parser_api.h"
#include "cmdc_api.h"
#include "cmdc_resources.h"
#include "cmdc_response.h"
#include "cmdc_internal.h"

extern DIAG_LOG_uiSegmentId_t       cmdcDiagSegId;


SYSTEM_STATUS decode_ContentId_Product_Pair_Response(void *productObj, const Cmdc_Request_Params_t *requestParams, CMDC_API_Product_Response_t *productResponse);


SYSTEM_STATUS decode_Product_List_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t  *cmdcResponse)
{
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_OK;
    void                                *lProductsObj;
    void                                *lProduct;
    uint32_t                            lCounter = 0U;
    CMDC_API_Product_List_Response_t    *lProductListResponse;


    CMDC_FN_ENTRY("decode_Product_List_Response");

    lProductListResponse = &cmdcResponse->response_tag.product_list_response;

    lProductsObj = extractObject(object, "products");
    if (lProductsObj)
    {
        lProductListResponse->num_of_product_respones = GetNumberofChildNodes(lProductsObj);

        CMDC_LOG_INFO(("lProductListResponse->num_of_product_respones = %d", lProductListResponse->num_of_product_respones));

        lProductListResponse->productResponses = (CMDC_API_Product_Response_t *)
                                 CMDC_MALLOC((lProductListResponse->num_of_product_respones * sizeof(CMDC_API_Product_Response_t)));
        if(lProductListResponse->productResponses == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed\n"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            for(lCounter = 0U; lCounter < lProductListResponse->num_of_product_respones; ++lCounter)
            {
                lProduct = GetChildNodeAtIndex(lProductsObj, lCounter);
                if(decode_ContentId_Product_Pair_Response(lProduct, requestParams, &lProductListResponse->productResponses[lCounter]) != CMDC_API_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("decode_ContentId_Product_Pair_Response failed\n"));
                    lStatus = CMDC_API_STATUS_FAILED;
                    break;
                }
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("Products not available"));
        lStatus = CMDC_API_STATUS_FAILED;
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

SYSTEM_STATUS decode_ContentId_Product_Pair_Response(void *contentIdProductArrPairObj, const Cmdc_Request_Params_t *requestParams, CMDC_API_Product_Response_t *productResponse)
{
    SYSTEM_STATUS lStatus = CMDC_API_STATUS_OK;
    uint32_t      counter = 0U;
    uint8_t       *contentIdStr;
    uint8_t       *contentInstanceIdStr;
    void          *lProductObj;

    CMDC_FN_ENTRY("decode_ContentId_Product_Pair_Response");

    contentIdStr = GetObjectKey(contentIdProductArrPairObj);
    if(contentIdStr)
    {
        productResponse->productListKeyType = CMDC_API_PRODUCT_LIST_KEY_TYPE_CONTENT_ID;
        CMDC_LOG_INFO(("contentIdStr = %s", contentIdStr));

        if((contentInstanceIdStr = (uint8_t *)strchr((char *)contentIdStr, '~')) != NULL)
        {
            contentInstanceIdStr[0] = (uint8_t)'\0';
            contentInstanceIdStr++;
        }

        CMDC_LOG_INFO(("contentIdStr = %s\n",contentIdStr));

        if(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_TVA, requestParams->locatorType, &productResponse->productListKey.contentIdAndInstanceId) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else if(SYSTEMLOCATOR_SetStringProperty(productResponse->productListKey.contentIdAndInstanceId, SYSTEMLOCATOR_PROPID_S_CRID_URI, contentIdStr) != SYSTEMLOCATOR_STATUS_OK)
        {
            CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
            lStatus = CMDC_API_STATUS_FAILED;
        }
        else
        {
            if(contentInstanceIdStr != NULL)
            {
                productResponse->productListKeyType = CMDC_API_PRODUCT_LIST_KEY_TYPE_CONTENT_ID_AND_INSTANCE_ID;
                if(SYSTEMLOCATOR_SetStringProperty(productResponse->productListKey.contentIdAndInstanceId, SYSTEMLOCATOR_PROPID_S_IMI_URI, contentInstanceIdStr) != SYSTEMLOCATOR_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
                    lStatus = CMDC_API_STATUS_FAILED;
                }
            }
        }
    }

    if(lStatus != CMDC_API_STATUS_FAILED)
    {
        productResponse->num_of_products = GetArraySize(contentIdProductArrPairObj);

        productResponse->products = (CMDC_API_Detailed_Product_t *)CMDC_MALLOC((size_t)productResponse->num_of_products * sizeof(CMDC_API_Detailed_Product_t));
        if(productResponse->products == NULL)
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed\n"));
            return CMDC_API_STATUS_FAILED;
        }

        for(counter = 0U; counter < productResponse->num_of_products; counter++)
        {
            lProductObj = GetArrayItem(contentIdProductArrPairObj, counter);
            if (CMDC_API_STATUS_OK != decode_Detailed_Product_Object(lProductObj, requestParams->lang,
                                                                     requestParams->locatorType,
                                                                     &productResponse->products[counter]))
            {
                lStatus = CMDC_API_STATUS_FAILED;
                break;
            }
        }
    }
    CMDC_FN_EXIT(lStatus);
    return lStatus;
}

