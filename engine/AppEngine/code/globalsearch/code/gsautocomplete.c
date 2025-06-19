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
*  File Name           :  gsautocomplete.c                                     *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Autocomplete search          *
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
#include "gsautocomplete.h"
#include "gsinternal.h"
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

/*For Logger*/
#include "applog.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/********************************* Local Data Types **************************/
typedef enum _AC_SESSION_STATE
{
    AC_SESSION_STATE_NONE = 0,
    AC_SESSION_CREATE_REQUESTED,
    AC_SESSION_CREATE_FAILED,
    AC_SESSION_CREATED,
    AC_SESSION_START_REQUESTED,
    AC_SESSION_STARTED,
    AC_SESSION_STOP_REQUESTED,
    AC_SESSION_STOPPED,
    AC_SESSION_DESTROY_REQUESTED,
    AC_SESSION_DESTROYED
} AC_SESSION_STATE;

typedef struct _AC_SESSION_INFO
{
    GSA_OPERATION_HANDLE session_handle;
    GSA_PARAMETER_BAG param_bag_handle;

    /* Pointer to the result list obtained as part of search callback. */
    GSA_RESULT_SYSTEM_DLIST result_list;
    /* Number of results obtained. Is valid only if search callback was received. */
    ULONG num_result_elems;
    /* Pointer to the next available characters obtained as part of search
       callback. */
    SYSTEMSTRING_Handle next_char_set;

    /* Array to store the search string. This is required because if
       application has requested for start but session was not created previously.
       Hence session will be created internally by Engine. As this is an asynchronous
       request, after the session creation notification engine will internally
       start() with this cached string and filter */
    UBYTE search_string[GSA_MAX_AUTOCOMPLETE_STRING_LENGTH];
    AUTOCOMPLETE_SEARCH_FILTER filter;
    AC_SESSION_STATE state;
} AC_SESSION_INFO;

typedef struct _AC_SESSION_INFO_LIST
{
    USHORT no_of_active_sessions;
    AC_SESSION_INFO session_info[GSA_MAX_AUTOCOMPLETE_SESSIONS];
} AC_SESSION_INFO_LIST;

/*************************** Static Data **************************************/
static AC_SESSION_INFO_LIST f_ac_session_list;

/****************************Static Functions Declaration *********************/
static GS_STATUS AddToAutoCompleteSessionList(_in_ AC_SESSION_INFO *session_info,
    _out_ USHORT* session_index);

static void RemoveFromAutoCompleteSessionList(_in_ USHORT session_index);

static GS_STATUS GetAutoCompleteSessionIndex(_in_ ULONG session_handle, _out_ USHORT *session_index);

static GSA_API_STATUS GsaAutocompleteCreateSessionClbk (_in_ GSA_OPERATION_HANDLE autocomplete_handle,
    _in_ GSA_AUTOCOMPLETE_CREATE_STATUS status, _in_ GSA_USER_COOKIE user_ctx);

static GSA_API_STATUS GsaAutocompleteStartClbk(_in_ GSA_OPERATION_HANDLE autocomplete_handle,
    _in_ GSA_RESULT_SYSTEM_DLIST result_list, _in_ uint32_t num_result_elements,
    _in_ GSA_SYSTEM_STRING next_char_set, _in_ uint32_t max_available_results,
    _in_ GSA_AUTOCOMPLETE_START_STATUS status, _in_ GSA_USER_COOKIE user_ctx);

static GSA_API_STATUS GsaAutocompleteStopClbk(_in_ GSA_OPERATION_HANDLE autocomplete_handle,
    _in_ GSA_AUTOCOMPLETE_STOP_STATUS status, _in_ GSA_USER_COOKIE user_ctx );

static GSA_API_STATUS GsaAutocompleteDestroySessionClbk(_in_ GSA_OPERATION_HANDLE autocomplete_handle,
    _in_ GSA_AUTOCOMPLETE_DESTROY_STATUS status, _in_ GSA_USER_COOKIE user_ctx);

static GS_STATUS AutoCompleteCreateOperationHandler(_in_ AP_PL_AUTOCOMPLETE_CREATE_EVENT *create_pl);

static GS_STATUS AutoCompleteStartOperationHandler(_in_ AP_PL_AUTOCOMPLETE_START_EVENT *start_pl);

static GS_STATUS AutoCompleteStopOperationHandler(_in_ AP_PL_AUTOCOMPLETE_STOP_EVENT *stop_pl);

static GS_STATUS AutoCompleteDestroyOperationHandler(_in_ AP_PL_AUTOCOMPLETE_DESTROY_EVENT *destroy_pl);

static GS_STATUS AutocompleteStopRequest(_in_ AP_PL_AUTOCOMPLETE_STOP_EVENT *stop_pl);

static void DestroyAutoCompleteResultList(_in_ GSA_RESULT_SYSTEM_DLIST *result_list,
    _in_ ULONG *num_of_results);

static GS_STATUS CacheAutoCompleteSearchString(_in_ USHORT session_index, _in_ UBYTE *search_string);

static GS_STATUS CopyAutoCompleteResultElement(_in_ GSA_AUTOCOMPLETE_RESULT_ELEMENT *result_elem,
                                               _out_ AUTOCOMPLETE_RESULT *result,
                                               _in_ AUTOCOMPLETE_SEARCH_FILTER* filter);

static GSA_API_STATUS SetAutoCompleteSearchParameters(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ AUTOCOMPLETE_SEARCH_FILTER* filter);

static GS_STATUS AutoCompleteSearchStart(_in_ AUTOCOMPLETE_SEARCH_FILTER *filter,
    _in_ UBYTE *search_string, _in_ ULONG session_handle, _in_ USHORT session_index);

static GS_STATUS CreateAutoCompleteSearchSession(_in_ AUTOCOMPLETE_SEARCH_FILTER* filter,
    _in_ ULONG *session_handle, _out_ USHORT *sessn_index);

static void NotifyAutoCompleteStatus( _in_ SEARCH_STATUS status, _in_ ULONG session_handle);

static GS_STATUS AutocompleteHandleStartRequest(_in_ AUTOCOMPLETE_SEARCH_FILTER *filter,
    _in_ UBYTE *search_string, USHORT session_index);

static GS_STATUS AutocompleteSearchDestroy(_in_ USHORT session_index);

static GS_STATUS AutocompleteSearchStop(_in_ USHORT session_index);

/*******************************************************************************
               FUNCTIONS USED INTERNALLY WITH IN GLOBALSEARCH MODULE
*******************************************************************************/
GS_STATUS GSAUTOCOMPLETE_SearchStart(_in_ AUTOCOMPLETE_SEARCH_FILTER *filter,
    _in_ UBYTE *search_string, _in_out_ ULONG *session_handle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;

    EPGE_ENTRY_DBG(("GSAUTOCOMPLETE_SearchStart"));

    if ((session_handle == NULL) || (search_string == NULL) || (filter == NULL))
    {
        EPGE_ERROR_DBG(("GSAUTOCOMPLETE_SearchStart: NULL parameters passed."));
        EPGE_EXIT_DBG(("GSAUTOCOMPLETE_SearchStart"));
        return status;
    }

    status = GetAutoCompleteSessionIndex(*session_handle, &session_index);

    EPGE_DBG(("GSAUTOCOMPLETE_SearchStart: session_handle: [%x] session_index: [%u] status: [%d]",
        *session_handle, session_index, status));

    if (status == GS_STATUS_OK)
    {
        status = AutocompleteHandleStartRequest(filter, search_string, session_index);
    }
    else
    {
        EPGE_DBG(("GSAUTOCOMPLETE_SearchStart: Session is not created previously " \
            "Hence create the new session."));

        status = CreateAutoCompleteSearchSession(filter, session_handle, &session_index);

        if (status == GS_STATUS_OK)
        {
            EPGE_DBG(("GSAUTOCOMPLETE_SearchStart: Session creation success. Index: [%u]",
                session_index));

            /* As the session creation is asynchronous, hence cache the search string
               and start the search process after receiving the success notification. */
            EPGE_DBG(("GSAUTOCOMPLETE_SearchStart: search_string = [%s] ", search_string));
            CacheAutoCompleteSearchString(session_index, search_string);

            memcpy(&f_ac_session_list.session_info[session_index].filter, filter,
                sizeof(AUTOCOMPLETE_SEARCH_FILTER));
        }
        else
        {
            EPGE_ERROR_DBG(("GSAUTOCOMPLETE_SearchStart: Session Creation failed."));
        }
    }

    EPGE_DBG(("GSAUTOCOMPLETE_SearchStart: return status: [%d]", status));
    EPGE_EXIT_DBG(("GSAUTOCOMPLETE_SearchStart"));

    return status;
}

