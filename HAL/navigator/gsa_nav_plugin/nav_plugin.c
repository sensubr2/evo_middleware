/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA Navigator Plugin
*  Task/Module Name    : Plugin Interfaces implementation
*  File Name           :
*  Author              : Megha Gupta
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

/* ANSI includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ucos.h"

/* General includes */
#include "systemstring.h"
#include "systemutil_dlist.h"
#include "system_common.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_api.h"
#include "systemutil_common.h"
#include "systemconfig.h"
#include "diag_log.h"

/* API includes */
#include "gsa.h"
#include "gsa_plugin.h"

/* Internal Includes */
#include "parambagtypes.h"
#include "parambagapi.h"

#include "navt_port.h"
#include "navitypes.h"
#include "naviapi.h"

#include "system_common.h"
#include "systemutil_xml.h"
#include "systemutil_ctx.h"
#include "navigator_xml.h"
#include "navigator_upnp_wrapper.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "navtools.h"

#include "content_util.h"

#include "navigator_internal.h"
#include "navigator_port.h"
#include "nav_plugin_util.h"
#include "nav_plugin_instance_mgr.h"
#include "nav_plugin_int.h"
#include "nav_plugin.h"



#define CHECK_IF_QUERY_COMPLETE(RECVD, ASKED) (RECVD == ASKED)

