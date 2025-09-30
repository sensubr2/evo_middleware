/*******************************************************************************
 *  Copyright (c) NDS Limited 2011-2012
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  NDS Limited and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 ********************************************************************************
 *
 *  Project Name         : Global Search
 *  Task/Module Name     : Global Search
 *  File Name            : dpglobalsearch.h
 *  Author               : Sunil Kumar R
 *  Originated           : 23-06-2014
 *
 *  Description          : Data provider file for global search module.
 *
 *******************************************************************************/
/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "ucos.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "gsa_types.h"
#include "gsa_api.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* Nvram*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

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
#ifdef FEATURE_GLOBAL_SEARCH
#include "gssearch.h"
#include "gsautocomplete.h"
#include "gshistory.h"
#include "gsinternal.h"
#endif
#include "applog.h"
#include "parental.h"
#include "videoguard.h"
#include "states.h"
#include "onsim.h"
#include "apirtc.h"
#include "favourites.h"
#include "cablescan.h"
#include "xtvcontrol.h"
#include "xtvappinit.h"
#include "girgitmanageradapter.h"
#include "remotebook.h"
#include "streamstate.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "blocked.h"
#include "biss.h"
#include "profile.h"
#include "lpsapi_common.h"
#include "servicequery.h"

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "dbengine_api.h"

/* Internal Includes */
#include "sqlite3.h"
#include "pkr_init.h"
#include "dp_event.h"
#include "pkr_task.h"
#include "pkn_query.h"
#include "dpglobalsearch.h"
#include "gsa.h"
#include "dp_vod_db.h"
#include "dp_sql.h"
#include "dputil.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define IS_RCMD_QUERY(filter) ((filter->search_type == GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH)?TRUE:FALSE)

/* Filter masks which are not supported for filtering with DB data */
#define DP_NON_SUPPORTED_FILTER_MASK	(FILTER_MASK_MAIN_CATEGORY | FILTER_MASK_CRITERIA_FLAGS | FILTER_MASK_SEARCH_STRING | \
            FILTER_MASK_CONTENT_TYPE | FILTER_MASK_MAX_PARENTAL_RATING | FILTER_MASK_CURRENCY_CODE | \
            FILTER_MASK_POSTER_CLASSIFICATION_ID | FILTER_MASK_THUMBNAIL_CLASSIFICATION_ID | FILTER_MASK_OFFER_ID)

/* This value is created based on the assumption of value GSA_SESSMGR_MAX_UNIQUE_HANDLES */
#define DP_MAX_UNIQUE_SESSION_HANDLES  255

#define IS_LEGACY_GSA_SESSION(sessionHndl) ((sessionHndl > (DP_MAX_UNIQUE_SESSION_HANDLES-1)) ? TRUE : FALSE)

/********** STATIC Global Variable Declarations *************/
/* The active Multi global search session info list */
static GLOBAL_SEARCH_MULTI_SESSION_INFO_LIST f_active_gs_multi_session_list;

/* The active global search session info list */
static GLOBAL_SEARCH_SESSION_INFO_LIST f_active_search_session_list;

/********** Extern Global Variable Declarations *************/
extern SYSTEMUTIL_CTX_Context g_dp_sysutil_context;

#define MULTI_SESSION_DATA(session_index) 	f_active_gs_multi_session_list.multi_search_session_info[session_index]
#define GS_SESSION_DATA(session_index) 		f_active_search_session_list.session_info[session_index]

/********** STATIC Function Declarations *************/
static ULONG GenerateUniqueSessionHandle(void);
static USHORT GetNextAvailableSessionSlot(void);
static USHORT GetNextAvailableMultiSessionSlot(void);
static GS_STATUS ValidateMultiSearchRequest(_in_ GLOBAL_SEARCH_FILTER_LIST* filter_list,
                                            _in_out_ BOOLEAN* is_multi_gsa);

static GS_STATUS CreateMultiSearchSession(_in_ USHORT session_index, _in_ BOOLEAN is_multi_gsa);
static GS_STATUS GetActiveMultiSearchSessionIndex(_in_ ULONG session_handle,
                                       _out_ USHORT *session_index);
static GS_STATUS GetActiveSearchSessionIndex(_in_ ULONG session_handle,
                                       _out_ USHORT *session_index);
static GS_STATUS HandleMultiSearchStartDataRequest(_in_ USHORT session_index);

static SYSTEM_STATUS CreateMultiSearchRequest(_in_ GLOBAL_SEARCH_FILTER_LIST* filter_list,
                                              _in_ GLOBAL_SEARCH_MULTI_SESSION_INFO *multi_session_info);

static SYSTEM_STATUS StopMultiSearchRequest(_in_ ULONG session_handle);
static SYSTEM_STATUS DestroyMultiSearchRequest(ULONG session_handle);
static SYSTEM_STATUS CreateSearchRequest(_in_ ULONG session_handle);
static BOOLEAN ValidateGlobalSearchFilterForDP(_in_ GLOBAL_SEARCH_FILTER* filter);
static void NotifyJavaSearchStatus( _in_ SEARCH_STATUS status,
                               _in_ ULONG session_handle,
                               _in_ USHORT session_index,
                               _in_ BOOLEAN is_multi_search);
static GS_STATUS HandleSearchStartNotification(_in_ AP_PL_SEARCH_STATUS_EVENT* start_pl);
static GS_STATUS HandleSearchStopNotification(_in_ AP_PL_SEARCH_STOP_EVENT* stop_pl);
static GS_STATUS HandleSearchCloseNotification(_in_ AP_PL_SEARCH_CLOSE_EVENT* close_pl);
static GS_STATUS HandleSearchRetrieveNotification(AP_PL_SEARCH_RETRIEVE_EVENT* retrieve_pl);
static void HandleSearchStartRequest(_in_ DP_GLOBAL_SEARCH_PAYLOAD *search_payload);
static void HandleSearchStopRequest(_in_ DP_GLOBAL_SEARCH_PAYLOAD *search_payload);
static void HandleSearchDisposeRequest(_in_ DP_GLOBAL_SEARCH_PAYLOAD *search_payload);
static void HandleSearchRetrieveRequest(_in_ DP_GLOBAL_SEARCH_PAYLOAD *search_payload);
static void HandleMultiSearchStartRequest(_in_ DP_GLOBAL_SEARCH_PAYLOAD *search_payload);
static void HandleMultiSearchStopRequest(_in_ DP_GLOBAL_SEARCH_PAYLOAD *search_payload);
static void GetAdditionalBindValues(GLOBAL_SEARCH_SESSION_INFO *search_session_info,
                                    DP_RETRIEVAL_BIND_INFO *bind_info,
                                    BOOLEAN *is_multi_req);
static SYSTEMUTIL_DLIST_ListNode_t GetNextListNode(_in_ SYSTEMUTIL_DLIST_List_t list,
                                                   _in_ SYSTEMUTIL_DLIST_ListNode_t ref_node);

static GS_STATUS IsLegacyQuery(_in_ ULONG event,
                             _in_ AP_PL_GLOBALSEARCH_EVENT *search_payload,
                             _in_out_ BOOLEAN *is_legacy_query,
                             _out_ GSA_OPERATION_HANDLE* pl_session_handle);

static GS_STATUS ClearLegacyGsSession(_in_ GSA_OPERATION_HANDLE session_handle);

static GS_STATUS SetSearchParameters(_in_ USHORT session_index,
                                _in_ GLOBAL_SEARCH_FILTER *filter,
                                _in_ GSA_SORT_CRITERIA_LIST *sort_criteria);

static GS_STATUS SetMultiSearchParameters(_in_ USHORT session_index,
                                _in_ GLOBAL_SEARCH_FILTER_LIST *filter_list,
                                _in_ GSA_SORT_CRITERIA_LIST * sort_criteria,
                                _in_ BOOLEAN is_multi_gsa);

static GS_STATUS CopyFilterResources(_in_out_ GLOBAL_SEARCH_FILTER *filter);

static void FreeFilterResources(_in_out_ GLOBAL_SEARCH_FILTER *filter);

/********************** EXTERNAL FUNCTIONS Definition *******************/
SYSTEM_STATUS DPGLOBALSEARCH_Init(void)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;

    EPGE_ENTRY_DBG(("DPGLOBALSEARCH_Init"));

    memset(&f_active_gs_multi_session_list, 0x00, sizeof(GLOBAL_SEARCH_MULTI_SESSION_INFO_LIST));
    memset(&f_active_search_session_list, 0x00, sizeof(GLOBAL_SEARCH_SESSION_INFO_LIST));

    /*
     * DPVODDB_Init: Moved to pkn_init.c:PKR_Init()
     *     status = DPVODDB_Init();
     */

    EPGE_EXIT_DBG(("DPGLOBALSEARCH_Init"));
    return status;
}

