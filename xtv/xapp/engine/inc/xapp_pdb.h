/*****************************************************************************\
 Copyright (C) 2003  : NDS Ltd.

 P R O P R I E T A R Y        C O N F I D E N T I A L

 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published, adapted
 or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
 \Purpose:  interface for PDB Services

 PDB is responsible for:
 - 7.5 day of SKEVT-A caching
 - The SKEVT-M search capabilities (replacing the SKEST broadcast tables)
 - Search Queries: Set of queries that enable the EPG to search for events by prefix and by time.
      MEI Queries
	 -------------
 . Collapsed_Search()
 . Expanded_Search()
 . SBO_By_Time()
 . SBO_A_Z()
 . pVOD Search or Not pVOD Search
 -> Filter and Sort queries
 -> Cursor tests and queries

 - Providing the PDML an interface to populate the logical tables 
 (MEI, AEI, Sub-Table information, Service Information).
 - Extended Information Queries:
	AEI Queries
   --------------
 . Get_Synopsis()
 . Get_SpecialID()
 . Get_SpecialMessage()

 - Purge of AEI and MEI Database Tables


 Don't Forger\t
 ----------------
 - Disk Failure tests
 - Empty queries


 xtt833.h queries

 ===========================================================================
version: 0.1
\*****************************************************************************/

/************************************************************************/
/* File Name: PDBToolServices.h                                        */
/*                                                                      */
/* Description: bridge													*/
/*                                                                      */
/* Author: Rachel Ktorza	                                       */
/*                                                                      */
/* Date: 22/Februar/2006                                                */
/*                                                                      */
/************************************************************************/

//#ifndef H_CTLGTOOSERVICES_
//#define H_CTLGTOOSERVICES_

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
//#include "types.h"
#include "xtt_833.h"
//#include "tv_core.h"

/* project include files */

#define MAX_PREFIX_SIZE 30

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */



/*===========================================================================================*/
/*XSTATUS XAPP_PDB_GetSynopsisFromDB( _in_  PDM_EVENT_IDENTIFIER	event_ref,
								   _out_ AUXILIARY_INFO			*info,
								   _out_ STATUS_REASON_TYPE		*reason);*/
/*!<
  \Description: Get the synopsis data on a certain event.
  \Parameters: 
      \- event_ref : A reference for the desire event (in parameter) 
      \- info : The requested data  (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
===========================================================================*/

/*===========================================================================================*/
/*XSTATUS XAPP_PDB_GetMarketingMsgFromDB( _in_  PDM_EVENT_IDENTIFIER	event_ref,
									   _out_ AUXILIARY_INFO			*info,
									   _out_ STATUS_REASON_TYPE		*reason);*/
/*!<
  \Description: Get the marketting data on a certain event.
  \Parameters: 
      \- event_ref : A reference for the desire event (in parameter) 
      \- info : The requested data  (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
===========================================================================*/


/*===========================================================================================*/
/*XSTATUS XAPP_PDB_GetSeriesIDFromDB(	_in_  PDM_EVENT_IDENTIFIER	event_ref,
									_out_ AUXILIARY_INFO			*info,
									_out_ STATUS_REASON_TYPE		*reason);*/
/*!<
  \Description: Get the Series ID data on a certain event.
  \Parameters: 
      \- event_ref : A reference for the desire event (in parameter) 
      \- info : The requested data  (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
===========================================================================*/


/*===========================================================================================*/
/*XSTATUS XAPP_PDB_GetAllAuxliaryDataFromDB(	_in_  PDM_EVENT_IDENTIFIER	event_ref,
									_out_ AUXILIARY_INFO			*info,
									_out_ STATUS_REASON_TYPE		*reason);
*/
/*!<
  \Description: Get all auxilary on a certain event.
  \Parameters: 
      \- event_ref : A reference for the desire event (in parameter) 
      \- info : The requested data  (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
===========================================================================*/


/*===========================================================================*/
/*DESCRIPTION:																 */
/*This function perform a Jump To Letter without any filter, according to the	 */
/*prefix and the page size set 												 */
/*===========================================================================*/
/*XSTATUS XAPP_PDB_JumpToPrefix_WoFilter(	_in_	char				* prefix,
										_in_	XBOOL				from_exact_prefix,	
										_in_	unsigned char		page_size,
                                        _out_	int					* handle,
										_out_	STATUS_REASON_TYPE	*reason	);*/

/*===========================================================================*/


/*===========================================================================
	DESCRIPTION:																
	This function perform a jump to prefix according to the prefix and 
	the page size when the filters set are also filtered.
===========================================================================*/
/*XSTATUS XAPP_PDB_JumpToPrefix_WithFilter(	_in_ char					* prefix, 
											_in_	XBOOL				from_exact_prefix,	
                                          	_in_ SEARCH_FILTER			filters,
											_in_  unsigned char			page_size,
											_out_ int					* handle,
											_out_ STATUS_REASON_TYPE	*reason);*/
/*===========================================================================*/




/*===========================================================================*/
/*XSTATUS XAPP_PDB_SearchByPrefix_WithFilter(	const char * prefix, 
                                          	_in_ SEARCH_FILTER			filters,
											_out_ int					* handle,
											_out_ STATUS_REASON_TYPE	*reason);*/