/****************************************************************************
*
*  Function Name : GSA_NAV_Plugin_Create_AutocompleteSession
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_NAV_Plugin_Create_AutocompleteSession(
                                        GSA_PLUGIN_AUTOCOMPLETE_HANDLE *pAutocomplete_handle,
                                        GSA_PARAMETER_BAG pAutocomplete_criteria)
{
    return(GSA_PLUGIN_STATUS_NOT_OK);
}


/****************************************************************************
*
*  Function Name : GSA_NAV_Plugin_Start_AutocompleteSession
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_NAV_Plugin_Start_AutocompleteSession(
                                GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                GSA_STRING_DATA *pAutocomplete_str,
                                uint32_t num_results_req,
                                GSA_PLUGIN_CB_AUTOCOMPLETE_NOTIFY_RESULTS_FN autocomplete_notify_result_cb,
                                const GSA_PLUGIN_USER_CTX user_ctxt)
{
    return(GSA_PLUGIN_STATUS_NOT_OK);
}

/****************************************************************************
*
*  Function Name : GSA_NAV_Plugin_Stop_AutocompleteSession
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_NAV_Plugin_Stop_AutocompleteSession(
                                        GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle,
                                        GSA_PLUGIN_CB_AUTOCOMPLETE_STOP_NOTIFY_FN ac_stop_notify_cb,
                                        GSA_PLUGIN_USER_CTX user_ctx)
{
    return(GSA_PLUGIN_STATUS_NOT_OK);
}

/****************************************************************************
*
*  Function Name : GSA_NAV_Plugin_Destroy_AutocompleteSession
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_NAV_Plugin_Destroy_AutocompleteSession(
                                            GSA_PLUGIN_AUTOCOMPLETE_HANDLE autocomplete_handle)
{
    return(GSA_PLUGIN_STATUS_NOT_OK);
}

/****************************************************************************
*
*  Function Name : GSA_NAV_Plugin_ExpandSearchResults
*
******************************************************************************/
/*!
*  \brief
*
*
*  \param[in]
*  \param[out]
*  \return
*
******************************************************************************/
static GSA_PLUGIN_STATUS GSA_NAV_Plugin_ExpandSearchResults(
                                        GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                        GSA_GROUP_ID collapse_id,
                                        GSA_SEARCH_SOURCE source,
                                        GSA_RESULT_SYSTEM_DLIST *pExpanded_result_list)
{
    return(GSA_PLUGIN_STATUS_NOT_OK);
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_DestroyRetrievalResponseMemory
*
******************************************************************************/
/*!
*  \brief: This fucntion destroys the retrieval response memory either allocated by plugin
*           or by navigator.
*
*  \param[in]: search_response: Search response received.
*  \param[out]: None
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_DestroyRetrievalResponseMemory(
                                            NAV_SEARCH_RESPONSE* search_response)
{
    if(search_response->type == NAV_MEDIASHARE_RESPONSE)
    {
        if(search_response->p_dlna_object != NULL)
        {
            /*Freeing the already allcoated memory*/
            NAV_Plugin_Free(search_response->p_dlna_object);
        }
    }

    if(search_response->type == NAV_MRDVR_RESPONSE)
    {
        if(search_response->mrdvr_resp_handle != NAVT_INVALID_NUM)
        {
            NAVTOOLS_API_DestroyRespHandle(search_response->mrdvr_resp_handle);
        }
    }
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_HandleRetrieveQueryCB
*
******************************************************************************/
/*!
*  \brief: This is a CB function called internally from the CB function registerred with Navigator to
*            notify the stauts of retrieve query at the Navigator side.
*
*  \param[in]: nav_search_session_handle: The handle returned to Plugin Manager from opening of
*                                                               search session at Navigator side.
*                   search_response:                  The response returned by navigator which contains the
*                                                               information of result status etc.
*                   ntfy_type:                              Kind of response recieved. OK /  NOT Ok/ Empty.
*                   upnp_error_code:                  Error code returned by UPnP for NOT OK response.
*                   user_ctx:                              The plugin user context on which the search start API of
*                                                               navigator was called.
*  \param[out]: None
*  \return:        None
*
******************************************************************************/
static void NAV_Plugin_HandleRetrieveQueryCB(
                            NAV_IN NAV_OPERATION_HANDLE  nav_search_session_handle,
                            NAV_IN NAV_SEARCH_RESPONSE* search_response,
                            NAV_IN NAV_SEARCH_NOTIFY_TYPE ntfy_type,
                            NAV_IN NAV_INT32 upnp_error_code,
                            NAV_IN NAV_USER_COOKIE user_ctx)
{
    NAV_SRH_PGN_SEARCH_SESSION* pPgn_srh_ssn = NULL;
    NAV_PLUGIN_RETRIEVE_QUERY_STATE cur_status = NAV_PLUGIN_RETRIEVE_QUERY_STATE_UNDEF;
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_SEARCH_RESPONSE* pResp = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_HandleRetrieveQueryCB");
    NAV_LOG_ENTRY();

    do
    {
        /*locate search session for this CB*/
        NAV_Plugin_Mgr_GetSearchSessionFromHandle(
                        user_ctx,
                        &pPgn_srh_ssn);

        if (NULL == pPgn_srh_ssn)
        {
            /*This search session is already been closed or Stop*/
            NAV_LOG_FATAL((
                        NAV_TRACE_INFO_FATAL,
                        "Invalid search session handle passed/ "
                        "Search session state is already been closed"));
            break;
        }

        /*Get current state of retrieve query*/
        cur_status = pPgn_srh_ssn->search_ssn_state.retrieve_query_state.query_state.retrieveq_state;

        NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "CB received for Retrieve query cur status:[%d]",
                        cur_status));

        switch(cur_status)
        {
            case NAV_PLUGIN_RETRIEVE_QUERY_STATE_IN_PROGRESS:
            {
                pResp = (NAV_SEARCH_RESPONSE*)search_response;

                NAV_LOG_HIGH_REPORT((
                                NAV_TRACE_INFO_HIGH_REPORT,
                                "Response is returned on this reqyuest: "
                                "No of results returned[%d], containers returned:[%d]"
                                "toatal vcount[%d], items ret[%d], update is[%d]\n",
                                pResp->number_returned,
                                pResp->containers_returned,
                                pResp->total_count,
                                pResp->items_returned,
                                pResp->update_id));

                if((ntfy_type == NAV_SEARCH_NOT_OK) || (ntfy_type == NAV_SEARCH_EMPTY))
                {
                    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                                    "ntfy_type NAV_SEARCH_NOT_OK"));
                    break;
                }

                if(pResp->number_returned > 0)
                {
                    /*Retrieve response is OK. Set the retrieve NAV list params*/
                    NAV_Plugin_INT_SetNAVListParams(
                                            NAV_SRH_PGN_SSN_LIST_TYPE_RETRIEVE_NAVLIST,
                                            pPgn_srh_ssn,
                                            pPgn_srh_ssn->current_retrieval_index,
                                            pResp->number_returned,
                                            pResp);

                    if(NAV_PGN_STATUS_OK  != NAV_Plugin_INT_PutResultsFromList_ToDList(
                                                    NAV_SRH_PGN_SSN_LIST_TYPE_RETRIEVE_NAVLIST,
                                                    pPgn_srh_ssn,
                                                    pPgn_srh_ssn->nsp_retrieve_navlist.start_indx,
                                                    pPgn_srh_ssn->nsp_retrieve_navlist.num_results_rcvd))
                    {
                        NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                                  "NAV_Plugin_INT_PutResultsFromList_ToDList FAILURE"));
                        break;
                    }

                    if(CHECK_IF_QUERY_COMPLETE(
                                        pPgn_srh_ssn->asked_num_results,
                                        pResp->number_returned))
                    {
                        /*Mark the retrieveal query state as Done*/
                        pPgn_srh_ssn->search_ssn_state.retrieve_query_state.query_state.retrieveq_state
                                                                            = NAV_PLUGIN_RETRIEVE_QUERY_STATE_NONE;
                        pPgn_srh_ssn->search_ssn_state.retrieve_query_state.query_results_state
                                                                                = NAV_SRH_PGN_RESULTS_STATE_OK;

                        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                        "Goign to release GSA task: suff resuilts are received"));

                        int_status = NAV_PGN_STATUS_OK;

                        /*CQ01461654:Response put to GSA list; Free up the respomse memory now*/
                        NAV_Plugin_INT_ResetNAVListInfo(NAV_SRH_PGN_SSN_LIST_TYPE_RETRIEVE_NAVLIST, pPgn_srh_ssn);

                        NAV_Plugin_Mgr_RetrieveSyncSemPost();
                    }
                    else
                    {
                        pPgn_srh_ssn->search_ssn_state.retrieve_query_state.query_results_state
                                                                                = NAV_SRH_PGN_RESULTS_STATE_UNDEF;
                        NAV_LOG_LOW_REPORT((
                                        NAV_TRACE_INFO_LOW_REPORT,
                                        "Going to retry again: retindx[%d], numelems[%d]",
                                        pPgn_srh_ssn->current_retrieval_index + pResp->number_returned,
                                        pPgn_srh_ssn->asked_num_results - pResp->number_returned));

                        /*CQ01461654:Response put to GSA list; Free up the respomse memory now*/
                        NAV_Plugin_INT_ResetNAVListInfo(NAV_SRH_PGN_SSN_LIST_TYPE_RETRIEVE_NAVLIST, pPgn_srh_ssn);

                        int_status = NAV_Plugin_INT_Handle_RetrieveResultsCall(
                                                pPgn_srh_ssn,
                                                pPgn_srh_ssn->current_retrieval_index + pResp->number_returned,
                                                pPgn_srh_ssn->asked_num_results - pResp->number_returned);
                    }
                }
                else
                {
                    NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                              "Thjis is not possible; Number of results recieved is 0 for OK response"));
                }
            }
            break;

            case NAV_PLUGIN_RETRIEVE_QUERY_STATE_NONE:
            case NAV_PLUGIN_RETRIEVE_QUERY_STATE_UNDEF:
            default:
            {
                NAV_LOG_CRITICAL((
                    NAV_TRACE_INFO_CRITICAL,
                    "Undefined state of query adn response recieved: IMPOSSIBLE"));
                break;
            }
        }
    }while(0);

    if(int_status != NAV_PGN_STATUS_OK)
    {
        /*Just free up the memroy*/
        NAV_Plugin_DestroyRetrievalResponseMemory(search_response);

        if(pPgn_srh_ssn != NULL)
        {
            /*To eradicate the chances of double freeing up of mem*/
            NAV_Plugin_INT_ResetNAVListMemInfo(NAV_SRH_PGN_SSN_LIST_TYPE_RETRIEVE_NAVLIST, pPgn_srh_ssn);
            NAV_Plugin_INT_HandleRetrievalFailure(pPgn_srh_ssn);
            NAV_Plugin_Mgr_RetrieveSyncSemPost();
        }
    }

    if(pPgn_srh_ssn)
    {
        NAV_Plugin_Mgr_ReSetSearchSessionActiveState(pPgn_srh_ssn);
        NAV_Plugin_Mgr_LeaveSearchSession(pPgn_srh_ssn);
    }

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_HandleNotifyTypeNOTOK
*
******************************************************************************/
/*!
*  \brief: This function is used to notify GSA that search has failed at Navigator.
*
*  \param[in]:search_response:  pPgn_srh_ssn:       The search session at Plugin side for which
*                                                                           searhc has failed.
*  \param[out]: None
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_HandleNotifyTypeNOTOK(
                                NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pPgn_srh_ssn)
{
    GSA_PLUGIN_SEARCH_RESPONSE nav_search_response = {GSA_PLUGIN_SEARCH_STATUS_UNDEF, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, NULL};

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_HandleNotifyTypeNOTOK");
    NAV_LOG_ENTRY();

    NAV_LOG_LOW_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "ntfy_type NAV_SEARCH_NOT_OK"));

    /*We already have NOT OK status in results state; So query can be put to stopped state*/
    pPgn_srh_ssn->search_ssn_state.search_query_state.query_results_state
                                                    = NAV_SRH_PGN_RESULTS_STATE_NOT_OK;
    pPgn_srh_ssn->search_ssn_state.search_query_state.query_state.searchq_state
                                                    = NAV_PLUGIN_SEARCH_QUERY_STATE_NONE;

    NAV_Plugin_INT_ResetNAVListInfo(NAV_SRH_PGN_SSN_LIST_TYPE_SEARCH_NAVLIST, pPgn_srh_ssn);

    nav_search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_FAILED;

    (void)pPgn_srh_ssn->nsp_nav_search_status_notify_cb(
                                                pPgn_srh_ssn->pgn_srh_session_handle,
                                                &nav_search_response,
                                                0,
                                                pPgn_srh_ssn->search_user_ctxt);

    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_HandleNotifyTypeEmpty
