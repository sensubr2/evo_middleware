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
*  File Name           : gsa_cmdc_plugin_cfg.c
*  Author              : Dilip Kumar
*  Originated          : 21/02/2012
*
*  Description         :Configurations for GSA CMDC Plugin.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

/* ANSI includes */
#include <string.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"

/* API Includes */
#include "cmdc_api_pb.h"
#include "gsa.h"
#include "gsa_plugin.h"

/* Internal includes */
#include "gsa_cmdc_plugin_int.h"
#include "gsa_cmdc_plugin_cfg.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

extern DIAG_LOG_uiSegmentId_t g_gsa_cmdc_plugin_diagsegId;

static GSA_CMDC_PLUGIN_COMPLETE_CFG_INFO f_gsa_cmdc_plugin_cfg_info;


/* Static Functions */
static void GSA_CMDC_Plugin_InitialiseConfigValues(void);


/* Function Definitions */
/******************************************************************************
 *  Function Name : GSA_CMDC_Plugin_InitialiseConfigValues
 *****************************************************************************/
 /*!
 *  \brief         This function initialises all params of config to default values.
 *
 *  \param[in]     complete_config - Reference to configuration info
 *
 *****************************************************************************/
static void GSA_CMDC_Plugin_InitialiseConfigValues(void)
{
    /* Initialise all parameters to default values */
    f_gsa_cmdc_plugin_cfg_info.thumbnail_url_type = CMDC_API_PB_MEDIA_TYPE_THUMBNAIL;
    f_gsa_cmdc_plugin_cfg_info.prefix_match_type = CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF;
    f_gsa_cmdc_plugin_cfg_info.group_exp_query_type = GCPL_GROUP_EXP_TYPE_CONTENT_GROUP_MEMBER;
    f_gsa_cmdc_plugin_cfg_info.class_id_usage_type = GSA_CMDC_PLUGIN_CLASSIFICATION_ID_USAGE_TYPE_SORT;
    f_gsa_cmdc_plugin_cfg_info.sort_type_for_result_name = CMDC_API_PB_SORT_TYPE_ALPHA;
    f_gsa_cmdc_plugin_cfg_info.hep_history_title_field = GCPL_HEP_HISTORY_TITLE_FIELD_UNDEF;
}


