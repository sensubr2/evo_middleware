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
*  Task/Module Name    :  Engine interface for GS History Module              *
*  File Name           :  gshistory.c                                         *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with History search               *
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
#include "gshistory.h"
#include "gsutil.h"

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

/*************************** Static Data **************************************/
static SEARCH_HISTORY_INFO f_search_history_list[SAFE_ARRAY_SIZE(EPGE_MAX_SEARCH_HISTORY_INFO)] = {{0,},};
static USHORT f_search_history_list_top = NVRAM_ILLEGAL_HISTORY_TOP_INDEX;

/****************************Static Functions Declaration *********************/
static void CopySearchFilterToHistoryBuffer(_out_ NVRAM_SEARCH_HISTORY *history,
    _in_ GLOBAL_SEARCH_FILTER *filter, _in_ GSA_SORT_CRITERION *sort_criteria);

static void CopySearchHistoryToOutputBuffer(_in_ NVRAM_SEARCH_HISTORY *history,
    _out_ SEARCH_HISTORY_INFO *out_buffer);

static STATUS GetSearchHistory(_in_out_ NVRAM_SEARCH_HISTORY *search_history,
    _in_ USHORT idx);

static USHORT GetTopHistoryIndex(void);

static STATUS SetSearchHistory(_in_ GLOBAL_SEARCH_FILTER *filter,
    _in_ GSA_SORT_CRITERION *sort_criteria, _in_ USHORT top_index);

static STATUS UpdateSearchHistory(_in_ GLOBAL_SEARCH_FILTER *filter,
    _in_ GSA_SORT_CRITERION *sort_criteria, _in_ USHORT history_index);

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
    STATUS status = ERROR;
    UBYTE count = 0;
    BOOLEAN found = FALSE;
    UBYTE top_index = 0;
    NVRAM_SEARCH_HISTORY search_history_info = {0};

    EPGE_ENTRY_DBG(("GSHISTORY_SaveRecentSearchQuery"));

    if ((sort_criteria == NULL) || (filter == NULL) || (sort_criteria->num_sort_criterion == 0))
    {
        EPGE_DBG(("GSHISTORY_SaveRecentSearchQuery: Search performed without any criteria and filter"));
        EPGE_EXIT_DBG(("GSHISTORY_SaveRecentSearchQuery"));
        return GS_STATUS_NOT_OK;
    }

    EPGE_DBG(("GSHISTORY_SaveRecentSearchQuery: Searched string: [%s]", filter->search_string));

    /* Compare the search string with entries present in Search History List.
       If same search string, just update the filter and sort criteria. */
    for (count = 0; count < EPGE_MAX_SEARCH_HISTORY_INFO; count++)
    {
        status = GetSearchHistory(&search_history_info, count);

        if (status == OK)
        {
            EPGE_DBG(("GSHISTORY_SaveRecentSearchQuery: HistoryString at index: [%d] : [%s]",
                count, search_history_info.searched_string));

            /* The check (search_history_info.source != GSA_SEARCH_SOURCE_INVALID) is
           added as a part of support to save an empty search string - ULive01300456.
           For ex, (considering the max search history entries to be 5),
           1. For a fresh box, all the entries in the search history will be initialised
              to null. When user enters an empty search string, as already there
              is a null at top_of_history_list, the same shouldn't be considered
              as a duplicate while saving into the search history.
           2. After 2 non-empty search strings are entered, as the remaining slots
              are still having null, when user enters an empty search string, the
              same shouln't be considered as a duplicate while saving into the
              search history.
           This additional check will hold good untill all the search history
           enries are full. */
            if ((strlen((const char *)search_history_info.searched_string) == strlen((const char *)filter->search_string)) &&
                (search_history_info.source != GSA_SEARCH_SOURCE_INVALID) &&
                (memcmp(search_history_info.searched_string, filter->search_string, EPGE_MAX_SEARCH_STRING_LEN) == 0))
            {
                EPGE_DBG(("GSHISTORY_SaveRecentSearchQuery: Entry already present in History List."));
                found = TRUE;

                /* Strings identical. Hence no need of adding this to the
                   history list as it is already present but update the searched filter info. */
                status = UpdateSearchHistory(filter, sort_criteria->criteria, count);
                break; /* from for() */
            }
        }
    }

    /*This is added to save guard engine code .when EPG tries to save data even
    configuration is not defined  */
    if ((found == FALSE) && (EPGE_MAX_SEARCH_HISTORY_INFO > 0))
    {
        /* Get the currently top index. */
        top_index = GetTopHistoryIndex();

        /* Update the new entry at the bottom of the list. */
        /* Get the lower most indexs' data for it to be overwritten. */
        top_index = ((top_index != NVRAM_ILLEGAL_HISTORY_TOP_INDEX) ?
                        ((top_index + 1)%EPGE_MAX_SEARCH_HISTORY_INFO) : 0);

        EPGE_DBG(("GSHISTORY_SaveRecentSearchQuery: Last history entry index in the list: [%u]",
            top_index));

        status = SetSearchHistory(filter, sort_criteria->criteria, top_index);
    }

    EPGE_EXIT_DBG(("GSHISTORY_SaveRecentSearchQuery"));

    return ((status == OK) ? GS_STATUS_OK : GS_STATUS_NOT_OK);
}