*
******************************************************************************/
/*!
*  \brief: This function is used to notify GSA that zero number of results are received.
*
*  \param[in]:search_response:   The response returned by navigator which contains the
*                                               information of results.
*                   pPgn_srh_ssn:       The search session at Plugin side for which 0 results are recieved.
*  \param[out]: None
*  \return: None
*
******************************************************************************/
static void NAV_Plugin_HandleNotifyTypeEmpty(
                                NAV_IN NAV_SEARCH_RESPONSE* search_response,
                                NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pPgn_srh_ssn)
{
    GSA_PLUGIN_SEARCH_RESPONSE nav_search_response = {GSA_PLUGIN_SEARCH_STATUS_UNDEF, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, NULL};

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_HandleNotifyTypeEmpty");
    NAV_LOG_ENTRY();

    NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "ntfy_type NAV_SEARCH_EMPTY: NO MATCHES FOUND"
                    "Curretn state of search query:[%d], results status[%d]",
                    pPgn_srh_ssn->search_ssn_state.search_query_state.query_state.searchq_state,
                    pPgn_srh_ssn->search_ssn_state.search_query_state.query_results_state));

    pPgn_srh_ssn->search_ssn_state.search_query_state.query_results_state
                                                    = NAV_SRH_PGN_RESULTS_STATE_OK;
    pPgn_srh_ssn->search_ssn_state.search_query_state.query_state.searchq_state
                                                    = NAV_PLUGIN_SEARCH_QUERY_STATE_NONE;

    /*Donot maintain any response handle /  memory; response is empty*/
    NAV_Plugin_INT_ResetNAVListInfo(NAV_SRH_PGN_SSN_LIST_TYPE_SEARCH_NAVLIST, pPgn_srh_ssn);

    /*Update the total count of search session*/
    pPgn_srh_ssn->total_num_of_matches = search_response->total_count;

    nav_search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_COMPLETED;

    (void)pPgn_srh_ssn->nsp_nav_search_status_notify_cb(
                                                pPgn_srh_ssn->pgn_srh_session_handle,
                                                &nav_search_response,
                                                search_response->total_count,
                                                pPgn_srh_ssn->search_user_ctxt);
    NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_NotifyGSAPartialResults
