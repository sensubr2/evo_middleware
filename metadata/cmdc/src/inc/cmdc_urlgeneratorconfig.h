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

#ifndef CMDC_URL_GENERATOR_CONFIG_H_
#define CMDC_URL_GENERATOR_CONFIG_H_

#define CMDC_URLG_MAX_URI_PARAMS          10U
#define CMDC_URLG_MAX_BITFIELDS           6U
#define CMDC_URLG_MAX_BITFIELD_VALS       11U
#define CMDC_URLG_MAX_SYSLOC_PROPS        9U
#define CMDC_URLG_MAX_PRE_STR_LEN         32U
#define CMDC_URLG_MAX_POST_STR_LEN        64U
/*!
 * @brief
 * This defines different datatypes for parameters, to helps the
 * request URL formatting.
 */
typedef enum _CMDC_Filter_Param_Type_t
{
    CMDC_FILTER_PARAM_TYPE_UNDEF        = 0,        /*!< @brief Undefined value */
    CMDC_FILTER_PARAM_TYPE_BOOL         = 1,        /*!< @brief this indicates the parameter value should be interpreted as boolean value(true/false) */
    CMDC_FILTER_PARAM_TYPE_ENUM         = 2,        /*!< @brief this indicates although the parameter value is integer, it should be interpreted as corresponding string by using the enum configuration */
    CMDC_FILTER_PARAM_TYPE_BITFIELD     = 3,        /*!< @brief this indicates although the parameter value is integer, it should be interpreted as corresponding string by using the bitfield configuration */
    CMDC_FILTER_PARAM_TYPE_INT          = 4,        /*!< @brief this indicates value should be interpreted as integer */
    CMDC_FILTER_PARAM_TYPE_INT64        = 5,        /*!< @brief this indicates value should be interpreted as 64 bit integer */
    CMDC_FILTER_PARAM_TYPE_UINT         = 6,        /*!< @brief this indicates value should be interpreted as unsigned integer */
    CMDC_FILTER_PARAM_TYPE_SYSLOC       = 7,        /*!< @brief this indicates value should be interpreted as system locator */
    CMDC_FILTER_PARAM_TYPE_SYSSTR       = 8,        /*!< @brief this indicates value should be interpreted as system string */
    CMDC_FILTER_PARAM_TYPE_SYSLANG      = 9,        /*!< @brief this indicates value should be interpreted as system lang */
    CMDC_FILTER_PARAM_TYPE_SYSTIME      = 10,       /*!< @brief this indicates value should be interpreted as system time, i.e convert seconds to millisecondds */
    CMDC_FILTER_PARAM_TYPE_CHANNEL      = 11,       /*!< @brief this indicates system locator value should be interpreted as dvb channel */
    CMDC_FILTER_PARAM_TYPE_NO_VALUE     = 12        /*!< @brief this indicates value should be absent */
}CMDC_Filter_Param_Type_t;


/*!
 * @brief
 * This defines dependency Param groups
 */

typedef uint32_t CMDC_Urlg_Param_Group_t;

#define CMDC_URLG_PARAM_GROUP_URI                   (0)
#define CMDC_URLG_PARAM_GROUP_NO_DEPENDENCY         (1)
#define CMDC_URLG_PARAM_GROUP_PRE_DEPENDENCY        (2)
#define CMDC_URLG_PARAM_GROUP_POST_DEPENDENCY       (3)
#define CMDC_URLG_PARAM_GROUP_DEPENDENCY_END        (4)


/*!
 * @brief
 * This defines kind of dependency a parameter has on the other
 */
typedef enum _CMDC_Urlg_Param_Dependency_Type_t
{
    CMDC_URLG_PARAM_DEPENDENCY_TYPE_UNDEFINED,   /*!< @brief Undefined value*/
    CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,        /*!< @brief This should be set in case of no dependency */
    CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,         /*!< @brief This should be set to parameter which expect another parameter before it to make a meaningfull filter */
    CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,        /*!< @brief This should be set to parameter which expect another parameter after it to make a meaningfull filter */
    CMDC_URLG_PARAM_DEPENDENCY_TYPE_LAST         /*!< @brief Last Value */
}CMDC_Urlg_Param_Dependency_Type_t;

/*!
 * @brief
 * This defines Level of dependency a parameter has on the other
 */
