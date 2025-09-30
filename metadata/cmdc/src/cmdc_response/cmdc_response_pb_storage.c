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
#include <diag_log.h>
#include <memman.h>
#include <memman_api.h>
#include <systemstring.h>
#include <systemlocator.h>
#include <http_api.h>
#include <http_api_async.h>

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_parambag.h"
#include "cmdc_rcm.h"
#include "cmdc_response_pb_buffer.h"
#include "cmdc_response_pb_storage.h"
#include "cmdc_response_pb.h"

#define CMDC_RESPONSE_STORAGE_ARR  1U

extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;

CMDC_Prop_Arr_t * CMDC_PROPERTY_STORAGE_Create_List(uint32_t iTotalNumProperties, uint8_t *iNumofPropList)
{
    CMDC_Prop_Arr_t  *pProp_Arr = NULL;

    CMDC_FN_ENTRY("CMDC_PROPERTY_STORAGE_Create_List");

    *iNumofPropList = 0U;

    if((iTotalNumProperties > 0U) && (iTotalNumProperties < CMDC_RESPONSE_PROPERTY_STORAGE_MAX_ELEM))
    {
        /*ToDo Need to do Hashing If number of properties are more - need to grow as on Now hard code to one :(*/
         pProp_Arr = (CMDC_Prop_Arr_t  *)CMDC_MALLOC(CMDC_RESPONSE_STORAGE_ARR * sizeof(*pProp_Arr));

        if(pProp_Arr)
        {
            memset(pProp_Arr, 0, (sizeof(CMDC_Prop_Arr_t) * CMDC_RESPONSE_STORAGE_ARR));
            pProp_Arr->iTotalElem = iTotalNumProperties;
            /* Allocated the bag fro total properties for the Object */
            pProp_Arr->pPropBag  = (CMDC_Prop_Data_t *)CMDC_MALLOC(sizeof(CMDC_Prop_Data_t) *(iTotalNumProperties + 1U));
            if(!(pProp_Arr->pPropBag))
            {
                pProp_Arr->iTotalElem = 0U;
                CMDC_LOG_ERROR(("The CMDC_PROPERTY_STORAGE_Create_List failed due to PropBag not able to create"));
                CMDC_FREE(pProp_Arr);
                pProp_Arr = NULL;
            }
            else
            {
                memset(pProp_Arr->pPropBag, 0, (size_t)(sizeof(CMDC_Prop_Data_t) * (iTotalNumProperties + 1U)));
                *iNumofPropList = CMDC_RESPONSE_STORAGE_ARR;
            }
        }
        else
        {
            CMDC_LOG_ERROR(("CMDC_MALLOC failed for property array"));
        }
    }
    else
    {
        CMDC_LOG_ERROR(("The CMDC_PROPERTY_STORAGE_Create_List failed due to iTotalNumProperties is 0 or as more than CMDC_RESPONSE_PROPERTY_STORAGE_MAX_ELEM->%d \n", iTotalNumProperties));
    }

    return pProp_Arr;
}

/*This code is disabled as addition of new properties or objects has been disabled during
  Keyed recommendation changes, this code was working fine before disabling, can be enabled in future if needed
*/

#ifdef CMDC_SUPPORT_NEW_PROP_OR_OBJECT