GS_STATUS ENGAPIGlobalSearchStart(_in_ GLOBAL_SEARCH_FILTER* filter,
                                  _in_ GSA_SORT_CRITERIA_LIST *sort_criteria,
                                  _out_ ULONG *search_handle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = INVALID_SESSION_INDEX;
    USHORT available_slots = 0;
    SYSTEM_STATUS system_status;

    if ((NULL == search_handle) || (NULL == filter) || (NULL == sort_criteria))
    {
        EPGE_ERROR_DBG(("ENGAPIGlobalSearchStart"));
        return GS_STATUS_INVALID_PARAM;
    }

    if (ValidateGlobalSearchFilterForDP(filter))
    {
        EPGE_DBG(("ENGAPIGlobalSearchStart: Data provider query"));
        available_slots = (GSA_MAX_SEARCH_SESSIONS - (f_active_search_session_list.no_of_active_sessions));
        if (available_slots > 0)
        {
            session_index = GetNextAvailableSessionSlot();
            if (INVALID_SESSION_INDEX != session_index)
            {
                status = SetSearchParameters(session_index, filter, sort_criteria);

                if(GS_STATUS_OK == status)
                {
                    *search_handle = GS_SESSION_DATA(session_index).session_handle;
                    f_active_search_session_list.no_of_active_sessions++;

                    system_status = CreateSearchRequest(GS_SESSION_DATA(session_index).session_handle);
                    status = ((system_status == DP_API_STATUS_OK) ? GS_STATUS_OK : GS_STATUS_NOT_OK);
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIGlobalSearchStart: !FATAL! SetSearchParameters FAILED"));
                }

                if (GS_STATUS_OK != status)
                {
                    /* Freeing the memory allocated for filter resources */
                    EPGE_DBG(("ENGAPIGlobalSearchStart: Freeing the memory allocated for filter resources as search is failed"));
                    FreeFilterResources(&(GS_SESSION_DATA(session_index).filter));
                }
            }
        }
        else
        {
            EPGE_DBG(("ENGAPIGlobalSearchStart: No free GS sessions"));
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIGlobalSearchStart: Legacy path"));
        status =  GSSEARCH_SearchStart(filter, sort_criteria, search_handle);
    }
    return status;
}

GS_STATUS ENGAPIGlobalSearchStop(_in_ ULONG search_handle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    DP_GLOBAL_SEARCH_PAYLOAD payload = {0};
    USHORT session_index = INVALID_SESSION_INDEX;

    status = GetActiveSearchSessionIndex(search_handle, &session_index);

    if ((status == GS_STATUS_OK) && (!IS_LEGACY_GSA_SESSION(search_handle)))
    {
        payload.session_handle = GS_SESSION_DATA(session_index).session_handle;
        payload.search_type = SEARCH_TYPE_GLOBALSEARCH;

        /* Handle the search start request in DP context */
        DP_PostEventToDPTask(DP_EVENT_SEARCH_STOP,
            (const void *) &payload, sizeof(DP_GLOBAL_SEARCH_PAYLOAD));
    }
    else
    {
        EPGE_DBG(("ENGAPIGlobalSearchStop: Legacy path"));
        status = GSSEARCH_SearchStop(search_handle);
    }

    EPGE_DBG(("ENGAPIGlobalSearchStop : status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIGlobalSearchStop"));
    return status;
}

GS_STATUS ENGAPIGlobalSearchDestroy(_in_ ULONG search_handle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    DP_GLOBAL_SEARCH_PAYLOAD payload = {0};
    USHORT session_index = INVALID_SESSION_INDEX;

    status = GetActiveSearchSessionIndex(search_handle, &session_index);

    if ((status == GS_STATUS_OK)  && (!IS_LEGACY_GSA_SESSION(search_handle)))
    {
        payload.session_handle = GS_SESSION_DATA(session_index).session_handle;
        payload.search_type = SEARCH_TYPE_GLOBALSEARCH;

        /* Handle the search start request in DP context */
        DP_PostEventToDPTask(DP_EVENT_SEARCH_DISPOSE,
            (const void *) &payload, sizeof(DP_GLOBAL_SEARCH_PAYLOAD));
        GS_SESSION_DATA(session_index).is_session_destroyed = TRUE;
    }
    else
    {
        EPGE_DBG(("ENGAPIGlobalSearchDestroy: Legacy path"));
        status = GSSEARCH_Destroy(search_handle);
    }

    EPGE_DBG(("ENGAPIGlobalSearchDestroy : status[%d]", status));
    EPGE_EXIT_DBG(("ENGAPIGlobalSearchDestroy"));
    return status;
}

GS_STATUS ENGAPIGlobalSearchStartMultiSearch(_in_ GLOBAL_SEARCH_FILTER_LIST *filter_list,
                                             _in_ GSA_SORT_CRITERIA_LIST * sort_criteria,
                                             _out_ ULONG *dp_search_handle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = INVALID_SESSION_INDEX;
    USHORT available_gs_slots = 0;
    USHORT available_multi_slots = 0;
    USHORT count = 0;
    SYSTEM_STATUS system_status;
    BOOLEAN is_multi_gsa = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchStartMultiSearch"));

    if ((filter_list == NULL) || (dp_search_handle == NULL) || (sort_criteria == NULL))
    {
        EPGE_ERROR_DBG(("ENGAPIGlobalSearchStartMultiSearch invalid params"));
        return GS_STATUS_INVALID_PARAM;
    }

    status = ValidateMultiSearchRequest(filter_list,&is_multi_gsa);
    available_gs_slots = (GSA_MAX_SEARCH_SESSIONS - (f_active_search_session_list.no_of_active_sessions));
    available_multi_slots = (GS_MAX_MULTI_SEARCH_SESSIONS - (f_active_gs_multi_session_list.no_of_active_multi_sessions));
    EPGE_DBG(("ENGAPIGlobalSearchStartMultiSearch: available_gs_slots:[%d] num_filter_criterion[%d]"\
        "no_of_active_sessions[%d] available_multi_session_slots[%d] no_of_active_multi_sessions[%d]",
        available_gs_slots, filter_list->num_filter_criterion,f_active_search_session_list.no_of_active_sessions,
        available_multi_slots, f_active_gs_multi_session_list.no_of_active_multi_sessions));

    if ((available_gs_slots >= filter_list->num_filter_criterion) &&
                (available_multi_slots > 0) && (GS_STATUS_OK == status))
    {
        /* Get the available slot in active session list */
        session_index = GetNextAvailableMultiSessionSlot();

        if (session_index != INVALID_SESSION_INDEX)
        {
            status = SetMultiSearchParameters(session_index, filter_list, sort_criteria, is_multi_gsa);
            if (GS_STATUS_OK == status)
            {
                status = CreateMultiSearchSession(session_index,is_multi_gsa);
                if (GS_STATUS_OK == status)
                {
                    /*Assigning search_handle*/
                    *dp_search_handle = MULTI_SESSION_DATA(session_index).session_handle;
                    if(FALSE == is_multi_gsa)
                    {
                        /*this posts to the dp task for running the search(currently only count is fetched there also).*/
                        system_status = CreateMultiSearchRequest(filter_list, &MULTI_SESSION_DATA(session_index));
                        EPGE_DBG(("ENGAPIGlobalSearchStartMultiSearch: CreateMultiSearchRequest: system_status[%d]",
                            system_status));

                        if (DP_API_STATUS_OK == system_status)
                        {
                            status = GS_STATUS_OK;
                        }
                        else
                        {
                            /*ELSE CASE is post to task failed case. fatal error.*/
                            EPGE_ERROR_DBG(("ENGAPIGlobalSearchStartMultiSearch: FATAL error: post to dp task failed"));
                        }
                    }
                    else
                    {
                        /*If it the globalsearch session is a gsa query,
                    it would be taken care in appengine context. need not post to DP task*/
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("ENGAPIGlobalSearchStartMultiSearch [FAILED] for session index: %d with session_handle[0x%X]",
                           session_index, MULTI_SESSION_DATA(session_index).session_handle));
                    /*freed up the multi session if the start fails inside the "CreateMultiSearchSession"*/
                }
            }

            /* Free up all the memories allocated for filters */
            if (GS_STATUS_OK != status)
            {
                for(count = 0; count <filter_list->num_filter_criterion; count++)
                {
                    FreeFilterResources(&(MULTI_SESSION_DATA(session_index).filter_list.filter[count]));
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIGlobalSearchStartMultiSearch:!!! Multi Search Session is full !!!"));
            status = GS_STATUS_NOT_OK;
        }
    }
    else
    {
        status = GS_STATUS_NOT_OK;
        EPGE_ERROR_DBG(("ENGAPIGlobalSearchStartMultiSearch FIlter validation failed"));
    }

    EPGE_DBG(("ENGAPIGlobalSearchStartMultiSearch : Exit status[%d] search_handle[%d]",
        status, *dp_search_handle));
    EPGE_EXIT_DBG(("ENGAPIGlobalSearchStartMultiSearch"));
    return status;
}

GS_STATUS ENGAPIGlobalSearchGetMultiSearchList(ULONG session_handle,
                                               GLOBAL_SEARCH_HANDLE_LIST *handle_list)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    USHORT count = 0;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchGetMultiSearchList"));

    if (NULL == handle_list)
    {
        EPGE_ERROR_DBG(("ENGAPIGlobalSearchGetMultiSearchList invalid params"));
        return GS_STATUS_INVALID_PARAM;
    }

    for (count = 0; count < GS_MAX_MULTI_SEARCH_SESSIONS; count++)
    {
        if (MULTI_SESSION_DATA(count).session_handle == session_handle)
        {
            *handle_list = MULTI_SESSION_DATA(count).session_handle_list;
            EPGE_DBG(("ENGAPIGlobalSearchGetMultiSearchList: num of handles[%d] Multi Handle[%x], GS handle [%x]",
                handle_list->num_handles,session_handle, *handle_list));
            gs_status = GS_STATUS_OK;
            break;
        }
    }

    EPGE_DBG(("ENGAPIGlobalSearchGetMultiSearchList: EXIT gs_status[%d]",gs_status));
    EPGE_EXIT_DBG(("ENGAPIGlobalSearchGetMultiSearchList"));
    return gs_status;
}

GS_STATUS ENGAPIGlobalSearchStopMultiSearch( ULONG session_handle)
{
    SYSTEM_STATUS system_status = DP_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchStopMultiSearch"));

    if (INVALID_SESSION_HANDLE != session_handle)
    {
        system_status = StopMultiSearchRequest(session_handle);
        EPGE_DBG(("ENGAPIGlobalSearchStopMultiSearch: StopMultiSearchRequest status[%d]",system_status));
    }

    EPGE_EXIT_DBG(("ENGAPIGlobalSearchStopMultiSearch"));
    return ((DP_API_STATUS_OK == system_status) ? GS_STATUS_OK: GS_STATUS_NOT_OK);
}

/* Global Search multi provider dispose is a SYNC operation */
GS_STATUS ENGAPIGlobalSearchDestroyMultiSearch( ULONG session_handle)
{
    SYSTEM_STATUS system_status = GS_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchDestroyMultiSearch"));

    if (INVALID_SESSION_HANDLE != session_handle)
    {
        system_status = DestroyMultiSearchRequest(session_handle);
        EPGE_DBG(("ENGAPIGlobalSearchDestroyMultiSearch: DestroyMultiSearchRequest status[%d] Handle[%x]",
                system_status,session_handle ));
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIGlobalSearchDestroyMultiSearch: wrong handle"));
    }

    EPGE_EXIT_DBG(("ENGAPIGlobalSearchDestroyMultiSearch"));
    return ((DP_API_STATUS_OK == system_status) ? GS_STATUS_OK: GS_STATUS_NOT_OK);
}

/* Gets the retrieve page actual results size */
GS_STATUS ENGAPIGlobalSearchGetSearchListSize(_in_ ULONG session_handle,
                                              _out_ USHORT *list_size)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    USHORT session_index = INVALID_SESSION_INDEX;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchGetSearchListSize"));

    gs_status = GetActiveSearchSessionIndex(session_handle, &session_index);
    if ((GS_STATUS_OK == gs_status) && (!IS_LEGACY_GSA_SESSION(session_handle)))
    {
        gs_status = DPGlobalSearch_GetRetrievedSearchListSize(session_handle, list_size);
    }
    else
    {
        gs_status = GSSEARCH_GetSearchListSize(session_handle, list_size);
    }

    EPGE_EXIT_DBG(("ENGAPIGlobalSearchGetSearchListSize"));

    return gs_status;
}

/* Gets the total search results size */
GS_STATUS ENGAPIGlobalSearchGetResultCount( ULONG session_handle,
                                           ULONG *num_of_elements)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    USHORT session_index = INVALID_SESSION_INDEX;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchGetResultCount"));

    gs_status = GetActiveSearchSessionIndex(session_handle, &session_index);
    if ((GS_STATUS_OK == gs_status) && (!IS_LEGACY_GSA_SESSION(session_handle)))
    {
        gs_status = DPGlobalSearch_GetResultCount(session_handle, num_of_elements);
    }
    else
    {
        gs_status = GSSEARCH_GetResultCount(session_handle, num_of_elements);
    }

    EPGE_EXIT_DBG(("ENGAPIGlobalSearchGetResultCount"));
    return gs_status;
}

GS_STATUS ENGAPIGlobalSearchRetrieveResults(_in_ ULONG session_handle,
                                            _in_ ULONG num_of_elements,
                                            _in_ ULONG retrieval_flag,
                                            _in_ LONG skip_count)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    USHORT session_index = INVALID_SESSION_INDEX;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchRetrieveResults"));

    gs_status = GetActiveSearchSessionIndex(session_handle, &session_index);
    if ((GS_STATUS_OK == gs_status) && (!IS_LEGACY_GSA_SESSION(session_handle)))
    {
        gs_status = DPGlobalSearch_RetrieveResults(session_handle,num_of_elements,
            retrieval_flag,skip_count);
    }
    else
    {
        gs_status = GSSEARCH_RetrieveResults(session_handle,num_of_elements,
            retrieval_flag,skip_count);
    }

    EPGE_EXIT_DBG(("ENGAPIGlobalSearchRetrieveResults"));
    return gs_status;
}

GS_STATUS ENGAPIGlobalSearchGetResultSourceTypeArray(_in_ ULONG session_handle,
                                                     _out_ CONTENT_SOURCE_TYPE *source_types,
                                                     _out_ BOOLEAN *collapsed_array,
                                                     _out_ ULONG *item_type,
                                                     _in_ ULONG list_size)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    USHORT session_index = INVALID_SESSION_INDEX;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchGetResultSourceTypeArray"));

    gs_status = GetActiveSearchSessionIndex(session_handle, &session_index);
    if ((GS_STATUS_OK == gs_status) && (!IS_LEGACY_GSA_SESSION(session_handle)))
    {
        gs_status = DPGlobalSearch_GetResultSourceTypeArray(session_handle,
            source_types,collapsed_array,item_type,list_size);
    }
    else
    {
        gs_status = GSSEARCH_GetResultSourceTypeArray(session_handle,
            source_types,collapsed_array,item_type,list_size);
    }

    EPGE_EXIT_DBG(("ENGAPIGlobalSearchGetResultSourceTypeArray"));
    return gs_status;
}

GS_STATUS ENGAPIGlobalSearchGetSearchResultList(_in_ ULONG session_handle,
                                                _in_out_ SEARCH_RESULT_ELEM *result_array)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    USHORT session_index = INVALID_SESSION_INDEX;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchGetSearchResultList"));

    gs_status = GetActiveSearchSessionIndex(session_handle, &session_index);
    if ((GS_STATUS_OK == gs_status) && (!IS_LEGACY_GSA_SESSION(session_handle)))
    {
        gs_status = DPGlobalSearch_GetSearchResultList(session_handle, result_array);
    }
    else
    {
        gs_status = GSSEARCH_GetSearchResultList(session_handle, result_array);
    }

    EPGE_EXIT_DBG(("ENGAPIGlobalSearchGetSearchResultList"));
    return gs_status;
}

GS_STATUS ENGAPIGlobalSearchDestroySearchResultListCache(_in_ ULONG session_handle)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    USHORT session_index = INVALID_SESSION_INDEX;
    ULONG retrieved_count = 0;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchDestroySearchResultListCache"));
    EPGE_DBG(("ENGAPIGlobalSearchDestroySearchResultListCache : session_handle[%d]", session_handle));

    gs_status = GetActiveSearchSessionIndex(session_handle, &session_index);
    if ((GS_STATUS_OK == gs_status) && (!IS_LEGACY_GSA_SESSION(session_handle)))
    {
        retrieved_count = GS_SESSION_DATA(session_index).retrieval_info.retrieved_count;
        gs_status = DPUtil_DestroySearchResultList(&GS_SESSION_DATA(session_index).retrieval_info.result_list,
            &retrieved_count);
        EPGE_DBG(("ENGAPIGlobalSearchDestroySearchResultListCache: DPUtil_DestroySearchResultList status %d",
            gs_status));
    }
    else
    {
        EPGE_DBG(("ENGAPIGlobalSearchDestroySearchResultListCache: Legacy path"));
        gs_status = GSSEARCH_DestroySearchResultListCache(session_handle);
    }
    EPGE_DBG(("ENGAPIGlobalSearchDestroySearchResultListCache: return status: [%d]", gs_status));
    EPGE_EXIT_DBG(("ENGAPIGlobalSearchDestroySearchResultListCache"));

    return gs_status;
}

GS_STATUS ENGAPIGlobalSearchGetLastRetrievedStartIndex(_in_ ULONG search_handle,
    _out_ ULONG* start_index)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    USHORT session_index = INVALID_SESSION_INDEX;

    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchGetLastRetrievedStartIndex"));
    EPGE_DBG(("ENGAPIGlobalSearchGetLastRetrievedStartIndex : session_handle[%d]", search_handle));

    gs_status = GetActiveSearchSessionIndex(search_handle, &session_index);
    if ((GS_STATUS_OK == gs_status) && (!IS_LEGACY_GSA_SESSION(search_handle)))
    {
        *start_index = GS_SESSION_DATA(session_index).retrieval_info.last_retrieved_start_index;
        gs_status = GS_STATUS_OK;
    }
    else
    {
        EPGE_DBG(("ENGAPIGlobalSearchGetLastRetrievedStartIndex: Legacy path"));
        gs_status = GSSEARCH_GetLastRetrievedStartIndex(search_handle, start_index);
    }
    EPGE_DBG(("ENGAPIGlobalSearchGetLastRetrievedStartIndex: return status: [%d]", gs_status));
    EPGE_EXIT_DBG(("ENGAPIGlobalSearchGetLastRetrievedStartIndex"));

    return gs_status;
}

GS_STATUS ENGAPIGlobalSearchExpandResults(_in_ UBYTE *search_language, _in_ ULONG session_handle,
    _in_ UBYTE *collapse_id, _in_ ULONG source)
{
    return GSSEARCH_ExpandResults(search_language, session_handle, collapse_id, source);
}

GS_STATUS ENGAPIGlobalSearchAutoCompleteStart(_in_ AUTOCOMPLETE_SEARCH_FILTER *filter,
    _in_ UBYTE *search_string, _in_out_ ULONG *session_handle)
{
    return GSAUTOCOMPLETE_SearchStart(filter, search_string, session_handle);
}