GS_STATUS GSAUTOCOMPLETE_SearchDestroy(_in_ ULONG session_handle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;

    EPGE_ENTRY_DBG(("GSAUTOCOMPLETE_SearchDestroy"));

    if (session_handle == GSA_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("GSAUTOCOMPLETE_SearchDestroy: Invalid handle passed."));
        EPGE_EXIT_DBG(("GSAUTOCOMPLETE_SearchDestroy"));
        return status;
    }

    status = GetAutoCompleteSessionIndex(session_handle, &session_index);
    EPGE_DBG(("GSAUTOCOMPLETE_SearchDestroy: session_handle: [%x] session_index: [%u] status: [%d]",
        session_handle, session_index, status));

    if (status == GS_STATUS_OK)
    {
        status = AutocompleteSearchDestroy(session_index);
    }

    EPGE_DBG(("GSAUTOCOMPLETE_SearchDestroy : session_handle [%d], status [%d]",
        session_handle, status));
    EPGE_EXIT_DBG(("GSAUTOCOMPLETE_SearchDestroy"));

    return status;
}

GS_STATUS GSAUTOCOMPLETE_GetSuggestionLetters(_in_ ULONG session_handle,
    _out_ SYSTEMSTRING_Handle *sys_string)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;

    EPGE_ENTRY_DBG(("GSAUTOCOMPLETE_GetSuggestionLetters"));

    if ((session_handle == GSA_INVALID_HANDLE) || (sys_string == NULL))
    {
        EPGE_ERROR_DBG(("GSAUTOCOMPLETE_GetSuggestionLetters: Invalid handle passed."));
        EPGE_EXIT_DBG(("GSAUTOCOMPLETE_GetSuggestionLetters"));
        return status;
    }

    status = GetAutoCompleteSessionIndex(session_handle, &session_index);
    EPGE_DBG(("GSAUTOCOMPLETE_GetSuggestionLetters: session_handle: [%x] session_index: [%u] status: [%d]",
        session_handle, session_index, status));

    if (status == GS_STATUS_OK)
    {
        *sys_string = f_ac_session_list.session_info[session_index].next_char_set;
    }

    EPGE_DBG(("GSAUTOCOMPLETE_GetSuggestionLetters : session_handle [%d], status [%d]"
        " *sys_string: [%x]", session_handle, status, *sys_string));
    EPGE_EXIT_DBG(("GSAUTOCOMPLETE_GetSuggestionLetters"));

    return status;
}

GS_STATUS GSAUTOCOMPLETE_SearchStop(_in_ ULONG session_handle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;

    EPGE_ENTRY_DBG(("GSAUTOCOMPLETE_SearchStop"));

    if (session_handle == GSA_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("GSAUTOCOMPLETE_SearchStop: Invalid handle passed."));
        EPGE_EXIT_DBG(("GSAUTOCOMPLETE_SearchStop"));
        return status;
    }

    status = GetAutoCompleteSessionIndex(session_handle, &session_index);
    EPGE_DBG(("GSAUTOCOMPLETE_SearchStop: session_handle: [%x] session_index: [%u] status: [%d]",
        session_handle, session_index, status));

    if (status == GS_STATUS_OK)
    {
        status = AutocompleteSearchStop(session_index);
    }

    EPGE_DBG(("GSAUTOCOMPLETE_SearchStop: return status: [%d]", status));
    EPGE_EXIT_DBG(("GSAUTOCOMPLETE_SearchStop"));

    return status;
}

GS_STATUS GSAUTOCOMPLETE_GetResultListSize(_in_ ULONG session_handle, _out_ USHORT *list_size)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;

    EPGE_ENTRY_DBG(("GSAUTOCOMPLETE_GetResultListSize"));

    if ((session_handle == GSA_INVALID_HANDLE) || (list_size == NULL))
    {
        EPGE_ERROR_DBG(("Invalid Parameters passed."));
        EPGE_EXIT_DBG(("GSAUTOCOMPLETE_GetResultListSize"));
        return status;
    }

    status = GetAutoCompleteSessionIndex(session_handle, &session_index);
    EPGE_DBG(("GSAUTOCOMPLETE_GetResultListSize: session_handle: [%x] session_index: [%u] status: [%d]",
        session_handle, session_index, status));

    if (status == GS_STATUS_OK)
    {
        *list_size = f_ac_session_list.session_info[session_index].num_result_elems;
        EPGE_DBG(("GSAUTOCOMPLETE_GetResultListSize: list size: [%d]",
            *list_size));
    }
    else
    {
        EPGE_ERROR_DBG(("GSAUTOCOMPLETE_GetResultListSize: Session does not exist for the passed session handle."));
    }
    EPGE_DBG(("GSAUTOCOMPLETE_GetResultListSize: return status: [%d]",
        status));
    EPGE_EXIT_DBG(("GSAUTOCOMPLETE_GetResultListSize"));

    return status;
}

GS_STATUS GSAUTOCOMPLETE_GetResultList(_in_ ULONG session_handle,
    _in_out_ AUTOCOMPLETE_RESULT *result_array, _in_ ULONG list_size)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;
    AC_SESSION_INFO *sessn_info = NULL;
    SYSTEMUTIL_DLIST_ListNode_t temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    GSA_AUTOCOMPLETE_RESULT_ELEMENT *result_elem = NULL;
    USHORT count = 0;

    EPGE_ENTRY_DBG(("GSAUTOCOMPLETE_GetResultList"));

    if ((result_array == NULL) || (session_handle == GSA_INVALID_HANDLE) ||
        (list_size == 0))
    {
        EPGE_ERROR_DBG(("GSAUTOCOMPLETE_GetResultList: NULL parameters passed."));
        EPGE_EXIT_DBG(("GSAUTOCOMPLETE_GetResultList"));
        return status;
    }

    status = GetAutoCompleteSessionIndex(session_handle, &session_index);
    EPGE_DBG(("GSAUTOCOMPLETE_GetResultList: session_handle: [%x] session_index: [%u] status: [%d]",
        session_handle, session_index, status));

    if (status == GS_STATUS_OK)
    {
        sessn_info = &f_ac_session_list.session_info[session_index];
        EPGE_DBG(("GSAUTOCOMPLETE_GetResultList: num_result_elems: [%d] result_list: [%x]",
            sessn_info->num_result_elems, sessn_info->result_list));
        /* Engine needs to free the DLIST though size is 0 */
        if ((sessn_info->result_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) &&
            (sessn_info->num_result_elems > 0))
        {
            for (count = 0; (count < sessn_info->num_result_elems) && (count < list_size); count++)
            {
                temp_node = GSUTIL_GetNextListNode((SYSTEMUTIL_DLIST_List_t)sessn_info->result_list,
                    temp_node);

                /* If node is valid, extract the auto complete result information
                   and copy it to the output buffer. Once data is copied, destroy
                   the result element. */
                if (temp_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
                {
                    result_elem = (GSA_AUTOCOMPLETE_RESULT_ELEMENT *)SYSTEMUTIL_DLIST_NodeGet(temp_node);

                    status = CopyAutoCompleteResultElement(result_elem, &result_array[count],&sessn_info->filter);
                }
                else
                {
                    EPGE_ERROR_DBG(("GSAUTOCOMPLETE_GetResultList: temp_node: is NULL"));
                    status = GS_STATUS_NOT_OK;
                }
                if (status != GS_STATUS_OK)
                {
                    EPGE_DBG(("GSAUTOCOMPLETE_GetResultList: CopyAutoCompleteResultElement() status[%d]",
                        status));
                    break;
                }
            } /* end for() */
        }
        else
        {
            EPGE_ERROR_DBG(("GSAUTOCOMPLETE_GetResultList: Insufficient results available"));
            status = GS_STATUS_NOT_OK;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("GSAUTOCOMPLETE_GetResultList: Session does not exist for the passed session handle. "));
    }
    EPGE_DBG(("GSAUTOCOMPLETE_GetResultList: return status: [%d]", status));
    EPGE_EXIT_DBG(("GSAUTOCOMPLETE_GetResultList"));

    return status;
}

GS_STATUS GSAUTOCOMPLETE_DestroyResultListCache(_in_ ULONG session_handle)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;

    EPGE_ENTRY_DBG(("GSAUTOCOMPLETE_DestroyResultListCache"));

    if (session_handle == GSA_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("GSAUTOCOMPLETE_DestroyResultListCache:"
            " Invalid handle passed."));
        EPGE_EXIT_DBG(("GSAUTOCOMPLETE_DestroyResultListCache"));
        return status;
    }

    status = GetAutoCompleteSessionIndex(session_handle, &session_index);
    EPGE_DBG(("GSAUTOCOMPLETE_DestroyResultListCache:"
        " session_handle: [%x] session_index: [%u] status: [%d]",
        session_handle, session_index, status));

    if (status == GS_STATUS_OK)
    {
        DestroyAutoCompleteResultList(&f_ac_session_list.session_info[session_index].result_list,
            &f_ac_session_list.session_info[session_index].num_result_elems);
    }
    else
    {
        EPGE_ERROR_DBG(("GSAUTOCOMPLETE_DestroyResultListCache:"
            " Session does not exist for the passed session handle. "));
    }

    EPGE_DBG(("GSAUTOCOMPLETE_DestroyResultListCache: return status: [%d]",
        status));
    EPGE_EXIT_DBG(("GSAUTOCOMPLETE_DestroyResultListCache"));

    return status;
}

