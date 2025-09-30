#include "parser_api.h"
#include "cmdc_internal.h"
#include "cmdc_resources.h"
#include "cmdc_response.h"

extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;

SYSTEM_STATUS decode_Product_Detail_Response(void *object, const Cmdc_Request_Params_t *requestParams, CMDC_API_Response_t *cmdcResponse)
{
    SYSTEM_STATUS                       lStatus = CMDC_API_STATUS_OK;
    CMDC_API_Product_Detail_Response_t  *lProductDetailResponse;
    void                                *lProductArr;
    void                                *lDetailedProduct;
    uint32_t                            lCount;
    uint32_t                            lMemSize;

    CMDC_FN_ENTRY("decode_Product_Detail_Response");
    
    lProductDetailResponse = &(cmdcResponse->response_tag.product_detail_response);

    lProductArr = GetArray(object, "products");
   
    if(lProductArr)
    {
        lProductDetailResponse->num_of_products = GetArraySize(lProductArr);

        lMemSize = (uint32_t)(lProductDetailResponse->num_of_products * sizeof(CMDC_API_Detailed_Product_t));
        lProductDetailResponse->products = (CMDC_API_Detailed_Product_t *)CMDC_MALLOC(lMemSize);

        for(lCount = 0U; lCount < lProductDetailResponse->num_of_products; lCount++)
        {
            lDetailedProduct = GetArrayItem(lProductArr, lCount);

            lStatus = decode_Detailed_Product_Object(lDetailedProduct, requestParams->lang, requestParams->locatorType, &lProductDetailResponse->products[lCount]);
            if(lStatus != CMDC_API_STATUS_OK)
            {
                CMDC_LOG_ERROR(("decode_Detailed_Product_Object failed lStatus = %0x ", lStatus));
                break;
            }
        }
    }
    else
    {
        CMDC_LOG_INFO(("Products not available"));
    }

    CMDC_FN_EXIT(lStatus);
    return lStatus;
}
