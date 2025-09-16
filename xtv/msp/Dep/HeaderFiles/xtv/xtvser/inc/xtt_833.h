/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


#ifndef PDM_XQSEARCH_API_H
#define PDM_XQSEARCH_API_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvtypes.h"	/* common XTV types */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_NUMBER_OF_CHILD_EVENTS	32
#define MIN_SEARCH_RESULT_PAGE_SIZE	1
#define MAX_SEARCH_RESULT_PAGE_SIZE	11
#define MAX_SCHEDULE_DEPTH			180		/**< Schedule Depth is 7.5 days */
#define MAX_SIMULTANEOUS_HANDLES	2

#define MAX_TITLE_SIZE				41		/**< (MAX_DVB_TEXT+1) */
#define MAX_SYNOPSIS_SIZE			257		/**< (MAX_TEXT_NAME+1) */
#define MAX_MARKETING_MSG_SIZE		257
#define MAX_SERVICE_NAME			41		/**< (MAX_DVB_TEXT+1) */
#define MAX_PREFIX_SIZE				10		/**< 10 */

/* Sub genre masks */
#define PDM_SUB_GENRE_NONE				0xFFFFFFFF
#define PDM_SUB_GENRE_SPECIALIST		0xFFFFFFFF
#define PDM_SUB_GENRE_KIDS				0xFFFFFFFF
#define PDM_SUB_GENRE_ENTERTAINMENT		0x00708BFF
#define PDM_SUB_GENRE_LIFESTYLE			0x078F7400
#define PDM_SUB_GENRE_MUSIC				0xFFFFFFFF
#define PDM_SUB_GENRE_DOCUMENTARIES 	0x00A3FE7C
#define PDM_SUB_GENRE_NEWS				0x005C0183
#define PDM_SUB_GENRE_MOVIES 			0xFFFFFFFF
#define PDM_SUB_GENRE_SPORTS 			0xFFFFFFFF

/* The General Filter composed  from the next filters: PPV, adult channel, and new show flag */
typedef unsigned char	GENERAL_FILTER; 

#define	GENERAL_FILTER_NONE				0x0		/*00000000*/
#define	GENERAL_FILTER_PPV				0x1		/*00000001*/
#define	GENERAL_FILTER_ADULT_CHANNEL	0x2		/*00000010*/
#define	GENERAL_FILTER_NEW_SHOW			0x4		/*00000100*/
#define	GENERAL_FILTER_EVENT_FLAG		0x8		/*00001000*/

#define	GENERAL_FILTER_MARK_FLAG(flags, mark_what)	(flags |= mark_what)
#define	GENERAL_FILTER_UNMARK_FLAG(flags, del_what)	(flags &= ~del_what) 

#define	GENERAL_FILTER_IS_PPV(check_on)				((check_on)	& GENERAL_FILTER_PPV)
#define	GENERAL_FILTER_IS_ADULT_CHANNEL(check_on)	((check_on)	& GENERAL_FILTER_ADULT_CHANNEL)
#define	GENERAL_FILTER_IS_NEW_SHOW(check_on)		((check_on)	& GENERAL_FILTER_NEW_SHOW)
#define	GENERAL_FILTER_IS_EVENT_FLAG(check_on)		((check_on)	& GENERAL_FILTER_EVENT_FLAG)

#define SEARCH_RESULT_RECORD_CONSTRUCTOR(object)	{memset(&object, 0, sizeof(SEARCH_RESULT_RECORD));}
#define SEARCH_RESULT_PAGE_CONSTRUCTOR(object)		{memset(&object, 0, sizeof(SEARCH_RESULT_PAGE));}
#define AUXILIARY_INFO_CONSTRUCTOR(object)			{memset(&object, 0, sizeof(AUXILIARY_INFO));}

typedef struct _PDM_EVENT_IDENTIFIER 
{
	unsigned short service_key;			/**< The service key */
	unsigned short event_id;			/**< The event type */
	unsigned short start_date;			/**< The event start date in mjd */
} PDM_EVENT_IDENTIFIER;
 
typedef struct _SEARCH_FILTER
{
	unsigned long	sub_genre_mask;		/**< The sub-genre presented in 32bit bit-mask (0-31 5bit long) */
	unsigned char 	genre_mask;			/**< The genre presented in 8bit bit-mask (0-7 3bit long) */
	GENERAL_FILTER	what_to_compare;	/**< Set as 1 the bits to compare */
	GENERAL_FILTER	general_filters;	/**< PPV, adult channel, new show flag, event skest */
} SEARCH_FILTER;

