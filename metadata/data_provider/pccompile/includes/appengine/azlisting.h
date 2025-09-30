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
*  Task/Module Name    :  SI Event module for A-Z Listing                     *
*  File Name           :  AZListing.h                                         *
*  Author              :  Raghu G                                             *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with A-Z feature listing          *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*                                                                             *
******************************************************************************/

#ifndef _AZLISTING_INCLUDED_
#define _AZLISTING_INCLUDED_
#include "apicdb.h"

#define MAX_NUM_SEARCH_CHARACTERS   (2)

#define SEARCH_TYPE_AZ              (0x00)

typedef enum
	{
		SEARCH_TABLE_TYPE_BAT = 0,
		SEARCH_TABLE_TYPE_FAVOURITES = 1
	}SEARCH_TABLE_TYPE;


/* AZ Event Filter */
typedef struct
    _SEARCH_FILTER
    {
        ULONG      event_start_time;
        ULONG      window_duration;
        ULONG      window_filter_mask;
        USHORT    window_number_of_events;
        USHORT    *search_string;
        USHORT    no_of_chars;
        UBYTE       event_genre_condition;
        UBYTE       epg_info_bit;
        USHORT     event_genre;
        UBYTE		genre_mask;
        UBYTE        search_type;
        SEARCH_TABLE_TYPE   table_type;
        USHORT        user_id;
        UBYTE           event_content;
        UBYTE           event_rating;
        USHORT        search_combo;
        SORTFIELD    sort_field;
        USHORT        search_end_time;
        NDS_TIME     search_time;
        DVB_SERVICE_FILTER  dvb_service_filter;
    }SEARCH_FILTER;

/* This is used when building the all program AZ Event list */
#define	IGNORE_EVENTGENRE_IGNORE_SUBGENRE			(0)

/* This is used when building the Event genre AZ Event list */
#define CHECK_EVENTGENRE_IGNORE_SUBGENRE			(1)

/* This is used when filtering the Event genre AZ Event list by subgenre */
#define CHECK_EVENTGENRE_CHECK_SUBGENRE				(2)

/* Callback method used to notify the application when the event search
 * is succesful */
typedef void
    (*eventSearchCallback)(_in_ UBYTE search_status);

#ifdef FEATURE_AZ_SEARCH
/*************************************************************************/
/* Function:	 ENGAPIAZListingStartSearch     				         */
/*																		 */
/* Description:  Starts the AZ event search listing				         */
/* Returns:																 */
/*				STATUS 				 			     					 */
/*																		 */
/* Parameters:															 */
/*              _in_ SEARCH_FILTER* az_event_filter                      */
/*************************************************************************/
STATUS
    ENGAPIAZListingStartSearch(_in_ AZ_LIST_SEARCH_CRITERIA* search_criteria);

/*************************************************************************/
/* Function:	 ENGAPIAZListingRegisterHandler				             */
/*																		 */
/* Description:                                                          */
/*              This API registers the application with the Engine in    */
/*              order to recieve the callback when the event search is   */
/*              ready. After which the application can use               */
/*              ENGAPIAZListingGetAZEventInfo to fetch the event         */
/*              information.                                             */
/* Returns:																 */
/*				STATUS 				 			     					 */
/*																		 */
/* Parameters:															 */
/*              _in_ eventSearchCallback handler                         */
/*************************************************************************/
STATUS
    ENGAPIAZListingRegisterHandler(_in_ eventSearchCallback handler);

/*************************************************************************/
/* Function:	 ENGAPIAZListingGetEventInfo    				         */
/*																		 */
/* Description:  This API gives the required event information to the    */
/*               application based on passed information by the          */
/*               application. The event returned is a part of the        */
/*               searched list and based on the navigation direction as  */
/*               well as the number of events to be moved up/down. This  */
/*               API can be called multiple times by application before  */
/*               actually closing the search.                            */
/* Returns:																 */
/*				STATUS 				 			     					 */
/*																		 */
/* Parameters:	_in_ BOOLEAN is_collapsed_event             			 */
/*              _in_ AZ_NAVIGATION_DIRECTION navigation_direction,       */
/*		        _in_ UBYTE number_of_events_to_skip,                     */
/*		        _in_out_ SEARCHED_EVENT_TYPE *event_type,                */
/*		        _in_out_ LOCATOR *locator                                */
/*************************************************************************/

