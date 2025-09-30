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

#ifndef CMDC_STRING_TO_VALUE_H_
#define CMDC_STRING_TO_VALUE_H_

#define CMDC_MAX_ENUM_VALUES         15U
#define CMDC_MAX_ENUMS               36U

/*!
 * @brief
 * mapping table for param_id and enumvalues associated with it.
 */
typedef struct
{
    uint32_t uiParamId;                  /*!< @brief Param ID This is one of the enum value from CMDC_API_Filter_Params_t*/
    uint32_t uiPropertyId;               /*!< @brief Property ID This is one of the enum value from CMDC_API_Propert_*/
    uint8_t *pPropIdCfgStr;              /*!< @bried Property String which will be the section name in the cfg file */
    uint32_t uiNumProps;                 /*!< @brief uiNumProps, num of valid props in the array below */
    struct
    {
        uint32_t uiEnumValue;               /*!< @brief the bit map value */
        uint8_t  *pEnumCfgStr;              /*!< @brief String to which this enum is mapped */
        uint8_t  *pStr;                     /*!< @brief the string assoicated with the bit map value */
    }mapping[CMDC_MAX_ENUM_VALUES];
}CMDC_Param_Enum_Value_Mapping_t;

uint8_t * CMDC_EnumValMappingStr(uint32_t uiParamId, uint32_t enumVal);
uint32_t CMDC_EnumValMappingValue(uint32_t uiParamId, const uint8_t *strVal);
SYSTEM_STATUS CMDC_InitEnumValStringFromConfigFile(const char* filename);
uint32_t CMDC_FindSortEnumValMappingValueinString(uint32_t uiParamId, const uint8_t *strVal);
uint32_t CMDC_FindEnumValForSortDirection(uint32_t uiParamId, const uint8_t *strVal);


#endif