typedef struct _SEARCH_RESULT_RECORD
{
	PDM_EVENT_IDENTIFIER	event;					/**< The event reference */
	unsigned short			logical_channel;		/**< The service logical channel */
	unsigned short			channel_group_id;		/**< The channel group id - from the SKEVT-A carousel */
	unsigned short			service_type;			/**< The service type */
	char					*channel_name;			/**< The channel name - max size MAX_SERVICE_NAME */	
	char					*title;					/**< The event title - max size MAX_TITLE_SIZE */
	XBOOL					is_group;				/**< Determine if the result is a group of events or a single event */
	unsigned short			size_of_group;			/**< The number of events in the group (relevant only for groups) */

	unsigned long			start_time;				/**< Number of seconds from Jan 1 1970 */
	unsigned char			parental_rating;		/**< The event parental rating */
	unsigned char 			genre;					/**< The 3 MSB bits for genre and the 5 LSB bits for sub genre */
	unsigned char			ca_flags;
	unsigned short			fecm_bundle_id;
	unsigned long			duration;				/**< Event duration in seconds */
	
	unsigned long 			flags;					/**< The event flags as received form OpenTV */
	unsigned long			buying_window_start;	/**< The buying window duration before the event starts */
	unsigned long			buying_window_end;		/**< The buying window duration after the event starts */
} SEARCH_RESULT_RECORD;

typedef struct _SEARCH_RESULT_PAGE
{	
	int						size;								/**< Number of available results */
	SEARCH_RESULT_RECORD	data[MAX_SEARCH_RESULT_PAGE_SIZE];	/**< The results */
} SEARCH_RESULT_PAGE;

typedef struct _AUXILIARY_INFO
{
	char			*synopsis;		/**< The synopsis  - max size MAX_SYNOPSIS_SIZE*/
	char			*special_msg;	/**< The special message  - max size MAX_MARKETING_MSG_SIZE*/
	unsigned short 	series_id;		/**< The series id */
} AUXILIARY_INFO;

typedef enum _SKEVT_A_DATA_TYPE
{
    E_SKEVT_A_DATA_TYPE_SYNOPSIS,
    E_SKEVT_A_DATA_TYPE_MARKETING_MSG,
    E_SKEVT_A_DATA_TYPE_SERIES_ID,
	E_SKEVT_A_DATA_TYPE_ALL
} SKEVT_A_DATA_TYPE;

typedef struct _CHILD_EVENT_RECORD
{
	PDM_EVENT_IDENTIFIER	event;					/**< The event reference */
	unsigned short			logical_channel;		/**< The service logical channel */
	unsigned short			tracking_id;
	unsigned short			fecm_bundle_id;

	unsigned char			parental_rating;		/**< The event parental rating */
	unsigned char 			genre;					/**< The 3 MSB bits for genre and the 5 LSB bits for sub genre */
	unsigned char			ca_flags;

	unsigned long			start_time;				/**< Number of seconds from Jan 1 1970 */
	unsigned long			duration;				/**< Event duration in seconds */
	unsigned long 			flags;					/**< The event flags as received form OpenTV */
	unsigned long			buying_window_start;	/**< The buying window duration before the event starts */
	unsigned long			buying_window_end;		/**< The buying window duration after the event starts */

	char					*channel_name;			/**< The channel name - max size MAX_SERVICE_NAME */	
	char					*title;					/**< The event title - max size MAX_TITLE_SIZE */
} CHILD_EVENT_RECORD;

typedef struct _CHILD_EVENTS_LIST
{	
	int					size;									/**< Number of available results */
	CHILD_EVENT_RECORD	events[MAX_NUMBER_OF_CHILD_EVENTS];		/**< The results */
} CHILD_EVENTS_LIST;

typedef enum _PAGE_POSITION
{
    E_PAGE_POSITION_FIRST_PAGE = 0,
    E_PAGE_POSITION_MIDDLE_PAGE,
    E_PAGE_POSITION_LAST_PAGE,
	E_PAGE_POSITION_SINGLE_PAGE
} PAGE_POSITION;

