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
#ifndef _DBO_CFG_H_
#define _DBO_CFG_H_

/**
 * extern variables
 */
extern uint32_t dbo_plugin_cmdc_thumbnail_url_type;
extern DBO_CONTENT_TYPE dbo_plugin_cmdc_sources_supported;
extern CMDC_API_Retrieval_Type_t dbo_plugin_cmdc_group_expansion_query;
extern uint32_t dbo_plugin_cmdc_max_num_of_recommendations;
extern uint32_t dbo_plugin_cmdc_cache_page_size;
extern bool dbo_plugin_ppvr_individual_group_elem_collapse;
extern UBYTE dbo_plugin_ppvr_BTO_channel_name[];
extern UBYTE dbo_plugin_ppvr_VOD_channel_name[];
#ifdef ENABLE_NPVR_SUPPORT
extern uint32_t dbo_plugin_pps_cache_page_size;
extern uint32_t dbo_plugin_pps_catalog_item_types;
#endif /* ENABLE_NPVR_SUPPORT */


/**
 * define variables
 */
#define DBO_CONFIG_FILE         ("dbo.cfg")
#define DBO_TASK_NAME           ("DBO_TASK")
#define DBO_CMDC_TASK_NAME      ("DBO_CMDC_TASK")
#define DBO_PPS_TASK_NAME       ("DBO_PPS_TASK")
#define DBO_HEP_TASK_NAME       ("DBO_HEP_TASK")

#define DBO_PLUGIN_GET_CMDC_THUMBNAIL_URL_TYPE(void)  ( \
                                                dbo_plugin_cmdc_thumbnail_url_type \
                                               )
#define DBO_PLUGIN_GET_CMDC_SOURCES_SUPPORTED(void)   ( \
                                                dbo_plugin_cmdc_sources_supported \
                                               )
#define DBO_PLUGIN_GET_CMDC_GROUP_EXPANSION_QUERY_TYPE(void)    (\
                                            dbo_plugin_cmdc_group_expansion_query \
                                            )
#define DBO_PLUGIN_GET_CMDC_MAX_NUM_OF_RECOMMENDATIONS(void)    (\
                                    dbo_plugin_cmdc_max_num_of_recommendations \
                                    )
#define DBO_PLUGIN_GET_CMDC_CACHE_PAGE_SIZE(void)   (\
                                            dbo_plugin_cmdc_cache_page_size \
                                            )
#define DBO_PLUGIN_GET_PPVR_INDIVIDUAL_ELEM_COLLAPSE_FLAG(void)   (\
                                            dbo_plugin_ppvr_individual_group_elem_collapse \
                                           )
#ifdef ENABLE_NPVR_SUPPORT
#define DBO_PLUGIN_GET_PPS_CACHE_PAGE_SIZE(void)   (\
                                                dbo_plugin_pps_cache_page_size \
                                                )
#define DBO_PLUGIN_GET_PPS_CATALOG_ITEM_TYPES(void)   (\
                                                    dbo_plugin_pps_catalog_item_types \
                                                    )
#endif /* ENABLE_NPVR_SUPPORT */


/**
 * function prototypes
 */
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
extern SYSTEM_STATUS DBO_ReadConfigValues(void);

extern uint32_t DBO_ReadAllSourceMask(void);
#endif  /* _DBO_CFG_H_ */

