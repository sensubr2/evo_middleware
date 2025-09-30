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

#include <string.h>
#include "cmdc_hep_internal.h"
#include "hep_response_pb_buffer.h"
#include "hep_response_pb_storage.h"
#include "hep_response.h"

#define HEP_RESPONSE_STORAGE_ARR    1U

CMDC_HEP_Prop_Arr_t *HEP_PROPERTY_STORAGE_Create_List(uint32_t iTotalNumProperties)
{
    CMDC_HEP_Prop_Arr_t  *pProp_Arr = NULL;

    CMDC_HEP_FN_ENTRY("HEP_PROPERTY_STORAGE_Create_List");

    if((iTotalNumProperties > 0U) && (iTotalNumProperties < HEP_RESPONSE_PROPERTY_STORAGE_MAX_ELEM))
    {

         pProp_Arr = (CMDC_HEP_Prop_Arr_t  *)CMDC_HEP_MALLOC(HEP_RESPONSE_STORAGE_ARR * sizeof(*pProp_Arr));

        if(pProp_Arr)
        {
            memset(pProp_Arr, 0, (sizeof(CMDC_HEP_Prop_Arr_t) * HEP_RESPONSE_STORAGE_ARR));
            pProp_Arr->iTotalElem = iTotalNumProperties;
            /* Allocated the bag for total properties for the Object */
            pProp_Arr->pPropBag  = (CMDC_HEP_Prop_Data_t *)CMDC_HEP_MALLOC(sizeof(CMDC_HEP_Prop_Data_t) *(iTotalNumProperties + 1U));
            if(!(pProp_Arr->pPropBag))
            {
                pProp_Arr->iTotalElem = 0U;
                CMDC_HEP_LOG_ERROR(("HEP_PROPERTY_STORAGE_Create_List failed due to PropBag not able to create"));
                CMDC_HEP_FREE(pProp_Arr);
                pProp_Arr = NULL;
            }
            else
            {
                memset(pProp_Arr->pPropBag, 0, (size_t)(sizeof(CMDC_HEP_Prop_Data_t) * (iTotalNumProperties + 1U)));
            }
        }
    }
    else
    {
        CMDC_HEP_LOG_ERROR(("storage list creation failed due to iTotalNumProperties is 0 or as more than CMDC_RESPONSE_PROPERTY_STORAGE_MAX_ELEM->%d \n", iTotalNumProperties));
    }
    return pProp_Arr;
}

CMDC_HEP_Prop_Data_t *HEP_PROPERTY_STORAGE_Get_Property_In_List(uint8_t iNumOfPropList, const CMDC_HEP_Prop_Arr_t *pPropList, CMDC_HEP_property_id_t propId)
{
    CMDC_HEP_Prop_Data_t  *pBagData = NULL;
    uint32_t          uiPropId;

    uiPropId = CMDC_HEP_API_GET_PROPERTY_ID(propId);
    if(pPropList->pPropBag)
    {
        if(uiPropId <= (uint32_t)pPropList->iTotalElem)
        {
            pBagData = &(pPropList->pPropBag[uiPropId]);
        }
    }

    return pBagData;
}


