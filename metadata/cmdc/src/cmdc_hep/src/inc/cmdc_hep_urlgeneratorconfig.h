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

#ifndef CMDC_HEP_URL_GENERATOR_CONFIG_H_
#define CMDC_HEP_URL_GENERATOR_CONFIG_H_

#define CMDC_HEP_URLG_MAX_URI_PARAMS          10U
#define CMDC_HEP_URLG_MAX_BITFIELDS           10U
#define CMDC_HEP_URLG_MAX_SYSLOC_PROPS        10U
#define CMDC_HEP_URLG_MAX_PRE_STR_LEN         32U
#define CMDC_HEP_URLG_MAX_POST_STR_LEN        64U

/*!
 * @brief
 * Logical separators.
 */
#define CMDC_HEP_URL_LOGICAL_SEPERATOR_AND     (1U)

#define CMDC_HEP_URL_LOGICAL_SEPERATOR_COMMA   (2U)

#define CMDC_HEP_MAX_URL_ALLOC_CHUNK_SIZE      (1024U)

#define CMDC_HEP_MAX_URL_ALLOC_CHUNK_SIZE      (1024U)

/*!
 * @brief
 * This defines different datatypes for parameters, to helps the
 * request URL formatting.
 */
typedef enum _CMDC_HEP_Filter_Param_Type_t
{
    CMDC_HEP_FILTER_PARAM_TYPE_UNDEF        = 0,        /*!< @brief Undefined value */
    CMDC_HEP_FILTER_PARAM_TYPE_BOOL         = 1,        /*!< @brief this indicates the parameter value should be interpreted as boolean value(true/false) */
    CMDC_HEP_FILTER_PARAM_TYPE_ENUM         = 2,        /*!< @brief this indicates although the parameter value is integer, it should be interpreted as corresponding string by using the enum configuration */
    CMDC_HEP_FILTER_PARAM_TYPE_BITFIELD     = 3,        /*!< @brief this indicates although the parameter value is integer, it should be interpreted as corresponding string by using the bitfield configuration */
    CMDC_HEP_FILTER_PARAM_TYPE_INT          = 4,        /*!< @brief this indicates value should be interpreted as integer */
    CMDC_HEP_FILTER_PARAM_TYPE_INT64        = 5,        /*!< @brief this indicates value should be interpreted as 64 bit integer */
    CMDC_HEP_FILTER_PARAM_TYPE_SYSLOC       = 7,        /*!< @brief this indicates value should be interpreted as system locator */
    CMDC_HEP_FILTER_PARAM_TYPE_SYSSTR       = 8,        /*!< @brief this indicates value should be interpreted as system string */
    CMDC_HEP_FILTER_PARAM_TYPE_SYSLANG      = 9,        /*!< @brief this indicates value should be interpreted as system lang */
    CMDC_HEP_FILTER_PARAM_TYPE_SYSTIME      = 10,       /*!< @brief this indicates value should be interpreted as system time, i.e convert seconds to millisecondds */
    CMDC_HEP_FILTER_PARAM_TYPE_NO_VALUE     = 11
}CMDC_HEP_Filter_Param_Type_t;


#define CMDC_HEP_CONST_8_BYTES                  (8U)
#define CMDC_HEP_CONST_16_BYTES                 (16U)
#define CMDC_HEP_CONST_32_BYTES                 (32U)
#define CMDC_HEP_CONST_64_BYTES                 (64U)
#define CMDC_HEP_CONST_128_BYTES                (128U)
#define CMDC_HEP_CONST_256_BYTES                (256U)
#define CMDC_HEP_CONST_512_BYTES                (512U)
#define CMDC_HEP_CONST_768_BYTES                (768U)
#define CMDC_HEP_CONST_1024_BYTES               (1024U)



/*!
 * @brief
 * This defines dependency Param groups
 */

typedef uint32_t CMDC_HEP_Urlg_Param_Group_t;

#define CMDC_HEP_URLG_PARAM_GROUP_URI                   (0)
#define CMDC_HEP_URLG_PARAM_GROUP_NO_DEPENDENCY         (1)
#define CMDC_HEP_URLG_PARAM_GROUP_PRE_DEPENDENCY        (2)
#define CMDC_HEP_URLG_PARAM_GROUP_POST_DEPENDENCY       (3)
#define CMDC_HEP_URLG_PARAM_GROUP_DEPENDENCY_END        (4)

/*!
 * @brief
 * This defines kind of dependency a parameter has on the other
 */