GS_STATUS ENGAPIGlobalSearchAutoCompleteDestroy(_in_ ULONG session_handle)
{
    return GSAUTOCOMPLETE_SearchDestroy(session_handle);
}

GS_STATUS ENGAPIGlobalSearchAutoCompleteStop(_in_ ULONG session_handle)
{
    return GSAUTOCOMPLETE_SearchStop(session_handle);
}

GS_STATUS ENGAPIGlobalSearchGetAutoCompleteListSize(_in_ ULONG session_handle, _out_ USHORT *list_size)
{
    return GSAUTOCOMPLETE_GetResultListSize(session_handle, list_size);
}

GS_STATUS ENGAPIGlobalSearchGetAutoCompleteResultList(_in_ ULONG session_handle,
    _in_out_ AUTOCOMPLETE_RESULT *result_array, _in_ ULONG list_size)
{
    return GSAUTOCOMPLETE_GetResultList(session_handle, result_array, list_size);
}

GS_STATUS ENGAPIGlobalSearchGetSuggestionLetters(_in_ ULONG session_handle,
    _in_out_ SYSTEMSTRING_Handle *sys_string)
{
    return GSAUTOCOMPLETE_GetSuggestionLetters(session_handle, sys_string);
}

GS_STATUS ENGAPIGlobalSearchDestroyAutoCompleteResultListCache(_in_ ULONG session_handle)
{
    return GSAUTOCOMPLETE_DestroyResultListCache(session_handle);
}

GS_STATUS ENGAPIGlobalSearchSaveRecentSearchQuery(_in_ GLOBAL_SEARCH_FILTER *filter,
    _in_ GSA_SORT_CRITERIA_LIST *sort_criteria)
{
    return GSHISTORY_SaveRecentSearchQuery(filter, sort_criteria);
}

USHORT ENGAPIGlobalSearchGetHistoryListSize(void)
{
    return GSHISTORY_GetHistoryListSize();
}

GS_STATUS ENGAPIGlobalSearchGetSearchHistory(_in_out_ SEARCH_HISTORY_INFO *search_history,
    _in_ USHORT list_size)
{
    return GSHISTORY_GetSearchHistory(search_history, list_size);
}

GS_STATUS ENGAPIGlobalSearchClearSearchHistory(void)
{
    return GSHISTORY_ClearSearchHistory();
}

void ENGAPIGlobalSearchShutDown(void)
{
    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchShutDown"));

    GSSEARCH_ShutDown();
    GSAUTOCOMPLETE_ShutDown();

    EPGE_EXIT_DBG(("ENGAPIGlobalSearchShutDown"));
}


/* Method to Handle the search events in Data pacaker Context */
void DP_EventHandler(_in_ uint32_t event,
                     _in_ void* payload,
                     _in_ uint32_t payload_length)
{
    DP_GLOBAL_SEARCH_PAYLOAD    *dp_search_payload = (DP_GLOBAL_SEARCH_PAYLOAD*)payload;
    AP_PL_GLOBALSEARCH_EVENT    search_payload = {0};
    sqlite3                     *dbe_db_handle = NULL;
    STATUS                      status = OK;
    BOOLEAN                     is_semaphore_locked = FALSE;

    EPGE_ENTRY_DBG(("DP_EventHandler"));
    EPGE_DBG(("DP_EventHandler : event[%d]", event));

    if (dp_search_payload != NULL)
    {
        /* No need to open the DB and prepare the statements for search stop and dispose events */
        if( (DP_EVENT_SEARCH_STOP != event) &&
            (DP_EVENT_SEARCH_DISPOSE != event) &&
            (DP_EVENT_MULTI_SEARCH_STOP != event) &&
            (OK == (status = DPVODDB_SemLock())) )
        {
            is_semaphore_locked = TRUE;
            status = DPVODDB_OpenDB(&dbe_db_handle);
            EPGE_DBG(("DP_EventHandler: DPVODDB_OpenDB: status[%d]", status));
            status |= DPVODDB_PrepareStatements(dbe_db_handle);
            EPGE_DBG(("DP_EventHandler: DPVODDB_PrepareStatements: status[%d]", status));
        }

        if (OK == status)
        {
            switch(event)
            {
                case DP_EVENT_SEARCH_START:
                    HandleSearchStartRequest(payload);
                    break;

                case DP_EVENT_SEARCH_STOP:
                    HandleSearchStopRequest(payload);
                    break;

                case DP_EVENT_SEARCH_DISPOSE:
                    HandleSearchDisposeRequest(payload);
                    break;

                case DP_EVENT_SEARCH_RETRIEVE:
                    HandleSearchRetrieveRequest(payload);
                    break;

                case DP_EVENT_MULTI_SEARCH_START:
                    HandleMultiSearchStartRequest(payload);
                    break;

                case DP_EVENT_MULTI_SEARCH_STOP:
                    HandleMultiSearchStopRequest(payload);
                    break;

                default:
                    break;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("DP_EventHandler: DB open/Preparing statements Failed: status[%d]", status));
            search_payload.search_operation = SEARCH_OPERATION_START;
            search_payload.data.pl_search_status.response.search_status = GSA_SEARCH_STATUS_FAILED;
            search_payload.data.pl_search_status.session_handle = dp_search_payload->session_handle;
            status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
                sizeof(AP_PL_GLOBALSEARCH_EVENT));
        }

        /* We need to unlock the semaphore only if we locked it earlier */
        if(is_semaphore_locked)
        {
            DPVODDB_SemUnlock();
        }
    }
    EPGE_EXIT_DBG(("DP_EventHandler"));
}

/* Method to Handle the search events in App task Context */
GS_STATUS DPGLOBALSEARCH_Handler(_in_ ULONG event,
                                 _in_ void* payload)
{
    AP_PL_GLOBALSEARCH_EVENT *search_payload = (AP_PL_GLOBALSEARCH_EVENT*)payload;
    GS_STATUS status = GS_STATUS_NOT_OK;
    BOOLEAN is_legacy = TRUE;
    GSA_OPERATION_HANDLE session_handle = GSA_INVALID_HANDLE;

    EPGE_ENTRY_DBG(("DPGLOBALSEARCH_Handler"));
    EPGE_DBG(("DPGLOBALSEARCH_Handler : event[%ld]", event));

    if (search_payload != NULL)
    {
        EPGE_DBG(("DPGLOBALSEARCH_Handler : search_operation[%ld]", search_payload->search_operation));

#ifdef FEATURE_GLOBAL_SEARCH
        status = IsLegacyQuery(event, search_payload, &is_legacy, &session_handle);
        if ((GS_STATUS_OK == status) && (IS_LEGACY_GSA_SESSION(session_handle)))
        {
            /*start notification needs handling in dpglobalsearch. to convert regular handle to multihandle*/
            if(SEARCH_OPERATION_START != search_payload->search_operation)
            {
                is_legacy = TRUE;
                if(SEARCH_OPERATION_DESTROY == search_payload->search_operation)
                {
                    status = ClearLegacyGsSession(session_handle);
                    /*status is ignored*/
                }
            }
        }
        if(TRUE == is_legacy)
        {
            if (GS_STATUS_OK == (status = GSAUTOCOMPLETE_Handler(event, payload)))
            {
                EPGE_DBG(("DPGLOBALSEARCH_Handler : is AutoComplete Search update"));
            }
            else if (GS_STATUS_OK == (status = GSSEARCH_Handler(event, payload)))
            {
                EPGE_DBG(("DPGLOBALSEARCH_Handler : is Global Search update"));
            }
        }
        else
#endif /*FEATURE_GLOBAL_SEARCH*/
        {
            EPGE_DBG(("DPGLOBALSEARCH_Handler search_operation[%d]", search_payload->search_operation));

            switch (search_payload->search_operation)
            {
                case SEARCH_OPERATION_START:
                    status = HandleSearchStartNotification(&(search_payload->data.pl_search_status));
                    break;

                case SEARCH_OPERATION_STOP:
                    status = HandleSearchStopNotification(&(search_payload->data.pl_search_stop));
                    break;

                case SEARCH_OPERATION_LIST_RETRIEVE:
                    status = HandleSearchRetrieveNotification(&(search_payload->data.pl_search_retrieve));
                    break;

                case SEARCH_OPERATION_DESTROY:
                    status = HandleSearchCloseNotification(&(search_payload->data.pl_search_close));
                    break;

                default:
                    EPGE_DBG(("!!! DPGLOBALSEARCH_Handler: DEFAULT case"));
                    break;
            } /* End Switch */
        }
    }

    EPGE_DBG(("DPGLOBALSEARCH_Handler status[%d]", status));
    EPGE_EXIT_DBG(("DPGLOBALSEARCH_Handler"));
    return status;
}

/* Handling search start in DP context */
GS_STATUS DPGlobalSearch_Start(_in_ GLOBAL_SEARCH_FILTER* filter,
                               _in_ GSA_SORT_CRITERIA_LIST *sort_criteria,
                               _in_ USHORT session_index)
{
    USHORT res_count = 0;
    GS_STATUS status = GS_STATUS_NOT_OK;
    sqlite3_stmt *stmt = NULL;
    USHORT stmt_type   = DP_STMT_TYPE_LAST;

    EPGE_ENTRY_DBG(("DPGlobalSearch_Start"));
    if ((NULL == filter) || (NULL == sort_criteria))
    {
        EPGE_ERROR_DBG(("DPGlobalSearch_Start invalid params"));
        return GS_STATUS_INVALID_PARAM;
    }

    EPGE_DBG(("DPGlobalsearch: DP_GLOBALSEARCHSTART : filter type recommendation is <%s>",(TRUE == IS_RCMD_QUERY(filter))?"SET":"NOT SET"));

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) &
        FILTER_MASK_CONTENT_LOCATOR_LIST) == FILTER_MASK_CONTENT_LOCATOR_LIST)
    {
        EPGE_DBG(("DPGlobalsearch: DP_STMT_TYPE_COUNT_CONTENT_PER_CONTENT_INST_ID"));
        stmt_type = DP_STMT_TYPE_COUNT_CONTENT_PER_CONTENT_INST_ID;
    }
    else if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) &
        FILTER_MASK_CLASSIFICATION_ID) == FILTER_MASK_CLASSIFICATION_ID)
    {
        EPGE_DBG(("DPGlobalsearch: DP_STMT_TYPE_COUNT_PER_CLASSIF_NODE"));
        stmt_type = DP_STMT_TYPE_COUNT_PER_CLASSIF_NODE;
    }
    else
    {
        EPGE_DBG(("DPGlobalsearch: DP_STMT_TYPE_COUNT_PER_GROUP"));
        stmt_type = DP_STMT_TYPE_COUNT_PER_GROUP;
    }

    if(OK == DPVODDB_GetPreparedStatements(stmt_type, IS_RCMD_QUERY(filter), &stmt))
    {
        status = DPSQL_ExecuteStatement(filter,stmt_type, stmt, &res_count);
    }

    if(GS_STATUS_OK == status)
    {
        GS_SESSION_DATA(session_index).total_num_results = res_count;
        GS_SESSION_DATA(session_index).is_session_destroyed = FALSE;
        EPGE_DBG(("DPGlobalSearch_Start: DPSQL_ExecuteStatement:res_count[%d] no_of_active_sessions[%d]",
                    res_count, f_active_search_session_list.no_of_active_sessions));
        GS_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_START_COMPLETED;
    }
    else
    {
        EPGE_ERROR_DBG(("DPGlobalSearch_Start: DPSQL_ExecuteStatement Failed"));
    }

    EPGE_DBG(("DPGlobalSearch_Start: status[%d]",status));
    EPGE_EXIT_DBG(("DPGlobalSearch_Start"));
    return status;
}

GS_STATUS DPGlobalSearch_GetResultCount( ULONG session_handle,
                                         ULONG *num_of_elements)
{
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    USHORT count = 0;

    EPGE_ENTRY_DBG(("DPGlobalSearch_GetResultCount"));

    if ((GSA_INVALID_HANDLE == session_handle) ||(NULL == num_of_elements))
    {
        EPGE_ERROR_DBG(("DPGlobalSearch_GetResultCount invalid params"));
        return GS_STATUS_INVALID_PARAM;
    }

    for (count = 0; count < GSA_MAX_SEARCH_SESSIONS; count++)
    {
        if (GS_SESSION_DATA(count).session_handle == session_handle)
        {
            *num_of_elements = GS_SESSION_DATA(count).total_num_results;
            EPGE_DBG(("DPGlobalSearch_GetResultCount: session_handle[0x%x] count[%d] num of results [%d]",
                session_handle,count, *num_of_elements));
            gs_status = GS_STATUS_OK;
            break;
        }
    }

    EPGE_DBG(("DPGlobalSearch_GetResultCount: EXIT gs_status[%d]",gs_status));
    EPGE_EXIT_DBG(("DPGlobalSearch_GetResultCount"));

    return gs_status;
}

GS_STATUS DPGlobalSearch_Destroy( ULONG session_handle)
{
    USHORT session_index = INVALID_SESSION_INDEX;
    GS_STATUS status = GS_STATUS_NOT_OK;
    AP_PL_GLOBALSEARCH_EVENT payload = {0};

    EPGE_ENTRY_DBG(("DPGlobalSearch_Destroy"));
    EPGE_DBG(("DPGlobalSearch_Destroy : session_handle[%d]", session_handle));

    status = GetActiveSearchSessionIndex(session_handle, &session_index);
    if (GS_STATUS_OK == status)
    {
        DPUtil_DestroySearchResultList(&GS_SESSION_DATA(session_index).retrieval_info.result_list,
            &GS_SESSION_DATA(session_index).total_num_results);

        payload.search_operation = SEARCH_OPERATION_DESTROY;
        payload.data.pl_search_stop.status = GSA_SEARCH_CLOSE_SUCCESS;
        payload.data.pl_search_stop.session_handle = session_handle;

        status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
            sizeof(AP_PL_GLOBALSEARCH_EVENT));
        EPGE_DBG(("DPGlobalSearch_Destroy: search_handle[%d]  status[%d] ",
            session_handle, status));
    }
    EPGE_EXIT_DBG(("DPGlobalSearch_Destroy"));
    return status;

}

