/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

 
  ===========================================================================
   File name: xapp_pdb.c    Author: rktorza  Date: 26/02/07

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xapp_pdb.h"
#include "xtv1_037.h"
#include "xtt_833.h"



//I-  SKEVT A FUNCTION

/*===========================================================================================
  \Description: Get the synopsis data on a certain event.
  \Parameters: 
      \- event_ref : A reference for the desire event (in parameter) 
      \- info : The requested data  (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise */
XSTATUS PDMTool_GetSynopsisFromDB( _in_  PDM_EVENT_IDENTIFIER	event_ref,
								   _out_ AUXILIARY_INFO			*info,
								   _out_ STATUS_REASON_TYPE		*reason)
{
	XSTATUS status = PDM_GetAuxiliaryDataFromDB(E_SKEVT_A_DATA_TYPE_SYNOPSIS,
												event_ref,
                                                info,
                                                reason);
	return status;
}
/*===========================================================================*/


/*===========================================================================================
\Description: Get the marketting data on a certain event.
  \Parameters: 
      \- event_ref : A reference for the desire event (in parameter) 
      \- info : The requested data  (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise */

XSTATUS PDMTool_GetMarketingMsgFromDB( _in_  PDM_EVENT_IDENTIFIER	event_ref,
									   _out_ AUXILIARY_INFO			*info,
									   _out_ STATUS_REASON_TYPE		*reason)
{
	XSTATUS status = PDM_GetAuxiliaryDataFromDB(E_SKEVT_A_DATA_TYPE_MARKETING_MSG,
												event_ref,
                                                info,
                                                reason);
	return status;
}
/*===========================================================================*/


/*===========================================================================================
  \Description: Get the Series ID data on a certain event.
  \Parameters: 
      \- event_ref : A reference for the desire event (in parameter) 
      \- info : The requested data  (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise */

XSTATUS PDMTool_GetSeriesIDFromDB(	_in_  PDM_EVENT_IDENTIFIER	event_ref,
									_out_ AUXILIARY_INFO			*info,
									_out_ STATUS_REASON_TYPE		*reason	)
{
	XSTATUS status = PDM_GetAuxiliaryDataFromDB(E_SKEVT_A_DATA_TYPE_SERIES_ID,
												event_ref,
                                                info,
                                                reason);
	return status;
}
/*===========================================================================*/


/*===========================================================================================
 \Description: Get all auxilary on a certain event.
  \Parameters: 
      \- event_ref : A reference for the desire event (in parameter) 
      \- info : The requested data  (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise */

XSTATUS PDMTool_GetAllAuxliaryDataFromDB(	_in_  PDM_EVENT_IDENTIFIER	event_ref,
									_out_ AUXILIARY_INFO			*info,
									_out_ STATUS_REASON_TYPE		*reason	)
{
	XSTATUS status = PDM_GetAuxiliaryDataFromDB(E_SKEVT_A_DATA_TYPE_ALL,
												event_ref,
                                                info,
                                                reason);
	return status;
}
/*===========================================================================*/



//II- SEARCH BY PREFIX

/*===========================================================================*/
/*DESCRIPTION:																 */
/*This function perform a search without any filter, according to the	 */
/*prefix and the page size get												 */
/*===========================================================================*/
XSTATUS PDMServ_SearchByPrefix_WoFilter(	char * prefix, 
                                          	_out_ int					* handle,
											_out_ STATUS_REASON_TYPE	*reason)
{
	SEARCH_FILTER		filters;
		
	filters.sub_genre_mask	= 0xFFFFFFFF;
	filters.genre_mask		= 0xFF;	
	filters.what_to_compare = GENERAL_FILTER_NONE;
	filters.general_filters = GENERAL_FILTER_NONE;

	
	XSTATUS status = PDM_BeginSearchByAtoZ(		prefix, 
												filters,
												11,
												handle,
												reason);
	return status; 
} 
/*===========================================================================*/

/*===========================================================================
	DESCRIPTION:																
	This function perform a search with a specific filter, and specific prefix
	and page size = 11;
===========================================================================*/
XSTATUS PDMServ_SearchByPrefix_WithFilter(	const char * prefix, 
                                          	_in_ SEARCH_FILTER			filters,
											_out_ int					* handle,
											_out_ STATUS_REASON_TYPE	*reason)
{
	
	XSTATUS status;
	
	status = PDM_BeginSearchByAtoZ(		prefix, 
										filters,
										11,
										handle,
										reason);

	return status; 
} 
/*===========================================================================*/


