/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XTV catalog properties definitions

  ===========================================================================
  VSS file:    $Workfile: X37_Prop.h $    $Revision: 47 $
  VSS last change:    $Author: Dkharito $    $Date: 6/09/04 6:05p $    $Modtime: 6/08/04 12:41p $

\*****************************************************************************/


#ifndef _X37_PROP_H_
#define _X37_PROP_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _E_XCATALOG_PROP {			/**********************************************************************************************/

	E_XCATALOG_PROP_PROGRAM_ID = 0,		/* ER  | XULONG | program unique identifier produced by DB. */
	E_XCATALOG_PROP_LOCATOR_EVENT,		/* ERW | XDATA  | the event locator (max size = sizeof(XLOCATOR_EVENT)) */
	E_XCATALOG_PROP_START_TIME,		/* ER  | XULONG | scheduled start time of program (seconds in UTC). */
	E_XCATALOG_PROP_DURATION,		/* ER  | XLONG  | scheduled duration of program (milliseconds). */

#ifdef RECORD_EXTENSIONS
	E_XCATALOG_PROP_START_TIME_EXTENSION,		/* ??? | XULONG | */
	E_XCATALOG_PROP_END_TIME_EXTENSION,			/* ??? | XULONG | */
#endif

	E_XCATALOG_PROP_RECORD_TIME,		/* ER  | XULONG | the accurate time when program started (seconds in UTC). */
	E_XCATALOG_PROP_DURATION_REAL,		/* ER  | XLONG  | the accurate duration, how long program lasted (milliseconds). */
	E_XCATALOG_PROP_EIT_START_OFFSET ,	/* ER  | XLONG  | the accurate event record start file offset (milliseconds). */
	E_XCATALOG_PROP_EIT_END_OFFSET ,	/* ER  | XLONG  | the accurate event record end file offset (milliseconds). */

	E_XCATALOG_PROP_LOCAL_START_TIME, 	/* ER  | XULONG | assumed start time of program (seconds in local time).			 						  */
	E_XCATALOG_PROP_LOCAL_RECORD_TIME,	/* ER  | XULONG | the accurate time when program started (seconds in local time).						  */

	E_XCATALOG_PROP_EVENT_STATUS,		/* ER  | XULONG | event's status - record, recording, partial etc... (see XEVENT_STATUS enum). */
	E_XCATALOG_PROP_RECORD_REASON,		/* ERW | XULONG | reasons for record success/failure or partial (see XRECORD_REASON enum). */

	E_XCATALOG_PROP_PRIORITY,		/* ERW | XULONG | the program priority */
	E_XCATALOG_PROP_BOOKING_CLIENT_ID,	/* ER  | XULONG | id of the client that booked the event. */
	E_XCATALOG_PROP_CLIENT_BITS,		/* ERW | XUSHORT| client private bits. */

	E_XCATALOG_PROP_PROGRAM_SIZE_KB,	/* ERW | XULONG | size program occupies in disk in KBytes */
	E_XCATALOG_PROP_DISK_QUOTA_ID,		/* ERW | XULONG | id of the program disk quota */

	E_XCATALOG_PROP_COPY,			/* ERW | XBOOL	| is program to be copied or not */
	E_XCATALOG_PROP_COPY_INDEX,		/* ERW | XUCHAR | index in list of events to be copied. */
	E_XCATALOG_PROP_COPIED,			/* ERW | XBOOL	| was program copied or not */

	E_XCATALOG_PROP_VIEWED,			/* ERW | XBOOL	| was program viewed or not */
	E_XCATALOG_PROP_KEEP,			/* ERW | XBOOL  | is program kept or not */
	E_XCATALOG_PROP_TAPING_ALLOWED,		/* ERW | XBOOL  | is program allowed to be taped */
	E_XCATALOG_PROP_CA_VIEWED,		/* ERW | XBOOL  | is ppv program viewed (i.e. charged) */
	E_XCATALOG_PROP_SCHEDULE_CHANGED,	/* ERW | XBOOL  | was program schedule changed */
	E_XCATALOG_PROP_CANCELLED,	/* ERW | XBOOL  | was program cancelled by the viewer */
	E_XCATALOG_PROP_PLAYING,	/* ER | XBOOL  | Whether program is currently playing */
	E_XCATALOG_PROP_DISAPPEARED,				/*	|  XBOOL |	Program dissappeared (SEMS message)*/

	E_XCATALOG_PROP_STRATEGY_RECORD,	/* ERW | XBOOL  | whether event is set for recording. */
	E_XCATALOG_PROP_STRATEGY_REMIND,	/* ERW | XBOOL  | whether a reminder is set for the event. */
	E_XCATALOG_PROP_STRATEGY_LINK,		/* ERW | XBOOL  | whether event is set for linking (using EIT link mechanism). */
	E_XCATALOG_PROP_STRATEGY_RESUME,	/* ERW | XBOOL  |whether already recorded event which did not end is set for resuming.							*/

	E_XCATALOG_PROP_EVENT_NAME,		/* ERW | XSTRING| program's name (max size = MW_MAX_EVENT_NAME). */
	E_XCATALOG_PROP_EXT_EVENT_DESCR,	/* ERW | XDATA  | program's synopsis (max size = MW_MAX_EVENT_SYNOPSIS). */
	E_XCATALOG_PROP_LOGICAL_CHANNEL, 	/* ERW | XULONG | logical channel number. */
	E_XCATALOG_PROP_CHANNEL_NAME,		/* ERW | XSTRING| channel's name (max size = MW_MAX_EVENT_NAME). */
	E_XCATALOG_PROP_SHOW_ITEM,		/* ERW | XULONG | whether to show item or not */
	E_XCATALOG_PROP_INFO_NAME,		/* ERW | XUCHAR*| visual information (max size = MW_MAX_EVENT_SYNOPSIS). */
	E_XCATALOG_PROP_LAST_POSITION,		/* ER  | XULONG | position in which last play stopped (miili-seconds). */

    E_XCATALOG_PROP_IS_EVENT_TRACKED, 		/* ERW  | XBOOL	| is event tracked (e.g. a child event) */
	E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE, 	/* ERW  | XBOOL	| is the conflict info available (e.g. duration) */

	E_XCATALOG_PROP_IPPV,			/* ER  | XBOOL	| is program IPPV */
	E_XCATALOG_PROP_OPPV,			/* ERW | XBOOL	| is program OPPV */
	E_XCATALOG_PROP_CA_SERV_DATA,		/* ERW | XDATA  | rental data (set by Verifier) (Max size=XCA_SERV_DATA_MAX_LEN). */
	E_XCATALOG_PROP_CA_SERV_DATA_LENGTH,	/* ERW | XUSHORT| rental data string length */
	E_XCATALOG_PROP_RENTAL_PERIOD,		/* ERW | XULONG | rental period - how much time PPV can be played (seconds of XTIME). */
	E_XCATALOG_PROP_EXPIRATION_TIME,   	/* ERW | XULONG | expiration date - when should the content be deleted (seconds of XTIME). */
	E_XCATALOG_PROP_PURCHASE_PACKETS,	/* ERW | XDATA  | Purchase packets  for this event (max size = MW_MAX_PURCHASE_DATA_SIZE) */
	E_XCATALOG_PROP_PURCHASE_PACKET_VALID, 		/* ERW | XBOOL	| whether PIPs are valid */
	E_XCATALOG_PROP_MULTI_PART,	/* ERW | XBOOL  | whether program is a multi part IPPV event */

	E_XCATALOG_PROP_TEMP,			/* ERW | XBOOL	| is program temporary */
	E_XCATALOG_PROP_MANUAL_RECORD,		/* ER  | XBOOL	| is program a manual record program. */
	E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY,/* ER  | XUSHORT| frequency when to set the next manual record showing */
	E_XCATALOG_PROP_REVIEW_BUFFER,	 	/* ER  | XBOOL	| is program a review buffer program */
	E_XCATALOG_PROP_SAVE_FROM_RB,	 	/* ER  | XBOOL	| is program a review buffer program which is set for save. */
	E_XCATALOG_PROP_CONFLICT_MARKED_DELETE, /* ERW | XBOOL  | was program marked to be deleted in the conflict screen. */
	E_XCATALOG_PROP_CONFLICT_MARKED_HIDDEN, /* ERW | XBOOL  | was program marked to be hidden in the conflict screen. */
	E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE,/* ERW | XBOOL  | does program have information. */
	E_XCATALOG_PROP_SERVICE_INFO_AVAILABLE, /* ERW | XBOOL  |	service info for the event is available already (used by XSEMS module) */
	E_XCATALOG_PROP_ADDED_AS_LINKED,	/*	| XUCHAR |	*/
	E_XCATALOG_PROP_LINK_ID,				/*	| XULONG |	*/
	E_XCATALOG_PROP_REASON_TEXT,
	E_XCATALOG_PROP_STRATEGY_SERIES,	/* ERW | XBOOL  |Whether event is set for linking (using new series mechanism).									*/
	E_XCATALOG_PROP_PARENTAL_LOCK,		/* ERW | XBOOL  | events is subject to parental lock mechanism. */
	E_XCATALOG_PROP_RADIO_SERVICE,		/* ERW | XBOOL  | events is on a radio channel, currently managed by the EPG and only for MR recordings. */

    E_XCATALOG_PROP_STREAM_ENCODING_TYPE, /* ERW | XUCHAR | one of the XSTREAM_ENCODING_TYPE values. */
    E_XCATALOG_PROP_STREAM_DEFINITION_TYPE,  /* ERW | XUCHAR | one of the XSTREAM_DEFINITION_TYPE values. */

