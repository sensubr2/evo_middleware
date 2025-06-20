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
 *! \file searchhistory.h
 *  \brief Search History module.
 *  \ GSA module
 *
 *  This module is responsible to provide implementation
 *  for Search History
 *  \author VamsiU
 ******************************************************************************/

#ifndef _SEARCH_HISTORY_H_
#define _SEARCH_HISTORY_H_

#define MAX_HISTORY_INFO_ITEMS              10
#define MAX_SEARCH_STRING_LEN               50
#define MAX_GLOBAL_SEARCH_RESULT_STRING_LEN 50

typedef struct _SEARCH_HISTORY_PAYLOAD
{
    ULONG manager_id;
    UBYTE search_str[MAX_GLOBAL_SEARCH_RESULT_STRING_LEN];
    APP_GLOBAL_SEARCH_FILTER *filter;
    SORT_CRITERIA *sort_criteria;
} SEARCH_HISTORY_PAYLOAD;

typedef struct _SEARCH_HISTORY_ITEMS
{
    ULONG content_type;
    ULONG criteria_flag;
    ULONG search_field;
    ULONG sources;
    UBYTE search_string[MAX_SEARCH_STRING_LEN + PREFIX_AND_TER_LEN];
    SORT_CRITERIA sort_criteria;
} SEARCH_HISTORY_ITEMS;

typedef struct _SEARCH_HISTORY_INFO
{
    ULONG manager_id;
    ULONG no_of_records;
    SEARCH_HISTORY_ITEMS search_history[MAX_HISTORY_INFO_ITEMS];
} SEARCH_HISTORY_INFO;

/*******************************************************************************
 *
 *  Function Name : SEARCHHISTORY_SaveSearchQuery
 *  Description   : Method for save the search query
 *
 *  Parameters    : IN: payload
 *  Changes       :
 *  Returns       : OK on Success else Failure
 *
 ******************************************************************************/
STATUS SEARCHHISTORY_SaveSearchQuery(_in_ SEARCH_HISTORY_PAYLOAD *payload);

/*******************************************************************************
 *
 *  Function Name : SEARCHHISTORY_GetSearchHistory
 *  Description   : method for get search history
 *
 *  Parameters    : IN: history info
 *  Changes       :
 *  Returns       : OK on Success else Failure
 *
 ******************************************************************************/
STATUS SEARCHHISTORY_GetSearchHistory(_out_ SEARCH_HISTORY_INFO *search_history_info);

/*******************************************************************************
 *
 *  Function Name : SEARCHHISTORY_ClearHistory
 *  Description   : Method for clear history
 *
 *  Parameters    : IN: manager id.
 *  Changes       :
 *  Returns       : OK on Success else Failure
 *
 ******************************************************************************/
STATUS SEARCHHISTORY_ClearHistory(_in_ ULONG manager_id);

#endif /* _SEARCH_HISTORY_H_ */

