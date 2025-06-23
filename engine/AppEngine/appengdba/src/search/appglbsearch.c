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

 *! \file appglbsearch.c
 *  \brief Global Search Module.
 *  \ GSA module
 *
 *  This module is responsible to provide implementation
 *  for Global Search
 *  \author VamsiU
  ******************************************************************************/
/* System common headers */
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "xtv1_037.h"
#include "sqlite3.h"
#include "system_common.h"

/* App Engine specific headers */
#include "appbase.h"
#include "searchinit.h"
#include "appglbsearch.h"
#include "autocompletesearch.h"
#include "eventquery.h"
#include "siquery.h"
#include "eventdbaccess.h"
#include "engmempool.h"

#if (defined _DEBUG  || defined WIN32)
#define APPGLBSEARCH_DBG(params)
#else
#define APPGLBSEARCH_DBG(params)
#endif

static APP_GLOBAL_SEARCH_SESSION_INFO *f_search_session_list = NULL;

/********** Static Function Declarations *********************/
static STATUS CopySearchResultList(_out_ APP_GLOBAL_SEARCH_RESULTS *event_dest,
                                   _in_ APP_GLOBAL_SEARCH_RESULTS *event_src,
                                   _in_ ULONG index,
                                   _in_ ULONG count);

static void* GetSessionFromSessionList(_in_ ULONG session_id);

static void AddSessionToSessionList(_in_ APP_GLOBAL_SEARCH_SESSION_INFO *session_node);

static STATUS RemoveSessionFromSessionList(_in_ APP_GLOBAL_SEARCH_SESSION_INFO *session_node);

static STATUS GlobalSearchRetrieveProgramEventsClbk(void *pArg, void *payload);

/*****************************Global Functions*********************************/
STATUS APPGLBSEARCH_StartSearch(_in_ ULONG session_id,
                                _in_ char *search_str,
                                _in_ APP_GLOBAL_SEARCH_FILTER *filter,
                                _in_ SORT_CRITERIA *criteria)
{

    STATUS status = ERROR;
    APP_GLOBAL_SEARCH_SESSION_INFO *global_search_session = NULL;
    APP_GLOBAL_SEARCH_EVENTS_ARGS event_args = {0};

    APPGLBSEARCH_DBG(("APPGLBSEARCH_StartSearch : Start of function and session id : %d", session_id));

    if ((session_id == 0) || (search_str == NULL))
    {
        return status;
    }

    SEARCH_MUTEX_LOCK;

    global_search_session = GetSessionFromSessionList(session_id);
    if (global_search_session == NULL)
    {
        global_search_session = (APP_GLOBAL_SEARCH_SESSION_INFO *)ENGMEMPOOL_Malloc(sizeof(APP_GLOBAL_SEARCH_SESSION_INFO));
        memset(global_search_session, 0, sizeof(APP_GLOBAL_SEARCH_SESSION_INFO));
        global_search_session->results_reference = (APP_GLOBAL_SEARCH_RESULTS *)ENGMEMPOOL_Malloc((filter->max_results)*(sizeof(APP_GLOBAL_SEARCH_RESULTS)));
        memset(global_search_session->results_reference, 0, (sizeof(APP_GLOBAL_SEARCH_RESULTS)*(filter->max_results)));
        global_search_session->results_count = 0;
        global_search_session->session_id = session_id;
        global_search_session->next_reference = NULL;
        event_args.global_search_session = global_search_session;
        APPGLBSEARCH_DBG(("APPGLBSEARCH_StartSearch : Calling CDB function to fetch information with string %s", search_str));
        status = EVENTQUERY_RetrieveProgramEventsForGlobalSearch(search_str, filter, criteria, (void *)&event_args,
                            GlobalSearchRetrieveProgramEventsClbk);
        APPGLBSEARCH_DBG(("APPGLBSEARCH_StartSearch : Called CDB function with status %d",status));
        if (!status)
        {
            APPGLBSEARCH_DBG(("APPGLBSEARCH_StartSearch : Adding node to Session List and session id : %d", global_search_session->session_id));
            AddSessionToSessionList(global_search_session);
            status = OK;
        }
    }
    else
    {
        ENGMEMPOOL_Free(global_search_session->results_reference);
        global_search_session->results_reference = (APP_GLOBAL_SEARCH_RESULTS *)ENGMEMPOOL_Malloc((filter->max_results)*(sizeof(APP_GLOBAL_SEARCH_RESULTS)));
        memset(global_search_session->results_reference, 0, ((filter->max_results)*sizeof(APP_GLOBAL_SEARCH_RESULTS)));
        global_search_session->results_count = 0;
        event_args.global_search_session = global_search_session;
        APPGLBSEARCH_DBG(("APPGLBSEARCH_StartSearch : Calling CDB function to fetch information"));
        status = EVENTQUERY_RetrieveProgramEventsForGlobalSearch(search_str, filter, criteria, (void *)&event_args,
                            GlobalSearchRetrieveProgramEventsClbk);
        APPGLBSEARCH_DBG(("APPGLBSEARCH_StartSearch : Called CDB function with status %d",status));
        if (!status)
        {
            status = OK;
        }
    }

    SEARCH_MUTEX_UNLOCK;

    APPGLBSEARCH_DBG(("APPGLBSEARCH_StartSearch : End of function"));
    return status;
}

