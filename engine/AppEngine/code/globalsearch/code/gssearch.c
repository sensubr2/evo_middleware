/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for Global Search Module           *
*  File Name           :  gssearch.c                                          *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Global Search                *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/* Std includes */
#include "type.h"

#ifdef FEATURE_GLOBAL_SEARCH
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apidld.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "gsa_types.h"
#include "gsa_api.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "purchase.h"
#include "xtvsim.h"
#include "globalsearch.h"
#include "gssearch.h"
#include "gsinternal.h"
#include "gsresultmap.h"
#include "gsutil.h"
#include "cmc_util.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "clientdef.h"

#ifdef FEATURE_AMS
#include "amsdata.h"
#endif


/*For Logger*/
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#ifdef ACQ_CMDC_SRV_ID_IN_NON_IP_FE
extern STATUS CAL_GetCMDCServiceIDFromServiceRef(const SERVICE_REF *service_ref, UBYTE* cmdc_service_id, ULONG* size);
#endif

#ifndef  DEPRECATED_CHANNEL_FILTER_SUPPORT
/* Local macro to indicate string length of service ID */
#define MAX_SERVICE_ID_STRING_LEN  16
#endif

/*************************** Static Data **************************************/
static SEARCH_SESSION_INFO_LIST f_search_session_list;

/****************************Static Functions Declaration *********************/
static void AddToSearchSessionList(_in_ SEARCH_SESSION_INFO *session_info);

static void RemoveFromSearchSessionList(_in_ USHORT session_index);

static GS_STATUS GetSearchSessionIndex(_in_ ULONG session_handle, _out_ USHORT *session_index);

static GSA_API_STATUS GsaSearchNotifyStatusClbk(_in_ GSA_OPERATION_HANDLE search_handle,
    _in_ GSA_SEARCH_RESPONSE search_response, _in_ GSA_PARAMETER_BAG param_bag,
    _in_ GSA_USER_COOKIE user_ctx);

static GSA_API_STATUS GsaSearchRetrieveResultsClbk (_in_ GSA_OPERATION_HANDLE search_handle,
    _in_ GSA_RESULT_SYSTEM_DLIST result_list, _in_ GSA_SEARCH_RESULT_RETRIEVAL_STATUS status,
    _in_ uint32_t start_index, _in_ uint32_t num_result_elems,
    _in_ GSA_PARAMETER_BAG param_bag, _in_ GSA_USER_COOKIE user_ctx);

static GSA_API_STATUS GsaSearchExpandResultsClbk (_in_ GSA_OPERATION_HANDLE search_handle,
    _in_ GSA_RESULT_SYSTEM_DLIST expanded_list, _in_ GSA_SEARCH_RESULT_EXPAND_STATUS status,
    _in_ uint32_t num_result_elems, _in_ GSA_USER_COOKIE user_ctx);

static GSA_API_STATUS GsaSearchStopClbk (_in_ GSA_OPERATION_HANDLE search_handle,
    _in_ GSA_SEARCH_STOP_STATUS status, _in_ GSA_USER_COOKIE user_ctx);

static GSA_API_STATUS GsaSearchCloseClbk(_in_ GSA_OPERATION_HANDLE search_handle,
    _in_ GSA_SEARCH_CLOSE_STATUS status, _in_ GSA_USER_COOKIE user_ctx);

static GS_STATUS SearchStartOperationHandler(_in_ AP_PL_SEARCH_STATUS_EVENT *start_pl);

static GS_STATUS SearchStopOperationHandler(_in_ AP_PL_SEARCH_STOP_EVENT *stop_pl);

static GS_STATUS SearchCloseOperationHandler(_in_ AP_PL_SEARCH_CLOSE_EVENT *close_pl);

static GS_STATUS SearchRetrieveOperationHandler(_in_ AP_PL_SEARCH_RETRIEVE_EVENT *retrieve_pl);

static GS_STATUS SearchExpandOperationHandler(_in_ AP_PL_SEARCH_EXPAND_EVENT *expand_pl);

static void DestroySearchResultList(_in_ GSA_RESULT_SYSTEM_DLIST *result_list,
    _in_ ULONG *num_of_results);

static GSA_API_STATUS SetSearchParameters(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ GLOBAL_SEARCH_FILTER* filter, _in_ GSA_SORT_CRITERIA_LIST *sort_criteria);

static GS_STATUS ResetGlobalSearchResultIndex(_in_ ULONG session_handle);

static void NotifySearchStatus( _in_ SEARCH_STATUS status, _in_ ULONG session_handle,
    _in_ USHORT session_index);

static GS_STATUS SetClassificationKeys(_in_out_ GSA_CLASSIFICATION_KEY_LIST *classification_key_list,
    _in_ GLOBAL_SEARCH_FILTER *filter,_in_ UBYTE *lang);

static GS_STATUS UpdateSearchFailureResponse(_in_ GSA_OPERATION_HANDLE search_handle,
    _in_ GSA_SEARCH_RESPONSE gsa_search_response);

#ifdef FEATURE_GSA_PURCHASE_HISTORY
static GS_STATUS SetDeviceAddressingInfo(_in_out_ GSA_DEVICE_ADDR *device_info,
    _in_ GLOBAL_SEARCH_FILTER *filter, _in_ UBYTE* lang);
#endif

#ifdef FEATURE_AMS
static void logAMSDataForSearch(UBYTE* search_string);
#endif


/*******************************************************************************
               FUNCTIONS USED INTERNALLY WITH IN GLOBALSEARCH MODULE
*******************************************************************************/
GS_STATUS GSSEARCH_SearchStart(_in_ GLOBAL_SEARCH_FILTER* filter,
    _in_ GSA_SORT_CRITERIA_LIST *sort_criteria, _out_ ULONG *search_handle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    SEARCH_PARAM_BAG param_bag;
    SEARCH_SESSION_INFO session_info = {0};

    EPGE_ENTRY_DBG(("GSSEARCH_SearchStart"));

    if ((filter == NULL) || (search_handle == NULL) || (sort_criteria == NULL) ||
        ((sort_criteria->num_sort_criterion == 0) &&
        (GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH != filter->search_type)))
    {
        EPGE_ERROR_DBG(("GSSEARCH_SearchStart: NULL parameters passed."));
        EPGE_EXIT_DBG(("GSSEARCH_SearchStart"));
        return GS_STATUS_INVALID_PARAM;
    }

#ifndef ENABLE_EMD_SUPPORT
    if (((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_RESULT_ELEMENT_TYPE)
        == FILTER_MASK_RESULT_ELEMENT_TYPE))
    {
        /* Currently Grid Request is not supported in Non EMD Support Flow */
        if ((filter->result_element_type == GS_RESULT_ELEMENT_TYPE_GRID_ITEM) &&
            (filter->grid_item_type == RESULT_ELEMENT_GRID_ITEM_TYPE_SERVICE) )
        {
            return GS_STATUS_INVALID_PARAM;
        }
    }
#endif

    if (f_search_session_list.no_of_active_sessions < GSA_MAX_SEARCH_SESSIONS)
    {
        /* 1. Create param bag.
           2. Set the search params.
           3. Start the search.
           4. If return status of step 3 is GSA_API_STATUS_OK, save the session info. */
        memset((void *)&param_bag, 0, sizeof(SEARCH_PARAM_BAG));

        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag.param_bag_handle);
        EPGE_DBG(("GSSEARCH_SearchStart: Param bag handle: [%x] gsa_status: [%x]",
            param_bag.param_bag_handle, gsa_status));

        if (gsa_status == GSA_API_STATUS_OK)
        {
            gsa_status = SetSearchParameters(&param_bag, filter, sort_criteria);
            EPGE_DBG(("GSSEARCH_SearchStart: SetSearchParameters() return gsa_status: [%d]", gsa_status));

            if (gsa_status == GSA_API_STATUS_OK)
            {
                gsa_status = GSA_API_SearchStart(param_bag.param_bag_handle,
                    (GSA_OPERATION_HANDLE *)search_handle, GsaSearchNotifyStatusClbk,
                    (GSA_USER_COOKIE)SEARCH_OPERATION_START);

                EPGE_DBG(("GSSEARCH_SearchStart: GSA_API_SearchStart: gsa_status = [%x]  search_op_handle = [%x]",
                        gsa_status, *search_handle));

                if (gsa_status == GSA_API_STATUS_OK)
                {
                #ifdef FEATURE_AMS
                    logAMSDataForSearch(filter->search_string);
                #endif
                    session_info.param_bag_handle = param_bag.param_bag_handle;
                    session_info.session_handle = *search_handle;
                    session_info.is_session_destroyed = FALSE;
                    EPGE_DBG(("GSSEARCH_SearchStart: AddToSearchSessionList() param_bag handle: [%x] session_handle: [%x]",
                        param_bag.param_bag_handle, session_info.session_handle));

                    AddToSearchSessionList(&session_info);
                }
                else
                {
                    GSA_PARAMMGR_API_ParameterBagDestroy(param_bag.param_bag_handle);
                    EPGE_ERROR_DBG(("GSSEARCH_SearchStart: GSA_API_SearchStart() Failed. gsa_status: [%x]",
                        gsa_status));
                }
            }
            else
            {
                GSA_PARAMMGR_API_ParameterBagDestroy(param_bag.param_bag_handle);
                EPGE_ERROR_DBG(("GSSEARCH_SearchStart: Setting parameters into param bag failed."));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("GSSEARCH_SearchStart: Param Bag Creation failed. Returned gsa_status: [%x]",
                gsa_status));
        }
        /* Convert the gsa status to the corresponding engine status. */
        status = GSUTIL_ConvertGsaToEngineStatus(gsa_status);
    }
    else
    {
        EPGE_ERROR_DBG(("GSSEARCH_SearchStart: [%d] Number of search session reached.",
            GSA_MAX_SEARCH_SESSIONS));
        status = GS_STATUS_NUM_OF_SESSIONS_EXCEEDED;
    }

    EPGE_DBG(("GSSEARCH_SearchStart: return status: [%d]", status));
    EPGE_EXIT_DBG(("GSSEARCH_SearchStart"));

    return status;
}

#ifdef FEATURE_AMS
static void logAMSDataForSearch(UBYTE* search_string) {
    STATUS          ams_status = ERROR;
    AMS_DATA_BUCKET data       = {{0}};

    data.ams_log_info.data_type = AMS_DATA_TYPE_SEARCH;
    data.ams_log_info.action_id = AMS_ACTION_ID_VIEWED;
    memcpy(&data.data_set.epg_data.private_data,
                search_string,strlen(search_string));
    data.data_set.epg_data.length  = strlen(search_string);

    ams_status = AMSDATA_MakePayloadAndLog(&data);
    EPGE_DBG(("GSSEARCH_SearchStart: AMSDATA_MakePayloadAndLog:status[%d]",
                  ams_status));
}
#endif

GS_STATUS GSSEARCH_SearchStop(_in_ ULONG search_handle)
{
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("GSSEARCH_SearchStop"));

    if (search_handle == GSA_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("GSSEARCH_SearchStop: Invalid handle passed."));
        EPGE_EXIT_DBG(("GSSEARCH_SearchStop"));
        return GS_STATUS_NOT_OK;
    }

    gsa_status = GSA_API_SearchStop((GSA_OPERATION_HANDLE)search_handle,
        GsaSearchStopClbk, (GSA_USER_COOKIE)SEARCH_OPERATION_STOP);

    EPGE_DBG(("GSSEARCH_SearchStop: GSA_API_SearchStop: gsa_status = [%x] search_handle = [%x]",
            gsa_status, search_handle));

    EPGE_EXIT_DBG(("GSSEARCH_SearchStop"));

    return GSUTIL_ConvertGsaToEngineStatus(gsa_status);
}

GS_STATUS GSSEARCH_Destroy(_in_ ULONG search_handle)
{
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;

    EPGE_ENTRY_DBG(("GSSEARCH_Destroy"));

    if (search_handle == GSA_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("GSSEARCH_Destroy: Invalid handle passed."));
        EPGE_EXIT_DBG(("GSSEARCH_Destroy"));
        return GS_STATUS_NOT_OK;
    }

    status = GetSearchSessionIndex(search_handle, &session_index);
    EPGE_DBG(("GSSEARCH_Destroy: session_handle: [%x] session_index: [%x] status: [%d]",
        search_handle, session_index, status));

    if (status == GS_STATUS_OK)
    {
        DestroySearchResultList(&f_search_session_list.session_info[session_index].result_list,
            &f_search_session_list.session_info[session_index].num_result_elems);

        gsa_status = GSA_API_SearchClose((GSA_OPERATION_HANDLE)search_handle,
            GsaSearchCloseClbk, (GSA_USER_COOKIE)SEARCH_OPERATION_DESTROY);

        /* Destroy the cloned description */
       SYSTEMSTRING_Destroy(f_search_session_list.session_info[session_index].search_failure_response.search_error_description);

        /* Update the destroy requested flag, so no notification other than
           destroy reaches application if pending any. */
        f_search_session_list.session_info[session_index].is_session_destroyed = TRUE;

        EPGE_DBG(("GSSEARCH_Destroy: GSA_API_SearchClose: gsa_status = [%x] search_handle = [%x]",
                gsa_status, search_handle));
        status = GSUTIL_ConvertGsaToEngineStatus(gsa_status);
    }

    EPGE_EXIT_DBG(("GSSEARCH_Destroy"));

    return status;
}