/******************************************************************************
 *  Function Name : GSA_CMDC_Plugin_ReadConfigValues
 *****************************************************************************/
 /*!
 *  \brief         This function reads plugin generic config from config file
 *                 and supdates the configuration parameters of GSA CMDC Plugin.
 *
 *  \param[in]     void
 *  \param[out]    void
 *  \return        GSA_CMDC_PLUGIN_INT_STATUS
 *
 *****************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_ReadConfigValues(void)
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_OK;
    SYSTEM_STATUS       sys_status = SYSTEMCONFIG_STATUS_OK;
    SYSTEMCONFIG_HANDLE config_handle;
    uint32_t int_value = 0U;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_ReadConfigValues");

    GSA_CMDC_Plugin_InitialiseConfigValues();

    sys_status = SYSTEMCONFIG_OpenFile((char*)GSA_CMDC_PLUGIN_CONFIG_FILE,
                                               &config_handle);

    if (sys_status != SYSTEMCONFIG_STATUS_OK)
    {
        GCPL_DBG_ERROR(("Failed to open config file"));
        status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
    }
    else
    {
        if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                   GSA_CMDC_PLUGIN_CONFIG,
                                                   GSA_CMDC_PLUGIN_THUMBNAIL_URL_TYPE,
                                                   &(f_gsa_cmdc_plugin_cfg_info.thumbnail_url_type)) )
        {
            GCPL_DBG_ERROR(("Failed to get config thumbnail url type"));
        }
        else if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                   GSA_CMDC_PLUGIN_CONFIG,
                                                   GSA_CMDC_PLUGIN_SOURCES_SUPPORTED,
                                                   &(f_gsa_cmdc_plugin_cfg_info.sources_supported)) )
        {
            GCPL_DBG_ERROR(("Failed to get config sources supported"));
        }
        else
        {
            GCPL_DBG_INFO(("Values obtained from config file: Sources supported = 0x%X, thumbnail url type = 0x%X",
                            f_gsa_cmdc_plugin_cfg_info.sources_supported, f_gsa_cmdc_plugin_cfg_info.thumbnail_url_type));
        }

        if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                   GSA_CMDC_PLUGIN_CONFIG,
                                                   GSA_CMDC_PLUGIN_SEARCH_PREFIX_MATCH_TYPE,
                                                   &(f_gsa_cmdc_plugin_cfg_info.prefix_match_type)) )
        {
            GCPL_DBG_INFO(("Failed to get config search prefix match type, so setting it to search prefix match type ANYWORD"));
            f_gsa_cmdc_plugin_cfg_info.prefix_match_type = CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_ANYWORD;
        }
        /* Read classification id usage type */
        if( SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                    GSA_CMDC_PLUGIN_CONFIG,
                                                                    GSA_CMDC_PLUGIN_CLASSIFICATION_ID_USAGE,
                                                                    &(f_gsa_cmdc_plugin_cfg_info.class_id_usage_type)) )
        {
            GCPL_DBG_INFO(("Failed to get config classification_id_usage type, set to default(SORT) "));
            f_gsa_cmdc_plugin_cfg_info.class_id_usage_type = GSA_CMDC_PLUGIN_CLASSIFICATION_ID_USAGE_TYPE_SORT;
        }

        /* get hep history title filed */
        if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                    GSA_CMDC_PLUGIN_CONFIG,
                                                                    GSA_CMDC_PLUGIN_HEP_HISTORY_ASSET_TITLE_FIELD,
                                                                    &(f_gsa_cmdc_plugin_cfg_info.hep_history_title_field)))
        {
            GCPL_DBG_INFO(("Failed to get config hep_history_title_field type, set to default"));
            f_gsa_cmdc_plugin_cfg_info.hep_history_title_field = GCPL_HEP_HISTORY_TITLE_FIELD_BIILING_RECORD;
        }

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                  GSA_CMDC_PLUGIN_CONFIG,
                                                  GSA_CMDC_PLUGIN_GROUP_EXPANSION_QUERY_TYPE,
                                                  &int_value);
        if(SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            GCPL_DBG_INFO(("Failed to get group expansion query type, setting default content-group-member query"));
            int_value = (uint32_t)GCPL_GROUP_EXP_TYPE_CONTENT_GROUP_MEMBER;
        }
        f_gsa_cmdc_plugin_cfg_info.group_exp_query_type = (GCPL_GROUP_EXP_QUERY_TYPE)int_value;

        int_value = 0U;

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                  GSA_CMDC_PLUGIN_CONFIG,
                                                  GSA_CMDC_PLUGIN_SORT_TYPE_FOR_SORT_FIELD_RESULT_NAME,
                                                  &int_value);
        if(SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            GCPL_DBG_INFO(("Failed to get sort criteria for result name sort field, setting default alpha sort criteria"));
            int_value = (uint32_t)CMDC_API_PB_SORT_TYPE_ALPHA;
        }
        f_gsa_cmdc_plugin_cfg_info.sort_type_for_result_name = int_value;

        int_value = 0U;

        sys_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                  GSA_CMDC_PLUGIN_CONFIG,
                                                  GSA_CMDC_PLUGIN_RESULT_SYNOPSIS_TYPE,
                                                  &int_value);
        if(SYSTEMCONFIG_STATUS_OK != sys_status)
        {
            GCPL_DBG_INFO(("Failed to get result synopsis type field, setting default to undef"));
            int_value = (uint32_t)GCPL_RESULT_SYNOPSIS_TYPE_UNDEF;
        }
        f_gsa_cmdc_plugin_cfg_info.synopsis_type = int_value;

        sys_status = SYSTEMCONFIG_CloseFile(config_handle);
        if (sys_status != SYSTEMCONFIG_STATUS_OK)
        {
            GCPL_DBG_ERROR(("Failed to close config file"));
            status = GSA_CMDC_PLUGIN_STATUS_NOT_OK;
        }
    }

    GCPL_DBG_EXIT(status);
    return (status);
}