*
******************************************************************************/
/*!
*  \brief: This function is used to notify GSA that partial results are received so retrieval call
*            can be initiated onhe results.
*
*  \param[in]: pPgn_srh_ssn: The search session at Plugin side for whihc partial results are recieved.
*  \param[out]: None.
*  \return: None.
*
******************************************************************************/
static void NAV_Plugin_NotifyGSAPartialResults(
                        NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pPgn_srh_ssn)
{
    NAV_UINT32 num_results_to_notify = 0;
    GSA_PLUGIN_SEARCH_RESPONSE nav_search_response = {GSA_PLUGIN_SEARCH_STATUS_UNDEF, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, NULL};

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_NotifyGSAPartialResults");
    NAV_LOG_ENTRY();

    /*We have partial results; Notify and query would still be in rpogress*/
    num_results_to_notify = pPgn_srh_ssn->current_search_index + 1;

    NAV_LOG_HIGH_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "Going tio notify GSA of partial results: Number of partial results:[%d]",
                    num_results_to_notify));

    nav_search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_PARTIAL;
    (void)pPgn_srh_ssn->nsp_nav_search_status_notify_cb(
                                pPgn_srh_ssn->pgn_srh_session_handle,
                                &nav_search_response,
                                (uint32_t)num_results_to_notify,
                                pPgn_srh_ssn->search_user_ctxt);

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Cache_Results
*
******************************************************************************/
/*!
*  \brief: This fucntion cahces the results received in the search query for a
*          search session.
*
*  \param[in]: pPgn_srh_ssn: Search session for which the results are received and
*              are now available to cache.
*  \param[out]: None
*  \return:     None
*
******************************************************************************/
static void NAV_Plugin_Cache_Results(
                NAV_IN NAV_SRH_PGN_SEARCH_SESSION* pPgn_srh_ssn)
{
   NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Cache_Results");
   NAV_LOG_ENTRY();

   /*To avoid caching  resutls twice in case of partial results*/
   pPgn_srh_ssn->nsp_cache_navlist.mem_handle =
                pPgn_srh_ssn->nsp_search_navlist.mem_handle;
   pPgn_srh_ssn->nsp_cache_navlist.start_indx
                        = pPgn_srh_ssn->nsp_search_navlist.start_indx;
   pPgn_srh_ssn->nsp_cache_navlist.num_results_rcvd
                        = pPgn_srh_ssn->nsp_search_navlist.num_results_rcvd;

   /*Reset all information in search list now*/
   pPgn_srh_ssn->nsp_search_navlist.start_indx = 0;
   pPgn_srh_ssn->nsp_search_navlist.num_results_rcvd = 0;
   NAV_Plugin_INT_ResetNAVListMemInfo(NAV_SRH_PGN_SSN_LIST_TYPE_SEARCH_NAVLIST, pPgn_srh_ssn);

   pPgn_srh_ssn->cache_scope = NAV_FALSE;

   NAV_LOG_LOW_REPORT((
                   NAV_TRACE_INFO_HIGH_REPORT,
                   "Results cached mem handle [%d], start indx [%d], num results[%d]",
                   pPgn_srh_ssn->nsp_cache_navlist.mem_handle,
                   pPgn_srh_ssn->nsp_cache_navlist.start_indx,
                   pPgn_srh_ssn->nsp_cache_navlist.num_results_rcvd));

   NAV_LOG_EXIT();
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_HandleSearchQueryCB
*
******************************************************************************/
/*!
*  \brief: This is a CB function called internally from the CB function registerred with Navigator to
*            notify the stauts of search query at the Navigator side.
*
*  \param[in]: nav_search_session_handle: The handle returned to Plugin Manager from opening of
*                                                               search session at Navigator side.
*                   search_response:                  The response returned by navigator which contains the
*                                                               information of result status etc.
*                   ntfy_type:                              Kind of response recieved. OK /  NOT Ok/ Empty.
*                   upnp_error_code:                  Error code returned by UPnP for NOT OK response.
*                   user_ctx:                              The plugin user context on which the search start API of
*                                                               navigator was called.
*  \param[out]: None
*  \return:        None
*
******************************************************************************/
static void NAV_Plugin_HandleSearchQueryCB(
                            NAV_IN NAV_OPERATION_HANDLE  nav_search_session_handle,
                            NAV_IN NAV_SEARCH_RESPONSE* search_response,
                            NAV_IN NAV_SEARCH_NOTIFY_TYPE ntfy_type,
                            NAV_IN NAV_INT32 upnp_error_code,
                            NAV_IN NAV_USER_COOKIE user_ctx)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    NAV_SRH_PGN_SEARCH_SESSION* pPgn_srh_ssn = NULL;
    NAV_PLUGIN_SEARCH_QUERY_STATE cur_status = NAV_PLUGIN_SEARCH_QUERY_STATE_UNDEF;
    NAV_SEARCH_RESPONSE* pResp = NULL;
    GSA_PLUGIN_SEARCH_RESPONSE nav_search_response = {GSA_PLUGIN_SEARCH_STATUS_UNDEF, GSA_ERROR_SOURCE_UNDEF, GSA_ERROR_ID_UNDEF, NULL};

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_HandleSearchQueryCB");
    NAV_LOG_ENTRY();

    do
    {
        /*locate search session for this CB*/
        NAV_Plugin_Mgr_GetSearchSessionFromHandle(
                                                user_ctx,
                                                &pPgn_srh_ssn);
        if (NULL == pPgn_srh_ssn)
        {
            /*This search session is already been closed or Stop*/
            NAV_LOG_FATAL((
                    NAV_TRACE_INFO_FATAL,
                    "Invalid search session handle passed/ "
                    "Search session state is already been closed"));
            break;
        }

        cur_status = pPgn_srh_ssn->search_ssn_state.search_query_state.query_state.searchq_state;

        NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "CB received for search query cur status:[%d]",
                        cur_status));

        switch(cur_status)
        {
            case NAV_PLUGIN_SEARCH_QUERY_STATE_STOPPED:
            case NAV_PLUGIN_SEARCH_QUERY_STATE_NONE:
            {
                break;
            }

            case NAV_PLUGIN_SEARCH_QUERY_STATE_IN_PROGRESS:
            {
                pResp = (NAV_SEARCH_RESPONSE*)search_response;

                int_status = NAV_PGN_STATUS_OK;

                /*Note! No retry is put for this*/
                if(ntfy_type == NAV_SEARCH_NOT_OK)
                {
                    NAV_LOG_LOW_REPORT((
                                    NAV_TRACE_INFO_HIGH_REPORT,
                                    "ntfy_type NAV_SEARCH_NOT_OK"));

                    NAV_Plugin_HandleNotifyTypeNOTOK(pPgn_srh_ssn);
                }
                else if(ntfy_type == NAV_SEARCH_EMPTY)
                {
                    NAV_LOG_LOW_REPORT((
                                    NAV_TRACE_INFO_HIGH_REPORT,
                                    "ntfy_type NAV_SEARCH_EMPTY: NO MATCHES FOUND"
                                    "ASKED index is more than what is the total number of matches"));

                    NAV_Plugin_INT_SetNAVListParams(
                                            NAV_SRH_PGN_SSN_LIST_TYPE_SEARCH_NAVLIST,
                                            pPgn_srh_ssn,
                                            pPgn_srh_ssn->current_search_index,
                                            pResp->number_returned,
                                            search_response);

                    NAV_Plugin_HandleNotifyTypeEmpty(pResp, pPgn_srh_ssn);
                }
                else
                {
                    NAV_LOG_LOW_REPORT((
                                    NAV_TRACE_INFO_HIGH_REPORT,
                                    "ntfy_type NAV_SEARCH_OK, total matches[%d], number  returned[%d]",
                                    pResp->total_count,
                                    pResp->number_returned));

                    NAV_Plugin_INT_SetNAVListParams(
                                            NAV_SRH_PGN_SSN_LIST_TYPE_SEARCH_NAVLIST,
                                            pPgn_srh_ssn,
                                            pPgn_srh_ssn->current_search_index,
                                            pResp->number_returned,
                                            search_response);

                    if((pResp->total_count == 0) && (pResp->number_returned != 0))
                    {
                        /*Total Number of amtches not returned by navigator*/
                        /*Search query state would remain the same*/
                        NAV_LOG_LOW_REPORT((
                                        NAV_TRACE_INFO_HIGH_REPORT,
                                        "Total count is not yet received[%d], \
                                        number of results returned[%d]",
                                        pResp->total_count,
                                        pResp->number_returned));

                        /*GSA is interested in partial notification; then only notify; otherwise ignore*/
                        if((pPgn_srh_ssn->partial_threshold != 0)
                           && (TRUE == NAV_Plugin_INT_IsPartialResultsReceived(pResp, pPgn_srh_ssn)))
                        {
                            if(pPgn_srh_ssn->cache_scope)
                            {
                                NAV_Plugin_Cache_Results(pPgn_srh_ssn);
                            }
                            /*It doesnot matter even if Partial threshold is not set by GSA*/
                            /* GSA will be notified only if it is interested in PARTIAL noptification*/
                            NAV_Plugin_NotifyGSAPartialResults(pPgn_srh_ssn);
                        }

                        /*Start asking results in steps*/
                        NAV_Plugin_INT_FormAndSendNAVSearchRequest(
                                            NAV_SRH_PGN_QUERY_TYPE_SEARCH,
                                            pPgn_srh_ssn,
                                            pPgn_srh_ssn->current_search_index + NAV_Plugin_INT_GetSearchQueryRequiredNumofResults(pPgn_srh_ssn),
                                            1);
                    }
                    else if(pResp->total_count > 0)
                    {
                        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                                        "ntfy_type NAV_SEARCH_OK with total matches:%d",
                                        pResp->total_count));

                        /*We already have OK status in results state; So query can be put to stopped state*/
                        pPgn_srh_ssn->search_ssn_state.search_query_state.query_results_state
                                                                        = NAV_SRH_PGN_RESULTS_STATE_OK;
                        pPgn_srh_ssn->search_ssn_state.search_query_state.query_state.searchq_state
                                                                        = NAV_PLUGIN_SEARCH_QUERY_STATE_NONE;

                        if(pResp->total_count > pPgn_srh_ssn->max_results_reqd)
                        {
                            /*Update the total count of search session*/
                            pPgn_srh_ssn->total_num_of_matches = pPgn_srh_ssn->max_results_reqd;
                        }
                        else
                        {
                            /*Update the total count of search session*/
                            pPgn_srh_ssn->total_num_of_matches = pResp->total_count;
                        }

                        if(pPgn_srh_ssn->cache_scope)
                        {
                            NAV_Plugin_Cache_Results(pPgn_srh_ssn);
                        }

                        nav_search_response.search_status = GSA_PLUGIN_SEARCH_STATUS_COMPLETED;
                        (void)pPgn_srh_ssn->nsp_nav_search_status_notify_cb(
                                                                        pPgn_srh_ssn->pgn_srh_session_handle,
                                                                        &nav_search_response,
                                                                        pResp->total_count,
                                                                        pPgn_srh_ssn->search_user_ctxt);
                    }
                    else
                    {
                        int_status = NAV_PGN_STATUS_NOT_OK;

                        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                                    "Nav returning OK status when both total matches[%d] "
                                    "and number returned[%d] is 0",
                                    pResp->total_count,
                                    pResp->number_returned));
                    }
                }
                break;
            }

            default:
            {
                NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                                            "CB is recieved while search session is in UNDEF state:IMPOSSIBLE"));

                break;
            }
        }
    }while(0);

    if(int_status != NAV_PGN_STATUS_OK)
    {
        /*Ignore the response while search is in this state*/
        /*Just free up the memroy*/
        NAV_Plugin_DestroyRetrievalResponseMemory(search_response);

        if(pPgn_srh_ssn != NULL)
        {
            /*To eradicate the chances of double freeing up of mem*/
            NAV_Plugin_INT_ResetNAVListMemInfo(NAV_SRH_PGN_SSN_LIST_TYPE_SEARCH_NAVLIST, pPgn_srh_ssn);
            NAV_Plugin_INT_HandleSearchFailure(pPgn_srh_ssn);
        }
    }

    if(pPgn_srh_ssn != NULL)
    {
        NAV_Plugin_Mgr_ReSetSearchSessionActiveState(pPgn_srh_ssn);
        NAV_Plugin_Mgr_LeaveSearchSession(pPgn_srh_ssn);
    }

    NAV_LOG_EXIT();
}

