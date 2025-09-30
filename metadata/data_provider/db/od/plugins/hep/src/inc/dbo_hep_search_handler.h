/*****************************************************************************
*  Copyright (c) 2015  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : DBO_HEP
*  File Name         : dbo_hep_search_handler.h
*  Author            : Amit Katyal
*  Originated        :
*
*  Description       : Task for the HEP on-demand manager
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
#ifndef _DBO_HEP_SEARCH_HANDLER_H_
#define _DBO_HEP_SEARCH_HANDLER_H_

/**
 * typedefs
 */
/*Structure contains HEP plugin info corresponding to HEP request handle*/
typedef struct dbo_hep_plugin_info_
{
    CMDC_HEP_API_RequestHandle_t     hep_request_handle;
    DBO_SEARCH_PLUGIN_INFO           *plugin_info;
} DBO_HEP_PLUGIN_INFO;

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_SearchResultsInLocalCache
 *  Description   : This function check whether requested records are there in the
 *                  cache.
 *
 *  Parameters    : session_info[IN]      - search session info
 *                  plugin_info[IN]       - plugin info
 *                  result_count[out]     - number of records available in the cache
 *                  request_page_num[out] - page number to be requested, if records are
 *                                          to be fetched on-demand.
 *  Changes       :
 *  Returns       : SYSTEM_STATUS DP_API_STATUS_NOT_OK - If requested records are not there in the cache.
 *                                DP_API_STATUS_OK     - If requested records are there in the cache.
 *
 ******************************************************************************/
 extern SYSTEM_STATUS DBO_HEP_SearchResultsInLocalCache(DBO_SEARCH_REQ_SESSION  *session_info, DBO_SEARCH_PLUGIN_INFO  *plugin_info,
                                                        uint32_t *result_count, uint32_t *request_page_num);
														
/*******************************************************************************
 *
 *  Function Name : DBO_HEP_GetPageSize
 *  Description   : This function returns the request page size.
 *                  cache.
 *
 *  Parameters    : session_info[IN]      - search session info
 *                                          to be fetched on-demand.
 *  Changes       :
 *  Returns       : uint32_t: request page size
 *
 ******************************************************************************/
extern uint32_t DBO_HEP_GetPageSize(DBO_SEARCH_REQ_SESSION *session_info);

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_UpdateFilterAndSortParams
 *  Description   : This function will delete all the records from the temp database
 *                  and will reset the cache block structure.
 *
 *  Parameters    : plugin_int_info[IN] - plugin info
 *
 *  Changes       :
 *  Returns       : STATUS - NONE
 *                           
 ******************************************************************************/
extern void DBO_HEP_DeleteAllCacheBlockRecords(DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_ResetPurchaseHistoryFilterParams
 *  Description   : This function will reset filter parameters with HEP client.
 *  Parameters    : hep_search_info  - hep_search_info
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/
extern void DBO_HEP_ResetPurchaseHistoryFilterParams(DBO_HEP_SEARCH_INFO *hep_search_info);

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_UpdateFilterAndSortParams
 *  Description   : This function will set filter and sort parameters with HEP client.
 *  Parameters    : session_info[IN] - Session info
 *                : hep_search_info  - hep_search_info
 *  Changes       :
 *  Returns       : STATUS - DP_API_STATUS_NOT_OK - If failed.
 *                           DP_API_STATUS_OK     - If successful.
 ******************************************************************************/
extern SYSTEM_STATUS DBO_HEP_UpdateFilterAndSortParams(DBO_SEARCH_REQ_SESSION *session_info, DBO_HEP_SEARCH_INFO *hep_search_info);

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_SetSearchReqAlarm
 *  Description   : This function will set the alarm for search request.
 *  Parameters    : plugin_info[IN] - plugin info
 *  Changes       :
 *  Returns       : STATUS - DP_API_STATUS_NOT_OK - If failed.
 *                           DP_API_STATUS_OK     - If successful.
 ******************************************************************************/
extern SYSTEM_STATUS DBO_HEP_SetSearchReqAlarm(DBO_SEARCH_PLUGIN_INFO   *plugin_info);

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_Plugin_NotifySearchStatus
 *  Description   : This function copy the HEP response handle and posts an event
 *                  to process the search response.
 *  Parameters    : response[IN] - Search response
 *  Changes       :
 *  Returns       : NONE
 *
 ******************************************************************************/
 extern void DBO_HEP_Plugin_NotifySearchStatus(CMDC_HEP_API_NotifyResponse_t *response);

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_StartSearch
 *  Description   : This function handler will create search request with PPS by
 *                  making use of provided filter and sort params.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
extern void DBO_HEP_StartSearch(void   *handler_param);

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_RetrieveSearchResults
 *  Description   : This function handler will perform search request with PPS by
 *                  making use of provided retrieval parameters.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
extern void DBO_HEP_RetrieveSearchResults(void  *handler_param);

/*******************************************************************************
 *
 *  Function Name : DBO_HEP_DestroySearchRequest
 *  Description   : This function handler will destroy search request and release
 *                  internal resources.
 *
 *  Parameters    : handler_param[IN] - Payload or Parameter of Handler.
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
extern void DBO_HEP_DestroySearchRequest(void  *handler_param);

#endif  /* _DBO_HEP_SEARCH_HANDLER_H_ */