void GSAUTOCOMPLETE_ShutDown(void)
{
    USHORT count = 0;
    AC_SESSION_INFO *ac_sessn_info = f_ac_session_list.session_info;

    EPGE_ENTRY_DBG(("GSAUTOCOMPLETE_ShutDown"));

    /* Reset the auto complete sessions. */
    for (count = 0; count < GSA_MAX_AUTOCOMPLETE_SESSIONS; count++)
    {
        if (ac_sessn_info[count].session_handle != GSA_INVALID_HANDLE)
        {
            GSAUTOCOMPLETE_SearchDestroy(ac_sessn_info[count].session_handle);
        }
    }
    f_ac_session_list.no_of_active_sessions = 0;

    EPGE_EXIT_DBG(("GSAUTOCOMPLETE_ShutDown"));
}

void GSAUTOCOMPLETE_InitGlobals(void)
{
    EPGE_ENTRY_DBG(("GSAUTOCOMPLETE_InitGlobals"));

    memset((void *)&f_ac_session_list, 0, sizeof(AC_SESSION_INFO_LIST));

    EPGE_EXIT_DBG(("GSAUTOCOMPLETE_InitGlobals"));
}

GS_STATUS GSAUTOCOMPLETE_Handler(_in_ ULONG event, _in_ void* payload)
{
    AP_PL_GLOBALSEARCH_EVENT *search_payload = (AP_PL_GLOBALSEARCH_EVENT*)payload;
    GS_STATUS status = GS_STATUS_NOT_OK;

    if (search_payload != NULL)
    {
        switch (search_payload->search_operation)
        {
        case AUTOCOMPLETE_OPERATION_CREATE:
            status = AutoCompleteCreateOperationHandler(&(search_payload->data.pl_autocomplete_create));
            break;

        case AUTOCOMPLETE_OPERATION_START:
            status = AutoCompleteStartOperationHandler(&(search_payload->data.pl_autocomplete_start));
            break;

        case AUTOCOMPLETE_OPERATION_STOP:
            status = AutoCompleteStopOperationHandler(&(search_payload->data.pl_autocomplete_stop));
            break;

        case AUTOCOMPLETE_OPERATION_DESTROY:
            status = AutoCompleteDestroyOperationHandler(&(search_payload->data.pl_autocomplete_destroy));
            break;

        default:
            break;
        }
    }

    return status;
}

/********************** Static methods. *************************************/
static void NotifyAutoCompleteStatus( _in_ SEARCH_STATUS status, _in_ ULONG session_handle)
{
    NotifySearchStatusHandler ac_notify_handler = NULL;

    EPGE_DBG(("NotifyAutoCompleteStatus: auto complete status: %d", status));

    if (GS_STATUS_OK == GLOBALSEARCH_GetNotificationHandler(&ac_notify_handler))
    {
        ac_notify_handler(status, session_handle, SEARCH_TYPE_AUTOCOMPLETE);
    }
    else
    {
        EPGE_DBG(("NotifyAutoCompleteStatus : GetRegisteredSearchHandler FAILED"));
    }
}

/* Handle search start as per current session state */
static GS_STATUS AutocompleteHandleStartRequest(_in_ AUTOCOMPLETE_SEARCH_FILTER *filter,
    _in_ UBYTE *search_string, USHORT session_index)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    AC_SESSION_INFO *sessn_info = NULL;

    /* Check the session state and operate accordingly. */
    sessn_info = &f_ac_session_list.session_info[session_index];

    EPGE_DBG(("AutocompleteHandleStartRequest : session_handle :[%x] Search State: [%d]",
        sessn_info->session_handle, sessn_info->state));

    switch (sessn_info->state)
    {
    case AC_SESSION_STARTED:
    case AC_SESSION_STOPPED:
        /* Either the previous start() operation is already completed or is
           stopped. Hence new start request can be processed here. */
        status = AutoCompleteSearchStart(filter, search_string, sessn_info->session_handle,
            session_index);
        if (status == GS_STATUS_OK)
        {
            /* Search started successfully. Update the state to state requested.
               When notification recieved, the state will be updated to started. */
            sessn_info->state = AC_SESSION_START_REQUESTED;
        }
        break;

    case AC_SESSION_CREATE_REQUESTED:
        /* Autocomplete session is created but not recieved the create callback.
           Thus previous start() request is already pending. As this is a new request with new search string
           hence, just update the cached search string with this new search string.
           When create callback is recieved, that time autocomplete start will be called,
           with this cached string and not the previous one. */
        EPGE_DBG(("AutocompleteHandleStartRequest : search_string = [%s] ", search_string));
        status = CacheAutoCompleteSearchString(session_index, search_string);
        break;

    default:
        /* Previous start is already in progress and not completed yet i.e. not recieved the start CB
           notification yet. Hence application should either wait for the start completed notification
           or should call stop() explicitly before initiating the new search. */
        break;
    }

    EPGE_DBG(("AutocompleteHandleStartRequest : status: [%d] Session State: [%d]", status, sessn_info->state));

    return status;
}

static GS_STATUS AutocompleteSearchStop(_in_ USHORT session_index)
{
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    GS_STATUS status = GS_STATUS_OK;
    AC_SESSION_INFO *sessn_info = NULL;
    AP_PL_AUTOCOMPLETE_STOP_EVENT stop_pl = {0,};

    sessn_info = &f_ac_session_list.session_info[session_index];

    EPGE_DBG(("AutocompleteSearchStop : session_handle :[%x] session_state: [%d]",
        sessn_info->session_handle, sessn_info->state));

    switch (sessn_info->state)
    {
    case AC_SESSION_START_REQUESTED:
        /* Stop should be called only if the previous search is not completed.
           If called even after the search complete notification, it will be
           handled internally by GSA. */
        gsa_status = GSA_API_AutocompleteStop((GSA_OPERATION_HANDLE)sessn_info->session_handle,
            GsaAutocompleteStopClbk, AUTOCOMPLETE_OPERATION_STOP);

        EPGE_DBG(("AutocompleteSearchStop: GSA_API_AutocompleteStop: gsa_status = [%x]",
                gsa_status));
        if (gsa_status == GSA_API_STATUS_OK)
        {
            sessn_info->state = AC_SESSION_STOP_REQUESTED;
        }
        else
        {
            EPGE_ERROR_DBG(("AutocompleteSearchStop: GSA_API_AutocompleteStop(): FAILED."));
            status = GSUTIL_ConvertGsaToEngineStatus(gsa_status);
        }
        break;

    case AC_SESSION_CREATE_REQUESTED:
        /* Update the session state. */
        sessn_info->state = AC_SESSION_STOP_REQUESTED;
        /* When called stop while session creation is not completed, it should be handle
           internally by engine, by posting a stop success notification. */
        stop_pl.session_handle = sessn_info->session_handle;
        stop_pl.status = GSA_AUTOCOMPLETE_STOP_SUCCESS;
        status = AutocompleteStopRequest(&stop_pl);
        break;
    case AC_SESSION_CREATED:
    case AC_SESSION_STOP_REQUESTED:
    case AC_SESSION_STOPPED:
    case AC_SESSION_STARTED:
        /* Search is already stopped or is in the process of stopping. Hence no requirement of calling
           GSA_API_AutocompleteStop() again. */
        EPGE_DBG(("AutocompleteSearchStop: search is already stopped or requested to be"));
        break;

    default:
        /* Other state. Hence stop call shall not be made by application. */
        EPGE_ERROR_DBG(("AutocompleteSearchStop: Stop call shall not be made. state: [%d]",
            sessn_info->state));
        status = GS_STATUS_NOT_OK;
        break;
    }

    EPGE_DBG(("AutocompleteSearchStop : return status: [%d]", status));

    return status;
}

static GS_STATUS AutocompleteSearchDestroy(_in_ USHORT session_index)
{
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    GS_STATUS status = GS_STATUS_OK;
    AC_SESSION_INFO *sessn_info = NULL;

    sessn_info = &f_ac_session_list.session_info[session_index];

    EPGE_DBG(("AutocompleteSearchDestroy : session_handle :[%x] session_state: [%d]",
        sessn_info->session_handle, sessn_info->state));

    if ((sessn_info->state >= AC_SESSION_CREATE_REQUESTED) &&
        (sessn_info->state < AC_SESSION_DESTROY_REQUESTED))
    {
        DestroyAutoCompleteResultList(&sessn_info->result_list, &sessn_info->num_result_elems);
        SYSTEMSTRING_Destroy(sessn_info->next_char_set);

        gsa_status = GSA_API_AutocompleteDestroySession((GSA_OPERATION_HANDLE)sessn_info->session_handle,
            GsaAutocompleteDestroySessionClbk, AUTOCOMPLETE_OPERATION_DESTROY);

        EPGE_DBG(("AutocompleteSearchDestroy: GSA_API_CloseAutoCompleteSession: gsa_status = [%x]",
                gsa_status));

        if (gsa_status == GSA_API_STATUS_OK)
        {
            sessn_info->state = AC_SESSION_DESTROY_REQUESTED;
        }
        else
        {
            EPGE_ERROR_DBG(("AutocompleteSearchDestroy: GSA_API_CloseAutoCompleteSession() FAILED."));
            status = GSUTIL_ConvertGsaToEngineStatus(gsa_status);
        }
    }

    EPGE_DBG(("AutocompleteSearchDestroy: status: [%d] Session State: [%d]", status, sessn_info->state));

    return status;
}

