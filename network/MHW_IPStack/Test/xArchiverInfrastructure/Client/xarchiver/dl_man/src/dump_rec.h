typedef struct _E_XCATALOG_DUMP {         /**********************************************************************************************/

    XULONG PROGRAM_ID ;     /* ER  | XULONG | program unique identifier produced by DB. */
    XUCHAR LOCATOR_EVENT_DATA[sizeof(XLOCATOR_EVENT)];
    XCDATA LOCATOR_EVENT;      /* ERW | XCDATA  | the event locator (max size = sizeof(XLOCATOR_EVENT)) */
    XULONG START_TIME;     /* ER  | XULONG | scheduled start time of program (seconds in UTC). */
    XLONG DURATION;       /* ER  | XLONG  | scheduled duration of program (milliseconds). */

#ifdef RECORD_EXTENSIONS
	E_XCATALOG_PROP_START_TIME_EXTENSION,		/* ??? | XULONG | */
	E_XCATALOG_PROP_END_TIME_EXTENSION,			/* ??? | XULONG | */
#endif

    XULONG RECORD_TIME;        /* ER  | XULONG | the accurate time when program started (seconds in UTC). */
    XLONG DURATION_REAL;      /* ER  | XLONG  | the accurate duration, how long program lasted (milliseconds). */
    XLONG EIT_START_OFFSET ;  /* ER  | XLONG  | the accurate event record start file offset (milliseconds). */
    XLONG EIT_END_OFFSET ;    /* ER  | XLONG  | the accurate event record end file offset (milliseconds). */

    XULONG LOCAL_START_TIME;   /* ER  | XULONG | assumed start time of program (seconds in local time).                                      */
    XULONG LOCAL_RECORD_TIME;  /* ER  | XULONG | the accurate time when program started (seconds in local time).                         */

    XULONG EVENT_STATUS;       /* ER  | XULONG | event's status - record, recording, partial etc... (see XEVENT_STATUS enum). */
    XULONG RECORD_REASON;      /* ERW | XULONG | reasons for record success/failure or partial (see XRECORD_REASON enum). */

    XULONG PRIORITY;       /* ERW | XULONG | the program priority */
    XULONG BOOKING_CLIENT_ID;  /* ER  | XULONG | id of the client that booked the event. */
    XULONG CLIENT_BITS;        /* ERW | XUSHORT| client private bits. */

    XULONG PROGRAM_SIZE_KB;    /* ERW | XULONG | size program occupies in disk in KBytes */
    XULONG DISK_QUOTA_ID;      /* ERW | XULONG | id of the program disk quota */

    XBOOL COPY;           /* ERW | XBOOL  | is program to be copied or not */
    XULONG COPY_INDEX;     /* ERW | XUCHAR | index in list of events to be copied. */
    XBOOL COPIED;         /* ERW | XBOOL  | was program copied or not */

    XBOOL VIEWED;         /* ERW | XBOOL  | was program viewed or not */
    XBOOL KEEP;           /* ERW | XBOOL  | is program kept or not */
    XBOOL TAPING_ALLOWED;     /* ERW | XBOOL  | is program allowed to be taped */
    XBOOL CA_VIEWED;      /* ERW | XBOOL  | is ppv program viewed (i.e. charged) */
    XBOOL SCHEDULE_CHANGED;   /* ERW | XBOOL  | was program schedule changed */
    XBOOL CANCELLED;  /* ERW | XBOOL  | was program cancelled by the viewer */
    XBOOL PLAYING;   /* ER | XBOOL  | Whether program is currently playing */
    XBOOL DISAPPEARED;                /*  |  XBOOL |  Program dissappeared (SEMS message)*/

    XBOOL STRATEGY_RECORD;    /* ERW | XBOOL  | whether event is set for recording. */
    XBOOL STRATEGY_REMIND;    /* ERW | XBOOL  | whether a reminder is set for the event. */
    XBOOL STRATEGY_LINK;      /* ERW | XBOOL  | whether event is set for linking (using EIT link mechanism). */
    XBOOL STRATEGY_RESUME;    /* ERW | XBOOL  |whether already recorded event which did not end is set for resuming.                          */

    XUCHAR EVENT_NAME[MW_MAX_EVENT_NAME];     /* ERW | XSTRING| program's name (max size = MW_MAX_EVENT_NAME). */
    XUCHAR EVENT_DESCR_DATA[MW_MAX_EVENT_SYNOPSIS];
    XCDATA EVENT_DESCR;    /* ERW | XCDATA  | program's synopsis (max size = MW_MAX_EVENT_SYNOPSIS). */
    XULONG LOGICAL_CHANNEL;    /* ERW | XULONG | logical channel number. */
    XUCHAR CHANNEL_NAME[MW_MAX_EVENT_NAME] ;      /* ERW | XSTRING| channel's name (max size = MW_MAX_EVENT_NAME). */
    XULONG SHOW_ITEM;      /* ERW | XULONG | whether to show item or not */
    XUCHAR INFO_NAME[MW_MAX_EVENT_SYNOPSIS];      /* ERW | XUCHAR*| visual information (max size = MW_MAX_EVENT_SYNOPSIS). */
    XULONG LAST_POSITION;      /* ER  | XULONG | position in which last play stopped (miili-seconds). */

    XBOOL IS_EVENT_TRACKED;       /* ERW  | XBOOL | is event tracked (e.g. a child event) */
    XBOOL CONFLICT_INFO_AVAILABLE;    /* ERW  | XBOOL | is the conflict info available (e.g. duration) */

    XBOOL PROP_IPPV;           /* ER  | XBOOL  | is program IPPV */
    XBOOL PROP_OPPV;           /* ERW | XBOOL  | is program OPPV */
    XUCHAR CA_SERV_DATA_DATA[XCA_SERV_DATA_MAX_LEN];
    XCDATA CA_SERV_DATA;       /* ERW | XCDATA  | rental data (set by Verifier) (Max size=XCA_SERV_DATA_MAX_LEN). */
    XULONG CA_SERV_DATA_LENGTH;    /* ERW | XUSHORT| rental data string length */
    XULONG RENTAL_PERIOD;      /* ERW | XULONG | rental period - how much time PPV can be played (seconds of XTIME). */
    XULONG EXPIRATION_TIME;    /* ERW | XULONG | expiration date - when should the content be deleted (seconds of XTIME). */
    XUCHAR PURCHASE_PACKETS_DATA[MW_MAX_PURCHASE_DATA_SIZE];
    XCDATA PURCHASE_PACKETS;   /* ERW | XCDATA  | Purchase packets  for this event (max size = MW_MAX_PURCHASE_DATA_SIZE) */
    XBOOL PURCHASE_PACKET_VALID;      /* ERW | XBOOL  | whether PIPs are valid */
    XBOOL MULTI_PART; /* ERW | XBOOL  | whether program is a multi part IPPV event */

    XBOOL TEMP;           /* ERW | XBOOL  | is program temporary */
    XBOOL MANUAL_RECORD;      /* ER  | XBOOL  | is program a manual record program. */
    XULONG MANUAL_RECORD_FREQUENCY;/* ER  | XUSHORT| frequency when to set the next manual record showing */
    XBOOL REVIEW_BUFFER;      /* ER  | XBOOL  | is program a review buffer program */
    XBOOL SAVE_FROM_RB;       /* ER  | XBOOL  | is program a review buffer program which is set for save. */
    XBOOL CONFLICT_MARKED_DELETE; /* ERW | XBOOL  | was program marked to be deleted in the conflict screen. */
    XBOOL CONFLICT_MARKED_HIDDEN; /* ERW | XBOOL  | was program marked to be hidden in the conflict screen. */
    XBOOL SCHEDULE_INFO_AVAILABLE;/* ERW | XBOOL  | does program have information. */
    XBOOL SERVICE_INFO_AVAILABLE; /* ERW | XBOOL  |   service info for the event is available already (used by XSEMS module) */
    XULONG ADDED_AS_LINKED;    /*  | XUCHAR |  */
    XULONG LINK_ID;                /*  | XULONG |  */
    /*E_XCATALOG_PROP_REASON_TEXT, */
    XBOOL STRATEGY_SERIES;    /* ERW | XBOOL  |Whether event is set for linking (using new series mechanism).                                 */
    XBOOL PARENTAL_LOCK;      /* ERW | XBOOL  | events is subject to parental lock mechanism. */
    XBOOL RADIO_SERVICE;      /* ERW | XBOOL  | events is on a radio channel, currently managed by the EPG and only for MR recordings. */

    XULONG STREAM_ENCODING_TYPE; /* ERW | XUCHAR | one of the XSTREAM_ENCODING_TYPE values. */
    XULONG STREAM_DEFINITION_TYPE;  /* ERW | XUCHAR | one of the XSTREAM_DEFINITION_TYPE values. */
#if 0
#define XCATALOG_CONFIG_USE_BITMASK_PROPS /* use bitmasks instead of boolean properties */
#ifdef XCATALOG_CONFIG_USE_BITMASK_PROPS
    E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY;
    E_XCATALOG_PROP_BOOKING_STRATEGY_TEMPORARY;
    E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY;
#endif
#endif


	/* project-specific properties */

/*#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS*/
#if 1
	/* Sky+ specific properties */
    XULONG RATING;         /* ERW | XUSHORT|Program's parental rating.                                                   */
    XULONG GENRE;          /* ERW | XUCHAR |Program's genre.                                                                         */
    XULONG SUBGENRE;       /* ERW | XUCHAR |Program's sub genre.                                                         */
#if 0
    XUCHAR VIDEO_PLUS_CODE[??];    /* ERW | XSTRING|                                                                                         */
    XUCHAR SPECIAL_MSG[??];        /* ERW | XSTRING| */
#endif
/*    XULONG OWNING_CMS;  */   /* ERW | XCHAR  |                                                                                         */
    XULONG SERIES_ID;      /* ERW | XULONG |Id of series which this event is part of.                                                */

    XBOOL PARENT_EVENT_VALID; /* ERW | XBOOL  |Parent event id is valid                                                                       */
    XULONG PARENT_CHANNEL_KEY; /* ERW | XUSHORT| channel key of parent event                                                                 */

    XULONG BUY_WIN_START;      /* ERW | XULONG | buying window start time. */
    XULONG BUY_WIN_END;        /* ERW | XULONG | buying window end time. */
    XULONG WIN_PRICE;      /* ERW | XULONG | event price. */

    XULONG FECM_ID;        /* ERW | XUSHORT|Key to FECM (CA).                                                            */
    XULONG FLAGS;          /* ERW | XULONG|event flags that come from the schedule information.                          */
    XULONG CA_FLAGS;       /* ERW | XUCHAR|event CA related flags that come from the schedule information.               */

/*#elif defined(XTVSER_CONFIG_PROJECT_DIRECTV)*/
#elif 0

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

    E_XCATALOG_PROP_CATEGORIES,     /* ERW |  XCDATA | categories for this event (max data size = MW_MAX_CATEGORY_DATA)*/
    E_XCATALOG_PROP_CREDIT_NAMES,       /* ERW | XCDATA  | credit Name System entries for this event (max size=MW_MAX_NAME_CREDIT_DATA) */
    E_XCATALOG_PROP_PRIVATE_DATA,       /* ERW | XCDATA  | private data (max size = MW_MAX_EVENT_SYNOPSIS)*/
	E_XCATALOG_PROP_PRIVATE_DATA_LEN,	/* ERW | XULONG | private data  length. */

#endif
} E_XCATALOG_DUMP;

void DLM_DumpRecord( XCATHANDLE     cat_handle,XPROGHANDLE prog_handle, E_XCATALOG_DUMP *dump);
void DLM_BuildRecord( XCATHANDLE   cat_handle,XPROGHANDLE *prog_handle, E_XCATALOG_DUMP *dump, char *contentname);