GS_STATUS GSSEARCH_RetrieveResults(_in_ ULONG session_handle,
    _in_ ULONG num_of_elements, _in_ ULONG retrieval_flag,
    _in_ LONG skip_count)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    USHORT session_index = 0;
    GSA_RETRIEVAL_CONFIG gsa_retrieval_config = {0,};

    EPGE_ENTRY_DBG(("GSSEARCH_RetrieveResults"));

    if (session_handle == GSA_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("GSSEARCH_RetrieveResults: Invalid handle passed."));
        EPGE_EXIT_DBG(("GSSEARCH_RetrieveResults"));
        return status;
    }

    EPGE_DBG(("GSSEARCH_RetrieveResults: session_handle = [%x]"
        " retrieval_flag = [%u] num_of_elements = [%u]", session_handle,
        retrieval_flag, num_of_elements));
    EPGE_DBG(("GSSEARCH_RetrieveResults: skip count = [%d]", skip_count));

    status = GetSearchSessionIndex(session_handle, &session_index);
    EPGE_DBG(("GSSEARCH_RetrieveResults: session_handle: [%x] session_index: [%x] status: [%d]",
        session_handle, session_index, status));

    if (status == GS_STATUS_OK)
    {
        if (f_search_session_list.session_info[session_index].is_retrieval_in_progress == TRUE)
        {
            EPGE_DBG(("GSSEARCH_RetrieveResults: List retrieval in progress."));

            status = GS_STATUS_LIST_RETRIEVAL_IN_PROGRESS;
        }
        else
        {
            /* Search is not in progress. Hence release the DLIST if not already
               done so. */
            DestroySearchResultList(&f_search_session_list.session_info[session_index].result_list,
                &f_search_session_list.session_info[session_index].num_result_elems);

            if (retrieval_flag == FIRST_PAGE)
            {
                status = ResetGlobalSearchResultIndex(session_handle);

                EPGE_DBG(("GSSEARCH_RetrieveResults: ResetGlobalSearchResultIndex() returned status: [%d]",
                    status));
                gsa_retrieval_config.retrieve_direction =
                    GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT;
            }
            else
            {
                /* Next or previous page is requested. */
                gsa_retrieval_config.retrieve_direction =
                    ((retrieval_flag == NEXT_PAGE) ? GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_NEXT :
                        GSA_SEARCH_RESULT_RETRIEVE_DIRECTION_PREV);
            }

            if (status == GS_STATUS_OK)
            {
                gsa_retrieval_config.num_elements = num_of_elements;
                gsa_retrieval_config.skip_count = skip_count;

                gsa_status = GSA_API_SearchRetrieveResultsWithSkip((GSA_OPERATION_HANDLE)session_handle,
                    &gsa_retrieval_config, GsaSearchRetrieveResultsClbk,
                    (GSA_USER_COOKIE)SEARCH_OPERATION_LIST_RETRIEVE);

                EPGE_DBG(("GSSEARCH_RetrieveResults: GSA_API_SearchRetrieveResults: gsa_status = [%x]",
                    gsa_status));

                if (gsa_status == GSA_API_STATUS_OK)
                {
                    /* Update the flag indicating the retrieval is in progress. Hence block the successive
                       calls to this method untill retrieve notification is not recieved. */
                    f_search_session_list.session_info[session_index].is_retrieval_in_progress = TRUE;
                }
                else
                {
                    EPGE_ERROR_DBG(("GSSEARCH_RetrieveResults: GSA_API_SearchRetrieveResults() FAILED. gsa_status: [%x]",
                        gsa_status));
                }
                status = GSUTIL_ConvertGsaToEngineStatus(gsa_status);
            }
            else
            {
                EPGE_ERROR_DBG(("GSSEARCH_RetrieveResults: Reset Index failed."));
            }
        }
    }

    EPGE_DBG(("GSSEARCH_RetrieveResults: status = [%d]", status));
    EPGE_EXIT_DBG(("GSSEARCH_RetrieveResults"));

    return status;
}

GS_STATUS GSSEARCH_ExpandResults(_in_ UBYTE *search_language, _in_ ULONG session_handle,
    _in_ UBYTE *collapse_id, _in_ ULONG source)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    USHORT session_index = 0;
    SYSTEMSTRING_Handle collapse_id_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEM_STATUS sys_status = SYSTEMSTRING_STATUS_OK;

    EPGE_ENTRY_DBG(("GSSEARCH_ExpandResults"));

    if ((session_handle == GSA_INVALID_HANDLE) || (search_language == NULL) || (collapse_id == NULL))
    {
        EPGE_ERROR_DBG(("GSSEARCH_ExpandResults: Invalid parameters passed."));
        EPGE_EXIT_DBG(("GSSEARCH_ExpandResults"));
        return GS_STATUS_INVALID_PARAM;
    }

    EPGE_DBG(("GSSEARCH_ExpandResults: session_handle = [%x] collapse_id = [%s] source = [%x] search_language = [%s]",
            session_handle, collapse_id, source, search_language));

    status = GetSearchSessionIndex(session_handle, &session_index);
    EPGE_DBG(("GSSEARCH_ExpandResults: session_handle: [%x] session_index: [%u] status: [%d]",
        session_handle, session_index, status));

    if (status == GS_STATUS_OK)
    {
        DestroySearchResultList(&f_search_session_list.session_info[session_index].result_list,
            &f_search_session_list.session_info[session_index].num_result_elems);

        if (f_search_session_list.session_info[session_index].is_retrieval_in_progress == TRUE)
        {
            EPGE_DBG(("GSSEARCH_ExpandResults: List retrieval in progress."));

            status = GS_STATUS_LIST_RETRIEVAL_IN_PROGRESS;
        }
        else
        {
            status = ENGAPICmcUtilCreateSystemString(collapse_id, search_language, strlen((const char *)collapse_id), &collapse_id_handle);
            if (status == GS_STATUS_OK)
            {
                gsa_status = GSA_API_SearchExpandResults((GSA_OPERATION_HANDLE)session_handle,
                    (GSA_GROUP_ID)collapse_id_handle, GSUTIL_GetGSASourceMaskFromEngineSourceMask(source),
                    GsaSearchExpandResultsClbk, (GSA_USER_COOKIE)SEARCH_OPERATION_LIST_EXPAND);

                EPGE_DBG(("GSSEARCH_ExpandResults: GSA_API_SearchExpandResults: gsa_status = [%x]"
                    " GSUTIL_ConvertGsaToEngineStatus: status = [%x]", gsa_status, status));

                if (gsa_status == GSA_API_STATUS_OK)
                {
                    /* Update the flag indicating the retrieval is in progress. Hence block the successive
                       calls to this method untill retrieve notification is not recieved. */
                    f_search_session_list.session_info[session_index].is_retrieval_in_progress = TRUE;
                }
                else
                {
                    EPGE_ERROR_DBG(("GSSEARCH_ExpandResults: GSA_API_SearchExpandResults() FAILED. gsa_status: [%x]",
                        gsa_status));
                }
                status = GSUTIL_ConvertGsaToEngineStatus(gsa_status);
            }
            else
            {
                EPGE_ERROR_DBG(("GSSEARCH_ExpandResults: ENGAPICmcUtilCreateSystemString() FAILED. status: [%x]",
                    status));
            }
            sys_status = SYSTEMSTRING_Destroy(collapse_id_handle);
            if (sys_status != SYSTEMSTRING_STATUS_OK)
            {
                EPGE_ERROR_DBG(("GSSEARCH_ExpandResults: SYSTEMSTRING_Destroyfailed for collapse_id String: sys_status[%x]",
                    sys_status));
            }
        }
    }

    EPGE_DBG(("GSSEARCH_ExpandResults: status = [%d]", status));
    EPGE_EXIT_DBG(("GSSEARCH_ExpandResults"));

    return status;
}

GS_STATUS GSSEARCH_GetResultCount(_in_ ULONG search_handle,
    _out_ ULONG* num_of_elements)
{
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("GSSEARCH_GetResultCount"));

    if ((search_handle == GSA_INVALID_HANDLE) ||(num_of_elements == NULL))
    {
        EPGE_ERROR_DBG(("GSSEARCH_GetResultCount: Invalid parameter passed."));
        EPGE_EXIT_DBG(("GSSEARCH_GetResultCount"));
        return GS_STATUS_NOT_OK;
    }

    gsa_status = GSA_API_SearchGetResultCount((GSA_OPERATION_HANDLE)search_handle,
        (uint32_t *)num_of_elements);

    EPGE_DBG(("GSSEARCH_GetResultCount:GSA_API_SearchGetResultCount: gsa_status = [%x] num_of_elements = [%u]",
            gsa_status, *num_of_elements));

    EPGE_EXIT_DBG(("GSSEARCH_GetResultCount"));

    return GSUTIL_ConvertGsaToEngineStatus(gsa_status);
}

GS_STATUS GSSEARCH_GetSearchListSize(_in_ ULONG session_handle, _out_ USHORT *list_size)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT count = 0;

    EPGE_ENTRY_DBG(("GSSEARCH_GetSearchListSize"));

    if ((session_handle == GSA_INVALID_HANDLE) || (list_size == NULL))
    {
        EPGE_DBG(("GSSEARCH_GetSearchListSize: Invalid parameters passed."));
        EPGE_EXIT_DBG(("GSSEARCH_GetSearchListSize"));
        return status;
    }

    status = GetSearchSessionIndex(session_handle, &count);
    EPGE_DBG(("GSSEARCH_GetSearchListSize: session_handle: [%x] count: [%u] status: [%d]",
        session_handle, count, status));

    if (status == GS_STATUS_OK)
    {
        *list_size = f_search_session_list.session_info[count].num_result_elems;
        EPGE_DBG(("GSSEARCH_GetSearchListSize: list_size: [%d]",
            *list_size));
    }
    else
    {
        EPGE_ERROR_DBG(("GSSEARCH_GetSearchListSize: Session does not exist for the passed session handle. "));
    }
    EPGE_DBG(("GSSEARCH_GetSearchListSize: return status: [%d]", status));
    EPGE_EXIT_DBG(("GSSEARCH_GetSearchListSize"));

    return status;
}