static GS_STATUS GetAutoCompleteSessionIndex(ULONG session_handle, USHORT *session_index)
{
    USHORT count = 0;
    GS_STATUS status = GS_STATUS_NOT_OK;

    if (session_handle == GSA_INVALID_HANDLE)
    {
        return status;
    }

    for (count = 0; count < GSA_MAX_AUTOCOMPLETE_SESSIONS; count++)
    {
        if (f_ac_session_list.session_info[count].session_handle == session_handle)
        {
            *session_index = count;
            status = GS_STATUS_OK;
            break;
        }
    }

    return status;
}

static GS_STATUS CacheAutoCompleteSearchString(_in_ USHORT session_index, _in_ UBYTE *search_string)
{
    APIStrnCpy(f_ac_session_list.session_info[session_index].search_string,
        search_string, GSA_MAX_AUTOCOMPLETE_STRING_LENGTH);

    return GS_STATUS_OK;
}

static GS_STATUS CreateAutoCompleteSearchSession(_in_ AUTOCOMPLETE_SEARCH_FILTER *filter,
    _out_ ULONG *session_handle, _out_ USHORT *sessn_index)
{
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    SEARCH_PARAM_BAG param_bag;
    AC_SESSION_INFO session_info = {0};
    USHORT session_index = 0;
    GS_STATUS status = GS_STATUS_NOT_OK;

    EPGE_DBG(("CreateAutoCompleteSearchSession: filter: [%x] session_handle: [%x]",
        filter, session_handle));

    if (f_ac_session_list.no_of_active_sessions < GSA_MAX_AUTOCOMPLETE_SESSIONS)
    {
        /* 1. Create param bag.
           2. Set the search params.
           3. Create the search session.
           4. If return status of step 3 is GSA_API_STATUS_OK, save the session info. */
        memset((void *)&param_bag, 0, sizeof(SEARCH_PARAM_BAG));

        gsa_status = GSA_PARAMMGR_API_ParameterBagCreate(&param_bag.param_bag_handle);
        EPGE_DBG(("CreateAutoCompleteSearchSession: GSA_PARAMMGR_API_ParameterBagCreate:"
            " gsa_status = [%x] param_bag = [%x]", gsa_status, param_bag));

        if (gsa_status == GSA_API_STATUS_OK)
        {
            gsa_status = SetAutoCompleteSearchParameters(&param_bag, filter);
            EPGE_DBG(("CreateAutoCompleteSearchSession: SetAutoCompleteSearchParameters()"
                " return gsa_status: [%d]", gsa_status));

            if (gsa_status == GSA_API_STATUS_OK)
            {
                gsa_status = GSA_API_AutocompleteCreateSession(param_bag.param_bag_handle,
                    (GSA_OPERATION_HANDLE *)session_handle, GsaAutocompleteCreateSessionClbk,
                    AUTOCOMPLETE_OPERATION_CREATE);
                EPGE_DBG(("CreateAutoCompleteSearchSession: GSA_API_CreateAutoCompleteSession:"
                    " gsa_status = [%x] session_handle = [%x]",
                        gsa_status, *session_handle));
            }

            status = GSUTIL_ConvertGsaToEngineStatus(gsa_status);
            if (status == GS_STATUS_OK)
            {
                session_info.param_bag_handle = param_bag.param_bag_handle;
                session_info.session_handle = *session_handle;
                session_info.state = AC_SESSION_CREATE_REQUESTED;
                status = AddToAutoCompleteSessionList(&session_info, &session_index);

                if (status == GS_STATUS_OK)
                {
                    /* Update the output variable, to return the index. */
                    *sessn_index = session_index;
                }
                else
                {
                    /* Will never come here. */
                    EPGE_ERROR_DBG(("CreateAutoCompleteSearchSession: CreateAutoCompleteSearchSession() failed"));
                }
            }
            else
            {
                /* Auto complete session creation failed. Destroy the param bag. */
                GSA_PARAMMGR_API_ParameterBagDestroy(param_bag.param_bag_handle);
                EPGE_ERROR_DBG(("CreateAutoCompleteSearchSession: Failed."));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("CreateAutoCompleteSearchSession: Param bag creation Failed."));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("CreateAutoCompleteSearchSession: Maximum number of sessions are reached."));
        status = GS_STATUS_NUM_OF_SESSIONS_EXCEEDED;
    }

    EPGE_DBG(("CreateAutoCompleteSearchSession: status: [%x]", status));

    return status;
}

static GSA_API_STATUS GsaAutocompleteCreateSessionClbk(_in_ GSA_OPERATION_HANDLE autocomplete_handle,
    _in_ GSA_AUTOCOMPLETE_CREATE_STATUS status, _in_ GSA_USER_COOKIE user_ctx)
{
    AP_PL_GLOBALSEARCH_EVENT payload = {0};
    STATUS ret_status = ERROR;

    payload.search_operation = user_ctx;
    payload.data.pl_autocomplete_create.session_handle = autocomplete_handle;
    payload.data.pl_autocomplete_create.status = status;

    ret_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
        sizeof(AP_PL_GLOBALSEARCH_EVENT));
    EPGE_DBG(("GsaAutocompleteCreateSessionClbk: session_handle[%x] status[%d]",
        autocomplete_handle, status));

    return ((ret_status == OK) ? GSA_API_STATUS_OK : GSA_API_STATUS_NOT_OK);
}

static GSA_API_STATUS GsaAutocompleteStartClbk(_in_ GSA_OPERATION_HANDLE autocomplete_handle,
    _in_ GSA_RESULT_SYSTEM_DLIST result_list, _in_ uint32_t num_result_elements,
    _in_ GSA_SYSTEM_STRING next_char_set, _in_ uint32_t max_available_results,
    _in_ GSA_AUTOCOMPLETE_START_STATUS status, _in_ GSA_USER_COOKIE user_ctx)
{
    AP_PL_GLOBALSEARCH_EVENT payload = {0};
    STATUS ret_status = ERROR;

    payload.search_operation = user_ctx;
    payload.data.pl_autocomplete_start.session_handle = autocomplete_handle;
    payload.data.pl_autocomplete_start.result_list = result_list;
    payload.data.pl_autocomplete_start.num_result_elems = (ULONG)num_result_elements;
    payload.data.pl_autocomplete_start.next_char_set = next_char_set;
    payload.data.pl_autocomplete_start.max_available_results = (ULONG)max_available_results;
    payload.data.pl_autocomplete_start.status = status;

    ret_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
        sizeof(AP_PL_GLOBALSEARCH_EVENT));
    EPGE_DBG(("GsaAutocompleteStartClbk: session_handle = %x num_of_elements = %u user_ctx = %u status: [%u]",
        autocomplete_handle, num_result_elements, user_ctx, status));

    return ((ret_status == OK) ? GSA_API_STATUS_OK : GSA_API_STATUS_NOT_OK);
}

static GSA_API_STATUS GsaAutocompleteStopClbk(_in_ GSA_OPERATION_HANDLE autocomplete_handle,
    _in_ GSA_AUTOCOMPLETE_STOP_STATUS status, _in_ GSA_USER_COOKIE user_ctx )
{
    AP_PL_GLOBALSEARCH_EVENT payload = {0};
    STATUS ret_status = ERROR;

    payload.search_operation = user_ctx;
    payload.data.pl_autocomplete_stop.session_handle = autocomplete_handle;
    payload.data.pl_autocomplete_stop.status = status;

    ret_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
        sizeof(AP_PL_GLOBALSEARCH_EVENT));

    EPGE_DBG(("GsaAutocompleteStopClbk: status = %ld user_ctx = %ld", status, user_ctx));

    return ((ret_status == OK) ? GSA_API_STATUS_OK : GSA_API_STATUS_NOT_OK);
}

static GSA_API_STATUS GsaAutocompleteDestroySessionClbk(_in_ GSA_OPERATION_HANDLE autocomplete_handle,
    _in_ GSA_AUTOCOMPLETE_DESTROY_STATUS status, _in_ GSA_USER_COOKIE user_ctx)
{
    AP_PL_GLOBALSEARCH_EVENT payload = {0};
    STATUS ret_status = ERROR;

    payload.search_operation = user_ctx;
    payload.data.pl_autocomplete_destroy.session_handle = autocomplete_handle;
    payload.data.pl_autocomplete_destroy.status = status;

    ret_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
        sizeof(AP_PL_GLOBALSEARCH_EVENT));

    EPGE_DBG(("GsaAutocompleteDestroySessionClbk: status = %ld user_ctx = %ld", status, user_ctx));

    return ((ret_status == OK) ? GSA_API_STATUS_OK : GSA_API_STATUS_NOT_OK);
}

