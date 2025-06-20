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
*  File Name           :  globalsearch.c                                      *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Global Search Module         *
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

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_MEDIA_EXTENDER
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#endif /* #ifdef FEATURE_MEDIA_EXTENDER */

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
#include "gsautocomplete.h"
#include "gshistory.h"
#include "gsinternal.h"
#include "applog.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* Function pointers registered for Auto Complete/Search call backs.*/
static NotifySearchStatusHandler f_notify_search;

/***************************** EXTERNAL FUNCTIONS *******************************/
GS_STATUS ENGAPIGlobalSearchStart(_in_ GLOBAL_SEARCH_FILTER* filter,
    _in_ GSA_SORT_CRITERIA_LIST *sort_criteria, _out_ ULONG *search_handle)
{
    return GSSEARCH_SearchStart(filter, sort_criteria, search_handle);
}

GS_STATUS ENGAPIGlobalSearchStop(_in_ ULONG search_handle)
{
    return GSSEARCH_SearchStop(search_handle);
}

GS_STATUS ENGAPIGlobalSearchDestroy(_in_ ULONG search_handle)
{
    return GSSEARCH_Destroy(search_handle);
}

GS_STATUS ENGAPIGlobalSearchRetrieveResults(_in_ ULONG session_handle,
    _in_ ULONG num_of_elements, _in_ ULONG retrieval_flag,
    _in_ LONG skip_count)
{
    return GSSEARCH_RetrieveResults(session_handle, num_of_elements, retrieval_flag, skip_count);
}

GS_STATUS ENGAPIGlobalSearchExpandResults(_in_ UBYTE *search_language, _in_ ULONG session_handle,
    _in_ UBYTE *collapse_id, _in_ ULONG source)
{
    return GSSEARCH_ExpandResults(search_language, session_handle, collapse_id, source);
}

GS_STATUS ENGAPIGlobalSearchGetResultCount(_in_ ULONG search_handle,
    _out_ ULONG* num_of_elements)
{
    return GSSEARCH_GetResultCount(search_handle, num_of_elements);
}