STATUS
    ENGAPIAZListingGetEventInfo(_in_ AZ_NAVIGATION_DIRECTION navigation_direction,
                                _in_ UBYTE number_of_events_to_skip,
                                _out_ SEARCHED_EVENT_TYPE *event_type,
                                _in_out_ LOCATOR *locator, _in_ LOCATOR *collapsed_evt_loc);

/*************************************************************************/
/* Function:	 ENGAPIAZListingGetEventInfoAtIndex    				     */
/*																		 */
/* Description:  This API gives the required event information to the    */
/*               application based on passed information by the          */
/*               application at the given index.                         */
/* Returns:																 */
/*				STATUS 				 			     					 */
/*																		 */
/* Parameters:      _in_ USHORT index,                                   */
/*                  _in_ BOOLEAN is_collapsed_event,                     */
/*			        _in_out_ SEARCHED_EVENT_TYPE *event_type,            */
/*			        _in_out_ LOCATOR *locator                            */
/*			        _in_ BOOLEAN restore_index                           */
/*************************************************************************/
STATUS
    ENGAPIAZListingGetEventInfoAtIndex(_in_ AZ_NAVIGATION_DIRECTION navigation_direction,
                                       _in_ UBYTE number_of_events_to_skip,
                                       _out_ SEARCHED_EVENT_TYPE *event_type,
                                       _in_out_ LOCATOR *locator, _in_ LOCATOR *collapsed_evt_loc);

/*************************************************************************/
/* Function:	 ENGAPIAZListingGetNumNormalEvents    				     */
/*																		 */
/* Description:                                                          */
/*              This API gives the count of specific type of events in a */
/*              specific search list. If the type of event specified is  */
/*              MAIN_COLLAPSED_EVENT, the CORE returns the number of     */
/*              COLLAPSED_EVENT in the current MAIN_COLLAPSED_EVENT      */
/* Returns:																 */
/*				STATUS 				 			     					 */
/*																		 */
/* Parameters:															 */
/*              _out_ USHORT* number_of_events                           */
/*************************************************************************/
STATUS
    ENGAPIAZListingGetNumNormalEvents(_out_ USHORT* number_of_events);

/*************************************************************************/
/* Function:	 ENGAPIAZListingStopSearch    	    			         */
/*																		 */
/* Description:  This API closes the search and the list is no longer    */
/*               used to retrieve the data.                              */
/* Returns:																 */
/*				STATUS 				 			     					 */
/*																		 */
/* Parameters:	None													 */
/*************************************************************************/

STATUS
    ENGAPIAZListingStopSearch(void);

/*************************************************************************/
/* Function:	 ENGAPIAZListingGetNumCollapsedEvents    			     */
/*																		 */
/* Description:  This API returns the number of collapsed events for the */
/*               given main event                                        */
/* Returns:																 */
/*				STATUS 				 			     					 */
/*																		 */
/* Parameters:	None													 */
/*************************************************************************/
STATUS
    ENGAPIAZListingGetNumCollapsedEvents(_in_ LOCATOR* locator,
                                         _out_ USHORT* number_of_events);

/*************************************************************************/
/* Function:	 ENGAPIAZListingGetEventIndexFromList                    */
/*																		 */
/* Description:  Returns the index of the evetn match with the jump		 */
/*                 string    					                         */
/* Returns:																 */
/*				 STATUS OK if success    		     					 */
/*																		 */
/* Parameters:															 */
/*              _in_ UBYTE* jump_string,                                 */
/*              _out_ ULONG* event_index                                 */
/*************************************************************************/
STATUS
    ENGAPIAZListingGetEventIndexFromList(_in_ UBYTE* jump_string,
                                         _out_ ULONG* event_index);

/*************************************************************************/
/* Function:	 AZLISTING_Handler    				                     */
/*																		 */
/* Description:  Registers the callback method for notifications of      */
/*				 AZ event search events                                  */
/* Returns:																 */
/*				 STATUS OK if success    		     					 */
/*																		 */
/* Parameters:															 */
/*              _in_ ULONG  event,                                       */
/*              _in_ void *payload                                       */
/*************************************************************************/

STATUS
    AZLISTING_Handler(_in_ ULONG  event,_in_ void *payload);

#endif /* FEATURE_AZ_SEARCH */

#endif