GS_STATUS DPGlobalSearch_RetrieveResults(_in_ ULONG session_handle,
                                         _in_ ULONG num_of_elements,
                                         _in_ ULONG retrieval_flag,
                                         _in_ LONG skip_count)
{
    DP_GLOBAL_SEARCH_PAYLOAD   payload = {0};
    SYSTEM_STATUS            system_status = SYSTEM_STATUS_NOT_OK;
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;

    payload.session_handle = session_handle;
    payload.search_type = SEARCH_TYPE_GLOBALSEARCH;

    gs_status = GetActiveSearchSessionIndex(session_handle, &session_index);

    if (GS_STATUS_OK == gs_status)
    {
        if (GS_SESSION_DATA(session_index).session_status == GLOBAL_SEARCH_STATUS_IN_RETRIVAL)
        {
            EPGE_DBG(("DPGlobalSearch_RetrieveResults: List retrieval in progress"));
            gs_status = GS_STATUS_LIST_RETRIEVAL_IN_PROGRESS;
        }
        else if ( (GS_SESSION_DATA(session_index).session_status == GLOBAL_SEARCH_STATUS_RETRIVAL_COMPLETED) ||
            (GS_SESSION_DATA(session_index).session_status == GLOBAL_SEARCH_STATUS_START_COMPLETED) )
        {
            GS_SESSION_DATA(session_index).retrieval_info.skip_count = skip_count;
            GS_SESSION_DATA(session_index).retrieval_info.size = num_of_elements;
            GS_SESSION_DATA(session_index).retrieval_info.direction = retrieval_flag;
            GS_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_IN_RETRIVAL;

            /* Handle the search retrieve in DP context */
            system_status = DP_PostEventToDPTask(DP_EVENT_SEARCH_RETRIEVE,
                (const void *) &payload, sizeof(DP_GLOBAL_SEARCH_PAYLOAD));
            gs_status = ((DP_API_STATUS_OK == system_status) ? GS_STATUS_OK: GS_STATUS_NOT_OK);
        }
        else
        {
            EPGE_ERROR_DBG(("DPGlobalSearch_RetrieveResults: invalid request"));
            gs_status = GS_STATUS_NOT_OK;
        }
    }

    return gs_status;
}

GS_STATUS DPGlobalSearch_GetRetrievedSearchListSize(_in_ ULONG session_handle,
                                                    _out_ USHORT *list_size)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = INVALID_SESSION_INDEX;

    EPGE_ENTRY_DBG(("DPGlobalSearch_GetRetrievedSearchListSize"));
    EPGE_DBG(("DPGlobalSearch_GetRetrievedSearchListSize : session_handle[%d]", session_handle));

    if ((GSA_INVALID_HANDLE == session_handle) && (NULL == list_size))
    {
        EPGE_ERROR_DBG(("DPGlobalSearch_GetRetrievedSearchListSize: Invalid parameters"));
        EPGE_EXIT_DBG(("DPGlobalSearch_GetRetrievedSearchListSize"));
        return status;
    }

    status = GetActiveSearchSessionIndex(session_handle, &session_index);

    if (GS_STATUS_OK == status)
    {
        *list_size = GS_SESSION_DATA(session_index).retrieval_info.retrieved_count;
        EPGE_DBG(("DPGlobalSearch_GetRetrievedSearchListSize: list_size: [%d]",
            *list_size));
    }
    else
    {
         EPGE_ERROR_DBG(("DPGlobalSearch_GetRetrievedSearchListSize: Session does not exist"));
    }

    EPGE_DBG(("DPGlobalSearch_GetRetrievedSearchListSize: return status: [%d]", status));
    EPGE_EXIT_DBG(("DPGlobalSearch_GetRetrievedSearchListSize"));

    return status;
}

GS_STATUS DPGlobalSearch_GetResultSourceTypeArray(_in_ ULONG session_handle,
                                                  _out_ CONTENT_SOURCE_TYPE *source_types,
                                                  _out_ BOOLEAN *collapsed_array,
                                                  _out_ ULONG *item_type,
                                                  _in_ ULONG list_size)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;
    GLOBAL_SEARCH_SESSION_INFO *sessn_info = NULL;
    SYSTEMUTIL_DLIST_ListNode_t temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SEARCH_RESULT_ELEM *result_elem = NULL;
    ULONG counter = 0;

    EPGE_ENTRY_DBG(("DPGlobalSearch_GetResultSourceTypeArray"));

    if ((NULL == source_types) || (NULL == collapsed_array) || (NULL == item_type)
        || (GSA_INVALID_HANDLE == session_handle))
    {
        EPGE_ERROR_DBG(("DPGlobalSearch_GetResultSourceTypeArray: Invalid parameters: handle:%x",session_handle));
        EPGE_EXIT_DBG(("DPGlobalSearch_GetResultSourceTypeArray"));
        return status;
    }

    status = GetActiveSearchSessionIndex(session_handle, &session_index);

    EPGE_DBG(("DPGlobalSearch_GetResultSourceTypeArray: session_handle: [0x%x] session_index: [%u] list_size: [%u] status: [%d]",
        session_handle, session_index, list_size, status));

    if (GS_STATUS_OK == status)
    {
        sessn_info  = &GS_SESSION_DATA(session_index);

        EPGE_DBG(("DPGlobalSearch_GetResultSourceTypeArray: num_result_elems: [%d] result_list [%x]",
            sessn_info->total_num_results, sessn_info->retrieval_info.result_list));

        if ((sessn_info->total_num_results > 0) &&
            (sessn_info->retrieval_info.result_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
        {
            /* Fill the Array */
            for (counter = 0; counter < list_size; counter++)
            {
                temp_node = (SYSTEMUTIL_DLIST_ListNode_t)GetNextListNode((SYSTEMUTIL_DLIST_List_t)sessn_info->retrieval_info.result_list, temp_node);

                if (temp_node != (SYSTEMUTIL_DLIST_ListNode_t)SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
                {
                    result_elem = (SEARCH_RESULT_ELEM *)SYSTEMUTIL_DLIST_NodeGet(temp_node);

                    if (result_elem != NULL)
                    {
                        EPGE_DBG(("DPGlobalSearch_GetResultSourceTypeArray Result source type[%d]",
                            result_elem->result_source_type));
                        source_types[counter] = result_elem->result_source_type;
                        collapsed_array[counter] = result_elem->is_collapsed;
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("DPGlobalSearch_GetResultSourceTypeArray: result_elem is NULL"));
                        status = GS_STATUS_NOT_OK;
                        break;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("DPGlobalSearch_GetResultSourceTypeArray: "\
                                    "Element not present. Cannot retrieve the result type."));
                    status = GS_STATUS_NOT_OK;
                    break;
                }
            } /* End for (counter = 0 .. */
        }
        else
        {
            EPGE_ERROR_DBG(("DPGlobalSearch_GetResultSourceTypeArray: "\
                            "Result List is not retrieved at all."));
            status = GS_STATUS_NOT_OK;
        }
    }

    EPGE_DBG(("DPGlobalSearch_GetResultSourceTypeArray: return status: [%d]", status));
    EPGE_EXIT_DBG(("DPGlobalSearch_GetResultSourceTypeArray"));

    return status;
}

GS_STATUS DPGlobalSearch_GetSearchResultList(_in_ ULONG session_handle,
                                                _in_out_ SEARCH_RESULT_ELEM *result_array)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;
    GLOBAL_SEARCH_SESSION_INFO *session_info = NULL;
    SYSTEMUTIL_DLIST_ListNode_t temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    USHORT count = 0;
    SEARCH_RESULT_ELEM *result_elem = NULL;

    EPGE_ENTRY_DBG(("DPGlobalSearch_GetSearchResultList"));

    if ((session_handle == GSA_INVALID_HANDLE) || (NULL == result_array))
    {
        EPGE_ERROR_DBG(("DPGlobalSearch_GetSearchResultList: Invalid parameters"));
        EPGE_EXIT_DBG(("DPGlobalSearch_GetSearchResultList"));
        return status;
    }

    status = GetActiveSearchSessionIndex(session_handle, &session_index);

    EPGE_DBG(("DPGlobalSearch_GetSearchResultList: session_handle: [0x%x] "\
              "session_index: [%u] status: [%d]",session_handle, session_index, status));

    if (GS_STATUS_OK == status)
    {
        session_info = &GS_SESSION_DATA(session_index);

        EPGE_DBG(("DPGlobalSearch_GetSearchResultList: num_result_elems: [%d] result_list: [%x]",
            session_info->total_num_results, session_info->retrieval_info.result_list));

        if ((session_info->retrieval_info.result_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) &&
                (session_info->total_num_results > 0))
        {
            for (count = 0; count < session_info->retrieval_info.retrieved_count ; count++)
            {
                temp_node = (SYSTEMUTIL_DLIST_ListNode_t)GetNextListNode((SYSTEMUTIL_DLIST_List_t)session_info->retrieval_info.result_list,temp_node);

                if (temp_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    result_elem = (SEARCH_RESULT_ELEM *)SYSTEMUTIL_DLIST_NodeGet(temp_node);
                    memcpy(&result_array[count], result_elem, sizeof(SEARCH_RESULT_ELEM));
                    EPGE_DBG(("result_source_type[%d] content_identifier[%s]",
                        result_array[count].result_source_type,
                        result_array[count].locator.content_identifier));
                }
                else
                {
                    EPGE_ERROR_DBG(("DPGlobalSearch_GetSearchResultList: temp_node is NULL."));
                    break;
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("DPGlobalSearch_GetSearchResultList: Insufficient results"));
            status = GS_STATUS_NOT_OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("DPGlobalSearch_GetSearchResultList: Session does not exist"));
    }

    EPGE_EXIT_DBG(("DPGlobalSearch_GetSearchResultList"));
    return status;
}

/*********************** STATIC FUNCTION DEFINITIONS *************************/
static SYSTEM_STATUS CreateSearchRequest(_in_ ULONG session_handle)
{
    DP_GLOBAL_SEARCH_PAYLOAD payload = {0};
    SYSTEM_STATUS           system_status;

    /* Prepare notification search initiated for Application as the create
    request is being called */
    payload.session_handle = session_handle;
    payload.search_type = SEARCH_TYPE_GLOBALSEARCH;

    /* Handle the search start request in DP context */
    system_status = DP_PostEventToDPTask(DP_EVENT_SEARCH_START,
        (const void *) &payload, sizeof(DP_GLOBAL_SEARCH_PAYLOAD));

    return system_status;
}

static BOOLEAN ValidateGlobalSearchFilterForDP(_in_ GLOBAL_SEARCH_FILTER* filter)
{
    BOOLEAN is_valid = FALSE;
    unsigned long long int filter_mask = FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo);

    EPGE_DBG(("ValidateGlobalSearchFilterForDP: filter_mask hi: [%x], filter_mask lo: [%x] type:[%d] source:[%d]: origin type %d",
        filter->filter_mask_hi, filter->filter_mask_lo,filter->search_type,filter->source, filter->recs_filter.org_type));

    /* Check whether only classification id is set or only Group locator filter is set, then search is DP search*/
    if (((filter->search_type == GSA_SEARCH_TYPE_NORMAL_SEARCH) || (filter->search_type == GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH))&&
        (filter->source == GSA_SEARCH_SOURCE_VOD))
    {
        if ( ((filter_mask & FILTER_MASK_CLASSIFICATION_ID) == FILTER_MASK_CLASSIFICATION_ID) ||
             ((filter_mask & FILTER_MASK_GROUP_CONTENT_LOCATOR) == FILTER_MASK_GROUP_CONTENT_LOCATOR) ||
             (((filter_mask & FILTER_MASK_CONTENT_LOCATOR_LIST) == FILTER_MASK_CONTENT_LOCATOR_LIST) &&
               (filter->no_of_loc <= MAX_CONTENT_INST_ID_SUPPORTED)))
        {
            if (!(filter_mask & DP_NON_SUPPORTED_FILTER_MASK))
            {
                is_valid = TRUE;
            }
        }
        if ((GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH == filter->search_type) &&
            (GSA_RECOMMENDATION_ORIGIN_TYPE_CACHED_RECOMMENDATIONS != filter->recs_filter.org_type))
        {
            EPGE_DBG(("srcType does not match [%d]",filter->recs_filter.org_type));
            /*only cached recommendations are supported*/
            is_valid = FALSE;
        }
    }
    return is_valid;
}

static GS_STATUS GetActiveSearchSessionIndex(_in_ ULONG session_handle,
                                       _out_ USHORT *session_index)
{
    USHORT count = 0;
    GS_STATUS status = GS_STATUS_NOT_OK;

    if (session_handle == GSA_INVALID_HANDLE)
    {
        return status;
    }

    for (count = 0; count < GSA_MAX_SEARCH_SESSIONS; count++)
    {
        if (GS_SESSION_DATA(count).session_handle == session_handle)
        {
            *session_index = count;
            status = GS_STATUS_OK;
            break;
        }
    }

    EPGE_DBG(("GetActiveSearchSessionIndex : Exit session_index[%d] handle[0x%x] status[%d]",
        *session_index, session_handle, status));
    return status;
}

/* Method to Notify the search status to JNI/Java application in App task Context */
static void NotifyJavaSearchStatus( _in_ SEARCH_STATUS status,
                               _in_ ULONG session_handle,
                               _in_ USHORT session_index,
                               _in_ BOOLEAN is_multi_search)
{
    BOOLEAN destroy_list = TRUE;
    NotifySearchStatusHandler gs_notify_handler = NULL;

    EPGE_DBG(("NotifyJavaSearchStatus: STATUS[%d] destroyed: [%d] is multi[%d], handle[0x%X]",
        status, GS_SESSION_DATA(session_index).is_session_destroyed,is_multi_search,session_handle));

    if (GS_STATUS_OK == GLOBALSEARCH_GetNotificationHandler(&gs_notify_handler))
    {
        if ((is_multi_search) || (GS_SESSION_DATA(session_index).is_session_destroyed == FALSE) ||
            (status == SEARCH_DISPOSE_SUCCESS) ||
            (status == SEARCH_DISPOSE_FAILED))
        {
            /* Notify to Application only if session destroy is not requested. */
            gs_notify_handler(status, session_handle, SEARCH_TYPE_GLOBALSEARCH);
            destroy_list = FALSE;
        }
    }
    else
    {
        EPGE_DBG(("NotifyJavaSearchStatus: !!! Handler not registered !!!"));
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
        DPUtil_DestroySearchResultList(&GS_SESSION_DATA(session_index).retrieval_info.result_list,
            &GS_SESSION_DATA(session_index).total_num_results);
    }

}

