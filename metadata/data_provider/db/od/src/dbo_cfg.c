/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_cfg.c
 *  \brief On Demand Database Manager module.
 *
 *  Interfaces to DBO, it's Plugins(CMDC-Plugin, PVR-Plugin) and Data-Provider
 *  for reading the configurations present in DBO_CONFIG_FILE config file.
 *
 *  \author Nagarjuna Emani
 *  \see dbo_cfg.h
 *
 */
/**
 * include files
 */
/* ANSI includes */
#include "type.h"
#include "system_common.h"
#include "ucos.h"
#include "xtvtypes.h"

/* API40 Includes */
#include "apitype.h"
#include "memcfg.h"
#include "locator.h"
#include "apidbm.h"
#include "apixdbg.h"
#include "apicdb.h"
#include "apisienq.h"

#include "gsa.h"
#include "gs_common.h"
#include "diag_log.h"
#include "content_util.h"

#include "sqlite3.h"
#include "cdbconfig.h"
#include "cdbcomn.h"


/* CMCF includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "diag_log.h"
/* API includes */
#include "cmdc_api_pb.h"
/* Internal includes */
#include "dp_api.h"
#include "dp_db_planner.h"
#include "dbo_plugin_if.h"
#include "dbo_search.h"
#include "dbo_cfg.h"
#include "dbo_log.h"


/**
 * define variables
 */
#define DBO_PLUGIN_CMDC_DEFAULT_MAX_RECOMMENDATIONS     (40U)
#define DBO_PLUGIN_PPVR_PPVR_MAX_CONFIG_STRING_LEN      (64U)

#define DBO_PLUGIN_CMDC_CONFIG_SECTION              ("DBO_PLUGIN_CMDC_CONFIG")
#define DBO_PLUGIN_CMDC_THUMBNAIL_URL_TYPE          ("THUMBNAIL_URL_TYPE")
#define DBO_PLUGIN_CMDC_SOURCES_SUPPORTED           ("SOURCES_SUPPORTED")
#define DBO_PLUGIN_CMDC_GROUP_EXPANSION_QUERY_TYPE  ("GROUP_EXPANSION_QUERY_TYPE")
#define DBO_PLUGIN_CMDC_MAX_NUM_OF_RECOMMENDATIONS  ("MAX_NUM_OF_RECOMMENDATIONS")
#define DBO_PLUGIN_CMDC_CACHE_PAGE_SIZE             ("CACHE_PAGE_SIZE")

#define DBO_PLUGIN_PPVR_CONFIG_SECTION                ("DBO_PLUGIN_PPVR_CONFIG")
#define DBO_PLUGIN_PPVR_INDIVIDUAL_GROUP_ELEM_COLLAPSE  ("INDIVIDUAL_GROUP_ELEM_COLLAPSE")
#define DBO_PLUGIN_PPVR_VOD_CHANNEL_NAME                ("VOD_CHANNEL_NAME")
#define DBO_PLUGIN_PPVR_BTO_CHANNEL_NAME                ("BTO_CHANNEL_NAME")

#define DBO_PLUGIN_PPS_CONFIG_SECTION              ("DBO_PLUGIN_PPS_CONFIG")
#define DBO_PLUGIN_PPS_CACHE_PAGE_SIZE             ("CACHE_PAGE_SIZE")
#define DBO_PLUGIN_PPS_CATALOG_ITEM_TYPES          ("CATALOG_ITEM_TYPES")

#define GSA_SEARCH_SOURCE_MASK_CONFIG_SECTION        ("GSA_SEARCH_SOURCE_MASK_CONFIG_SECTION")
#define GSA_SEARCH_SOURCE_MASK_CONFIG                ("gsa_search_source_mask_config")

static uint32_t f_gsa_search_source_mask = GSA_SEARCH_SOURCE_ALL;
/**
 * static function prototypes
 */
static void ReadDBOPluginCMDCThumbnailURLType(SYSTEMCONFIG_HANDLE   cfg_file_hndl);
static void ReadDBOPluginCMDCSourcesSupported(SYSTEMCONFIG_HANDLE   cfg_file_hndl);
static void ReadDBOPluginCMDCGroupExpansionQueryType(
                                            SYSTEMCONFIG_HANDLE cfg_file_hndl
                                            );
