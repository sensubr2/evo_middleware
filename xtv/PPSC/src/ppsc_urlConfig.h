/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PPSC
*  File Name         : ppsc_urlConfig.h
*  Author            : Raviteja K
*  Originated        :
*
*  Description       : Contains the declaration of functions for URL generation
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
#ifndef PPSC_URL_CONFIG_H_
#define PPSC_URL_CONFIG_H_

/*!
 * @brief
 * This defines Param group type
 */

#define PPSC_URLG_PARAM_GROUP_URI                   (0)                  /*!< @brief this indicates that the parameter is URI*/
#define PPSC_URLG_PARAM_GROUP_OPT                   (1)                  /*!< @brief this indicates that the parameter is Optional*/

#define PPSC_URLG_MAX_URI_PARAMS                    2                    /*!< @brief this indicates maximum number of URI parameters per request*/
#define PPSC_MAX_ENUM_VALUES                        4                    /*!< @brief this indicates maximum number of enum parameters present*/
#define PPSC_MAX_ENUMS                              1                    /*!< @brief this indicates maximum number of enum values per parameter*/
#define PPSC_URLG_MAX_BITFIELD_VALS                 9                    /*!< @brief this indicates maximum number of bit field parameters present*/
#define PPSC_URLG_MAX_BITFIELDS                     2                    /*!< @brief this indicates maximum number of bit field values per parameter*/
#define PPSC_MAX_CONFIG_REQ_TYPE                    2                    /*!< @brief this indicates maximum number of request type containing config params*/
#define PPSC_MAX_CONFIG_INFO_URI                    1                    /*!< @brief this indicates maximum number of config params which is URI for request type*/
#define PPSC_MAX_CONFIG_INFO_OPT                    1                    /*!< @brief this indicates maximum number of config params which is optional param for request type*/
#define PPSC_MAX_CONFIG_DEPENDENT_FILTERS           2                    /*!< @brief this indicates maximum number of dependent params*/

/*Filter param id for config params.This is used for internal purpose only*/
#define PPSC_API_REQUEST_PARAM_TYPE_S_HH_ID         (PPSC_API_REQUEST_PARAM_TYPE_END + 1)
/* PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID is exposed as single filter.
   These Internal Filter param ids for contentIdentifiers are useful in framing request URL. */
#define PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_URI             (PPSC_API_REQUEST_PARAM_TYPE_END + 2)   /* Internal request param type for Catalog item URI */
#define PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_EVENT_REF       (PPSC_API_REQUEST_PARAM_TYPE_END + 3)   /* Internal request param type for Event reference */
#define PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_SERVICE_REF     (PPSC_API_REQUEST_PARAM_TYPE_END + 4)   /* Internal request param type for Service reference */
#define PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_CONTENT_ID      (PPSC_API_REQUEST_PARAM_TYPE_END + 5)   /* Internal request param type for Content id */
#define PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID_S_INSTANCE_ID     (PPSC_API_REQUEST_PARAM_TYPE_END + 6)   /* Internal request param type for Instance id */
#define PPSC_MAX_OPTIONAL_PARAMS                                        (PPSC_API_REQUEST_PARAM_TYPE_END + 7)   /*!< @brief this indicates maximum number of optional params*/

/*!
 * @brief
 * This defines data type of filter/query parameter value
 */
typedef enum _PPSC_Filter_Param_Type_t
{
    PPSC_FILTER_PARAM_TYPE_START        = 0,        /*!< @brief Undefined value */
    PPSC_FILTER_PARAM_TYPE_BOOL         = 1,        /*!< @brief this indicates the parameter value should be interpreted as boolean value(true/false) */
    PPSC_FILTER_PARAM_TYPE_ENUM         = 2,        /*!< @brief this indicates although the parameter value is integer, it should be interpreted as corresponding string by using the enum configuration */
    PPSC_FILTER_PARAM_TYPE_BITFIELD     = 3,        /*!< @brief this indicates although the parameter value is integer, it should be interpreted as corresponding string by using the bitfield configuration */
    PPSC_FILTER_PARAM_TYPE_INT          = 4,        /*!< @brief this indicates value should be interpreted as integer */
    PPSC_FILTER_PARAM_TYPE_INT64        = 5,        /*!< @brief this indicates value should be interpreted as 64 bit integer */
    PPSC_FILTER_PARAM_TYPE_UINT         = 6,        /*!< @brief this indicates value should be interpreted as unsigned integer */
    PPSC_FILTER_PARAM_TYPE_SYSLOC       = 7,        /*!< @brief this indicates value should be interpreted as system locator */
    PPSC_FILTER_PARAM_TYPE_SYSSTR       = 8,        /*!< @brief this indicates value should be interpreted as system string */
    PPSC_FILTER_PARAM_TYPE_SYSLANG      = 9,        /*!< @brief this indicates value should be interpreted as system lang */
    PPSC_FILTER_PARAM_TYPE_SYSTIME      = 10,       /*!< @brief this indicates value should be interpreted as system time */
    PPSC_FILTER_PARAM_TYPE_NO_VALUE     = 11,       /*!< @brief this indicates value should be absent */
    PPSC_FILTER_PARAM_TYPE_CONFIG_INFO  = 12,       /*!< @brief this indicates value is set as config param */
    PPSC_FILTER_PARAM_TYPE_URI          = 13,       /*!< @brief this indicates value is URI */
    PPSC_FILTER_PARAM_TYPE_DEPENDENT    = 14        /*!< @brief this indicates value is dependent i.e. dependent on other pram */
}PPSC_Filter_Param_Type_t;

