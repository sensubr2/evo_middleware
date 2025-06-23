/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*****************************************************************************
*																			*
*  Project Name        	: AppEngine												*
*  Task/Module Name	: Search Module											*
*  File Name			: Advsearch.c												*
*  Author				: MohanT													*
*  Originated			:														*
*  Description			: Interface for advanced search								*
*****************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/
#ifdef FEATURE_ADVANCE_SEARCH

#include "type.h"
#include <string.h>
#include "hditype.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apievent.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apisienq.h"
#include "api_cmm.h"
#include "apicdb.h"
#include "apicagen.h"
#include "apidld.h"
#include "apimodem.h"
#include "api_ffs.h"
#include "apicontext.h"
#include "locator.h"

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
#include "storage.h"
#include "dvbsim.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "remotebook.h"
#include "streamstate.h"
#include "onsim.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "advsearch.h"
#include "clientdef.h"

/* For Logging */
#include "applog.h"


/*************************************************************DEFINES**************************************************/
#if (defined _DEBUG  || defined WIN32)
		#define EPGE_DBG(params)   EPGE_ADVSEARCH_DBG(params)
#else
	#define EPGE_DBG(params)
#endif


/**************Static Variable declaration*********************************/
static TAG f_adv_search_handle = NULL;

static AdvSearchCallbackhandler advSearchStatusHandlerCallback=NULL;
/************************************************************************/

 /*API to configure CDB(Compact Database) during box bootup*/
STATUS ADVANCE_SEARCH_Init(void)
{

	CDB_SCHEMA_FIELDS 	schema_fields	=0;/*not used for advance search schema*/
	STATUS				status			=ERROR;
	USHORT 				max_search_results 		= CLIENT_GetMaxAdvanceSearchResults();
	USHORT 				no_of_hours_to_search 	= NUM_HOURS_PER_DAY*(CLIENT_GetNumOfDaysForAdvanceSearch());
	CDB_SCHEMA_TYPE adv_search_schema_type 	= CLIENT_GetAdvanceSearchSchemaType();

	/*Configure CDB search and select the schema*/
	status = APICDBConfig(no_of_hours_to_search, adv_search_schema_type, schema_fields, max_search_results);
	EPGE_DBG(("ADVANCE_SEARCH_Init: Return status[%d]",status));
	return status;
}

 /*API to handle search status event from core*/
STATUS AdvanceSearchStatusHandler(_in_ ULONG event,_in_ void *payload)
{
	PL_ADVSEARCH_STATUS *plAdvSearch = (PL_ADVSEARCH_STATUS *)payload;

	EPGE_DBG(("AdvanceSearchStatusHandler:Search Complete Event Received:status[%d],result_count[%d]\n",plAdvSearch->status,plAdvSearch->result_count));
	if(advSearchStatusHandlerCallback != NULL)
	{
		advSearchStatusHandlerCallback(plAdvSearch->status,plAdvSearch->result_count);
	}
	else
	{
		EPGE_ERROR_DBG(("AdvanceSearchStatusHandler:listener not registered yet!"));
	}
	return OK;
}

/*API to register the handler for advance search status */
void ENGAPIAdvanceSearchRegisterListenerHandler(_in_ AdvSearchCallbackhandler handler)
{
	advSearchStatusHandlerCallback = handler;
}

/* API to start advance search with required search params	*/
STATUS
	ENGAPIAdvanceSearchStartSearch(_in_ CDB_SEARCH_PARAMS *adv_search_param)
	{
		STATUS status = ERROR;

		EPGE_ENTRY_DBG(("ENGAPIAdvanceSearchStartSearch"));

		if(adv_search_param!=NULL)
		{
			if(f_adv_search_handle ==NULL)
			{
				adv_search_param->search_handle = &f_adv_search_handle;

				status = APICDBEventSearch(adv_search_param, NULL);
				if (status==OK)
				{
					EPGE_DBG(("ENGAPIAdvanceSearchStartSearch: Successful search"));
				}
				else
				{
					EPGE_ERROR_DBG(("ENGAPIAdvanceSearchStartSearch:Failed Event search: status[0x%x],searchString[%s],searchCombo[%d]",status,adv_search_param->search_criteria->input_string,
								adv_search_param->search_criteria->search_combo));
				}
			}
			else
			{
				status = ADVANCE_SEARCH_IN_PROGRESS;
				EPGE_ERROR_DBG(("ENGAPIAdvanceSearchStartSearch: Search is already in progress!"));
			}
		}
		EPGE_EXIT_DBG(("ENGAPIAdvanceSearchStartSearch"));
		return status;
	}

/* API to stop the advance search*/
STATUS
	ENGAPIAdvanceSearchStopSearch(void )
	{
		STATUS status = ERROR;

		EPGE_ENTRY_DBG(("ENGAPIAdvanceSearchStopSearch"));
		if (f_adv_search_handle!=NULL)
		{
			status = APICDBCancelEventSearch(f_adv_search_handle);
			if (status == OK)
			{
				EPGE_DBG(("ENGAPIAdvanceSearchStopSearch:Advanced Search Cancellation Success"));
				f_adv_search_handle = NULL;
			}
			else
			{
				EPGE_ERROR_DBG(("ENGAPIAdvanceSearchStopSearch:Advanced Search Cancellation Failed:status[0x%x]", status));
			}
		}
		else
		{
			EPGE_ERROR_DBG(("ENGAPIAdvanceSearchStopSearch:Invalid search handle passed to stop"));
		}
		EPGE_EXIT_DBG(("ENGAPIAdvanceSearchStopSearch"));
		return status;
	}

USHORT ENGAPIAdvanceSearchGetNumOfResults(void)
{
    return CLIENT_AdvanceSearchNumResultsPerPage();
}

/*API to get the results of advance search,to be called once the search is completed successfully and results are available*/
STATUS
    ENGAPIAdvanceSearchGetResultList(_in_ USHORT offset,_in_out_ USHORT *number_of_items, _in_ USHORT search_direction,_out_ ADV_SEARCH_RESULT *adv_search_result)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ENGAPIAdvanceSearchGetResultList"));

    if(f_adv_search_handle!= NULL)
    {
        if ((NULL != adv_search_result) && (NULL != adv_search_result->adv_search_result_list) && (NULL != number_of_items))
        {
            status = APICDBGetSearchResults(f_adv_search_handle, adv_search_result->adv_search_result_list, search_direction,
                                            offset, number_of_items);
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPIAdvanceSearchGetResultList: Invalid Search List Pointer"));
        }
    }
    else
    {
        EPGE_DBG(("ENGAPIAdvanceSearchGetResultList: Invalid search handle"));
    }
    EPGE_EXIT_DBG(("ENGAPIAdvanceSearchGetResultList"));
    return status;
}
#else

#include "type.h"

#endif /*FEATURE_ADVANCE_SEARCH*/