USHORT GSHISTORY_GetHistoryListSize(void)
{
    STATUS status = OK;
    UBYTE count = 0;
    NVRAM_SEARCH_HISTORY search_history_info = {0};
    USHORT num = 0;
    USHORT top_index = NVRAM_ILLEGAL_HISTORY_TOP_INDEX;

    EPGE_ENTRY_DBG(("GSHISTORY_GetHistoryListSize"));

    /* Get the current top index for the list.
       If it is not invalid then iterate to find out how many items are present. */
    top_index = GetTopHistoryIndex();

    if (top_index != NVRAM_ILLEGAL_HISTORY_TOP_INDEX)
    {
        for (count = 0; count < EPGE_MAX_SEARCH_HISTORY_INFO; count++)
        {
            status = GetSearchHistory(&search_history_info, count);
            EPGE_DBG(("GSHISTORY_GetHistoryListSize: GetSearchHistory() status: [%d] count: [%d]",
                status, count));

            if (status == OK)
            {
                EPGE_DBG(("GSHISTORY_GetHistoryListSize: History String: [%s] source : [%d] ",
                    search_history_info.searched_string, search_history_info.source));
                /* This Check is modified as a part of support to save an empty
             search string */
                if (search_history_info.source != GSA_SEARCH_SOURCE_INVALID)
                {
                    num++;
                }
            }
        }
    }
    else
    {
        EPGE_DBG(("GSHISTORY_GetHistoryListSize: No entries are present in the search list."));
        num = 0;
    }

    EPGE_DBG(("GSHISTORY_GetHistoryListSize: num of history in list: [%u]", num));
    EPGE_EXIT_DBG(("GSHISTORY_GetHistoryListSize"));

    return num;
}

GS_STATUS GSHISTORY_GetSearchHistory(_in_out_ SEARCH_HISTORY_INFO *search_history,
    _in_ USHORT list_size)
{
    GS_STATUS status = GS_STATUS_NOT_OK;
    UBYTE count = 0;
    NVRAM_SEARCH_HISTORY search_history_info = {0};
    UBYTE top_index = 0;

    EPGE_ENTRY_DBG(("GSHISTORY_GetSearchHistory"));
    if ((search_history == NULL) || (list_size == 0))
    {
        EPGE_ERROR_DBG(("GSHISTORY_GetSearchHistory: Invalid parameters passed. "));
        EPGE_EXIT_DBG(("GSHISTORY_GetSearchHistory"));
        return GS_STATUS_NOT_OK;
    }

    top_index = GetTopHistoryIndex();
    EPGE_DBG(("GSHISTORY_GetSearchHistory: List top index: %d", top_index));

    if ((EPGE_MAX_SEARCH_HISTORY_INFO > 0) && (top_index != NVRAM_ILLEGAL_HISTORY_TOP_INDEX))
    {
        while (list_size > 0)
        {
            status = GetSearchHistory(&search_history_info, top_index);

            if (status == OK)
            {
                CopySearchHistoryToOutputBuffer(&search_history_info, &search_history[count]);
                count++;
            }

            /* Loop around if top index is 0, as the list is circular. */
            if (top_index == 0)
            {
                top_index = EPGE_MAX_SEARCH_HISTORY_INFO - 1;
            }
            else
            {
                top_index--;
            }
            list_size--;
        }
    }

    EPGE_DBG(("GSHISTORY_GetSearchHistory: return status: [%d]", status));
    EPGE_EXIT_DBG(("GSHISTORY_GetSearchHistory"));

    return status;
}