/*!
 * @brief
 * This defines dependency type of filter/query parameter value
 */
typedef enum _PPSC_Filter_Dependency_Type_t
{
    PPSC_FILTER_DEPENDENCY_TYPE_START        = 0,        /*!< @brief Undefined value */
    PPSC_FILTER_DEPENDENCY_TYPE_PRE          = 1,        /*!< @brief this indicates the parameter is pre dependent*/
    PPSC_FILTER_DEPENDENCY_TYPE_POST         = 2,        /*!< @brief this indicates the parameter is post dependent*/
}PPSC_Filter_Dependency_Type_t;

/*!
 * @brief
 * This defines dependency level of filter/query parameter value
 */
typedef enum _PPSC_Filter_Dependency_Level_t
{
    PPSC_FILTER_DEPENDENCY_LEVEL_START        = 0,        /*!< @brief Undefined value */
    PPSC_FILTER_DEPENDENCY_LEVEL_SOFT         = 1,        /*!< @brief this indicates the parameter dependency is soft*/
    PPSC_FILTER_DEPENDENCY_LEVEL_HARD         = 2,        /*!< @brief this indicates the parameter dependency is hard*/
}PPSC_Filter_Dependency_Level_t;

/*!
 * @brief
 * The structure holds information about each sort/filter parameter
 */
typedef struct _PPSC_Request_Param_Config_t
{
   PPSC_API_REQUEST_PARAM_TYPE          req_param_id;          /*!< @brief Param ID This is one of the enum value from PPSC_API_REQUEST_PARAM_TYPE*/
   char                                 *pre_str;              /*!< @brief The string to be put in URI before the actual value */
   PPSC_Filter_Param_Type_t             type;                  /*!< @brief Datatype of the filter param */
   uint32_t                             order;                 /*!< @brief order of the filter param */
}PPSC_Request_Param_Config_t;

/*!
 * @brief
 * PPSC request which holds information about the different URI foramts supported by the request
 */
typedef struct _PPSC_Urlg_Request_Config
{
    PPSC_API_REQUEST_TYPE       req_type;                                 /*!< @brief As per spec: what sort of request: maps to one of the enum value from PPSC_API_REQUEST_TYPE */
    char                        *pre_param_string;                        /*!< @brief The string to be placed before the Parameters */
    char                        *post_param_string;                       /*!< @brief The string to be placed after the Parameters */
    uint32_t                    number_of_uri_params;                     /*!< @brief Total number of uri params related to this request*/
    PPSC_Request_Param_Config_t uri_params[PPSC_URLG_MAX_URI_PARAMS];     /*!< @brief Array of params needed for URI formation*/
}PPSC_Urlg_Request_Config_t;

/*!
 * @brief
 * Union containing array of each datatype, for configuring the filter parameters for the request.
 */

typedef union _PPSC_API_Filter_Value_t
{
    bool                    *bool_value;        /*!< @brief Array of Boolean values */
    uint32_t                *int_value;         /*!< @brief Array of Integer[<=32] values */
    SYSTEMSTRING_Handle     *str_handle;        /*!< @brief Array of string values */
    SYSTEMLOCATOR_Handle    *sysloc_handle;     /*!< @brief Array of System locator values */
    SYSTEMLANG_ISO639       *syslang_handle;    /*!< @brief Array of System lang values */
    SYSTEMTIME_TIMEDATE     *time_value;        /*!< @brief Array of System Time values */
}PPSC_API_Filter_Value_t;

/*!
 * @brief
 * Filter Info to configure the filter parameters for the request.
 */

typedef struct _PPSC_API_Filter_Info_t
{
   PPSC_API_REQUEST_PARAM_TYPE                     filter_param_id;    /*!< @brief Filter parameters. This Filter ID (name) also represents the data type of its own. */
   uint32_t                                        num_of_values;      /*!< @brief Number of filter values associated to the union of 'value' */
   PPSC_API_Filter_Value_t                         value;              /*!< @brief List of Filter values */
}PPSC_API_Filter_Info_t;

/*!
 * @brief
 * Filter param group Info to configure the filter parameters for the request.
 */

typedef struct _URLG_Param_Group_t
{
    PPSC_API_Filter_Info_t  *filter_params;                         /*!< @brief Filter parameters*/
    uint32_t                num_params;                             /*!< @brief number of Filter parameters in group*/
}URLG_Param_Group_t;