#define XCATALOG_CONFIG_USE_BITMASK_PROPS /* use bitmasks instead of boolean properties */
#ifdef XCATALOG_CONFIG_USE_BITMASK_PROPS
	E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY,
	E_XCATALOG_PROP_BOOKING_STRATEGY_TEMPORARY,
	E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY,
#endif


	/* project-specific properties */

#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS

	/* Sky+ specific properties */
	E_XCATALOG_PROP_RATING,			/* ERW | XUSHORT|Program's parental rating.                                                   */
	E_XCATALOG_PROP_GENRE,			/* ERW | XUCHAR |Program's genre.												   						  */
	E_XCATALOG_PROP_SUBGENRE,		/* ERW | XUCHAR |Program's sub genre.                                                         */

	E_XCATALOG_PROP_VIDEO_PLUS_CODE,	/* ERW | XSTRING|														   								  */
	E_XCATALOG_PROP_SPECIAL_MSG,		/* ERW | XSTRING|														  								  */
	E_XCATALOG_PROP_OWNING_CMS,		/* ERW | XCHAR  |	 																					  */

	E_XCATALOG_PROP_SERIES_ID,		/* ERW | XULONG |Id of series which this event is part of.												  */

	E_XCATALOG_PROP_PARENT_EVENT_VALID,	/* ERW | XBOOL  |Parent event id is valid																		*/
	E_XCATALOG_PROP_PARENT_CHANNEL_KEY,	/* ERW | XUSHORT| channel key of parent event																  */

	E_XCATALOG_PROP_BUY_WIN_START,		/* ERW | XULONG | buying window start time. */
	E_XCATALOG_PROP_BUY_WIN_END,		/* ERW | XULONG | buying window end time. */
	E_XCATALOG_PROP_WIN_PRICE,		/* ERW | XULONG | event price. */

	E_XCATALOG_PROP_FECM_ID,		/* ERW | XUSHORT|Key to FECM (CA).                                                            */
	E_XCATALOG_PROP_FLAGS,			/* ERW | XULONG|event flags that come from the schedule information.	                      */
	E_XCATALOG_PROP_CA_FLAGS,		/* ERW | XUCHAR|event CA related flags that come from the schedule information.  	          */