GS_STATUS GSSEARCH_GetResultSourceTypeArray(_in_ ULONG session_handle,
    _out_ CONTENT_SOURCE_TYPE *source_types, _out_ BOOLEAN *collapsed_array,
    _out_ ULONG *item_type, _in_ ULONG list_size)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;
    SEARCH_SESSION_INFO *sessn_info = NULL;
    SYSTEMUTIL_DLIST_ListNode_t temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    GSA_RESULT_ELEM *result_elem = NULL;
    ULONG counter = 0;

    EPGE_ENTRY_DBG(("GSSEARCH_GetResultSourceTypeArray"));

    if ((source_types == NULL) || (collapsed_array == NULL) || (item_type == NULL) ||
        (session_handle == GSA_INVALID_HANDLE))
    {
        EPGE_DBG(("GSSEARCH_GetResultSourceTypeArray: Invalid parameters passed."));
        EPGE_EXIT_DBG(("GSSEARCH_GetResultSourceTypeArray"));
        return status;
    }

    status = GetSearchSessionIndex(session_handle, &session_index);
    EPGE_DBG(("GSSEARCH_GetResultSourceTypeArray: session_handle: [%x] session_index: [%u] list_size: [%u] status: [%d]",
        session_handle, session_index, list_size, status));

    if (status == GS_STATUS_OK)
    {
        sessn_info = &f_search_session_list.session_info[session_index];
        EPGE_DBG(("GSSEARCH_GetResultSourceTypeArray: num_result_elems: [%d] result_list [%x]",
            sessn_info->num_result_elems, sessn_info->result_list));

        if ((sessn_info->num_result_elems > 0) &&
            (sessn_info->result_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
        {
            /* Fill the array. */
            for (counter = 0; counter < list_size; counter++)
            {
                temp_node = GSUTIL_GetNextListNode((SYSTEMUTIL_DLIST_List_t)sessn_info->result_list, temp_node);
                if (temp_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    result_elem = (GSA_RESULT_ELEM *)SYSTEMUTIL_DLIST_NodeGet(temp_node);

                    if (result_elem != NULL)
                    {
                        status |= GSUTIL_GetEngineResultTypeFromGSAResultElem(result_elem, &source_types[counter]);
                        collapsed_array[counter] = result_elem->is_collapsed;

#ifdef FEATURE_MEDIA_EXTENDER
                        if (source_types[counter] == CONTENT_SOURCE_TYPE_DLNA_ASSET)
                        {
                            item_type[counter] =
                                (ULONG) GSUTIL_ConvertGSAItemTypeToDlnaItemType(
                                result_elem->elem.dlna_info.asset_type);
                            EPGE_DBG(("GSSEARCH_GetResultSourceTypeArray: item_type: [%d]",
                            item_type[counter]));
                        }
#endif /*#ifdef FEATURE_MEDIA_EXTENDER*/

                        EPGE_DBG(("GSSEARCH_GetResultSourceTypeArray: index: [%u] source_types: [%d] collapsed_array: [%d]",
                            counter, source_types[counter], collapsed_array[counter]));
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("GSSEARCH_GetResultSourceTypeArray: result_elem is NULL"));
                        status = GS_STATUS_NOT_OK;
                        break;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("GSSEARCH_GetResultSourceTypeArray: Element not present. Cannot retrieve the result type."));
                    status = GS_STATUS_NOT_OK;
                    break;
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("GSSEARCH_GetResultSourceTypeArray: Result List is not retrieved at all."));
            status = GS_STATUS_NOT_OK;
        }
    }

    EPGE_DBG(("GSSEARCH_GetResultSourceTypeArray: return status: [%d]", status));
    EPGE_EXIT_DBG(("GSSEARCH_GetResultSourceTypeArray"));

    return status;
}

GS_STATUS GSSEARCH_GetSearchResultList(_in_ ULONG session_handle,
    _in_out_ SEARCH_RESULT_ELEM *result_array)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;
    SEARCH_SESSION_INFO *session_info = NULL;
    SYSTEMUTIL_DLIST_ListNode_t temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    GSA_RESULT_ELEM *result_elem = NULL;
    USHORT count = 0;

    EPGE_ENTRY_DBG(("GSSEARCH_GetSearchResultList"));

    if ((result_array == NULL) || (session_handle == GSA_INVALID_HANDLE))
    {
        EPGE_ERROR_DBG(("GSSEARCH_GetSearchResultList: Invalid parameters passed."));
        EPGE_EXIT_DBG(("GSSEARCH_GetSearchResultList"));
        return status;
    }

    status = GetSearchSessionIndex(session_handle, &session_index);
    EPGE_DBG(("GSSEARCH_GetSearchResultList: session_handle: [%x] session_index: [%u] status: [%d]",
        session_handle, session_index, status));

    if (status == GS_STATUS_OK)
    {
        session_info = &f_search_session_list.session_info[session_index];

        EPGE_DBG(("GSSEARCH_GetSearchResultList: num_result_elems: [%d] result_list: [%x]",
            session_info->num_result_elems, session_info->result_list));
        /* Engine needs to free the DLIST though size is 0 */
        if ((session_info->result_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) &&
            (session_info->num_result_elems > 0))
        {
            for (count = 0; count < session_info->num_result_elems; count++)
            {
                temp_node = GSUTIL_GetNextListNode((SYSTEMUTIL_DLIST_List_t)session_info->result_list,
                    temp_node);

                if (temp_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    result_elem = (GSA_RESULT_ELEM *)SYSTEMUTIL_DLIST_NodeGet(temp_node);
                    status = GSRESULTMAP_CopySearchResultElement(result_elem, &result_array[count]);
                }
                else
                {
                    EPGE_ERROR_DBG(("GSSEARCH_GetSearchResultList: temp_node is NULL."));
                    break;
                }
                if (status != GS_STATUS_OK)
                {
                    EPGE_DBG(("GSSEARCH_GetSearchResultList: GSRESULTMAP_CopySearchResultElement() status[%d]",
                        status));
                    break;
                }
            } /* End for() */
        }
        else
        {
            EPGE_ERROR_DBG(("GSSEARCH_GetSearchResultList: Insufficient results available"));
            status = GS_STATUS_NOT_OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("GSSEARCH_GetSearchResultList: Session does not exist for the passed session handle. "));
    }

    EPGE_EXIT_DBG(("GSSEARCH_GetSearchResultList"));

    return status;
}

GS_STATUS GSSEARCH_DestroySearchResultListCache(_in_ ULONG session_handle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;

    EPGE_ENTRY_DBG(("GSSEARCH_DestroySearchResultListCache"));

    if (session_handle == GSA_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("GSSEARCH_DestroySearchResultListCache: Invalid handle passed."));
        EPGE_EXIT_DBG(("GSSEARCH_DestroySearchResultListCache"));
        return status;
    }

    status = GetSearchSessionIndex(session_handle, &session_index);
    EPGE_DBG(("GSSEARCH_DestroySearchResultListCache: session_handle: [%x] session_index: [%u] status: [%d]",
        session_handle, session_index, status));

    if (status == GS_STATUS_OK)
    {
        DestroySearchResultList(&f_search_session_list.session_info[session_index].result_list,
            &f_search_session_list.session_info[session_index].num_result_elems);
    }
    else
    {
        EPGE_ERROR_DBG(("GSSEARCH_DestroySearchResultListCache: "
            " Session does not exist for the passed session handle. "));
    }

    EPGE_EXIT_DBG(("GSSEARCH_DestroySearchResultListCache"));

    return status;
}

GS_STATUS GSSEARCH_GetLastRetrievedStartIndex(_in_ ULONG search_handle,
    _out_ ULONG* start_index)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;

    EPGE_ENTRY_DBG(("GSSEARCH_GetLastRetrievedStartIndex"));

    if ((search_handle == GSA_INVALID_HANDLE) ||(start_index == NULL))
    {
        EPGE_ERROR_DBG(("GSSEARCH_GetLastRetrievedStartIndex: Invalid parameter passed."));
        EPGE_EXIT_DBG(("GSSEARCH_GetLastRetrievedStartIndex"));
        return GS_STATUS_NOT_OK;
    }

    status = GetSearchSessionIndex(search_handle, &session_index);
    EPGE_DBG(("GSSEARCH_GetLastRetrievedStartIndex: search_handle: [%x] session_index: [%u] status: [%d]",
        search_handle, session_index, status));

    if (status == GS_STATUS_OK)
    {
        *start_index = f_search_session_list.session_info[session_index].start_index;
    }

    EPGE_DBG(("GSSEARCH_GetLastRetrievedStartIndex: status = [%x] start_index = [%u]",
            status, *start_index));

    EPGE_EXIT_DBG(("GSSEARCH_GetLastRetrievedStartIndex"));
    return status;
}

void GSSEARCH_ShutDown(void)
{
    USHORT count = 0;
    SEARCH_SESSION_INFO *search_sessn_info = f_search_session_list.session_info;

    EPGE_ENTRY_DBG(("GSSEARCH_ShutDown"));

    /* Reset the search sessions. */
    EPGE_DBG(("GSSEARCH_ShutDown: Number of active sessions: [%d]", f_search_session_list.no_of_active_sessions));
    for (count = 0; count < GSA_MAX_SEARCH_SESSIONS; count++)
    {
        if ((search_sessn_info[count].session_handle != GSA_INVALID_HANDLE) &&
            search_sessn_info[count].is_session_destroyed == FALSE)
        {
            EPGE_DBG(("GSSEARCH_ShutDown: Session handle: [%d] count: [%d]",
                search_sessn_info[count].session_handle, count));
            GSSEARCH_Destroy(search_sessn_info[count].session_handle);

       }
    }
    f_search_session_list.no_of_active_sessions = 0;

    EPGE_EXIT_DBG(("GSSEARCH_ShutDown"));
}

/*******************************************************************************
                  FUNCTIONS USED INTERNALLY IN APPENGINE MODULE
*******************************************************************************/
void GSSEARCH_InitGlobals(void)
{
    EPGE_ENTRY_DBG(("GSSEARCH_InitGlobals"));

    memset((void *)&f_search_session_list, 0, sizeof(SEARCH_SESSION_INFO_LIST));

    EPGE_EXIT_DBG(("GSSEARCH_InitGlobals"));
}

GS_STATUS GSSEARCH_Handler(_in_ ULONG event, _in_ void* payload)
{
    AP_PL_GLOBALSEARCH_EVENT *search_payload = (AP_PL_GLOBALSEARCH_EVENT*)payload;
    GS_STATUS status = GS_STATUS_NOT_OK;

    if (search_payload != NULL)
    {
        switch (search_payload->search_operation)
        {
        case SEARCH_OPERATION_START:
            status = SearchStartOperationHandler(&(search_payload->data.pl_search_status));
            break;

        case SEARCH_OPERATION_STOP:
            status = SearchStopOperationHandler(&(search_payload->data.pl_search_stop));
            break;

        case SEARCH_OPERATION_DESTROY:
            status = SearchCloseOperationHandler(&(search_payload->data.pl_search_close));
            break;

        case SEARCH_OPERATION_LIST_RETRIEVE:
            status = SearchRetrieveOperationHandler(&(search_payload->data.pl_search_retrieve));
            break;

        case SEARCH_OPERATION_LIST_EXPAND:
            status = SearchExpandOperationHandler(&(search_payload->data.pl_search_expand));
            break;

        default:
            break;
        }
    }

    return status;
}

GS_STATUS GSASEARCH_GetFailureResponse(_in_ ULONG session_handle, _out_ SEARCH_FAILURE_RESPONSE *search_failure_response)
{
    GS_STATUS status = GS_STATUS_OK;
    USHORT session_index = 0;

    if ((GSA_INVALID_HANDLE == session_handle) || (NULL == search_failure_response))
    {
        EPGE_ERROR_DBG(("GSASEARCH_GetFailureResponse: Invalid parameter passed."));
        EPGE_EXIT_DBG(("GSASEARCH_GetFailureResponse"));
        return GS_STATUS_NOT_OK;
    }

    status = GetSearchSessionIndex((GSA_OPERATION_HANDLE)session_handle, &session_index);
    if((GS_STATUS_OK == status) && (TRUE != f_search_session_list.session_info[session_index].is_session_destroyed))
    {
        search_failure_response->search_status = f_search_session_list.session_info[session_index].search_failure_response.search_status;
        search_failure_response->search_error_source = f_search_session_list.session_info[session_index].search_failure_response.search_error_source;
        search_failure_response->search_error_id = f_search_session_list.session_info[session_index].search_failure_response.search_error_id;
        search_failure_response->search_error_description = f_search_session_list.session_info[session_index].search_failure_response.search_error_description;
    }
    else
    {
        search_failure_response->search_status = SEARCH_FAILED;
        search_failure_response->search_error_source = SEARCH_ERROR_SOURCE_UNDEF;
        search_failure_response->search_error_id = SEARCH_ERROR_ID_UNDEF;
        search_failure_response->search_error_description = SYSTEMSTRING_NULL_HANDLE;

        status = GS_STATUS_NOT_OK;
    }

    return status;
}

/********************** Static methods. *************************************/
static void NotifySearchStatus( _in_ SEARCH_STATUS status, _in_ ULONG session_handle,
    _in_ USHORT session_index)
{
    BOOLEAN destroy_list = TRUE;
    NotifySearchStatusHandler gs_notify_handler = NULL;

    EPGE_DBG(("NotifySearchStatus: search status: %d", status));
    EPGE_DBG(("NotifySearchStatus: is_session_destroyed: [%d]",
        f_search_session_list.session_info[session_index].is_session_destroyed));

    if (GS_STATUS_OK == GLOBALSEARCH_GetNotificationHandler(&gs_notify_handler))
    {
        if ((f_search_session_list.session_info[session_index].is_session_destroyed == FALSE) ||
            (status == SEARCH_DISPOSE_SUCCESS) ||
            (status == SEARCH_DISPOSE_FAILED))
        {
            /* Notify to Application only if session destroy is not requested. */
            gs_notify_handler(status, session_handle, SEARCH_TYPE_GLOBALSEARCH);
            destroy_list = FALSE;
        }
    }

    if (destroy_list == TRUE)
    {
        /* This case can come only when a session has previously requested for
           some data and before the response is processed by AppEngine, EPG has
           requested for session destroy. Once event is processed, it is found
           that session destroy has already been requested and hence instead of
           caching the result list freeing it here. This is done to make sure
           that the system does not run out of semaphores as every DLIST requires
           1 semaphore. */
        DestroySearchResultList(&f_search_session_list.session_info[session_index].result_list,
            &f_search_session_list.session_info[session_index].num_result_elems);
    }
}