static GS_STATUS AddToAutoCompleteSessionList(AC_SESSION_INFO *session_info, _out_ USHORT* session_index)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT count = 0;

    for (count = 0; count < GSA_MAX_AUTOCOMPLETE_SESSIONS; count++)
    {
        /* Check for the invalid slot in the list and update the session information in that index. */
        if (GSA_INVALID_HANDLE == f_ac_session_list.session_info[count].session_handle)
        {
            f_ac_session_list.session_info[count].session_handle = session_info->session_handle;
            f_ac_session_list.session_info[count].param_bag_handle = session_info->param_bag_handle;
            f_ac_session_list.session_info[count].state = session_info->state;
            f_ac_session_list.no_of_active_sessions++;
            *session_index = count;
            status = GS_STATUS_OK;
            break;
        }
    }

    return status;
}

static void RemoveFromAutoCompleteSessionList(_in_ USHORT session_index)
{
    /* Destroy the DLIST cached for this session. */
    DestroyAutoCompleteResultList(&f_ac_session_list.session_info[session_index].result_list,
        &f_ac_session_list.session_info[session_index].num_result_elems);

    GSA_PARAMMGR_API_ParameterBagDestroy(f_ac_session_list.session_info[session_index].param_bag_handle);

    memset((void *)&f_ac_session_list.session_info[session_index], 0, sizeof(AC_SESSION_INFO));
    if (f_ac_session_list.no_of_active_sessions > 0)
    {
        f_ac_session_list.no_of_active_sessions--;
    }
}

static GS_STATUS AutoCompleteCreateOperationHandler(AP_PL_AUTOCOMPLETE_CREATE_EVENT *create_pl)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;
    AC_SESSION_INFO *sessn_info = NULL;

    EPGE_DBG(("AutoCompleteCreateOperationHandler: status: [%d] session_handle: [%x]",
        create_pl->status, create_pl->session_handle));

    status = GetAutoCompleteSessionIndex(create_pl->session_handle, &session_index);

    if (status == GS_STATUS_OK)
    {
        /* Auto complete session creation success.
           Now start the auto complete search, with the search string which was
           cached previously. */
        sessn_info = &f_ac_session_list.session_info[session_index];

        switch(create_pl->status)
        {
        case GSA_AUTOCOMPLETE_CREATE_SUCCCESS:
            if (sessn_info->state == AC_SESSION_CREATE_REQUESTED)
            {
                sessn_info->state = AC_SESSION_CREATED;
            }

            /* Check whether start() is pending or not.
               If not pending, no requirement of calling AutoCompleteSearchStart(). */
            if (sessn_info->state == AC_SESSION_CREATED)
            {
                status = AutoCompleteSearchStart(&sessn_info->filter,
                    sessn_info->search_string, (ULONG)create_pl->session_handle,
                    session_index);

                if (status == GS_STATUS_OK)
                {
                    sessn_info->state = AC_SESSION_START_REQUESTED;
                }
                else
                {
                    sessn_info->state = AC_SESSION_STOPPED;
                    /* As AutoCompleteStart() failed, notify application with
                       the search failed status. */
                    NotifyAutoCompleteStatus(SEARCH_FAILED, create_pl->session_handle);
                }
                memset((void *)sessn_info->search_string, 0, GSA_MAX_AUTOCOMPLETE_STRING_LENGTH);
            }
            break;

        case GSA_AUTOCOMPLETE_CREATE_FAILED:
        default:
            sessn_info->state = AC_SESSION_CREATE_FAILED;
            NotifyAutoCompleteStatus(SEARCH_FAILED, create_pl->session_handle);
            break;
        }
    }

    return status;
}

static GS_STATUS AutoCompleteStartOperationHandler(AP_PL_AUTOCOMPLETE_START_EVENT *start_pl)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;
    AC_SESSION_INFO *sessn_info = NULL;
    SEARCH_STATUS search_status = SEARCH_FAILED;
    BOOLEAN notify = FALSE;

    EPGE_DBG(("AutoCompleteStartOperationHandler: status: [%d] session_handle: [%x]",
        start_pl->status, start_pl->session_handle));

    status = GetAutoCompleteSessionIndex(start_pl->session_handle, &session_index);
    if (status == GS_STATUS_OK)
    {
        sessn_info = &f_ac_session_list.session_info[session_index];

        DestroyAutoCompleteResultList(&sessn_info->result_list,
            &sessn_info->num_result_elems);

        switch (start_pl->status)
        {
        case GSA_AUTOCOMPLETE_START_SUCCCESS:
            if (sessn_info->state == AC_SESSION_START_REQUESTED)
            {
                sessn_info->state = AC_SESSION_STARTED;
                /* Cache the result list pointer and the number of results. */
                sessn_info->num_result_elems = start_pl->num_result_elems;
                sessn_info->result_list = start_pl->result_list;
                sessn_info->next_char_set = start_pl->next_char_set;
                search_status = SEARCH_COMPLETED;
                notify = TRUE;
            }
            else
            {
                /* Other operation is already initiated by EPG before receiving this notification.
                   Hence no requirement of notifying to application as they have already suppressed this
                   operation. */
                DestroyAutoCompleteResultList(&start_pl->result_list,
                    &start_pl->num_result_elems);
                SYSTEMSTRING_Destroy(start_pl->next_char_set);
            }
            break;

        case GSA_AUTOCOMPLETE_TIME_OUT:
            if (sessn_info->state == AC_SESSION_START_REQUESTED)
            {
                /* On timeout session, if the results are available in any of the plugins
                   will set this new search status SEARCH_TIMEOUT_RESULTS_AVAILABLE to EPG*/
                if (start_pl->num_result_elems > 0)
                {
                    search_status = SEARCH_TIMEOUT_RESULTS_AVAILABLE;
                    /* Cache the result list pointer and the number of results. */
                    sessn_info->num_result_elems = start_pl->num_result_elems;
                    sessn_info->result_list = start_pl->result_list;
                    sessn_info->next_char_set = start_pl->next_char_set;
                }
                else
                {
                    search_status = SEARCH_TIMEDOUT;
                }
                sessn_info->state = AC_SESSION_STOPPED;
                notify = TRUE;
            }
            else
            {
                /* Other operation is already initiated by EPG before receiving this notification.
                   Hence no requirement of notifying to application as they have already suppressed this
                   operation. */
                DestroyAutoCompleteResultList(&start_pl->result_list,
                    &start_pl->num_result_elems);
                SYSTEMSTRING_Destroy(start_pl->next_char_set);
            }
            break;

        default:
            if (sessn_info->state == AC_SESSION_START_REQUESTED)
            {
                sessn_info->state = AC_SESSION_STOPPED;
                search_status = SEARCH_FAILED;
                notify = TRUE;
            }
            break;
        }
        if (notify == TRUE)
        {
            NotifyAutoCompleteStatus(search_status, start_pl->session_handle);
        }
    }

    return status;
}

static GS_STATUS AutoCompleteStopOperationHandler(AP_PL_AUTOCOMPLETE_STOP_EVENT* stop_pl)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;
    AC_SESSION_INFO *sessn_info = NULL;
    SEARCH_STATUS search_status = SEARCH_STOP_FAILED;
    BOOLEAN notify = FALSE;

    EPGE_DBG(("AutoCompleteStopOperationHandler: status: [%d] session_handle: [%x]",
        stop_pl->status, stop_pl->session_handle));

    status = GetAutoCompleteSessionIndex(stop_pl->session_handle, &session_index);

    if (status == GS_STATUS_OK)
    {
        sessn_info = &f_ac_session_list.session_info[session_index];
        switch (stop_pl->status)
        {
        case GSA_AUTOCOMPLETE_STOP_SUCCESS:
            if (sessn_info->state == AC_SESSION_STOP_REQUESTED)
            {
                sessn_info->state = AC_SESSION_STOPPED;
                search_status = SEARCH_STOP_SUCCESS;
                notify = TRUE;
            }
            break;

        case GSA_AUTOCOMPLETE_STOP_FAILED:
        default:
            if (sessn_info->state == AC_SESSION_STOP_REQUESTED)
            {
                sessn_info->state = AC_SESSION_STOPPED;
                /* Notify to application that STOP failed. */
                notify = TRUE;
            }
            break;
        }
        if (notify == TRUE)
        {
            memset((void *)sessn_info->search_string, 0, GSA_MAX_AUTOCOMPLETE_STRING_LENGTH);
            NotifyAutoCompleteStatus(search_status, stop_pl->session_handle);
        }
    }

    return status;
}

