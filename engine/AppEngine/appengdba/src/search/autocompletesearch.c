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

 *! \file autosearch.c
 *  \brief Auto Complete Search module.
 *
 *  This module is responsible to provide imlementation
 *  for Auto Complete Search
 *  \author VamsiU
 ******************************************************************************/

/* System common headers*/
#include "type.h"
#include<stdio.h>
#include<string.h>
#include "xtv1_037.h"
#include "apitype.h"
#include "sqlite3.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "appglbsearch.h"
#include "autocompletesearch.h"
#include "eventquery.h"
#include "eventdbaccess.h"

#if (defined _DEBUG  || defined WIN32)
#define AUTOCOMPLETE_DBG(params)
#else
#define AUTOCOMPLETE_DBG(params)
#endif

static STATUS AutoCompleteRetrieveProgramEventsClbk(void *pArg, void *payload);

/*********************************Global functions*****************************/
STATUS AUTOCOMPLETESEARCH_StartSearch(_out_ AUTO_COMPLETE_SEARCH_SESSION_INFO *search_session_info)
{
    STATUS status = ERROR;

    AUTOCOMPLETE_DBG(("AUTOCOMPLETESEARCH_StartSearch : Start of function"));
    if (search_session_info && (search_session_info->search_str != NULL))
    {
        search_session_info->no_of_results = 0;
        AUTOCOMPLETE_DBG(("AUTOCOMPLETESEARCH_StartSearch : Calling CDB function to fetch information"));
        status = EVENTQUERY_RetrieveProgramEventsForAutoCompleteSearch((void *)search_session_info,
                    AutoCompleteRetrieveProgramEventsClbk);
    }
    AUTOCOMPLETE_DBG(("AUTOCOMPLETESEARCH_StartSearch : End of function"));
    return status;
}


/*******************************************************************************
 *
 *  Function Name : AutoCompleteRetrieveProgramEventsClbk
 *  Description   : This method used to retrieve the program event.
 *
 *  Parameters    : IN: Session information and payload
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static STATUS AutoCompleteRetrieveProgramEventsClbk(void *pArg, void *payload)
{
    AUTO_COMPLETE_SEARCH_SESSION_INFO *args = (AUTO_COMPLETE_SEARCH_SESSION_INFO *)pArg;
    AUTO_COMPLETE_SEARCH_RESULT_ITEM *pl = (AUTO_COMPLETE_SEARCH_RESULT_ITEM *)payload;
    AUTO_COMPLETE_SEARCH_RESULT_ITEM *result_item = (AUTO_COMPLETE_SEARCH_RESULT_ITEM *)args->result_items;
    ULONG cnt = args->no_of_results;

    result_item[cnt].source = pl->source;
    strcpy((char *)result_item[cnt].string, (char *)pl->string);
    AUTOCOMPLETE_DBG(("CLBK : SOURCE : %d EVENT NAME [%d] : %s", result_item[cnt].source, cnt, result_item[cnt].string));
    (args->no_of_results)++;
    return OK;
}