static UBYTE GetMultiSessionIndexFromSearchHandle(ULONG session_handle)
{
    int gs_idx, multi_idx;
    int multi_session_index = INVALID_SESSION_INDEX;

    for(multi_idx = 0; multi_idx < GS_MAX_MULTI_SEARCH_SESSIONS; multi_idx++)
    {
        if (MULTI_SESSION_DATA(multi_idx).session_handle != GSA_INVALID_HANDLE)
        {
            for(gs_idx = 0; gs_idx < MULTI_SESSION_DATA(multi_idx).session_handle_list.num_handles; gs_idx++)
            {
                if(MULTI_SESSION_DATA(multi_idx).session_handle_list.session_handle[gs_idx] == session_handle)
                {
                    multi_session_index = multi_idx;
                    break;
                }

            }
            if(INVALID_SESSION_INDEX != multi_session_index)
            {
                /*got the multi handle.. need not loop further*/
                break;
            }
        }
    }
    EPGE_DBG(("GetMultiSessionIndexFromSearchHandle: GS session Handle[0x%X], Multi ssn handle [0x%X]",
            session_handle,(INVALID_SESSION_INDEX != multi_session_index)? MULTI_SESSION_DATA(multi_session_index).session_handle:0xFF));

    return multi_session_index;
}

static GS_STATUS HandleSearchStartNotification(AP_PL_SEARCH_STATUS_EVENT* start_pl)
{
    GS_STATUS status = GS_STATUS_OK;
    SEARCH_STATUS search_status = SEARCH_FAILED;
    USHORT session_index = INVALID_SESSION_INDEX;
    BOOLEAN is_multi_search = TRUE;
    int gs_idx = INVALID_SESSION_INDEX;
    int multi_idx = INVALID_MULTI_SESSION_INDEX;
	/*not expecting null for start_pl: handled in caller context*/
    GSA_OPERATION_HANDLE session_handle = start_pl->session_handle;

    EPGE_DBG(("HandleSearchStartNotification: status: [%d] session_handle: [0x%X]",
        start_pl->status, session_handle));

    status = GetActiveMultiSearchSessionIndex(session_handle, &session_index);
    if ((GS_STATUS_OK != status) || (INVALID_SESSION_INDEX == session_index))
    {
        is_multi_search = FALSE;
        status = GetActiveSearchSessionIndex(session_handle, &session_index);
    }

    if (GS_STATUS_OK == status)
    {
        switch (start_pl->response.search_status)
        {
            case GSA_SEARCH_STATUS_INITIATED:
                search_status = SEARCH_INITIATED;
                break;

            case GSA_SEARCH_STATUS_COMPLETE:
                search_status = SEARCH_COMPLETED;
                break;

            case GSA_SEARCH_STATUS_INTERRUPTED:
            case GSA_SEARCH_STATUS_TIMEOUT_STOPPED:
            case GSA_SEARCH_STATUS_FAILED:
            case GSA_SEARCH_STATUS_TIMEOUT_RESULTS_AVAILABLE:
                search_status = SEARCH_FAILED;
                break;

            default:
                break;
        }


        if ((!is_multi_search) && (IS_LEGACY_GSA_SESSION(session_handle)))
        {
            multi_idx = GetMultiSessionIndexFromSearchHandle(session_handle);

            if((SEARCH_FAILED == search_status) || (INVALID_MULTI_SESSION_INDEX == multi_idx))
            {
                /*this failure is expected for error from server, added for MORE like this feature*/
                /*[ALSO]: cleanup the gs sessionslot and destroy the GS<A> session;
                if the multi-provider is disposed without waiting for notification.*/
                GSSEARCH_Destroy(session_handle);
                /*status of destroy is ignored here. either cases we need to reset the DP individual sessions*/
                memset(&(GS_SESSION_DATA(session_index)), 0x00, sizeof(GLOBAL_SEARCH_SESSION_INFO));
                f_active_search_session_list.no_of_active_sessions--;
                GS_SESSION_DATA(session_index).is_session_destroyed = TRUE;
                GS_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_DESTROYED;

                EPGE_DBG(("HandleSearchStartNotification: status:%d, multi_idx :%d, Legacy path invoke GSSEARCH_Destroy : no_of_active_sessions [%d]",
                     search_status, multi_idx, f_active_search_session_list.no_of_active_sessions));
                if(INVALID_MULTI_SESSION_INDEX == multi_idx)
                {
                    status = GS_STATUS_NOT_OK;
                }
            }
            else if(SEARCH_COMPLETED == search_status)
            {
                GS_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_START_COMPLETED;
            }


            if(INVALID_MULTI_SESSION_INDEX != multi_idx)
            {
                /*assign the multisession handle to the handle in the callback.
                application has made a multi start; expects a multi start notification*/
                session_handle = MULTI_SESSION_DATA(multi_idx).session_handle;
                GS_SESSION_DATA(session_index).is_session_destroyed = FALSE;
                session_index = multi_idx;
                is_multi_search = TRUE;
                if(SEARCH_FAILED == search_status)
                {
                    MULTI_SESSION_DATA(session_index).session_handle_list.session_handle[gs_idx] = INVALID_SESSION_INDEX;
                    MULTI_SESSION_DATA(session_index).session_handle_list.num_handles--;
                    EPGE_ERROR_DBG(("HandleSearchStartNotification: error from GSSEARCH_SearchStart"));
                    MULTI_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_FAILED;
                }
                else if(SEARCH_COMPLETED == search_status)
                {
                    MULTI_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_START_COMPLETED;
                }
            }
        }

        if (GS_STATUS_OK == status)
        {
            NotifyJavaSearchStatus(search_status, session_handle, session_index, is_multi_search);
        }
    }

    EPGE_DBG(("HandleSearchStartNotification status[%d]", status));
    return status;
}

static GS_STATUS HandleSearchRetrieveNotification(AP_PL_SEARCH_RETRIEVE_EVENT* retrieve_pl)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    SEARCH_STATUS search_status = SEARCH_RETRIEVAL_FAILED;
    USHORT session_index = 0;

    EPGE_DBG(("HandleSearchRetrieveNotification: status: [%d] session_handle: [0x%X]",
        retrieve_pl->status, retrieve_pl->session_handle));

    status = GetActiveSearchSessionIndex(retrieve_pl->session_handle, &session_index);

    if (GS_STATUS_OK == status)
    {
        GS_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_RETRIVAL_COMPLETED;
        switch (retrieve_pl->status)
        {
            case GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS:
                search_status = SEARCH_RETRIEVAL_SUCCESS;
                break;

            case GSA_SEARCH_RESULT_RETRIEVAL_INSUFFICIENT_RESULTS:
                search_status = SEARCH_RETRIEVAL_INSUFFICIENT_RESULTS;
                break;

            case GSA_SEARCH_RESULT_RETRIEVAL_FAILED:
                search_status = SEARCH_RETRIEVAL_FAILED;
                GS_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_FAILED;
                break;

            default:
                break;
        }
        EPGE_DBG(("HandleSearchRetrieveNotification::notify retrieve (CB Status: %d) status : %d",retrieve_pl->status,search_status));
        NotifyJavaSearchStatus(search_status, retrieve_pl->session_handle, session_index, FALSE);
    }

    return status;
}

/* Method to Handle the search stop event in App task Context */
static GS_STATUS HandleSearchStopNotification(AP_PL_SEARCH_STOP_EVENT* stop_pl)
{
    GS_STATUS status = GS_STATUS_OK;
    SEARCH_STATUS search_status = SEARCH_STOP_FAILED;
    USHORT session_index = INVALID_SESSION_INDEX;
    BOOLEAN is_multi_search = TRUE;

    EPGE_DBG(("HandleSearchStopNotification: status: [%d] session_handle: [0x%X]",
        stop_pl->status, stop_pl->session_handle));

    status = GetActiveMultiSearchSessionIndex(stop_pl->session_handle, &session_index);
    EPGE_DBG(("HandleSearchStopNotification: GetActiveMultiSearchSessionIndex: status[%d]",status));
    if ((GS_STATUS_OK != status) || (INVALID_SESSION_INDEX == session_index))
    {
        is_multi_search = FALSE;
        status = GetActiveSearchSessionIndex(stop_pl->session_handle, &session_index);
    }

    if (GS_STATUS_OK == status)
    {
        switch (stop_pl->status)
        {
            case GSA_SEARCH_STOP_SUCCESS:
                search_status = SEARCH_STOP_SUCCESS;
                break;

            case GSA_SEARCH_STOP_FAILED:
                search_status = SEARCH_STOP_FAILED;
                break;

            default:
                break;
        }

        NotifyJavaSearchStatus(search_status, stop_pl->session_handle, session_index, is_multi_search);
    }
    EPGE_DBG(("HandleSearchStopNotification status[%d]", status));
    return status;
}

/* Method to Handle the search close event in App task Context */
static GS_STATUS HandleSearchCloseNotification(AP_PL_SEARCH_CLOSE_EVENT* close_pl)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = INVALID_SESSION_INDEX;
    SEARCH_STATUS search_status = SEARCH_DISPOSE_FAILED;
    BOOLEAN is_multi_search = FALSE;

    EPGE_DBG(("HandleSearchCloseNotification: status: [%d] session_handle: [0x%X]",
        close_pl->status, close_pl->session_handle));

    status = GetActiveSearchSessionIndex(close_pl->session_handle, &session_index);

    if (status == GS_STATUS_OK)
    {
        DPUtil_DestroySearchResultList(&GS_SESSION_DATA(session_index).retrieval_info.result_list,
            &GS_SESSION_DATA(session_index).total_num_results);

        switch (close_pl->status)
        {
            case GSA_SEARCH_CLOSE_SUCCESS:
                search_status = SEARCH_DISPOSE_SUCCESS;
                break;

            case GSA_SEARCH_CLOSE_FAILED:
            default:
                break;
        }

        /* Freeing the memory allocated for filter resources */
        FreeFilterResources(&(GS_SESSION_DATA(session_index).filter));

        memset((void *)&GS_SESSION_DATA(session_index), 0, sizeof(GLOBAL_SEARCH_SESSION_INFO));
        GS_SESSION_DATA(session_index).is_session_destroyed = TRUE;
        GS_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_DESTROYED;
        f_active_search_session_list.no_of_active_sessions--;
        EPGE_DBG(("HandleSearchCloseNotification: no_of_active_sessions [%d]",
                f_active_search_session_list.no_of_active_sessions));

        NotifyJavaSearchStatus(search_status, close_pl->session_handle, session_index, is_multi_search);
    }

    EPGE_DBG(("HandleSearchCloseNotification status[%d]", status));
    return status;
}

