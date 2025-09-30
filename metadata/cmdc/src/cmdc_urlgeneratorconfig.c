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

#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_parambag.h"

#include "cmdc_urlgeneratorconfig.h"
#include "cmdc_stringtoval.h"
#include "cmdc_property.h"

#define CMDC_SERVER_VERSION2

#ifdef CMDC_SERVER_VERSION2
#include "cmdc_v2requestconfig.h"
#include "cmdc_v2optionalparaminfo.h"
#else
#include "cmdc_upcrequestconfig.h"
#endif


extern DIAG_LOG_uiSegmentId_t cmdcDiagSegId;

#ifdef BSKYB_SUPPORT_HEP_WITH_OIG
CMDC_Filter_Param_Type_t cmdc_Urlg_GetFilterParamType(uint32_t uiParamId)
{
    CMDC_Request_Param_Config_t *l_optionaParamInfo = NULL;
    CMDC_Filter_Param_Type_t    eType = CMDC_FILTER_PARAM_TYPE_UNDEF;
    uint32_t                    l_optionParamInfoSize = 0U;
    uint32_t                    l_optionParamInfoIndex = CMDC_URLG_FILTER_INVALID_INDEX;

    CMDC_FN_ENTRY("cmdc_Urlg_GetFilterParamType");

    l_optionaParamInfo      = CMDC_Urlg_Get_OptionaParamInfo();
    l_optionParamInfoSize   = CMDC_Urlg_Get_OptionaParamInfoSize();
    l_optionParamInfoIndex  = CMDC_Urlg_Get_FilterSortIndex(uiParamId,l_optionaParamInfo, l_optionParamInfoSize);
    if(l_optionParamInfoIndex != CMDC_URLG_FILTER_INVALID_INDEX )
    {
        eType = l_optionaParamInfo[l_optionParamInfoIndex].eType;
    }
    else
    {
        CMDC_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_FN_EXIT(0);
    return eType;
}


CMDC_Urlg_Param_Dependency_Type_t CMDC_Urlg_GetDependencyType(uint32_t uiParamId)
{
    CMDC_Request_Param_Config_t         *l_optionaParamInfo = NULL;
    CMDC_Urlg_Param_Dependency_Type_t   eDependencyType = CMDC_URLG_PARAM_DEPENDENCY_TYPE_UNDEFINED;
    uint32_t                            l_optionParamInfoSize = 0U;
    uint32_t                            l_optionParamInfoIndex = CMDC_URLG_FILTER_INVALID_INDEX;

    CMDC_FN_ENTRY("CMDC_Urlg_GetDependencyType");

    l_optionaParamInfo      = CMDC_Urlg_Get_OptionaParamInfo();
    l_optionParamInfoSize   = CMDC_Urlg_Get_OptionaParamInfoSize();
    l_optionParamInfoIndex  = CMDC_Urlg_Get_FilterSortIndex(uiParamId,l_optionaParamInfo, l_optionParamInfoSize);

    if(l_optionParamInfoIndex != CMDC_URLG_FILTER_INVALID_INDEX )
    {
        eDependencyType = l_optionaParamInfo[l_optionParamInfoIndex].eDependencyType;
    }
    else
    {
        CMDC_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_FN_EXIT(0);
    return eDependencyType;
}


CMDC_Request_Param_Config_t*  CMDC_Urlg_GetOptParameterConfig(uint32_t uiParamId)
{
    CMDC_Request_Param_Config_t *paramConfig = NULL;
    CMDC_Request_Param_Config_t *l_optionaParamInfo = NULL;
    uint32_t                     l_optionParamInfoSize = 0U;
    uint32_t                     l_optionParamInfoIndex = CMDC_URLG_FILTER_INVALID_INDEX;


    CMDC_FN_ENTRY(("CMDC_Urlg_GetOptParameterConfig"));

    l_optionaParamInfo = CMDC_Urlg_Get_OptionaParamInfo();
    l_optionParamInfoSize   = CMDC_Urlg_Get_OptionaParamInfoSize();
    l_optionParamInfoIndex  = CMDC_Urlg_Get_FilterSortIndex(uiParamId,l_optionaParamInfo, l_optionParamInfoSize);
    
    if(l_optionParamInfoIndex != CMDC_URLG_FILTER_INVALID_INDEX )
    {
        paramConfig = &l_optionaParamInfo[l_optionParamInfoIndex];
    }
    else
    {
        CMDC_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_FN_EXIT(0);
    return paramConfig;
}


uint32_t CMDC_Urlg_Get_FilterSortIndex(uint32_t uiParamId,CMDC_Request_Param_Config_t *pOptionaParamInfo, uint32_t  uiOptionaParamInfoSize )
{
    uint32_t l_retValue = CMDC_URLG_FILTER_INVALID_INDEX;
    uint32_t l_loopVar  = 0U;   
    
    CMDC_FN_ENTRY("CMDC_Urlg_Get_FilterSortIndex");

    for(l_loopVar = 0U; l_loopVar < uiOptionaParamInfoSize; l_loopVar++ )
    {
        if(pOptionaParamInfo[l_loopVar].uiParamId == uiParamId)
        {
            l_retValue = l_loopVar;
            break;
        }
    }
    CMDC_FN_EXIT(l_retValue);
    return l_retValue;    
}

uint8_t* cmdc_Urlg_GetSortParamPreStr(uint32_t uiParamId)
{
    uint8_t                     *prestr                 = NULL;
    CMDC_Request_Param_Config_t *l_sortParamInfo        = NULL;
    uint32_t                     l_sortParamInfoSize    = 0U;
    uint32_t                     l_sortParamInfoIndex   = CMDC_URLG_FILTER_INVALID_INDEX;
    
    CMDC_FN_ENTRY("cmdc_Urlg_GetSortParamPreStr");

    l_sortParamInfo         = CMDC_Urlg_Get_SortParamInfo();
    l_sortParamInfoSize     = CMDC_Urlg_Get_SortParamInfoSize();
    l_sortParamInfoIndex    = CMDC_Urlg_Get_FilterSortIndex(uiParamId,l_sortParamInfo, l_sortParamInfoSize); 
    
    if(l_sortParamInfoIndex !=  CMDC_URLG_FILTER_INVALID_INDEX)
    {
        prestr = l_sortParamInfo[l_sortParamInfoIndex].pStr;
    }
    else
    {
        CMDC_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_FN_EXIT(0);
    return prestr;
}

CMDC_Filter_Param_Type_t cmdc_Urlg_GetSortParamType(uint32_t uiParamId)
{
    CMDC_Request_Param_Config_t *l_sortParamInfo = NULL;
    CMDC_Filter_Param_Type_t    eType = CMDC_FILTER_PARAM_TYPE_UNDEF;
    uint32_t                     l_sortParamInfoSize    = 0U;
    uint32_t                     l_sortParamInfoIndex   = CMDC_URLG_FILTER_INVALID_INDEX;
    

    CMDC_FN_ENTRY("cmdc_Urlg_GetSortParamType");

    l_sortParamInfo = CMDC_Urlg_Get_SortParamInfo();
    l_sortParamInfoSize     = CMDC_Urlg_Get_SortParamInfoSize();
    l_sortParamInfoIndex    = CMDC_Urlg_Get_FilterSortIndex(uiParamId,l_sortParamInfo, l_sortParamInfoSize); 
    
    if(l_sortParamInfoIndex !=  CMDC_URLG_FILTER_INVALID_INDEX)
    {
        eType = l_sortParamInfo[l_sortParamInfoIndex].eType;
    }
    else
    {
        CMDC_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_FN_EXIT(0);
    return eType;
}

uint32_t CMDC_Urlg_GetNumberUriParams(CMDC_API_Retrieval_Type_t eRequestType)
{
    uint32_t uiTotalNumOfUriParams = 0U;
    CMDC_Urlg_Request_Config_t *pRequestConfigArray;
    uint32_t  uiRequestConfigArraySize = 0U;
    uint32_t  uiRequestConfigArrayIndex = CMDC_URLG_CONFIG_INVALID_INDEX;

    CMDC_FN_ENTRY("CMDC_Urlg_GetNumberUriParams");

    if((eRequestType > CMDC_API_RETRIEVAL_TYPE_UNDEF) && (eRequestType < CMDC_API_RETRIEVAL_TYPE_LAST))
    {
        pRequestConfigArray         = CMDC_Get_requestConfigArray();
        uiRequestConfigArraySize    = CMDC_Get_requestConfigArraySize();
        uiRequestConfigArrayIndex   = CMDC_Urlg_Get_requestConfigArrayIndex(eRequestType, pRequestConfigArray,uiRequestConfigArraySize );  
        if(uiRequestConfigArrayIndex == CMDC_URLG_CONFIG_INVALID_INDEX)
        {
            CMDC_LOG_ERROR(("some problem in the requestConfigArray configuration"));
        }
        else
        {
            uiTotalNumOfUriParams = pRequestConfigArray[uiRequestConfigArrayIndex].uiTotalNumOfUriParams;
        }
    }

    CMDC_FN_EXIT(0);
    return uiTotalNumOfUriParams;
}

CMDC_Urlg_Request_Config_t * CMDC_Urlg_GetRequestConfig(CMDC_API_Retrieval_Type_t eRequestType)
{
    CMDC_Urlg_Request_Config_t *requestConfig = NULL;
    CMDC_Urlg_Request_Config_t *pRequestConfigArray;
    uint32_t  uiRequestConfigArraySize = 0U;
    uint32_t  uiRequestConfigArrayIndex = CMDC_URLG_CONFIG_INVALID_INDEX;

    CMDC_FN_ENTRY("CMDC_Urlg_GetRequestConfig");
    if((eRequestType > CMDC_API_RETRIEVAL_TYPE_UNDEF) && (eRequestType < CMDC_API_RETRIEVAL_TYPE_LAST))
{
        pRequestConfigArray = CMDC_Get_requestConfigArray();
        uiRequestConfigArraySize    = CMDC_Get_requestConfigArraySize();
        uiRequestConfigArrayIndex   = CMDC_Urlg_Get_requestConfigArrayIndex(eRequestType, pRequestConfigArray,uiRequestConfigArraySize );  

        if(uiRequestConfigArrayIndex == CMDC_URLG_CONFIG_INVALID_INDEX)
    {
            CMDC_LOG_ERROR(("problem in the requestConfigArray configuration for request = %d", eRequestType));
        }
        else
        {
            requestConfig = &pRequestConfigArray[uiRequestConfigArrayIndex];
        }
    }

    CMDC_FN_EXIT(0);
    return requestConfig;
}


uint32_t CMDC_Urlg_Get_requestConfigArrayIndex(CMDC_API_Retrieval_Type_t eRequestType,CMDC_Urlg_Request_Config_t *pRequestConfigArray, uint32_t  uiRequestConfigArraySize )
{
    uint32_t l_retValue = CMDC_URLG_CONFIG_INVALID_INDEX;
    uint32_t l_loopVar  = 0U;   
    
    CMDC_FN_ENTRY("CMDC_Urlg_Get_requestConfigArrayIndex");

    for(l_loopVar = 0U; l_loopVar < uiRequestConfigArraySize; l_loopVar++ )
    {
        if(pRequestConfigArray[l_loopVar].eRequestType == eRequestType)
{
            l_retValue = l_loopVar;
            break;
        }
    }
    CMDC_FN_EXIT(l_retValue);
    return l_retValue;    
}

#else
uint8_t* cmdc_Urlg_GetSortParamPreStr(uint32_t uiParamId)
{
    uint8_t *prestr = NULL;
    CMDC_Request_Param_Config_t *l_sortParamInfo = NULL;

    CMDC_FN_ENTRY("cmdc_Urlg_GetSortParamPreStr");

    l_sortParamInfo = CMDC_Urlg_Get_SortParamInfo();
    if(uiParamId < (uint32_t)CMDC_API_PB_SORT_TYPE_LAST)
    {
        prestr = l_sortParamInfo[uiParamId].pStr;
    }
    else
{
        CMDC_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_FN_EXIT(0);
    return prestr;
}

CMDC_Filter_Param_Type_t cmdc_Urlg_GetFilterParamType(uint32_t uiParamId)
{
    CMDC_Request_Param_Config_t *l_optionaParamInfo = NULL;
    CMDC_Filter_Param_Type_t    eType = CMDC_FILTER_PARAM_TYPE_UNDEF;

    CMDC_FN_ENTRY("cmdc_Urlg_GetFilterParamType");

    l_optionaParamInfo = CMDC_Urlg_Get_OptionaParamInfo();
    if(uiParamId < (uint32_t)CMDC_API_FILTER_LAST)
    {
        eType = l_optionaParamInfo[uiParamId].eType;
    }
    else
    {
        CMDC_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_FN_EXIT(0);
    return eType;
}

CMDC_Filter_Param_Type_t cmdc_Urlg_GetSortParamType(uint32_t uiParamId)
    {
    CMDC_Request_Param_Config_t *l_sortParamInfo = NULL;
    CMDC_Filter_Param_Type_t    eType = CMDC_FILTER_PARAM_TYPE_UNDEF;

    CMDC_FN_ENTRY("cmdc_Urlg_GetSortParamType");

    l_sortParamInfo = CMDC_Urlg_Get_SortParamInfo();
    if(uiParamId < (uint32_t)CMDC_API_PB_SORT_TYPE_LAST)
        {
        eType = l_sortParamInfo[uiParamId].eType;
        }
    else
    {
        CMDC_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_FN_EXIT(0);
    return eType;
}





uint32_t CMDC_Urlg_GetNumberUriParams(CMDC_API_Retrieval_Type_t eRequestType)
{
    uint32_t uiTotalNumOfUriParams = 0U;
    CMDC_Urlg_Request_Config_t *pRequestConfigArray;

    CMDC_FN_ENTRY("CMDC_Urlg_GetNumberUriParams");

    if((eRequestType > CMDC_API_RETRIEVAL_TYPE_UNDEF) && (eRequestType < CMDC_API_RETRIEVAL_TYPE_LAST))
    {
        pRequestConfigArray = CMDC_Get_requestConfigArray();
        if(pRequestConfigArray[eRequestType].eRequestType != eRequestType)
        {
            CMDC_LOG_ERROR(("some problem in the requestConfigArray configuration"));
        }
        else
        {
            uiTotalNumOfUriParams = pRequestConfigArray[eRequestType].uiTotalNumOfUriParams;
        }
    }

    CMDC_FN_EXIT(0);
    return uiTotalNumOfUriParams;
}

CMDC_Urlg_Param_Dependency_Type_t CMDC_Urlg_GetDependencyType(uint32_t uiParamId)
{
    CMDC_Request_Param_Config_t       *l_optionaParamInfo = NULL;
    CMDC_Urlg_Param_Dependency_Type_t eDependencyType = CMDC_URLG_PARAM_DEPENDENCY_TYPE_UNDEFINED;

    CMDC_FN_ENTRY("CMDC_Urlg_GetDependencyType");

    l_optionaParamInfo = CMDC_Urlg_Get_OptionaParamInfo();
    if(uiParamId < (uint32_t)CMDC_API_FILTER_LAST)
    {
        eDependencyType = l_optionaParamInfo[uiParamId].eDependencyType;
    }
    else
    {
        CMDC_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_FN_EXIT(0);
    return eDependencyType;
}

CMDC_Urlg_Request_Config_t * CMDC_Urlg_GetRequestConfig(CMDC_API_Retrieval_Type_t eRequestType)
{
    CMDC_Urlg_Request_Config_t *requestConfig = NULL;
    CMDC_Urlg_Request_Config_t *pRequestConfigArray;

    CMDC_FN_ENTRY("CMDC_Urlg_GetRequestConfig");
    if((eRequestType > CMDC_API_RETRIEVAL_TYPE_UNDEF) && (eRequestType < CMDC_API_RETRIEVAL_TYPE_LAST))
    {
        pRequestConfigArray = CMDC_Get_requestConfigArray();
        if(pRequestConfigArray[eRequestType].eRequestType != eRequestType)
        {
            CMDC_LOG_ERROR(("problem in the requestConfigArray configuration for request = %d", eRequestType));
        }
        else
        {
            requestConfig = &pRequestConfigArray[eRequestType];
        }
    }

    CMDC_FN_EXIT(0);
    return requestConfig;
}



CMDC_Request_Param_Config_t*  CMDC_Urlg_GetOptParameterConfig(uint32_t uiParamId)
{
    CMDC_Request_Param_Config_t *paramConfig = NULL;
    CMDC_Request_Param_Config_t *l_optionaParamInfo = NULL;


    CMDC_FN_ENTRY(("CMDC_Urlg_GetOptParameterConfig"));

    l_optionaParamInfo = CMDC_Urlg_Get_OptionaParamInfo();

    if(uiParamId < (uint32_t)CMDC_API_FILTER_LAST)
    {
        paramConfig = &l_optionaParamInfo[uiParamId];
    }
    else
    {
        CMDC_LOG_WARN(("Param config not present for parameter = %d", uiParamId));
    }

    CMDC_FN_EXIT(0);
    return paramConfig;
}
#endif

uint32_t cmdc_Urlg_GetBitMapValMappingVal(const CMDC_Param_BitMap_Value_Mapping_t *pstbitMapValMapping,
                                          uint32_t                          uiIndex)
{
    return pstbitMapValMapping->mapping[uiIndex].uiBitMapValue;
}


uint8_t* cmdc_Urlg_GetBitMapValMappingStr(CMDC_Param_BitMap_Value_Mapping_t *pstbitMapValMapping,
                                          uint32_t                          bitMapVal)
{
    pstbitMapValMapping = pstbitMapValMapping; /* MISRA */
    return pstbitMapValMapping->mapping[bitMapVal].pStr;
}

SYSTEMLOCATOR_Propid cmdc_Urlg_GetSysLocPropID(uint32_t uiParamId)
{
    uint32_t uiCounter;
    SYSTEMLOCATOR_Propid tempPropid = SYSTEMLOCATOR_PROP_ID_INVALID;
    CMDC_Param_Sysloc_Propid_Mapping_t *lFilterSyslocPropIdMapping = NULL;

    lFilterSyslocPropIdMapping = CMDC_Urlg_Get_FilterSyslocPropIdMapping();

    for(uiCounter = 0U; uiCounter < CMDC_URLG_MAX_SYSLOC_PROPS; uiCounter++)
    {
        if(lFilterSyslocPropIdMapping[uiCounter].uiParamId == uiParamId)
        {
            tempPropid = lFilterSyslocPropIdMapping[uiCounter].ePropId;
            break;
        }
    }

    return tempPropid;
}


int32_t CMDC_Urlg_CompareOrder(CMDC_Urlg_Request_Config_t *pstRequestConfig,
                                          uint32_t                   uiParamId1,
                                          uint32_t                   uiParamId2)
{
    uint32_t  uiIndex;
    int32_t   result = 0;
    uint32_t  order1 = 0U;
    uint32_t  order2 = 0U;

    CMDC_FN_ENTRY("CMDC_Urlg_CompareOrder");

    pstRequestConfig = pstRequestConfig; /* MISRA */
    for(uiIndex = 0U; uiIndex < pstRequestConfig->uiTotalNumOfUriParams; uiIndex++)
    {
        if(uiParamId1 == pstRequestConfig->uriParams[uiIndex].uiParamId)
        {
            order1 = pstRequestConfig->uriParams[uiIndex].order;
        }
        else if(uiParamId2 == pstRequestConfig->uriParams[uiIndex].uiParamId)
        {
            order2 = pstRequestConfig->uriParams[uiIndex].order;
        }
        else
        {
            /* MISRA */
        }
        if((order1 > 0U) && (order2 > 0U))
        {
            break;
        }
    }

    if((order1 > 0U) && (order2 > 0U))
    {
        if(order1 > order2)
        {
            result = 1;
        }
        else if(order1 < order2)
        {
            result = -1;
        }
        else
        {
            /* MISRA */
        }
    }

    CMDC_FN_EXIT(0);
    return result;
}


CMDC_Request_Param_Config_t*  CMDC_Urlg_GetUriParameterConfig(CMDC_Urlg_Request_Config_t *pstRequestConfig, uint32_t uiParamId)
{
    uint32_t uiIndex;
    CMDC_Request_Param_Config_t *paramConfig = NULL;

    CMDC_FN_ENTRY(("CMDC_Urlg_GetUriParameterConfig"));

    pstRequestConfig = pstRequestConfig; /* MISRA */

    for(uiIndex = 0U; uiIndex < pstRequestConfig->uiTotalNumOfUriParams; uiIndex++)
    {
        if(pstRequestConfig->uriParams[uiIndex].uiParamId == uiParamId)
        {
            paramConfig = &pstRequestConfig->uriParams[uiIndex];
            break;
        }
    }

    CMDC_FN_EXIT(0);
    return paramConfig;
}


bool CMDC_Urlg_IsUriParameter(CMDC_Urlg_Request_Config_t *pstRequestConfig,
                              uint32_t                   uiParamId)
{
    uint32_t uiIndex;
    bool     status = false;

    CMDC_FN_ENTRY(("CMDC_Urlg_IsUriParameter"));

    pstRequestConfig = pstRequestConfig; /* MISRA */

    if(pstRequestConfig != NULL)
    {
        for(uiIndex = 0U; uiIndex < pstRequestConfig->uiTotalNumOfUriParams; uiIndex++)
        {
            if(pstRequestConfig->uriParams[uiIndex].uiParamId == uiParamId)
            {
                status = true;
                break;
            }
        }
    }

    CMDC_FN_EXIT(0);
    return status;
}


bool CMDC_Urlg_isLocationIdRequired(CMDC_API_Retrieval_Type_t eRequestType)
{
    bool isRegionIdRequired = false;
    uint32_t uiIndex;
    uint32_t uiTotal;
    CMDC_API_Retrieval_Type_t  *lReqNeedLocationIdArray = NULL;

    CMDC_FN_ENTRY(("CMDC_Urlg_isLocationIdRequired"));

    uiTotal = CMDC_Urlg_Get_ReqNeedLocationIdArraySize();

    lReqNeedLocationIdArray = CMDC_Urlg_Get_ReqNeedLocationIdArray();

    for(uiIndex = 0U; uiIndex < uiTotal; uiIndex++)
    {
        if(lReqNeedLocationIdArray[uiIndex] == eRequestType)
        {
            isRegionIdRequired = true;
            break;
        }
    }

    CMDC_FN_EXIT(0);
    return isRegionIdRequired;
}

bool CMDC_Urlg_isRegionIdRequired(CMDC_API_Retrieval_Type_t eRequestType)
{
    bool isRegionIdRequired = false;
    uint32_t uiIndex;
    uint32_t uiTotal;
    CMDC_API_Retrieval_Type_t  *lReqNeedregionIdArray = NULL;

    CMDC_FN_ENTRY(("CMDC_Urlg_isRegionIdRequired"));

    uiTotal = CMDC_Urlg_Get_ReqNeedregionIdArraySize();

    lReqNeedregionIdArray = CMDC_Urlg_Get_ReqNeedregionIdArray();

    for(uiIndex = 0U; uiIndex < uiTotal; uiIndex++)
    {
        if(lReqNeedregionIdArray[uiIndex] == eRequestType)
        {
            isRegionIdRequired = true;
            break;
        }
    }

    CMDC_FN_EXIT(0);
    return isRegionIdRequired;
}

bool CMDC_Urlg_isCatalogueIdRequired(CMDC_API_Retrieval_Type_t eRequestType)
{
    bool isCatalogueRequired = false;
    uint32_t uiIndex;
    uint32_t uiTotal;
    CMDC_API_Retrieval_Type_t *lReqNeedCatalogueIdArray = NULL;

    CMDC_FN_ENTRY(("CMDC_Urlg_isCatalogueIdRequired"));

    uiTotal =  CMDC_Urlg_Get_ReqNeedCatalogueIdArraySize();

    lReqNeedCatalogueIdArray = CMDC_Urlg_Get_ReqNeedCatalogueIdArray();

    for(uiIndex = 0U; uiIndex < uiTotal; uiIndex++)
    {
        if(lReqNeedCatalogueIdArray[uiIndex] == eRequestType)
        {
            isCatalogueRequired = true;
            break;
        }
    }

    CMDC_FN_EXIT(0);
    return isCatalogueRequired;
}

CMDC_Param_BitMap_Value_Mapping_t* cmdc_Urlg_GetBitMapValueMapping(uint32_t uiParamId)
{
    uint32_t uiCounter;
    CMDC_Param_BitMap_Value_Mapping_t *bitMapValueMapping = NULL;
    CMDC_Param_BitMap_Value_Mapping_t *lFilterBitmapValueMapping = NULL;

    lFilterBitmapValueMapping = CMDC_Urlg_Get_FilterBitmapValueMapping();
    for(uiCounter = 0U; uiCounter < CMDC_URLG_MAX_BITFIELDS; uiCounter++)
    {
        if(lFilterBitmapValueMapping[uiCounter].uiParamId == uiParamId)
        {
            bitMapValueMapping = &lFilterBitmapValueMapping[uiCounter];
            break;
        }
    }

    return bitMapValueMapping;
}

bool CMDC_Urlg_isLocaleRequired(CMDC_API_Retrieval_Type_t eRequestType)
{
    bool isLocaleRequired = false;
    uint32_t uiIndex;
    uint32_t uiTotal;
    CMDC_API_Retrieval_Type_t *lReqNeedLocaleArray = NULL;

    CMDC_FN_ENTRY(("CMDC_Urlg_isLocaleRequired"));

    uiTotal = CMDC_Urlg_Get_ReqNeedLocaleArraySize();

    lReqNeedLocaleArray = CMDC_Urlg_Get_ReqNeedLocaleArray();

    for(uiIndex = 0U; uiIndex < uiTotal; uiIndex++)
    {
        if(lReqNeedLocaleArray[uiIndex] == eRequestType)
        {
            isLocaleRequired = true;
            break;
        }
    }

    CMDC_FN_EXITB(isLocaleRequired);
    return isLocaleRequired;
}