static GS_STATUS AutoCompleteDestroyOperationHandler(AP_PL_AUTOCOMPLETE_DESTROY_EVENT* destroy_pl)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    USHORT session_index = 0;
    SEARCH_STATUS search_status = SEARCH_DISPOSE_FAILED;
    BOOLEAN remove_session_hndl  = TRUE;

    EPGE_DBG(("AutoCompleteDestroyOperationHandler: status: [%d] session_handle: [%x]",
        destroy_pl->status, destroy_pl->session_handle));

    status = GetAutoCompleteSessionIndex(destroy_pl->session_handle, &session_index);

    if (status == GS_STATUS_OK)
    {
        switch (destroy_pl->status)
        {
        case GSA_AUTOCOMPLETE_DESTROY_SUCCESS:
            search_status = SEARCH_DISPOSE_SUCCESS;
            break;

        case GSA_AUTOCOMPLETE_DESTROY_FAILED:
        default:
            remove_session_hndl  = FALSE;
            break;
        }
        NotifyAutoCompleteStatus(search_status, destroy_pl->session_handle);

        if (remove_session_hndl  == TRUE)
        {
            /* Clear the session info from the session list. */
            RemoveFromAutoCompleteSessionList(session_index);
        }
    }

    return status;
}

static GS_STATUS AutocompleteStopRequest(_in_ AP_PL_AUTOCOMPLETE_STOP_EVENT *stop_pl)
{
    AP_PL_GLOBALSEARCH_EVENT payload = {0};
    STATUS ret_status = ERROR;

    payload.search_operation = AUTOCOMPLETE_OPERATION_STOP;
    payload.data.pl_autocomplete_stop.session_handle = stop_pl->session_handle;
    payload.data.pl_autocomplete_stop.status = stop_pl->status;

    ret_status = APISendSelfEvent(AP_EV_MISC_GLOBAL_SEARCH_EVENT, &payload,
        sizeof(AP_PL_GLOBALSEARCH_EVENT));

    EPGE_DBG(("AutocompleteStopRequest: status = %ld", stop_pl->status));

    return ((ret_status == OK) ? GS_STATUS_OK : GS_STATUS_NOT_OK);
}

static GS_STATUS AutoCompleteSearchStart(_in_ AUTOCOMPLETE_SEARCH_FILTER *filter,
    _in_ UBYTE *search_string, _in_ ULONG session_handle,
    _in_ USHORT session_index)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    GSA_STRING_DATA autocomplete_str = {0};
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;
    AC_SESSION_INFO *sessn_info = NULL;

    EPGE_DBG(("AutoCompleteSearchStart: handle: [%x] session_index: [%u]",
        session_handle, session_index));

    sessn_info = &f_ac_session_list.session_info[session_index];

    /* Destroy the previously retrieved result sets. */
    DestroyAutoCompleteResultList(&sessn_info->result_list,
        &sessn_info->num_result_elems);
    SYSTEMSTRING_Destroy(sessn_info->next_char_set);

    EPGE_DBG(("AutoCompleteSearchStart: search_string = [%s] ", search_string));

    status = ENGAPICmcUtilCreateSystemString(search_string, filter->search_language.lang,
        strlen((char *)search_string), &handle);

    if (status == GS_STATUS_OK)
    {
        autocomplete_str.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
        autocomplete_str.string.system_string = (GSA_SYSTEM_STRING) handle;

        gsa_status = GSA_API_AutocompleteStart(&autocomplete_str,
            (GSA_OPERATION_HANDLE)session_handle, filter->max_no_results,
            GsaAutocompleteStartClbk, (AUTOCOMPLETE_OPERATION_START));
        EPGE_DBG(("AutoCompleteSearchStart: GSA_API_AutocompleteStart: gsa_status = [%x]", gsa_status));

        SYSTEMSTRING_Destroy(handle);

        if (gsa_status == GSA_API_STATUS_OK)
        {
            memset((void *)sessn_info->search_string, 0, GSA_MAX_AUTOCOMPLETE_STRING_LENGTH);
        }
        status = GSUTIL_ConvertGsaToEngineStatus(gsa_status);
    }
    else
    {
        EPGE_ERROR_DBG(("AutoCompleteSearchStart: ENGAPICmcUtilCreateSystemString() failed."));
    }

    return status;
}