typedef enum _STATUS_REASON_TYPE
{
    E_STATUS_REASON_TYPE_OK = 0,			/**< The function succeeded as expected */
    E_STATUS_REASON_TYPE_ERROR,				/**< The function failed - unknown reason */
	E_STATUS_REASON_TYPE_BAD_PARAMETER,		/**< The function failed due to a parameter error */
	E_STATUS_REASON_TYPE_DB_NOT_AVAILABLE,	/**< The database is not available - database wait for recovery */
	E_STATUS_REASON_TYPE_DISK_FAIL,			/**< The database disk image is malformed */
	E_STATUS_REASON_TYPE_NO_MEM,			/**< There is not enough memory to complete the requested search */
	E_STATUS_REASON_TYPE_BUSY,				/**< The database file is locked */
	E_STATUS_REASON_TYPE_DATA_NOT_FOUND,	/**< There is no results for the specific search */
	E_STATUS_REASON_TYPE_NO_MORE_DATA,		/**< There are no more results */
	E_STATUS_REASON_TYPE_OUT_OF_HANDLES,	/**< There is no move available handles for a new search */
	E_STATUS_REASON_TYPE_CLOSE_MATCH		/**< The function succeeded but there is no results with the exact prefix */
} STATUS_REASON_TYPE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Get a SKEVT-A data on a certain event.
    @param[in] type The type of data to fetch
    @param[in] event_ref A reference for the desire event
    @param[out] info The requested data
    @param[out] reason The error status that describe the error reason
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS PDM_GetAuxiliaryDataFromDB(_in_  SKEVT_A_DATA_TYPE		type,
										   _in_  PDM_EVENT_IDENTIFIER	event_ref,
										   _out_ AUXILIARY_INFO			*info,
										   _out_ STATUS_REASON_TYPE		*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get a list of all the child events of a certain parent event.
    @param[in] parent_ref A reference for the parent event
    @param[out] event_list The list of child events.
    @param[out] reason The error status that describe the error reason
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS PDM_GetChildEventsList(_in_  PDM_EVENT_IDENTIFIER	parent_ref,
									   _out_ CHILD_EVENTS_LIST		*event_list,
									   _out_ STATUS_REASON_TYPE		*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Check if all the schedule depth available in the DB.
    @param[in] depth The necessary schedule depth in hours 
    @return XTRUE if the schedule depth available in the DB, otherwise XFALSE
*/
PUBFUNC XBOOL PDM_IsScheduleDepthAvailable(_in_ int depth); 
/*===========================================================================*/

/*===========================================================================*/
/** @brief Start a search by prefix (A to Z).
    @param[in] prefix Filter all events that their title starts with a different prefix
    @param[in] filters A set of filters that use in this search
    @param[in] page_size Determine the page size for this search
    @param[out] handle The Search handle 
    @param[out] reason The error status that describe the error reason
    @return XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
*/
PUBFUNC XSTATUS PDM_BeginSearchByAtoZ(_in_  const char			*prefix, 
									  _in_  SEARCH_FILTER		filters,
									  _in_  unsigned char		page_size,
									  _out_ int					*handle,
									  _out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Start a search by prefix (A to Z) without prefix filtering (jump to prefix instead).
    @param[in] first_prefix start from events that their title starts with that prefix
    @param[in] filters A set of filters that use in this search
    @param[in] from_exact_prefix XTRUE to request that some events will be with the exact prefix. 
    @param[in] page_size Determine the page size for this search
    @param[out] handle The Search handle 
    @param[out] reason The error status that describe the error reason
    @return XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
*/
PUBFUNC XSTATUS PDM_BeginJumpToPrefixSearch(_in_  const char		 *first_prefix, 
										    _in_  SEARCH_FILTER		 filters,
											_in_  XBOOL				 from_exact_prefix,	
											_in_  unsigned char		 page_size,
											_out_ int				 *handle,
											_out_ STATUS_REASON_TYPE *reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Expanded a collapse record from a prefix search.
    @param[in] title Filter all events that have a different title
    @param[in] channel_group_id Filter all events that are in a different channel group id
    @param[in] event_ref Use in NVOD reference case
    @param[in] filters A set of filters that use in this search
    @param[in] page_size Determine the page size for this search
    @param[out] handle The Search handle
    @param[out] reason The error status that describe the error reason
    @return XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
*/
PUBFUNC XSTATUS PDM_BeginSearchByTitle(_in_  const char			*title, 
									   _in_  unsigned short		channel_group_id,
									   _in_  PDM_EVENT_IDENTIFIER event_ref,
									   _in_  SEARCH_FILTER		filters,
									   _in_  unsigned char		page_size,
									   _out_ int				*handle,
									   _out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Start a search by time for the SBO.
    @param[in] filters A set of filters that use in this search
    @param[in] search_depth Determine the time period that this search will cover
    @param[in] only_future XTRUE to filter out present events 
    @param[in] page_size Determine the page size for this search
    @param[out] handle The Search handle
    @param[out] reason The error status that describe the error reason
    @return XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
*/
PUBFUNC XSTATUS PDM_BeginSearchByTime(_in_  SEARCH_FILTER		filters,
									  _in_  unsigned long		search_depth,
									  _in_  XBOOL				only_future,
									  _in_  unsigned char		page_size,
									  _out_ int					*handle,
									  _out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get one page of data from the cursor current place.
    @param[in] handle The Search handle
    @param[out] epg_page One page of data 
    @param[out] reason The error status that describe the error reason 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS PDM_GetCurrentPage(_in_  int				handle, 
								   _out_ SEARCH_RESULT_PAGE	*epg_page,
								   _out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get the number of results for a certain search.
    @param[in] handle The Search handle
    @param[out] num_results The number of results 
    @param[out] reason The error status that describe the error reason 
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise

	@note This function support only NVOD searches (PDM_BeginSearchByTitle)
*/
PUBFUNC XSTATUS PDM_GetNumberOfResults(_in_  int				handle, 
									   _out_ int				*num_results,
									   _out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get one record from the secondary cursor current place and 
					increase the secondary cursor position by one
	@Note 1: If the secondary cursor position progress to the next page the function will 
			increase the cursor position as well
	@Note 2: if there is no next record the function will return XSTATUS_OK but
			with error status STATUS_NO_MORE_DATA, and the secondary cursor will not increase.
    @param[in] handle The Search handle
    @param[out] record A data record (one line of data)
    @param[out] reason The error status that describe the error reason
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS PDM_GetNextRecord(_in_  int						handle, 
								  _out_ SEARCH_RESULT_RECORD	*record,
								  _out_ STATUS_REASON_TYPE		*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get one record from the secondary cursor current place and 
					decrease the secondary cursor position by one
    @Note 1: If the secondary cursor position progress to the previous page the function will 
			decrease the cursor position as well
    @Note 2: if there is no revious record the function will return XSTATUS_OK but
			with error status STATUS_NO_MORE_DATA, and the secondary cursor will not decrease.
    @param[in] handle The Search handle
    @param[out] record A data record (one line of data)
    @param[out] reason The error status that describe the error reason
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise
*/
PUBFUNC XSTATUS PDM_GetPreviousRecord(_in_  int						handle, 
									  _out_ SEARCH_RESULT_RECORD	*record,
									  _out_ STATUS_REASON_TYPE		*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets whether the cursor is at the first page, last page, 
					middle page, or in that there is only one page.
    @param[in] handle The Search handle
    @param[out] position The page position relative the whole data
    @param[out] reason The error status that describe the error reason
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS PDM_PrefixGetPosition(_in_  int					handle, 
									  _out_ PAGE_POSITION		*position,
									  _out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set the cursor to the results first page.
    @param[in] handle The Search handle
    @param[out] reason The error status that describe the error reason
    @return XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
*/
PUBFUNC XSTATUS PDM_PrefixFirstPage(_in_  int					handle,
								    _out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set the cursor to the results last page.
    @param[in] handle The Search handle
    @param[out] reason The error status that describe the error reason
    @return XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
*/
PUBFUNC XSTATUS PDM_PrefixLastPage(_in_  int				handle,
								   _out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set the cursor to the results next page.
    @param[in] handle The Search handle 
    @param[out] reason The error status that describe the error reason
    @return XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
    @Note: if there is no next page this function will return XSTATUS_ERROR 
			with error status STATUS_NO_MORE_DATA.
*/
PUBFUNC XSTATUS PDM_PrefixNextPage(_in_  int				handle,
								   _out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set the cursor to the results previous page.
    @param[in] handle The Search handle
    @param[out] reason The error status that describe the error reason
    @return XSTATUS_OK on success.
			XSTATUS_ASYNCHRONOUS if the query estimated time is too long. 
			XSTATUS_ERROR on error.
    @Note: if there is no previous page this function will return XSTATUS_ERROR 
			with error status STATUS_NO_MORE_DATA.
*/
PUBFUNC XSTATUS PDM_PrefixPreviousPage(_in_  int				handle,
									   _out_ STATUS_REASON_TYPE	*reason);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Stop the search, and free this handle.
    @param[in] handle The Search handle
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS PDM_EndSearch(_in_ int handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Stop all current searches, and free their handles.
    @return XSTATUS_OK if ok, XSTATUS_ERROR otherwise 
*/
PUBFUNC XSTATUS PDM_EndAllSearches(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief preform a certen action (for exampel rebuild DB)
    @param[in] action_code The action code
    @return the return value is depend on the requested action.
			by default the return value will be 0
*/
PUBFUNC int PDM_HiddenAction(_in_ int action_code); 
/*===========================================================================*/


#endif /* PDM_XQSEARCH_API_H */

