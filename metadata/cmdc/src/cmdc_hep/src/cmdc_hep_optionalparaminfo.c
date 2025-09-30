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
#include <http_api_async.h>
#include <diag.h>
#include <systemlocator.h>

#include "cmdc_hep_api.h"
#include "cmdc_hep_internal.h"
#include "cmdc_hep_filter_sort.h"
#include "cmdc_hep_parambag.h"
#include "cmdc_hep_rcm.h"
#include "cmdc_hep_urlgeneratorconfig.h"
#include "cmdc_hep_optionalparaminfo.h"

/*Sort direction is set to + by default*/
static CMDC_HEP_Request_Param_Config_t hepSortParamInfo[(int32_t)CMDC_HEP_API_SORT_TYPE_LAST] = {
{(uint32_t)CMDC_HEP_API_SORT_TYPE_UNDEF,                    (uint8_t *)"", CMDC_HEP_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_HEP_API_SORT_TYPE_PURCHASE_DATE,            (uint8_t *)"&sort=+purchaseDate", CMDC_HEP_FILTER_PARAM_TYPE_INT},
{(uint32_t)CMDC_HEP_API_SORT_TYPE_START_DATE,               (uint8_t *)"&sort=+startDate", CMDC_HEP_FILTER_PARAM_TYPE_INT},
{(uint32_t)CMDC_HEP_API_SORT_TYPE_EXPIRATION_DATE,          (uint8_t *)"&sort=+expirationDate", CMDC_HEP_FILTER_PARAM_TYPE_INT},
{(uint32_t)CMDC_HEP_API_SORT_TYPE_PRODUCT_NAME,             (uint8_t *)"&sort=+metadata.productName", CMDC_HEP_FILTER_PARAM_TYPE_SYSSTR},
};

static CMDC_HEP_Request_Param_Config_t hepOptionaParamInfo[CMDC_HEP_API_FILTER_LAST] =
{
    {
        (uint32_t)CMDC_HEP_API_FILTER_S_PURCHASE_ID,
        (uint8_t *)"&PurchaseStatus=",
        CMDC_HEP_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_HEP_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_HEP_API_FILTER_S_OFFER_ID,
        (uint8_t *)"&offerId=",
        CMDC_HEP_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_HEP_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_HEP_API_FILTER_S_ASSET_ID,
        (uint8_t *)"&assetId=",
        CMDC_HEP_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_HEP_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_HEP_API_FILTER_I_PURCHASE_STATUS,
        (uint8_t *)"&PurchaseStatus=",
        CMDC_HEP_FILTER_PARAM_TYPE_INT,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_HEP_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_HEP_API_FILTER_I_EXPIRATION_STATUS,
        (uint8_t *)"&Expiration=",
        CMDC_HEP_FILTER_PARAM_TYPE_INT,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_HEP_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_HEP_API_FILTER_SYSTIME_START_DATE,
        (uint8_t *)"&StartDate=",
        CMDC_HEP_FILTER_PARAM_TYPE_SYSTIME,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_HEP_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_HEP_API_FILTER_SYSTIME_END_DATE,
        (uint8_t *)"&EndDate=",
        CMDC_HEP_FILTER_PARAM_TYPE_SYSTIME,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_HEP_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_HEP_API_FILTER_I_PAGE_SIZE,
        (uint8_t *)"&pageSize=",
        CMDC_HEP_FILTER_PARAM_TYPE_INT,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_HEP_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_HEP_API_FILTER_I_PAGE_NUM,
        (uint8_t *)"&pageNum=",
        CMDC_HEP_FILTER_PARAM_TYPE_INT,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_HEP_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_HEP_API_FILTER_S_LAST_PURCHASE_RECORD,
        (uint8_t *)"&lastRecord=",
        CMDC_HEP_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_HEP_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_HEP_API_FILTER_I_BUFFER_SIZE,
        (uint8_t *)"&bufferSize=",
        CMDC_HEP_FILTER_PARAM_TYPE_INT,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_HEP_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_HEP_API_FILTER_I_FIELD_GROUP,
        (uint8_t *)"&fieldGroup=",
        CMDC_HEP_FILTER_PARAM_TYPE_INT,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_HEP_URL_LOGICAL_SEPERATOR_AND
    }
};

CMDC_HEP_Request_Param_Config_t* CMDC_HEP_Urlg_Get_OptionalParamInfo(void)
{
    return hepOptionaParamInfo;

}

CMDC_HEP_Request_Param_Config_t* CMDC_HEP_Urlg_Get_SortParamInfo(void)
{
    return hepSortParamInfo;
}