/*!
 * @brief
 * mapping table for param_id and enumvalues associated with it.
 */
typedef struct _PPSC_Param_Enum_Value_Mapping_t
{
    PPSC_API_REQUEST_PARAM_TYPE     req_param_id;                  /*!< @brief filter Param ID*/
    uint32_t                        num_props;                 /*!< @brief num of valid props in the array below */
    struct
    {
        uint32_t enum_value;               /*!< @brief the bit map value */
        char  *pre_str;                     /*!< @brief the string assoicated with the bit map value */
    }mapping[PPSC_MAX_ENUM_VALUES];
}PPSC_Param_Enum_Value_Mapping_t;

/*!
 * @brief
 * mapping table for param_id and bitmap values associated with it.
 */
typedef struct _PPSC_Param_BitMap_Value_Mapping_t
{
    PPSC_API_REQUEST_PARAM_TYPE    req_param_id;                    /*!< @brief Param ID.*/
    struct
    {
        uint32_t bit_map_value;               /*!< @brief the bit map value */
        char  *pre_str;                       /*!< @brief the string assoicated with the bit map value */
    }mapping[PPSC_URLG_MAX_BITFIELD_VALS];
}PPSC_Param_BitMap_Value_Mapping_t;

/*!
 * @brief
 * Config info mapping of PPSC params.
 */
typedef struct _PPSC_Param_Config_Info_Mapping_t
{
    PPSC_API_REQUEST_TYPE   req_type;
    uint32_t                num_uri_params;
    uint32_t                uri_param_id[PPSC_MAX_CONFIG_INFO_URI];
    uint32_t                num_opt_params;
    uint32_t                opt_param_id[PPSC_MAX_CONFIG_INFO_OPT];
}PPSC_Param_Config_Info_Mapping_t;

/*!
 * @brief
 * mapping table for Dependent filters.
 */
typedef struct _PPSC_Param_Dependent_Filter_Mapping
{
    PPSC_API_REQUEST_PARAM_TYPE     req_param_id;                    /*!< @brief Param ID.*/
    PPSC_Filter_Param_Type_t        type;                            /*!< @brief Datatype of the filter param */
    PPSC_API_REQUEST_PARAM_TYPE     dependent_req_param_id;          /*!< @brief dependent Param ID.*/
    PPSC_Filter_Dependency_Type_t   dependency_type;                 /*!< @brief dependency type*/
    PPSC_Filter_Dependency_Level_t  dependency_level;                /*!< @brief dependency level*/
    char                            *pre_str;                        /*!< @brief the string to be appended before value*/
}PPSC_Param_Dependent_Filter_Mapping;

/*******************************************************************************
 *  Function Name : PPSC_Urlg_Get_OptionaParamInfo
 *  Description   : This function will return optional parameter configuration
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : optional parameter configuration
 ******************************************************************************/
PPSC_Request_Param_Config_t* PPSC_Urlg_Get_OptionaParamInfo(void);

/*******************************************************************************
 *  Function Name : PPSC_Urlg_Get_RequestConfigInfo
 *  Description   : This function will return request parameter configuration
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : request parameter configuration
 ******************************************************************************/
PPSC_Urlg_Request_Config_t* PPSC_Urlg_Get_RequestConfigInfo(void);

/*******************************************************************************
 *  Function Name : PPSC_Urlg_Get_FilterEnumValueMapping
 *  Description   : This function will return enum value mapping
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : enum value mapping
 ******************************************************************************/
PPSC_Param_Enum_Value_Mapping_t* PPSC_Urlg_Get_FilterEnumValueMapping(void);

/*******************************************************************************
 *  Function Name : PPSC_Urlg_Get_FilterBitValueMapping
 *  Description   : This function will return bit field mapping
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : bit field mapping
 ******************************************************************************/
PPSC_Param_BitMap_Value_Mapping_t* PPSC_Urlg_Get_FilterBitValueMapping(void);

/*******************************************************************************
 *  Function Name : PPSC_Urlg_Get_SortParamInfo
 *  Description   : This function will return sort parameter configuration
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : sort parameter configuration
 ******************************************************************************/
PPSC_Request_Param_Config_t* PPSC_Urlg_Get_SortParamInfo(void);

/*******************************************************************************
 *  Function Name : PPSC_Urlg_Get_ConfigInfoMapping
 *  Description   : This function will return config params info mapping
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : config info mapping
 ******************************************************************************/
PPSC_Param_Config_Info_Mapping_t* PPSC_Urlg_Get_ConfigInfoMapping(void);

/*******************************************************************************
 *  Function Name : PPSC_Urlg_Get_DependentFilterMapping
 *  Description   : This function will return dependent filter mapping
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : dependent filter mapping
 ******************************************************************************/
PPSC_Param_Dependent_Filter_Mapping* PPSC_Urlg_Get_DependentFilterMapping(void);
#endif