typedef enum _CMDC_HEP_Urlg_Param_Dependency_Type_t
{
    CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_UNDEFINED,   /*!< @brief Undefined value*/
    CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_NONE,        /*!< @brief This should be set in case of no dependency */
    CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_PRE,         /*!< @brief This should be set to parameter which expect another parameter before it to make a meaningfull filter */
    CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_POST,        /*!< @brief This should be set to parameter which expect another parameter after it to make a meaningfull filter */
    CMDC_HEP_URLG_PARAM_DEPENDENCY_TYPE_LAST         /*!< @brief Last Value */
}CMDC_HEP_Urlg_Param_Dependency_Type_t;

/*!
 * @brief
 * This defines Level of dependency a parameter has on the other
 */
typedef enum _CMDC_HEP_Urlg_Param_Dependency_Level_t
{
    CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,        /*!< @brief Undefined value, this should be set in case of no dependency */
    CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_SOFT,             /*!< @brief This should be set to parameters which can appended to url with out dependent parameter also */
    CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_HARD,             /*!< @brief This should be set to parameter which can't appended to url with out dependent parameter also */
    CMDC_HEP_URLG_PARAM_DEPENDENCY_LEVEL_LAST              /*!< @brief Last Value */
}CMDC_HEP_Urlg_Param_Dependency_Level_t;

/*!
 * @brief
 * The structure holds information about depedent parameter
 */
typedef struct
{
    CMDC_HEP_Urlg_Param_Dependency_Type_t     eDependencyType;    /*!< @breif Defines depedency type */
    CMDC_HEP_Urlg_Param_Dependency_Level_t    eDependencyLevel;   /*!< @breif This defines depedency level */
    uint32_t                             uiDependentParamId; /*!< @brief Depedent Param ID This is one of the enum value from CMDC_HEP_API_Filter_Params_t or CMDC_HEP_API_Sort_Params_t*/
}CMDC_HEP_Depedent_Param_Info_t;

/*!
 * @brief
 * The structure holds information about each sort/filter parameter
 */
typedef struct _CMDC_HEP_Request_Param_Config_t
{
   uint32_t                             uiParamId;          /*!< @brief Param ID This is one of the enum value from CMDC_HEP_API_Filter_Params_t or CMDC_HEP_API_Sort_Params_t*/
   uint8_t                              *pStr;              /*!< @brief The string to be put in URI before the actual value */
   CMDC_HEP_Filter_Param_Type_t              eType;              /*!< @brief Datatype of the filter param */
   CMDC_HEP_Urlg_Param_Dependency_Type_t     eDependencyType;    /*!< @breif Defines depedency type */
   CMDC_HEP_Urlg_Param_Dependency_Level_t    eDependencyLevel;   /*!< @breif This defines depedency level */
   uint32_t                             uiDependentParamId; /*!< @brief Depedent Param ID This is one of the enum value from CMDC_HEP_API_Filter_Params_t or CMDC_HEP_API_Sort_Params_t*/
   uint32_t                             order;              /*!< @brief Indicates postion of the param in URI. Need to be filled only for URI parameters. order start from 1 */
   uint32_t                             separator;          /*!< @brief Indicates the separator for the filter */
}CMDC_HEP_Request_Param_Config_t;

/*!
 * @brief
 * CMDC_HEP request which holds information about the different URI foramts supported by the request
 */
typedef struct __CMDC_HEP_Urlg_Request_Config
{
    CMDC_HEP_API_RetrievalType_t    eRequestType;                           /*!< @brief As per spec: what sort of request: maps to the field set in the outgoing request from STB */
    uint8_t                     *preParamString;                        /*!< @brief The string to be placed before the Parameters */
    uint8_t                     *postParamString;                       /*!< @brief The string to be placed after the Parameters */
    uint32_t                    uiMinNumOfUriParams;                    /*!< @brief Minimum number of params required to form any valid uri realted to this request type*/
    uint32_t                    uiTotalNumOfUriParams;                  /*!< @brief Total number of uri params related to this request*/
    CMDC_HEP_Request_Param_Config_t  uriParams[CMDC_HEP_URLG_MAX_URI_PARAMS];    /*!< @brief Array of params needed for URI formation*/
}CMDC_HEP_Urlg_Request_Config_t;

/*!
 * @brief
 * mapping table for param_id and bitmap values associated with it.
 */