static void ReadDBOPluginCMDCMaxNumOfRecommendations(
                                            SYSTEMCONFIG_HANDLE cfg_file_hndl
                                            );
static void ReadDBOPluginCMDCCachePageSize(SYSTEMCONFIG_HANDLE  cfg_file_hndl);
static void ReadDBOPluginCMDCConfigValues(SYSTEMCONFIG_HANDLE   cfg_file_hndl);
static void ReadDBOPluginPPVRIndividualGroupElemCollapse(SYSTEMCONFIG_HANDLE  cfg_file_hndl);

static void ReadDBOPluginPPVRConfigValues(SYSTEMCONFIG_HANDLE   cfg_file_hndl);
#ifdef ENABLE_NPVR_SUPPORT
static void ReadDBOPluginPPSCachePageSize(SYSTEMCONFIG_HANDLE  cfg_file_hndl);
static SYSTEM_STATUS ReadDBOPluginPPSCatalogItemTypes(SYSTEMCONFIG_HANDLE  cfg_file_hndl);
static SYSTEM_STATUS ReadDBOPluginPPSConfigValues(SYSTEMCONFIG_HANDLE   cfg_file_hndl);
#endif /* ENABLE_NPVR_SUPPORT */

/**
 * global variables
 */
uint32_t dbo_plugin_cmdc_thumbnail_url_type = CMDC_API_PB_MEDIA_TYPE_UNDEF;
DBO_CONTENT_TYPE dbo_plugin_cmdc_sources_supported = DBO_CONTENT_TYPE_UNDEF;
CMDC_API_Retrieval_Type_t dbo_plugin_cmdc_group_expansion_query = CMDC_API_RETRIEVAL_TYPE_UNDEF;
uint32_t dbo_plugin_cmdc_max_num_of_recommendations = 0U;
uint32_t dbo_plugin_cmdc_cache_page_size = 0U;
bool dbo_plugin_ppvr_individual_group_elem_collapse = false;
#ifdef ENABLE_NPVR_SUPPORT
uint32_t dbo_plugin_pps_cache_page_size = 0U;
uint32_t dbo_plugin_pps_catalog_item_types = 0U;
#endif /* ENABLE_NPVR_SUPPORT */
UBYTE dbo_plugin_ppvr_BTO_channel_name[DBO_PLUGIN_PPVR_PPVR_MAX_CONFIG_STRING_LEN];
UBYTE dbo_plugin_ppvr_VOD_channel_name[DBO_PLUGIN_PPVR_PPVR_MAX_CONFIG_STRING_LEN];

/**
 * function implementations
 */