/*!<
  \Description: Start a search by prefix (A to Z).
  \Parameters: 
      \- prefix : Filter all events that their title starts with a different prefix (in parameter) 
      \- filters : A set of filters that use in this search (in parameter) 
      \- page_size : Determine the page size for this search (in parameter) 
      \- handle : The Search handle (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
===========================================================================*/

XSTATUS XAPP_PDB_SearchByPrefix_WoFilter(	char						* prefix	/* \XRPC SIZECONST(50) */,
                                          	_out_ int					* handle	/* \XRPC OUT */,
											_out_ STATUS_REASON_TYPE	*reason		/* \XRPC OUT */);



/*===========================================================================*/
/*PUBFUNC XSTATUS XAPP_PDB_BeginSearchByTime(_in_  SEARCH_FILTER	filters,
									  _in_  unsigned long		search_depth,
									  _in_	XBOOL				only_future,			
									  _in_  unsigned char		page_size,
									  _out_ int					*handle,
									  _out_ STATUS_REASON_TYPE	*reason);*/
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
===========================================================================*/	

/*===========================================================================*/
/*PUBFUNC XSTATUS XAPP_PDB_BeginSearchByTitle(_in_  const char			*title, 
									   _in_  unsigned short			channel_group_id,
									   _in_  PDM_EVENT_IDENTIFIER	event_ref,
									   _in_  SEARCH_FILTER			filters,
									   _in_  unsigned char			page_size,
									   _out_ int					*handle,
									   _out_ STATUS_REASON_TYPE		*reason);*/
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
===========================================================================*/


/*===========================================================================*/
/*PUBFUNC XBOOL XAPP_PDB_IsScheduleDepthAvailable(_in_ int depth); */
/*!<
  \Description: Check if all the schedule depth available in the DB.
  \Parameters: 
      \- depth : The necessary schedule depth in hours (in parameter) 
  \Returns: XTRUE if the schedule depth available in the DB, otherwise XFALSE
===========================================================================*/




/*===========================================================================*/
PUBFUNC XSTATUS XAPP_PDB_GetCurrentPage(_in_  int					handle, 
										_out_ SEARCH_RESULT_PAGE	*epg_page	/* \XRPC OUT SIZECONST(20)*/,
										_out_ STATUS_REASON_TYPE	*reason		/* \XRPC OUT */);
/*!<
  \Description: Get one page of data from the cursor current place
  \Parameters: 
      \- handle : The Search handle (in parameter) 
      \- epg_page : One page of data (out parameter) 
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise
===========================================================================*/

/*===========================================================================*/
/*PUBFUNC XSTATUS XAPP_PDB_GetNextRecord(_in_  int						handle, 
								  _out_ SEARCH_RESULT_RECORD	*record,
								  _out_ STATUS_REASON_TYPE		*reason);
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
===========================================================================*/

/*===========================================================================*/
/*PUBFUNC XSTATUS XAPP_PDB_GetPreviousRecord(_in_  int						handle, 
									  _out_ SEARCH_RESULT_RECORD	*record,
									  _out_ STATUS_REASON_TYPE		*reason);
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
===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XAPP_PDB_PrefixGetPosition(_in_  int			handle, 
									  _out_ PAGE_POSITION		*position	/* \XRPC OUT */,
									  _out_ STATUS_REASON_TYPE	*reason		/* \XRPC OUT */);
/*!<
  \Description: Gets whether the cursor is at the first page, last page, 
					middle page, or in that there is only one page.
  \Parameters: 
      \- handle : The Search handle (in parameter) 
      \- position : The page position relative the whole data (out parameter)
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XAPP_PDB_PrefixFirstPage(_in_  int					handle,
										 _out_ STATUS_REASON_TYPE	*reason		/* \XRPC OUT */);
/*!<
  \Description: Set the cursor to the results first page.
  \Parameters: 
      \- handle : The Search handle (in parameter)
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
===========================================================================*/

/*===========================================================================*/
/*PUBFUNC XSTATUS XAPP_PDB_PrefixLastPage(	_in_  int					handle,
											_out_ STATUS_REASON_TYPE	*reason);
/*!<
  \Description: Set the cursor to the results last page.
  \Parameters: 
      \- handle : The Search handle (in parameter)
      \- status : The error status that describe the error reason (out parameter) 
  \Returns: XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XAPP_PDB_PrefixNextPage(_in_  int					handle,
										_out_ STATUS_REASON_TYPE	*reason		/* \XRPC OUT */);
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
===========================================================================*/

/*===========================================================================*/
/*PUBFUNC XSTATUS XAPP_PDB_PrefixPreviousPage(_in_  int				handle,
									   _out_ STATUS_REASON_TYPE	*reason);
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
===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XAPP_PDB_EndSearch(_in_ int handle);
/*!<
  \Description: Stop the search, and free this handle.
  \Parameters: 
      \- handle : The Search handle (in parameter) 
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
===========================================================================*/

/*===========================================================================*/
/*PUBFUNC XSTATUS XAPP_PDB_EndAllSearches(void);*/
/*!<
  \Description: Stop all current searches, and free their handles.
  \Parameters: None
  \Returns: XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
===========================================================================*/