static GS_STATUS GetSearchSessionIndex(ULONG session_handle, USHORT *session_index)
{
    USHORT count = 0;
    GS_STATUS status = GS_STATUS_NOT_OK;

    if (session_handle == GSA_INVALID_HANDLE)
    {
        return status;
    }

    for (count = 0; count < GSA_MAX_SEARCH_SESSIONS; count++)
    {
        if (f_search_session_list.session_info[count].session_handle == session_handle)
        {
            *session_index = count;
            status = GS_STATUS_OK;
            break;
        }
    }

    return status;
}

static GS_STATUS ResetGlobalSearchResultIndex(_in_ ULONG session_handle)
{
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;

    EPGE_DBG(("ResetGlobalSearchResultIndex: session_handle = [%x]",
            session_handle));

    /* Check whether the search has been initiated previously or not. If initiated
       whether it is in progress or already destroyed. */
    if (session_handle == GSA_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("Invalid handle passed."));
        return GS_STATUS_NOT_OK;
    }

    gsa_status = GSA_API_SearchResetResultIndexSync((GSA_OPERATION_HANDLE)session_handle);

    EPGE_DBG(("ResetGlobalSearchResultIndex: GSA_API_SearchResetResultIndexSync() status: [%x]",
        gsa_status));

    return GSUTIL_ConvertGsaToEngineStatus(gsa_status);
}

static void AddToSearchSessionList(SEARCH_SESSION_INFO *session_info)
{
    USHORT count = 0;

    for (count = 0; count < GSA_MAX_SEARCH_SESSIONS; count++)
    {
        if (GSA_INVALID_HANDLE == f_search_session_list.session_info[count].session_handle)
        {
            f_search_session_list.session_info[count].session_handle = session_info->session_handle;
            f_search_session_list.session_info[count].param_bag_handle = session_info->param_bag_handle;
            f_search_session_list.session_info[count].is_session_destroyed = session_info->is_session_destroyed;
            f_search_session_list.no_of_active_sessions++;
            break;
        }
    }
}

static void RemoveFromSearchSessionList(_in_ USHORT session_index)
{
    /* Destroy the DLIST cached for this session. */
    DestroySearchResultList(&f_search_session_list.session_info[session_index].result_list,
        &f_search_session_list.session_info[session_index].num_result_elems);

    GSA_PARAMMGR_API_ParameterBagDestroy(f_search_session_list.session_info[session_index].param_bag_handle);

    memset((void *)&f_search_session_list.session_info[session_index], 0, sizeof(SEARCH_SESSION_INFO));

    if (f_search_session_list.no_of_active_sessions > 0)
    {
        f_search_session_list.no_of_active_sessions--;
    }
}

static void DestroySearchResultList(_in_ GSA_RESULT_SYSTEM_DLIST *result_list,
    _in_ ULONG *num_of_results)
{
    SYSTEMUTIL_DLIST_ListNode_t temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    USHORT count = 0;
    void *result_elem = NULL;

    if ((result_list == NULL) || (num_of_results == NULL) ||
        (*result_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
        return;
    }

    EPGE_DBG(("DestroySearchResultList: num_result_elems: [%d] result_list: [%x]",
        *num_of_results, *result_list));
    if (*result_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        for (count = 0; count < *num_of_results; count++)
        {
            temp_node = GSUTIL_GetNextListNode((SYSTEMUTIL_DLIST_List_t)*result_list, temp_node);

            if (temp_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                result_elem = SYSTEMUTIL_DLIST_NodeGet(temp_node);

                GSA_API_DestroyResultElement(result_elem, GSA_RESULT_TYPE_SEARCH_RESULT_ELEM);
            }
            else
            {
                EPGE_DBG(("DestroySearchResultList: GSUTIL_GetNextListNode() returned NULL. Hence breaking."));
                break;
            }
        }

        SYSTEMUTIL_DLIST_DestroyNodes((SYSTEMUTIL_DLIST_List_t)*result_list);
        SYSTEMUTIL_DLIST_Destroy((SYSTEMUTIL_DLIST_List_t)*result_list);

        *num_of_results = 0;
        *result_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    }
}

static GSA_API_STATUS GsaSearchNotifyStatusClbk(_in_ GSA_OPERATION_HANDLE search_handle,
    _in_ GSA_SEARCH_RESPONSE search_response, _in_ GSA_PARAMETER_BAG param_bag,
    _in_ GSA_USER_COOKIE user_ctx)
{
    AP_PL_GLOBALSEARCH_EVENT payload = {0};
    STATUS ret_status = ERROR;

    payload.search_operation = user_ctx;
    payload.data.pl_search_status.param_bag = param_bag;
    payload.data.pl_search_status.response.search_status = search_response.search_status;
    payload.data.pl_search_status.response.search_error_source = search_response.search_error_source;
    payload.data.pl_search_status.response.search_error_id = search_response.search_error_id;
    payload.data.pl_search_status.response.search_error_description = search_response.search_error_description;
    payload.data.pl_search_status.session_handle = search_handle;

    ret_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
        sizeof(AP_PL_GLOBALSEARCH_EVENT));
    EPGE_DBG(("GsaSearchNotifyStatusClbk: search_handle = %x  search_status = %d bag = %x user_ctx = %d ",
        search_handle, search_response.search_status, param_bag, user_ctx));

    return ((ret_status == OK) ? GSA_API_STATUS_OK : GSA_API_STATUS_NOT_OK);
}

static GSA_API_STATUS GsaSearchStopClbk(_in_ GSA_OPERATION_HANDLE search_handle,
    _in_ GSA_SEARCH_STOP_STATUS status, _in_ GSA_USER_COOKIE user_ctx)
{
    AP_PL_GLOBALSEARCH_EVENT payload = {0};
    STATUS ret_status = ERROR;

    payload.search_operation = user_ctx;
    payload.data.pl_search_stop.status = status;
    payload.data.pl_search_stop.session_handle = search_handle;

    ret_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
        sizeof(AP_PL_GLOBALSEARCH_EVENT));
    EPGE_DBG(("GsaSearchStopClbk: search_handle = %x  search_status = %d user_ctx = %d ",
        search_handle, status, user_ctx));

    return ((ret_status == OK) ? GSA_API_STATUS_OK : GSA_API_STATUS_NOT_OK);
}

static GSA_API_STATUS GsaSearchCloseClbk(_in_ GSA_OPERATION_HANDLE search_handle,
    _in_ GSA_SEARCH_CLOSE_STATUS status, _in_ GSA_USER_COOKIE user_ctx)
{
    AP_PL_GLOBALSEARCH_EVENT payload = {0};
    STATUS ret_status = ERROR;

    payload.search_operation = user_ctx;
    payload.data.pl_search_close.status = status;
    payload.data.pl_search_close.session_handle = search_handle;

    ret_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
        sizeof(AP_PL_GLOBALSEARCH_EVENT));
    EPGE_DBG(("GsaSearchCloseClbk: search_handle = %x  search_status = %d user_ctx = %d ",
        search_handle, status, user_ctx));

    return ((ret_status == OK) ? GSA_API_STATUS_OK : GSA_API_STATUS_NOT_OK);
}

static GSA_API_STATUS GsaSearchRetrieveResultsClbk(_in_ GSA_OPERATION_HANDLE search_handle,
    _in_ GSA_RESULT_SYSTEM_DLIST result_list, _in_ GSA_SEARCH_RESULT_RETRIEVAL_STATUS status,
    _in_ uint32_t start_index, _in_ uint32_t num_result_elems,
    _in_ GSA_PARAMETER_BAG param_bag, _in_ GSA_USER_COOKIE user_ctx)
{
    AP_PL_GLOBALSEARCH_EVENT payload = {0};
    STATUS ret_status = ERROR;

    payload.search_operation = user_ctx;
    payload.data.pl_search_retrieve.session_handle = search_handle;
    payload.data.pl_search_retrieve.nb_elem = num_result_elems;
    payload.data.pl_search_retrieve.param_bag = param_bag;
    payload.data.pl_search_retrieve.result_list = result_list;
    payload.data.pl_search_retrieve.start_index = start_index;
    payload.data.pl_search_retrieve.status = status;

    ret_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
        sizeof(AP_PL_GLOBALSEARCH_EVENT));
    EPGE_DBG(("GsaSearchRetrieveResultsClbk: result_list = %x num_result_elems = %u status = %d bag = %x user_ctx = %d",
        result_list, num_result_elems, status, param_bag, user_ctx));

    return ((ret_status == OK) ? GSA_API_STATUS_OK : GSA_API_STATUS_NOT_OK);
}

static GSA_API_STATUS GsaSearchExpandResultsClbk(_in_ GSA_OPERATION_HANDLE search_handle,
    _in_ GSA_RESULT_SYSTEM_DLIST expanded_list, _in_ GSA_SEARCH_RESULT_EXPAND_STATUS status,
    _in_ uint32_t num_result_elems, _in_ GSA_USER_COOKIE user_ctx)
{
    AP_PL_GLOBALSEARCH_EVENT payload = {0};
    STATUS ret_status = ERROR;

    payload.search_operation = user_ctx;
    payload.data.pl_search_expand.session_handle = search_handle;
    payload.data.pl_search_expand.nb_elem = num_result_elems;
    payload.data.pl_search_expand.expanded_list = expanded_list;
    payload.data.pl_search_expand.status = status;

    ret_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
        sizeof(AP_PL_GLOBALSEARCH_EVENT));
    EPGE_DBG(("GsaSearchExpandResultsClbk: expanded_list = %x num_result_elems = %x status = %d user_ctx = %d",
        expanded_list, num_result_elems, status, user_ctx));

    return ((ret_status == OK) ? GSA_API_STATUS_OK : GSA_API_STATUS_NOT_OK);
}

static GS_STATUS SearchStartOperationHandler(AP_PL_SEARCH_STATUS_EVENT* start_pl)
{
    GS_STATUS status = GS_STATUS_OK;
    SEARCH_STATUS search_status = SEARCH_FAILED;
    USHORT session_index = 0;

    EPGE_DBG(("SearchStartOperationHandler: status: [%d] session_handle: [%x]",
        start_pl->response.search_status, start_pl->session_handle));

    status = GetSearchSessionIndex(start_pl->session_handle, &session_index);

    if (status == GS_STATUS_OK)
    {
        switch (start_pl->response.search_status)
        {
        case GSA_SEARCH_STATUS_INITIATED:
            search_status = SEARCH_INITIATED;
            break;

        case GSA_SEARCH_STATUS_IN_PROGRESS:
            search_status = SEARCH_STATUS_IN_PROGRESS;
            break;

        case GSA_SEARCH_STATUS_COMPLETE:
            search_status = SEARCH_COMPLETED;
            break;

        case GSA_SEARCH_STATUS_INTERRUPTED:
            search_status = SEARCH_INTERRUPTED;
            break;

        case GSA_SEARCH_STATUS_TIMEOUT_STOPPED:
            search_status = SEARCH_TIMEDOUT;
            break;

        case GSA_SEARCH_STATUS_TIMEOUT_RESULTS_AVAILABLE:
            search_status = SEARCH_TIMEOUT_RESULTS_AVAILABLE;
            break;

        case GSA_SEARCH_STATUS_FAILED:
        case GSA_SEARCH_STATUS_TIMEOUT_STOP_FAILED:
        default:
            UpdateSearchFailureResponse(start_pl->session_handle, start_pl->response);
            break;
        }
        NotifySearchStatus(search_status, start_pl->session_handle, session_index);
    }

    return status;
}

static GS_STATUS SearchStopOperationHandler(AP_PL_SEARCH_STOP_EVENT* stop_pl)
{
    GS_STATUS status = GS_STATUS_OK;
    SEARCH_STATUS search_status = SEARCH_STOP_FAILED;
    USHORT session_index = 0;

    EPGE_DBG(("SearchStopOperationHandler: status: [%d] session_handle: [%x]",
        stop_pl->status, stop_pl->session_handle));

    status = GetSearchSessionIndex(stop_pl->session_handle, &session_index);

    if (status == GS_STATUS_OK)
    {
        switch (stop_pl->status)
        {
        case GSA_SEARCH_STOP_SUCCESS:
            search_status = SEARCH_STOP_SUCCESS;
            break;

        case GSA_SEARCH_STOP_FAILED:
        default:
            break;
        }
        NotifySearchStatus(search_status, stop_pl->session_handle, session_index);
    }

    return status;
}