static void DestroyAutoCompleteResultList(_in_ GSA_RESULT_SYSTEM_DLIST *result_list,
    _in_ ULONG *num_of_results)
{
    SYSTEMUTIL_DLIST_ListNode_t temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    USHORT count = 0;
    void *result_elem = NULL;

    if ((result_list == NULL) || (num_of_results == NULL) ||
        (*result_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
        EPGE_DBG(("DestroyAutoCompleteResultList: Invalid params."));
        return;
    }

    for (count = 0; count < *num_of_results; count++)
    {
        temp_node = GSUTIL_GetNextListNode((SYSTEMUTIL_DLIST_List_t)*result_list, temp_node);

        if (temp_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            result_elem = SYSTEMUTIL_DLIST_NodeGet(temp_node);

            GSA_API_DestroyResultElement(result_elem, GSA_RESULT_TYPE_AUTOCOMPLETE_RESULT_ELEM);
        }
        else
        {
            EPGE_DBG(("DestroyAutoCompleteResultList: GSUTIL_GetNextListNode() returned NULL. Hence breaking."));
            break;
        }
    }
    SYSTEMUTIL_DLIST_DestroyNodes((SYSTEMUTIL_DLIST_List_t)*result_list);
    SYSTEMUTIL_DLIST_Destroy((SYSTEMUTIL_DLIST_List_t)*result_list);

    *result_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    *num_of_results = 0;
}

static GS_STATUS CopyAutoCompleteResultElement(_in_ GSA_AUTOCOMPLETE_RESULT_ELEMENT *result_elem,
                                               _out_ AUTOCOMPLETE_RESULT *result,
                                               _in_ AUTOCOMPLETE_SEARCH_FILTER* filter)
{
    GS_STATUS status = GS_STATUS_NOT_OK;

    result->num_of_instances = result_elem->nb_results;
    result->result_attributes = result_elem->result_attributes;
    result->sources = GSUTIL_GetEngineSourceMaskFromGSASourceMask(result_elem->result_source);
    result->search_field = GSUTIL_GetEngineSearchFieldFromGSASearchField(result_elem->search_field_type,
        filter->search_field);

    if (result_elem->result_name.string_type == GSA_STRING_TYPE_SYSTEM_STRING)
    {
        result->auto_completed_string = (SYSTEMSTRING_Handle)result_elem->result_name.string.system_string;
        status = GS_STATUS_OK;
    }
    else
    {
        /* Unknown string. */
        EPGE_ERROR_DBG(("CopyAutoCompleteResultElement: Unknown string type is passed. Ignore the string. "));
    }

#ifdef GLOBAL_SEARCH_RESULT_DEBUG
    EPGE_DBG(("Auto Complete Result-------->"));
    EPGE_DBG(("Number of Instances: [%u]", result->num_of_instances));
    EPGE_DBG(("Result Attributes: [%x]", result->result_attributes));
    EPGE_DBG(("Result Source: [%x]", result->sources));
    EPGE_DBG(("Search Filed: [%x]", result->search_field));
    EPGE_DBG(("Auto Completed String: [%x]", result->auto_completed_string));
#endif

    return status;
}

static GSA_API_STATUS SetAutoCompleteSearchParameters(_in_ SEARCH_PARAM_BAG *param_bag,
    _in_ AUTOCOMPLETE_SEARCH_FILTER* filter)
{
    USHORT count = 0;
    GSA_API_STATUS gsa_status = GSA_API_STATUS_NOT_OK;
    GSA_AUTOCOMPLETE_CONFIGURATIONS auto_config = {{{{0,},},},};
    GSA_SEARCH_SOURCE source_mask = GSA_SEARCH_SOURCE_INVALID;
    SYSTEMSTRING_Handle broadcaster_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle prod_loc_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle region_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle profile_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle entitlement_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle currency_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMLANG_ISO639 audio_lang = SYSTEMLANG_NONE;
    SYSTEMLANG_ISO639 subtitle_lang = SYSTEMLANG_NONE;
    SYSTEMLANG_ISO639 audio_or_subtitle_lang = SYSTEMLANG_NONE;
    GSA_LOCATOR gsa_locator = {0,};
    GSA_DVB_SERVICE_REF svc_ref = {0};
#ifdef FEATURE_EPG_COLOURING
    UBYTE region_data_buffer[CARD_PERSONAL_AREA_B_SIZE] = {0};
#endif
    STATUS status = GS_STATUS_NOT_OK;
    GSA_CONTENT_IDENTIFIER_LIST content_identifier_list = {0};
    AUTOCOMPLETE_CONFIGURATION client_ac_config = {0};
    GSA_SEARCH_SOURCE_TARGET_LIST source_target_list = {0};
    GSA_DVR_BOOKING_INFO_LIST booking_info = {0};
    GSA_CONTENT_CLASSIFICATION_TYPE_LIST content_classification = {0};

    /* 1. Fill the Auto Complete Search Configuration to be set with GSA. */
    auto_config.sort_criteria.num_sort_criterion = 0;
    auto_config.next_char_support =
        (filter->enable_next_char == TRUE) ? GSA_NEXT_CHAR_SUPPORT_REQUIRED : GSA_NEXT_CHAR_SUPPORT_NOT_REQUIRED;
    EPGE_DBG(("SetAutoCompleteSearchParameters: next_char_support: [%x]",auto_config.next_char_support));

    auto_config.available_keywords_display = GSA_DISPLAY_AVAILABLE_KEYWORDS_DISABLE;
    auto_config.time_out_limit = filter->timeout;
    auto_config.max_results = filter->max_no_results;
    auto_config.string_type = GSA_STRING_TYPE_SYSTEM_STRING;
    if (OK == CLIENT_GetAutoCompleteConfiguration((void *)&client_ac_config))
    {
        auto_config.search_type = client_ac_config.auto_search_mode;
    }

    auto_config.autocomplete_type = filter->search_type;

    EPGE_DBG(("SetAutoCompleteSearchParameters: MaxResults: [%d] Timeout: [%d]"
        " Search Type[%d] Search Mode[%d]",auto_config.max_results,
        auto_config.time_out_limit, auto_config.autocomplete_type, auto_config.search_type));

    /* Set the search fields i.e. in which all fields do we need to search
       the string for auto completion in like Title, synopsis, keywords etc. */
    auto_config.string_fields = GSUTIL_GetGSASearchFieldFromEngineSearchField(filter->search_field);

	auto_config.char_encoding = SYSTEMSTRING_ENCODING_UTF8;
    SYSTEMLANG_MapIso639(filter->search_language.lang, &auto_config.lang_handle);
	EPGE_DBG(("SetAutoCompleteSearchParameters: systemlang handle: [%x]", auto_config.lang_handle));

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
    EPGE_DBG(("SetAutoCompleteSearchParameters: Source Mask: [%x]", source_mask));

    /* Fill the parameter in the param bag. */
    gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_AUTOCOMPLETE_CONFIGURATION,
        SEARCH_PARAM_DATA_TYPE_AGGREGATE, source_mask,
        GSA_PARAMETER_VALID, &auto_config, sizeof(GSA_AUTOCOMPLETE_CONFIGURATIONS));

    EPGE_DBG(("SetAutoCompleteSearchParameters: filter_mask: [%llx]",
        FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo)));

    /* 2. Set other properties which are requested by application, if any. */
    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_MAIN_CATEGORY) == FILTER_MASK_MAIN_CATEGORY)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_GENRE,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->genre, sizeof(UBYTE));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_GENRE: main_genre: [%x] status = [%d]",
            filter->genre, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SUB_CATEGORY) == FILTER_MASK_SUB_CATEGORY)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_SUB_GENRE,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->sub_genre, sizeof(UBYTE));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_SUB_GENRE: sub_genre: [%x] status = [%d]",
            filter->sub_genre, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_START_TIME)
        == FILTER_MASK_START_TIME)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_START_TIME,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->start_time, sizeof(ULONG));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_START_TIME: start_time: [%x] status = [%d]",
            filter->start_time, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_END_TIME)
        == FILTER_MASK_END_TIME)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_END_TIME,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->end_time, sizeof(ULONG));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_END_TIME: end_time: [%x] status = [%d]",
            filter->end_time, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_MAX_PARENTAL_RATING)
        == FILTER_MASK_MAX_PARENTAL_RATING)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_PARENTAL_RATING_MAX,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->parental_rating_max, sizeof(UBYTE));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_PARENTAL_RATING_MAX: parental_rating_max: [%x] status = [%d]",
            filter->parental_rating_max, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_MIN_PARENTAL_RATING)
        == FILTER_MASK_MIN_PARENTAL_RATING)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_PARENTAL_RATING_MIN,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->parental_rating_min, sizeof(UBYTE));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_PARENTAL_RATING_MIN: parental_rating_min: [%x] status = [%d]",
            filter->parental_rating_min, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_CRITERIA_FLAGS)
        == FILTER_MASK_CRITERIA_FLAGS)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CRITERIA_FLAG,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->criteria_flag, sizeof(ULONG));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_CRITERIA_FLAG: criteria_flag: [%x] status = [%d]",
            filter->criteria_flag, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_CATALOGUE_ID)
        == FILTER_MASK_CATALOGUE_ID)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CATALOGUE_ID,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->catalogue_id, sizeof(ULONG));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_CATALOGUE_ID: catalogue_id: [%x] status = [%d]",
            filter->catalogue_id, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_CLASSIFICATION_ID)
        == FILTER_MASK_CLASSIFICATION_ID)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CLASSIFICATION_ID,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->classif_id, sizeof(ULONG));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_CLASSIFICATION_ID: classif_id: [%x] status = [%d]",
            filter->classif_id, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_CURRENCY_CODE)
        == FILTER_MASK_CURRENCY_CODE)
    {
        status = ENGAPICmcUtilCreateSystemString(filter->currency_code, filter->search_language.lang,
            CURRENCY_CODE_STR_LEN, &currency_handle);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CURRENCY_CODE,
                SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                &currency_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_CURRENCY_CODE: currency_code: [%s] status = [%d]",
                filter->currency_code, gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_MAX_STAR_RATING)
        == FILTER_MASK_MAX_STAR_RATING)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_STAR_RATING_MAX,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->star_rating_max, sizeof(UBYTE));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_STAR_RATING_MAX: star_rating_max: [%x] status = [%d]",
            filter->star_rating_max, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_MIN_STAR_RATING)
        == FILTER_MASK_MIN_STAR_RATING)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_STAR_RATING_MIN,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->star_rating_min, sizeof(UBYTE));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_STAR_RATING_MIN: star_rating_min: [%x] status = [%d]",
            filter->star_rating_min, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_POSTER_CLASSIFICATION_ID)
        == FILTER_MASK_POSTER_CLASSIFICATION_ID)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_POSTER_MEDIA_CLASSIFICATION_ID,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->poster_media_classif_id, sizeof(ULONG));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_POSTER_MEDIA_CLASSIFICATION_ID: poster_media_classif_id: [%x] status = [%d]",
            filter->poster_media_classif_id, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_THUMBNAIL_CLASSIFICATION_ID)
        == FILTER_MASK_THUMBNAIL_CLASSIFICATION_ID)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_THUMBNAIL_MEDIA_CLASSIFICATION_ID,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->thumbnail_media_classif_id, sizeof(ULONG));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_THUMBNAIL_MEDIA_CLASSIFICATION_ID: thumbnail_media_classif_id: [%x] status = [%d]",
            filter->thumbnail_media_classif_id, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_START_RELEASE_YEAR)
        == FILTER_MASK_START_RELEASE_YEAR)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_YEAR_OF_RELEASE_MIN,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->start_year_of_release, sizeof(ULONG));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_YEAR_OF_RELEASE_MIN: start_year_of_release: [%x] status = [%d]",
            filter->start_year_of_release, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_END_RELEASE_YEAR)
        == FILTER_MASK_END_RELEASE_YEAR)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_YEAR_OF_RELEASE_MAX,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->end_year_of_release, sizeof(ULONG));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_YEAR_OF_RELEASE_MAX: end_year_of_release: [%x] status = [%d]",
            filter->end_year_of_release, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_BROADCASTER)
        == FILTER_MASK_BROADCASTER)
    {
        status = ENGAPICmcUtilCreateSystemString(filter->broadcaster_name, filter->search_language.lang,
            strlen((char *)filter->broadcaster_name), &broadcaster_handle);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_BROADCASTER,
                SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                &broadcaster_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_BROADCASTER: broadcaster_name: [%s] status = [%d]",
                filter->broadcaster_name, gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_COUNTRY_OF_PRODUCTION)
        == FILTER_MASK_COUNTRY_OF_PRODUCTION)
    {
        status = ENGAPICmcUtilCreateSystemString(filter->country_of_production, filter->search_language.lang,
            strlen((char *)filter->country_of_production), &prod_loc_handle);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_PRODUCTION_LOCATION,
                SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                &prod_loc_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_PRODUCTION_LOCATION: country_of_production: [%s] status = [%d]",
                filter->country_of_production, gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_AUDIO_LANG)
        == FILTER_MASK_AUDIO_LANG)
    {
        gsa_status |= GSUTIL_SetLanguageSearchParameters(param_bag, source_mask,
            GSA_PARAM_TYPE_AUDIO_LANG, &audio_lang, filter->audio_language.lang);

        EPGE_DBG(("SetAutoCompleteSearchParameters:GSUTIL_SetLanguageSearchParameters GSA_PARAM_TYPE_AUDIO_LANG:"
            " audio_language: [%s] status = [%d]", filter->audio_language.lang, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SUBTITLE_LANG)
        == FILTER_MASK_SUBTITLE_LANG)
    {
        gsa_status |= GSUTIL_SetLanguageSearchParameters(param_bag, source_mask,
            GSA_PARAM_TYPE_SUBTITLE_LANG, &subtitle_lang, filter->subtitle_language.lang);
        EPGE_DBG(("SetAutoCompleteSearchParameters:GSUTIL_SetLanguageSearchParameters GSA_PARAM_TYPE_SUBTITLE_LANG:"
            " subtitle_language: [%s] status = [%d]", filter->subtitle_language.lang, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_AUDIO_OR_SUBTITLE_LANG) ==
        FILTER_MASK_AUDIO_OR_SUBTITLE_LANG )
    {
        gsa_status |= GSUTIL_SetLanguageSearchParameters(param_bag, source_mask,
            GSA_PARAM_TYPE_AUDIO_OR_SUBTITLE_LANG, &audio_or_subtitle_lang, filter->audio_or_subtitle_language.lang);
        EPGE_DBG(("SetAutoCompleteSearchParameters:GSUTIL_SetLanguageSearchParameters GSA_PARAM_TYPE_AUDIO_OR_SUBTITLE_LANG:"
            " audio_or_subtitle_language: [%s] status = [%d]",filter->audio_or_subtitle_language.lang,gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_REGION_ID)
        == FILTER_MASK_REGION_ID)
    {
        status = ENGAPICmcUtilCreateSystemString(filter->region_id, filter->search_language.lang,
            strlen((char *)filter->region_id), &region_handle);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_REGION_ID,
                SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                &region_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_REGION_ID: region_id: [%s] status = [%d]",
                filter->region_id, gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_PROFILE_ID)
        == FILTER_MASK_PROFILE_ID)
    {
        status = ENGAPICmcUtilCreateSystemString(filter->profile_id, filter->search_language.lang,
            strlen((char *)filter->profile_id), &profile_handle);
        if (status == GS_STATUS_OK)
        {
            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_USER_PROFILE_ID,
                SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                &profile_handle, sizeof(SYSTEMSTRING_Handle));
            EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_USER_PROFILE_ID: profile_id: [%s] status = [%d]",
                filter->profile_id, gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SUBSCRIPTION_ENTITLEMENT_ID) ==
            FILTER_MASK_SUBSCRIPTION_ENTITLEMENT_ID)
    {
        if (filter->is_subscription_entitlement_enabled == TRUE)
        {
#ifdef FEATURE_EPG_COLOURING
            status = DVBSIM_GetRegionDataBuffer(region_data_buffer);
            if (status == OK)
            {
                status = ENGAPICmcUtilCreateSystemString(region_data_buffer, filter->search_language.lang,
                    strlen((const char *)region_data_buffer), &entitlement_handle);
                if (status == GS_STATUS_OK)
                {
                    gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_ENTITLEMENT_INFO,
                        SEARCH_PARAM_DATA_TYPE_STRING_SYSTEM, source_mask, GSA_PARAMETER_VALID,
                        &entitlement_handle, sizeof(SYSTEMSTRING_Handle));
                }
            }
#endif /*FEATURE_EPG_COLOURING */
        }
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_ENTITLEMENT_INFO: entitlement_info: [%x] status = [%d]",
            filter->is_subscription_entitlement_enabled, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_SERVICE_LOCATOR_LIST)
        == FILTER_MASK_SERVICE_LOCATOR_LIST)
    {
        if ((filter->no_of_loc > 0) && (filter->locator != NULL))
        {
            gsa_locator.type = GSA_LOCATOR_TYPE_SERVICE_REF;
            svc_ref.original_network_id = filter->locator[0].loc.srv_ref.original_network_id;
            svc_ref.service_id = filter->locator[0].loc.srv_ref.service_id;
            svc_ref.transport_stream_id = filter->locator[0].loc.srv_ref.transport_stream_id;

            gsa_locator.locator.aggr_id.pData = &svc_ref;
            gsa_locator.locator.aggr_id.data_len = sizeof(GSA_DVB_SERVICE_REF);

            gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_SI_SERVICE,
                SEARCH_PARAM_DATA_TYPE_AGGREGATE, source_mask, GSA_PARAMETER_VALID,
                &gsa_locator, sizeof(GSA_LOCATOR));
            EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_SI_SERVICE: lacator_type: [%x] status = [%d]",
                gsa_locator.type, gsa_status));
            EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_SI_SERVICE: original_network_id: [%x]",
                svc_ref.original_network_id));
            EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_SI_SERVICE: service_id: [%x]",
                svc_ref.service_id));
            EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_SI_SERVICE: transport_stream_id: [%x]",
                svc_ref.transport_stream_id));
        }
        else
        {
            EPGE_ERROR_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_SI_SERVICE: no_of_loc: [%x] locator: [%x]",
                filter->no_of_loc, filter->locator));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_OFFER_TYPE) == FILTER_MASK_OFFER_TYPE)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_PURCHASED_OFFER_TYPE,
            SEARCH_PARAM_DATA_TYPE_INT, source_mask, GSA_PARAMETER_VALID,
            &filter->offer_type, sizeof(ULONG));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_PURCHASED_OFFER_TYPE: offer_type: [%d] status = [%d]",
            filter->offer_type, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_CONTENT_LOCATOR_LIST) == FILTER_MASK_CONTENT_LOCATOR_LIST)
    {
        EPGE_DBG(("SetAutoCompleteSearchParameters: Number of content ids: %d", filter->no_of_loc));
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
            EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_CONTENT_ID_LIST: Num of content Ids[%d] gs_status = [%d]",
                content_identifier_list.nb_identifiers, gsa_status));
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_RESULT_ELEMENT_TYPE) ==
        FILTER_MASK_RESULT_ELEMENT_TYPE)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_CONTENT_INSTANCE_FLAG,
            SEARCH_PARAM_DATA_TYPE_BYTE, source_mask, GSA_PARAMETER_VALID,
            &filter->result_element_type, sizeof(UBYTE));
        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_CONTENT_INSTANCE_FLAG: result_element_type: [%x] status = [%d]",
            filter->result_element_type, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi,filter->filter_mask_lo) & FILTER_MASK_DVR_FILTERS) == FILTER_MASK_DVR_FILTERS)
    {
        if (filter->dvr_filter_list.num_of_filters > 0)
        {
            status = GSUTIL_SetDVRFilterArrayParam(param_bag, &(filter->dvr_filter_list),
                        source_mask, &booking_info, &content_classification);

            gsa_status |= (status == GS_STATUS_OK) ? GSA_API_STATUS_OK : GSA_API_STATUS_NOT_OK;
        }
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_PURCHASABLE_PROPERTY) ==
            FILTER_MASK_PURCHASABLE_PROPERTY)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_ISPURCHASABLE_FLAG,
            SEARCH_PARAM_DATA_TYPE_SHORT, source_mask, GSA_PARAMETER_VALID,
            &filter->purchasable_property, sizeof(USHORT));

        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_ISPURCHASABLE_FLAG: purchasable_property: [%x] status = [%d]",
            filter->purchasable_property, gsa_status));
    }

    if ((FILTER_MASK(filter->filter_mask_hi, filter->filter_mask_lo) & FILTER_MASK_HAS_PARENT_GROUP) ==
            FILTER_MASK_HAS_PARENT_GROUP)
    {
        gsa_status |= GSUTIL_FillParameterBag(param_bag, GSA_PARAM_TYPE_HAS_PARENT_GROUP_FLAG,
            SEARCH_PARAM_DATA_TYPE_SHORT, source_mask, GSA_PARAMETER_VALID,
            &filter->has_parent_group, sizeof(USHORT));

        EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAM_TYPE_HAS_PARENT_GROUP_FLAG: has_parent_group: [%x] status = [%d]",
            filter->has_parent_group, gsa_status));
    }

    /* set the parameters into the param bag. */
    if (gsa_status == GSA_API_STATUS_OK)
    {
        EPGE_DBG(("SetAutoCompleteSearchParameters: Num of params in param bag: [%u]",
            param_bag->num_of_params));
        if (param_bag->num_of_params > 0)
        {
            gsa_status = GSA_PARAMMGR_API_ParameterBagSetParameter(param_bag->param_bag_handle,
                param_bag->params, param_bag->num_of_params);
            EPGE_DBG(("SetAutoCompleteSearchParameters: GSA_PARAMMGR_API_ParameterBagSetParameter() return status: %x",
                gsa_status));
            GSUTIL_ResetParameterBag(param_bag);
        }
    }

    /* Once all the parameters are set into param bag,
       destroy the system string handle, if created. */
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

    if (NULL != booking_info.booking_info_list)
    {
        APIFree(booking_info.booking_info_list);

        if (NULL != content_classification.content_classfication_list)
        {
            APIFree(content_classification.content_classfication_list);
        }
    }

    APIFree(content_identifier_list.content_identifier);
    content_identifier_list.content_identifier = NULL;

    /* Destroy the memory allocated for search source list. */
    APIFree(source_target_list.search_source_target_list);
    source_target_list.search_source_target_list = NULL;

    return gsa_status;
}

#endif /* FEATURE_GLOBAL_SEARCH */