#elif defined(XTVSER_CONFIG_PROJECT_DIRECTV)

	/* DirecTv specific properties */

	E_XCATALOG_PROP_RATING,			/* ERW | XULONG | program's parental rating. */
	E_XCATALOG_PROP_INTERACTIVE_FLAGS,	/* ERW | XUSHORT | program's interactive flags. */
	E_XCATALOG_PROP_EPISODE_TITLE,		/* ERW | XSTRING| episode title (max size = MW_MAX_EVENT_NAME). */
	E_XCATALOG_PROP_CGMS,	/* ERW | XUCHAR | program's CGMS data. */

	E_XCATALOG_PROP_BUY_WIN_START,		/* ERW | XULONG | buying window start time. */
	E_XCATALOG_PROP_BUY_WIN_END,		/* ERW | XULONG | buying window end time. */
	E_XCATALOG_PROP_WIN_PRICE,		/* ERW | XULONG | event price. */

	E_XCATALOG_PROP_UCRID,			/* ERW | XULONG  | unique content identifier . */
	E_XCATALOG_PROP_SERIES_ID,      /* ERW | XSTRING| series id (max size = MW_MAX_SERIES_ID). */
	E_XCATALOG_PROP_SERIES_NAME,    /* ERW | XSTRING| series name (max size = MW_MAX_EVENT_NAME). */

	E_XCATALOG_PROP_PLANNER_FLAGS,    /* ERW | XULONG  | which planner to show in . */
	E_XCATALOG_PROP_PLANNER_VISIBILITY,  /* ERW | XULONG  | play planner visibility rules . */

	E_XCATALOG_PROP_SIGNUP_HANDLE_ID,    /* ERW | XULONG  | signup handle ID */
	E_XCATALOG_PROP_SIGNUP_HANDLE_ROW,    /* ERW | XULONG  | signup handle ID */


	E_XCATALOG_PROP_BOOKING_TYPE,    /* ERW | XULONG  | booking type . */


	E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD, /* ERW | XBOOL  | whether the event is a SW download event. */


	E_XCATALOG_PROP_CA_ENTITLED, 	/* ERW | XBOOL	| whether event is entitled according to CA rules */

	E_XCATALOG_PROP_CATEGORIES,		/* ERW |  XDATA	| categories for this event (max data size = MW_MAX_CATEGORY_DATA)*/
	E_XCATALOG_PROP_CREDIT_NAMES,		/* ERW | XDATA  | credit Name System entries for this event (max size=MW_MAX_NAME_CREDIT_DATA) */
	E_XCATALOG_PROP_PRIVATE_DATA,		/* ERW | XDATA  | private data (max size = MW_MAX_EVENT_SYNOPSIS)*/
	E_XCATALOG_PROP_PRIVATE_DATA_LEN,	/* ERW | XULONG | private data  length. */

#endif

	E_XCATALOG_PROP_LAST				/**********************************************************************************************/

} E_XCATALOG_PROP;

typedef int XCATALOG_PROP;/* it must include E_XCATALOG_PROP and E_XCATALOG_PROP_INTERNAL */

#endif /* _X37_PROP_H_ */