static GS_STATUS SearchRetrieveOperationHandler(AP_PL_SEARCH_RETRIEVE_EVENT* retrieve_pl)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;
    SEARCH_STATUS search_status = SEARCH_RETRIEVAL_FAILED;

    EPGE_DBG(("SearchRetrieveOperationHandler: status: [%d] session_handle: [%x]",
        retrieve_pl->status, retrieve_pl->session_handle));

    status = GetSearchSessionIndex(retrieve_pl->session_handle, &session_index);

    if (status == GS_STATUS_OK)
    {
        /* Got the retrieve success notification, update the retrieval flag to false and cache the
         * result information which will later be fetched by application.
         */
        f_search_session_list.session_info[session_index].is_retrieval_in_progress = FALSE;
        DestroySearchResultList(&f_search_session_list.session_info[session_index].result_list,
            &f_search_session_list.session_info[session_index].num_result_elems);

        switch (retrieve_pl->status)
        {
        case GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS:
            /* Store the number of elements retrieved and the DLIST handle in the session info. When queried from
               the Application, it will be freed. */
            f_search_session_list.session_info[session_index].result_list = retrieve_pl->result_list;
            f_search_session_list.session_info[session_index].num_result_elems = retrieve_pl->nb_elem;
            f_search_session_list.session_info[session_index].start_index = retrieve_pl->start_index;
            search_status = SEARCH_RETRIEVAL_SUCCESS;
            break;

        case GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS:
            /* Store the number of elements retrieved and the DLIST handle in the session info. When queried from
               the Application, it will be freed. */
            f_search_session_list.session_info[session_index].result_list = retrieve_pl->result_list;
            f_search_session_list.session_info[session_index].num_result_elems = retrieve_pl->nb_elem;
            f_search_session_list.session_info[session_index].start_index = retrieve_pl->start_index;
            search_status = SEARCH_RETRIEVAL_INSUFFICIENT_RESULTS;
            break;

        case GSA_SEARCH_RESULT_RETRIEVAL_FAILED:
        default:
            break;
        }
        NotifySearchStatus(search_status, retrieve_pl->session_handle, session_index);
    }
    else
    {
        /* If session does not exist and DLIST is returned. */
        DestroySearchResultList(&retrieve_pl->result_list,
            (ULONG *)&retrieve_pl->nb_elem);
    }

    return status;
}

static GS_STATUS SearchExpandOperationHandler(AP_PL_SEARCH_EXPAND_EVENT* expand_pl)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;
    SEARCH_STATUS search_status = SEARCH_EXPAND_RESULT_FAILED;

    EPGE_DBG(("SearchExpandOperationHandler: status: [%d] session_handle: [%x]",
        expand_pl->status, expand_pl->session_handle));

    status = GetSearchSessionIndex(expand_pl->session_handle, &session_index);

    if (status == GS_STATUS_OK)
    {
        /* Got the expand success notification, update the retrieval flag to false and cache the
         * result information which will later be fetched by application.
         */
        f_search_session_list.session_info[session_index].is_retrieval_in_progress = FALSE;
        DestroySearchResultList(&f_search_session_list.session_info[session_index].result_list,
            &f_search_session_list.session_info[session_index].num_result_elems);

        switch (expand_pl->status)
        {
        case GSA_SEARCH_RESULT_EXPAND_SUCCESS:
            /* Store the number of elements retrieved and the DLIST handle in the session info. When queried from
               the Application, it will be freed. It is for sure that the expansion can be called only after
               the search results are already retrieved by application. */
            f_search_session_list.session_info[session_index].num_result_elems =
                expand_pl->nb_elem;
            f_search_session_list.session_info[session_index].result_list =
                expand_pl->expanded_list;
            search_status = SEARCH_EXPAND_RESULT_SUCCESS;
            break;

        case GSA_SEARCH_RESULT_EXPAND_FAILED:
        default:
            break;
        }
        NotifySearchStatus(search_status, expand_pl->session_handle, session_index);
    }
    else
    {
        /* If session does not exist and DLIST is returned. */
        DestroySearchResultList(&expand_pl->expanded_list,
            (ULONG *)&expand_pl->nb_elem);
    }

    return status;
}

static GS_STATUS SearchCloseOperationHandler(AP_PL_SEARCH_CLOSE_EVENT* close_pl)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;
    SEARCH_STATUS search_status = SEARCH_DISPOSE_FAILED;
    BOOLEAN remove_session_hndl = TRUE;

    EPGE_DBG(("SearchCloseOperationHandler: status: [%d] session_handle: [%x]",
        close_pl->status, close_pl->session_handle));

    status = GetSearchSessionIndex(close_pl->session_handle, &session_index);

    if (status == GS_STATUS_OK)
    {
        DestroySearchResultList(&f_search_session_list.session_info[session_index].result_list,
            &f_search_session_list.session_info[session_index].num_result_elems);

        switch (close_pl->status)
        {
        case GSA_SEARCH_CLOSE_SUCCESS:
            search_status = SEARCH_DISPOSE_SUCCESS;
            break;

        case GSA_SEARCH_CLOSE_FAILED:
        default:
            remove_session_hndl = FALSE;
            break;
        }
        NotifySearchStatus(search_status, close_pl->session_handle, session_index);
        if (remove_session_hndl == TRUE)
        {
            /* Destroy the param bag for this session and clear the session info
               from the session list. */
            RemoveFromSearchSessionList(session_index);
        }
    }

    return status;
}

