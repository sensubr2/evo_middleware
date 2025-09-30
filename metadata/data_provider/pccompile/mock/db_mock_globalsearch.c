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


/*******************************************************************************
               FUNCTIONS USED INTERNALLY WITH IN GLOBALSEARCH MODULE
*******************************************************************************/
GS_STATUS GSSEARCH_SearchStart(_in_ GLOBAL_SEARCH_FILTER* filter,
    _in_ GSA_SORT_CRITERIA_LIST *sort_criteria, _out_ ULONG *search_handle)
{
    return GS_STATUS_OK;
}

GS_STATUS GSSEARCH_SearchStop(_in_ ULONG search_handle)
{
    return GS_STATUS_OK;
}


GS_STATUS GSSEARCH_Destroy(_in_ ULONG search_handle)
{
    return GS_STATUS_OK;
}


GS_STATUS GSSEARCH_RetrieveResults(_in_ ULONG session_handle,
    _in_ ULONG num_of_elements, _in_ ULONG retrieval_flag,
    _in_ LONG skip_count)
{
    return GS_STATUS_OK;
}


GS_STATUS GSSEARCH_ExpandResults(_in_ UBYTE *search_language, _in_ ULONG session_handle,
    _in_ UBYTE *collapse_id, _in_ ULONG source)
{
    return GS_STATUS_OK;
}


GS_STATUS GSSEARCH_GetResultCount(_in_ ULONG search_handle,
    _out_ ULONG* num_of_elements)
{
    return GS_STATUS_OK;
}


GS_STATUS GSSEARCH_GetSearchListSize(_in_ ULONG session_handle, _out_ USHORT *list_size)
{
    return GS_STATUS_OK;
}


GS_STATUS GSSEARCH_GetResultSourceTypeArray(_in_ ULONG session_handle,
    _out_ CONTENT_SOURCE_TYPE *source_types, _out_ BOOLEAN *collapsed_array,
    _out_ ULONG *item_type, _in_ ULONG list_size)
{
    return GS_STATUS_OK;
}


GS_STATUS GSSEARCH_GetSearchResultList(_in_ ULONG session_handle,
    _in_out_ SEARCH_RESULT_ELEM *result_array)
{
    return GS_STATUS_OK;
}


GS_STATUS GSSEARCH_DestroySearchResultListCache(_in_ ULONG session_handle)
{
    return GS_STATUS_OK;
}


GS_STATUS GSSEARCH_GetLastRetrievedStartIndex(_in_ ULONG search_handle,
    _out_ ULONG* start_index)
{
    return GS_STATUS_OK;
}


void GSSEARCH_ShutDown(void)
{
    return GS_STATUS_OK;
}


/*******************************************************************************
                  FUNCTIONS USED INTERNALLY IN APPENGINE MODULE
*******************************************************************************/
void GSSEARCH_InitGlobals(void)
{
    return GS_STATUS_OK;
}


GS_STATUS GSSEARCH_Handler(_in_ ULONG event, _in_ void* payload)
{
    return GS_STATUS_OK;
}

/*******************************************************************************
               FUNCTIONS USED INTERNALLY WITH IN GLOBALSEARCH MODULE
*******************************************************************************/
GS_STATUS GSAUTOCOMPLETE_SearchStart(_in_ AUTOCOMPLETE_SEARCH_FILTER *filter,
    _in_ UBYTE *search_string, _in_out_ ULONG *session_handle)
{
    return GS_STATUS_OK;
}


GS_STATUS GSAUTOCOMPLETE_SearchDestroy(_in_ ULONG session_handle)
{
    return GS_STATUS_OK;
}


GS_STATUS GSAUTOCOMPLETE_GetSuggestionLetters(_in_ ULONG session_handle,
    _out_ SYSTEMSTRING_Handle *sys_string)
{
    return GS_STATUS_OK;
}


GS_STATUS GSAUTOCOMPLETE_SearchStop(_in_ ULONG session_handle)
{
    return GS_STATUS_OK;
}