/****************************************************************************
*
*  Function Name : NAV_Search_Plugin_NotifySearchStatusCB
*
******************************************************************************/
/*!
*  \brief: This is a CB function to NAV used to notify the status of search / retrieve query at the
*            Navigator side.
*
*  \param[in]: nav_search_session_handle: The handle returned to Plugin Manager from opening of
*                                                               search session at Navigator side.
*                   search_response:                  The response returned by navigator which contains the
*                                                               information of result status etc.
*                   ntfy_type:                              Kind of response recieved. OK /  NOT Ok/ Empty.
*                   api_type:                               Kindof API to which the CB function is called.
*                   upnp_error_code:                  Error code returned by UPnP for NOT OK response.
*                   user_ctx:                              The plugin user context on which the search start API of
*                                                               navigator was called.
*  \param[out]: None
*  \return: OK always.
*
******************************************************************************/
NAV_API_STATUS NAV_Search_Plugin_NotifySearchStatusCB(
                            NAV_IN NAV_OPERATION_HANDLE  nav_search_session_handle,
                            NAV_IN NAV_SEARCH_RESPONSE* search_response,
                            NAV_IN NAV_SEARCH_NOTIFY_TYPE ntfy_type,
                            NAV_IN NAV_API_TYPE api_type,
                            NAV_IN NAV_INT32 upnp_error_code,
                            NAV_IN NAV_USER_COOKIE user_ctx)
{
    NAV_API_STATUS api_cb_status = NAV_STATUS_NOT_OK;
    NAV_SRH_PGN_QUERY_TYPE query_type = NAV_SRH_PGN_QUERY_TYPE_UNDEF;

    NAV_LOG_DECLARE_FUNCTION("NAV_Search_Plugin_NotifySearchStatusCB");
    NAV_LOG_ENTRY();

    NAV_LOG_HIGH_REPORT((
                    NAV_TRACE_INFO_HIGH_REPORT,
                    "CB received on Search session Unique handle : VALUE:0X[%x]",
                    user_ctx));

    query_type = NAV_Plugin_INT_GetQueryTypeFromUserContext(user_ctx);

    if(query_type == NAV_SRH_PGN_QUERY_TYPE_SEARCH)
    {
       /*CB is received for search query*/
       NAV_Plugin_HandleSearchQueryCB(
                        nav_search_session_handle,
                        search_response,
                        ntfy_type,
                        upnp_error_code,
                        user_ctx);
    }
    else if(query_type == NAV_SRH_PGN_QUERY_TYPE_RETRIEVE)
    {
        /*CB is received for retrieve query*/
        NAV_Plugin_HandleRetrieveQueryCB(
                        nav_search_session_handle,
                        search_response,
                        ntfy_type,
                        upnp_error_code,
                        user_ctx);
    }
    else
    {
        /*Critical error*/
        NAV_LOG_CRITICAL((
                        NAV_TRACE_INFO_CRITICAL,
                        "Unrecognised query type: VALUE:0X[%x]",
                        query_type));
    }

    NAV_LOG_EXIT();

    api_cb_status = NAV_STATUS_OK;

    return api_cb_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_Close_Search
*
******************************************************************************/
/*!
*  \brief: This is an interface function to GSA used to stop search query which is in progress.
*
*  \param[in]: search_handle: The handle returned to GSA from search start call.
*  \param[out]: None
*  \return: Whether close search is success or failure.
*
******************************************************************************/
static GSA_PLUGIN_STATUS NAV_Plugin_Close_Search(
                            NAV_IN GSA_PLUGIN_SEARCH_HANDLE search_handle)
{
    GSA_PLUGIN_STATUS gsa_pgn_status = GSA_PLUGIN_STATUS_NOT_OK;
    NAV_SRH_PGN_SEARCH_SESSION* pPgn_srh_ssn = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Close_Search");
    NAV_LOG_ENTRY();

    do
    {
        if(NAV_PGN_STATUS_OK != NAV_Plugin_Mgr_GetSearchSessionFromHandle(search_handle, &pPgn_srh_ssn))
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                        "Invalid session handle passed"));
            break;
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                "Close search on Search session Unique handle: VALUE:0x[%x]",
                search_handle));

        NAV_Plugin_Mgr_SetSearchSessionState(pPgn_srh_ssn, NAV_SRH_SSN_STATE_CLOSE_PENDING);

        gsa_pgn_status = GSA_PLUGIN_STATUS_OK;

    }while(0);

    if(pPgn_srh_ssn)
    {
        NAV_Plugin_Mgr_LeaveSearchSession(pPgn_srh_ssn);
    }

    NAV_LOG_EXIT();

    return(gsa_pgn_status);
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_Stop_Search
*
******************************************************************************/
/*!
*  \brief: This is an interface function to GSA used to stop search query which is in progress.
*
*  \param[in]: search_handle: The handle returned to GSA from search start call.
*                    stop_notify_cb: The GSA CB function to be called to notify stop search status.
*                    user_ctxt:         The context of user which has initiated the search.
*  \param[out]: None
*  \return: Whether stop search is success or failure.
*
******************************************************************************/
static GSA_PLUGIN_STATUS NAV_Plugin_Stop_Search(
                                          NAV_IN GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                          NAV_IN GSA_PLUGIN_CB_STOP_SEARCH_NOTITY_FN stop_notify_cb,
                                          NAV_IN GSA_PLUGIN_USER_CTX user_ctx)
{
    GSA_PLUGIN_STATUS gsa_pgn_status = GSA_PLUGIN_STATUS_NOT_OK;
    NAV_SRH_PGN_SEARCH_SESSION* pPgn_srh_ssn = NULL;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Stop_Search");
    NAV_LOG_ENTRY();

    do
    {
        if(NAV_PGN_STATUS_OK != NAV_Plugin_Mgr_GetSearchSessionFromHandle(search_handle, &pPgn_srh_ssn))
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                        "Invalid session handle passed"));
            break;
        }

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                "Stop search on Search session Unique handle: VALUE:0x[%x]",
                search_handle));

        pPgn_srh_ssn->search_ssn_state.search_query_state.query_state.searchq_state
                                                                = NAV_PLUGIN_SEARCH_QUERY_STATE_NONE;
        pPgn_srh_ssn->search_ssn_state.search_query_state.query_results_state
                                                                = NAV_SRH_PGN_RESULTS_STATE_UNDEF;

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_LOW_REPORT,"Set state of plugin to NAV_PLUGIN_SEARCH_STATE_INTERRUPTED"));

        if(NULL != stop_notify_cb)
        {
            gsa_pgn_status = stop_notify_cb(
                                    search_handle,
                                    GSA_PLUGIN_SEARCH_STATUS_INTERRUPTED,
                                    user_ctx);
        }
    }while(0);

    if(pPgn_srh_ssn)
    {
        NAV_Plugin_Mgr_LeaveSearchSession(pPgn_srh_ssn);
    }

    NAV_LOG_EXIT();

    return(gsa_pgn_status);
}



