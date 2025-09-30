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
*  Task/Module Name  : DBO_PPS
*  File Name         : dbo_pps_search.h
*  Author            : Dilip K
*  Originated        :
*
*  Description       : Responsible for parsing search response received from PPS-C, and inserting
*                      the data to search table.
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -----------------------  --------------------------------
*
******************************************************************************/
#ifndef _DBO_PPS_SEARCH_H_
#define _DBO_PPS_SEARCH_H_

/**
 * typedefs
 */
typedef struct _DBO_PPS_PAGINATION_PARAMS_
{
    SYSTEMSTRING_Handle  page_url;
    uint32_t             expected_result_indx;
    uint32_t             count;
}DBO_PPS_PAGINATION_PARAMS;



SYSTEM_STATUS DBO_PPS_MakeOnDemandPaginationQuery(
                                    DBO_SEARCH_PLUGIN_INFO     *plugin_info,
                                    DBO_PPS_SEARCH_INFO        *pps_search_info,
                                    DBO_PPS_PAGINATION_PARAMS  *pagination_params
                                    );

SYSTEM_STATUS DBO_PPS_GetPaginationParamsforRequestIndices(
                                    uint32_t                    req_start_indx,
                                    uint32_t                    req_end_indx,
                                    DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info,
                                    DBO_PPS_PAGINATION_PARAMS   *pagination_params
                                    );

/**
 * extern functions
 */
extern SYSTEM_STATUS DBO_PPS_PerformPPSRequest(
                                    DBO_SEARCH_REQ_SESSION      *session_info,
                                    DBO_SEARCH_PLUGIN_INFO      *plugin_info,
                                    DBO_PPS_SEARCH_INFO         *pps_search_info
                                    );

extern SYSTEM_STATUS DBO_PPS_SetFilterSortParameters(
                                        GLOBAL_SEARCH_FILTER        *filter,
                                        GSA_SORT_CRITERIA_LIST      *gsa_sort_criteria,
                                        DBO_PPS_SEARCH_INFO         *pps_search_info
                                        );

extern SYSTEM_STATUS DBO_PPS_InsertPPSPluginInfo(
                                        PPSC_API_REQUEST_HANDLE     pps_request_handle,
                                        DBO_SEARCH_PLUGIN_INFO              *plugin_info
                                        );

extern SYSTEM_STATUS DBO_PPS_DeletePPSPluginInfo(
                                        PPSC_API_REQUEST_HANDLE     pps_request_handle
                                        );

extern SYSTEM_STATUS DBO_PPS_GetPPSPluginInfo(
                                        PPSC_API_REQUEST_HANDLE     pps_request_handle,
                                        DBO_SEARCH_PLUGIN_INFO              **plugin_info
                                        );

extern SYSTEM_STATUS DBO_PPS_SetPagedFilterParameters(PPSC_API_REQUEST_HANDLE  pps_request_handle,
                                                      DBO_PPS_PAGINATION_PARAMS  *pagination_params);

extern uint32_t DBO_PPS_GetInitialRequestCount(GLOBAL_SEARCH_FILTER    *filter);

void DBO_PPS_DeleteAllCacheBlockRecords(DBO_SEARCH_PLUGIN_INTERNAL  *plugin_int_info);

SYSTEM_STATUS DBO_PPS_UpdatePPSCRequestType(GLOBAL_SEARCH_FILTER   *gs_filter,
                                            PPSC_API_REQUEST_TYPE  *p_pps_req_type);

SYSTEM_STATUS DBO_PPS_InitPPSPluginInfoArray(void);

#endif  /* _DBO_PPS_SEARCH_H_ */