/*******************************************************************************
 *
 *  Function Name : ReadDBOPluginCMDCThumbnailURLType
 *  Description   : This function reads type of image to be selected as thumbnail.
 *                  In the server content might have different image media associated
 *                  (thumbnail, poster, box-cover etc.), but based on project requirement
 *                  EPG needs to show only poster or thumbnail etc. Based on this
 *                  configuration value CMDC-Plugin filters out required media.
 *
 *  Note          : When this configuration is not present, 'Thumbnail' is
 *                  choosen as default media type. This is not a mandatory param.
 *
 *  Parameters    : [in]cfg_file_hndl - file handle for the config.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ReadDBOPluginCMDCThumbnailURLType(SYSTEMCONFIG_HANDLE   cfg_file_hndl)
{
    SYSTEM_STATUS   sysconfig_status = SYSTEMCONFIG_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    sysconfig_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_hndl,
                                                    DBO_PLUGIN_CMDC_CONFIG_SECTION,
                                                    DBO_PLUGIN_CMDC_THUMBNAIL_URL_TYPE,
                                                    &dbo_plugin_cmdc_thumbnail_url_type
                                                   );
    if(SYSTEMCONFIG_STATUS_OK != sysconfig_status)
    {
        dbo_plugin_cmdc_thumbnail_url_type = CMDC_API_PB_MEDIA_TYPE_THUMBNAIL;
        DBO_LOG_WARN(("Unable to get %s config param, proceeding with "
                      "default value = %d (thumbnail)",
                      DBO_PLUGIN_CMDC_THUMBNAIL_URL_TYPE,
                      dbo_plugin_cmdc_thumbnail_url_type));
    }
    else
    {
        DBO_LOG_INFO1(("%s config param value = %d",
                       DBO_PLUGIN_CMDC_THUMBNAIL_URL_TYPE,
                       dbo_plugin_cmdc_thumbnail_url_type));
    }

    DBO_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : ReadDBOPluginCMDCSourcesSupported
 *  Description   : This function reads the configurations about sources supported
 *                  by CMDC-Plugin. Though CMDC supports LTV, VOD and GROUP content
 *                  some projects want the support for only VOD and GROUP from CMDC.
 *                  To support these projects this configuration is introduced.
 *
 *  Note          : When this configuration is not present, CMDC will be selected
 *                  for all sources(LTV, VOD and GROUP). This is not mandatory param.
 *
 *  Parameters    : [in]cfg_file_hndl - file handle for the config.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ReadDBOPluginCMDCSourcesSupported(SYSTEMCONFIG_HANDLE   cfg_file_hndl)
{
    SYSTEM_STATUS   sysconfig_status = SYSTEMCONFIG_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    sysconfig_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_hndl,
                                                    DBO_PLUGIN_CMDC_CONFIG_SECTION,
                                                    DBO_PLUGIN_CMDC_SOURCES_SUPPORTED,
                                                    &dbo_plugin_cmdc_sources_supported
                                                   );
    if(SYSTEMCONFIG_STATUS_OK != sysconfig_status)
    {
        dbo_plugin_cmdc_sources_supported = (DBO_CONTENT_TYPE_CMDC_LTV |
                                             DBO_CONTENT_TYPE_CMDC_VOD |
                                             DBO_CONTENT_TYPE_CMDC_GROUP
                                            );
        DBO_LOG_WARN(("Unable to get %s config param, proceeding with "
                      "default value = %d (LTV, VOD, and GROUP)",
                      DBO_PLUGIN_CMDC_SOURCES_SUPPORTED,
                      dbo_plugin_cmdc_sources_supported));
    }
    else
    {
        DBO_LOG_INFO1(("%s config param value = %d",
                       DBO_PLUGIN_CMDC_SOURCES_SUPPORTED,
                       dbo_plugin_cmdc_sources_supported));
    }

    DBO_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : ReadDBOPluginCMDCGroupExpansionQueryType
 *  Description   : This function reads the type of CMDC query to be used for
 *                  expanding a group content (listing child assets under group).
 *                  CMDC server supports group expansion through 2 queries.
 *                  1.Content-group-member query, which is legacy query and is
 *                  deprecated now. In this query child assets are ALWAYS sorted
 *                  by group-order-number of the content, meaning sort is fixed
 *                  no other sort can be specified. Projects that are on older
 *                  versions of CMDC server or does not in need of different sort
 *                  can use this query.
 *                  2.Content-list query, enhanced to support group expansion
 *                  with different sort options for listing child assets. This
 *                  sort is supported in latest versions of CMDC HE.
 *
 *  Note          : When this configuration is not present, content-group-member
 *                  query is selected as default. This is not mandatory param.
 *
 *  Parameters    : [in]cfg_file_hndl - file handle for the config.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ReadDBOPluginCMDCGroupExpansionQueryType(
                                            SYSTEMCONFIG_HANDLE cfg_file_hndl
                                            )
{
    SYSTEM_STATUS   sysconfig_status = SYSTEMCONFIG_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    sysconfig_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_hndl,
                                                    DBO_PLUGIN_CMDC_CONFIG_SECTION,
                                                    DBO_PLUGIN_CMDC_GROUP_EXPANSION_QUERY_TYPE,
                                                    &dbo_plugin_cmdc_group_expansion_query
                                                   );
    if(SYSTEMCONFIG_STATUS_OK != sysconfig_status)
    {
        dbo_plugin_cmdc_group_expansion_query = CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER;
        DBO_LOG_WARN(("Unable to get %s config param, proceeding with "
                      "default value = %d (content-group-member-query)",
                      DBO_PLUGIN_CMDC_GROUP_EXPANSION_QUERY_TYPE,
                      dbo_plugin_cmdc_group_expansion_query));
    }
    else
    {
        DBO_LOG_INFO1(("%s config param value = %d",
                       DBO_PLUGIN_CMDC_GROUP_EXPANSION_QUERY_TYPE,
                       dbo_plugin_cmdc_group_expansion_query));
    }

    DBO_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : ReadDBOPluginCMDCMaxNumOfRecommendations
 *  Description   : This function reads the configuration about maximum number
 *                  of recommendations to be fetched from CMDC. Unlike search
 *                  requests CMDC doesn't support pagination for recommendations.
 *                  So STB needs to fetch required number of recommendations in
 *                  a single query.
 *
 *  Note          : When this configuration is not present, default value is
 *                  choosen as DBO_PLUGIN_CMDC_DEFAULT_MAX_RECOMMENDATIONS.
 *                  This is not mandatory param.
 *
 *  Parameters    : [in]cfg_file_hndl - file handle for the config.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ReadDBOPluginCMDCMaxNumOfRecommendations(
                                            SYSTEMCONFIG_HANDLE cfg_file_hndl
                                            )
{
    SYSTEM_STATUS   sysconfig_status = SYSTEMCONFIG_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    sysconfig_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_hndl,
                                                    DBO_PLUGIN_CMDC_CONFIG_SECTION,
                                                    DBO_PLUGIN_CMDC_MAX_NUM_OF_RECOMMENDATIONS,
                                                    &dbo_plugin_cmdc_max_num_of_recommendations
                                                   );
    if(SYSTEMCONFIG_STATUS_OK != sysconfig_status)
    {
        dbo_plugin_cmdc_max_num_of_recommendations = DBO_PLUGIN_CMDC_DEFAULT_MAX_RECOMMENDATIONS;
        DBO_LOG_WARN(("Unable to get %s config param, proceeding with "
                      "default number of recommendations = %d",
                      DBO_PLUGIN_CMDC_MAX_NUM_OF_RECOMMENDATIONS,
                      dbo_plugin_cmdc_max_num_of_recommendations));
    }
    else
    {
        DBO_LOG_INFO1(("%s config param value = %d",
                       DBO_PLUGIN_CMDC_MAX_NUM_OF_RECOMMENDATIONS,
                       dbo_plugin_cmdc_max_num_of_recommendations));
    }

    DBO_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : ReadDBOPluginCMDCCachePageSize
 *  Description   : This function reads the configuration about maximum number
 *                  of contents to be retained in CMDC-Plugin cache and maxinum
 *                  number of contents to be fetched from server in single-go.
 *                  When caching is disabled, plugin requests/retains no more
 *                  than number of contents requested by EPG. With caching
 *                  enabled plugin will fetch some contents extra (based on
 *                  cache size configured), so that further EPG requestes can
 *                  be served from cache thus avoiding round-trip to server.
 *
 *  Note          : When this configuration is not present, or a value of 0 means
 *                  no caching to be enabled in plugin.
 *                  This is not mandatory param.
 *
 *  Parameters    : [in]cfg_file_hndl - file handle for the config.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ReadDBOPluginCMDCCachePageSize(SYSTEMCONFIG_HANDLE  cfg_file_hndl)
{
    SYSTEM_STATUS   sysconfig_status = SYSTEMCONFIG_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    sysconfig_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_hndl,
                                                    DBO_PLUGIN_CMDC_CONFIG_SECTION,
                                                    DBO_PLUGIN_CMDC_CACHE_PAGE_SIZE,
                                                    &dbo_plugin_cmdc_cache_page_size
                                                   );
    if(SYSTEMCONFIG_STATUS_OK != sysconfig_status)
    {
        DBO_LOG_WARN(("Unable to get %s config param, proceeding with "
                      "no caching",
                      DBO_PLUGIN_CMDC_CACHE_PAGE_SIZE));
    }
    else
    {
        DBO_LOG_INFO1(("%s config param value = %d",
                       DBO_PLUGIN_CMDC_CACHE_PAGE_SIZE,
                       dbo_plugin_cmdc_cache_page_size));
    }

    DBO_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : ReadDBOPluginCMDCConfigValues
 *  Description   : This function reads CMDC-Plugin related config values from
 *                  DBO_PLUGIN_CMDC_CONFIG_SECTION section of DBO_CONFIG_FILE
 *                  config file.
 *
 *  Note          : At present there are no mandatory configuration parameters.
 *                  So when there is a missing configuration, based on the
 *                  configuration param, a default value is being assigned.
 *
 *  Parameters    : [in]cfg_file_hndl - file handle for the config.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ReadDBOPluginCMDCConfigValues(SYSTEMCONFIG_HANDLE   cfg_file_hndl)
{
    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    ReadDBOPluginCMDCThumbnailURLType(cfg_file_hndl);
    ReadDBOPluginCMDCSourcesSupported(cfg_file_hndl);
    ReadDBOPluginCMDCGroupExpansionQueryType(cfg_file_hndl);
    ReadDBOPluginCMDCMaxNumOfRecommendations(cfg_file_hndl);
    ReadDBOPluginCMDCCachePageSize(cfg_file_hndl);

    DBO_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *
 *  Function Name : ReadDBOPluginPPVRIndividualGroupElemCollapse
 *  Description   : This function reads the configuration about collapsing individual group asset
 *  Note          : When this configuration is not present, or a value of false means
 *                  no collapsing of individual group asset.
 *  Parameters    : [in]cfg_file_hndl - file handle for the config.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ReadDBOPluginPPVRIndividualGroupElemCollapse(SYSTEMCONFIG_HANDLE cfg_file_hndl)
{
    SYSTEM_STATUS   sysconfig_status = SYSTEMCONFIG_STATUS_NOT_OK;
    uint32_t string_length = DBO_PLUGIN_PPVR_PPVR_MAX_CONFIG_STRING_LEN;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    sysconfig_status = SYSTEMCONFIG_GetBooleanValue(cfg_file_hndl,
                                                    DBO_PLUGIN_PPVR_CONFIG_SECTION,
                                                    DBO_PLUGIN_PPVR_INDIVIDUAL_GROUP_ELEM_COLLAPSE,
                                                    &dbo_plugin_ppvr_individual_group_elem_collapse
                                                   );

    if(SYSTEMCONFIG_STATUS_OK != sysconfig_status)
    {
        dbo_plugin_ppvr_individual_group_elem_collapse = false;
        DBO_LOG_WARN(("Unable to get %s config param, proceeding with "
                      "default value = %d",
                      DBO_PLUGIN_PPVR_INDIVIDUAL_GROUP_ELEM_COLLAPSE,
                      dbo_plugin_ppvr_individual_group_elem_collapse));
    }
    else
    {
        DBO_LOG_INFO1(("%s config param value = %d",
                       DBO_PLUGIN_PPVR_INDIVIDUAL_GROUP_ELEM_COLLAPSE,
                       dbo_plugin_ppvr_individual_group_elem_collapse));
    }

    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(
                                                    cfg_file_hndl,
                                                    DBO_PLUGIN_PPVR_CONFIG_SECTION,
                                                    DBO_PLUGIN_PPVR_VOD_CHANNEL_NAME,
                                                    &string_length,
                                                    (char *)&dbo_plugin_ppvr_VOD_channel_name))
    {
        DBO_LOG_INFO1(("Unable to get %s config param, proceeding with ",
                        DBO_PLUGIN_PPVR_VOD_CHANNEL_NAME));
    }

    string_length = DBO_PLUGIN_PPVR_PPVR_MAX_CONFIG_STRING_LEN;

    if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetStringValue(
                                                    cfg_file_hndl,
                                                    DBO_PLUGIN_PPVR_CONFIG_SECTION,
                                                    DBO_PLUGIN_PPVR_BTO_CHANNEL_NAME,
                                                    &string_length,
                                                    (char *)&dbo_plugin_ppvr_BTO_channel_name))
    {
        DBO_LOG_INFO1(("Unable to get %s config param, proceeding with ",
                        DBO_PLUGIN_PPVR_BTO_CHANNEL_NAME));
    }


    DBO_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : ReadDBOPluginPPVRConfigValues
 *  Description   : This function reads PPVR-Plugin related config values from
 *                  DBO_PLUGIN_PPVR_CONFIG_SECTION section of DBO_CONFIG_FILE
 *                  config file.
 *
 *  Note          : At present there are no mandatory configuration parameters.
 *                  So when there is a missing configuration, based on the
 *                  configuration param, a default value is being assigned.
 *
 *  Parameters    : [in]cfg_file_hndl - file handle for the config.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ReadDBOPluginPPVRConfigValues(SYSTEMCONFIG_HANDLE   cfg_file_hndl)
{
    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    ReadDBOPluginPPVRIndividualGroupElemCollapse(cfg_file_hndl);

    DBO_LOG_FN_EXIT(0);
    return;
}

#ifdef ENABLE_NPVR_SUPPORT
/*******************************************************************************
 *
 *  Function Name : ReadDBOPluginPPSCachePageSize
 *  Description   : This function reads the configuration about maximum number
 *                  of contents to be retained in PPS-Plugin cache and maxinum
 *                  number of contents to be fetched from server in single-go.
 *                  When caching is disabled, plugin requests/retains no more
 *                  than number of contents requested by EPG. With caching
 *                  enabled plugin will fetch some contents extra (based on
 *                  cache size configured), so that further EPG requestes can
 *                  be served from cache thus avoiding round-trip to server.
 *
 *  Note          : When this configuration is not present, or a value of 0 means
 *                  no caching to be enabled in plugin.
 *                  This is not mandatory param.
 *
 *  Parameters    : [in]cfg_file_hndl - file handle for the config.
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
static void ReadDBOPluginPPSCachePageSize(SYSTEMCONFIG_HANDLE  cfg_file_hndl)
{
    SYSTEM_STATUS   sysconfig_status = SYSTEMCONFIG_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    sysconfig_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_hndl,
                                                    DBO_PLUGIN_PPS_CONFIG_SECTION,
                                                    DBO_PLUGIN_PPS_CACHE_PAGE_SIZE,
                                                    &dbo_plugin_pps_cache_page_size
                                                   );
    if(SYSTEMCONFIG_STATUS_OK != sysconfig_status)
    {
        DBO_LOG_WARN(("Unable to get %s config param, proceeding with "
                      "no caching",
                      DBO_PLUGIN_PPS_CACHE_PAGE_SIZE));
    }
    else
    {
        DBO_LOG_INFO1(("%s config param value = %d",
                       DBO_PLUGIN_PPS_CACHE_PAGE_SIZE,
                       dbo_plugin_pps_cache_page_size));
    }

    DBO_LOG_FN_EXIT(0);
    return;
}

/*******************************************************************************
 *
 *  Function Name : ReadDBOPluginPPSCatalogItemTypes
 *  Description   : This function reads the configuration about supported
 *                  PPS catalog item types defined in PPSC_API_CATALOG_ITEM_TYPE.
 *
 *  Note          : When this configuration is not present, or a value of 0 means
 *                  no catalog item types are supported.
 *                  This is mandatory param.
 *
 *  Parameters    : [in]cfg_file_hndl - file handle for the config.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when succesfully read the configurations.
 *                  DP_API_STATUS_NOT_OK - when unable to read from config file.
 *
 ******************************************************************************/