/****************************************************************************
*
*  Function Name : NAV_Plugin_RetrieveSearchResults
*
******************************************************************************/
/*!
*  \brief: This is an interface function to GSA to retrieve results from Navigator plugin.
*
*  \param[in]: search_handle:  The handle returned to GSA from search start call.
*                    retrieval_index: The start index of the requested results.
*                    pNum_elems:    Number of results requested from the start index.
*  \param[out]: pNum_elems:       Actual number of results returned.
*                      output_result_list: The handle to DLIST where GSA results are stored.
*  \return: GSA_PLUGIN_STATUS: Whether retrieval is success or failure.
*
******************************************************************************/
static GSA_PLUGIN_STATUS NAV_Plugin_RetrieveSearchResults(
                                                        NAV_IN    GSA_PLUGIN_SEARCH_HANDLE search_handle,
                                                        NAV_IN    uint32_t retrieval_index,
                                                        NAV_OUT   uint32_t* pNum_elems,
                                                        NAV_OUT   GSA_RESULT_SYSTEM_DLIST *output_result_list)
{
    GSA_PLUGIN_STATUS gsa_pgn_status = GSA_PLUGIN_STATUS_NOT_OK;
    NAV_SRH_PGN_SEARCH_SESSION* pPgn_srh_ssn = NULL;
    NAV_SRH_PGN_RESULTS_STATE results_state = NAV_SRH_PGN_RESULTS_STATE_UNDEF;
    NAV_PLUGIN_SEARCH_QUERY_STATE searchq_state = NAV_PLUGIN_SEARCH_QUERY_STATE_UNDEF;
    NAV_PLUGIN_RETRIEVE_QUERY_STATE retq_state = NAV_PLUGIN_RETRIEVE_QUERY_STATE_UNDEF;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_RetrieveSearchResults");
    NAV_LOG_ENTRY();

    do
    {
        if(*pNum_elems == 0)
        {
            /*No results need to be retrieved; set status to OK*/
            NAV_LOG_CAUTION((
                        NAV_TRACE_INFO_CAUTION,
                        "GSA_NAV_Plugin_RetrieveSearchResults: No Results asked for"));

            break;
        }

        NAV_LOG_HIGH_REPORT((
                        NAV_TRACE_INFO_HIGH_REPORT,
                        "Retrieve results call on Search session Unique handle : VALUE:0X[%x]",
                        search_handle));

        if(NAV_PGN_STATUS_OK != NAV_Plugin_Mgr_GetSearchSessionFromHandle(
                                        search_handle,
                                        &pPgn_srh_ssn))
        {
            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                        "Invalid session handle passed"));
            break;
        }

        /*Get search query state*/
        searchq_state  = pPgn_srh_ssn->search_ssn_state.search_query_state.query_state.searchq_state;
        results_state    = pPgn_srh_ssn->search_ssn_state.search_query_state.query_results_state;

        /*Search query is completed; cechk if the retrieval call is proper*/
        if((searchq_state == NAV_PLUGIN_SEARCH_QUERY_STATE_NONE)
            && (results_state == NAV_SRH_PGN_RESULTS_STATE_OK))
        {
            if(*pNum_elems > (uint32_t)pPgn_srh_ssn->total_num_of_matches)
            {
                    NAV_LOG_CAUTION((
                      NAV_TRACE_INFO_CAUTION,
                      "Seartch query is completee with total count[%d], but ASKED:[%d]",
                      pPgn_srh_ssn->total_num_of_matches,
                      *pNum_elems));
                    break;
            }
        }

        /*Get retrieve query state*/
        retq_state = pPgn_srh_ssn->search_ssn_state.retrieve_query_state.query_state.retrieveq_state;
        if(retq_state == NAV_PLUGIN_RETRIEVE_QUERY_STATE_IN_PROGRESS)
        {
            NAV_LOG_CAUTION((
              NAV_TRACE_INFO_CAUTION,
              "Retrieve state is already in progress at navigator side; "
              "Cannot have twio retrievals simulatanoeoulsly"));
            break;
        }

        if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_Handle_RetrieveResultsCall(pPgn_srh_ssn, (NAV_UINT32)retrieval_index, (NAV_ULONG)*pNum_elems))
        {
            NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                      "NAV_Plugin_INT_Handle_RetrieveResultsCall:FAILURE"));
            break;
        }

        retq_state = pPgn_srh_ssn->search_ssn_state.retrieve_query_state.query_state.retrieveq_state;

        /*Retrieve query is completed: if retrieve q state is NONE and retrieve results state is OK*/
        if ((retq_state == NAV_PLUGIN_RETRIEVE_QUERY_STATE_NONE)
            && (pPgn_srh_ssn->search_ssn_state.retrieve_query_state.query_results_state
                                                            == NAV_SRH_PGN_RESULTS_STATE_OK)
            && (NULL != pPgn_srh_ssn->nsp_dlist_result_info.mem_handle))
        {
            gsa_pgn_status = GSA_PLUGIN_STATUS_OK;
            break;
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Results not yet received; Going to pend for timeout value:[%d]",
                        pPgn_srh_ssn->time_out_limit));

        NAV_Plugin_Mgr_LeaveSearchSession(pPgn_srh_ssn);

        (void)NAV_Plugin_Mgr_RetrieveSyncSemPend(pPgn_srh_ssn->time_out_limit);

        /*Either timeout OR resultts received*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_Mgr_GetSearchSessionFromHandle(
                                            search_handle,
                                            &pPgn_srh_ssn))
        {
            /*Put handle to NULL after releasing the plugin instance lock*/
            pPgn_srh_ssn = NULL;

            NAV_LOG_FATAL((NAV_TRACE_INFO_FATAL,
                        "Aftre pending on retrieve sync sem Not able to get session handle"));

            break;
        }

        retq_state = pPgn_srh_ssn->search_ssn_state.retrieve_query_state.query_state.retrieveq_state;

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Sem should be released now: retrieve query state:[%d], results status[%d]",
                         retq_state,
                         pPgn_srh_ssn->search_ssn_state.retrieve_query_state.query_results_state));

        /*Retrieve query is completed: if retrieve q state is NONE and retrieve results state is OK*/
        if ((retq_state == NAV_PLUGIN_RETRIEVE_QUERY_STATE_NONE)
            && (pPgn_srh_ssn->search_ssn_state.retrieve_query_state.query_results_state
                                                            == NAV_SRH_PGN_RESULTS_STATE_OK)
            &&(NULL != pPgn_srh_ssn->nsp_dlist_result_info.mem_handle))
        {
            gsa_pgn_status = GSA_PLUGIN_STATUS_OK;
            break;
        }

        NAV_LOG_CAUTION((NAV_TRACE_INFO_CAUTION,
                  "Number of results in DLIST is insufficient num_results:[%d]",
                  pPgn_srh_ssn->nsp_dlist_result_info.num_results_rcvd));

    }while(0);

    if(pPgn_srh_ssn != NULL)
    {
        if(gsa_pgn_status == GSA_PLUGIN_STATUS_OK)
        {
            /*Return results to GSA*/
            *pNum_elems = (uint32_t)pPgn_srh_ssn->nsp_dlist_result_info.num_results_rcvd;
            *output_result_list = (GSA_RESULT_SYSTEM_DLIST)pPgn_srh_ssn->nsp_dlist_result_info.mem_handle;

            memset(&pPgn_srh_ssn->nsp_dlist_result_info, 0x00, sizeof(NAV_SRH_PGN_LIST_INFO));

            NAV_LOG_LOW_REPORT((
                            NAV_TRACE_INFO_LOW_REPORT,
                            "Results received:[%d], Putput list[%p]",
                            *pNum_elems,
                            *output_result_list));
        }
        else
        {
            NAV_Plugin_INT_ResetDListInfo(pPgn_srh_ssn);
        }

        NAV_Plugin_Mgr_LeaveSearchSession(pPgn_srh_ssn);
    }

    NAV_LOG_EXIT();

    return gsa_pgn_status;
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_Start_Search
*
******************************************************************************/
/*!
*  \brief: This is an interface function to GSA to start search on UPnP device based on certain
*            criteria.
*
*  \param[in]: reg_plugin_hdl:  The registration handle of plugin instance on whcih to start search.
*                    criteria_bag:      The handle of parameter bag which contans the searhc parameters.
*                    search_source:  The source for which the search is intended.
*                    status_notify_cb:The CB function of GSA to be called to notify the search status.
*                    user_ctxt:          The context of user which has initiated the search.
*  \param[out]: pSearch_handle: The search handle returned to GSA.
*
*  \return: GSA_PLUGIN_STATUS: Whether search start is success or failure.
******************************************************************************/
static GSA_PLUGIN_STATUS NAV_Plugin_Start_Search(
                                        NAV_IN     GSA_PLUGIN_HANDLE reg_plugin_hdl,
                                        NAV_IN     GSA_PARAMETER_BAG criteria_bag,
                                        NAV_IN     GSA_SEARCH_SOURCE search_source,
                                        NAV_OUT    GSA_PLUGIN_SEARCH_HANDLE *pSearch_handle,
                                        NAV_IN     GSA_PLUGIN_CB_SEARCH_STATUS_NOTIFY_FN status_notify_cb,
                                        NAV_IN     GSA_PLUGIN_USER_CTX user_ctxt)
{
    GSA_PLUGIN_STATUS nav_plugin_status = GSA_PLUGIN_STATUS_NOT_OK;
    NAV_SRH_PGN_SEARCH_SESSION  *psearch_session = NULL;
    NAV_SRH_PGN_INSTANCE* pPgn_instance = NULL;
    BOOLEAN pgn_found_status = FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_Start_Search");
    NAV_LOG_ENTRY();

    do
    {
        /*Get the plugin instance that belongs to this validation*/
        pgn_found_status =  NAV_Plugin_Mgr_FetchMatchingInstance(
                                         NAV_PGN_PGNINSTANCE_COMPARE_CRITERIA_GSA_REGISTRATION_HANDLE,
                                         &reg_plugin_hdl,
                                         &pPgn_instance);
         if(pgn_found_status != TRUE)
         {
             NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                             "NAV_Plugin_Mgr_FetchMatchingInstance Found status is [%d]",
                             pgn_found_status));
             break;
         }

        /*Initialise and get unique handle for search session*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_Mgr_InitSearchSession(pPgn_instance, &psearch_session))
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "NAV_Plugin_Mgr_InitSearchSession Failure"));
            break;
        }

        NAV_LOG_LOW_REPORT((NAV_TRACE_INFO_LOW_REPORT,
                        "Search session created:0x[%x]\n",
                        psearch_session));

        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "Search session Unique handle created: VALUE:0x[%x]",
                        psearch_session->pgn_srh_session_handle));

        /*Initialise some values passed in start search function call to be used later on*/
        psearch_session->input_params                    = criteria_bag;
        psearch_session->search_user_ctxt                = user_ctxt;
        psearch_session->nsp_nav_search_status_notify_cb = status_notify_cb;

        if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_InitSearchSsnFieldsFromGSAParambag(
                                                                            criteria_bag,
                                                                            psearch_session))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "Failed to initialise search ssn fields from GSA parambag"));
            break;
        }

        /*Create NAV side parambag*/
        if(PARAMBAG_STATUS_OK != PARAMBAG_API_Create(&psearch_session->nsp_nav_search_parambag))
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "PARAMBAG_API_Create Failure"));
            break;
        }

        if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_SetSearchParamsInNAVParamBag(
                                                        search_source,
                                                        psearch_session,
                                                        psearch_session->nsp_nav_search_parambag))
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Setting search params in parambag Failure"));
            break;
        }

        /*Form NAV search request: Cache threshold is the number of resutls we want in navlist*/
        if(NAV_PGN_STATUS_OK != NAV_Plugin_INT_FormAndSendNAVSearchRequest(
                                    NAV_SRH_PGN_QUERY_TYPE_SEARCH,
                                    psearch_session,
                                    NAV_SEARCH_QUERY_START_INDX,
                                    NAV_Plugin_INT_GetSearchQueryRequiredNumofResults(psearch_session)))
        {
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Request Send to Navigator FAILED"));
            break;
        }

        psearch_session->search_ssn_state.search_query_state.query_state.searchq_state
                                                = NAV_PLUGIN_SEARCH_QUERY_STATE_IN_PROGRESS;

        nav_plugin_status = GSA_PLUGIN_STATUS_OK;

        *pSearch_handle = psearch_session->pgn_srh_session_handle;

    }while(0);

    if(pPgn_instance != NULL)
    {
        NAV_Plugin_Mgr_LeavePluginInstance(pPgn_instance);
    }

    NAV_LOG_EXIT();

    return(nav_plugin_status);
}