GS_STATUS GSHISTORY_ClearSearchHistory(void)
{
    STATUS status = OK;
    UBYTE count = 0;
    NVRAM_SEARCH_HISTORY search_history_info = {0};
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    EPGE_ENTRY_DBG(("GSHISTORY_ClearSearchHistory"));

    if (CLIENT_IsSearchHistoryStoredInNVRAM() == TRUE)
    {
        EPGE_DBG(("GSHISTORY_ClearSearchHistory: Clear the history from NVRAM."));
        for (count = 0; count < EPGE_MAX_SEARCH_HISTORY_INFO; count++)
        {
            STORAGE_PutSearchHistory(&search_history_info, count);
        }

        status = STORAGE_GetGeneralSettings(&general_settings);
        if (status == OK)
        {
            general_settings.top_of_search_history = NVRAM_ILLEGAL_HISTORY_TOP_INDEX;

            status = STORAGE_PutGeneralSettings(&general_settings);
        }
        else
        {
            EPGE_ERROR_DBG(("GSHISTORY_ClearSearchHistory: STORAGE_GetGeneralSettings() failed."));
        }
    }
    else
    {
        EPGE_DBG(("GSHISTORY_ClearSearchHistory: Clear the histrory from engine cache."));
        memset((void *)f_search_history_list, 0, sizeof(SEARCH_HISTORY_INFO) * EPGE_MAX_SEARCH_HISTORY_INFO);

        f_search_history_list_top = NVRAM_ILLEGAL_HISTORY_TOP_INDEX;
    }

    EPGE_DBG(("GSHISTORY_ClearSearchHistory: return status: [%d]", status));
    EPGE_EXIT_DBG(("GSHISTORY_ClearSearchHistory"));

    return ((status == OK) ? GS_STATUS_OK : GS_STATUS_NOT_OK);
}

void GSHISTORY_InitGlobals(void)
{
    EPGE_ENTRY_DBG(("GSHISTORY_InitGlobals"));

    memset((void *)f_search_history_list, 0, sizeof(SEARCH_HISTORY_INFO) * EPGE_MAX_SEARCH_HISTORY_INFO);

    f_search_history_list_top = NVRAM_ILLEGAL_HISTORY_TOP_INDEX;

    EPGE_EXIT_DBG(("GSHISTORY_InitGlobals"));
}