static GSA_API_STATUS SetSearchParameters(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ GLOBAL_SEARCH_FILTER* filter, GSA_SORT_CRITERIA_LIST *sort_criteria)
{
    STATUS systemstring_status = ERROR;
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    GSA_SEARCH_CONFIGURATIONS config = {{{{0,},},},};
    GSA_SEARCH_SOURCE source_mask = GSA_SEARCH_SOURCE_INVALID;
    ULONG *source_array = NULL;
    UBYTE num_of_sources = 0;
    USHORT count = 0;
    USHORT length = 0;
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle broadcaster_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle prod_loc_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle region_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle profile_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle currency_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle jump_start_string_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle entitlement_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle client_string_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle collapsed_id_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle cmdc_content_loc_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639 audio_lang = SYSTEMLANG_NONE;
    SYSTEMLANG_ISO639 subtitle_lang = SYSTEMLANG_NONE;
    SYSTEMLANG_ISO639 audio_or_subtitle_lang = SYSTEMLANG_NONE;
#ifdef  DEPRECATED_CHANNEL_FILTER_SUPPORT
    GSA_LOCATOR gsa_locator = {0,};
    GSA_DVB_SERVICE_REF svc_ref = {0};
#else
    GSA_SERVICE_ID_LOCATOR_LIST gsa_locator_list = {0,};
    UBYTE  str_dvb_triplet[MAX_SERVICE_ID_STRING_LEN] = {0};
    ULONG size = MAX_SERVICE_ID_STRING_LEN;
#endif
    GSA_PLAIN_STRING gsa_plain_string = {0};
    GS_STATUS status = GS_STATUS_NOT_OK;
    #ifdef FEATURE_EPG_COLOURING
    UBYTE region_data_buffer[CARD_PERSONAL_AREA_B_SIZE] = {0};
    #endif /*FEATURE_EPG_COLOURING */
    GSA_SERVER_INFO_LIST server_url_list = {0};
    GSA_CLASSIFICATION_KEY_LIST classification_key_list = {0};
    GSA_CONTENT_IDENTIFIER_LIST content_identifier_list = {0};
    UBYTE lang[] = "eng";
    GSA_DVR_BOOKING_INFO_LIST booking_info = {0};
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST content_classification = {0};
    GSA_SEARCH_SOURCE_TARGET_LIST source_target_list = {0};
    GSA_CONTENT_EPG_INFO gsa_epg_info = {0};
    GSA_SERVICE_FILTER_INFO gsa_service_filter_info = {0};
#ifdef FEATURE_GSA_PURCHASE_HISTORY
    GSA_DEVICE_ADDR device_addr_info = {0};
#endif /*FEATURE_GSA_PURCHASE_HISTORY*/

    /* Atleast one param needs to be set with GSA for search i.e. Search configuration. */
    /* 1. Set the search configuration with param bag. */
    config.sort_criteria = *sort_criteria;
    EPGE_DBG(("SetSearchParameters: number_of_sort_criteria: [%d]",
        sort_criteria->num_sort_criterion));
#ifdef GLOBAL_SEARCH_DEBUG
    for (count = 0; count < sort_criteria->num_sort_criterion; count++)
    {
        EPGE_DBG(("SetSearchParameters: SortCriteria[%d] sort_type: [%d]"
            " sort_order: [%d]", count, sort_criteria->criteria[count].field_type,
            sort_criteria->criteria[count].order_type));
    }
#endif

    /* Set this field as SYSTEMSTRING_ENCODING_DVB. This field will be used only
       when a string is not passed from application. In that case plugins need to know
       in which encoding do the result needs to be encoded. */
    config.char_encoding = SYSTEMSTRING_ENCODING_UTF8;
    SYSTEMLANG_MapIso639(filter->search_language.lang, &config.lang_handle);
    EPGE_DBG(("SetSearchParameters: systemlang handle: [%x]", config.lang_handle));

    /* Get the client configured default source ordering. */
    CLIENT_GetDefaultSearchSourceOrdering(&source_array, &num_of_sources);
    EPGE_DBG(("SetSearchParameters: Num of sources: %d", num_of_sources));

    if (source_array != NULL)
    {
        config.source_list.num_sources = num_of_sources;
        for (count = 0; count < num_of_sources; count++)
        {
            config.source_list.source[count] = source_array[count];
        }
    }

    config.max_results_req = filter->max_events;
    config.partial_threshold = filter->threshold;
    config.time_out_limit = filter->timeout;
    config.search_type = filter->search_type;
    config.results_window_size = filter->result_window_size;
    EPGE_DBG(("SetSearchParameters: MaxResults: [%d] Threshold: [%d] Timeout: [%d] Search type: [%d], Result Window Size [%d]",
        config.max_results_req, config.partial_threshold, config.time_out_limit, config.search_type, config.results_window_size));

    config.is_collapse_disabled = !(filter->is_collapse_enabled);
    EPGE_DBG(("SetSearchParameters: is_collapse_disabled: [%d]",
        config.is_collapse_disabled));

    /* Set the search string and search fields, if application has requested for it, else ignore. */
    EPGE_DBG(("SetSearchParameters: filter_mask hi: [%x], filter_mask lo: [%x]", filter->filter_mask_hi, filter->filter_mask_lo));
    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SEARCH_STRING) == FILTER_MASK_SEARCH_STRING)
    {
        config.string_type = GSA_STRING_TYPE_SYSTEM_STRING;

        /* Create the system string using the search language and encoding type. */
        ENGAPICmcUtilCreateSystemString(filter->search_string, filter->search_language.lang,
            strlen((char *)filter->search_string), &handle);

        config.search_string_info.search_string.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        config.search_string_info.search_string.string.system_string = (GSA_SYSTEM_STRING)handle;

        /* Set the string in the fields that is requested by application. */
        if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SEARCH_FIELD) == FILTER_MASK_SEARCH_FIELD)
        {
            config.search_string_info.string_fields = GSUTIL_GetGSASearchFieldFromEngineSearchField(filter->search_field);
        }
        else
        {
            /* If not set specifically from Application, set all search fields. */
            config.search_string_info.string_fields = GSA_SEARCH_STRING_FIELD_ALL;
        }
    }
    else
    {
        config.string_type = GSA_STRING_TYPE_UNDEF;
        /* If string is not set, that means application does not want to
           filter the result based on the string. */
        config.search_string_info.search_string.string_type = GSA_STRING_TYPE_UNDEF;
        config.search_string_info.search_string.string.system_string = SYSTEMSTRING_NULL_HANDLE;

        config.search_string_info.string_fields = 0;
        gsa_status = GSA_API_STATUS_OK;
    }

    EPGE_DBG(("SetSearchParameters: search_string: [%s]", filter->search_string));
    EPGE_DBG(("SetSearchParameters: search_field: [%x]",
        config.search_string_info.string_fields));

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_ORIGIN_FILTER_LIST) ==
        FILTER_MASK_ORIGIN_FILTER_LIST)
    {
        gsa_status = GSUTIL_SetOriginFilterList(param_bag, &filter->origin_filter_list,
            &source_mask, &source_target_list);
    }
    else
    {
        source_mask = GSUTIL_GetGSASourceMaskFromEngineSourceMask(filter->source);
        gsa_status = GSA_API_STATUS_OK;
    }
    EPGE_DBG(("SetSearchParameters: Source Mask: [%x]", source_mask));

    gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_SEARCH_CONFIGURATION,
        SEARCH_PARAM_DATA_TYPE_AGGREGATE, source_mask, GSA_PARAMETER_VALID,
        &config, sizeof(GSA_SEARCH_CONFIGURATIONS));

    /* 2. Set other properties which are requested by application, if any. */
    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_MAIN_CATEGORY) == FILTER_MASK_MAIN_CATEGORY)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_GENRE,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->genre, sizeof(UBYTE));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_GENRE: main_genre: [%x] status = [%d]",
            filter->genre, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SUB_CATEGORY) == FILTER_MASK_SUB_CATEGORY)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_SUB_GENRE,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->sub_genre, sizeof(UBYTE));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_SUB_GENRE: sub_genre: [%x] status = [%d]",
            filter->sub_genre, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_START_TIME) == FILTER_MASK_START_TIME)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_START_TIME,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->start_time, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_START_TIME: start_time: [%x] status = [%d]",
            filter->start_time, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_END_TIME) == FILTER_MASK_END_TIME)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_END_TIME,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->end_time, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_END_TIME: end_time: [%x] status = [%d]",
            filter->end_time, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_MAX_PARENTAL_RATING) == FILTER_MASK_MAX_PARENTAL_RATING)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_PARENTAL_RATING_MAX,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->parental_rating_max, sizeof(UBYTE));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_PARENTAL_RATING_MAX: parental_rating_max: [%x] status = [%d]",
            filter->parental_rating_max, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_MIN_PARENTAL_RATING) == FILTER_MASK_MIN_PARENTAL_RATING)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_PARENTAL_RATING_MIN,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->parental_rating_min, sizeof(UBYTE));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_PARENTAL_RATING_MIN: parental_rating_min: [%x] status = [%d]",
            filter->parental_rating_min, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_CRITERIA_FLAGS) == FILTER_MASK_CRITERIA_FLAGS)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CRITERIA_FLAG,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->criteria_flag, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_CRITERIA_FLAG: criteria_flag: [%x] status = [%d]",
            filter->criteria_flag, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_CATALOGUE_ID) == FILTER_MASK_CATALOGUE_ID)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CATALOGUE_ID,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->catalogue_id, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_CATALOGUE_ID: catalogue_id: [%x] status = [%d]",
            filter->catalogue_id, gsa_status));
    }

    /* Set the DLNA items for which search need to be initiated */
    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_DLNA_ITEM_TYPE) == FILTER_MASK_DLNA_ITEM_TYPE)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_DLNA_ASSET_FLAG,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->item_type_mask, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_DLNA_ASSET_FLAG: item_type_mask: [%x]",
            filter->item_type_mask));
    }

    /* Sets the url of the server's on which search need to be performed */
    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SEARCH_DEVICE_LIST) == FILTER_MASK_SEARCH_DEVICE_LIST)
    {
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_SERVER_URI_LIST"));

        /* filter->nb_device will be always less than GSA_MAX_NUM_OF_PLUGINS
                   since proper check and updation is happening in deserialise function */
        for (count = 0; count < filter->nb_device; count++)
        {
            if (filter->device_info[count].server_udnurl != NULL && filter->device_info[count].object_id != NULL)
            {
              EPGE_DBG(("SetSearchParameters: server_udnurl: %s object_id: %s",
                filter->device_info[count].server_udnurl,filter->device_info[count].object_id));
              systemstring_status = ENGAPICmcUtilCreateSystemString(filter->device_info[count].server_udnurl, lang,
                    strlen((char *)filter->device_info[count].server_udnurl),
                  &(server_url_list.server_info_list[count].server_udnurl.string.system_string));
              EPGE_DBG(("SetSearchParameters: url[%d]'s array len: [%d]\n", count, strlen((char *)filter->device_info[count].server_udnurl)));

              systemstring_status |= ENGAPICmcUtilCreateSystemString(filter->device_info[count].object_id, lang,
                          strlen((char *)filter->device_info[count].object_id),
                          &(server_url_list.server_info_list[count].object_id.string.system_string));
              EPGE_DBG(("SetSearchParameters: object_id len: [%d]", strlen((char *)filter->device_info[count].object_id)));
            }
            else
            {
                systemstring_status = ERROR;
            }

            server_url_list.server_info_list[count].server_udnurl.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            server_url_list.server_info_list[count].object_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
            server_url_list.server_info_list[count].search_source = source_mask;

            if(systemstring_status != OK)
            {
               break;
            }
        }

        if(systemstring_status == OK)
        {
           server_url_list.num_of_servers = filter->nb_device;

           gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_SERVER_URI_LIST,
                   SEARCH_PARAM_DATA_TYPE_AGGREGATE, source_mask, GSA_PARAMETER_VALID,
                  &(server_url_list), sizeof(GSA_SERVER_INFO_LIST));
        }
        else
        {
           gsa_status |= GSA_API_STATUS_NOT_OK;
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_CLASSIFICATION_ID) == FILTER_MASK_CLASSIFICATION_ID)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CLASSIFICATION_ID,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->classif_id, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_CLASSIFICATION_ID: classif_id: [%x] status = [%d]",
            filter->classif_id, gsa_status));
    }

    /* Sets the classification key's on which search need to be performed */
    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_CLASSIFICATION_KEYS) ==
            FILTER_MASK_CLASSIFICATION_KEYS)
    {
        status = SetClassificationKeys(&classification_key_list,filter,lang);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST,
                        SEARCH_PARAM_DATA_TYPE_AGGREGATE, source_mask, GSA_PARAMETER_VALID,
                       &(classification_key_list), sizeof(GSA_CLASSIFICATION_KEY_LIST));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_CLASSIFICATION_KEY_LIST: status = [%d]",gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_CURRENCY_CODE) == FILTER_MASK_CURRENCY_CODE)
    {
        status = ENGAPICmcUtilCreateSystemString(filter->currency_code, filter->search_language.lang,
            CURRENCY_CODE_STR_LEN, &currency_handle);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CURRENCY_CODE,
                SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                &currency_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_CURRENCY_CODE: currency_code: [%s] status = [%d]",
                filter->currency_code, gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_CONTENT_TYPE) == FILTER_MASK_CONTENT_TYPE)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CONTENT,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->content, sizeof(UBYTE));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_CONTENT: content: [%x] status = [%d]",
            filter->content, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_MAX_STAR_RATING) == FILTER_MASK_MAX_STAR_RATING)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_STAR_RATING_MAX,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->star_rating_max, sizeof(UBYTE));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_STAR_RATING_MAX: star_rating_max: [%x] status = [%d]",
            filter->star_rating_max, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_MIN_STAR_RATING) == FILTER_MASK_MIN_STAR_RATING)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_STAR_RATING_MIN,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->star_rating_min, sizeof(UBYTE));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_STAR_RATING_MIN: star_rating_min: [%x] status = [%d]",
            filter->star_rating_min, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_POSTER_CLASSIFICATION_ID) == FILTER_MASK_POSTER_CLASSIFICATION_ID)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_POSTER_MEDIA_CLASSIFICATION_ID,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->poster_media_classif_id, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_POSTER_MEDIA_CLASSIFICATION_ID: poster_media_classif_id: [%x] status = [%d]",
            filter->poster_media_classif_id, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_THUMBNAIL_CLASSIFICATION_ID) == FILTER_MASK_THUMBNAIL_CLASSIFICATION_ID)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_THUMBNAIL_MEDIA_CLASSIFICATION_ID,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->thumbnail_media_classif_id, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_THUMBNAIL_MEDIA_CLASSIFICATION_ID: thumbnail_media_classif_id: [%x] status = [%d]",
            filter->thumbnail_media_classif_id, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_START_RELEASE_YEAR) == FILTER_MASK_START_RELEASE_YEAR)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_YEAR_OF_RELEASE_MIN,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->start_year_of_release, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_YEAR_OF_RELEASE_MIN: start_year_of_release: [%x] status = [%d]",
            filter->start_year_of_release, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_END_RELEASE_YEAR) == FILTER_MASK_END_RELEASE_YEAR)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_YEAR_OF_RELEASE_MAX,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->end_year_of_release, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_YEAR_OF_RELEASE_MAX: end_year_of_release: [%x] status = [%d]",
            filter->end_year_of_release, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_BROADCASTER) == FILTER_MASK_BROADCASTER)
    {
        status = ENGAPICmcUtilCreateSystemString(filter->broadcaster_name, filter->search_language.lang,
            strlen((char *)filter->broadcaster_name), &broadcaster_handle);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_BROADCASTER,
                SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                &broadcaster_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_BROADCASTER: broadcaster_name: [%s] status = [%d]",
                filter->broadcaster_name, gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_COUNTRY_OF_PRODUCTION) == FILTER_MASK_COUNTRY_OF_PRODUCTION)
    {
        status = ENGAPICmcUtilCreateSystemString(filter->country_of_production, filter->search_language.lang,
            strlen((char *)filter->country_of_production), &prod_loc_handle);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_PRODUCTION_LOCATION,
                SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                &prod_loc_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_PRODUCTION_LOCATION: country_of_production: [%s] status = [%d]",
                filter->country_of_production, gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_AUDIO_LANG) == FILTER_MASK_AUDIO_LANG)
    {
        gsa_status |= GSUTIL_SetLanguageSearchParameters(param_bag, source_mask,
            GSA_PARAM_TYPE_AUDIO_LANG, &audio_lang, filter->audio_language.lang);

        EPGE_DBG(("SetSearchParameters:GSUTIL_SetLanguageSearchParameters GSA_PARAM_TYPE_AUDIO_LANG:"
            " audio_language: [%s] status = [%d]",filter->audio_language.lang,gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SUBTITLE_LANG) == FILTER_MASK_SUBTITLE_LANG)
    {
        gsa_status |= GSUTIL_SetLanguageSearchParameters(param_bag, source_mask,
            GSA_PARAM_TYPE_SUBTITLE_LANG, &subtitle_lang, filter->subtitle_language.lang);
        EPGE_DBG(("SetSearchParameters:GSUTIL_SetLanguageSearchParameters GSA_PARAM_TYPE_SUBTITLE_LANG:"
            " subtitle_language: [%s] status = [%d]",filter->subtitle_language.lang,gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_AUDIO_OR_SUBTITLE_LANG) ==
        FILTER_MASK_AUDIO_OR_SUBTITLE_LANG )
    {
        gsa_status |= GSUTIL_SetLanguageSearchParameters(param_bag, source_mask,
            GSA_PARAM_TYPE_AUDIO_OR_SUBTITLE_LANG, &audio_or_subtitle_lang, filter->audio_or_subtitle_language.lang);
        EPGE_DBG(("SetSearchParameters:GSUTIL_SetLanguageSearchParameters GSA_PARAM_TYPE_AUDIO_OR_SUBTITLE_LANG:"
            " audio_or_subtitle_language: [%s] status = [%d]",filter->audio_or_subtitle_language.lang,gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_REGION_ID) == FILTER_MASK_REGION_ID)
    {
        status = ENGAPICmcUtilCreateSystemString(filter->region_id, filter->search_language.lang,
            strlen((char *)filter->region_id), &region_handle);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_REGION_ID,
                SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                &region_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_REGION_ID: region_id: [%s] status = [%d]",
                filter->region_id, gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_OFFER_ID) == FILTER_MASK_OFFER_ID)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_OFFER_ID,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->offer_id, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_OFFER_ID: offer_id: [%x] status = [%d]",
            filter->offer_id, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_PROFILE_ID) == FILTER_MASK_PROFILE_ID)
    {
        status = ENGAPICmcUtilCreateSystemString(filter->profile_id, filter->search_language.lang,
            strlen((char *)filter->profile_id), &profile_handle);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_USER_PROFILE_ID,
                SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                &profile_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_USER_PROFILE_ID: profile_id: [%s] status = [%d]",
                filter->profile_id, gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SUBSCRIPTION_ENTITLEMENT_ID) ==
            FILTER_MASK_SUBSCRIPTION_ENTITLEMENT_ID)
    {
        if (filter->is_subscription_entitlement_enabled == TRUE)
        {
            #ifdef FEATURE_EPG_COLOURING
            if (OK == DVBSIM_GetRegionDataBuffer(region_data_buffer))
            {
                status = ENGAPICmcUtilCreateSystemString(region_data_buffer, filter->search_language.lang,
                    strlen((char *)region_data_buffer), &entitlement_handle);
                if (status == GS_STATUS_OK)
                {
                    gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_ENTITLEMENT_INFO,
                        SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                        &entitlement_handle, sizeof(SYSTEMSTRING_Handle));
                }
            }
            #endif /*FEATURE_EPG_COLOURING */
        }
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_ENTITLEMENT_INFO: entitlement_info: [%x] status = [%d]",
            filter->is_subscription_entitlement_enabled, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_ENTITLEMENT) ==
            FILTER_MASK_ENTITLEMENT)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_MY_ENTITLEMENTS,
            SEARCH_PARAM_DATA_TYPE_SHORT, source_mask, GSA_PARAMETER_VALID,
            &filter->entitlement, sizeof(USHORT));

        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_MY_ENTITLEMENTS: entitlement_flag: [%x] status = [%d]",
            filter->entitlement,gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SERVICE_LOCATOR_LIST) == FILTER_MASK_SERVICE_LOCATOR_LIST)
    {
        if ((filter->no_of_loc > 0) && (filter->locator != NULL))
        {
#ifdef DEPRECATED_CHANNEL_FILTER_SUPPORT
            gsa_locator.type = GSA_LOCATOR_TYPE_SERVICE_REF;
            svc_ref.original_network_id = filter->locator[0].loc.srv_ref.original_network_id;
            svc_ref.service_id = filter->locator[0].loc.srv_ref.service_id;
            svc_ref.transport_stream_id = filter->locator[0].loc.srv_ref.transport_stream_id;

            gsa_locator.locator.aggr_id.pData = &svc_ref;
            gsa_locator.locator.aggr_id.data_len = sizeof(GSA_DVB_SERVICE_REF);

            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_SI_SERVICE,
                SEARCH_PARAM_DATA_TYPE_AGGREGATE, source_mask, GSA_PARAMETER_VALID,
                &gsa_locator, sizeof(GSA_LOCATOR));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_SI_SERVICE: lacator_type: [%x] status = [%d]",
                gsa_locator.type, gsa_status));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_SI_SERVICE: original_network_id: [%x]",
                svc_ref.original_network_id));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_SI_SERVICE: service_id: [%x]",
                svc_ref.service_id));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_SI_SERVICE: transport_stream_id: [%x]",
                svc_ref.transport_stream_id));