typedef enum _CMDC_Urlg_Param_Dependency_Level_t
{
    CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,        /*!< @brief Undefined value, this should be set in case of no dependency */
    CMDC_URLG_PARAM_DEPENDENCY_LEVEL_SOFT,             /*!< @brief This should be set to parameters which can appended to url with out dependent parameter also */
    CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,             /*!< @brief This should be set to parameter which can't appended to url with out dependent parameter also */
    CMDC_URLG_PARAM_DEPENDENCY_LEVEL_LAST              /*!< @brief Last Value */
}CMDC_Urlg_Param_Dependency_Level_t;

#define CMDC_MAX_URL_ALLOC_CHUNK_SIZE    1024U

/*!
 * @brief
 * The structure holds information about depedent parameter
 */
typedef struct
{
    CMDC_Urlg_Param_Dependency_Type_t    eDependencyType;    /*!< @breif Defines depedency type */
    CMDC_Urlg_Param_Dependency_Level_t   eDependencyLevel;   /*!< @breif This defines depedency level */
    uint32_t                             uiDependentParamId; /*!< @brief Depedent Param ID This is one of the enum value from CMDC_API_Filter_Params_t or CMDC_API_Sort_Params_t*/
}CMDC_Depedent_Param_Info_t;

/*!
 * @brief
 * The structure holds information about each sort/filter parameter
 */
typedef struct _CMDC_Request_Param_Config_t
{
   uint32_t                             uiParamId;          /*!< @brief Param ID This is one of the enum value from CMDC_API_Filter_Params_t or CMDC_API_Sort_Params_t*/
   uint8_t                              *pStr;              /*!< @brief The string to be put in URI before the actual value */
   CMDC_Filter_Param_Type_t             eType;              /*!< @brief Datatype of the filter param */
   CMDC_Urlg_Param_Dependency_Type_t    eDependencyType;    /*!< @breif Defines depedency type */
   CMDC_Urlg_Param_Dependency_Level_t   eDependencyLevel;   /*!< @breif This defines depedency level */
   uint32_t                             uiDependentParamId; /*!< @brief Depedent Param ID This is one of the enum value from CMDC_API_Filter_Params_t or CMDC_API_Sort_Params_t*/
   uint32_t                             order;              /*!< @brief Indicates postion of the param in URI. Need to be filled only for URI parameters. order start from 1 */
   uint32_t                             separator;          /*!< @brief Indicates the separator for the filter */
}CMDC_Request_Param_Config_t;

/*!
 * @brief
 * CMDC request which holds information about the different URI foramts supported by the request
 */
typedef struct __CMDC_Urlg_Request_Config
{
    CMDC_API_Retrieval_Type_t   eRequestType;                           /*!< @brief As per spec: what sort of request: maps to the field set in the outgoing request from STB */
    uint8_t                     *preParamString;                        /*!< @brief The string to be placed before the Parameters */
    uint8_t                     *postParamString;                       /*!< @brief The string to be placed after the Parameters */
    uint32_t                    uiMinNumOfUriParams;                    /*!< @brief Minimum number of params required to form any valid uri realted to this request type*/
    uint32_t                    uiTotalNumOfUriParams;                  /*!< @brief Total number of uri params related to this request*/
    CMDC_Request_Param_Config_t uriParams[CMDC_URLG_MAX_URI_PARAMS];    /*!< @brief Array of params needed for URI formation*/
}CMDC_Urlg_Request_Config_t;

/*!
 * @brief
 * mapping table for param_id and bitmap values associated with it.
 */
typedef struct _CMDC_Param_BitMap_Value_Mapping_t
{
    uint32_t    uiParamId;                    /*!< @brief Param ID This is one of the enum value from CMDC_API_Filter_Params_t or CMDC_API_Sort_Params_t*/
    struct
    {
        uint32_t uiBitMapValue;               /*!< @brief the bit map value */
        uint8_t  *pStr;                       /*!< @brief the string assoicated with the bit map value */
    }mapping[CMDC_URLG_MAX_BITFIELD_VALS];
}CMDC_Param_BitMap_Value_Mapping_t;

/*!
 * @brief
 * mapping table for param_id and property id associated with it.
 */
typedef struct _CMDC_Param_Sysloc_Propid_Mapping_t
{
    uint32_t                uiParamId;           /*!< @brief Param ID This is one of the enum value from CMDC_API_Filter_Params_t or CMDC_API_Sort_Params_t*/
    SYSTEMLOCATOR_Propid    ePropId;             /*!< @brief The system locator property id associated with the above parameter */
}CMDC_Param_Sysloc_Propid_Mapping_t;

typedef struct __cmdc_Urlg_Url_Controller
{
    uint32_t totalSize;
    uint32_t freeSize;
    uint8_t  *url;
    uint32_t isMallocFailed;                    /* This will set to 1 if malloc of url fails */
                                                /* This is added for clarity , NULL check could have been sufficient */
}URLG_Url_Controller_t;

