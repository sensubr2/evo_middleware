/*****************************************************************************
*  Copyright (c) 2012       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA CMDC PLUGIN
*  Task/Module Name    : Configuration
*  File Name           : gsa_cmdc_plugin_cfg.h
*  Author              : Dilip K
*  Originated          : 21/02/2012
*
*  Description         : Configurations for GSA CMDC Plugin Component.
*
******************************************************************************/
#ifndef _GSA_CMDC_PLUGIN_CFG_H_
#define _GSA_CMDC_PLUGIN_CFG_H_


#define GSA_CMDC_PLUGIN_CONFIG_FILE              "gsa_cmdc_plugin.cfg"


/*!
 * Configuration Types used in plugin config files
 */
#define GSA_CMDC_PLUGIN_CONFIG                                      ("GCPL_CONFIG")
#define GSA_CMDC_PLUGIN_THUMBNAIL_URL_TYPE                          ("GCPL_THUMBNAIL_URL_TYPE")
#define GSA_CMDC_PLUGIN_SOURCES_SUPPORTED                           ("SOURCES_SUPPORTED")
#define GSA_CMDC_PLUGIN_SEARCH_PREFIX_MATCH_TYPE                    ("GCPL_SEARCH_PREFIX_MATCH_TYPE")
#define GSA_CMDC_PLUGIN_GROUP_EXPANSION_QUERY_TYPE                  ("GCPL_GROUP_EXPANSION_QUERY_TYPE")
#define GSA_CMDC_PLUGIN_CLASSIFICATION_ID_USAGE                     ("GCPL_CLASSIFICATION_ID_USAGE")
#define GSA_CMDC_PLUGIN_SORT_TYPE_FOR_SORT_FIELD_RESULT_NAME        ("GCPL_SORT_TYPE_FOR_SORT_FIELD_RESULT_NAME")
#define GSA_CMDC_PLUGIN_HEP_HISTORY_ASSET_TITLE_FIELD               ("GCPL_HEP_HISTORY_ASSET_TITLE_FIELD")
#define GSA_CMDC_PLUGIN_RESULT_SYNOPSIS_TYPE                        ("GCPL_RESULT_SYNOPSIS_TYPE")

/*!
 * GSA CMDC Plugin Config types
 */
typedef enum _GSA_CMDC_PLUGIN_CONFIG_TYPE_
{
    GSA_CMDC_PLUGIN_CONFIG_TYPE_UNDEF,                      /* Undefined config type */
    GSA_CMDC_PLUGIN_CONFIG_TYPE_TN_URL_TYPE,                /* Config type for Thumbnail url type */
    GSA_CMDC_PLUGIN_CONFIG_TYPE_SRC_SUPPORTED,              /* Config type for Sources supported */
    GSA_CMDC_PLUGIN_CONFIG_TYPE_SEARCH_PREFIX_MATCH_TYPE,   /* Config type for search prefix match type */
    GSA_CMDC_PLUGIN_CONFIG_TYPE_GROUP_EXP_QUERY_TYPE,       /* Config type for query to be used in group expansion */
    GSA_CMDC_PLUGIN_CONFIG_CLASSIFICATION_ID_USAGE_TYPE,    /* Specifies classification id usage type(SORT/FILTER)*/	
    GSA_CMDC_PLUGIN_CONFIG_SORT_TYPE_FOR_RESULT_NAME,       /* sort type for result name sort field */
    GSA_CMDC_PLUGIN_CONFIG_HEP_HISTORY_ASSET_TITLE_FIELD,   /* HEP history field information where asset title can be found */ 
    GSA_CMDC_PLUGIN_CONFIG_RESULT_SYNOPSIS_TYPE,            /* Config type for mapping synopsis to result */
    /* Add New types before last value */
    GSA_CMDC_PLUGIN_CONFIG_TYPE_LAST_VALUE                /* Last value of config types */
}GSA_CMDC_PLUGIN_CONFIG_TYPE;


/*!
 * GSA CMDC Plugin group expansion query types
 */
typedef enum _GCPL_GROUP_EXP_QUERY_TYPE_
{
    GCPL_GROUP_EXP_TYPE_CONTENT_GROUP_MEMBER = 0U,    /* content group member query */
    GCPL_GROUP_EXP_TYPE_CONTENT_LIST                  /* content list query */
}GCPL_GROUP_EXP_QUERY_TYPE;


/*!
 * GSA CMDC Plugin classification id usage types
 */

typedef enum _GSA_CMDC_PLUGIN_CLASS_ID_USAGE_TYPE_
{
    GSA_CMDC_PLUGIN_CLASSIFICATION_ID_USAGE_TYPE_UNDEF,     /* Undefined usage type */
    GSA_CMDC_PLUGIN_CLASSIFICATION_ID_USAGE_TYPE_SORT,      /* usage type(SORT)*/
    GSA_CMDC_PLUGIN_CLASSIFICATION_ID_USAGE_TYPE_FILTER,    /* usage type(FILTER)*/ 
    GSA_CMDC_PLUGIN_CLASSIFICATION_ID_USAGE_TYPE_LAST_VALUE /* Last value of usage types */
}GSA_CMDC_PLUGIN_CLASS_ID_USAGE_TYPE;


typedef enum _GCPL_HEP_HISTORY_TITLE_FIELD_
{
    GCPL_HEP_HISTORY_TITLE_FIELD_UNDEF,          /* undefined value */
    GCPL_HEP_HISTORY_TITLE_FIELD_BIILING_RECORD, /* asset name is in billing record */
    GCPL_HEP_HISTORY_TITLE_FIELD_PRODUCT_NAME,   /* asset name is same as product name */
    GCPL_HEP_HISTORY_TITLE_FIELD_ASSET_TITLE     /* asset name is same as asset title */
}GCPL_HEP_HISTORY_TITLE_FIELD;

