/*******************************************************************************
 *           Copyright (c) 2010       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/
/*! \file dbo_plugin_mgr.c
 *  \brief On Demand Database Manager module.
 *
 *  Plugin manager which handles PVR, CMDC Plugins. Responsible for invoking
 *  search related plugin specific routines.
 *
 *  \author Nagarjuna Emani
 *  \see dbo_search.c, dbo_search.h, gs_common.h, gsa_common.h
 *
 */
#ifndef _DBO_PLUGIN_MGR_H_
#define _DBO_PLUGIN_MGR_H_


/*******************************************************************************
 *
 *  Function Name : DBO_RegisterPlugins
 *  Description   : This function registers various plugins (CMDC, PVR etc) and
 *                  handlers to be invoked by OD Manager during search/auto-complete.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
extern INLINE void DBO_RegisterPlugins(void);

/*******************************************************************************
 *
 *  Function Name : DBO_InitiateCreateSearchRequestToPlugins
 *  Description   : This function initiates create search request to list of
 *                  plugins on which search has to be performed. When first
 *                  invalid plugin_type is encountered it is treated as end of
 *                  plugin list.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to invoke create search request
 *                  to atleast one plugin.
 *                  DP_API_STATUS_NOT_OK - if failed to invoke create search
 *                  request to all plugins.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_InitiateCreateSearchRequestToPlugins(
                                        DBO_SEARCH_REQ_SESSION  *session_info
                                        );

/*******************************************************************************
 *
 *  Function Name :
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_ProcessCreateSearchResponseFromPlugins(
                                            DBO_SEARCH_PLUGIN_INFO  *plugin_info
                                            );

/*******************************************************************************
 *
 *  Function Name : DBO_InitiateStartAutocompleteRequestToPlugins
 *  Description   : This function initiates perform search request to list of
 *                  plugins on which retrieve has to be performed. When first
 *                  invalid plugin_type is encountered it is treated as end of
 *                  plugin list.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters
 *                  [in]start_index - index from which results should be retrieved.
 *                  [in]count - number of results needed from start_index.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to invoke perform search request
 *                  to atleast one plugin.
 *                  DP_API_STATUS_NOT_OK - if failed to invoke perform search
 *                  request to all plugins.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_InitiateStartAutocompleteRequestToPlugins(
                                                DBO_SEARCH_REQ_SESSION  *session_info
                                                );

/*******************************************************************************
 *
 *  Function Name : DBO_InitiateStopAutocompleteRequestToPlugins
 *  Description   : This function initiates perform search request to list of
 *                  plugins on which retrieve has to be performed. When first
 *                  invalid plugin_type is encountered it is treated as end of
 *                  plugin list.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters
 *                  [in]start_index - index from which results should be retrieved.
 *                  [in]count - number of results needed from start_index.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to invoke perform search request
 *                  to atleast one plugin.
 *                  DP_API_STATUS_NOT_OK - if failed to invoke perform search
 *                  request to all plugins.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_InitiateStopAutocompleteRequestToPlugins(
                                                DBO_SEARCH_REQ_SESSION  *session_info
                                                );

/*******************************************************************************
 *
 *  Function Name :
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_ProcessStopAutocompleteResponseFromPlugins(
                                        DBO_SEARCH_PLUGIN_INFO  *plugin_info
                                        );

/*******************************************************************************
 *
 *  Function Name : DBO_InitiatePerformSearchRequestToPlugins
 *  Description   : This function initiates perform search request to list of
 *                  plugins on which retrieve has to be performed. When first
 *                  invalid plugin_type is encountered it is treated as end of
 *                  plugin list.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters
 *                  [in]start_index - index from which results should be retrieved.
 *                  [in]count - number of results needed from start_index.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to invoke perform search request
 *                  to atleast one plugin.
 *                  DP_API_STATUS_NOT_OK - if failed to invoke perform search
 *                  request to all plugins.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_InitiatePerformSearchRequestToPlugins(
                                        DBO_SEARCH_REQ_SESSION  *session_info,
                                        ULONG                   start_index,
                                        ULONG                   count
                                        );

/*******************************************************************************
 *
 *  Function Name :
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_ProcessPerformSearchResponseFromPlugins(
                                        DBO_SEARCH_PLUGIN_INFO  *plugin_info
                                        );

/*******************************************************************************
 *
 *  Function Name : DBO_InitiateDestroySearchRequestToPlugins
 *  Description   : This function initiates destroy search request to list of
 *                  plugins on which destroy has to be performed. When first
 *                  invalid plugin_type is encountered it is treated as end of
 *                  plugin list.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to invoke destroy search request
 *                  on all plugins.
 *                  DP_API_STATUS_NOT_OK - if failed to invoke destroy search
 *                  request on atleast one plugin.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_InitiateDestroySearchRequestToPlugins(
                                        DBO_SEARCH_REQ_SESSION  *session_info
                                        );

/*******************************************************************************
 *
 *  Function Name :
 *  Description   :
 *  Parameters    :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_ProcessDestroySearchResponseFromPlugins(
                                DBO_SEARCH_PLUGIN_INFO  *plugin_info
                                );

/*******************************************************************************
 *
 *  Function Name : DBO_InitiateDestroySearchRequestToPlugins
 *  Description   : This function initiates destroy search request to list of
 *                  plugins on which destroy has to be performed. When first
 *                  invalid plugin_type is encountered it is treated as end of
 *                  plugin list.
 *  Parameters    : [in]session_info - session containing all search related
 *                  parameters
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to invoke destroy search request
 *                  on all plugins.
 *                  DP_API_STATUS_NOT_OK - if failed to invoke destroy search
 *                  request on atleast one plugin.
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_InitiateDestroyAutocompleteRequestToPlugins(
                                        DBO_SEARCH_REQ_SESSION  *session_info
                                        );

/*******************************************************************************
 *
 *  Function Name : DBO_DeletePluginRecords
 *  Description   : This function internal to the plugins for deleting the records
 *                        which were added by themselves. This will execute the SQL query
 *                        DP_DB_GLOBALSEARCH_DELETE_RESULTS.
 *
 *  Parameters    : [in]db_connmgr_hndl
 *  Parameters    : [in]plugin_type
 *  Parameters    : [in]start_idx
 *  Parameters    : [in]end_idx
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to idelete plugin records
 *                  DP_API_STATUS_NOT_OK - if not able to idelete plugin records
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_DeletePluginRecords(void *db_connmgr_hndl,
                                                DBO_PLUGIN_TYPE plugin_type,
                                                ULONG start_idx,
                                                ULONG end_idx);

/*******************************************************************************
 *
 *  Function Name : DBO_DeletePluginAutoCompleteRecords
 *  Description   : This function internal to the plugins for deleting the records
 *                        which were added by themselves. This will execute the SQL query
 *                        DBO_CONNMGR_STMT_TYPE_DELETE_SUGGESTIONS.
 *
 *  Parameters    : [in]db_connmgr_hndl
 *  Parameters    : [in]plugin_type
 *  Parameters    : [in]start_idx
 *  Parameters    : [in]end_idx
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - if able to idelete plugin records
 *                  DP_API_STATUS_NOT_OK - if not able to idelete plugin records
 *
 ******************************************************************************/
extern SYSTEM_STATUS DBO_DeletePluginAutoCompleteRecords(void *connmgr_hndl,
                                            DBO_PLUGIN_TYPE plugin_type,
                                            ULONG start_idx,
                                            ULONG end_idx);

#endif  /* _DBO_PLUGIN_MGR_H_ */