static GS_STATUS ValidateMultiSearchRequest (_in_ GLOBAL_SEARCH_FILTER_LIST * filter_list,
                                            _in_out_ BOOLEAN* is_multi_gsa)
{
    GS_STATUS status = GS_STATUS_OK;
    USHORT idx = 0;

    if ((f_active_gs_multi_session_list.no_of_active_multi_sessions < GS_MAX_MULTI_SEARCH_SESSIONS) &&
        (filter_list->num_filter_criterion <= GLOBAL_SEARCH_MAX_FILTER_CRITERIA))
    {
        for (idx = 0; idx < filter_list->num_filter_criterion; idx++)
        {
             EPGE_DBG(("ValidateMultiSearchRequest: filter_mask hi: [%x], filter_mask lo: [%x], search_type:[%d], source:[%d], Origin_type:[%d], Pannel-Id:[%d],RCMD_type: [%d]",
                filter_list->filter[idx].filter_mask_hi,
                filter_list->filter[idx].filter_mask_lo,
                filter_list->filter[idx].search_type,
                filter_list->filter[idx].source,
                filter_list->filter[idx].recs_filter.org_type,
                filter_list->filter[idx].recs_filter.panel_id,
                filter_list->filter[idx].recs_filter.recs_type));

            if (filter_list->filter[idx].source != GSA_SEARCH_SOURCE_VOD)
            {
                status = GS_STATUS_NOT_OK;
                break;
            }

            if (((FILTER_MASK(filter_list->filter[idx].filter_mask_hi,
                filter_list->filter[idx].filter_mask_lo) &
                FILTER_MASK_CLASSIFICATION_ID) != FILTER_MASK_CLASSIFICATION_ID) &&
                ((FILTER_MASK(filter_list->filter[idx].filter_mask_hi,
                filter_list->filter[idx].filter_mask_lo) &
                FILTER_MASK_GROUP_CONTENT_LOCATOR) != FILTER_MASK_GROUP_CONTENT_LOCATOR)&&
                ((FILTER_MASK(filter_list->filter[idx].filter_mask_hi,
                filter_list->filter[idx].filter_mask_lo) &
                FILTER_MASK_CONTENT_LOCATOR_LIST) != FILTER_MASK_CONTENT_LOCATOR_LIST)&&
                (GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH != filter_list->filter[idx].search_type))
            {
                /*in case of more like this Recommendation, the CLASSIFICATION_ID
                and GROUP_CONTENT_LOCATOR wont be set by application.*/
                status = GS_STATUS_NOT_OK;
                break;
            }
            if ((GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH == filter_list->filter[idx].search_type) &&
                (GSA_RECOMMENDATION_ORIGIN_TYPE_SERVER_RECOMMENDATIONS != filter_list->filter[idx].recs_filter.org_type)&&
                ((INVALID_RECOMMENDATION_TYPE != filter_list->filter[idx].recs_filter.recs_type)||
                 (INVALID_PANEL_ID != filter_list->filter[idx].recs_filter.panel_id)))
            {
                status = GS_STATUS_NOT_OK;
                break;
            }

            else if ((GSA_SEARCH_TYPE_RECOMMENDATIONS_SEARCH == filter_list->filter[idx].search_type) &&
                     (GSA_RECOMMENDATION_ORIGIN_TYPE_SERVER_RECOMMENDATIONS == filter_list->filter[idx].recs_filter.org_type))
            {
                if(filter_list->num_filter_criterion > MAX_SUPPORTED_MULTI_LEGACY_SESSIONS)
                {
                    /*not expecting more than 1 GSA session from multiprovider.
                    If more than one is required, enhancement is required*/
                    status = GS_STATUS_NOT_OK;
                    break;
                }
                else
                {
                    *is_multi_gsa = TRUE;
                }
            }
            else if ( ((FILTER_MASK(filter_list->filter[idx].filter_mask_hi,
                filter_list->filter[idx].filter_mask_lo) &
                FILTER_MASK_CONTENT_LOCATOR_LIST) == FILTER_MASK_CONTENT_LOCATOR_LIST) &&
                (filter_list->filter[idx].no_of_loc > MAX_CONTENT_INST_ID_SUPPORTED))
            {
                /* We are not supporting more than 30 content locatot list items for DP search */
                status = GS_STATUS_NOT_OK;
                break;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ValidateMultiSearchRequest: Number of filters configured is > %d or "\
            "Number of search session reached[%d]",GLOBAL_SEARCH_MAX_FILTER_CRITERIA, GSA_MAX_SEARCH_SESSIONS));
        status = GS_STATUS_NUM_OF_SESSIONS_EXCEEDED;
    }

    EPGE_DBG(("ValidateMultiSearchRequest : Exit status[%d] ", status));
    return status;
}

static USHORT GetNextAvailableMultiSessionSlot(void)
{
    USHORT count = 0;
    USHORT session_index = INVALID_SESSION_INDEX;
    static int next_index_session_handle = 0;

    /* Algorithm: Need to take the least recently used slot */
    for (count = next_index_session_handle; count < GS_MAX_MULTI_SEARCH_SESSIONS; count++)
    {
        if (MULTI_SESSION_DATA(count).session_handle == GSA_INVALID_HANDLE)
        {
            session_index = count;
            memset(&(MULTI_SESSION_DATA(count)),
                0x0, sizeof(GLOBAL_SEARCH_MULTI_SESSION_INFO));
            break;
        }
    }

    if (session_index == INVALID_MULTI_SESSION_INDEX)
    {
        for (count = 0; count < next_index_session_handle; count++)
        {
            if (MULTI_SESSION_DATA(count).session_handle == GSA_INVALID_HANDLE)
            {
                session_index = count;
                memset(&(MULTI_SESSION_DATA(count)), 0x0, sizeof(GLOBAL_SEARCH_MULTI_SESSION_INFO_LIST));
                break;
            }
        }
    }

    /* This method assumes the max session check is already done & be able to find one empty
    session slot. No Error handling done. */
    next_index_session_handle = (session_index == (GS_MAX_MULTI_SEARCH_SESSIONS - 1) ) ? 0 : (session_index + 1);

    EPGE_DBG(("GetNextAvailableMultiSessionSlot: session_index[%d]",session_index));
    return session_index;
}

static GS_STATUS CreateMultiSearchSession(USHORT multi_session_index, BOOLEAN is_multi_gsa)
{
    USHORT                      count = 0;
    USHORT                      idx = 0;
    ULONG                       gs_session_hdl = 0;
    USHORT                      num_handles = 0;
    USHORT                      gs_session_index = INVALID_SESSION_INDEX;
    GS_STATUS                   status = GS_STATUS_NOT_OK;
    GLOBAL_SEARCH_FILTER        *filter;                     /* Search filter */
    GSA_SORT_CRITERIA_LIST      *sort_criteria;

    MULTI_SESSION_DATA(multi_session_index).session_handle = GenerateUniqueSessionHandle();
    f_active_gs_multi_session_list.no_of_active_multi_sessions++;

    EPGE_DBG(("CreateMultiSearchSession for session index: %d with session_handle[0x%X]",
        multi_session_index, MULTI_SESSION_DATA(multi_session_index).session_handle));

    if(TRUE == is_multi_gsa)
    {
        filter = &(MULTI_SESSION_DATA(multi_session_index).filter_list.filter[count]);
        sort_criteria = &(MULTI_SESSION_DATA(multi_session_index).sort_criteria);
        gs_session_index = GetNextAvailableSessionSlot();
        if (INVALID_SESSION_INDEX != gs_session_index)
        {
            /*handle search only for the first session currenlty in multi gsa legacy flow*/
            status = GSSEARCH_SearchStart(filter, sort_criteria, &gs_session_hdl);
            if (GS_STATUS_OK == status)
            {
                f_active_search_session_list.no_of_active_sessions++;
                EPGE_DBG(("CreateMultiSearchSession: GS<A> session_handle[0x%X] no_of_active_sessions[%d]",
                            gs_session_hdl, f_active_search_session_list.no_of_active_sessions));

                GS_SESSION_DATA(gs_session_index).session_handle = gs_session_hdl;
                memcpy(&(GS_SESSION_DATA(gs_session_index).filter),filter,sizeof(GLOBAL_SEARCH_FILTER));
                memcpy(&(GS_SESSION_DATA(gs_session_index).sort_criteria),sort_criteria,sizeof(GSA_SORT_CRITERIA_LIST));
                MULTI_SESSION_DATA(multi_session_index).session_handle_list.session_handle[0] = gs_session_hdl;
                MULTI_SESSION_DATA(multi_session_index).session_handle_list.num_handles = 1;
                MULTI_SESSION_DATA(multi_session_index).session_status = GLOBAL_SEARCH_STATUS_UNDEF;
            }
        }
    }
    else
    {
        for (count = 0; count < MULTI_SESSION_DATA(multi_session_index).filter_list.num_filter_criterion; count++)
        {
            gs_session_index = GetNextAvailableSessionSlot();
            if (INVALID_SESSION_INDEX != gs_session_index)
            {
                filter = &(MULTI_SESSION_DATA(multi_session_index).filter_list.filter[count]);
                sort_criteria = &(MULTI_SESSION_DATA(multi_session_index).sort_criteria);

                gs_session_hdl = GenerateUniqueSessionHandle();
                EPGE_DBG(("CreateMultiSearchSession: GS unique session_handle[0x%X]",gs_session_hdl));
                status = GS_STATUS_OK;

                f_active_search_session_list.no_of_active_sessions++;
                GS_SESSION_DATA(gs_session_index).session_handle = gs_session_hdl;
                memcpy(&(GS_SESSION_DATA(gs_session_index).filter),filter,sizeof(GLOBAL_SEARCH_FILTER));
                memcpy(&(GS_SESSION_DATA(gs_session_index).sort_criteria),sort_criteria,sizeof(GSA_SORT_CRITERIA_LIST));
                MULTI_SESSION_DATA(multi_session_index).session_handle_list.session_handle[num_handles++] = gs_session_hdl;
                MULTI_SESSION_DATA(multi_session_index).session_handle_list.num_handles++;
                MULTI_SESSION_DATA(multi_session_index).session_status = GLOBAL_SEARCH_STATUS_UNDEF;
            }
            else
            {
                status = GS_STATUS_NOT_OK;
                /*GetNextAvailableSessionSlot failed loop and remove the created sessions.*/
                EPGE_ERROR_DBG(("CreateMultiSearchSession: GetNextAvailableSessionSlot failed. Removing created sessions"));

                for (idx = 0; idx < MULTI_SESSION_DATA(multi_session_index).session_handle_list.num_handles; idx++)
                {
                    gs_session_index = 0;
                    if (GS_STATUS_OK == GetActiveSearchSessionIndex(
                        MULTI_SESSION_DATA(multi_session_index).session_handle_list.session_handle[idx], &gs_session_index))
                    {
                        memset(&(GS_SESSION_DATA(gs_session_index)), 0x00, sizeof(GLOBAL_SEARCH_SESSION_INFO));
                        f_active_search_session_list.no_of_active_sessions--;
                        MULTI_SESSION_DATA(multi_session_index).session_handle_list.session_handle[idx] = INVALID_SESSION_INDEX;
                        MULTI_SESSION_DATA(multi_session_index).session_handle_list.num_handles--;
                        EPGE_ERROR_DBG(("CreateMultiSearchSession: error from DPGlobalSearch_Start : no_of_active_sessions [%d]",
                                                    f_active_search_session_list.no_of_active_sessions));
                    }
                }
                break;
            }

        }
    }

    if(GS_STATUS_OK != status)
    {
        /*after clearing the individual sessions, the multi session slot also needs to be cleared.*/
        memset(&(MULTI_SESSION_DATA(multi_session_index)), 0, sizeof(GLOBAL_SEARCH_MULTI_SESSION_INFO));
        MULTI_SESSION_DATA(multi_session_index).session_status = GLOBAL_SEARCH_STATUS_DESTROYED;
        f_active_gs_multi_session_list.no_of_active_multi_sessions--;
    }
    EPGE_DBG(("CreateMultiSearchSession: EXIT status[%d]",status));
    return status;
}

static ULONG GenerateUniqueSessionHandle(void)
{
    static UBYTE    session_handle_gen = 0;    /* The Session handle generator */
    USHORT          retry_count = 0;
    USHORT          session_index = GSA_MAX_SEARCH_SESSIONS;

    while(retry_count < DP_MAX_UNIQUE_SESSION_HANDLES)
    {
        retry_count++;
        session_handle_gen = ((++session_handle_gen < DP_MAX_UNIQUE_SESSION_HANDLES) ? (session_handle_gen):1);

        if(GS_STATUS_OK == GetActiveSearchSessionIndex(session_handle_gen,&session_index))
        {
            EPGE_DBG(("GenerateUniqueSessionHandle: Generated session handle 0x%x is already part of active search session",session_handle_gen));
            continue;
        }
        else if(GS_STATUS_OK == GetActiveMultiSearchSessionIndex(session_handle_gen,&session_index))
        {
            EPGE_DBG(("GenerateUniqueSessionHandle: Generated session handle 0x%x is already part of active multi search session",session_handle_gen));
            continue;
        }
        else
        {
            EPGE_DBG(("GenerateUniqueSessionHandle: Generated session handle 0x%x is not part of active search sessions",session_handle_gen));
            break;
        }
    }

    return (ULONG)session_handle_gen;
}

static SYSTEM_STATUS CreateMultiSearchRequest( GLOBAL_SEARCH_FILTER_LIST* filter_list,
                                                GLOBAL_SEARCH_MULTI_SESSION_INFO *multi_session_info)
{
    DP_GLOBAL_SEARCH_PAYLOAD payload = {0};
    SYSTEM_STATUS     system_status;

    /*Prepare notification search initiated for Application as the create request is being called*/
    payload.session_handle = multi_session_info->session_handle;
    payload.search_type = SEARCH_TYPE_GLOBALSEARCH;

    /* Handle the search start request in DP context */
    system_status = DP_PostEventToDPTask(DP_EVENT_MULTI_SEARCH_START,
        (const void *) &payload, sizeof(DP_GLOBAL_SEARCH_PAYLOAD));

    EPGE_DBG(("CreateMultiSearchRequest: DP_PostEventToDPTask: system_status[%d]",
       system_status));
    return system_status;
}

static SYSTEM_STATUS StopMultiSearchRequest(ULONG session_handle)
{
    DP_GLOBAL_SEARCH_PAYLOAD payload = {0};
    SYSTEM_STATUS     system_status = SYSTEMITC_NOT_OK;

    /*Prepare notification search initiated for Application as the create request is being called*/
    payload.session_handle = session_handle;
    payload.search_type = SEARCH_TYPE_GLOBALSEARCH;

    /* Handle the search stop request in DP context */
    system_status = DP_PostEventToDPTask(DP_EVENT_MULTI_SEARCH_STOP,
        (const void *) &payload, sizeof(DP_GLOBAL_SEARCH_PAYLOAD));
    EPGE_DBG(("StopMultiSearchRequest: DP_PostEventToDPTask: system_status[%d]",
        system_status));

    return system_status;
}

/* Global Search multi provider dispose is a SYNC operation */
static SYSTEM_STATUS DestroyMultiSearchRequest(ULONG session_handle)
{
    SYSTEM_STATUS     system_status = DP_API_STATUS_NOT_OK;
    USHORT count = 0;

    for (count = 0; count < GS_MAX_MULTI_SEARCH_SESSIONS; count++)
    {
        if (MULTI_SESSION_DATA(count).session_handle == session_handle)
        {
            /* We will not free the memory allocated for filter resources. This will disposed when individual session is getting destroyed */
            memset(&(MULTI_SESSION_DATA(count)), 0, sizeof(GLOBAL_SEARCH_MULTI_SESSION_INFO));
            MULTI_SESSION_DATA(count).session_status = GLOBAL_SEARCH_STATUS_DESTROYED;
            f_active_gs_multi_session_list.no_of_active_multi_sessions--;
            system_status = DP_API_STATUS_OK;
            break;
        }
    }

    EPGE_DBG(("DestroyMultiSearchRequest: session_handle[%d] system_status[%d]",
        session_handle, system_status));

    return system_status;
}

static void HandleSearchStartRequest(_in_ DP_GLOBAL_SEARCH_PAYLOAD *search_payload)
{
    USHORT session_index = INVALID_SESSION_INDEX;
    GS_STATUS status = GS_STATUS_NOT_OK;
    AP_PL_GLOBALSEARCH_EVENT payload = {0};

    status = GetActiveSearchSessionIndex(search_payload->session_handle, &session_index);

    if (GS_STATUS_OK == status)
    {
        payload.search_operation = SEARCH_OPERATION_START;
        payload.data.pl_search_status.response.search_status = GSA_SEARCH_STATUS_INITIATED;
        payload.data.pl_search_status.session_handle = search_payload->session_handle;
        status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
            sizeof(AP_PL_GLOBALSEARCH_EVENT));

        status = DPGlobalSearch_Start(&(GS_SESSION_DATA(session_index).filter),
                &(GS_SESSION_DATA(session_index).sort_criteria), session_index);

        if (GS_STATUS_OK == status)
        {
            payload.data.pl_search_status.response.search_status = GSA_SEARCH_STATUS_COMPLETE;
        }
        else
        {
            payload.data.pl_search_status.response.search_status = GSA_SEARCH_STATUS_FAILED;
            memset(&(GS_SESSION_DATA(session_index)), 0x00, sizeof(GLOBAL_SEARCH_SESSION_INFO));
        }

        status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
            sizeof(AP_PL_GLOBALSEARCH_EVENT));
    }
    else
    {
        payload.search_operation = SEARCH_OPERATION_START;
        payload.data.pl_search_status.response.search_status = GSA_SEARCH_STATUS_FAILED;
        payload.data.pl_search_status.session_handle = search_payload->session_handle;
        status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
            sizeof(AP_PL_GLOBALSEARCH_EVENT));
    }
}