STATUS APPGLBSEARCH_GetSearchResultList(_out_ APP_GLOBAL_SEARCH_RESULTS_PARAMS *event_params)
{
    STATUS status = ERROR;
    ULONG results_count_to_fetch = 0;
    APP_GLOBAL_SEARCH_SESSION_INFO *global_search_session = NULL;

    if(event_params == NULL)
    {
        return status;
    }

    SEARCH_MUTEX_LOCK;
    global_search_session = GetSessionFromSessionList(event_params->session_id);
    if (global_search_session != NULL)
    {
        results_count_to_fetch = event_params->max_results;
        if ((event_params->start_index + event_params->max_results) > global_search_session->results_count)
        {
            results_count_to_fetch = global_search_session->results_count - event_params->start_index;
        }

        status = CopySearchResultList(event_params->search_results, global_search_session->results_reference,
                        event_params->start_index, results_count_to_fetch);
        event_params->results_count = results_count_to_fetch;
    }
    SEARCH_MUTEX_UNLOCK;

    APPGLBSEARCH_DBG(("APPGLBSEARCH_GetSearchResultList : End of function"));
    return status;
}

STATUS APPGLBSEARCH_GetResultCount(_in_ ULONG session_id,
                                   _out_ ULONG *result_count)
{
    STATUS status = ERROR;
    APP_GLOBAL_SEARCH_SESSION_INFO *global_search_session = NULL;

    SEARCH_MUTEX_LOCK;
    global_search_session = GetSessionFromSessionList(session_id);
    if (result_count && (global_search_session != NULL))
    {
        *result_count = global_search_session->results_count;
        status = OK;
    }
    SEARCH_MUTEX_UNLOCK;

    APPGLBSEARCH_DBG(("APPGLBSEARCH_GetResultCount : End of function with status %d", status));
    return status;
}

STATUS APPGLBSEARCH_Dispose(_in_ ULONG session_id)
{
    STATUS status = OK;
    APP_GLOBAL_SEARCH_SESSION_INFO *global_search_session = NULL;

    SEARCH_MUTEX_LOCK;
    global_search_session = GetSessionFromSessionList(session_id);
    if (global_search_session != NULL)
    {
        status = RemoveSessionFromSessionList(global_search_session);
    }
    SEARCH_MUTEX_UNLOCK;

    APPGLBSEARCH_DBG(("APPGLBSEARCH_Dispose : End of function with return status %d", status));
    return status;
}


/*******************************************************************************
 *
 *  Function Name : CopySearchResultList
 *  Description   : Method for copy the search result
 *
 *  Parameters    : IN: APP_GLOBAL_SEARCH_RESULTS *event_dest
 *                      APP_GLOBAL_SEARCH_RESULTS *event_src
 *                      ULONG index
 *                      ULONG count
 *  Changes       :
 *  Returns       : OK on Success. NOT_OK on failure
 *
 ******************************************************************************/
static STATUS CopySearchResultList(_out_ APP_GLOBAL_SEARCH_RESULTS *event_dest,
                                   _in_ APP_GLOBAL_SEARCH_RESULTS *event_src,
                                   _in_ ULONG idx,
                                   _in_ ULONG count)
{
    STATUS status = ERROR;
    ULONG i=0;
    ULONG j=0;

    if (event_src != NULL)
    {
        for(i = idx; i < (count+idx); i++,j++)
        {
            memcpy(&event_dest[j], &event_src[i], sizeof(APP_GLOBAL_SEARCH_RESULTS));
        }
        status = OK;
    }
    return status;
}