uint32_t CMDC_PROPERTY_STORAGE_Grow_List(CMDC_Prop_Arr_t *pPropList, uint8_t iTotalNumProperties, cmdc_property_id_t propId)
{
    uint32_t uiRetStatus = CMDC_RESPONSE_MD_INTERNAL_STATUS_ERROR;

    CMDC_FN_ENTRY("CMDC_PROPERTY_STORAGE_Grow_List");

    if((CMDC_API_GET_PROPERTY_ID(propId) >(CMDC_RESPONSE_PROPERTY_STORAGE_MAX_ELEM))
        ||((CMDC_API_GET_PROPERTY_ID(propId))< ((uint32_t)pPropList->iTotalElem)))
    {
        CMDC_LOG_ERROR(("CMDC_PROPERTY_STORAGE_Grow_List Need hashing \n"));

    }
    else
    {
        pPropList->pPropBag = (CMDC_Prop_Data_t *)CMDC_REALLOC(pPropList->pPropBag, (sizeof(CMDC_Prop_Data_t) * (CMDC_API_GET_PROPERTY_ID(propId) + 1U)));
        if(!(pPropList->pPropBag))
        {
            CMDC_LOG_ERROR((" CMDC_PROPERTY_STORAGE_Grow_List couldn' grow the list memory failure in realloc\n"));
            pPropList->iTotalElem = 0U;  /*resetting to 0 if REALLOC failed*/
        }
        else
        {
            memset(&(pPropList->pPropBag[pPropList->iTotalElem + 1U]), 0, (size_t)(sizeof(CMDC_Prop_Data_t) * (CMDC_API_GET_PROPERTY_ID(propId) - pPropList->iTotalElem)));
            pPropList->iTotalElem =  (uint32_t)CMDC_API_GET_PROPERTY_ID(propId);
            CMDC_LOG_INFO(("Growing the property array with size->%d\n", CMDC_API_GET_PROPERTY_ID(propId)));
            uiRetStatus = CMDC_RESPONSE_MD_INTERNAL_STATUS_OK;
        }
    }

    CMDC_FN_EXIT(uiRetStatus);
    return uiRetStatus;
}
#endif
/*Currently CMDC_PROPERTY_STORAGE_Destroy_List is not used anywhere*/
#if 0
uint32_t CMDC_PROPERTY_STORAGE_Destroy_List(CMDC_Prop_Arr_t *pPropList, uint8_t *iTotalPropList)
{
    uint32_t        uiRetStatus = CMDC_RESPONSE_MD_INTERNAL_STATUS_OK;

    CMDC_FN_ENTRY("CMDC_PROPERTY_STORAGE_Destroy_List");
    /* Double Validation I think. */
    /* ToDO to Hash Free  by using iTotalPropList*/

    iTotalPropList = iTotalPropList; /* MISRA */
    if(pPropList)
    {
        if(pPropList->pPropBag)
        {
            CMDC_LOG_INFO(("Freeing the  CMDC_PROPERTY_STORAGE_Destroy_List the bag of so many properties->%d\n", pPropList->iTotalElem));
            CMDC_FREE(pPropList->pPropBag);
        }
        CMDC_FREE(pPropList);
    }
    else
    {
        CMDC_LOG_ERROR(("!!!Freeing the  CMDC_PROPERTY_STORAGE_Destroy_List entering with NULL List\n"));
    }

    CMDC_FN_EXIT(uiRetStatus);
    return uiRetStatus;
}
#endif

CMDC_Prop_Data_t * CMDC_PROPERTY_STORAGE_Get_Property_In_List(uint8_t iNumOfPropList, const CMDC_Prop_Arr_t *pPropList, cmdc_property_id_t propId)
{
    CMDC_Prop_Data_t  *pBagData = NULL;
    uint32_t          uiPropId;

    CMDC_FN_ENTRY("CMDC_PROPERTY_STORAGE_Get_Property_In_List");

    do
    {
        /* Actually I could remove the top memory and add it here . ANd I will have to change the logic while hashing :(*/
        uiPropId = CMDC_API_GET_PROPERTY_ID(propId);
        if(pPropList->pPropBag)
        {
            if(uiPropId <= (uint32_t)pPropList->iTotalElem)
            {
                pBagData = &(pPropList->pPropBag[uiPropId]);
            }
#ifdef CMDC_SUPPORT_NEW_PROP_OR_OBJECT
            else
            {
                /* The 0 Value must  could be used for more while hashing */
                if( CMDC_PROPERTY_STORAGE_Grow_List(pPropList, 0U, propId) != CMDC_RESPONSE_MD_INTERNAL_STATUS_OK)
                {
                    CMDC_LOG_ERROR(("CMDC_PROPERTY_STORAGE_Grow_List failed sending NULL"));
                }
                else
                {
                    pBagData = &(pPropList->pPropBag[uiPropId]);
                }
            }
#endif
        }
    }while(0);

    return pBagData;
}