/********************** Static methods. *************************************/
static void CopySearchFilterToHistoryBuffer(_out_ NVRAM_SEARCH_HISTORY *history,
    _in_ GLOBAL_SEARCH_FILTER *filter, _in_ GSA_SORT_CRITERION *sort_criteria)
{
    history->audio_language = filter->audio_language;
    history->subtitle_language = filter->subtitle_language;

    if (((filter->locator != NULL) && (filter->no_of_loc > 0)) &&
	    ((filter->locator[0].loc_type == LOCATOR_TYPE_DVB_REF_SERVICE) ||
        (filter->locator[0].loc_type == LOCATOR_TYPE_DVB_SERVICE) ||
        (filter->locator[0].loc_type == LOCATOR_TYPE_DVB_TS_SERVICE)))
    {
        history->serv_ref.service_id = filter->locator[0].loc.srv_ref.service_id;
        history->serv_ref.transport_stream_id = filter->locator[0].loc.srv_ref.transport_stream_id;
        history->serv_ref.original_network_id = filter->locator[0].loc.srv_ref.original_network_id;
    }

    history->criteria = filter->criteria_flag;
    history->source = filter->source;
    history->search_field = filter->search_field;
    history->start_time = filter->start_time;
    history->end_time = filter->end_time;
    history->catalogue_id = filter->catalogue_id;
    history->classification_id = filter->classif_id;
    history->poster_media_classification_id = filter->poster_media_classif_id;
    history->thumbnail_classification_id = filter->thumbnail_media_classif_id;
    history->sort_order = sort_criteria->order_type;
    history->sort_type = sort_criteria->field_type;
    history->start_year_of_release = filter->start_year_of_release;
    history->end_year_of_release = filter->end_year_of_release;
    history->offer_id = filter->offer_id;
    history->main_genre = filter->genre;
    history->sub_genre = filter->sub_genre;
    history->min_parental_rating = filter->parental_rating_min;
    history->max_parental_rating = filter->parental_rating_max;
    history->max_star_rating = filter->star_rating_max;
    history->min_star_rating = filter->star_rating_min;
    history->content = filter->content;
    history->is_collapse_enabled = filter->is_collapse_enabled;
    history->is_subscription_entitlement_enabled = filter->is_subscription_entitlement_enabled;
    history->item_type_mask = filter->item_type_mask;
    history->audio_or_subtitle_language = filter->audio_or_subtitle_language;
    history->result_element_type = filter->result_element_type;
    history->group_type = filter->group_type;
    APIStrnCpy(history->searched_string, filter->search_string, EPGE_MAX_SEARCH_STRING_LEN);
    APIStrnCpy(history->country_of_production, filter->country_of_production, EPGE_MAX_SEARCH_STRING_LEN);
    APIStrnCpy(history->broadcaster_name, filter->broadcaster_name, EPGE_MAX_SEARCH_STRING_LEN);
}

static void CopySearchHistoryToOutputBuffer(_in_ NVRAM_SEARCH_HISTORY *history,
    _out_ SEARCH_HISTORY_INFO *out_buffer)
{
    out_buffer->audio_language = history->audio_language;
    out_buffer->subtitle_language = history->subtitle_language;
    out_buffer->serv_ref.service_id = history->serv_ref.service_id;
    out_buffer->serv_ref.transport_stream_id = history->serv_ref.transport_stream_id;
    out_buffer->serv_ref.original_network_id = history->serv_ref.original_network_id;
    out_buffer->criteria = history->criteria;
    out_buffer->source = history->source;
    out_buffer->search_field = history->search_field;
    out_buffer->start_time = history->start_time;
    out_buffer->end_time = history->end_time;
    out_buffer->catalogue_id = history->catalogue_id;
    out_buffer->classification_id = history->classification_id;
    out_buffer->poster_media_classification_id = history->poster_media_classification_id;
    out_buffer->thumbnail_classification_id = history->thumbnail_classification_id;
    out_buffer->start_year_of_release = history->start_year_of_release;
    out_buffer->end_year_of_release = history->end_year_of_release;
    out_buffer->sort_order = history->sort_order;
    out_buffer->sort_type = history->sort_type;
    out_buffer->offer_id = history->offer_id;
    out_buffer->main_genre = history->main_genre;
    out_buffer->sub_genre = history->sub_genre;
    out_buffer->min_parental_rating = history->min_parental_rating;
    out_buffer->max_parental_rating = history->max_parental_rating;
    out_buffer->max_star_rating = history->max_star_rating;
    out_buffer->min_star_rating = history->min_star_rating;
    out_buffer->content = history->content;
    out_buffer->is_collapse_enabled = history->is_collapse_enabled;
    out_buffer->is_subscription_entitlement_enabled = history->is_subscription_entitlement_enabled;
    out_buffer->item_type_mask = history->item_type_mask;
    out_buffer->audio_or_subtitle_language = history->audio_or_subtitle_language;
    out_buffer->result_element_type = history->result_element_type;
    out_buffer->group_type = history->group_type;
    APIStrnCpy(out_buffer->searched_string, history->searched_string, EPGE_MAX_SEARCH_STRING_LEN);
    APIStrnCpy(out_buffer->country_of_production, history->country_of_production, EPGE_MAX_SEARCH_STRING_LEN);
    APIStrnCpy(out_buffer->broadcaster_name, history->broadcaster_name, EPGE_MAX_SEARCH_STRING_LEN);
}