/*!
 * @brief
 * Logical separators.
 */
#define CMDC_URL_LOGICAL_SEPERATOR_AND     (1U)
#define CMDC_URL_LOGICAL_SEPERATOR_COMMA   (2U)

/******************************************************************************
 *
 *  Function Name : Cmdc_Urlg_Append_BasicDataType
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

SYSTEM_STATUS Cmdc_Urlg_Append_BasicDataType(URLG_Url_Controller_t *url, uint8_t *preStr,
                                             CMDC_Filter_Param_Type_t type,
                                             CMDC_API_Filter_Sort_Value_t *value,
                                             uint32_t paramId,
                                             uint32_t uiIndex);


uint8_t* cmdc_Urlg_GetFilterParamPreStr(uint32_t uiParamId);

uint8_t* cmdc_Urlg_GetSortParamPreStr(uint32_t uiParamId);

CMDC_Filter_Param_Type_t cmdc_Urlg_GetFilterParamType(uint32_t uiParamId);

CMDC_Filter_Param_Type_t cmdc_Urlg_GetSortParamType(uint32_t uiParamId);

CMDC_Param_BitMap_Value_Mapping_t* cmdc_Urlg_GetBitMapValueMapping(uint32_t uiParamId);

uint8_t* cmdc_Urlg_GetBitMapValMappingStr(CMDC_Param_BitMap_Value_Mapping_t *pstbitMapValMapping,
                                          uint32_t                          bitMapVal);

uint32_t cmdc_Urlg_GetBitMapValMappingVal(const CMDC_Param_BitMap_Value_Mapping_t *pstbitMapValMapping,
                                          uint32_t                                uiIndex);

SYSTEMLOCATOR_Propid cmdc_Urlg_GetSysLocPropID(uint32_t uiParamId);

uint32_t CMDC_Urlg_GetNumberUriParams(CMDC_API_Retrieval_Type_t eRequestType);

CMDC_Urlg_Param_Dependency_Type_t CMDC_Urlg_GetDependencyType(uint32_t uiParamId);

CMDC_Urlg_Request_Config_t* CMDC_Urlg_GetRequestConfig(CMDC_API_Retrieval_Type_t eRequestType);

int32_t CMDC_Urlg_CompareOrder(CMDC_Urlg_Request_Config_t *pstRequestConfig,
                               uint32_t                    uiParamId1,
                               uint32_t                    uiParamId2);

CMDC_Request_Param_Config_t*  CMDC_Urlg_GetUriParameterConfig(CMDC_Urlg_Request_Config_t *pstRequestConfig, uint32_t uiParamId);

CMDC_Request_Param_Config_t*  CMDC_Urlg_GetOptParameterConfig(uint32_t uiParamId);

bool CMDC_Urlg_IsUriParameter(CMDC_Urlg_Request_Config_t *pstRequestConfig,
                                       uint32_t                    uiParamId);

bool CMDC_Urlg_isRegionIdRequired(CMDC_API_Retrieval_Type_t eRequestType);

bool CMDC_Urlg_isCatalogueIdRequired(CMDC_API_Retrieval_Type_t eRequestType);

bool CMDC_Urlg_isLocationIdRequired(CMDC_API_Retrieval_Type_t eRequestType);

bool CMDC_Urlg_isLocaleRequired(CMDC_API_Retrieval_Type_t eRequestType);

SYSTEM_STATUS CMDC_Urlg_AllocMemory(URLG_Url_Controller_t *urlController);

void CMDC_Urlg_AppendUrlString(URLG_Url_Controller_t  *urlCtrlr,
                               const uint8_t          *paramStr);

void CMDC_Urlg_AppendUrlStringWithLength(URLG_Url_Controller_t  *urlCtrlr,
                                         const uint8_t          *paramStr,
                                         const uint32_t          sizeToAppend);
#ifdef BSKYB_SUPPORT_HEP_WITH_OIG
uint32_t CMDC_Urlg_Get_FilterSortIndex(uint32_t uiParamId,
                                        CMDC_Request_Param_Config_t *pOptionaParamInfo, 
                                        uint32_t  uiOptionaParamInfoSize );
uint32_t CMDC_Urlg_Get_requestConfigArrayIndex(CMDC_API_Retrieval_Type_t eRequestType,
                                                CMDC_Urlg_Request_Config_t *pRequestConfigArray,
                                                uint32_t  uiRequestConfigArraySize );

#endif


#endif