#else   /*else case of DEPRECATED_CHANNEL_FILTER_SUPPORT */
        /* serviceID from DVB triplet updated in system locator is used to set
        serviceList filter to CMDC query. */
            gsa_locator_list.num_service_ids = filter->no_of_loc;
            gsa_locator_list.service_id_list = (GSA_LOCATOR*)APIMalloc((sizeof(GSA_LOCATOR) * gsa_locator_list.num_service_ids));

            if(NULL != gsa_locator_list.service_id_list)
            {
                for (count= 0; count < gsa_locator_list.num_service_ids; count++)
                {
                    gsa_locator_list.service_id_list[count].type = GSA_LOCATOR_TYPE_SYSTEM_LOCATOR;
#ifndef ACQ_CMDC_SRV_ID_IN_NON_IP_FE
                    snprintf((char *)str_dvb_triplet,MAX_SERVICE_ID_STRING_LEN,"%04X.%04X.%04X",
                        filter->locator[count].loc.srv_ref.original_network_id,
                        filter->locator[count].loc.srv_ref.transport_stream_id,
                        filter->locator[count].loc.srv_ref.service_id);
#else
                    systemstring_status = CAL_GetCMDCServiceIDFromServiceRef(&filter->locator[count].loc.srv_ref,
                                    &str_dvb_triplet,
                                    &size);

                    if (OK != systemstring_status)
                    {
                        gsa_status |= GSA_API_STATUS_NOT_OK;
                        break;
                    }
#endif
                    EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_SERVICE_ID_LIST: str_dvb_triplet[%s] onid[%x] ts-id[%x] srv_id[%x]",
                                str_dvb_triplet,
                                filter->locator[count].loc.srv_ref.original_network_id,
                                filter->locator[count].loc.srv_ref.transport_stream_id,
                                filter->locator[count].loc.srv_ref.service_id));

                    /* TODO: for IP services, cmdc_service_id should be passed instead of DVB triplet */
                    if (OK  != ENGAPICmcUtilCreateSysLocFromStr(
                                    SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                    str_dvb_triplet, SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                    SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                    &gsa_locator_list.service_id_list[count].locator.locator_handle))
                    {
                        gsa_status |= GSA_API_STATUS_NOT_OK;
                        break;
                    }
                } /* end for loop */

                if (GSA_API_STATUS_OK == gsa_status)
                {
                    gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_SERVICE_ID_LIST,
                        SEARCH_PARAM_DATA_TYPE_AGGREGATE,source_mask, GSA_PARAMETER_VALID,
                        &gsa_locator_list, sizeof(GSA_SERVICE_ID_LOCATOR_LIST));
                }
            }
            else
            {
                gsa_status |= GSA_API_STATUS_NOT_OK;
            }
#endif
        }
        else
        {
            EPGE_ERROR_DBG(("SetSearchParameters: GSA_PARAM_TYPE_SI_SERVICE: no_of_loc: [%x] locator: [%x]",
                filter->no_of_loc, filter->locator));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_GROUP_CONTENT_LOCATOR) == FILTER_MASK_GROUP_CONTENT_LOCATOR)
    {
        /* System locator is of type URI. */
        gsa_plain_string.pString = filter->content_group_id;
        gsa_plain_string.string_len = strlen((char*)filter->content_group_id);

        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CONTENT_GROUP_ID,
            SEARCH_PARAM_DATA_TYPE_PLAIN_STRING, source_mask, GSA_PARAMETER_VALID,
            &gsa_plain_string, sizeof(GSA_PLAIN_STRING));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_CONTENT_GROUP_ID: content_group_id: [%s] status = [%d]",
            filter->content_group_id, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_JUMP_STRING) == FILTER_MASK_JUMP_STRING)
    {
        status = ENGAPICmcUtilCreateSystemString(filter->start_string, filter->search_language.lang,
            strlen((char *)filter->start_string), &jump_start_string_handle);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_JUMP_STRING,
                SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                &jump_start_string_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_JUMP_STRING: start_string: [%s] status = [%d]",
                filter->start_string, gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SKIP_INDEX) == FILTER_MASK_SKIP_INDEX)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_SKIP_INDEX,
                SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
                &filter->skip_count, sizeof(LONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_SKIP_INDEX: skip_count: [%d] status = [%d]",
                filter->skip_count, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_CIRCULAR_MODE) == FILTER_MASK_CIRCULAR_MODE)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CAROUSEL_MODE,
                SEARCH_PARAM_DATA_TYPE_SHORT, source_mask, GSA_PARAMETER_VALID,
                &filter->circular_mode, sizeof(USHORT));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_CAROUSEL_MODE: circular_mode: [%x] status = [%d]",
                filter->circular_mode, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SEARCH_DIRECTION) == FILTER_MASK_SEARCH_DIRECTION)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_JUMP_STRING_DIRECTION,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID, &filter->search_direction, sizeof(ULONG));
    }

    /* MRDVR params - start */
    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_DVR_FILTERS) == FILTER_MASK_DVR_FILTERS)
    {
        if (filter->dvr_filter_list.num_of_filters > 0)
        {
            status = GSUTIL_SetDVRFilterArrayParam(param_bag, &(filter->dvr_filter_list),
                        source_mask, &booking_info, &content_classification);

            gsa_status |= (status == GS_STATUS_OK) ? GSA_API_STATUS_OK : GSA_API_STATUS_NOT_OK;
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_EXPIRY_DATE) == FILTER_MASK_EXPIRY_DATE)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_EXPIRY_DATE,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->expiry_date, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_EXPIRY_DATE: expiry_date: [%lu] status = [%d]",
            filter->expiry_date, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_LOGICAL_CHANNEL_NUMBER) == FILTER_MASK_LOGICAL_CHANNEL_NUMBER)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER,
            SEARCH_PARAM_DATA_TYPE_SHORT, source_mask, GSA_PARAMETER_VALID,
            &filter->channel_number, sizeof(USHORT));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_LOGICAL_CHANNEL_NUMBER: logical_channel_number: [%d] status = [%d]",
            filter->channel_number,gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_DISK_STORE_TYPE) == FILTER_MASK_DISK_STORE_TYPE)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_DVR_KEEP_FLAG,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->content_resident_status, sizeof(BOOLEAN));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_DVR_KEEP_FLAG: content_resident_status: [%d] status = [%d]",
            filter->content_resident_status, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_VIEWED_CONTENT) == FILTER_MASK_VIEWED_CONTENT)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->content_viewed_status, sizeof(BOOLEAN));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_CONTENT_VIEWED_FLAG: content_viewed_status: [%d] status = [%d]",
            filter->content_viewed_status, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_ARCHIVED_CONTENT_FLAG) == FILTER_MASK_ARCHIVED_CONTENT_FLAG)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_ARCHIVED_CONTENT_FLAG,
                                                SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
                                                &filter->is_archived_content, sizeof(BOOLEAN));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_ARCHIVED_CONTENT_FLAG: is_archived_content: [%d] status = [%d]",
            filter->is_archived_content, gsa_status));
    }
    /* MRDVR params - end */

    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_OFFER_TYPE) == FILTER_MASK_OFFER_TYPE)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_PURCHASED_OFFER_TYPE,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->offer_type, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_PURCHASED_OFFER_TYPE: offer_type: [%d] status = [%d]",
            filter->offer_type, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_CONTENT_LOCATOR_LIST) == FILTER_MASK_CONTENT_LOCATOR_LIST)
    {
        EPGE_DBG(("SetSearchParameters: Number of content ids: %d", filter->no_of_loc));
        content_identifier_list.nb_identifiers = filter->no_of_loc;
        content_identifier_list.content_identifier = (GSA_PLAIN_STRING *)APIMalloc((sizeof(GSA_PLAIN_STRING) * filter->no_of_loc));

        if (content_identifier_list.content_identifier != NULL)
        {
            for (count = 0; count < filter->no_of_loc; count++)
            {
                if (filter->locator[count].content_identifier[0] != '\0')
                {
                    content_identifier_list.content_identifier[count].pString = filter->locator[count].content_identifier;
                    content_identifier_list.content_identifier[count].string_len = strlen((char*)filter->locator[count].content_identifier);
                }
            }
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CONTENT_IDENTIFIER_LIST,
                SEARCH_PARAM_DATA_TYPE_AGGREGATE, source_mask, GSA_PARAMETER_VALID,
                &content_identifier_list, (sizeof(GSA_PLAIN_STRING) * filter->no_of_loc));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_CONTENT_ID_LIST: Num of content Ids[%d] gs_status = [%d]",
                content_identifier_list.nb_identifiers, gsa_status));
        }
        else
        {
            gsa_status |= GSA_API_STATUS_NOT_OK;
        }
    }
    if(filter->is_clientid_enabled == TRUE) /*If Client Id is set to be sent then fill the param bag. By default this is true, unless specified otherwise.*/
    {
        status = GSUTIL_GetClientId(filter->search_language.lang, &client_string_handle);
        EPGE_DBG(("SetSearchParameters: GSUTIL_GetClientId: status = [%d]",
                   status));

        if (status == GS_STATUS_OK)
        {
            /* Filling the Param bag with Client Id.
            This Client id is nothing but the smart card Id*/
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CLIENT_ID,
                    SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                    &client_string_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_CLIENT_ID: status = [%d]",
                    gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_RECOMMENDATION_PARAMS) == FILTER_MASK_RECOMMENDATION_PARAMS)
    {
        /* positive values including 0 is valid panel id */
        if (filter->recs_filter.panel_id > INVALID_PANEL_ID)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_RECOMMENDATION_PANEL, SEARCH_PARAM_DATA_TYPE_INT,
                    source_mask, GSA_PARAMETER_VALID, &filter->recs_filter.panel_id, sizeof(LONG));
        }

        if (filter->recs_filter.recs_type != INVALID_RECOMMENDATION_TYPE)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_RECOMMENDATION_TYPE, SEARCH_PARAM_DATA_TYPE_INT,
                    source_mask, GSA_PARAMETER_VALID, &filter->recs_filter.recs_type, sizeof(ULONG));
        }
        /*need not handle the recommendation source type here as it should be used for validating the path taken for search.*/
        EPGE_DBG(("SetSearchParameters: FILTER_MASK_RECOMMENDATION_PARAMS: recs_type = [%d] panel_id = [%x]",
                filter->recs_filter.recs_type, filter->recs_filter.panel_id));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_PURCHASABLE_PROPERTY) ==
            FILTER_MASK_PURCHASABLE_PROPERTY)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_ISPURCHASABLE_FLAG,
            SEARCH_PARAM_DATA_TYPE_SHORT, source_mask, GSA_PARAMETER_VALID,
            &filter->purchasable_property, sizeof(USHORT));

        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_ISPURCHASABLE_FLAG: purchasable_property: [%x] status = [%d]",
            filter->purchasable_property, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_HAS_PARENT_GROUP) ==
            FILTER_MASK_HAS_PARENT_GROUP)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_HAS_PARENT_GROUP_FLAG,
            SEARCH_PARAM_DATA_TYPE_SHORT, source_mask, GSA_PARAMETER_VALID,
            &filter->has_parent_group, sizeof(USHORT));

        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_HAS_PARENT_GROUP_FLAG: has_parent_group: [%x] status = [%d]",
            filter->has_parent_group, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_RESULT_ELEMENT_TYPE) ==
        FILTER_MASK_RESULT_ELEMENT_TYPE)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CONTENT_INSTANCE_FLAG,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->result_element_type, sizeof(UBYTE));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_CONTENT_INSTANCE_FLAG: result_element_type: [%x] status = [%d]",
            filter->result_element_type, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_GROUP_TYPE) ==
        FILTER_MASK_GROUP_TYPE)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_GROUP_TYPE_FLAG,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->group_type, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_GROUP_TYPE_FLAG: group_type: [%x] status = [%d]",
            filter->group_type, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_COLLAPSED_INFO) ==
        FILTER_MASK_COLLAPSED_INFO)
    {
        status = ENGAPICmcUtilCreateSystemString(filter->collapsed_id, filter->search_language.lang,
            strlen((char *)filter->collapsed_id), &collapsed_id_handle);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_COLLAPSED_ID,
                SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                &collapsed_id_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_COLLAPSED_ID: collapse id: [%s] status = [%d]",
                filter->collapsed_id, gsa_status));
        }
        else
        {
            gsa_status |= GSA_API_STATUS_NOT_OK;
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_EPG_INFO_MASK) == FILTER_MASK_EPG_INFO_MASK)
    {
        gsa_epg_info.epg_info_mask =  filter->content_epg_info.epg_info_mask;
        gsa_epg_info.negate =  filter->content_epg_info.negate;
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_EPG_INFO_MASK,
            SEARCH_PARAM_DATA_TYPE_AGGREGATE, source_mask, GSA_PARAMETER_VALID,
            &gsa_epg_info, sizeof(GSA_CONTENT_EPG_INFO));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_EPG_INFO_MASK: epg_ino_mask: [%x] epg info negate[%d] status = [%d]",
            filter->content_epg_info.epg_info_mask, filter->content_epg_info.negate, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SERVICE_FILTERS) == FILTER_MASK_SERVICE_FILTERS)
    {
        gsa_service_filter_info.service_type_mask = filter->service_filter.service_type_mask;
        gsa_service_filter_info.negate =  filter->service_filter.negate;

        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_SERVICE_TYPE_MASK,
                                                SEARCH_PARAM_DATA_TYPE_AGGREGATE, source_mask, GSA_PARAMETER_VALID,
                                                &gsa_service_filter_info, sizeof(GSA_SERVICE_FILTER_INFO));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_SERVICE_TYPE_MASK: service_type_mask: [%x] service filter negate[%d] status = [%d]",
                        filter->service_filter.service_type_mask, filter->service_filter.negate, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_THUMBNAIL_URL_TYPE) == FILTER_MASK_THUMBNAIL_URL_TYPE)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_THUMBNAIL_URL_TYPE,
                                                SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
                                                &filter->thumbnail_url_type, sizeof(ULONG));
        EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_THUMBNAIL_URL_TYPE: thumbnail_url_type: [%x] status = [%d]",
                        filter->thumbnail_url_type, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_EPISODE_NUMBER) == FILTER_MASK_EPISODE_NUMBER)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_EPISODE_NUMBER,
                                                SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
                                                &filter->episode_number, sizeof(ULONG));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SEASON_NUMBER) == FILTER_MASK_SEASON_NUMBER)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_SEASON_NUMBER,
                                                SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
                                                &filter->season_number, sizeof(ULONG));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_CMDC_CONTENT_LOCATOR) == FILTER_MASK_CMDC_CONTENT_LOCATOR)
    {
        APIStrLen(filter->cmdc_content_locator, &length);
        status = ENGAPICmcUtilCreateSystemString(filter->cmdc_content_locator, filter->search_language.lang,
            length, &cmdc_content_loc_handle);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_S_LOCATOR,
                SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                &cmdc_content_loc_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_S_LOCATOR: cmdc_content_locator: [%s] status = [%d]",
                filter->cmdc_content_locator, gsa_status));
        }
    }