static void HandleSearchStopRequest(_in_ DP_GLOBAL_SEARCH_PAYLOAD *search_payload)
{
    USHORT session_index = INVALID_SESSION_INDEX;
    GS_STATUS status = GS_STATUS_NOT_OK;
    AP_PL_GLOBALSEARCH_EVENT payload = {0};

    status = GetActiveSearchSessionIndex(search_payload->session_handle, &session_index);

    if (GS_STATUS_OK == status)
    {
        GS_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_STOPPED;

        /* data available in cache, post Search completed notification */
        payload.search_operation = SEARCH_OPERATION_STOP;
        payload.data.pl_search_status.session_handle = search_payload->session_handle;
        payload.data.pl_search_status.response.search_status = GSA_SEARCH_STATUS_COMPLETE;

        status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
            sizeof(AP_PL_GLOBALSEARCH_EVENT));
    }
}

static void HandleSearchDisposeRequest(_in_ DP_GLOBAL_SEARCH_PAYLOAD *search_payload)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = INVALID_SESSION_INDEX;

    status = GetActiveSearchSessionIndex(search_payload->session_handle, &session_index);

    EPGE_DBG(("HandleSearchDisposeRequest : session_handle = %d, session_index = %d",
        search_payload->session_handle, session_index));

    status = DPGlobalSearch_Destroy(search_payload->session_handle);

    EPGE_DBG(("HandleSearchDisposeRequest : Exit"));
    return;
}

static void HandleMultiSearchStartRequest(_in_ DP_GLOBAL_SEARCH_PAYLOAD *search_payload)
{
    AP_PL_GLOBALSEARCH_EVENT payload = {0};
    GS_STATUS status = ERROR;
    USHORT session_index = INVALID_SESSION_INDEX;

    payload.search_operation = SEARCH_OPERATION_START;
    payload.data.pl_search_status.response.search_status = GSA_SEARCH_STATUS_INITIATED;
    payload.data.pl_search_status.session_handle = search_payload->session_handle;

    if (GS_STATUS_OK != GetActiveMultiSearchSessionIndex(search_payload->session_handle, &session_index))
    {
        EPGE_ERROR_DBG(("HandleMultiSearchStartRequest : GetActiveMultiSearchSessionIndex failed"));
    }
    else
    {
        if(OK != APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload, sizeof(AP_PL_GLOBALSEARCH_EVENT)))
        {
            EPGE_ERROR_DBG(("HandleMultiSearchStartRequest : GSA_SEARCH_STATUS_INITIATED self post failed"));
        }
        else
        {
            status = HandleMultiSearchStartDataRequest(session_index);

            MULTI_SESSION_DATA(session_index).session_status = ((GS_STATUS_OK == status) ? GSA_SEARCH_STATUS_COMPLETE : GSA_SEARCH_STATUS_FAILED);
            payload.data.pl_search_status.response.search_status = MULTI_SESSION_DATA(session_index).session_status;

            if(OK != APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,sizeof(AP_PL_GLOBALSEARCH_EVENT)))
            {
                EPGE_ERROR_DBG(("HandleMultiSearchStartRequest : status[%d] self post failed",MULTI_SESSION_DATA(session_index).session_status));
                status = GS_STATUS_NOT_OK;
            }
        }
    }

    EPGE_DBG(("HandleMultiSearchStartRequest : status[%d]", status));
}

static void HandleMultiSearchStopRequest(_in_ DP_GLOBAL_SEARCH_PAYLOAD *search_payload)
{
    AP_PL_GLOBALSEARCH_EVENT payload = {0};
    STATUS status = ERROR;
    USHORT session_index  = INVALID_SESSION_INDEX;

    payload.search_operation = SEARCH_OPERATION_STOP;
    payload.data.pl_search_stop.status = GSA_SEARCH_STOP_SUCCESS;
    payload.data.pl_search_stop.session_handle = search_payload->session_handle;

    status = GetActiveMultiSearchSessionIndex(search_payload->session_handle, &session_index);
    MULTI_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_STOPPED;

    status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
        sizeof(AP_PL_GLOBALSEARCH_EVENT));

    EPGE_DBG(("HandleMultiSearchStopRequest: search_handle[%d]  status[%d] ",
        payload.data.pl_search_status.session_handle, status));
}

static void GetAdditionalBindValues(GLOBAL_SEARCH_SESSION_INFO *search_session_info,
                                    DP_RETRIEVAL_BIND_INFO *bind_info,
                                    BOOLEAN *is_multi_req)
{
    LONG                temp_start_index = 0;	/* Page index for current retreival */
    GSA_CAROUSEL_MODE	carousel_mode = GSA_CAROUSEL_MODE_OFF;
    ULONG 				total_result_count = search_session_info->total_num_results; /* total results available in the GS session */
    LONG 				skip_count = search_session_info->retrieval_info.skip_count; /* Offset value to skip */
    LONG 				retrieved_count = search_session_info->retrieval_info.retrieved_count; /* Last retrieved count */
    ULONG 				requested_size = search_session_info->retrieval_info.size; /* Requested number of results */
    ULONG 				last_retrieved_start_index = search_session_info->retrieval_info.last_retrieved_start_index;

    if ((FILTER_MASK(search_session_info->filter.filter_mask_hi, search_session_info->filter.filter_mask_lo)
                                            & FILTER_MASK_CIRCULAR_MODE) == FILTER_MASK_CIRCULAR_MODE)
    {
        carousel_mode = search_session_info->filter.circular_mode;
    }

    bind_info->row_id = 0;
    bind_info->limit = ((requested_size > total_result_count) ? total_result_count : requested_size);

    /* For PREVIOUS Page skip and retrieved count has to be substracted from last retrieved start index */
    if (search_session_info->retrieval_info.direction == PREVIOUS_PAGE)
    {
        skip_count = skip_count * (-1);
        retrieved_count = requested_size * (-1);
    }
    else if (search_session_info->retrieval_info.direction == FIRST_PAGE)
    {
        last_retrieved_start_index = 0;
        retrieved_count = 0;
    }

    temp_start_index = last_retrieved_start_index + retrieved_count + skip_count;

    if ((search_session_info->retrieval_info.direction == NEXT_PAGE) && (skip_count >= 0))
    {
        bind_info->offset = skip_count;
        bind_info->row_id = search_session_info->retrieval_info.last_retrieved_end_index_rowid;
    }
    else
    {
        bind_info->offset = temp_start_index;
    }

    if (GSA_CAROUSEL_MODE_ON == carousel_mode)
    {
         /* Carousel mode */
        if (temp_start_index < 0)
        {
            if ( (temp_start_index * -1) > total_result_count)
            {
                temp_start_index = (temp_start_index * -1) % total_result_count;
            }
            else
            {
                temp_start_index = total_result_count + temp_start_index;
            }
            bind_info->offset = temp_start_index;
            bind_info->row_id = 0;
        }
        else if (temp_start_index > (LONG)total_result_count)
        {
            temp_start_index = temp_start_index % total_result_count;
            bind_info->offset = temp_start_index;
            bind_info->row_id = 0;
        }

        if ((temp_start_index + requested_size) > total_result_count)
        {
            *is_multi_req = TRUE;
        }
    }
    else
    {
         /* Non carousel mode */
        if (temp_start_index < 0)
        {
            temp_start_index = 0;
            bind_info->offset = 0;
        }
        else if (temp_start_index > (LONG)total_result_count)
        {
            temp_start_index = total_result_count;
            bind_info->limit = 0;
            bind_info->offset = total_result_count;
        }
    }

    /* Update the Last Retrieved Start Index which will be the present start Index*/
    search_session_info->retrieval_info.last_retrieved_start_index = temp_start_index;

    EPGE_DBG(("GetAdditionalBindValues: Limit[%d] Offset[%d] row_id[%d]"\
        "last_retrieved_start_index[%d] classif_id[%d] is_multi_request[%d]",
        bind_info->limit, bind_info->offset, bind_info->row_id,
        search_session_info->retrieval_info.last_retrieved_start_index,
        search_session_info->filter.classif_id, *is_multi_req));
}

static void HandleSearchRetrieveRequest(_in_ DP_GLOBAL_SEARCH_PAYLOAD *search_payload)
{
    SYSTEM_STATUS system_status = SYSTEM_STATUS_NOT_OK;
    AP_PL_GLOBALSEARCH_EVENT globalsearch_event = {0};
    USHORT session_index = 0;
    GS_STATUS gs_status = GS_STATUS_NOT_OK;
    sqlite3_stmt *dbe_result_stmt = NULL;
    sqlite3 *dbe_db_handle = NULL;
    DP_RETRIEVAL_BIND_INFO bind_info = {0};
    BOOLEAN is_multi_req = FALSE;
    DP_STMT_TYPE stmt_type = 0;
    unsigned long long int filter_mask = 0;
    GLOBAL_SEARCH_FILTER* filter = NULL;

    gs_status = GetActiveSearchSessionIndex(search_payload->session_handle, &session_index);

    filter = &(GS_SESSION_DATA(session_index).filter);

    filter_mask = FILTER_MASK(GS_SESSION_DATA(session_index).filter.filter_mask_hi,
                                GS_SESSION_DATA(session_index).filter.filter_mask_lo);

    EPGE_DBG(("gsa session[%x] number of results[%d]",search_payload->session_handle,
        GS_SESSION_DATA(session_index).total_num_results));
    if ((GS_STATUS_OK == gs_status) && (GS_SESSION_DATA(session_index).total_num_results > 0))
    {
        /* Create DLIST for results */
        system_status = SYSTEMUTIL_DLIST_Create(&GS_SESSION_DATA(session_index).retrieval_info.result_list,
            g_dp_sysutil_context,GS_SESSION_DATA(session_index).retrieval_info.size);
        if (SYSTEMUTIL_STATUS_OK == system_status)
        {
            gs_status = DPVODDB_GetDBHandle(&dbe_db_handle);

            if (GS_STATUS_OK == gs_status)
            {
                EPGE_DBG(("DPGlobalsearch: HandleSearchrequest : filter type is <%s>",(TRUE == IS_RCMD_QUERY(filter))?"Recomendation":"VOD"));
                if ((filter_mask & FILTER_MASK_GROUP_CONTENT_LOCATOR) == FILTER_MASK_GROUP_CONTENT_LOCATOR)
                {
                    stmt_type = DP_STMT_TYPE_GROUP_CONTENT_LIST_RETRIEVE;
                }
                else if ((filter_mask & FILTER_MASK_CONTENT_LOCATOR_LIST) == FILTER_MASK_CONTENT_LOCATOR_LIST)
                {
                    stmt_type = DP_STMT_TYPE_CONTENT_PER_CONTENT_INST_ID_RETRIEVE;
                }
                else
                {
                    stmt_type = DP_STMT_TYPE_CONTENT_LIST_RETRIEVE;
                }

                EPGE_DBG(("HandleSearchRetrieveRequest: stmt_type[%d]",stmt_type));

                if(OK == DPVODDB_GetPreparedStatements(stmt_type, IS_RCMD_QUERY(filter), &dbe_result_stmt))
                {
                    GetAdditionalBindValues(&GS_SESSION_DATA(session_index), &bind_info, &is_multi_req);
                    gs_status = DPSQL_BindResultGSFilterData(&GS_SESSION_DATA(session_index).filter, stmt_type,
                        dbe_result_stmt, &bind_info);
                    gs_status |= DPSQL_StepResultGSFilterData(&(GS_SESSION_DATA(session_index)),
                        dbe_result_stmt, &bind_info.limit, FALSE);
                    if ( (is_multi_req == TRUE) && (bind_info.limit > 0) )
                    {
                        bind_info.row_id = 0;
                        bind_info.offset = 0;
                        gs_status = DPSQL_BindResultGSFilterData(&GS_SESSION_DATA(session_index).filter, stmt_type,
                            dbe_result_stmt, &bind_info);
                        EPGE_DBG(("HandleSearchRetrieveRequest: Multi request for remaining items=[%d]",bind_info.limit));
                        gs_status |= DPSQL_StepResultGSFilterData(&GS_SESSION_DATA(session_index),
                            dbe_result_stmt, &bind_info.limit, TRUE);
                    }
                }
                else {
                    gs_status = GS_STATUS_NOT_OK;
                }
            }
        }
        else
        {
            gs_status = GS_STATUS_NOT_OK;
        }
    }
    else if ((gs_status == GS_STATUS_OK) && (GS_SESSION_DATA(session_index).total_num_results <= 0))
    {
        GS_SESSION_DATA(session_index).retrieval_info.retrieved_count = 0;
        gs_status = GS_STATUS_OK;
    }

    if (GS_STATUS_OK == gs_status)
    {
        globalsearch_event.search_operation = SEARCH_OPERATION_LIST_RETRIEVE;
        globalsearch_event.data.pl_search_retrieve.session_handle = search_payload->session_handle;
        globalsearch_event.data.pl_search_retrieve.result_list = GS_SESSION_DATA(session_index).retrieval_info.result_list;
        globalsearch_event.data.pl_search_retrieve.status = GSA_SEARCH_RESULT_RETRIEVAL_SUCCESS;
        /* Last Retrieved Start Index has been updated in GetAdditionalBindValues()
          Update the value to start_index of the current retrieval */
        globalsearch_event.data.pl_search_retrieve.start_index = GS_SESSION_DATA(session_index).retrieval_info.last_retrieved_start_index;
        globalsearch_event.data.pl_search_retrieve.nb_elem = GS_SESSION_DATA(session_index).retrieval_info.retrieved_count;
    }
    else
    {
        globalsearch_event.search_operation = SEARCH_OPERATION_LIST_RETRIEVE;
        globalsearch_event.data.pl_search_retrieve.session_handle = search_payload->session_handle;
        globalsearch_event.data.pl_search_retrieve.status = GSA_SEARCH_RESULT_RETRIEVAL_FAILED;
    }

    APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, (void *)&globalsearch_event, sizeof(AP_PL_GLOBALSEARCH_EVENT));
    return;
}

