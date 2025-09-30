/*******************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
********************************************************************************
*
*  Project Name        : Global Search Engine
*  Task/Module Name    : Session Manager
*  File Name           : gsa_sessmgr.h
*  Author              : Akshay Ravindra, Chethan Rudramuni
*  Originated          : 23rd Nov 2009
*
*  Description         : Interface of Session Manager
*
*                      :
********************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*******************************************************************************/


#ifndef _GSA_SESSIONMGR_H_
#define _GSA_SESSIONMGR_H_


/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_AC_CreateSession( GSA_PARAMETER_BAG param_bag,
                                               GSA_OPERATION_HANDLE *pAutocomplete_handle,
                                               GSA_AUTOCOMPLETE_CREATE_SESSION_CALLBACK_FN create_session_cb,
                                               GSA_USER_COOKIE user_ctx );

/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_AutoCompleteStart( GSA_STRING_DATA *autocomplete_str,
                                                GSA_OPERATION_HANDLE autocomplete_handle,
                                                uint32_t num_result_elems,
                                                GSA_AUTOCOMPLETE_START_CALLBACK_FN autocomplete_start_cb,
                                                GSA_USER_COOKIE user_ctx );

/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_AutoCompleteStop( GSA_OPERATION_HANDLE autocomplete_handle,
                                               GSA_AUTOCOMPLETE_STOP_CALLBACK_FN autocomplete_stop_cb,
                                               GSA_USER_COOKIE user_ctx );

/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_AutocompleteDestroySession( GSA_OPERATION_HANDLE autocomplete_handle,
                                                         GSA_AUTOCOMPLETE_DESTROY_SESSION_CALLBACK_FN destroy_session_cb,
                                                         GSA_USER_COOKIE user_ctx );


/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_StartSearch (GSA_PARAMETER_BAG param_bag,
                                          GSA_SEARCH_NOTIFY_STATUS_CALLBACK_FN search_callback,
                                          GSA_USER_COOKIE user_ctxt,
                                          GSA_OPERATION_HANDLE *pSearch_handle);

/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_StopSearch (__IN__ GSA_OPERATION_HANDLE search_handle,
                                         __IN__ GSA_SEARCH_STOP_CALLBACK_FN search_stop_callback,
                                         __IN__ GSA_USER_COOKIE user_ctx);

/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_CloseSearch(__IN__ GSA_OPERATION_HANDLE search_handle,
                                         __IN__ GSA_SEARCH_CLOSE_CALLBACK_FN search_close_callback,
                                         __IN__ GSA_USER_COOKIE user_ctx);

/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_RetrieveResults (GSA_OPERATION_HANDLE search_handle,
                                              GSA_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN pCallBack,
                                              int32_t skip_count,
                                              uint32_t nbElem,
                                              GSA_SEARCH_RESULT_RETRIEVE_DIRECTION direction,
                                              GSA_USER_COOKIE user_ctx);
/*******************************************************************************
*
*  Function Name :
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_ExpandResults(GSA_OPERATION_HANDLE search_handle,
                                                        GSA_GROUP_ID CollapseID,
                                                       GSA_SEARCH_SOURCE source,
                     GSA_SEARCH_EXPAND_RESULTS_CALLBACK_FN result_expanded_cb,
                                                      GSA_USER_COOKIE user_ctx );

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_SearchResetResultIndex
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_SearchResetResultIndex(GSA_OPERATION_HANDLE search_handle,
                                                   GSA_SEARCH_RESET_RESULT_INDEX_CALLBACK_FN reset_index_cb,
                                                   GSA_USER_COOKIE user_ctx );

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_SearchResetResultIndexSync
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_SearchResetResultIndexSync(GSA_OPERATION_HANDLE search_handle);

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_SearchGetResultCount
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_SearchGetResultCount( GSA_OPERATION_HANDLE search_handle,
                                                   uint32_t *pResult_count );
/*******************************************************************************
*
*  Function Name : GSA_SEEMGR_ParameterQueryStart
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/


GSA_BASIC_STATUS GSA_SEEMGR_ParameterQueryStart(    GSA_PARAMETER_BAG  query_bag,
                                            GSA_OPERATION_HANDLE *pQuery_handle,
                                                    const GSA_PARAM_TYPE *pParam_list,
                                                             uint32_t nb_params,
                                                           uint32_t max_results,
                GSA_START_PARAM_QUERY_NOTIFY_STATUS_CALLBACK_FN query_notify_cb,
                                                       GSA_USER_COOKIE user_ctx );

GSA_BASIC_STATUS GSA_SESSMGR_ParameterQueryGetResultCount(GSA_OPERATION_HANDLE query_handle,
                                                                  GSA_PARAM_TYPE param,
                                                                  uint32_t *p_Num_values);


GSA_BASIC_STATUS GSA_SEEMGR_ParameterQueryRetrieveValues(
                                           GSA_OPERATION_HANDLE     query_handle,
                                                       GSA_PARAM_TYPE param_type,
                                                         uint32_t nb_values_rqd,
                    GSA_PARAM_QUERY_RETRIEVE_VALUES_CALLBACK_FN query_notify_cb,
                                                       GSA_USER_COOKIE user_ctx);


GSA_BASIC_STATUS GSA_SEEMGR_ParameterQueryClose(
                                               GSA_OPERATION_HANDLE query_handle,
                    GSA_PARAM_QUERY_CLOSE_QUERY_CALLBACK_FN  close_query_notify_cb,
                                                       GSA_USER_COOKIE user_ctx);

typedef GSA_BASIC_STATUS (*GSA_SESSMGR_AUTOCOMPLETERESULTHANDLER_FN) ( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                                       void* pHandler_param );
typedef GSA_BASIC_STATUS (*GSA_SESSMGR_START_QUERY_HANDLER_FN) ( GSA_INT_WORKER_THREAD_PAYLOAD_TYPE payload_type,
                                                                       void* pHandler_param );

GSA_BASIC_STATUS GSA_SESSMGR_Init(void);
GSA_BASIC_STATUS GSA_SESSMGR_Term(void);

int print_session_info(GSA_OPERATION_HANDLE gsa_handle);
GSA_BASIC_STATUS GSA_SESSMGR_AC_CreateInstance( GSA_SESSIONMGR_AUTOCOMPLETE_INSTANCE *pAutocomplete_handle );

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_SearchResetResultIndexToLast
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_SearchResetResultIndexToEnd(GSA_OPERATION_HANDLE search_handle,
                                                   GSA_SEARCH_RESET_RESULT_INDEX_CALLBACK_FN reset_index_cb,
                                                   GSA_USER_COOKIE user_ctx );

/*******************************************************************************
*
*  Function Name : GSA_SESSMGR_RetrieveSourceErrorInfo
*
*******************************************************************************/
/*!
*  \brief
*
*  \param[in]
*
*  \return
*
*******************************************************************************/
GSA_BASIC_STATUS GSA_SESSMGR_RetrieveSourceErrorInfo( GSA_OPERATION_HANDLE search_handle,
                                                        GSA_SEARCH_SOURCE_MASK *source_mask);
#endif