/****************************************************************************
*
*  Function Name : NAV_Plugin_ValidateCriteria
*
******************************************************************************/
/*!
*  \brief: This function validates if the plugin instance would be able to support the search as
*           requested by user.
*
*  \param[in]:reg_plugin_hdl:  The registration handle of plugin instance on whcih to validate.
*                   criteria_bag:      The handle of parameter bag which contains the search parameters.
*                   psearch_source: Input-sources for which the validation has to be done
*                   validation_type:  Search type for which validation has to be done
*  \param[out]: None
*  \return: validation_success: Whether validated or not.
*
******************************************************************************/
static GSA_PLUGIN_STATUS NAV_Plugin_ValidateCriteria(
                                                NAV_IN  GSA_PLUGIN_HANDLE reg_plugin_hdl,
                                                NAV_IN  GSA_PARAMETER_BAG criteria_bag,
                                                NAV_IN  GSA_SEARCH_SOURCE *psearch_source,
                                                NAV_IN  GSA_VALIDATION_TYPE validation_type)
{
    NAV_SRH_PGN_INSTANCE* pgn_instance = NULL;
    BOOLEAN validation_success = FALSE;
    BOOLEAN pgn_found_status = FALSE;

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_ValidateCriteria");
    NAV_LOG_ENTRY();

    do
    {
        /*High level validation*/
        /*validation_type must be search; autocomplete is not supported*/
        if(validation_type != GSA_VALIDATION_TYPE_SEARCH)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "This validation type not supported by plugin"
                            "validation type[%d]",
                            validation_type));
            break;
        }

        /*Search source ALL will not work*/
        if(FALSE == NAV_Plugin_INT_ValidateSearchSource(*psearch_source))
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "This Search source/ validation type not supported by plugin"
                            "search_source[%d]",
                            *psearch_source));
            break;
        }

       /*Get the plugin instance that belongs to this validation*/
       pgn_found_status =  NAV_Plugin_Mgr_FetchMatchingInstance(
                                        NAV_PGN_PGNINSTANCE_COMPARE_CRITERIA_GSA_REGISTRATION_HANDLE,
                                        &reg_plugin_hdl,
                                        &pgn_instance);
        if(pgn_found_status != TRUE)
        {
            NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                            "NAV_Plugin_Mgr_FetchMatchingInstance Found status is [%d]",
                            pgn_found_status));
            break;
        }
