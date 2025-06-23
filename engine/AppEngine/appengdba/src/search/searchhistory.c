/******************************************************************************
 *
 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.

******************************************************************************

 *! \file searchhistory.c
 *  \brief Search History module.
 *  \ GSA module
 *
 *  This module is responsible to provide implementation
 *  for Search History
 *  \author VamsiU
 ******************************************************************************/

/* System common headers */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "xtv1_037.h"

/* App Engine specific headers */
#include "appbase.h"
#include "searchinit.h"
#include "appglbsearch.h"
#include "searchhistory.h"

#if (defined _DEBUG  || defined WIN32)
#define SEARCHHISTORY_DBG(params)
#else
#define SEARCHHISTORY_DBG(params)
#endif

static SEARCH_HISTORY_INFO f_search_history_list = {0,0};

static STATUS SaveSearchInfo(_in_ SEARCH_HISTORY_PAYLOAD *payload);

/**************************Global functions ***********************************/
STATUS SEARCHHISTORY_SaveSearchQuery(_in_ SEARCH_HISTORY_PAYLOAD *payload)
{
    STATUS status = ERROR;
    SHORT i = 0;

    SEARCHHISTORY_DBG(("SEARCHHISTORY_SaveSearchQuery : Start of function"));

    if (payload)
    {
        SEARCH_MUTEX_LOCK;
        SEARCHHISTORY_DBG(("Mutex locked.."));
        if (f_search_history_list.manager_id == 0)
        {
            f_search_history_list.manager_id = payload->manager_id;
        }
        else
        {
              SEARCHHISTORY_DBG(("Manager ID : %d ", f_search_history_list.manager_id));
        }
        SEARCHHISTORY_DBG(("No of records exists : %d", f_search_history_list.no_of_records));
        if (f_search_history_list.no_of_records < MAX_HISTORY_INFO_ITEMS)
        {
            status = SaveSearchInfo(payload);
        }
        else
        {
            for (i = --(f_search_history_list.no_of_records); i >= 0; i--)
            {
                memmove(&(f_search_history_list.search_history[i-1]),&(f_search_history_list.search_history[i]),sizeof(SEARCH_HISTORY_ITEMS));
            }
            status = SaveSearchInfo(payload);
        }

        SEARCH_MUTEX_UNLOCK;
    }

    SEARCHHISTORY_DBG(("SEARCHHISTORY_SaveSearchQuery : End of function"));
    return status;
}

STATUS SEARCHHISTORY_GetSearchHistory(_out_ SEARCH_HISTORY_INFO *search_history_info)
{
    SHORT i = (f_search_history_list.no_of_records)-1;
    SHORT j = 0;

    SEARCHHISTORY_DBG(("SEARCHHISTORY_GetSearchHistory : Fetching info from List"));
    memset(search_history_info->search_history, '0', (sizeof(SEARCH_HISTORY_ITEMS)*(MAX_HISTORY_INFO_ITEMS)));

    SEARCH_MUTEX_LOCK;

    for(; i >= 0; i--,j++)
    {
        search_history_info->search_history[j].content_type = f_search_history_list.search_history[i].content_type;
        search_history_info->search_history[j].criteria_flag = f_search_history_list.search_history[i].criteria_flag;
        search_history_info->search_history[j].search_field  = f_search_history_list.search_history[i].search_field;
        search_history_info->search_history[j].sources  = f_search_history_list.search_history[i].sources;
        search_history_info->search_history[j].sort_criteria.order  = f_search_history_list.search_history[i].sort_criteria.order;
        search_history_info->search_history[j].sort_criteria.type  = f_search_history_list.search_history[i].sort_criteria.type;
        strcpy((char *)search_history_info->search_history[j].search_string, (char *)f_search_history_list.search_history[i].search_string);
    }
    search_history_info->no_of_records = f_search_history_list.no_of_records;

    SEARCH_MUTEX_UNLOCK;

    SEARCHHISTORY_DBG(("SEARCHHISTORY_GetSearchHistory : End of function"));
    return OK;
}

STATUS SEARCHHISTORY_ClearHistory(_in_ ULONG manager_id)
{
    SHORT i = (f_search_history_list.no_of_records)-1;

    SEARCHHISTORY_DBG(("SEARCHHISTORY_ClearHistory : Start of function"));
    SEARCH_MUTEX_LOCK;
    for ( ;i >= 0; i--)
    {
        memset(&(f_search_history_list.search_history[i]), '\0', sizeof(SEARCH_HISTORY_ITEMS));
    }
    f_search_history_list.no_of_records = 0;
    SEARCH_MUTEX_UNLOCK;
    SEARCHHISTORY_DBG(("SEARCHHISTORY_ClearHistory : End of function"));
    return OK;
}

/*******************************************************************************
 *
 *  Function Name : SaveSearchInfo
 *  Description   : Method for save search info
 *
 *  Parameters    : IN: manager id.
 *  Changes       :
 *  Returns       : OK on Success. NOT_OK on Failure
 *
 ******************************************************************************/
static STATUS SaveSearchInfo(_in_ SEARCH_HISTORY_PAYLOAD *payload)
{
    STATUS status = ERROR;
    UBYTE *search_str = payload->search_str;
    APP_GLOBAL_SEARCH_FILTER *filter = payload->filter;
    SORT_CRITERIA *sort_criteria = payload->sort_criteria;

    SEARCHHISTORY_DBG(("SaveSearchInfo : Start of function"));
    if (search_str != NULL)
    {
        f_search_history_list.search_history[f_search_history_list.no_of_records].content_type = filter->content_type;
        f_search_history_list.search_history[f_search_history_list.no_of_records].criteria_flag = filter->criteria_flags;
        f_search_history_list.search_history[f_search_history_list.no_of_records].search_field = filter->search_field;
        f_search_history_list.search_history[f_search_history_list.no_of_records].sources = filter->source;
        f_search_history_list.search_history[f_search_history_list.no_of_records].sort_criteria.order = sort_criteria->order;
        f_search_history_list.search_history[f_search_history_list.no_of_records].sort_criteria.type = sort_criteria->type;
        strcpy((char *)f_search_history_list.search_history[f_search_history_list.no_of_records].search_string, (char *)search_str);
        (f_search_history_list.no_of_records)++;
        status = OK;
        SEARCHHISTORY_DBG(("SaveSearchInfo : Data stored in History list"));
    }
    SEARCHHISTORY_DBG(("SaveSearchInfo : End of function"));
    return status;
}

