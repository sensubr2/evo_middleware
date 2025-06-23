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
 *! \file appglbsearch.h
 *  \brief Global Search Module.
 *  \ GSA module
 *
 *  This module is responsible to provide implementation
 *  for Global Search
 *  \author VamsiU
  ******************************************************************************/

#ifndef _APP_GLOBAL_SEARCH_H_
#define _APP_GLOBAL_SEARCH_H_

#define MAX_EVENT_LEN                       (100)
#define SI_EVENT_FLAG                       (1)
#define PVR_EVENT_FLAG                      (2)
#define MAX_EVENT_NAME_LEN                  (200)
#define MAX_EVENT_SHORT_NAME_LEN            (20)
#define MAX_EVENT_DESCRIPTION_LEN           (300)

#ifndef EPGE_MAX_SEARCH_LANGUAGE_LEN
#define EPGE_MAX_SEARCH_LANGUAGE_LEN        (200)
#endif

typedef struct _GLOBAL_SEARCH_FILTER
{
    ULONG category;
    ULONG content_type;
    ULONG max_results;
    ULONG search_field;
    ULONG source;
    ULONG threshold;
    ULONG time_limit;
    ULONG criteria_flags;
    UBYTE search_language[EPGE_MAX_SEARCH_LANGUAGE_LEN + PREFIX_AND_TER_LEN];
} APP_GLOBAL_SEARCH_FILTER;

typedef struct _SI_EVENT
{
    ULONG event_id;
    ULONG original_network_id;
    ULONG transport_stream_id;
    ULONG service_id;
    ULONG start_time;
    ULONG duration;
    ULONG end_time;
    UBYTE nibble[2];
    UBYTE running_status;
    UBYTE free_CA_mode;
    UBYTE event_name[MAX_EVENT_NAME_LEN];
    UBYTE event_short_name[MAX_EVENT_SHORT_NAME_LEN];
    UBYTE event_description[MAX_EVENT_DESCRIPTION_LEN];
} SI_EVENT;

typedef struct _PVR_EVENT
{
    UBYTE event_name[MAX_EVENT_NAME_LEN];
} PVR_EVENT;

typedef struct _SORT_CRITERIA
{
    UBYTE type;
    UBYTE order;
} SORT_CRITERIA;

typedef struct _APP_GLOBAL_SEARCH_RESULTS
{
    ULONG event_type;
    union
    {
        SI_EVENT si_event;
        PVR_EVENT pvr_event;
    } event;
} APP_GLOBAL_SEARCH_RESULTS;

typedef struct _GLOBAL_SEARCH_SESSION_INFO
{
    ULONG manager_id;
    ULONG session_id;
    ULONG results_count;
    APP_GLOBAL_SEARCH_RESULTS *results_reference;
    struct _GLOBAL_SEARCH_SESSION_INFO *next_reference;
} APP_GLOBAL_SEARCH_SESSION_INFO;

typedef struct _GET_GLOBAL_SEARCH_EVENTS_ARGS
{
    APP_GLOBAL_SEARCH_SESSION_INFO *global_search_session;
} APP_GLOBAL_SEARCH_EVENTS_ARGS;

typedef struct _GET_GLOBAL_SEARCH_GET_RESULTS_PARAMS
{
    ULONG session_id;
    ULONG start_index;
    ULONG max_results;
    APP_GLOBAL_SEARCH_RESULTS *search_results;
    ULONG results_count;
} APP_GLOBAL_SEARCH_RESULTS_PARAMS;

typedef enum _SORT_CRITERIA_ORDER
{
    SORT_ORDER_NONE,
    SORT_ORDER_ASCENDING,
    SORT_ORDER_DESCENDING
} SORT_CRITERIA_ORDER;

typedef enum _SORT_CRITERIA_TYPE
{
    SORT_TYPE_NONE,
    SORT_TYPE_TITLE,
    SORT_TYPE_START_TIME
} SORT_CRITERIA_TYPE;

typedef enum _SEARCH_FIELDS
{
    TITLE               =0x00000001,
    SYNOPSIS            =0x00000002,
    ALL_STRING_FIELDS   =0xfffffff
} SEARCH_FIELDS;

/*******************************************************************************
 *
 *  Function Name : APPGLBSEARCH_StartSearch
 *  Description   : Method for search the data based on given details
 *
 *  Parameters    : IN: ULONG session_id
 *                      UBYTE *search_str
 *                      APP_GLOBAL_SEARCH_FILTER *filter
 *                      SORT_CRITERIA *criteria
 *  Changes       :
 *  Returns       : OK on Success. NOT_OK on Failure
 *
 ******************************************************************************/
STATUS APPGLBSEARCH_StartSearch(_in_ ULONG session_id,
                                _in_ char *search_str,
                                _in_ APP_GLOBAL_SEARCH_FILTER *filter,
                                _in_ SORT_CRITERIA *criteria);

/*******************************************************************************
 *
 *  Function Name : APPGLBSEARCH_GetSearchResultList
 *  Description   : Method for get search result list
 *
 *  Parameters    : IN: event params
 *  Changes       :
 *  Returns       : OK on Success. NOT_OK on Failure
 *
 ******************************************************************************/
STATUS APPGLBSEARCH_GetSearchResultList(_out_ APP_GLOBAL_SEARCH_RESULTS_PARAMS *event_params);

/*******************************************************************************
 *
 *  Function Name : APPGLBSEARCH_GetResultCount
 *  Description   : Method for get result count
 *
 *  Parameters    : IN: session id
 *                  OUT: result count
 *  Changes       :
 *  Returns       : OK on Success. NOT_OK on Failure
 *
 ******************************************************************************/
STATUS APPGLBSEARCH_GetResultCount(_in_ ULONG session_id,_out_ ULONG *result_count);

/*******************************************************************************
 *
 *  Function Name : APPGLBSEARCH_Dispose
 *  Description   :
 *
 *  Parameters    : IN: session id
 *  Changes       :
 *  Returns       : OK on Success. NOT_OK on Failure
 *
 ******************************************************************************/
STATUS APPGLBSEARCH_Dispose(_in_ ULONG session_id);

#endif /* _APP_GLOBAL_SEARCH_H_ */