/******************************************************************************
 *  Function Name : GSA_CMDC_Plugin_RetrieveCfgInfoByType
 *****************************************************************************/
 /*!
 *  \brief         This function returns config information requested using
 *                 config type.
 *
 *  \param[in]     Gconfig_type - configuration type to be
 *                     retrieved
 *  \param[out]    cfg_info- Reference to config info to be updated.
 *  \return        GSA_CMDC_PLUGIN_INT_STATUS
 *
 *****************************************************************************/
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_RetrieveCfgInfoByType(GSA_CMDC_PLUGIN_CONFIG_TYPE config_type,
                                                  GSA_CMDC_PLUGIN_CFG_INFO *cfg_info)
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_RetrieveCfgInfoByType");

    if(NULL != cfg_info)
    {
        status = GSA_CMDC_PLUGIN_STATUS_OK;
        switch(config_type)
        {
            case GSA_CMDC_PLUGIN_CONFIG_TYPE_TN_URL_TYPE:
            {
                cfg_info->thumbnail_url_type = f_gsa_cmdc_plugin_cfg_info.thumbnail_url_type;
            }
            break;

            case GSA_CMDC_PLUGIN_CONFIG_TYPE_SRC_SUPPORTED:
            {
                cfg_info->sources_supported = f_gsa_cmdc_plugin_cfg_info.sources_supported;
            }
            break;

            case GSA_CMDC_PLUGIN_CONFIG_TYPE_SEARCH_PREFIX_MATCH_TYPE:
            {
                cfg_info->prefix_match_type = f_gsa_cmdc_plugin_cfg_info.prefix_match_type;
            }
            break;
            case GSA_CMDC_PLUGIN_CONFIG_CLASSIFICATION_ID_USAGE_TYPE:
            {
                cfg_info->class_id_usage_type = f_gsa_cmdc_plugin_cfg_info.class_id_usage_type;
            }
            break;

            case GSA_CMDC_PLUGIN_CONFIG_TYPE_GROUP_EXP_QUERY_TYPE:
            {
                cfg_info->group_exp_query_type = f_gsa_cmdc_plugin_cfg_info.group_exp_query_type;
            }
            break;

            case GSA_CMDC_PLUGIN_CONFIG_SORT_TYPE_FOR_RESULT_NAME:
            {
                cfg_info->sort_type_for_result_name = f_gsa_cmdc_plugin_cfg_info.sort_type_for_result_name;
            }
            break;

            case GSA_CMDC_PLUGIN_CONFIG_HEP_HISTORY_ASSET_TITLE_FIELD:
            {
                cfg_info->hep_history_title_field = f_gsa_cmdc_plugin_cfg_info.hep_history_title_field;
            }
            break;

            case GSA_CMDC_PLUGIN_CONFIG_RESULT_SYNOPSIS_TYPE:
            {
                cfg_info->synopsis_type = f_gsa_cmdc_plugin_cfg_info.synopsis_type;
            }
            break;

            default:
            {
                status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;
                GCPL_DBG_ERROR(("Invalid Case: %u", config_type));
            }
            break;
        }
    }

    GCPL_DBG_EXIT(status);
    return (status);
}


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
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_RetrvCompleteCfgInfo(GSA_CMDC_PLUGIN_COMPLETE_CFG_INFO *cfg_info)
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_RetrvCompleteCfgInfo");

    if(NULL != cfg_info)
    {
        memcpy(cfg_info, &f_gsa_cmdc_plugin_cfg_info, sizeof(GSA_CMDC_PLUGIN_COMPLETE_CFG_INFO));
        status = GSA_CMDC_PLUGIN_STATUS_OK;
    }

    GCPL_DBG_EXIT(status);
    return (status);
}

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
GSA_CMDC_PLUGIN_INT_STATUS GSA_CMDC_Plugin_SetClassIdUsageType(const GSA_CMDC_PLUGIN_COMPLETE_CFG_INFO *cfg_info)
{
    GSA_CMDC_PLUGIN_INT_STATUS status = GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM;

    GCPL_DBG_ENTER("GSA_CMDC_Plugin_SetClassId");

    if(NULL != cfg_info)
    {
        f_gsa_cmdc_plugin_cfg_info.class_id_usage_type = cfg_info->class_id_usage_type;
        status = GSA_CMDC_PLUGIN_STATUS_OK;
    }

    GCPL_DBG_EXIT(status);

    return (status);

}