typedef struct _CMDC_HEP_Param_BitMap_Value_Mapping_t
{
    uint32_t    uiParamId;                    /*!< @brief Param ID This is one of the enum value from CMDC_HEP_API_Filter_Params_t or CMDC_HEP_API_Sort_Params_t*/
    struct
    {
        uint32_t uiBitMapValue;               /*!< @brief the bit map value */
        uint8_t  *pStr;                       /*!< @brief the string assoicated with the bit map value */
    }mapping[CMDC_HEP_URLG_MAX_BITFIELDS];
}CMDC_HEP_Param_BitMap_Value_Mapping_t;

/*!
 * @brief
 * mapping table for param_id and property id associated with it.
 */
typedef struct _CMDC_HEP_Param_Sysloc_Propid_Mapping_t
{
    uint32_t                uiParamId;           /*!< @brief Param ID This is one of the enum value from CMDC_HEP_API_Filter_Params_t or CMDC_HEP_API_Sort_Params_t*/
    SYSTEMLOCATOR_Propid    ePropId;             /*!< @brief The system locator property id associated with the above parameter */
}CMDC_HEP_Param_Sysloc_Propid_Mapping_t;

typedef struct __hep_Urlg_Url_Controller
{
    uint32_t totalSize;
    uint32_t freeSize;
    uint8_t  *url;
}HEP_URLG_Url_Controller_t;

typedef struct _HEP_URLG_Param_Group_t
{
    CMDC_HEP_API_Filter_Info_t  **pstParams;
    uint32_t                    uiNumOfParams;
}HEP_URLG_Param_Group_t;

/******************************************************************************
 *
 *  Function Name : Cmdc_Hep_Urlg_Append_BasicDataType
 *
 ******************************************************************************/
 /*!
   *  \brief This is INTERNAL to URL Generator modulue, should not be called from other modules
   *
   *  \param[in]  url the characteer array towhich new formatted parameter should be appended
   *  \param[in]  preStr the string which needs to be appended before the actual value
   *  \param[in]  type the type of the parameter
   *  \param[in]  value the value to be appended
   *  \param[in]  paramId parameter Id to which these values are related
   *  \param[in]  uiIndex
   *
   *
******************************************************************************/

uint8_t* cmdc_hep_Urlg_GetFilterParamPreStr(uint32_t uiParamId);

uint8_t* cmdc_hep_Urlg_GetSortParamPreStr(uint32_t uiParamId);

CMDC_HEP_Filter_Param_Type_t cmdc_hep_Urlg_GetFilterParamType(uint32_t uiParamId);

CMDC_HEP_Filter_Param_Type_t cmdc_hep_Urlg_GetSortParamType(uint32_t uiParamId);

CMDC_HEP_Param_BitMap_Value_Mapping_t* cmdc_hep_Urlg_GetBitMapValueMapping(uint32_t uiParamId);

uint8_t* cmdc_hep_Urlg_GetBitMapValMappingStr(CMDC_HEP_Param_BitMap_Value_Mapping_t *pstbitMapValMapping,
                                          uint32_t                          bitMapVal);

uint32_t cmdc_hep_Urlg_GetBitMapValMappingVal(const CMDC_HEP_Param_BitMap_Value_Mapping_t *pstbitMapValMapping,
                                          uint32_t                                uiIndex);

SYSTEMLOCATOR_Propid cmdc_hep_Urlg_GetSysLocPropID(uint32_t uiParamId);

uint32_t CMDC_HEP_Urlg_GetNumberUriParams(CMDC_HEP_API_RetrievalType_t eRequestType);

CMDC_HEP_Urlg_Param_Dependency_Type_t CMDC_HEP_Urlg_GetDependencyType(uint32_t uiParamId);

int32_t CMDC_HEP_Urlg_CompareOrder(CMDC_HEP_Urlg_Request_Config_t *pstRequestConfig,
                               uint32_t                    uiParamId1,
                               uint32_t                    uiParamId2);

bool CMDC_HEP_Urlg_IsUriParameter(CMDC_HEP_Urlg_Request_Config_t *pstRequestConfig,
                                       uint32_t                    uiParamId);

SYSTEM_STATUS CMDC_HEP_GenerateRequestURL(const CMDC_HEP_Request_Data_Instance *pReqDataInfo,uint8_t **pReqUrl);

CMDC_HEP_Urlg_Request_Config_t * CMDC_HEP_Urlg_GetRequestConfig(const CMDC_HEP_Request_Data_Instance *pReqDataInfo);

#endif