GS_STATUS GSAUTOCOMPLETE_GetResultListSize(_in_ ULONG session_handle, _out_ USHORT *list_size)
{
    return GS_STATUS_OK;
}


GS_STATUS GSAUTOCOMPLETE_GetResultList(_in_ ULONG session_handle,
    _in_out_ AUTOCOMPLETE_RESULT *result_array, _in_ ULONG list_size)
{
    return GS_STATUS_OK;
}


GS_STATUS GSAUTOCOMPLETE_DestroyResultListCache(_in_ ULONG session_handle)
{
    return GS_STATUS_OK;
}


void GSAUTOCOMPLETE_ShutDown(void)
{
    return GS_STATUS_OK;
}


void GSAUTOCOMPLETE_InitGlobals(void)
{
    return GS_STATUS_OK;
}


GS_STATUS GSAUTOCOMPLETE_Handler(_in_ ULONG event, _in_ void* payload)
{
    return GS_STATUS_OK;
}

/*****************************************************************************************************************/
/* Search History is managed as circular list in NVRAM. As the most recent search shall be displayed to user at  */
/* the top, hence in NVRAM_GENERAL_SETTINGS a new member is introduced to keep track of it.                      */
/* NVRAM INDEX                 HISTORY             DISPLAY_ORDER               TOP_OF_HISTOY_LIST                */
/* -----------                 -------             -------------               ------------------                */
/* 0                           ABC                 1,2,3,4,5                   0                                 */
/* 1                           DEF                 -,1,2,3,4                   0,1                               */
/* 2                           GHI                 -,-,1,2,3                   0,1,2                             */
/* 3                           JKL                 -,-,-,1,2                   0,1,2,3                           */
/* 4                           MNO                 -,-,-,-,1                   0,1,2,3,4                         */
/* Above table displayed the modification in the display order and updation of top_of_history_list variable.     */
/* Step 1: When NVRAM is empty, top_of_history_list = 0 and no data present in the NVRAM.                        */
/* Step 2: User has entered first string information and started search:                                         */
/* Search String: "ABC"                                                                                          */
/* Hence top_of_history_list is updated to 0 to indicate the 0th index of NVRAM should be displayed to user first*/
/* Step 3: User has entered another string.                                                                      */
/* Search String: "DEF"                                                                                          */
/* As this is the recent most search that user has initiated, hence it should get displayed at the top, next time*/
/* User launches the search screen. Thus:                                                                        */
/* this entry is stored in NVRAM at index 1 and top_of_history_list is updated to 1.                             */
/* Now next time when user enter the search screen, top_of_history_list will be read first and the list will be  */
/* retrieved from that index i.e. 1 in reverse order.                                                            */
/* When the NVRAM is completely filled, in this case max 5 can be saved, hence a new entry will be stored at the */
/* 0th index and top_of_history_list will be updated to 0 again.                                                 */
/* Note1: If User has entered an empty search string for first time, then empty string has to be persisted in    */
/*        NVRAM and also top_of_history_list will be updated.                                                    */
/* Note2: If User has entered an empty search string again, then the index at which empty string was stored, will*/
/*        be updated with searched filter info in NVRAM                                                          */
/*****************************************************************************************************************/
GS_STATUS GSHISTORY_SaveRecentSearchQuery(_in_ GLOBAL_SEARCH_FILTER *filter,
    _in_ GSA_SORT_CRITERIA_LIST *sort_criteria)
{
    return GS_STATUS_OK;
}


USHORT GSHISTORY_GetHistoryListSize(void)
{
    return GS_STATUS_OK;
}


GS_STATUS GSHISTORY_GetSearchHistory(_in_out_ SEARCH_HISTORY_INFO *search_history,
    _in_ USHORT list_size)
{
    return GS_STATUS_OK;
}


GS_STATUS GSHISTORY_ClearSearchHistory(void)
{
    return GS_STATUS_OK;
}

void GSHISTORY_InitGlobals(void)
{
    return GS_STATUS_OK;
}


#endif /* FEATURE_GLOBAL_SEARCH */