//III- SEARCH BY TIME

/*===========================================================================*/
PUBFUNC XSTATUS PDMServ_BeginSearchByTime(_in_  SEARCH_FILTER	filters,
									  _in_  unsigned long		search_depth,
									  _in_	XBOOL				only_future,			
									  _in_  unsigned char		page_size,
									  _out_ int					*handle,
									  _out_ STATUS_REASON_TYPE	*reason)
{
	return PDM_BeginSearchByTime(	filters,
									search_depth,
									only_future,
									page_size,
									handle,
									reason);
}
/*!<
  \Description: Start a search by time for the SBO.
  \Parameters: 
      \- filters : A set of filters that use in this search (in parameter) 
      \- search_depth : Determine the time period that this search will cover (in parameter) 
      \- page_size : Determine the page size for this search (in parameter) 
      \- handle : The Search handle (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
\*===========================================================================*/



//IV- SEARCH BY TITLE

/*===========================================================================*/
PUBFUNC XSTATUS PDMServ_BeginSearchByTitle(_in_  const char			*title, 
									   _in_  unsigned short			channel_group_id,
									   _in_  PDM_EVENT_IDENTIFIER	event_ref,
									   _in_  SEARCH_FILTER			filters,
									   _in_  unsigned char			page_size,
									   _out_ int					*handle,
									   _out_ STATUS_REASON_TYPE		*reason)
{
	return PDM_BeginSearchByTitle(	title,
									channel_group_id,
									event_ref,
									filters,
									page_size,
									handle,
                                    reason);
}
/*!<
  \Description: Expanded a collapse record from a prefix search.
  \Parameters: 
      \- title : Filter all events that have a different title (in parameter) 
      \- channel_group_id : Filter all events that are in a different channel 
								group id (in parameter)
      \- filters : A set of filters that use in this search (in parameter) 
      \- page_size : Determine the page size for this search (in parameter) 
      \- handle : The Search handle (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
\*===========================================================================*/



//V- JUMP TO PREFIX

/*===========================================================================*/
/*DESCRIPTION:																 */
/*This function perform a Jump To Letter without any filter, according to the	 */
/*prefix and the page size set 												 */
/*===========================================================================*/
XSTATUS PDMTool_JumpToPrefix_WoFilter(	_in_	char				* prefix,
										_in_	XBOOL				from_exact_prefix,	
										_in_	unsigned char		page_size,
                                        _out_	int					* handle,
										_out_	STATUS_REASON_TYPE	*reason	)
{
	SEARCH_FILTER		filters;
		
	filters.sub_genre_mask	= 0xFFFFFFFF;
	filters.genre_mask		= 0xFF;	
	filters.what_to_compare = GENERAL_FILTER_NONE;
	filters.general_filters = GENERAL_FILTER_NONE;

	
	XSTATUS status = PDM_BeginJumpToPrefixSearch(	prefix, 
													filters,
													from_exact_prefix, 
													page_size,
													handle,
													reason);
	return status; 
} 
/*===========================================================================*/


/*===========================================================================
	DESCRIPTION:																
	This function perform a jump to prefix according to the prefix and 
	the page size when the filters set are also filtered.
===========================================================================*/
XSTATUS PDMTool_JumpToPrefix_WithFilter(	_in_ char					* prefix, 
											_in_	XBOOL				from_exact_prefix,	
                                          	_in_ SEARCH_FILTER			filters,
											_in_  unsigned char			page_size,
											_out_ int					* handle,
											_out_ STATUS_REASON_TYPE	*reason)
{
	
	XSTATUS status;
	
	status = PDM_BeginJumpToPrefixSearch(	prefix, 
											filters,
											from_exact_prefix,
											page_size,
											handle,
											reason);

	return status; 
} 
/*===========================================================================*/