#ifndef ENABLE_MR_DVR_CLIENT_PH2
        /*MRDVR Phase 1.5*/
        if(TRUE != NAV_Plugin_INT_ValidateServerURIList(pgn_instance, criteria_bag))
        {/*Validation has failed for server UDN*/
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Validation failure fopr server UDN"));
            break;
        }
#else
        /*MRDVR Phase 2*/
        if(pgn_instance->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MEDIASHARE)
        {
            if(TRUE != NAV_Plugin_INT_ValidateServerURIList(pgn_instance, criteria_bag))
            {/*Validation has failed for server UDN*/
                NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,"Validation failure fopr server UDN"));
                break;
            }
        }
#endif


        if(TRUE != NAV_Plugin_INT_ValidateContentIdentifierUDN(pgn_instance, criteria_bag))
        {/*CQ01477913*/
            /*Validation has failed for group settings*/
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Validation failure for Contetn Identifier"));
            break;
        }

        if(TRUE != NAV_Plugin_INT_ValidateSearchAssetTypes(pgn_instance, criteria_bag))
        {
            /*Validation has failed for search asset types*/
            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Validation failure fopr search asset types"));
            break;
        }

        if(TRUE != NAV_Plugin_INT_ValidateSearchCriteria(pgn_instance, criteria_bag))
        {
            /*Validation has failed for server UDN*/

            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Validation failure fopr search criteria"));
            break;
        }

        if(TRUE != NAV_Plugin_INT_ValidateSortCriteria(pgn_instance, criteria_bag))
        {
            /*Validation has failed for server UDN*/

            NAV_LOG_CRITICAL((NAV_TRACE_INFO_CRITICAL,
                            "Validation failure fopr Sort criteria"));
            break;
        }

        validation_success = TRUE;
    }while(0);

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                "GSA_NAV_Plugin_ValidateCriteria exit with plugin status:[%d]",
                validation_success));

    if(pgn_instance)
    {
        NAV_Plugin_Mgr_LeavePluginInstance(pgn_instance);
    }


    NAV_LOG_EXIT();

    if(validation_success == TRUE)
    {
         return GSA_PLUGIN_STATUS_OK;
    }
    else
    {
        return GSA_PLUGIN_STATUS_NOT_OK;
    }

}


/****************************************************************************
*
*  Function Name : NAV_Plugin_RegisterPluginInstanceWithGSA
*
******************************************************************************/
/*!
*  \brief: This function registers the plugin instance with GSA. Henceforth, search can be initiated
*            on this plugin instance.
*
*  \param[in]: nav_pgn_instance: The plugin instance to be registered.
*  \param[out]: None
*  \return:  Whether registration is success or failure.
*
******************************************************************************/
NAV_PGN_INT_STATUS NAV_Plugin_RegisterPluginInstanceWithGSA(
                            NAV_IN  NAV_SRH_PGN_INSTANCE* nav_pgn_instance)
{
    NAV_PGN_INT_STATUS int_status = NAV_PGN_STATUS_NOT_OK;
    GSA_PLUGIN_CLASS   nav_plugin_class = {{0}};

    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_RegisterPluginInstanceWithGSA");
    NAV_LOG_ENTRY();

    /*This function is supposed to be called from one task only. SO no semaphore protection is put*/

    if(nav_pgn_instance->server_type == NAV_PGN_INSTANCE_MGR_SERVERTYPE_MEDIASHARE)
    {
        nav_plugin_class.plugin_capability.sources_supported = GSA_SEARCH_SOURCE_DLNA;
    }
    else
    {
        nav_plugin_class.plugin_capability.sources_supported = GSA_SEARCH_SOURCE_DVR | GSA_SEARCH_SOURCE_GROUP;
    }
    /*ULive01707684: Development changes in accordance to GSA for Plugin Selection logic enhn */
    nav_plugin_class.plugin_capability.source_flags = GSA_PLUGIN_SOURCE_FLAGS_HOME_NETWORK;

    nav_plugin_class.plugin_capability.source_ordering_capability = GSA_PLUGIN_SOURCE_ORDERING_SUPPORTED;
    nav_plugin_class.xCriteria_validationInterface = NULL;
    nav_plugin_class.xSearchStartInterface = NULL;

    nav_plugin_class.xCriteriaValidationExInterface = NAV_Plugin_ValidateCriteria;
    nav_plugin_class.xCreateAutoCompleteSession    = GSA_NAV_Plugin_Create_AutocompleteSession;
    nav_plugin_class.xAutoCompleteStartInterface   = GSA_NAV_Plugin_Start_AutocompleteSession;
    nav_plugin_class.xAutoCompleteStopInterface    = GSA_NAV_Plugin_Stop_AutocompleteSession;
    nav_plugin_class.xDestroyAutoCompleteSession   = GSA_NAV_Plugin_Destroy_AutocompleteSession;
    nav_plugin_class.xSearchStartExInterface       = NAV_Plugin_Start_Search;
    nav_plugin_class.xStopSearchInterface          = NAV_Plugin_Stop_Search;
    nav_plugin_class.xExpandResultsInterface       = GSA_NAV_Plugin_ExpandSearchResults;
    nav_plugin_class.xRetrieveResultsInterface     = NAV_Plugin_RetrieveSearchResults;
    nav_plugin_class.xCloseSearchInterface         = NAV_Plugin_Close_Search;

    if(GSA_API_STATUS_OK != GSA_PLUGINMGR_API_Register(&nav_plugin_class, &(nav_pgn_instance->pgn_reg_handle)))
    {
        NAV_LOG_WARNING((NAV_TRACE_INFO_WARNING,
                    "GSA_PLUGINMGR_API_Register FAILED:for plugin instance[0x%x]",
                    nav_pgn_instance));
    }
    else
    {
        int_status = NAV_PGN_STATUS_OK;
        NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                        "NAV_SRH_Plugin_Init SUCCESSFUL; Plugin registered with GSA: "
                        "Registration handle:0x[%x]",
                        nav_pgn_instance->pgn_reg_handle));
    }


    NAV_LOG_EXIT();

    return int_status;
}

/****************************************************************************
*
*  Function Name : NAV_Plugin_DeRegisterPluginInstanceWithGSA
*
******************************************************************************/
/*!
*  \brief: This function de-registers the plugin instance with GSA. Henceforth, search cannot be
*            initiated on this plugin instance.
*
*  \param[in]: pPgn_instance: The plugin instance to be de-registered.
*  \param[out]: None
*  \return:  None.
*******************************************************************************/
void NAV_Plugin_DeRegisterPluginInstanceWithGSA(
                        NAV_IN  NAV_SRH_PGN_INSTANCE* pPgn_instance)
{
    NAV_LOG_DECLARE_FUNCTION("NAV_Plugin_DeRegisterPluginInstanceWithGSA");
    NAV_LOG_ENTRY();

    NAV_LOG_HIGH_REPORT((NAV_TRACE_INFO_HIGH_REPORT,
                    "Going to deregster plugin instance:0x[%x]",
                    pPgn_instance->pgn_reg_handle));

    (void)GSA_PLUGINMGR_API_Deregister(pPgn_instance->pgn_reg_handle);

    NAV_LOG_EXIT();

}