/*!
 * GSA CMDC Plugin mapping of result synopsis type
 * Now only Long synopsis is supported to expose to upper layer.
 * Need to add support when necessary in GSA_CMDC_Plugin_SetSynopsisParamBagProperty.
 */
typedef enum _GCPL_RESULT_SYNOPSIS_TYPE_
{
    GCPL_RESULT_SYNOPSIS_TYPE_UNDEF,                    /* undefined value */
    GCPL_RESULT_SYNOPSIS_TYPE_SYNOPSIS        = 0x01,   /* map result synopsis with CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS */
    GCPL_RESULT_SYNOPSIS_TYPE_SHORT_SYNOPSIS  = 0x02,   /* map result synopsis with CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS */
    GCPL_RESULT_SYNOPSIS_TYPE_LONG_SYNOPSIS   = 0x04    /* map result synopsis with CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS */
}GCPL_RESULT_SYNOPSIS_TYPE;

/* This is used to get complete plugin config info */
typedef struct GSA_CMDC_PLUGIN_COMPLETE_CFG_INFO
{
    uint32_t thumbnail_url_type;                         /* Thumbnail url type defined by CMDC_API_PB_MEDIA_TYPE_ */
    GSA_SEARCH_SOURCE_MASK sources_supported;            /* Sources supported */
    uint32_t prefix_match_type;                          /* Search prefix match type configured by the application */
    GCPL_GROUP_EXP_QUERY_TYPE group_exp_query_type;      /* Query to be used while expanding group content */
    uint32_t class_id_usage_type;                        /* Specifies classification id usage type(SORT/FILTER)*/
    uint32_t sort_type_for_result_name;                  /* Specifies sort type(alpha/title) to be used for sort field:result_name */
    uint32_t hep_history_title_field;                    /* one of the value from GCPL_HEP_HISTORY_TITLE_FIELD */
    GCPL_RESULT_SYNOPSIS_TYPE  synopsis_type;            /* GSA CMDC Plugin mapping of result synopsis type */
    /* Add New parameters at the end */
}GSA_CMDC_PLUGIN_COMPLETE_CFG_INFO;


/* This is used to get particular config info required
   based on configuration type. */
typedef union GSA_CMDC_PLUGIN_CFG_INFO
{
    uint32_t thumbnail_url_type;                            /* Thumbnail url type defined by CMDC_API_PB_MEDIA_TYPE_ */
    GSA_SEARCH_SOURCE_MASK sources_supported;               /* Sources supported */
    uint32_t prefix_match_type;                             /* Search prefix match type configured by the application */
    GCPL_GROUP_EXP_QUERY_TYPE group_exp_query_type;         /* Query to be used while expanding group content */
    uint32_t class_id_usage_type;                           /* Specifies classification id usage type(SORT/FILTER)*/
    uint32_t sort_type_for_result_name;                     /* Specifies sort type(alpha/title) to be used for sort field:result_name */
    uint32_t hep_history_title_field;                       /* one of the value from GCPL_HEP_HISTORY_TITLE_FIELD */
    GCPL_RESULT_SYNOPSIS_TYPE  synopsis_type;               /* GSA CMDC Plugin mapping of result synopsis type */
    /* Add New parameters at the end */
}GSA_CMDC_PLUGIN_CFG_INFO;


/******************************************************************************
 *  Function Name : GSA_CMDC_Plugin_ReadConfigValues
 *****************************************************************************/
 /*!
 *  \brief         This function reads plugin generic config from config file
 *                 and supdates the configuration parameters of GSA CMDC Plugin.
 *
 *  \param[in]     void
 *  \param[out]    void
 *
 *****************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_ReadConfigValues(void);

/******************************************************************************
 *  Function Name : GSA_CMDC_Plugin_RetrieveCfgInfoByType
 *****************************************************************************/
 /*!
 *  \brief         This function returns config information requested using
 *                 config type.
 *
 *  \param[in]     config_type - configuration type to be retrieved.
 *  \param[out]    cfg_info- Reference to config info to be updated.
 *  \return        GSA_CMDC_PLUGIN_INT_STATUS
 *
 *****************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_RetrieveCfgInfoByType(GSA_CMDC_PLUGIN_CONFIG_TYPE config_type,
                                                 GSA_CMDC_PLUGIN_CFG_INFO *cfg_info);

/******************************************************************************
 *  Function Name : GSA_CMDC_Plugin_RetrvCompleteCfgInfo

 *****************************************************************************/
 /*!
 *  \brief         This function returns complete configuration information
 *                 of plugins
 *
 *  \param[out]    cfg_info - Reference to complete info structure
 *  \return        GSA_CMDC_PLUGIN_INT_STATUS
 *
 *****************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_RetrvCompleteCfgInfo(GSA_CMDC_PLUGIN_COMPLETE_CFG_INFO *cfg_info);

/******************************************************************************
 *  Function Name : GSA_CMDC_Plugin_SetClassIdUsageType

 *****************************************************************************/
 /*!
 *  \brief         This function sets the new user configuration(classification id usage type alone, added only for Unit Testing).
 *                 
 *
 *  \param[out]    cfg_info - Reference to update info structure
 *  \return        GSA_CMDC_PLUGIN_INT_STATUS
 *
 *****************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetClassIdUsageType(const GSA_CMDC_PLUGIN_COMPLETE_CFG_INFO *cfg_info);

#endif /* _GSA_CMDC_PLUGIN_CFG_H_ */

