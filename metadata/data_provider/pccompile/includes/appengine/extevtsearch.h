/******************************************************************************
*			Copyright (c) 2006		 : NDS - News Digital Systems			  *
*																			  *
*			 P R O P R I E T A R Y		 C O N F I D E N T I A L			  *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd. 	  *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*																			  *
*  Project Name 	   :  AppEngine 										  *
*  Task/Module Name    :  SI Event module for A-Z Listing					  *
*  File Name		   :  BoxOff.h											  *
*  Author			   :  Dipankar D										  *
*  Originated		   :													  *
*																			  *
*  Description		   :  Interface to deal with listing of Box 			  *
*						  Office Events 									  *
*																			  *
*******************************************************************************
*																			  *
*  Last Modification  (Ref. PVCS for Modification History)					  *
*  -------------------------------------------------------					  *
*																			  *
******************************************************************************/

#ifndef _EXTEVTSEARCH_INCLUDED_
#define _EXTEVTSEARCH_INCLUDED_

#define SEARCH_TYPE_NONE 		(0xFF)
#define SEARCH_TYPE_EPG_INFO	(0x01)
#define SEARCH_TYPE_EVENT_GENRE (0x02)

/* Enumerations for advance search status */
typedef enum _ADV_SEARCH_STATUS
{
    ADV_SEARCH_STATUS_SUCCESS = 0x00,
    ADV_SEARCH_STATUS_FAILURE = 0xFF
}ADV_SEARCH_STATUS;

typedef struct _PL_GENRE_SEARCH_COMPLETE
{
    CONTENT_LIST_REQ_STATUS request_status;
    USHORT request_handle;
} PL_GENRE_SEARCH_COMPLETE;

typedef struct 
    _SEARCH_ITEM_REF
    {
        DVB_EVENT_REF dvb_event_ref;
        ULONG		  event_start_time;
    }SEARCH_ITEM_REF;

/****************************************************************************************/
/* Function: EXTEVTSEARCH_InitGlobals														*/
/*																						*/
/* Description: Function To Initialize Unitialized global variables 									*/
/*			   																			*/
/* Returns: 																				*/
/*																						*/
/*Parameters: 																			*/
/*			 																			*/
/*****************************************************************************************/
void EXTEVTSEARCH_InitGlobals(void);

/*************************************************************************/
/* Function:	 EXTEVTSEARCH_Handler									 */
/*																		 */
/* Description:  Registers the callback method for notifications of 	 */
/*				 event search success									 */
/* Returns: 															 */
/*				 STATUS OK if success									 */
/*																		 */
/* Parameters:															 */
/*				_in_ ULONG	event,										 */
/*				_in_ void *payload										 */
/*************************************************************************/
STATUS 
	EXTEVTSEARCH_Handler(_in_ ULONG  event, _in_ void *payload);
   
/*************************************************************************/
/* Function:	ENGAPIExtEvtSearchStartSearch       					 */
/*																		 */
/* Description: Creates and cached the Box Office event list			 */
/* Returns: 															 */
/*				STATUS													 */
/*																		 */
/* Parameters:															 */
/*				_in_ SEARCH_FILTER *az_event_filter,					 */
/*************************************************************************/
STATUS 
	ENGAPIExtEvtSearchStartSearch(_in_ SEARCH_FILTER *az_event_filter, _in_ BOOLEAN is_update);

/*************************************************************************/
/* Function:	ENGAPIExtEvtSearchGetExtEvent          					 */
/*																		 */
/* Description: To get the Box Office event     						 */
/* Returns: 															 */
/*				STATUS													 */
/*																		 */
/* Parameters:															 */
/*				_out_ DVB_EVENT_LIST *evt_list							 */
/*************************************************************************/
STATUS 
	ENGAPIExtEvtSearchGetExtEvent(_in_ USHORT event_index, _out_ LOCATOR *locator);

/*************************************************************************/
/* Function:	ENGAPIExtEvtSearchGetExtEventListCacheSize				 */
/*																		 */
/* Description: To get the size of Box Office event list				 */
/* Returns: 															 */
/*				USHORT													 */
/*																		 */
/* Parameters:															 */
/*				void													 */
/*************************************************************************/
USHORT 
	ENGAPIExtEvtSearchGetExtEventListCacheSize(void);

/*************************************************************************/
/* Function:	ENGAPIExtEvtSearchDestoryExtEventListCache				 */
/*																		 */
/* Description: This API will reset the size of the cached event array	 */
/*				to 0(Zero)												 */
/* Returns: 															 */
/*				STATUS	--	Always returns OK							 */
/*																		 */
/* Parameters:															 */
/*				void													 */
/*************************************************************************/
STATUS 
	ENGAPIExtEvtSearchDestoryExtEventListCache(void);

/*************************************************************************/
/* Function:	ENGAPIExtEvtSearchStopSearch        					 */
/*																		 */
/* Description: This API will stop the search process by means of making */
/*				search type to invalid									 */
/* Returns: 															 */
/*				STATUS	--	Always returns OK							 */
/*																		 */
/* Parameters:															 */
/*				void													 */
/*************************************************************************/
STATUS 
	ENGAPIExtEvtSearchStopSearch(void);

/*************************************************************************/
/* Function:	ENGAPIExtEvtSearchEventSearchHandler					 */
/*																		 */
/* Description: 														 */
/*				This API registers the application with the Engine in	 */
/*				order to receive the callback when the event search is	 */
/*				successful. After which the application can get the 	 */
/*				event list												 */
/* Returns: 															 */
/*				STATUS													 */
/*																		 */
/* Parameters:															 */
/*				_in_ eventSearchCallback handler						 */
/*************************************************************************/
STATUS
	ENGAPIExtEvtSearchRegisterEventSearchHandler(_in_ eventSearchCallback handler);

/*************************************************************************/
/* Function:	ENGAPIExtEvtSearchHasMoreEventInQueue					 */
/*																		 */
/* Description: 														 */
/*				This API tells to application whether new events are     */
/*				there in the queue or not                                */
/* Returns: 															 */
/*				BOOLEAN													 */
/*																		 */
/* Parameters:															 */
/*				                                						 */
/*************************************************************************/
BOOLEAN 
	ENGAPIExtEvtSearchHasMoreEventInQueue(void);

/*************************************************************************/
/* Function:	ENGAPIExtEvtSearchGetEventInfo					 */
/*																		 */
/* Description: 														 */
/*				This API tells to application whether new events are     */
/*				there in the queue or not                                */
/* Returns: 															 */
/*				BOOLEAN													 */
/*																		 */
/* Parameters:															 */
/*				                                						 */
/*************************************************************************/
STATUS
    ENGAPIExtEvtSearchGetEventInfo(_in_ LOCATOR *loc, _out_ SCHEDULE_EVENT *sch_event_info);

#endif
    
