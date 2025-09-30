/*****************************************************************************
*  Copyright (c) 2014  : CISCO Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA HEPC Plugin
*  Task/Module Name    : Interfaces prototypes
*  File Name           :
*  Author              : Karuppaiya.K
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _GSA_HEPC_PLUGIN_H
#define _GSA_HEPC_PLUGIN_H

void GSA_HEPC_Plugin_Register(void);
void GSA_HEPC_Plugin_UnRegister(void);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_ValidateCriteria(GSA_PARAMETER_BAG criteria_bag,
                                                   GSA_SEARCH_SOURCE *psources,
                                                   GSA_VALIDATION_TYPE validation_type);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_Get_Session_Criteria(GSA_CMDC_PLUGIN_OPERATION_CRITERIA *operation_criteria);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_Start_SearchSession(GSA_PARAMETER_BAG criteria_bag,
                                                      GSA_SEARCH_SOURCE search_source,
                                                      GSA_PLUGIN_SEARCH_HANDLE *pSearch_handle,
                                                      GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                                      GSA_PLUGIN_USER_CTX user_ctxt);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_Stop_SearchSession(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                     GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                                     GSA_PLUGIN_USER_CTX user_ctx);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_Close_SearchSession(GSA_PLUGIN_SEARCH_HANDLE search_handle);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_RetrieveSearchResults(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                        uint32_t retrieval_index,
                                                        uint32_t* pNum_elems,
                                                        GSA_RESULT_SYSTEM_DLIST *output_result_list);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_RetrieveSearchResultsAsync(GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                             GSA_PLUGIN_RETRIEVAL_REQUEST_PARAM retrieval_request_param,
                                                             GSA_PLUGIN_CB_RETRIEVAL_NOTITY_FN retrieval_notify_cb,
                                                             GSA_PLUGIN_USER_CTX user_ctx );

#endif /* _GSA_HEPC_PLUGIN_H */