GS_STATUS ENGAPIGlobalSearchGetLastRetrievedStartIndex(_in_ ULONG search_handle,
    _out_ ULONG* start_index)
{
    return GSSEARCH_GetLastRetrievedStartIndex(search_handle, start_index);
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

GS_STATUS ENGAPIGlobalSearchGetSearchListSize(_in_ ULONG session_handle, _out_ USHORT *list_size)
{
    return GSSEARCH_GetSearchListSize(session_handle, list_size);
}

GS_STATUS ENGAPIGlobalSearchGetResultSourceTypeArray(_in_ ULONG session_handle,
    _out_ CONTENT_SOURCE_TYPE *source_types, _out_ BOOLEAN *collapsed_array,
    _out_ ULONG *item_type, _in_ ULONG list_size)
{
    return GSSEARCH_GetResultSourceTypeArray(session_handle, source_types,
                                             collapsed_array, item_type, list_size);
}

GS_STATUS ENGAPIGlobalSearchGetSearchResultList(_in_ ULONG session_handle,
    _in_out_ SEARCH_RESULT_ELEM *result_array)
{
    return GSSEARCH_GetSearchResultList(session_handle, result_array);
}

GS_STATUS ENGAPIGlobalSearchDestroySearchResultListCache(_in_ ULONG session_handle)
{
    return GSSEARCH_DestroySearchResultListCache(session_handle);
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

void ENGAPIGlobalSearchRegisterSearchHandler(_in_ NotifySearchStatusHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchRegisterSearchHandler: registered handler [%x]", handler));
    f_notify_search = handler;
    EPGE_EXIT_DBG(("ENGAPIGlobalSearchRegisterSearchHandler"));
}

void ENGAPIGlobalSearchShutDown(void)
{
    EPGE_ENTRY_DBG(("ENGAPIGlobalSearchShutDown"));

    GSSEARCH_ShutDown();
    GSAUTOCOMPLETE_ShutDown();

    EPGE_EXIT_DBG(("ENGAPIGlobalSearchShutDown"));
}

GS_STATUS ENGAPIGlobalSearchFailureResponse(_in_ ULONG session_handle,
    _out_ SEARCH_FAILURE_RESPONSE *search_failure_response)
{
    return GSASEARCH_GetFailureResponse(session_handle, search_failure_response);
}

/*******************************************************************************
               FUNCTIONS USED INTERNALLY WITH IN GLOBALSEARCH MODULE
*******************************************************************************/
GS_STATUS GLOBALSEARCH_GetNotificationHandler(_in_out_ NotifySearchStatusHandler *gs_handler)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

    if (f_notify_search != NULL)
    {
        *gs_handler = f_notify_search;
        status = GS_STATUS_OK;
    }
    return status;
}

/*******************************************************************************
                  FUNCTIONS USED INTERNALLY IN APPENGINE MODULE
*******************************************************************************/
void GLOBALSEARCH_InitGlobals(void)
{
    EPGE_ENTRY_DBG(("GLOBALSEARCH_InitGlobals"));
    /*
    This piece of code is added to throw a compilation error,
    if EPGE_NV_MAX_SEARCH_STRING_LEN is defined in nvcfg.h, is not equal
    to macro EPGE_MAX_SEARCH_STRING_LEN defined in memcfg.h
    */
    #if EPGE_NV_MAX_SEARCH_STRING_LEN > 0
    #if !(EPGE_NV_MAX_SEARCH_STRING_LEN == EPGE_MAX_SEARCH_STRING_LEN)
        #error "EPGE_NV_MAX_SEARCH_STRING_LEN & EPGE_MAX_SEARCH_STRING_LEN should be equal"
    #endif
    #endif

    #if EPGE_NV_MAX_SEARCH_HISTORY_INFO > 0
    #if !(EPGE_NV_MAX_SEARCH_HISTORY_INFO == EPGE_MAX_SEARCH_HISTORY_INFO)
        #error "EPGE_NV_MAX_SEARCH_HISTORY_INFO & EPGE_MAX_SEARCH_HISTORY_INFO should be equal"
    #endif
    #endif

    #if EPGE_NV_MAX_LOCATOR_URI_LENGTH > 0
    #if !(EPGE_NV_MAX_LOCATOR_URI_LENGTH == MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)
        #error "EPGE_NV_MAX_LOCATOR_URI_LENGTH & MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN should be equal"
    #endif
    #endif

    f_notify_search = NULL;

    GSSEARCH_InitGlobals();
    GSAUTOCOMPLETE_InitGlobals();
    GSHISTORY_InitGlobals();

    EPGE_EXIT_DBG(("GLOBALSEARCH_InitGlobals"));
}

GS_STATUS GLOBALSEARCH_Handler(_in_ ULONG event, _in_ void* payload)
{
    AP_PL_GLOBALSEARCH_EVENT *search_payload = (AP_PL_GLOBALSEARCH_EVENT*)payload;
    GS_STATUS status = GS_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("GLOBALSEARCH_Handler"));

    if (search_payload != NULL)
    {
        EPGE_DBG(("GLOBALSEARCH_Handler: Search operation = %d ",
            search_payload->search_operation));

        if (GS_STATUS_OK == GSAUTOCOMPLETE_Handler(event, payload))
        {
            EPGE_DBG(("GLOBALSEARCH_Handler : is AutoComplete Search update"));
        }
        else if (GS_STATUS_OK == GSSEARCH_Handler(event, payload))
        {
            EPGE_DBG(("GLOBALSEARCH_Handler : is Global Search update"));
        }
        else
        {
             EPGE_DBG(("GLOBALSEARCH_Handler : Unexpected Search Operation "));
        }
    }

    EPGE_EXIT_DBG(("GLOBALSEARCH_Handler"));

    return status;
}

#endif /* FEATURE_GLOBAL_SEARCH */