/*******************************************************************************
 *
 *  Function Name : GetSessionFromSessionList
 *  Description   : Method for get session from session list
 *
 *  Parameters    : IN: session id
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void* GetSessionFromSessionList(_in_ ULONG session_id)
{
    void *ret = NULL;
    APP_GLOBAL_SEARCH_SESSION_INFO *session_header_node = f_search_session_list;

    if (session_header_node != NULL)
    {
        for( ; session_header_node; session_header_node = session_header_node->next_reference)
        {
            if(session_header_node->session_id == session_id)
            {
                ret = session_header_node;
                break;
            }
        }
    }
    APPGLBSEARCH_DBG(("GetSessionFromSessionList : End of function"));
    return ret;
}

/*******************************************************************************
 *
 *  Function Name : AddSessionToSessionList
 *  Description   : Method for add session to session list
 *
 *  Parameters    : IN: Session info
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void AddSessionToSessionList(_in_ APP_GLOBAL_SEARCH_SESSION_INFO *session_node)
{
    APP_GLOBAL_SEARCH_SESSION_INFO *session_header_node = f_search_session_list;

    if (f_search_session_list == NULL)
    {
        f_search_session_list = session_node;
    }
    else
    {
        for(; session_header_node->next_reference; session_header_node = session_header_node->next_reference);
        session_header_node->next_reference = session_node;
    }
}

/*******************************************************************************
 *
 *  Function Name : RemoveSessionFromSessionList
 *  Description   : Method for remove session from session list
 *
 *  Parameters    : IN: Session info
 *  Changes       :
 *  Returns       : OK on Success. NOT_OK on Failure
 *
 ******************************************************************************/
static STATUS RemoveSessionFromSessionList(_in_ APP_GLOBAL_SEARCH_SESSION_INFO *session_node)
{
    STATUS status = ERROR;
    APP_GLOBAL_SEARCH_SESSION_INFO *session_header_node = f_search_session_list;
    APP_GLOBAL_SEARCH_SESSION_INFO *prev_session_node = NULL;

    if (f_search_session_list != NULL)
    {
        if (f_search_session_list == session_node)
        {
            prev_session_node = f_search_session_list;
            f_search_session_list = f_search_session_list->next_reference;
            ENGMEMPOOL_Free(prev_session_node->results_reference);
            ENGMEMPOOL_Free(prev_session_node);
            status = OK;
        }
        else
        {
            for( ; session_header_node!= NULL; prev_session_node = session_header_node, \
                session_header_node = session_header_node->next_reference)
            {
                if (session_header_node == session_node)
                {
                    prev_session_node->next_reference = session_header_node->next_reference;
                    ENGMEMPOOL_Free(session_header_node->results_reference);
                    ENGMEMPOOL_Free(session_header_node);
                    status = OK;
                    break;
                }
            }
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : GlobalSearchRetrieveProgramEventsClbk
 *  Description   : Callback for retrieve program event
 *
 *  Parameters    : IN: event args and event params
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static STATUS GlobalSearchRetrieveProgramEventsClbk(void *pArg, void *payload)
{
    ULONG cnt = 0;
    ULONG service_id = 0;
    ULONG transport_stream_id = 0;
    ULONG original_network_id = 0;
    APP_GLOBAL_SEARCH_EVENTS_ARGS *event_args = (APP_GLOBAL_SEARCH_EVENTS_ARGS *)pArg;
    GLOBAL_SEARCH_EVENT_PARAMS *event_params = (GLOBAL_SEARCH_EVENT_PARAMS *)payload;
    APP_GLOBAL_SEARCH_SESSION_INFO *global_search_session = event_args->global_search_session;

    cnt = global_search_session->results_count;
    if (event_params->event_type == SI_EVENT_FLAG)
    {
        SIQUERY_RetrieveIDsFromServiceHashKey(event_params->Service_hash_key, &service_id, &transport_stream_id, &original_network_id);
        global_search_session->results_reference[cnt].event_type = event_params->event_type;
        global_search_session->results_reference[cnt].event.si_event.event_id = event_params->event_id;
        global_search_session->results_reference[cnt].event.si_event.service_id = service_id;
        global_search_session->results_reference[cnt].event.si_event.transport_stream_id = transport_stream_id;
        global_search_session->results_reference[cnt].event.si_event.original_network_id = original_network_id;
        global_search_session->results_reference[cnt].event.si_event.duration = event_params->duration;
        global_search_session->results_reference[cnt].event.si_event.start_time = event_params->start_time;
        global_search_session->results_reference[cnt].event.si_event.nibble[0] = event_params->content_nibble;
        global_search_session->results_reference[cnt].event.si_event.nibble[1] = event_params->user_nibble;
        global_search_session->results_reference[cnt].event.si_event.free_CA_mode = event_params->free_CA_mode;

        strncpy((char *)global_search_session->results_reference[cnt].event.si_event.event_name,\
                (char *)event_params->event_name, MAX_EVENT_NAME_LEN);
        strncpy((char *)global_search_session->results_reference[cnt].event.si_event.event_description,\
                (char *)event_params->event_description, MAX_EVENT_DESCRIPTION_LEN);
        APPGLBSEARCH_DBG(("EVENT NAME[%d] : %s : EVENT DESC : %s ",cnt, global_search_session->results_reference[cnt].event.si_event.event_name, global_search_session->results_reference[cnt].event.si_event.event_description));
            (global_search_session->results_count)++;
    }
}