static GS_STATUS GetActiveMultiSearchSessionIndex(_in_ ULONG session_handle,
                                                  _out_ USHORT *session_index)
{
    USHORT count = 0;
    GS_STATUS status = GS_STATUS_NOT_OK;

    if (session_handle == GSA_INVALID_HANDLE)
    {
        return status;
    }

    for (count = 0; count < GS_MAX_MULTI_SEARCH_SESSIONS; count++)
    {
        if (MULTI_SESSION_DATA(count).session_handle == session_handle)
        {
            *session_index = count;
            status = GS_STATUS_OK;
            break;
        }
    }

    EPGE_DBG(("GetActiveMultiSearchSessionIndex : session_index[%d] status[%d]",
        *session_index, status));
    return status;
}

static GS_STATUS HandleMultiSearchStartDataRequest(_in_ USHORT session_index)
{
    USHORT                      count = 0;
    USHORT                      idx = 0;
    USHORT                      gs_session_index = INVALID_SESSION_INDEX;
    GS_STATUS                   status = GS_STATUS_NOT_OK;

    for (count = 0; count < MULTI_SESSION_DATA(session_index).filter_list.num_filter_criterion; count++)
    {
        /*the GS sessions are now created earlier, just get the index and handles.*/
        status = GetActiveSearchSessionIndex(
                    MULTI_SESSION_DATA(session_index).session_handle_list.session_handle[count], &gs_session_index);
        if (GS_STATUS_OK == status)
        {
            status = DPGlobalSearch_Start(&(MULTI_SESSION_DATA(session_index).filter_list.filter[count]),
                &(MULTI_SESSION_DATA(session_index).sort_criteria), gs_session_index);
        }
        if (GS_STATUS_OK == status)
        {
            /*setting the other params in the multi / gs structures happens while creating them*/
            MULTI_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_START_COMPLETED;
        }
        else
        {
            for (idx = 0; idx < MULTI_SESSION_DATA(session_index).session_handle_list.num_handles; idx++)
            {
                gs_session_index = 0;
                if (GS_STATUS_OK == GetActiveSearchSessionIndex(
                    MULTI_SESSION_DATA(session_index).session_handle_list.session_handle[idx], &gs_session_index))
                {
                    memset(&(GS_SESSION_DATA(gs_session_index)), 0x00, sizeof(GLOBAL_SEARCH_SESSION_INFO));
                    f_active_search_session_list.no_of_active_sessions--;
                    MULTI_SESSION_DATA(session_index).session_handle_list.session_handle[idx] = INVALID_SESSION_INDEX;
                    MULTI_SESSION_DATA(session_index).session_handle_list.num_handles--;
                    EPGE_ERROR_DBG(("HandleMultiSearchStartDataRequest: error from DPGlobalSearch_Start : no_of_active_sessions [%d]",
                                                f_active_search_session_list.no_of_active_sessions));
                }
            }
            MULTI_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_FAILED;
            break;
        }
    }

    EPGE_DBG(("HandleMultiSearchStartDataRequest: EXIT status[%d]",status));
    return status;
}

static USHORT GetNextAvailableSessionSlot(void)
{
    USHORT count = 0;
    USHORT session_index = INVALID_SESSION_INDEX;
    static int next_index_session_handle = 0;

    /* Algorithm: Need to take the least recently used slot */
    for (count = next_index_session_handle; count < GSA_MAX_SEARCH_SESSIONS; count++)
    {
        if (GS_SESSION_DATA(count).session_handle == GSA_INVALID_HANDLE)
        {
            session_index = count;
            memset(&(GS_SESSION_DATA(count)), 0x0, sizeof(GLOBAL_SEARCH_SESSION_INFO));
            EPGE_DBG(("GetNextAvailableSessionSlot %d SELECTED",count));
            break;
        }
        else
        {
            EPGE_DBG(("GetNextAvailableSessionSlot %d USED, ",count));
        }
    }

    if (session_index == INVALID_SESSION_INDEX)
    {
        for (count = 0; count < next_index_session_handle; count++)
        {
            if (GS_SESSION_DATA(count).session_handle == GSA_INVALID_HANDLE)
            {
                session_index = count;
                memset(&(GS_SESSION_DATA(count)), 0x0, sizeof(GLOBAL_SEARCH_SESSION_INFO));
                EPGE_DBG(("GetNextAvailableSessionSlot %d SELECTED",count));
                break;
            }
            else
            {
                EPGE_DBG(("GetNextAvailableSessionSlot %d USED, ",count));
            }
        }
    }

    /* This method assumes the max session check is already done & be able to find one empty
    session slot. No Error handling done. */
    next_index_session_handle = (session_index == (GSA_MAX_SEARCH_SESSIONS - 1) ) ? 0 : (session_index + 1);

    return session_index;
}

static SYSTEMUTIL_DLIST_ListNode_t GetNextListNode(_in_ SYSTEMUTIL_DLIST_List_t list,
                                                   _in_ SYSTEMUTIL_DLIST_ListNode_t ref_node)
{
    SYSTEMUTIL_DLIST_ListNode_t temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    if (list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        EPGE_DBG(("GetNextListNode: result list id NULL"));
        return temp_node;
    }

    if (ref_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        EPGE_DBG(("GetNextListNode: ref_node is NULL"));
        /* Get the first node*/
        temp_node = SYSTEMUTIL_DLIST_First(list);
    }
    else
    {
        EPGE_DBG(("GetNextListNode: ref_node is NOT NULL"));
        temp_node = SYSTEMUTIL_DLIST_Next(list, ref_node);
    }

    return temp_node;
}

static GS_STATUS IsLegacyQuery(_in_ ULONG event,
                             _in_ AP_PL_GLOBALSEARCH_EVENT *search_payload,
                             _in_out_ BOOLEAN *is_legacy_query,
                             _out_ GSA_OPERATION_HANDLE* pl_session_handle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    GSA_OPERATION_HANDLE session_handle = GSA_INVALID_HANDLE;
    USHORT session_index = INVALID_SESSION_INDEX;

    *pl_session_handle = GSA_INVALID_HANDLE;

    EPGE_DBG(("IsLegacyQuery: operation[%d]", search_payload->search_operation));

    switch (search_payload->search_operation)
    {
    case SEARCH_OPERATION_START:
        session_handle = ((AP_PL_SEARCH_STATUS_EVENT *)\
                &(search_payload->data.pl_search_status))->session_handle;
        break;

    case SEARCH_OPERATION_STOP:
        session_handle = ((AP_PL_SEARCH_STOP_EVENT *)\
                &(search_payload->data.pl_search_stop))->session_handle;
        break;

    case SEARCH_OPERATION_DESTROY:
        session_handle = ((AP_PL_SEARCH_CLOSE_EVENT *)\
                &(search_payload->data.pl_search_close))->session_handle;
        break;

    case SEARCH_OPERATION_LIST_RETRIEVE:
        session_handle = ((AP_PL_SEARCH_RETRIEVE_EVENT *)\
                &(search_payload->data.pl_search_retrieve))->session_handle;
        break;

    case SEARCH_OPERATION_LIST_EXPAND:
        session_handle = ((AP_PL_SEARCH_EXPAND_EVENT *)\
                &(search_payload->data.pl_search_expand))->session_handle;
        break;

    case AUTOCOMPLETE_OPERATION_CREATE:
        session_handle = ((AP_PL_AUTOCOMPLETE_CREATE_EVENT *)\
                &(search_payload->data.pl_autocomplete_create))->session_handle;
        break;

    case AUTOCOMPLETE_OPERATION_START:
        session_handle = ((AP_PL_AUTOCOMPLETE_START_EVENT *)\
                &(search_payload->data.pl_autocomplete_start))->session_handle;
        break;

    case AUTOCOMPLETE_OPERATION_STOP:
        session_handle = ((AP_PL_AUTOCOMPLETE_STOP_EVENT *)\
                &(search_payload->data.pl_autocomplete_stop))->session_handle;
        break;

    case AUTOCOMPLETE_OPERATION_DESTROY:
        session_handle = ((AP_PL_AUTOCOMPLETE_DESTROY_EVENT *)\
                &(search_payload->data.pl_autocomplete_destroy))->session_handle;
        break;

    default:
        EPGE_DBG(("!!! IsLegacyQuery: DEFAULT case"));
        break;
    }

    EPGE_DBG(("IsLegacyQuery: session_handle: [0x%X]", session_handle));

    status = GetActiveSearchSessionIndex(session_handle, &session_index);
    if (GS_STATUS_NOT_OK == status)
    {
        status = GetActiveMultiSearchSessionIndex(session_handle, &session_index);
        if (GS_STATUS_OK == status)
        {
            *is_legacy_query = FALSE;
        }
    }
    else if (GS_STATUS_OK == status)
    {
        *is_legacy_query = FALSE;
    }

    *pl_session_handle = session_handle;

    EPGE_DBG(("IsLegacyQuery: [%d] session handle in payload[%x]", *is_legacy_query, session_handle));

    return status;
}

static GS_STATUS ClearLegacyGsSession(_in_ GSA_OPERATION_HANDLE session_handle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = INVALID_SESSION_INDEX;

    EPGE_DBG(("ClearLegacyGsSession: session_handle: [0x%x]",session_handle));

    /*expecting only the legacy session here, if session handle greater than 255 there is a bug somewhere.*/
    status = GetActiveSearchSessionIndex(session_handle, &session_index);

    if (GS_STATUS_OK == status)
    {
        memset((void *)&GS_SESSION_DATA(session_index), 0, sizeof(GLOBAL_SEARCH_SESSION_INFO));
        GS_SESSION_DATA(session_index).is_session_destroyed = TRUE;
        GS_SESSION_DATA(session_index).session_status = GLOBAL_SEARCH_STATUS_DESTROYED;
        f_active_search_session_list.no_of_active_sessions--;
        EPGE_DBG(("ClearLegacyGsSession: no_of_active_sessions [%d]",f_active_search_session_list.no_of_active_sessions));
        status = GS_STATUS_OK;
    }

    EPGE_DBG(("ClearLegacyGsSession : status[%d]", status));
    return status;
}

static GS_STATUS SetSearchParameters(_in_ USHORT session_index,
                                _in_ GLOBAL_SEARCH_FILTER *filter,
                                _in_ GSA_SORT_CRITERIA_LIST *sort_criteria)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

    GS_SESSION_DATA(session_index).session_handle = GenerateUniqueSessionHandle();
    GS_SESSION_DATA(session_index).filter = *filter;
    GS_SESSION_DATA(session_index).sort_criteria = *sort_criteria;

    EPGE_DBG(("SetSearchParameters: session_handle[%d]",
        GS_SESSION_DATA(session_index).session_handle));

    /* Allocate the memory for few filter resources and copy the data */
    status = CopyFilterResources(&(GS_SESSION_DATA(session_index).filter));

    return status;
}

static GS_STATUS SetMultiSearchParameters(_in_ USHORT session_index,
                                _in_ GLOBAL_SEARCH_FILTER_LIST *filter_list,
                                _in_ GSA_SORT_CRITERIA_LIST * sort_criteria,
                                _in_ BOOLEAN is_multi_gsa)
{
    GS_STATUS   status = GS_STATUS_OK;
    USHORT      count = 0;

    /* copy GS filter list to multi search session */
    MULTI_SESSION_DATA(session_index).filter_list = *filter_list;
    MULTI_SESSION_DATA(session_index).sort_criteria = *sort_criteria;

    if(FALSE == is_multi_gsa)
    {
        /* Allocate memory for few filter resources and then copy the data */
        for(count = 0; count <filter_list->num_filter_criterion; count++)
        {
            status = CopyFilterResources(&(MULTI_SESSION_DATA(session_index).filter_list.filter[count]));

            if (GS_STATUS_OK != status)
            {
                EPGE_ERROR_DBG(("SetMultiSearchParameters: CopyFilterResources failed"));
                break;
            }
        }
    }
    else
    {
        EPGE_DBG(("SetMultiSearchParameters: Legacy GSA flow will be triggered, so allocation and copy of filters is not required"));
    }

    return status;
}

static GS_STATUS CopyFilterResources(_in_out_ GLOBAL_SEARCH_FILTER *filter)
{
    GS_STATUS status = GS_STATUS_OK;
    LOCATOR *filter_locators = NULL;

    /* For now, we need memory to store content locator. This needs to be further enhanced to all required filters */
    if(filter->no_of_loc > 0)
    {
        /* Allocate the memory to store the locators */
        filter_locators = (LOCATOR*) APIMalloc(sizeof(LOCATOR) * filter->no_of_loc);
        if(filter_locators != NULL)
        {
            /* Copy the data */
            memcpy(filter_locators, filter->locator, (sizeof(LOCATOR) * filter->no_of_loc));
            filter->locator = filter_locators;
        }
        else
        {
            filter->locator = NULL;
            status = GS_STATUS_NOT_OK;
        }
    }

    EPGE_DBG(("CopyFilterResources: return status: %d ",status));
    return status;
}

static void FreeFilterResources(_in_ GLOBAL_SEARCH_FILTER *filter)
{
    /* For now, we need free memory of content locator. This needs to be further enhanced to all required filters */
    /* free the memory allocated for locator */
    if (filter->locator)
    {
        APIFree(filter->locator);
        filter->locator = NULL;
    }
}

