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

#ifndef CMDC_V2OPTIONALPARAMINFO_H_
#define CMDC_V2OPTIONALPARAMINFO_H_

CMDC_Request_Param_Config_t  *CMDC_Urlg_Get_OptionaParamInfo( void);

CMDC_Request_Param_Config_t * CMDC_Urlg_Get_SortParamInfo(void);

CMDC_Param_Enum_Value_Mapping_t * CMDC_Urlg_Get_FilterEnumValueMapping(void);

CMDC_Param_BitMap_Value_Mapping_t  *CMDC_Urlg_Get_FilterBitmapValueMapping(void);

CMDC_Param_Sysloc_Propid_Mapping_t  *CMDC_Urlg_Get_FilterSyslocPropIdMapping(void );

CMDC_API_Retrieval_Type_t  *CMDC_Urlg_Get_ReqNeedregionIdArray(void);

CMDC_API_Retrieval_Type_t *CMDC_Urlg_Get_ReqNeedCatalogueIdArray(void);

CMDC_API_Retrieval_Type_t* CMDC_Urlg_Get_ReqNeedLocationIdArray(void);

CMDC_API_Retrieval_Type_t* CMDC_Urlg_Get_ReqNeedLocaleArray(void);

uint32_t CMDC_Urlg_Get_ReqNeedregionIdArraySize(void);

uint32_t CMDC_Urlg_Get_ReqNeedCatalogueIdArraySize(void);

uint32_t CMDC_Urlg_Get_ReqNeedLocationIdArraySize(void);

uint32_t CMDC_Urlg_Get_ReqNeedLocaleArraySize(void);

#ifdef BSKYB_SUPPORT_HEP_WITH_OIG  
#define CMDC_URLG_FILTER_INVALID_INDEX       0XFFFF
#define CMDC_URLG_FILTER_INVALID_SIZE        0XFF
#define CMDC_URLG_CONFIG_INVALID_INDEX       0XFFFF   


uint32_t CMDC_Urlg_Get_OptionaParamInfoSize(void);
uint32_t CMDC_Urlg_Get_SortParamInfoSize(void);
uint32_t CMDC_Urlg_Get_FilterEnumValueMappingSize(void);

#endif

#endif