static SYSTEM_STATUS ReadDBOPluginPPSCatalogItemTypes(SYSTEMCONFIG_HANDLE  cfg_file_hndl)
{
    SYSTEM_STATUS   sysconfig_status = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEM_STATUS   ret_status = DP_API_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    sysconfig_status = SYSTEMCONFIG_GetIntegerValue(cfg_file_hndl,
                                                    DBO_PLUGIN_PPS_CONFIG_SECTION,
                                                    DBO_PLUGIN_PPS_CATALOG_ITEM_TYPES,
                                                    &dbo_plugin_pps_catalog_item_types
                                                   );
    if(SYSTEMCONFIG_STATUS_OK != sysconfig_status)
    {
        DBO_LOG_FATAL(("Unable to get %s config param"
                      "No catalog item types",
                      DBO_PLUGIN_PPS_CATALOG_ITEM_TYPES));
    }
    else
    {
        DBO_LOG_INFO1(("%s config param value = %d",
                       DBO_PLUGIN_PPS_CATALOG_ITEM_TYPES,
                       dbo_plugin_pps_catalog_item_types));
        ret_status = DP_API_STATUS_OK;
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : ReadDBOPluginPPSConfigValues
 *  Description   : This function reads PPSC-Plugin related config values from
 *                  DBO_PLUGIN_PPS_CONFIG_SECTION section of DBO_CONFIG_FILE
 *                  config file.
 *
 *  Note          : At present there are no mandatory configuration parameters.
 *                  So when there is a missing configuration, based on the
 *                  configuration param, a default value is being assigned.
 *
 *  Parameters    : [in]cfg_file_hndl - file handle for the config.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when succesfully read the configurations.
 *                  DP_API_STATUS_NOT_OK - when unable to read from config file.
 *
 ******************************************************************************/
static SYSTEM_STATUS ReadDBOPluginPPSConfigValues(SYSTEMCONFIG_HANDLE   cfg_file_hndl)
{
    SYSTEM_STATUS     ret_status = DP_API_STATUS_NOT_OK;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    ReadDBOPluginPPSCachePageSize(cfg_file_hndl);
    ret_status = ReadDBOPluginPPSCatalogItemTypes(cfg_file_hndl);

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}
#endif /* ENABLE_NPVR_SUPPORT */

/*******************************************************************************
 *
 *  Function Name : DBO_ReadConfigValues
 *  Description   : This function reads all the necessary configurations required
 *                  for DBO and it's Plugins(CMDC, PVR etc).
 *
 *  Note          : Currently this function is not mandating any mandatory configs.
 *                  It is left upto Plugins to decide upon mandatory params,
 *                  and subsequent actions incase of missing parameters.
 *  Parameters    :
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - when succesfully read the configurations.
 *                  DP_API_STATUS_NOT_OK - when unable to read from config file.
 *
 ******************************************************************************/
SYSTEM_STATUS DBO_ReadConfigValues(void)
{
    SYSTEM_STATUS       ret_status = DP_API_STATUS_NOT_OK;
    SYSTEM_STATUS       sysconfig_status = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE cfg_file_hndl = SYSTEMCONFIG_HANDLE_INVALID;

    DBO_DECLARE_FUNCTION(__FUNCTION__);
    DBO_LOG_FN_ENTRY();

    sysconfig_status = SYSTEMCONFIG_OpenFile(DBO_CONFIG_FILE,
                                             &cfg_file_hndl);
    if(SYSTEMCONFIG_STATUS_OK == sysconfig_status)
    {
        ret_status = DP_API_STATUS_OK;
        /* CMDC-Plugin related */
        ReadDBOPluginCMDCConfigValues(cfg_file_hndl);

        /* PVR-Plugin related */
        ReadDBOPluginPPVRConfigValues(cfg_file_hndl);

        /* PPS plugin */
#ifdef ENABLE_NPVR_SUPPORT
        ret_status = ReadDBOPluginPPSConfigValues(cfg_file_hndl);
#endif /* ENABLE_NPVR_SUPPORT */

        /* read the source mask value from gsa.cfg
         *This mask is formed by bitwise OR of all source types except PURCHASE_HISTORY.[gsa.h]
         *because In OSN project for PURCHASE HISTORY the source type is a constant[HEP]
         */
        if (SYSTEMCONFIG_GetIntegerValue(cfg_file_hndl,
                    (const char *)GSA_SEARCH_SOURCE_MASK_CONFIG_SECTION,
                    (const char *)GSA_SEARCH_SOURCE_MASK_CONFIG,
                    (uint32_t*)&f_gsa_search_source_mask) != SYSTEMCONFIG_STATUS_OK)
        {
             f_gsa_search_source_mask = GSA_SEARCH_SOURCE_ALL;
        }

        /* finally close the file */
        SYSTEMCONFIG_CloseFile(cfg_file_hndl);
        cfg_file_hndl = SYSTEMCONFIG_HANDLE_INVALID;
    }
    else
    {
        DBO_LOG_FATAL(("SYSTEMCONFIG_OpenFile failed, status = 0x%X",
                       sysconfig_status));
    }

    DBO_LOG_FN_EXIT(ret_status);
    return ret_status;
}

uint32_t DBO_ReadAllSourceMask(void)
{
    return (f_gsa_search_source_mask);
}