static STATUS GetSearchHistory(_in_out_ NVRAM_SEARCH_HISTORY *search_history, _in_ USHORT idx)
{
    STATUS status = OK;

    if (CLIENT_IsSearchHistoryStoredInNVRAM() == TRUE)
    {
        status = STORAGE_GetSearchHistory(search_history, idx);
    }
    else
    {
        memcpy(search_history, &f_search_history_list[idx], sizeof(NVRAM_SEARCH_HISTORY));
    }

    EPGE_DBG(("GetSearchHistory: status: [%d]", status));

    return status;
}

static USHORT GetTopHistoryIndex(void)
{
    STATUS status = OK;
    USHORT top_idx = NVRAM_ILLEGAL_HISTORY_TOP_INDEX;
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    if (CLIENT_IsSearchHistoryStoredInNVRAM() == TRUE)
    {
        status = STORAGE_GetGeneralSettings(&general_settings);
        if (status == OK)
        {
            top_idx = general_settings.top_of_search_history;
        }
    }
    else
    {
        top_idx = f_search_history_list_top;
    }

    EPGE_DBG(("GetTopHistoryIndex: Current top index of the list: [%u]", top_idx));
    return top_idx;
}

static STATUS SetSearchHistory(_in_ GLOBAL_SEARCH_FILTER *filter,
    _in_ GSA_SORT_CRITERION *sort_criteria, _in_ USHORT top_index)
{
    STATUS status = OK;
    NVRAM_SEARCH_HISTORY search_history_info = {0};
    NVRAM_GENERAL_SETTINGS general_settings = {0};

    if (CLIENT_IsSearchHistoryStoredInNVRAM() == TRUE)
    {
        status = STORAGE_GetGeneralSettings(&general_settings);

        if (status == OK)
        {
            CopySearchFilterToHistoryBuffer(&search_history_info, filter, sort_criteria);

            status = STORAGE_PutSearchHistory(&search_history_info, top_index);

            if (status == OK)
            {
                general_settings.top_of_search_history = top_index;
                EPGE_DBG(("SetSearchHistory: new top index: [%u]", top_index));

                status = STORAGE_PutGeneralSettings(&general_settings);
                EPGE_DBG(("SetSearchHistory: status: [%d]", status));
            }
        }
    }
    else
    {
        CopySearchFilterToHistoryBuffer((NVRAM_SEARCH_HISTORY *)&f_search_history_list[top_index],
            filter, sort_criteria);

        f_search_history_list_top = top_index;
    }

    EPGE_DBG(("SetSearchHistory: status: [%d] new top index: [%u]", status, top_index));

    return status;
}

static STATUS UpdateSearchHistory(_in_ GLOBAL_SEARCH_FILTER *filter, _in_ GSA_SORT_CRITERION *sort_criteria,
    _in_ USHORT history_index)
{
    STATUS status = OK;
    NVRAM_SEARCH_HISTORY search_history_info = {0};

    if (CLIENT_IsSearchHistoryStoredInNVRAM() == TRUE)
    {
        CopySearchFilterToHistoryBuffer(&search_history_info, filter, sort_criteria);

        status = STORAGE_PutSearchHistory(&search_history_info, history_index);
    }
    else
    {
        CopySearchFilterToHistoryBuffer((NVRAM_SEARCH_HISTORY *)&f_search_history_list[history_index],
            filter, sort_criteria);
    }

    EPGE_DBG(("UpdateSearchHistory: status: [%d]", status));

    return status;
}

#endif /* FEATURE_GLOBAL_SEARCH */