#ifdef FEATURE_GSA_PURCHASE_HISTORY
    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_PURCHASE_HISTORY_PARAMS) ==
        FILTER_MASK_PURCHASE_HISTORY_PARAMS)
    {
        status = SetDeviceAddressingInfo(&device_addr_info, filter, lang);

        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_PURCHASE_HISTORY_DEVICE_ADDRESS,
                SEARCH_PARAM_DATA_TYPE_AGGREGATE, source_mask, GSA_PARAMETER_VALID, &device_addr_info,
                sizeof(GSA_DEVICE_ADDR));
            EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_PURCHASE_HISTORY_DEVICE_ADDRESS: status = [%d]",gsa_status));

            if ((filter->history_filter.start_date > 0) && (gsa_status == GSA_API_STATUS_OK))
            {
                gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_PURCHASE_HISTORY_START_DATE,
                      SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID, &filter->history_filter.start_date,
                      sizeof(ULONG));
                EPGE_DBG(("SetSearchParameters: GSA_PARAM_TYPE_PURCHASE_HISTORY_START_DATE: status = [%d]",gsa_status));
            }
        }
        else
        {
            gsa_status |= GSA_API_STATUS_NOT_OK;
        }
    }
#endif

    /* set the parameters into the param bag. */
    if (gsa_status == GSA_API_STATUS_OK)
    {
        EPGE_DBG(("SetSearchParameters: Num of params in param bag: [%u]",
            param_bag->num_of_params));
        if (param_bag->num_of_params > 0)
        {
            gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(param_bag->param_bag_handle,
                param_bag->params, param_bag->num_of_params);
            EPGE_DBG(("SetSearchParameters: GSA_PARAMMGR_API_ParameterBagSetParameter() return status: %x",
                gsa_status));
            GSUTIL_ResetParameterBag(param_bag);
        }
    }

    /* Once all the parameters are set into param bag,
       destroy the system string handle, if created. */
    if (handle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(handle);
    }

    if (broadcaster_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(broadcaster_handle);
    }

    if (prod_loc_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(prod_loc_handle);
    }

    if (region_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(region_handle);
    }

    if (profile_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(profile_handle);
    }

    if (entitlement_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(entitlement_handle);
    }

    if (currency_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(currency_handle);
    }

    if (jump_start_string_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(jump_start_string_handle);
    }

    if (client_string_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(client_string_handle);
    }

    if (collapsed_id_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(collapsed_id_handle);
    }

    if (cmdc_content_loc_handle != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(cmdc_content_loc_handle);
    }

#ifdef FEATURE_GSA_PURCHASE_HISTORY
    if (device_addr_info.data.device_info.device_id.string.system_string != SYSTEMSTRING_NULL_HANDLE)
    {
        SYSTEMSTRING_Destroy(device_addr_info.data.device_info.device_id.string.system_string);
    }
#endif

    for(count = 0; count < filter->nb_device; count++)
    {
        if (server_url_list.server_info_list[count].server_udnurl.string.system_string != SYSTEMSTRING_NULL_HANDLE)
        {
            SYSTEMSTRING_Destroy(server_url_list.server_info_list[count].server_udnurl.string.system_string);
        }
            if (server_url_list.server_info_list[count].object_id.string.system_string != SYSTEMSTRING_NULL_HANDLE)
            {
                SYSTEMSTRING_Destroy(server_url_list.server_info_list[count].object_id.string.system_string);
            }
    }

    for (count = 0; count < filter->classif_key_list.num_keys; count++)
    {
        SYSTEMSTRING_Destroy(classification_key_list.classification_key_list[count].string.system_string);
    }
    if (NULL != classification_key_list.classification_key_list)
    {
        APIFree(classification_key_list.classification_key_list);
        classification_key_list.classification_key_list = NULL;
    }

    if (NULL != booking_info.booking_info_list)
    {
        APIFree(booking_info.booking_info_list);

        if (NULL != content_classification.content_classfication_list)
        {
            APIFree(content_classification.content_classfication_list);
        }
    }

#ifndef DEPRECATED_CHANNEL_FILTER_SUPPORT
    if(NULL != gsa_locator_list.service_id_list)
    {
        for (count= 0; count < gsa_locator_list.num_service_ids; count++)
        {
                SYSTEMLOCATOR_Delete(gsa_locator_list.service_id_list[count].locator.locator_handle);
        }
        APIFree(gsa_locator_list.service_id_list);
        gsa_locator_list.service_id_list = NULL;
    }
#endif

    APIFree(content_identifier_list.content_identifier);
    content_identifier_list.content_identifier = NULL;

    /* Destroy the memory allocated for search source list. */
    APIFree(source_target_list.search_source_target_list);
    source_target_list.search_source_target_list = NULL;

    EPGE_DBG(("SetSearchParameters: exit"));

    return gsa_status;
}

static GS_STATUS SetClassificationKeys(_in_out_ GSA_CLASSIFICATION_KEY_LIST *classification_key_list,_in_ GLOBAL_SEARCH_FILTER *filter,_in_ UBYTE *lang)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT count = 0;

    classification_key_list->classification_key_list =
    (GSA_STRING_DATA *)APIMalloc((sizeof(GSA_STRING_DATA) * filter->classif_key_list.num_keys));

    if (classification_key_list->classification_key_list != NULL)
    {
        memset(classification_key_list->classification_key_list, 0,
        ((sizeof(GSA_STRING_DATA) * filter->classif_key_list.num_keys)));

        for (count = 0; count < filter->classif_key_list.num_keys; count++)
        {
            if (*(filter->classif_key_list.keys[count]) != '\0')
            {
                status = ENGAPICmcUtilCreateSystemString(filter->classif_key_list.keys[count],
                    lang, strlen((char *)filter->classif_key_list.keys[count]),
                    &(classification_key_list->classification_key_list[count].string.system_string));
                classification_key_list->classification_key_list[count].string_type = GSA_STRING_TYPE_SYSTEM_STRING;

                if (status != GS_STATUS_OK)
                break;
            }
            else
            {
                break;
            }
        }
    }
    classification_key_list->num_of_classification_keys = filter->classif_key_list.num_keys;
    return status;
}

#ifdef FEATURE_GSA_PURCHASE_HISTORY
static GS_STATUS SetDeviceAddressingInfo(_in_out_ GSA_DEVICE_ADDR *device_info, _in_ GLOBAL_SEARCH_FILTER *filter, _in_ UBYTE* lang)
{
    STATUS status = ERROR;
    USHORT str_length = 0;
    SYSTEMSTRING_Handle device_id_handle = SYSTEMSTRING_NULL_HANDLE;

    memset(device_info, 0, (sizeof(GSA_DEVICE_ADDR)));

    str_length = strlen((char *)filter->history_filter.device_id);
    status = ENGAPICmcUtilCreateSystemString(filter->history_filter.device_id,
                       lang, str_length, &device_id_handle);

    if (status == OK)
    {
        /* As of now, we are using always device info so hardcoding the type */
        device_info->type = GSA_DEVICE_ADDRESS_TYPE_DEVICE_INFO;
        device_info->data.device_info.device_id.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        device_info->data.device_info.device_id.string.system_string = device_id_handle;
    }
    else
    {
        device_info->data.device_info.device_id.string_type = GSA_STRING_TYPE_UNDEF;
        device_info->data.device_info.device_id.string.system_string = SYSTEMSTRING_NULL_HANDLE;
    }
    return (status == OK)? GS_STATUS_OK : GS_STATUS_NOT_OK;
}
#endif /* FEATURE_GSA_PURCHASE_HISTORY */

static GS_STATUS UpdateSearchFailureResponse(_in_ GSA_OPERATION_HANDLE search_handle, _in_ GSA_SEARCH_RESPONSE gsa_search_response)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;

    if(GSA_SEARCH_STATUS_FAILED != gsa_search_response.search_status)
    {
        return status;
    }

    status = GetSearchSessionIndex(search_handle, &session_index);
    if(GS_STATUS_OK == status)
    {
        f_search_session_list.session_info[session_index].search_failure_response.search_status = SEARCH_FAILED;
        if(TRUE != f_search_session_list.session_info[session_index].is_session_destroyed)
        {
            f_search_session_list.session_info[session_index].search_failure_response.search_error_source = gsa_search_response.search_error_source;
            f_search_session_list.session_info[session_index].search_failure_response.search_error_id = gsa_search_response.search_error_id;
            f_search_session_list.session_info[session_index].search_failure_response.search_error_description = gsa_search_response.search_error_description;
    }
    else
    {
            f_search_session_list.session_info[session_index].search_failure_response.search_error_source = GSA_ERROR_SOURCE_UNDEF;
            f_search_session_list.session_info[session_index].search_failure_response.search_error_id = GSA_ERROR_ID_UNDEF;
            f_search_session_list.session_info[session_index].search_failure_response.search_error_description = SYSTEMSTRING_NULL_HANDLE;
        }
    }

    return status;
}
#endif /* FEATURE_GLOBAL_SEARCH */