/*==========================================================================*/
/*PUBFUNC XBOOL PDMServ_IsScheduleDepthAvailable(_in_ int depth)

{
	return PDM_IsScheduleDepthAvailable(depth);
}*/
/*!<
  \Description: Check if all the schedule depth available in the DB.
  \Parameters: 
      \- depth : The necessary schedule depth in hours (in parameter) 
  \Returns: XTRUE if the schedule depth available in the DB, otherwise XFALSE
\*===========================================================================


/*===========================================================================*/
PUBFUNC XSTATUS PDMServ_GetCurrentPage(_in_  int				handle, 
								   _out_ SEARCH_RESULT_PAGE	*epg_page,
								   _out_ STATUS_REASON_TYPE	*reason)
{
	XSTATUS result = PDM_GetCurrentPage(	handle, epg_page, reason);
	return result;
}
/*!<
  \Description: Get one page of data from the cursor current place
  \Parameters: 
      \- handle : The Search handle (in parameter) 
      \- epg_page : One page of data (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS PDMServ_GetNextRecord(_in_  int						handle, 
								  _out_ SEARCH_RESULT_RECORD	*record,
								  _out_ STATUS_REASON_TYPE		*reason)
{
	return PDM_GetNextRecord(	handle, record, reason);
}
/*!<
  \Description: Get one record from the secondary cursor current place and 
					increase the secondary cursor position by one
  \Note 1: If the secondary cursor position progress to the next page the function will 
			increase the cursor position as well
  \Note 2: if there is no next record the function will return XSTATUS_OK but
			with error status STATUS_NO_MORE_DATA, and the secondary cursor will not increase.
  \Parameters: 
      \- handle : The Search handle (in parameter) 
      \- record : A data record (one line of data) (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS PDMServ_GetPreviousRecord(_in_  int						handle, 
									  _out_ SEARCH_RESULT_RECORD	*record,
									  _out_ STATUS_REASON_TYPE		*reason)
{
	return PDM_GetPreviousRecord(	handle, record, reason);
}
/*!<
  \Description: Get one record from the secondary cursor current place and 
					decrease the secondary cursor position by one
  \Note 1: If the secondary cursor position progress to the previous page the function will 
			decrease the cursor position as well
  \Note 2: if there is no revious record the function will return XSTATUS_OK but
			with error status STATUS_NO_MORE_DATA, and the secondary cursor will not decrease.
  \Parameters: 
      \- handle : The Search handle (in parameter) 
      \- record : A data record (one line of data) (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS PDMServ_PrefixGetPosition(_in_  int					handle, 
									  _out_ PAGE_POSITION		*position,
									  _out_ STATUS_REASON_TYPE	*reason)
{
	return PDM_PrefixGetPosition(	handle, position, reason);
}
/*!<
  \Description: Gets whether the cursor is at the first page, last page, 
					middle page, or in that there is only one page.
  \Parameters: 
      \- handle : The Search handle (in parameter) 
      \- position : The page position relative the whole data (out parameter)
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS PDMServ_PrefixFirstPage(_in_  int					handle,
								    _out_ STATUS_REASON_TYPE	*reason)
{
	return PDM_PrefixFirstPage(	handle, reason);
}
/*!<
  \Description: Set the cursor to the results first page.
  \Parameters: 
      \- handle : The Search handle (in parameter)
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS PDMServ_PrefixLastPage(_in_  int				handle,
								   _out_ STATUS_REASON_TYPE	*reason)
{
	return PDM_PrefixLastPage(	handle, reason);
}
/*!<
  \Description: Set the cursor to the results last page.
  \Parameters: 
      \- handle : The Search handle (in parameter)
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS PDMServ_PrefixNextPage(_in_  int				handle,
								   _out_ STATUS_REASON_TYPE	*reason)
{
	return PDM_PrefixNextPage(	handle,	reason);
}
/*!<
  \Description: Set the cursor to the results next page.
  \Parameters: 
      \- handle : The Search handle (in parameter)
      \- status : The error status that describe the error reason (out parameter)
  \Returns: XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
  \Note: if there is no next page this function will return XSTATUS_ERROR 
			with error status STATUS_NO_MORE_DATA.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS PDMServ_PrefixPreviousPage(_in_  int				handle,
									   _out_ STATUS_REASON_TYPE	*reason)
{
	return PDM_PrefixPreviousPage(	handle, reason);
}
/*!<
  \Description: Set the cursor to the results previous page.
  \Parameters: 
      \- handle : The Search handle (in parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
  \Note: if there is no previous page this function will return XSTATUS_ERROR 
			with error status STATUS_NO_MORE_DATA.
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS PDMServ_EndSearch(_in_ int handle)
{
	return PDM_EndSearch(handle);
}
/*!<
  \Description: Stop the search, and free this handle.
  \Parameters: 
      \- handle : The Search handle (in parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS PDMServ_EndAllSearches(void)
{
	return PDM_EndAllSearches();
}
/*!<
  \Description: Stop all current searches, and free their handles.
  \Parameters: None
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
\*===========================================================================*/
