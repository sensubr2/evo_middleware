/*****************************************************************************\
 Copyright (C) 2003  : NDS Ltd.

 P R O P R I E T A R Y        C O N F I D E N T I A L

 The copyright of this document is vested in NDS Ltd. without whose prior
 written permission its contents must not be published,adapted
 or reproduced in any form or disclosed or issued to any third party.

 ===========================================================================
 \Purpose: XTT037 interface for XTV Services

 ===========================================================================
 VSS file:    $Workfile: xtv1_037.h $    $Revision: 88 $
 VSS last change:    $Author: Snovogro $    $Date: 18/07/04 12:26 $    $Modtime: 18/07/04 12:26 $

\*****************************************************************************/


#ifndef _XTV1_037_H_
#define _XTV1_037_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"
#include "tv_core.h"  /*  the middleware vendor provides tv_core.h to define the structures used for storing private data */
#include "x37_prop.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */

#define HOUR_PER_DAY    24
#define MIN_PER_HOUR    60
#define SEC_PER_MIN     60
#define MILI_PER_SEC    1000

#define MILI_PER_DAY (MILI_PER_SEC * SEC_PER_MIN * MIN_PER_HOUR * HOUR_PER_DAY)
#define MILI_PER_HOUR (MILI_PER_SEC * SEC_PER_MIN * MIN_PER_HOUR)
#define MILI_PER_MIN (MILI_PER_SEC * SEC_PER_MIN)

#define SEC_PER_DAY (SEC_PER_MIN * MIN_PER_HOUR * HOUR_PER_DAY)
#define SEC_PER_HOUR (SEC_PER_MIN * MIN_PER_HOUR)

#define BIT_PER_BYTE (8)
#define BYTE_PER_KILO_BYTE (1024)
#define KILO_BYTE_PER_MEGA (1024)

#define BYTE_PER_MEGA (BYTE_PER_KILO_BYTE * KILO_BYTE_PER_MEGA)
#define BIT_PER_KILO_BYTE (BIT_PER_BYTE * BYTE_PER_KILO_BYTE)
#define BIT_PER_MEGA (BIT_PER_BYTE * BYTE_PER_KILO_BYTE * KILO_BYTE_PER_MEGA)

#define KILO    1024
#define MEGA    KILO * KILO



/*****************************************************************************/
/* XTV modules numbers */

#define _RESERVED_MODULE_1        1
#define _RESERVED_MODULE_2        2
#define _DBOS_MODULE       3
#define _DBASE_MODULE      4
#define _XINFO_MODULE      5
#define _RESERVED_MODULE_3       6
#define _RESERVED_MODULE_4       7
#define _XSETUP_MODULE     13
#define _XCATALOG_MODULE   15
#define _XCONFLICT_MODULE  18
#define _XQUOTA_MODULE		26
#define _CACONVERT_MODULE	27
#define _XKEYWORDS_MODULE 31



/*****************************************************************************/
/* XSTATUS error types section */

#define XSTATUS_ALLOC_FAIL            2
#define XSTATUS_IO_FAIL               3
#define XSTATUS_DISK_FAIL             4
#define XSTATUS_SCHEMA_FAIL           5
#define XSTATUS_PROP_FAIL             6
#define XSTATUS_RECS_FAIL             7
#define XSTATUS_HANDLE_FAIL           8
#define XSTATUS_EVENT_FAIL            9
#define XSTATUS_SERVICE_FAIL          10
#define XSTATUS_NVOD_FAIL             11
#define XSTATUS_LINK_FAIL             12
#define XSTATUS_HANDLE_LIST_FAIL      13  /* db handles list */
#define XSTATUS_SIZE_VIOLATION        14
#define XSTATUS_MODE_VIOLATION        15
#define XSTATUS_SYNTAX_ERROR          16
#define XSTATUS_SKIP_POINT_ERROR      17
#define XSTATUS_NO_SUCH_PROG          18
#define XSTATUS_NO_NEXT_REC           19
#define XSTATUS_NULL_POINTER          20

#define XSTATUS_NO_DBASE              21
#define XSTATUS_NO_NEW_REC            22
#define XSTATUS_NO_MATCH              23
#define XSTATUS_NO_FILTER             24
#define XSTATUS_NO_HANDLE_RETURN      25
#define XSTATUS_NO_SKIP_POINT         26
#define XSTATUS_NOT_IN_CACHE          27
#define XSTATUS_CONNECTION_IS_USED    28 /*connection is currently used*/
#define XSTATUS_CONNECTION_ISNT_USED  29 /*connection is currently not used*/

#define XSTATUS_PROGRAM_EXIST         30 /*program already exist in catalog*/
#define XSTATUS_PROGRAM_CANNOT_PLAY   31 /*can't playback program*/
#define XSTATUS_CANT_DEL              32 /*can't delete program*/
#define XSTATUS_CANT_SET_PROP         33 /*property can't be set*/
#define XSTATUS_WAIT_STOP_RECORD      34 /*can't delete till it stop record*/
#define XSTATUS_WAIT_STOP_PLAY        35 /*can't delete till it stop record*/
#define XSTATUS_BIT_NOT_SWITCHED_ON   36  /* 'dirty bit' for db handles */
#define XSTATUS_XTV_NOT_ENTITLED      37 /*viewer is not entitled to use xtv services*/
#define XSTATUS_WAIT_STOP_CONVERSION  38 /*PECM conversion */

/* general types of errors */
#define XSTATUS_INVALID_PARAMS        41 /*invalid parameters*/
#define XSTATUS_INVALID_HANDLE        42 /*invalid handle*/
#define XSTATUS_CORRUPT_DATA          43
#define XSTATUS_EMPTY_FILE            44
#define XSTATUS_OVER_SIZE             45
#define XSTATUS_TASK_FAIL             46
#define XSTATUS_DOWN_SIZE		47

#define XSTATUS_NO_SUCH_INDEX         51 /*index is out of bounds*/
#define XSTATUS_NO_SEMAPHORE          52
#define XSTATUS_LIST_FULL             53
#define XSTATUS_EMPTY_LIST            54
#define XSTATUS_SENT_MSG_FAILED       55 /*failed sending message*/
#define XSTATUS_FILE_SYSTEM_FAILED    56

#define XSTATUS_TIME_NOT_AVAILABLE      61
#define XSTATUS_TUNE_INFO_NOT_AVAILABLE 62

#define XSTATUS_PROGRAM_CANT_PLAY   80
#define XSTATUS_PROGRAM_CANT_RECORD 81
#define XSTATUS_TIMEOUT_INVALID     82

#define XSTATUS_OUT_OF_RANGE		90
#define XSTATUS_BAD_CLIENT			91
#define XSTATUS_IS_OPENED			92
#define XSTATUS_IS_CLOSED			93
#define XSTATUS_UNSUPPORTED_STREAM_TYPE    94


/*****************************************************************************/
/* Module-specific error codes section */

/* XDB error codes */
#define DB_ERR_ALLOC_FAIL             X_ERR_CREATE(_DBASE_MODULE,XSTATUS_ALLOC_FAIL,"")
#define DB_ERR_HANDLE_FAIL            X_ERR_CREATE(_DBASE_MODULE,XSTATUS_HANDLE_FAIL,"")
#define DB_ERR_IO                     X_ERR_CREATE(_DBASE_MODULE,XSTATUS_IO_FAIL,"")
#define DB_ERR_NOT_ON_DISK            X_ERR_CREATE(_DBASE_MODULE,XSTATUS_DISK_FAIL,"")
#define DB_ERR_NO_SCHEMA              X_ERR_CREATE(_DBASE_MODULE,XSTATUS_SCHEMA_FAIL,"")
#define DB_ERR_NO_SUCH_PROP           X_ERR_CREATE(_DBASE_MODULE,XSTATUS_PROP_FAIL,"")
#define DB_ERR_NO_REC                 X_ERR_CREATE(_DBASE_MODULE,XSTATUS_RECS_FAIL,"")
#define DB_ERR_NO_NEXT_REC		      X_ERR_CREATE(_DBASE_MODULE,XSTATUS_NO_NEXT_REC,"")
#define DB_ERR_SIZE_ABUSE             X_ERR_CREATE(_DBASE_MODULE,XSTATUS_SIZE_VIOLATION,"")
#define DB_ERR_INVALID_HANDLE         X_ERR_CREATE(_DBASE_MODULE,XSTATUS_INVALID_HANDLE,"")
#define DB_ERR_BIT_NOT_SWITCHED       X_ERR_CREATE(_DBASE_MODULE,XSTATUS_BIT_NOT_SWITCHED_ON,"")
#define DB_ERR_SORT                   X_ERR_CREATE(_DBASE_MODULE,XSTATUS_SERVICE_FAIL,"")

#define DB_WARN_NO_DB                 X_WARN_CREATE(_DBASE_MODULE,XSTATUS_NO_DBASE,"")
#define DB_WARN_NO_NEW_REC            X_WARN_CREATE(_DBASE_MODULE,XSTATUS_NO_NEW_REC,"")
#define DB_WARN_NO_MATCH              X_WARN_CREATE(_DBASE_MODULE,XSTATUS_NO_MATCH,"")
#define DB_WARN_NO_HANDLE_RETURN      X_WARN_CREATE(_DBASE_MODULE,XSTATUS_NO_HANDLE_RETURN," ")
#define DB_WARN_CACHE                 X_WARN_CREATE(_DBASE_MODULE,XSTATUS_NOT_IN_CACHE,"")
#define DB_WARN_LIST_FAIL             X_WARN_CREATE(_DBASE_MODULE,XSTATUS_HANDLE_LIST_FAIL,"")

/* XINFO error codes */
#define XINFO_ERR_IO                  X_ERR_CREATE(_XINFO_MODULE,XSTATUS_IO_FAIL,"")
#define XINFO_ERR_SKIP_POINT          X_ERR_CREATE(_XINFO_MODULE,XSTATUS_SKIP_POINT_ERROR,"")
#define XINFO_ERR_NO_SUCH_PROG        X_ERR_CREATE(_XINFO_MODULE,XSTATUS_NO_SUCH_PROG,"")
#define XINFO_ERR_SCHEMA              X_ERR_CREATE(_XINFO_MODULE,XSTATUS_SCHEMA_FAIL,"")

#define XINFO_WARN_NO_MATCH           X_WARN_CREATE(_XINFO_MODULE,XSTATUS_NO_MATCH,"")
#define XINFO_WARN_NO_SKIP_POINT      X_WARN_CREATE(_XINFO_MODULE,XSTATUS_NO_SKIP_POINT,"")

/* XCATALOG error codes */
#define XCATALOG_ERR_INVALID_PARAMS        X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_INVALID_PARAMS,"") /* invalid parameters */
#define  XCATALOG_ERR_NULL_POINTER          X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_NULL_POINTER,"") /* null pointer given */
#define XCATALOG_ERR_DB_FULL               X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_LIST_FULL,"") /* XCATALOG DB is full */
#define XCATALOG_ERR_CANT_SET_PROP         X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_CANT_SET_PROP,"") /* property can not be set */
#define XCATALOG_ERR_PROP_UNINIT           X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_PROP_UNINIT,"") /* property not initialized */

#define XCATALOG_WARN_WAIT_STOP_RECORD      X_WARN_CREATE(_XCATALOG_MODULE,XSTATUS_WAIT_STOP_RECORD,"") /* need to wait for program stop record*/
#define XCATALOG_WARN_WAIT_STOP_PLAY        X_WARN_CREATE(_XCATALOG_MODULE,XSTATUS_WAIT_STOP_PLAY,"") /* need to wait for program stop play*/
#define XCATALOG_WARN_PROGRAM_ALREADY_EXIST X_WARN_CREATE(_XCATALOG_MODULE,XSTATUS_PROGRAM_EXIST,"")
#define XCATALOG_WARN_DIDNT_FIND_BY_ID        XINFO_WARN_NO_MATCH
#define XCATALOG_WARN_DIDNT_FIND_BY_REF			XINFO_WARN_NO_MATCH
#define XCATALOG_WARN_WAIT_STOP_CONVERSION	X_WARN_CREATE(_XCATALOG_MODULE,XSTATUS_WAIT_STOP_CONVERSION,"")/* need to wait for stop PECM conversion*/

/* XCONFLICT error codes */
#define XCONFLICT_WARN_INVALID_HANDLE  X_WARN_CREATE(_XCONFLICT_MODULE,XSTATUS_INVALID_HANDLE,"")

/* XSETUP error codes */
#define XSETUP_ERR_INVALID_PARAMS	X_ERR_CREATE(_XSETUP_MODULE,XSTATUS_INVALID_PARAMS,"")

/* XCLIENT error codes */
#define XCLIENT_ERR_OUT_OF_RANGE X_ERR_CREATE(_XCLIENT_MODULE,XSTATUS_OUT_OF_RANGE,"")
#define XCLIENT_ERR_LIST_FULL X_ERR_CREATE(_XCLIENT_MODULE,XSTATUS_LIST_FULL,"")
#define XCLIENT_ERR_BAD_CLIENT X_ERR_CREATE(_XCLIENT_MODULE,XSTATUS_BAD_CLIENT,"")
#define XCLIENT_ERR_NOT_FOUND X_ERR_CREATE(_XCLIENT_MODULE,XSTATUS_NO_MATCH,"")
#define XCLIENT_ERR_ALREADY_OPENED X_ERR_CREATE(_XCLIENT_MODULE, XSTATUS_IS_OPENED, "")
#define XCLIENT_ERR_IS_CLOSED X_ERR_CREATE(_XCLIENT_MODULE, XSTATUS_IS_CLOSED, "")
#define XCLIENT_ERR_INVALID_PARAM X_ERR_CREATE(_XCLIENT_MODULE,XSTATUS_INVALID_PARAMS, "")

/* XQUOTA error codes */
#define XQUOTA_ERR_INVALID_PARAMS	X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_INVALID_PARAMS,"")
#define XQUOTA_ERR_OVER_SIZE		X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_OVER_SIZE,"")
#define XQUOTA_ERR_DOWN_SIZE		X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_DOWN_SIZE,"")
#define XQUOTA_ERR_OUT_OF_RANGE		X_ERR_CREATE(_XQUOTA_MODULE,XSTATUS_OUT_OF_RANGE,"")

/* XKEYWORDS error codes */
#define XKEYWORDS_ERR_NO_SUCH_KEYWORD		X_ERR_CREATE(_XKEYWORDS_MODULE,XSTATUS_NO_SUCH_PROG,"")
#define XKEYWORDS_ERR_KEYWORD_EXISTS		X_ERR_CREATE(_XKEYWORDS_MODULE,XSTATUS_PROGRAM_EXIST,"")



/*****************************************************************************/
/* XTV services notifications section */


/* notification types */
typedef enum XNOTIFY_TYPE_ {

	E_XNOTIFY_TYPE_EXTERNAL_FIRST=300, /* start the range of external messages */

	/* pvr notifications */
	E_XPVR_NOTIFY_CREATED_LIVE = 301, /* live connection was created */
	E_XPVR_NOTIFY_START_LIVE, /* live connection started running, or failed to start */
	E_XPVR_NOTIFY_STOP_LIVE, /* live connection stopped running, either on client request or due to a failure */
	E_XPVR_NOTIFY_DESTROYED_LIVE, /* live connection was destroyed */
	E_XPVR_NOTIFY_LIVE_SNATCHED , /* live connection was stopped in favour of a higher priority recording */
	E_XPVR_NOTIFY_CREATED_RECORD = 310, /* record connection was created */
	E_XPVR_NOTIFY_START_RECORD, /* record connection started running, or failed to start */
	E_XPVR_NOTIFY_STOP_RECORD, /* record connection stopped running, either on client request or due to a failure */
    E_XPVR_NOTIFY_DESTROYED_RECORD,    /* record connection was destroyed */
    E_XPVR_NOTIFY_CREATED_PLAY = 320,    /* playback connection was created */
    E_XPVR_NOTIFY_START_PLAY,         /* playback connection started running, or failed to start */
	E_XPVR_NOTIFY_STOP_PLAY, /* playback connection stopped running, either on client request or due to a failure */
    E_XPVR_NOTIFY_DESTROYED_PLAY,     /* playback connection was destroyed */
    E_XPVR_NOTIFY_SPEED = 330,        /* playback speed had changed */
    E_XPVR_NOTIFY_OFFSET,             /* playback offset had changed */
    E_XPVR_NOTIFY_REACHED_BEGIN,      /* playback reached beginning of file */
    E_XPVR_NOTIFY_REACHED_END,        /* playback reached end of file */
    E_XPVR_NOTIFY_REACHED_INTERRUPTION,  /* playback reached recording interruption position */
    E_XPVR_NOTIFY_REACHED_NEW_EVENT,     /* playback reached new event on a Review Buffer playback */
    E_XPVR_NOTIFY_TUNING_STATE_CHANGED = 340,  /* system tuning connection state had changed */
	E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD, /* Review Buffer recording had started */
	E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD,  /* Review Buffer recording had stopped */
	E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT,
	E_XPVR_NOTIFY_LAST = 349,

	/* conflict notifications */
    E_XCONFLICT_NOTIFY_OCCURRED = 350,        /* a conflict had occurred for a program */
    E_XCONFLICT_NOTIFY_RESOLVED,              /* a conflict had been resolved for a program */

	/* catalog notifications */
    E_XCATALOG_NOTIFY_PROGRAM_DELETED = 360,    /* a program had been deleted from the PSC catalog */
    E_XCATALOG_NOTIFY_PROGRAM_ADDED,            /* a program had been added to the PSC catalog */
    E_XCATALOG_NOTIFY_PROGRAM_UPDATED,          /* a program had been updated */
    E_XCATALOG_NOTIFY_PROGRAM_RECORD_START = 370,  /* a program had started recording */
    E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP,         /* a program had stopped recording */
    E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL,         /* a program had failed recording */
    E_XCATALOG_NOTIFY_PROGRAM_REMINDER = 380,      /* the time is past the time set for a program reminder */

	/* device manager notifications */
	E_XDEVICE_MANAGER_NOTIFY = 390,

	E_XNOTIFY_TYPE_EXTERNAL_LAST=399	/* end of the XTV messages range */
} XNOTIFY_TYPE;


/* notification payload */
typedef struct XNOTIFY_PAYLOAD_ {
    XULONG identifier;  /* identifier for the message */
    XULONG reason;      /* this will be a value from the XNOTIFY_TYPE enumeration */

    union NOTIFY_RESULT {  /* extra parameter - depends on the message type */
        XSHORT  signed_short_val[2];
        XUSHORT unsigned_short_val[2];
        XLONG   signed_val;
        XULONG  unsigned_val;
    } result;
} XNOTIFY_PAYLOAD;


/*****************************************************************************/
/* Recording reason codes section */
/* NOTE: ERR reason means recording was stopped, WARN means recording will try to continue.*/

typedef enum XRECORD_REASON_ {
    E_XREC_ERR_REASON_OK                        =0, /* no problem with the recording */
	E_XREC_ERR_REASON_REQUESTED					=1,	/*When the viewer stops recording during the recording process.*/
	E_XREC_ERR_REASON_RESTARTED =2, /* Recording restarted after recording toggle, in which a recording of an event started, stopped, and restarted recording. */
	E_XREC_ERR_REASON_TIME_PASSED				=3,	/*The STB was off when the program was broadcast (i.e., the start time in the catalog is in the past)*/
	E_XREC_ERR_REASON_NO_DISK					=4,	/*No disk space available*/
	E_XREC_ERR_REASON_RESERVED_1 =5, /* reserved value*/
	E_XREC_ERR_REASON_RECORD_NEVER_ENDED			=6,	/*Power off or crash in middle of recording should result in the file being deleted. However, the event remains in the XTV PVR Serviced Database. */
	E_XREC_ERR_REASON_RESERVED_2 =7, /* reserved value*/
	E_XREC_ERR_REASON_RESERVED_3 = 8, /* reserved value*/
	E_XREC_ERR_REASON_TIMEOUT					=9,	/*Notifications from TV Core never arrived to stop a recording.*/
	E_XREC_ERR_REASON_TUNER_NOT_RELEASED			=10,/*Failed to release tuner in retry. This failure causes the recording not to start as expected. */
	E_XREC_ERR_REASON_RESERVED_4 =11, /* reserved value*/
	E_XREC_ERR_UNREALIZE_FAIL					=12, /* failed to unrealize the previously used hardware path */
	E_XREC_ERR_REALIZE_FAIL						=13,  /* failed to realize the requested hardware path */
	E_XREC_ERR_SVL_FAIL							=14,  /* failed to retrieve Service List (TV Core error) */
	E_XREC_ERR_SVL_INDEX_FAIL					=15,  /* failed to retrieve channel index in the service list (TV Core error) */
	E_XREC_ERR_CURRENT_EVENT_IS_LATER			=16,/*The current broadcasted program is scheduled after the program we intended to record, therefore we missed the program we wished to record. */
	E_XREC_ERR_REASON_RESERVED_5 =17, /* reserved value*/
	E_XREC_ERR_REASON_RESERVED_6 =18, /* reserved value*/
	E_XREC_ERR_REASON_RESERVED_7 =19, /* reserved value*/
	E_XREC_WARN_REASON_WRONG_TIMING				=20,/*Recording booked after scheduled start time, i.e. viewer booked a current event*/
	E_XREC_WARN_REASON_TUNE_FAILED				=21, /* The tuning action has failed. */
	E_XREC_WARN_REASON_SERVICE_FAILED			=22,   /*Failed to get service handle  (TV Core error) */
	E_XREC_ERR_REASON_RESERVED_8 =23, /* reserved value*/
	E_XREC_WARN_REASON_RECORD_FAILED				=24,    /* Streaming on an XConnection has stopped due to unknown reason. */
	E_XREC_WARN_REASON_PROGRAM_FAILED			=25,       /* Failed to retrieve PMT information for this program. */
	E_XREC_WARN_REASON_STREAM_FAILED				=26,   /* Failed to retrieve one of the essential streams. */
	E_XREC_ERR_REASON_RESERVED_9 =27, /* reserved value*/
	E_XREC_WARN_REASON_RECORD_STOPPED			=28,/*Recording stopped unexpectedly*/
	E_XREC_WARN_REASON_CA_NEED_CARD				=29,  /* No card was detected when starting to record. */
	E_XREC_WARN_REASON_CA_NO_ALLOW				=30,  /* No recording entitlements for the subscriber when starting to record. */
	E_XREC_WARN_REASON_CA_UNKNOWN				=31, /*An unknown conditional access error occurred*/
	E_XREC_ERR_REASON_SYSTEM_SIGNAL_LOSS =32, /* loss of signal due to intentional "take-over" by the system (e.g. PIP acquisition in DTV)*/
	E_XREC_WARN_REASON_CONFLICT =33, /*stopped recording since higher priority program should have started*/
	E_XREC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE	=34,/*stopped recording since higher priority program should have started, the conflict had originated because original schedule of one of the programs had changed.*/
	E_XREC_WARN_REASON_SERVICE_NON_AVAILABLE =35, /*service unknown*/
	E_XREC_ERR_FILE_LOST =36, /* file wasn't found during cleanup process at boot time */
	E_XREC_ERR_FILE_CHOP =37, /* chop & save action failed for that program */
	E_XREC_ERR_REASON_UNSUPPORTED_STREAM_TYPE = 38, /* The program is broadcast using a streaming type not supported by the STB (e.g. HD channels on non-HD STB)  */
	E_XREC_ERR_REASON_RESERVED_RANGE_10,	/* reserved range of values */
	E_XREC_ERR_REASON_UNKNOWN =40, /* unspecified error reason */
	E_XREC_WARN_REASON_UNKNOWN = 41 /* unspecified warning reason */

} XRECORD_REASON;


/*****************************************************************************/
/* XCATALOG definitions section */


typedef void	*XCATHANDLE; /* catalog handle */

#define XCATHANDLE_ILLEGAL       ((XCATHANDLE) 0) /* illegal catalog handle value */


typedef XUSHORT		XPROGHANDLE; /* catalog program handle */

#define XPROGHANDLE_ILLEGAL		((XPROGHANDLE) (-1))  /* illegal program handle value */


typedef XULONG		XPROGRAM_ID; /* catalog program id */

#define XPROGRAM_ID_ILLEGAL		(0)  /* illegal program id value */

#define XCATALOG_MAX_SIZE	1000	/* maximum number of programs in a catalog */



/* database properties types */
typedef enum XPROP_TYPE_ {
	E_XPROP_TYPE_UNDEF = 0,
	E_XPROP_TYPE_ULONG,      /* unsigned long (4 bytes) */
	E_XPROP_TYPE_LONG,       /* signed long (4 bytes) */
	E_XPROP_TYPE_USHORT,     /* unsigned short (2 bytes) */
	E_XPROP_TYPE_SHORT,      /* signed short (2 bytes) */
	E_XPROP_TYPE_UCHAR,      /* unsigned char (1 byte) */
	E_XPROP_TYPE_CHAR,       /* signed char (1 byte) */
	E_XPROP_TYPE_STRING,     /* null-terminated string */
	E_XPROP_TYPE_BOOLEAN     /* boolean property */
} XPROP_TYPE;


/*****************************************************************************/
/* various catalog properties sizes */

#define XFILE_NAME_MAX_LEN		8 /* catalog file name length */

#define XCA_SERV_DATA_MAX_LEN		16 /* max CA service data length */

#define XCATALOG_REASON_TEXT_MAX_LEN	(MW_MAX_EVENT_NAME * 2)+2	/* max conflict text reason length */

#define XCATALOG_PRIVATE_DATA_MAX_LEN 256	/* max len of the private data */

#define XCATALOG_COPY_INDEX_DEFAULT 0 /* default value for the copy index property */

#define EXP_DATE_DEFAULT	0 /* the default expiry date = 0 = never expires (moved to here from expry.h) */

/*****************************************************************************/
/* These values describe the status of an event that was scheduled for a recording and/or a reminder.
 They are used for the E_XCATALOG_PROP_EVENT_STATUS property */
typedef enum XEVENT_STATUS_ {
	E_XEVENT_STAT_ILLEGAL           = 0,	/*no available status*/
	E_XEVENT_STAT_RESERVED_1        = 1,	/* reserved value */
	E_XEVENT_STAT_RECORD            = 2,	/*  The program is scheduled to be recorded. */
	E_XEVENT_STAT_RESERVED_2        = 3,	/* reserved value */
	E_XEVENT_STAT_RECORDING         = 4,	/* The program is currently being recorded*/
	E_XEVENT_STAT_PARTIAL_RECORDING = 5,	/* The program is currently being recorded (partial recording)*/
	E_XEVENT_STAT_FAILED_RECORDING  = 6,	/* The program failed to be recorded */
	E_XEVENT_STAT_RECORDED          = 7,	/* The program was recorded*/
	E_XEVENT_STAT_PARTIAL_RECORDED  = 8,	/* The program was partially recorded*/
	E_XEVENT_STAT_REMIND			 = 9,   /*The program is scheduled for a reminder*/
	E_XEVENT_STAT_REMINDED			 = 10,   /*A reminder was sent to the application for this program*/
	E_XEVENT_STAT_REMINDER_SHOWN	 = 11,   /*A reminder was displayed for this program*/
	E_XEVENT_STAT_LIVE				 = 12,	 /*live entry in catalog*/

	E_XEVENT_STAT_LAST	 /* dummy - last enum value */
} XEVENT_STATUS;

/*****************************************************************************/
/* These values describe the possible planner visibility types for E_XCATALOG_PROP_PLANNER_FLAGS property*/
#define F_PLANNER_FLAGS_SHOWINGS 0x01     /* show in "play showings" */
#define F_PLANNER_FLAGS_DVR_SERVICES  0x02  /* show in "play DVR Services" */

/*****************************************************************************/
/* These values describe the possible planner play visibility states for E_XCATALOG_PROP_PLANNER_VISIBILITY property*/
typedef enum PLANNER_VISIBILITY_ {
	E_PLANNER_VISIBILITY_NONE=0,
	E_PLANNER_VISIBILITY_RECORD_START, /* visible right after recording started */
	E_PLANNER_VISIBILITY_RECORD_END,  /* visible only after recording finished */
	E_PLANNER_VISIBILITY_RECORD_SUCCESS,  /* visible only after recording finished sucessfully (event fully recorded) */

	E_PLANNER_VISIBILITY_LAST /* enum last value */
} PLANNER_VISIBILITY;

/*****************************************************************************/
/* These values describe the possible booking types for E_XCATALOG_PROP_BOOKING_TYPE property*/
typedef enum F_XBOOKING_TYPE_ {
	F_XBOOKING_TYPE_UNDEF = 0x00,	/* undefined booking type */

	F_XBOOKING_TYPE_EXPLICIT = 0x01,	/* booking was done explicitly by the viewer */
	F_XBOOKING_TYPE_RECURRING = 0x02, /* booking is recurring or single */
	F_XBOOKING_TYPE_PUSH = 0x04,	/* content is pushed */
	F_XBOOKING_TYPE_PULL = 0x08,	/* content is pulled */
	F_XBOOKING_TYPE_SERIES = 0x100,	/* content is "series" */
	F_XBOOKING_TYPE_FIND = 0x200,	/* content is "find" */
	F_XBOOKING_TYPE_OPTIONAL = 0x400,	/* content is "optional" SW download */

	F_XBOOKING_TYPE_LAST	 /* dummy - last enum value */
} F_XBOOKING_TYPE;





/*****************************************************************************/
/* event booking strategy values used when booking a new program to the PSC */

typedef enum F_XBOOKING_STRATEGY_ {
	F_XBOOKING_STRATEGY_NONE = 0x00,

	F_XBOOKING_STRATEGY_RECORD = 0x01, /* book event for recording */
	F_XBOOKING_STRATEGY_SOFTWARE_DOWNLOAD = 0x02, /* book a software download event */
	F_XBOOKING_STRATEGY_RESERVED_1 = 0x04,
	F_XBOOKING_STRATEGY_RESERVED_2 = 0x08,

	F_XBOOKING_STRATEGY_RESERVED_3 = 0x10,
	F_XBOOKING_STRATEGY_RESERVED_4 = 0x20,
	F_XBOOKING_STRATEGY_RESERVED_5 = 0x40,
	F_XBOOKING_STRATEGY_REMIND = 0x80 /* book event for reminder */

} F_XBOOKING_STRATEGY;

typedef XUCHAR		XBOOKING_STRATEGY; /* bit mask of the values above */


/*****************************************************************************/
/* Catalog filter and sort functions */

typedef enum XFILTER_FUNC_TYPE_ {
	E_XFILTER_NONE = 0,      /* Do not filter the catalog */
	E_XFILTER_HIDDEN,		/* filters only prgrams which are not marked as hidden */
	E_XFILTER_TUNER,		/* filter used for tuner conflicts - set automatically by the PSC when opening a tuner conflict */
	E_XFILTER_DISK,			/* filter used for disk conflicts - set automatically by the PSC when opening a tuner conflict */
	E_XFILTER_HIDDEN_ONLY,  /* filters only programs which are marked as "hidden" (the opposite of E_XFILTER_HIDDEN) */
	E_XFILTER_RECORDED,		/* The Catalog only contains items that are on the disk */
	E_XFILTER_BOOKED,		/* Only items in the PSC that are not on the disk */
	E_XFILTER_RECORD,		/* All items that are within the record category (past, present, future) */
	E_XFILTER_REMIND,		/* All items that are within the remind category (past, present, future)*/
	E_XFILTER_RESERVED_1,
	E_XFILTER_COPY,   		/* All items marked as "to be copied to VCR" */
	E_XFILTER_CLIENT, /* all items that belong to the client owning the catalog */
	E_XFILTER_SCHEDULE_EVENTS, /* all schedule - booked events - not including RB and manual record items */
	E_XFILTER_VIEWED, 	/* All viewed items */
	E_XFILTER_REVIEW_BUFFER, 	/* all review buffer items */
	E_XFILTER_SAVE_FROM_REVIEW_BUFFER, 	/* all save from review buffer items */
	E_XFILTER_IPPV, 	/* IPPV items */
	E_XFILTER_PLANNER_SHOWINGS,  /* events to be shown in the "play showings" DTV screen */
	E_XFILTER_PLANNER_DVR_SERVICES,   /* events to be shown in the "play DVR Services" DTV screen */
	E_XFILTER_HISTORY,     /* events to be shown in the "history" DTV screen */
	E_XFILTER_TODO,        /* events to be shown in the "TODO" DTV screen */
	E_XFILTER_SOFTWARE_DOWNLOAD, /* All items that are within the software download category */

	E_XFILTER_LAST	 /* dummy - last enum value */
} XFILTER_FUNC_TYPE;


/*****************************************************************************/
/* Catalog sort functions */

typedef enum XSORT_FUNC_TYPE_ {
	E_XSORT_NONE=0,   /* no sort is supplied */
	E_XSORT_TIME,	/* sort by event scheduled start time (and logical channel id) */
	E_XSORT_TUNER_PRIORITY,	/* sort by tuner conflict priority rules */
	E_XSORT_DISK_PRIORITY,	/* sort by disk conflict priority rules */
	E_XSORT_COPY_INDEX,	/* sort by copy index */
	E_XSORT_RESERVED_1,
	E_XSORT_RESERVED_2,
	E_XSORT_ALPHABETICALLY,	/* sort by event name alphabetical order */
	E_XSORT_TIME_EXTENDED,	/* sort by event extended start time */
	E_XSORT_AB_REVERSE,	/* reverse sort by event name alphabetical order */
	E_XSORT_TIME_REVERSE,	/* sort by event scheduled start time */
	E_XSORT_CHANNEL,	/* sort by event logical channel value */
	E_XSORT_CHANNEL_REVERSE,	/* reverse sort by event logical channel value */
	E_XSORT_PRICE,	/* sort by event price */
	E_XSORT_PRICE_REVERSE,	/* reverse sort by event price */
	E_XSORT_GROUP,
	E_XSORT_EXPIRATION, /* sort by event expiration time */
	E_XSORT_EXPIRATION_REVERSE, /* reverse sort by event expiration time */
	E_XSORT_LAST	 /* dummy - last enum value */
} XSORT_FUNC_TYPE;


/*****************************************************************************/

typedef XULONG	XPRIORITY; /* booked program priority - use XULONG  to allow a wide priority range */

/* Manual Recording Frequency used when booking a new manual recording and for the E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY property. */
typedef enum XRECORD_MAN_FREQUENCY_{
	E_XRECORD_MAN_FREQUENCY_ONCE=0,  /* no recurrence */
	E_XRECORD_MAN_FREQUENCY_DAILY=1,  /* recurrs every day */
	E_XRECORD_MAN_FREQUENCY_WEEKLY=2,  /* recurs once a week */
	E_XRECORD_MAN_FREQUENCY_MON_FRI=4  /* recurs only on Monday - Friday */

} E_XRECORD_MAN_FREQUENCY;

typedef XUSHORT    XRECORD_MAN_FREQUENCY; /* need XUSHORT because frequency is in the DB as XUSHORT */


/* substring search flags */
typedef enum F_XCATALOG_SUBSTRING_SEARCH_FLAGS_ {
	F_XCATALOG_SUBSTRING_SEARCH_NONE = 0x00,	/* no flags */

	F_XCATALOG_SUBSTRING_SEARCH_SORTED = 0x01,	/* optimize search - assume that the CATALOG is sorted by prop_num */
	F_XCATALOG_SUBSTRING_SEARCH_MATCH_START = 0x02,		/* match the substring only at the beginning of the checked string */
	F_XCATALOG_SUBSTRING_SEARCH_MATCH_CASE = 0x04,	/* match the substring only with a case-sensitive match */
	F_XCATALOG_SUBSTRING_SEARCH_EMPHASIZE_CHAR = 0x08,		/* search for the substring only in the search area defined by special characters */
	F_XCATALOG_SUBSTRING_SEARCH_MATCH_END = 0x10		/* match the substring only at the end of the checked string */

} F_XCATALOG_SUBSTRING_SEARCH_FLAGS;

typedef XULONG		XCATALOG_SUBSTRING_SEARCH_FLAGS; /* bitwise OR of the values above */


/* guard time status of a program */
typedef enum E_XCATALOG_GUARD_TIME_ {
	E_XCATALOG_GUARD_TIME_UNDEF = 0,
	E_XCATALOG_GUARD_TIME_START,
	E_XCATALOG_GUARD_TIME_MIDDLE, /* i.e. during recording */
	E_XCATALOG_GUARD_TIME_END
} XCATALOG_GUARD_TIME;




/*****************************************************************************/
/* XCONFLICT definitions section */

typedef XCATHANDLE		XCONHANDLE; /* conflict object handle */

#define XCONHANDLE_ILLEGAL       ((XCONHANDLE) 0) /* illegal conflict handle value */

/* conflict types */
typedef enum XCONFLICT_TYPE_ {
	E_XCONFLICT_TYPE_UNDEF = 0,

	E_XCONFLICT_TYPE_TUNER_IMMEDIATE, /* current tuner conflict */
	E_XCONFLICT_TYPE_TUNER_BOOKING, /* predicted tuner conflict between booked programs*/
	E_XCONFLICT_TYPE_DISK_IMMEDIATE, /* current disk conflict */
	E_XCONFLICT_TYPE_DISK_BOOKING, /* predicted disk conflict for booked programs*/

	E_XCONFLICT_TYPE_TUNER_BOOKING_HIGHER_PRIORITY, /* predict whether a program
													be recorded (and survive a conflict
													if exists) */

	E_XCONFLICT_TYPE_LAST	 /* dummy - last enum value */
} XCONFLICT_TYPE;


/*****************************************************************************/
/* XSETUP definitions section */

/* LED possible modes */
typedef enum XLED_MODE_{
	E_XLED_MODE_OFF = 0,  /* spin leds are off */
	E_XLED_MODE_NORMAL,   /* all leds are working */
	E_XLED_MODE_DEMO, /* special mode for demostrating leds operations */
	/* Customer specific */

	E_XLED_MODE_LAST	 /* dummy - last enum value */
} XLED_MODE;


/* deletion modes in case of a disk conflict - used by the application */
typedef enum XDEL_MODE_ {
	E_XDEL_MODE_AUTO=0,  /* automatic deletion, user is not warned of the deletion */
	E_XDEL_MODE_WARN,    /* automatic deletion, user is warned and given a chance to stop the recording program a short time before deletion occurs */
	E_XDEL_MODE_MANUAL,  /* no automatic deletion, user is given the option to delete a program a short time before the recording is stopped */
	/* Customer specific */

	E_XDEL_MODE_LAST	 /* dummy - last enum value */
} XDEL_MODE;


/*****************************************************************************/
/* XPVR definitions section */

/* connection streaming status */
typedef enum XPVR_STREAM_STATUS_ {
    E_XPVR_STREAM_STATUS_IDLE = 0,    /* The stream is idle */
    E_XPVR_STREAM_STATUS_PLAY_CONFIG_ONLY,   /* The stream is configured for playback */
    E_XPVR_STREAM_STATUS_RECORD_CONFIG_ONLY,  /* The stream is configured for recording */
    E_XPVR_STREAM_STATUS_LIVE_CONFIG_ONLY,     /* The stream is configured for live viewing */
    E_XPVR_STREAM_STATUS_PLAY_ACTIVE,          /* The stream is in the process of playback */
    E_XPVR_STREAM_STATUS_RECORD_ACTIVE,       /* The stream is in the process of recording */
    E_XPVR_STREAM_STATUS_LIVE_ACTIVE              /* The stream is in the process of live viewing */
} XPVR_STREAM_STATUS;


/* live viewing actions optional flags */
typedef enum XPVR_LIVE_TUNER_ {
	F_XPVR_LIVE_TUNER_NONE=0,
	F_XPVR_LIVE_TUNER_QUERY_ONLY = 0x01, /* querying whether the live tuning can be performed*/
	F_XPVR_LIVE_TUNER_ALLOCATE = 0x02,   /* The PSC should allocate the tuner resources internally */
	F_XPVR_LIVE_TUNER_CONFIGURE =  0x04, /* The PSC should handle the configuration stage of the connection. can be turned on only if F_XPVR_LIVE_TUNER_ALLOCATE is turned on  */
	F_XPVR_LIVE_TUNER_RUN =  0x08,       /* The PSC is responsible for starting the streams on the xconnection can be turned on only if F_XPVR_LIVE_TUNER_ALLOCATE and F_XPVR_LIVE_TUNER_CONFIGURE are turned on*/
	F_XPVR_LIVE_TUNER_NO_RETUNE =  0x10, /* If the current live is for the same service and tuner, the PSC should not retune */
	F_XPVR_LIVE_TUNER_BACKGROUND =  0x20 /*The PSC should do live tuning in the background, without display. cannot be turned on if F_XPVR_LIVE_TUNER_RUN is turned on */
} XPVR_LIVE_TUNER;


/* live viewing strategy optional flags */
typedef enum XPVR_LIVE_STRATEGY_ {
	F_XPVR_LIVE_STRATEGY_NONE=0,
	F_XPVR_LIVE_STRATEGY_FORCE_TUNE = 0x01, /*The PSC should allocate a tuner for that live request, even if both tuners are occupied */
	F_XPVR_LIVE_STRATEGY_EXCLUSIVE = 0x02, /*The tuner should be allocated to live viewing only, and cannot be used for recording */
	F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE = 0x04, /*In case of conflict, the live request will be queued and executed when resources are freed. */
	F_XPVR_LIVE_STRATEGY_USE_T1 = 0x08 /* make the tuning specifically on T1 */
} XPVR_LIVE_STRATEGY;


/* signal status of the STB */
typedef enum XPVR_TUNING_STATE_ {
	E_XPVR_TUNING_STATE_UNDEF = 0,
	E_XPVR_TUNING_STATE_SUCCEEDED,    /* the STB is successfully tuned */
	E_XPVR_TUNING_STATE_FAILED        /* the STB is not tuned to live signal */
} XPVR_TUNING_STATE;

/* information regarding a connection */
typedef struct _XPVR_XCON_INFO {
	XPVR_STREAM_STATUS stream; /* the current streaming status on the given xconnection. */
	XPROGRAM_ID prog_id;       /* the ProgramID of the item associated with the xconnection */
	XCONNID     conn_id;        /* the XCONNID associated with the specified XConnection */
	XDURATION file_duration;     /* duration of the file used for that connection in msecs. */
	MW_XCONN_INFO mw_xconn_info; /* middleware-specific connection information, such as the PMT handle for a specified recording */
} XPVR_XCON_INFO;


/*****************************************************************************/
/* XCLIENT definitions section */

/* a client id */
#define _XCLIENT_MODULE 25

typedef XULONG		XCLIENT_ID;  /* client ID */

#define XCLIENT_ILLEGAL_ID	(0xffffffff) /* client id illegal value */

#define XCLIENT_DEFAULT_CLIENT_NAME "Default"

/* client event notification types */
typedef enum XCLIENT_NOTIFY_TYPE_ {
	E_XCLIENT_NOTIFY_TYPE_NONE=0,
	E_XCLIENT_NOTIFY_TYPE_FUNCTION,		/* callback function - for native code clients */
	E_XCLIENT_NOTIFY_TYPE_EPG_APP,		/* non-native EPG application notification mechanism */
	E_XCLIENT_NOTIFY_TYPE_INTERACTIVE_APP,	/* interactive application notification mechanism */

	/* TBD other notification types */

	E_XCLIENT_NOTIFY_TYPE_LAST /* enum last value */
} XCLIENT_NOTIFY_TYPE;


/* client notify callback function */
typedef struct XNOTIFY_PAYLOAD_ XCLIENT_notifyParams;
typedef XSTATUS (* XCLIENT_notifyFUNC) (XCLIENT_ID client_id, XCLIENT_notifyParams *params);


/* message groups for which client wants to receive notifications */
typedef enum XCLIENT_MSG_GROUP_ {
    F_XCLIENT_MSG_GROUP_NONE=0,		/* do not notify client about events */

    F_XCLIENT_MSG_GROUP_CATALOG_ADD = 0x01,		/* notify client about catalog add events */
    F_XCLIENT_MSG_GROUP_CATALOG_DELETE = 0x02,		/* notify client about catalog delete events */
    F_XCLIENT_MSG_GROUP_CATALOG_UPDATE = 0x04,		/* notify client about catalog update events */

    F_XCLIENT_MSG_GROUP_CATALOG_RECORD = 0x08,		/* notify client about catalog recording events */
    F_XCLIENT_MSG_GROUP_CATALOG_REMINDER = 0x10,	/* notify client about catalog reminder events */

    F_XCLIENT_MSG_GROUP_PVR_RECORD = 0x0100,		/* notify client about recording connections */
    F_XCLIENT_MSG_GROUP_PVR_PLAY = 0x0200,		/* notify client about playback connections */
    F_XCLIENT_MSG_GROUP_PVR_TUNE = 0x0400,		/* notify client about tuning connections */

    F_XCLIENT_MSG_GROUP_CONFLICT_OCCURRED = 0x010000,	/* notify client about catalog conflict occured */
    F_XCLIENT_MSG_GROUP_CONFLICT_RESOLVED = 0x020000,	/* notify client about catalog conflict resolved */

    F_XCLIENT_MSG_GROUP_ALL = 0xFFFFFFFF		/* notify client about all events */
} XCLIENT_MSG_GROUP;

typedef XULONG		XCLIENT_EVENT_MASK; /* a bitwise OR of the groups above*/


/* filter notifications by */
#define XCLIENT_MSG_FLAG_ALL  (0x01)	/* all notifications */
#define XCLIENT_MSG_FLAG_BOOKING_CLIENT_ONLY  (0x02)	/* notifications on programs that were booked by this client only */


/*****************************************************************************/
/* client DB properties */

typedef enum XCLIENT_PROP_ {
    E_XCLIENT_PROP_ID,        /* client unique id number */
    E_XCLIENT_PROP_NAME,                /* client unique name string */
    E_XCLIENT_PROP_MAX_PRIORITY,        /* maximum prioirty allowed for client bookings */
    E_XCLIENT_PROP_MIN_PRIORITY,        /* minimum prioirty allowed for client bookings */
    E_XCLIENT_PROP_BOOKING_PRIORITY,    /* default priority for client bookings */
    E_XCLIENT_PROP_EVENT_MASK_ALL_ITEMS,      /* events notify mask - what event groups to notify about changes for all catalog events */
    E_XCLIENT_PROP_EVENT_MASK_PRIVATE_ITEMS,  /* event notify mask - what event groups to notify about changes for client private events */
    E_XCLIENT_PROP_VERSION,       /* client version number */
    E_XCLIENT_PROP_RESERVED_1,    /* reserved for internal use */
    E_XCLIENT_PROP_RESERVED_2,    /* reserved for internal use */
    E_XCLIENT_PROP_RESERVED_3,    /* reserved for internal use */
    E_XCLIENT_PROP_RESERVED_4,    /* reserved for internal use */
    E_XCLIENT_PROP_RESERVED_5,    /* reserved for internal use */
    E_XCLIENT_PROP_APP_DATA_CACHED,    /* application private data - primary (cached) */
    E_XCLIENT_PROP_RESERVED_6,    /* reserved for internal use */
    E_XCLIENT_PROP_APP_DATA_EXTENDED,  /* application private data - extended */
    E_XCLIENT_PROP_LAST    /* dummy - indicates last prop */
} XCLIENT_PROP;


#define XCLIENT_MAX_NAME_LEN	21 /* client name max length */

#define XCLIENT_APP_DATA_CACHED_LEN		64 /* length of client application data - cached */

#define XCLIENT_APP_DATA_EXTENDED_LEN		256 /* length of client application data - extended */


/*****************************************************************************/
/* XQUOTA definitions section */

typedef XULONG	XQUOTA_ID; /* disk quota id */

/* currently XQUOTA_ID must be defined between 0 to XQUOTA_MAX_QUOTAS - 1 */
#define XQUOTA_MAX_QUOTAS		(64) /* max supported disk quotas */


#define XQUOTA_ID_ILLEGAL		(0xFFFFFFFF) /* illegal quota id value */
#define XQUOTA_ID_DEFAULT		(0) /* default quota id */
#define XQUOTA_ID_USER			(1) /* user quota id */


/*****************************************************************************/
/* XKEYWORDS definitions section */


typedef void	*XKEYWORDS_HANDLE; /* keyword view handle */

#define XKEYWORDS_HANDLE_ILLEGAL       ((XKEYWORDS_HANDLE) 0) /* illegal keywords handle value */

/*---------------------------------------------------------------------------*/
/* keyword tables */

typedef enum _XKEYWORDS_TABLE {
	E_XKEYWORDS_TABLE_UNDEF = 0,
	E_XKEYWORDS_TABLE_CATEGORY,
	E_XKEYWORDS_TABLE_CREDIT,
	E_XKEYWORDS_TABLE_LAST
} XKEYWORDS_TABLE;

#define XKEYWORDS_MAX_CATEGORY_RECORDS		200
#define XKEYWORDS_MAX_CREDIT_RECORDS		2000

/*---------------------------------------------------------------------------*/
/* keyword table keys */

typedef struct _XKEYWORDS_CATEGORY_KEY
{
	XUSHORT category_label_index;	/* given by user */
}XKEYWORDS_CATEGORY_KEY;


typedef struct _XKEYWORDS_CREDIT_KEY
{
	XUSHORT name_text_index;	/* unique generated automaticaly by data base */
}XKEYWORDS_CREDITS_KEY;


typedef struct _XKEYWORDS_KEY{
	XKEYWORDS_TABLE		table;
	union _key_type_union {
		XKEYWORDS_CATEGORY_KEY	category_key;
		XKEYWORDS_CREDITS_KEY	credit_key;
	} key_type;
}XKEYWORDS_KEY;


#define XKEYWORDS_KEY_IS_VALID(key)		((key).table != E_XKEYWORDS_TABLE_UNDEF)
#define XKEYWORDS_KEY_INVALIDATE(key)	((key).table = E_XKEYWORDS_TABLE_UNDEF)


/*---------------------------------------------------------------------------*/
/* keyword tables data */

#define XKEYWORDS_CATEGORY_LABEL_STRING_MAX	255

typedef struct _XKEYWORDS_CATEGORY_DATA
{
	XUSHORT category_label_index;
	XCHAR	category_label_string[XKEYWORDS_CATEGORY_LABEL_STRING_MAX];
}XKEYWORDS_CATEGORY_DATA;


#define XKEYWORDS_TBL_CREDIT_NAME_TEXT_MAX	255

typedef struct _XKEYWORDS_CREDIT_DATA
{
	XUSHORT name_label_index; /* type = actor, producer, etc. */
	XCHAR	name_text[XKEYWORDS_TBL_CREDIT_NAME_TEXT_MAX];
}XKEYWORDS_CREDITS_DATA;


typedef struct _XKEYWORDS_DATA {
	XKEYWORDS_TABLE		table;
	union _key_data_union {
		XKEYWORDS_CATEGORY_DATA	category_data;
		XKEYWORDS_CREDITS_DATA	credit_data;
	} key_data;
} XKEYWORDS_DATA;

#define XKEYWORDS_DATA_IS_VALID(data)		((data).table != E_XKEYWORDS_TABLE_UNDEF)
#define XKEYWORDS_DATA_INVALIDATE(data)		((data).table = E_XKEYWORDS_TABLE_UNDEF)

/* The largest string of the two tables.
	NOTE: When values change this definition must be updated */
#define XKEYWORDS_STRING_MAX	XKEYWORDS_TBL_CREDIT_NAME_TEXT_MAX


/*---------------------------------------------------------------------------*/
/* filter data */

typedef enum XKEYWORDS_FILTER_TYPE_ {
	E_XKEYWORDS_FILTER_TYPE_UNDEF = 0,

	E_XKEYWORDS_FILTER_STRING_STARTS_WITH,	/* text starts with string */
	E_XKEYWORDS_FILTER_NUMBER_EQUALS,		/* number equals */

	/* TBD other filter types */

	E_XKEYWORDS_FILTER_TYPE_LAST

} XKEYWORDS_FILTER_TYPE;


typedef struct XKEYWORDS_FILTER_DATA_ {

	XKEYWORDS_FILTER_TYPE type;

	union _filter_data_union{

		XCHAR string[XKEYWORDS_STRING_MAX];	/* for text types */
		XULONG number;						/* for number types */
	} data;

} XKEYWORDS_FILTER_DATA;


/*---------------------------------------------------------------------------*/
/* sort data */

typedef enum XKEYWORDS_SORT_TYPE_ {
	E_XKEYWORDS_SORT_TYPE_UNDEF = 0,

	E_XKEYWORDS_SORT_TYPE_AB,		/* sort alphabetically first and then numerically*/
	E_XKEYWORDS_SORT_TYPE_NUMERICALLY,/* sort numerically first and then alphabeticaly*/

	/* TBD other sort types */

	E_XKEYWORDS_SORT_TYPE_LAST

} XKEYWORDS_SORT_TYPE;


typedef struct XKEYWORDS_SORT_DATA_ {

	XKEYWORDS_SORT_TYPE type;

	union _sort_data_union {

		XBOOL do_reverse;	/* reverse sort */

	} data;

} XKEYWORDS_SORT_DATA;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/



/*****************************************************************************/
/* XCATALOG functions section */

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_Open ( _in_out_ XCATHANDLE *pCat_handle, _in_ XUCHAR *cat_name);
/*!<
  \Description: Opens a new catalog.
  \Parameters:
      \- pCat_handle : The handle for the new catalog
      \- cat_name : The name for the new catalog - for debug purposes only.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_Close ( _in_ XCATHANDLE cat_handle);
/*!<
  \Description: Closes a catalog .
  \Parameters:
      \- cat_handle : IN      The handle for the catalog.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetClient(_in_ XCATHANDLE catHandle, _in_ XCLIENT_ID clientId);
/*!<
  \Description: Associates a catalog with a client.
  \Parameters:
      \- cat_handle 	: IN      The handle for the catalog to be connected.
      \- clientId 	: IN      The id of the client to connect to the catalog.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetClient(_in_ XCATHANDLE catHandle, _out_ XCLIENT_ID *pClientId);
/*!<
  \Description: Returns the client associated with the specified catalog.
  \Parameters:
      \- cat_handle 	: IN      The handle for the catalog to be connected.
      \- pClientId 	: OUT     The id for the client connected to the  catalog specified.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_Lock ( _in_ XCATHANDLE cat_handle);
/*!<
  \Description: Locks the entire catalog, preventing other tasks from accessing the catalog.
  \Parameters:
      \- cat_handle: IN      The handle for the catalog.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

#ifdef SEM_DEBUG
PUBFUNC XSTATUS DEBUG_XCATALOG_Lock (_in_ char       *File,
                                        _in_ XLONG      Line,
                                        _in_ XCATHANDLE cat_handle);
#define XCATALOG_Lock(_cat_handle) DEBUG_XCATALOG_Lock(__FILE__, __LINE__, _cat_handle)
#endif /* SEM_DEBUG */

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_Unlock (_in_ XCATHANDLE cat_handle);
/*!<
  \Description: Unlocks the entire catalog, allowing other tasks to access the catalog.
  \Parameters:
      \- cat_handle: IN      The handle for the catalog
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

#ifdef SEM_DEBUG
PUBFUNC XSTATUS DEBUG_XCATALOG_Unlock (_in_ char       *File,
                                          _in_ XLONG      Line,
                                          _in_ XCATHANDLE cat_handle);
#define XCATALOG_Unlock(_cat_handle)	DEBUG_XCATALOG_Unlock(__FILE__, __LINE__, _cat_handle)
#endif /* SEM_DEBUG */

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetNumItems( _in_  XCATHANDLE cat_handle,
                                     _out_ XULONG     *pNumEntries );
/*!<
  \Description: Retrieves the number of entries in the given catalog.
  \Parameters:
      \- cat_handle : IN      The handle for the catalog
      \- pNumEntries: OUT     The number of entries in the given catalog.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetItem( _in_  XCATHANDLE     cat_handle,
                                 _out_ XPROGHANDLE *pProg_handle,
                                 _in_  XULONG         index);
/*!<
  \Description: Retrieves an item at a given index in the catalog handle.
  \Parameters:
      \- cat_handle  : IN      The handle for the catalog.
      \- pProg_handle: OUT     The handle of the item at the given 'index'.
      \- index       : IN      The index of the item in this catalog handle.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetIndex( _in_  XCATHANDLE     cat_handle,
                                  _in_  XPROGHANDLE prog_handle,
                                  _out_ XULONG         *pIndex);
/*!<
  \Description: Retrieves the index of a given item within the catalog.
  \Parameters:
      \- cat_handle : IN      The handle for the catalog in which the index is requested.
      \- prog_handle: IN      The handle of the item at the 'index'.
      \- pIndex     : OUT     The index of the item in this catalog handle.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_AddItem (
            _in_  XCATHANDLE        cat_handle,
            _out_ XPROGHANDLE    *pProg_handle,
            _in_  XLOCATOR_EVENT    *pEvent_ref,
            _in_  XTIME             *pTime,
            _in_  XDURATION         duration,
            _in_  XBOOKING_STRATEGY strategy);
/*!<
  \Description:
    Add a new item to the supplied catalog handle.
 	The new item is added as a temporary item until XCATALOG_FinishProcess() is called.

    NOTE: These function parameters are those which mandatory for PSC functionality, and the EPG may call XCATALOG_FinishProcess()
 		  immediately after this call. However, it is recommended that any properties set by the booking client at booking time
 		  will be set prior to calling XCATALOG_FinishProcess().
  \Parameters:
      \- cat_handle   : IN  The handle for the catalog.
      \- pProg_handle : OUT Pointer to the handle for the new item.
      \- pEvent_ref   : IN  Pointer to an identifier for the event within the schedule.
      \- pTime        : IN  Pointer to the scheduled start time for the event.
      \- duration     : IN  The duration of the event.
      \- strategy     : IN  The booking strategy.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_AddManualItem (
            _in_  XCATHANDLE        cat_handle,
            _out_ XPROGHANDLE    *pProg_handle,
            _in_  XLOCATOR_EVENT    *pEvent_ref,
            _in_  XTIME             *pTime,
            _in_  XDURATION         duration,
            _in_  XBOOKING_STRATEGY strategy,
            _in_  XRECORD_MAN_FREQUENCY Frequency);
/*!<
  \Description: Adds a new manual recording item to the current catalog.
                The new item is added as a temporary item until XCATALOG_FinishProcess() is called.

	  NOTE: See note in XCATALOG_AddItem.

  \Parameters:
      \- cat_handle  : IN      The handle for the catalog.
      \- pProg_handle: OUT     The handle for the new item.
      \- pEvent_ref  : IN      An identifier for the service of the event.
      \- pTime       : IN      The scheduled start time for the event.
      \- duration    : IN      The duration of the event.
      \- strategy    : IN      The booking strategy = XTV.
      \- Frequency   : IN      The manual recording frequencies.

  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*============================================================================*/
XSTATUS XCATALOG_AddItemFromRB (
		_in_ XCATHANDLE cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_out_ XPROGHANDLE *pNew_prog_handle);
/*!<
  \Description: Adds an item from an existing Review Buffer content.
                The new item is added as a temporary item until XCATALOG_FinishProcess() is called.

	  NOTE: See note in XCATALOG_AddItem.

  \Parameters:
      \- cat_handle : IN   The handle for the catalog.
      \- prog_handle: IN   The handle of the Review Buffer program whose content needs to be added.
      \- pNew_prog_handle  : OUT   Pointer to the handle of the newly added item.
			NOTE: In the current implementation, the new program handle and the RB program handles will be equal.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
*============================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_StartProcess ( _in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle);
/*!<
  \Description: Initiates changing process of a program.
 				All changes made to the program after this function has been called, will not affect the
 				PSC internal processing until XCATALOG_FinishProcess will be called for the program.
  \Parameters:
      \- cat_handle : IN      The handle for the catalog.
      \- prog_handle: IN      The handle of the item that is about to be changed.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FinishProcess (_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XBOOL do_commit);
/*!<
  \Description: Finishes processing the changes that have been made to a program since XCATALOG_StartProcess has been called.
 				This function should be called when an item has been added or after XCATALOG_StartProcess has been called.
  \Parameters:
      \- cat_handle : IN      The handle for the catalog.
      \- prog_handle: IN      The handle of the item that was added or changed.
      \- do_commit: IN        Whether changes should be commited (for add - event added) or undone (for add - event removed).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FinishProcessAll(_in_ XCATHANDLE cat_handle, _in_ XBOOL do_commit);
/*!<
  \Description: Finishes processing the changes that have been made to programs in the catalog that has been newly added or.
 				XCATALOG_StartProcess has been called.
				NOTE: This function should be called for a catalog which contains
					only bookings that belong to the calling client, otherwise it may
					interfere with other client's catalog operations.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog.
      \- do_commit:   IN   Whether changes should be commited (for add - event added) or undone (for add - event removed).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FreeProgramHandle (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle );
/*!<
  \Description: Frees a program handle. This function should be called when finishing working with the current program handle.
  \Parameters:
      \- cat_handle : IN      The handle for the catalog.
      \- prog_handle: IN      The handle to free.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FilterSortType(
            _in_ XCATHANDLE         cat_handle,
            _in_ XFILTER_FUNC_TYPE filter_type,
            _in_ XSORT_FUNC_TYPE   sort_type);
/*!<
  \Description: Filters the items in the PSC to create a smaller
                catalog, and sorts its contents.

  \Parameters:
      \- cat_handle : IN   The handle for the catalog.
      \- filter_type: IN   The criteria used to filter the PSC items, E_XFILTER_NONE if there is no change to the current filter.
      \- sort_type  : IN   The criteria to use to sort the catalog items., E_XSORT_NONE is there is no change to the current sort
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*****************************************************************************/
/* CATALOG find functions */

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindFirstType (
            _in_  XCATHANDLE       cat_handle,
            _in_  XSORT_FUNC_TYPE sort_type,
            _out_ XPROGHANDLE   *pProg_handle) ;
/*!<
  \Description: Searches the items in the catalog and finds the
                first item that appears in the given sort.
  \Parameters:
      \- cat_handle  : IN   The handle for the catalog.
      \- sort_type   : IN   The criteria used to sort the catalog items.
      \- pProg_handle: OUT  Pointer to the first item in the catalog according to the sort type given.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindNextType (
            _in_  XCATHANDLE       cat_handle,
            _in_  XSORT_FUNC_TYPE sort_type,
            _in_  XPROGHANDLE   prog_old,
            _out_ XPROGHANDLE   *pProg_new) ;
/*!<
  \Description: Searches through the items in the catalog and finds the
                next item that would appear in the given sort.
  \Parameters:
      \- cat_handle: IN   The handle for the catalog.
      \- sort_type : IN   How to sort the catalog items
      \- prog_old  : IN   The previous item in the sort order.
      \- pProg_new : OUT  The next item in the sort order.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetFilterData ( _in_ XCATHANDLE cat_handle,
                                      _in_ XULONG data);
/*!<
  \Description: Sets an extra data to which filtering will be applied.

          NOTE: This function should be called before calling
                XCATALOG_FilterSortType, if filter is to be performed according
                to a specific program.
  \Parameters:
      \- cat_handle: IN   The handle for the catalog.
      \- data   : IN   The extra data to use for filtering.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetFilterData ( _in_  XCATHANDLE  cat_handle,
                                      _out_ XULONG *pData );
/*!<
  \Description: Retrieves the extra data to which filtering of the catalog is currently applied.
  \Parameters:
      \- cat_handle: IN   The handle for the catalog.
      \- pData  : OUT  Pointer to the extra data used for filtering.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindById ( _in_  XCATHANDLE     cat_handle,
                                   _out_ XPROGHANDLE *pProg_handle,
                                   _in_  XPROGRAM_ID    id);
/*!<
  \Description: Returns the handle associated with the ProgramID specified.
  \Parameters:
      \- cat_handle  : IN   The handle for the catalog.
      \- pProg_handle: OUT  Pointer to the handle of the item specified.
      \- id          : IN   The ProgramID to find.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindByRef (
        _in_  XCATHANDLE     cat_handle,
        _out_ XPROGHANDLE *pProg_handle,
        _in_  XLOCATOR_EVENT *pEvent_ref,
        _in_  XTIME          *pTime);

/*!<
  \Description: Retrieves the handle for the event specified.
   NOTE : The XTIME* parameter is used as an extra event identifier in case
          the event ID parameter in the XLOCATOR becomes outdated (each
          one-week period).
  \Parameters:
      \- cat_handle  : IN   The handle for the catalog.
      \- pProg_handle: OUT  Pointer to the handle of the specified item.
      \- pEvent_ref  : IN   Pointer to the event to find.
      \- pTime       : IN   Pointer to the approximate broadcast time for the event.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindByPropSubstring(_in_ XCATHANDLE		cat_handle,
	_out_ XPROGHANDLE	*pProg_handle,
	 _in_ XCATALOG_PROP	prop_num,
					_in_ XUCHAR			*pSub_string,
	 _in_ XPROGHANDLE	prev_prog_handle,
	 _in_ XCATALOG_SUBSTRING_SEARCH_FLAGS	flags);
/*!<
  \Description: Searches the catalog for the first or the next program that contains a
  substring in the property prop_num. The substring is tested to match the beginning of the
  string property prop_num according to the specified flags.
  \Parameters:
		\- cat_handle  : IN		The handle for the catalog
		\- pProg_handle : OUT	The returned program handle
		\- prop_num    : IN		The property to test if it matches the substring
		\- sub_string  : IN		The substring to search
      \- prev_prog_handle: IN	XPROGHANDLE_ILLEGAL if need to search for the first
	matching program, or the handle of the previous found program
	if need to search for the next matching program
      \- flags    : IN	a bitwise OR of F_XCATALOG_SUBSTRING_SEARCH_FLAGS values
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* CATALOG Get and Set properties */

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropertyInfo (
            _in_  XCATHANDLE             cat_handle,
								_in_ XCATALOG_PROP prop_num,
								_out_ XUSHORT *pNum_items,
								_out_ XPROP_TYPE *pProp_type);
/*!<
  \Description: Return the size and type of a specific property.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
      \- prop_num    : IN   The property for which information is requested
      \- pNum_items  : OUT  Number of items the contained by the property.
			NOTE: For regular numeric properties, pNum_items is 1.
				For array properties, pNum_items is the array size and the type will be numeric.
				For string properties, pNum_items is the maximum number of characters in the string.
      \- pProp_type  : OUT  The type of the property requested.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropData(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _in_ XCDATA         *pData);
/*!<
  \Description: Sets a data property for the specified program handle.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog.
      \- prog_handle: IN   The handle of the item to be updated.
      \- prop_num   : IN   The property to set.
      \- pData      : IN   The new data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP  prop_num,
            _in_ XUCHAR         *str);
/*!<
  \Description: Sets a string property for the specified program handle.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog.
      \- prog_handle: IN   The handle of the item to be updated.
      \- prop_num   : IN   The property to set.
      \- str        : IN   The new data for that property (the maximum length  depends on the property).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetPropNumber(
        _in_ XCATHANDLE     cat_handle,
        _in_ XPROGHANDLE prog_handle,
        _in_ XCATALOG_PROP prop_num,
        _in_ XULONG         val);
/*!<
  \Description: Sets a numeric property for the specified program handle.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog.
      \- prog_handle: IN   The handle of the item to be updated.
      \- prop_num   : IN   The property to set.
      \- val        : IN   The new data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XCATALOG_SetPropBool (
	   		_in_  XCATHANDLE     cat_handle,
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XBOOL          val);
/*!<
  \Description: Sets a Boolean property for the program handle specified.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog.
      \- prog_handle: IN   The handle of the item to be updated.
      \- prop_num   : IN   The property to set.
      \- val        : IN   The new data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropData(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XDATA          *pData);
/*!<
  \Description: Retrives a data property for the specified program handle.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
      \- prog_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- pData      : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropString(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XCATALOG_PROP prop_num,
            _out_ XUCHAR         *str);
/*!<
  \Description: Retrieves a string property for the specified program handle.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
      \- prog_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- str        : IN   The current data for that property (max length depends on the property)
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetPropNumber(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal);
/*!<
  \Description: Get a numeric property for the specified program handle.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
      \- prog_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- pVal       : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XCATALOG_GetPropBool (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XBOOL          *pVal);
/*!<
  \Description: Get a boolean property for the specified program handle.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
      \- prog_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- pVal       : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_IsPropInitialized(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XBOOL          *pVal);
/*!<
  \Description: Find out if property has been set for a given program
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
      \- prog_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to check.
      \- pVal       : OUT  XTRUE if the property has been set.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* XCATALOG deletion functions */

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_CommitDeleteItem(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle);
/*!<
  \Description: Deletes a program from the PSC. This function
 			removes the catalog entry and deletes the video file.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog.
      \- prog_handle: IN   The handle of the item to be deleted.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_DeleteAll (_in_ XCATHANDLE cat_handle);
/*!<
  \Description: Deletes all of the programs in the specified catalog.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* XCATALOG disk size functions */
/*
  NOTE: The sizes returned by these functions depends on the state of the program:
    Recorded          - actual disk space.
    Booked for record - estimated disk space.
    Failed to record  - 0.
*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetProgramSizeInPercentage (
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XUCHAR         *pSize);
/*!<
  \Description: Retrieves the percentage of disk space used by the given program.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
      \- prog_handle: IN   The handle of the program.
      \- pSize      : OUT  The % size of the program.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetProgramSize (_in_  XCATHANDLE     cat_handle,
                                        _in_  XPROGHANDLE prog_handle,
                                        _out_ XULONG         *pSize);
/*!<
  \Description: Retrieves the amount of disk space used by the given program.
          NOTE: For programs that were actually recorded, the size returned is accurate.
 			For currently recording and booked programs, an estimated size is returned.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
      \- prog_handle: IN   The handle of the program.
      \- pSize      : OUT  The kb size of the program.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetRealDuration(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XDURATION      *pReal_duration);
/*!<
  \Description: Retrieves the real time recording duration during the recording process/
          NOTE: The E_XCATALOG_PROP_DURATION_REAL property is updated only at
                the end of a recording. Therefore this function is
                the only means for obtaining this information while a recording is in progress.
  \Parameters:
      \- cat_handle    : IN   The handle for the catalog.
      \- prog_handle   : IN   The handle of the program.
      \- pReal_duration: OUT  The real duration of the program.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetNumSamePPVItems (
					_in_ 	XCATHANDLE cat_handle,
 					_in_ 	XPROGHANDLE prog_handle,
					_out_ 	XULONG *pNum_items);

/*!<
  \Description: Retrieves the number of PPV items with the same CA service ID that currently exist in the PSC.
  \Parameters:
      \- cat_handle    	: IN   The handle for the catalog.
      \- prog_handle   	: IN   The handle of the program.
      \- pNum_items		: OUT  Pointer to the number of items in the PSC with the same CA service ID (including the item in the query).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetGuardTimeState (
					_in_ XCATHANDLE cat_handle,
					_in_ XPROGHANDLE prog_handle,
					_out_ XCATALOG_GUARD_TIME *pProgram_guard_time);
/*!<
  \Description: Returns whether a recording is currently in guard time.
  \Parameters:
      \- cat_handle    		 : IN   The handle for the catalog.
      \- prog_handle   		 : IN   The handle of the program.
      \- pProgram_guard_time : OUT  Guard time status of the program.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetSubtotalSizeinKB (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _out_ XULONG        *pAggregate_capacity );
/*!<
  \Description: Returns the subtotal of disk space occupied from the
                first item until the given item.
  \Parameters:
      \- cat_handle         : IN   The handle for the catalog.
      \- prog_handle        : IN   The handle of the item to be processed.
      \- pAggregate_capacity: OUT  The subtotal of disk space occupied (in KB).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_ApproxedFreeDisk (
            _in_  XCATHANDLE cat_handle,
            _in_  XBOOL      addDeleted,
            _in_  XBOOL      removeBooked,
            _out_ XULONG     *pSize);
/*!<
  \Description: Retrieves the free disk space according to options given.
  \Parameters:
      \- cat_handle  : IN   The handle for the catalog
      \- addDeleted  : IN   Adds space marked as deleted to the total free space
      \- removeBooked: IN   Removes space marked as booked from the total free disk space.
      \- pSize       : OUT  The free disk space in KB.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetLastCopyIndex (
                _in_  XCATHANDLE cat_handle,
                _out_ XUCHAR     *pLastIndex );
/*!<
  \Description: Returns the copy index of the last event from a list of selected events to be copied to an external device (e.g. VCR).
 					This value is used to enable the application to assign a value to the next event that the viewer selects to
 					be copied to the device.
  \Parameters:
      \- cat_handle  : IN   The handle for the catalog.
      \- pLastIndex  : OUT  The copy index of the last event.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*****************************************************************************/
/* XCATALOG skip points functions */

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointGetNum(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XULONG         *pNumPoints);
/*!<
  \Description: Retrieves the number of skip points set by the viewer for a specified event.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog.
      \- prog_handle: IN   The handle of the item.
      \- pNumPoints : OUT  The number of skip points set.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointGet(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XULONG         index,
            _out_ XDURATION     *pDuration);
/*!<
  \Description: Retrieves the offset in the file in milli-seconds of the skip point specified.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
      \- prog_handle: IN   The handle of the item.
      \- index      : IN   The index of the skip point.
      \- pDuration  : OUT  The offset of the skip point in the file
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointRemove(_in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle,
                                        _in_ XULONG         index);
/*!<
  \Description: Removes a skip point for the specified program
  \Parameters:
      \- cat_handle : IN   The handle for the catalog.
      \- prog_handle: IN   The handle of the item.
      \- index      : IN   The index of the skip point to remove.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointAdd(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle,
            _in_ XDURATION      current);
/*!<
  \Description: Adds a skip point for the specified program.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog.
      \- prog_handle: IN   The handle of the item.
      \- current    : IN   The offset of the skip point.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointGetNext(
            _in_ XCATHANDLE      cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XDURATION      current,
            _out_ XDURATION      *pOffset,
            _out_ XLONG          *pPoint_index);
/*!<
  \Description: Retrieves the first skip point whose file offset is more than the given offset.
  \Parameters:
      \- cat_handle   : IN   The handle for the catalog.
      \- prog_handle  : IN   The handle of the item.
      \- current      : IN   The current offset to search from.
      \- pOffset      : OUT  The offset of the next skip point.
      \- pPoint_index : OUT  The index of this skip point.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SkipPointGetPrevious(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XDURATION      current,
            _out_ XDURATION      *pOffset,
            _out_ XLONG          *pPoint_index);
/*!<
  \Description: Retrieves the last skip point whose file offset is less than the given offset.
  \Parameters:
      \- cat_handle  : IN   The handle for the catalog.
      \- prog_handle : IN   The handle of the item.
      \- current     : IN   The given offset.
      \- pOffset     : OUT  The offset of the previous skip point
      \- pPoint_index: OUT  The index of this skip point.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*********************************************************************/
/* XCONFLICT functions section */


/*===========================================================================*/
PUBFUNC XSTATUS XCONFLICT_Check(
            _in_  XPROGRAM_ID prog_id ,
            _in_  XCONFLICT_TYPE type ,
            _out_ XBOOL       *pExists );
/*!<
  \Description: Checks if a conflict of the specified type exists for the program id
  \Parameters:
      \- prog_id     : IN  The program ID that poses a conflict.
      \- type   : IN  Specifies the type of conflict to check
      \- pExists: OUT Whether the conflict exists.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCONFLICT_Open(_out_ XCONHANDLE  *pConHandle,
            _in_ XPROGRAM_ID   prog_id,
            _in_ XCONFLICT_TYPE   type,
            _in_ XSORT_FUNC_TYPE sort);
/*!<
  \Description: Opens a conflict resolution session.
  \Parameters:
      \- pConHandle: OUT A handle to the conflict object.
      \- prog_id : IN  The program ID that poses a conflict.
      \- type      : IN  Specifies the type of conflict involved
      \- sort      : IN  Specifies the sort order of the programs in the conflict catalog
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCONFLICT_Close(_in_ XCONHANDLE conHandle);
/*!<
  \Description: Closes a conflict resolution session and frees
                its allocated resources.
  \Parameters:
      \- conHandle: IN A handle to the conflict object.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCONFLICT_IsResolved(_in_ XCONHANDLE conHandle, _out_ XBOOL *pConflictResolved );
/*!<
  \Description: Returns whether an open conflict has been resolved.
  \Parameters:
      \- conHandle        : IN  A handle to the conflict object.
      \- pConflictResolved: OUT has the conflict been resolved or not
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCONFLICT_GetCatalog(_in_ XCONHANDLE conHandle, _out_ XCATHANDLE *pCatHandle);
/*!<
  \Description: Retrieves the catalog of programs that conflicts with the program that initiated the conflict.
  \Parameters:
      \- conHandle      : IN  A handle to the conflict object.
      \- pCatHandle	   	: OUT Catalog of the conflicting programs
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCONFLICT_GetProgramId (_in_ XCONHANDLE conHandle, _out_ XPROGRAM_ID *pProg_id);
/*!<
  \Description: Retrieves the program that initiated the conflict.
  \Parameters:
      \- conHandle      : IN  A handle to the conflict object.
      \- pProg_id	   	: OUT the program that initiated the conflict
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* XSETUP functions section */


/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetFavoriteAudioLanguage (_in_out_ XDATA *pLangs );
/*!<
  \Description: Sets the preferred audio languages.
  \Parameters:
      \- pLangs : IN OUT  The preferred language codes (in the middleware standard).
        The length field of the XDATA* parameter that is passed in is the length of *data.
        The API passes back the length of the data that has been stored.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetFavoriteAudioLanguage (_in_out_ XDATA *pLangs );
/*!<
  \Description: Gets the preferred audio languages.
  \Parameters:
      \- pLangs : IN OUT The preferred language codes (in the middleware standard).
        The length field of the XDATA* parameter that is passed in is the maximum available space for data.
        The API passes back the length of the data loaded into pLangs->data.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetFavoriteSubtitleLanguage (_in_out_ XDATA *pLangs);
/*!<
  \Description: Sets the preferred subtitle languages.
  \Parameters:
      \- pLangs : IN OUT  The preferred language codes (in the middleware standard).
        The length field of the XDATA* parameter that is passed in is the length of *data.
        The API passes back the length of the data that has been stored.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetFavoriteSubtitleLanguage (_in_out_ XDATA *pLangs );
/*!<
  \Description: Gets the preferred subtitle languages.
  \Parameters:
      \- pLangs : IN OUT The preferred language codes (in the middleware standard).
        The length field of the XDATA* parameter that is passed in is the maximum available space for data.
        The API passes back the length of the data loaded into pLangs->data.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetClosedCaptions( _in_ XBOOL on );
/*!<
  \Description: Sets closed captions for the system.
  \Parameters: IN Determines whether closed captions are on.
      \- on :
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetClosedCaptions (_out_  XBOOL *pOn );
/*!<
  \Description: Returns if closed captions are set for the system.
  \Parameters:
      \- pOn : OUT Indicates whether closed captions are on.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetShowRedundantSubtitle( _in_ XBOOL show );
/*!<
  \Description: Sets whether subtitles of the same language as the
                audio language will be shown.
  \Parameters:
      \- show : IN Determines whether redundant subtitles will be shown.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetShowRedundantSubtitle ( _out_ XBOOL *pShow );
/*!<
  \Description: Returns whether subtitles of the same language as the
                audio language will be shown.
  \Parameters:
      \- pShow : OUT Indicates whether redundant subtitles will be shown or not.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetTimeBeforeReminder ( _in_ XDURATION duration );
/*!<
  \Description: Sets the time before an event start that the XTV PVR Services
                should send a reminder notification to the application.
  \Parameters:
      \- duration : IN The time difference between the notification and the event.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetTimeBeforeReminder ( _out_ XDURATION *pDuration );
/*!<
  \Description: Returns the time before an event start that the XTV PVR Services
                sshould send a reminder notification to the application.
  \Parameters:
      \- pDuration : OUT The time differance between the notification and the event.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetDiskSizeLimit ( _in_ XDURATION duration );
/*!<
  \Description: Sets the lower limit of disk free space at which the XTV PVR Services
 				should send immediate disk conflict notifications for.
  \Parameters:
      \- duration : IN The lower limit free space on the disk (in seconds).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDiskSizeLimit ( _out_ XDURATION *pDuration );
/*!<
  \Description: Retrieves the lower limit of disk free space at which the XTV PVR Services
 				should send immediate disk conflict notifications for.
  \Parameters:
      \- pDuration : OUT The lower limit free space on the disk (in seconds).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetDefaultAverageBitrate ( _in_ XULONG bitrate );
/*!<
  \Description: Set the default average bitrate
  \Parameters:
      \- bitrate : IN The bitrate - bits per second.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDefaultAverageBitrate ( _out_ XULONG *pBitrate );
/*!<
  \Description: Get the default average bitrate
  \Parameters:
      \- pBitrate : OUT Pointer to the bitrate (in bits per second).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetAllowedLatency ( _in_ XDURATION duration );
/*!<
  \Description: Sets the maximum latency allowed for a recording. Beyond this amount, the recording is considered a partial recording.
  \Parameters:
      \- duration : IN The allowed latency (in milliseconds).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetAllowedLatency ( _out_ XDURATION *pDuration );
/*!<
  \Description: Retrieves the maximum latency allowed for a recording. Beyond this amount, the recording is considered a partial recording.
  \Parameters:
      \- pDuration : OUT The allowed latency (in milliseconds).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetDeletionMode ( _in_ XDEL_MODE mode);
/*!<
  \Description: Sets the disk conflict application deletion mode.
  \Parameters:
      \- mode : IN The deletion mode.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetDeletionMode (_out_ XDEL_MODE *pMode);
/*!<
  \Description: Retrieves the disk conflict application deletion mode.
  \Parameters:
      \- pMode : OUT The deletion mode.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetLedMode (_in_ XLED_MODE mode);
/*!<

  \Description: Sets the mode in which LEDs are displayed on the front panel.
  \Parameters:
      \- mode : IN The display mode for the LEDs: NO LEDS (OFF), (ON), or (DEMO MODE) (see XLED_MODE enum).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetLedMode (_out_ XLED_MODE *pMode);
/*!<
  \Description: Returns the LED display mode.
  \Parameters:
      \- pMode : OUT The LED display mode.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetLastPlayedProg (_out_ XPROGRAM_ID *pProgId);
/*!<
  \Description: Returns the last played item. The PSC stores this data
                for every playback session.
  \Parameters:
      \- pProgId : OUT The last played program id.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetEndRecordGuardTime (_in_ XDURATION duration);
/*!<
  \Description: Sets the guard time to add at the end of a recording.
        NOTE: A default value of 2 minutes is used if guard time is not set.
  \Parameters:
      \- duration : IN The end guard time.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetEndRecordGuardTime (XDURATION *pDuration);
/*!<
  \Description: Retrieves the guard time to add at the end of a recording.
  \Parameters:
      \- pDuration : OUT The end guard time.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetStartRecordGuardTime (_in_ XDURATION duration);
/*!<
  \Description: Set the guard time to add at the beginning of a recording.
  \Parameters:
      \- duration : IN The start guard time.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetStartRecordGuardTime (_out_ XDURATION *pDuration);
/*!<
  \Description: Retrieves the guard time to add at the beginning of a recording.
  \Parameters:
      \- pDuration : OUT The start guard time.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetGracePeriod (_in_ XDURATION duration);
/*!<
  \Description: Sets the grace period for PPV items.
        NOTE: If grace period is not set, the default is 6 hours.
  \Parameters:
      \- duration : IN The grace period.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetGracePeriod (_out_ XDURATION *pDuration);
/*!<
  \Description: Retrieves the grace period for PPV items.
  \Parameters:
      \- pDuration : OUT The grace period.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetReviewBufferDuration (_in_ XDURATION duration);
/*!<
  \Description: Sets the maximum duration of the review buffer file.
        NOTE: If review buffer limit is not set, the default is 30 minutes.
  \Parameters:
      \- duration : IN The maximum duration of the review buffer file.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetReviewBufferDuration (_out_ XDURATION *pDuration);
/*!<
  \Description: Returns the maximum duration of the review buffer file.
  \Parameters:
      \- pDuration : OUT The maximum duration of the review buffer file.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_SetNumAvailableTuners (_in_ XULONG num_tuners);
/*!<
  \Description: Sets the number of tuners currently available for XTV Services usage.
  \Parameters:
      \- num_tuners : IN The number of available tuners .
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSETUP_GetNumAvailableTuners (_in_ XULONG *pNum_tuners);
/*!<
  \Description: Gets the number of tuners currently available for XTV Services usage.
  \Parameters:
      \- pNum_tuners : OUT The number of available tuners.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* XPVR functions section */


/*===========================================================================*/
XSTATUS XPVR_GetCurrentStream (
            _in_  XCONNECTION    connection ,
            _out_ XPVR_STREAM_STATUS *pStream );
/*!<
  \Description: Retrieves the current streaming status on the given xconnection.
  \Parameters:
      \- connection: IN   Unique handle that identifies this request.
      \- pStream   : OUT  Pointer to the current streaming status.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_StopCurrentRecording ( _in_ XPROGRAM_ID prog_id );
/*!<
  \Description: Stops the current recording of the given ProgramID.
                This is an asynchronous function, therefore the notify function is
                called when the request is completed.
		NOTE: if the program is also a Review Buffer program, the recording will not be stopped, instead
			at the end of the Review Buffer recording, the program will be save only until the file offset
			at the time this call was made.
  \Parameters:
      \- prog_id : IN     ProgramID for recording to be stopped.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_GetProgramId (
            _in_  XCONNECTION connection,
            _out_ XPROGRAM_ID *pProg_id );
/*!<
  \Description: Retrieves the ProgramID of the item associated with the specified handle.
  \Parameters:
      \- connection: IN   The unique handle that identifies this request.
      \- pProg_id  : OUT  ProgramID of the item associated with handle.
                          (XPROGRAM_ID_ILLEGAL if none).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_GetXconnProgramId (
            _in_  XPROGRAM_ID prog_id,
            _out_ XCONNECTION *pPlay_handle,
            _out_ XCONNECTION *pRecord_handle );
/*!<
  \Description: Retrieves the XConnections associated with the specified programID.
  \Parameters:
      \- prog_id       : IN  ProgramID of the item.
      \- pPlay_handle  : OUT The playback handle for the specified programID (XCONNECTION_INVALID if none).
      \- pRecord_handle: OUT The recording handle for the specified programID (XCONNECTION_INVALID if none).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_GetConnId(
            _in_  XCONNECTION connection,
            _out_ XCONNID     *pConn_id );
/*!<
  \Description: Retrieves the XCONNID associated with the specified XConnection.
  \Parameters:
      \- connection: IN   The given XConnection
      \- pConn_id  : OUT  The XCONNID associated with the specified XConnection.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_GetXconnConnId(
            _in_ XCONNID      conn_id,
            _out_ XCONNECTION *pActive_xconn,
            _out_ XCONNECTION *pPending_xconn );
/*!<
  \Description: Retrieves the XConnections associated with the specified XCONNID.
  \Parameters:
      \- conn_id       : IN  The specified XCONNID.
      \- pActive_xconn : OUT The active XConnection associated with this XCONNID(XCONNECTION_INVALID if none)
      \- pPending_xconn: OUT The pending XConnection associated with this XCONNID (XCONNECTION_INVALID if none)
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*============================================================================*/
XSTATUS XPVR_QueryMWInfo (
            _in_  XCONNECTION  connection,
            _out_ MW_XCONN_INFO *pMW_xconn_info);
/*!<
  \Description: Retrieves middleware-specific connection information, such as the PMT handle for a specified recording.
  \Parameters:
				connection - The XConnection to query.
				pMW_xconn_info - A descriptor containing middleware-specific information.
  \Returns:
\*============================================================================*/

/*===========================================================================*/
XSTATUS XPVR_QueryStreamComponent (
            _in_  XCONNECTION  connection,
            _in_  MW_STREAM_COMPONENT_REF *pComponent_ref,
            _out_ XBOOL        *pIs_present,
            _out_ MW_STREAM_COMPONENT_DATA       *pComponent_data);
/*!<
  \Description: Queries whether a stream, represented by the given
                xconnection, contains a sub stream component and returns MW - specific information about this sub stream.
  \Parameters:
      \- connection      : IN  The XConnection to query on.
      \- component_ref   : IN  The  middleware-specific component reference of substream, as defined in TVCore.h.
      \- pIs_present     : OUT Whether the substream component is present in the stream.
      \- pComponent_desc : OUT Additional middleware-specific information about the substream.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_GetXconnectionInfo (_in_ XCONNECTION connection, _out_ XPVR_XCON_INFO *pXcon_info);
/*!<
  \Description: Queries information regarding the xconnection.
  \Parameters:
      \- connection      : IN  The XConnection to query on.
      \- pXcon_info     : OUT  Information regarding the xconnection.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_StartPlay(
            _in_  XPROGRAM_ID      prog_id,
            _in_  XLOCATOR 		   *pDest,
            _in_  XLONG            speed,
            _in_  XPOSITION_OFFSET origin,
            _in_  XLONG            position_in_ms,
            _in_  XSTOP_MODE       stop_mode,
            _out_ XCONNECTION      *pPlay_handle );
/*!<
  \Description: Starts playing the specified event from the PSC. This
                function is asynchronous, therefore the notify function is called
                when the request is completed.
  \Parameters:
      \- prog_id       : IN  The identifier of the program to be played
      \- pDest    		: IN   Reference for the destination where the event will be viewed
      \- speed         : IN  The speed at which to start playing the program (in xx)
      \- origin        : IN  Where the position_in_ms is relative to.
      \- position_in_ms: IN  The offset from which to play (in milliseconds).
      \- stop_mode      :IN  The stop_mode of the previous streaming
      \- pPlay_handle  : OUT Pointer to the unique handle that identifies this play request.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_StopPlay(
            _in_ XCONNECTION play_handle,
            _in_ XSTOP_MODE  stop_mode );
/*!<
  \Description: Stops playing the specified program. The play_handle is invalid after this call.This
                function is asynchronous, therefore the notify function is called
                when the request is completed.


  \Parameters:
      \- play_handle: IN   Handle of play request to be stopped.
      \- stop_mode  : IN   what to do with the video when we stop play
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_SetSpeed(
            _in_ XCONNECTION play_handle,
            _in_ XLONG       speed );
/*!<
  \Description: Sets the playback speed for a given recording.  This function is asynchronous, therefore the notify function is called
                when the request is completed.
  \Parameters:
      \- play_handle: IN   The handle of play request to modify.
      \- speed      : IN   The desired speed for the playback.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_GetSpeed(
            _in_ XCONNECTION play_handle,
            _out_ XLONG      *pSpeed );
/*!<
  \Description: Retrieves the speed at which the specified recording is playing.
  \Parameters:
      \- play_handle: IN   The handle of play request whose speed is requested.
      \- pSpeed     : OUT  The current speed for the playback (in xx).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_SetPosition(
            _in_ XCONNECTION      play_handle,
            _in_ XPOSITION_OFFSET origin,
            _in_ XLONG            position_in_ms );
/*!<
  \Description: Sets the position from which to start playback.
                This function is asynchronous, therefore the notify function is called when the request is completed.
  \Parameters:
      \- play_handle   : IN   The handle of play request whose position is being set.
      \- origin        : IN   Where the position_in_ms is relative to.
      \- position_in_ms: IN   The new position for the playback (in milliseconds).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_GetPosition(
            _in_  XCONNECTION play_handle,
            _out_ XLONG       *pPosition_in_ms );
/*!<
  \Description: Get the streaming position of this connection.
  \Parameters:
      \- play_handle    : IN   The xconnection whose streaming position is requested.
      \- pPosition_in_ms: OUT  Pointer to the current position relative to the beginning of the file (in milliseconds). This value is to zero
                               if a notification is expected to follow.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_GetPlayInterruptionReason (
		 _in_  XCONNECTION play_xconn,
		 _out_ XRECORD_REASON *pLast_reason);
/*!<
  \Description: Retrieves the reason for the last interruption on the connection.
  \Parameters:
      \- play_xconn    : IN   The XConnection to query.
      \- pLast_reason  : OUT  The reason for the last interruption.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_ConfigLiveViewing(
            _in_  XLOCATOR 			*pSrc,
            _in_  XLOCATOR 			*pDest,
            _in_  XULONG          	action,
            _in_  XULONG          	strategy,
            _in_  XPRIORITY       	priority,
            _out_ XCONNECTION    *pLive_handle,
			_out_ XPROGRAM_ID		*pConflict_prog_id );
/*!<
  \Description: Performs configuration for live viewing.This function is asynchronous,
 				therefore the notify function is called when the request is completed.
  \Parameters:
      \- pSrc   		: IN   Reference for the event or service to be viewed.
      \- pDest    		: IN   Reference for the destination where the event will be viewed
      \- action   		: IN   The action the PSC is expected to take for this live viewing request
							this action will be a bit mask of XPVR_LIVE_TUNER values.
      \- strategy 		: IN   The strategy the PSC should apply to this live viewing request
								this strategy will be a bit mask of XPVR_LIVE_STRATEGY values.
      \- priority 		: IN   The priority assigned to this live viewing request, to be used in cases of conflict.
      \- pLive_handle	: OUT  Pointer to the unique handle that identifies this viewing if live viewing was initiated.
      \- pConflict_prog_id	: OUT  	if the return status is XSTATUS_TUNER_CONFLICT - the value
								of the program id that may be used for opening a conflict session. Otherwise,
								it will be XPROGRAM_ID_ILLEGAL
  \Returns:
      XSTATUS_OK             	upon successful completion.
      XSTATUS_OK_TUNER_CHANGED 	Tuners have been switched due to a live viewing request for the same service as the current live viewing.
      XSTATUS_OK_NO_RETUNE  	A request with the action NO_RETUNE can be executed using the current live viewing tuner.
      XSTATUS_TUNER_CONFLICT 	The request cannot be handled due to lack of available tuners.
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_StopLiveViewing( _in_ XCONNECTION live_handle );
/*!<
  \Description: This function informs the PSC that the EPG
                is no longer interested in viewing the live event.
				This function is asynchronous, therefore the notify function is called when the request is completed.
  \Parameters:
      \- live_handle: IN   The unique handle that identifies this viewing session.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_GetLiveXconnection(
		_in_ XLOCATOR *pDest,
		_out_ XCONNECTION *pLive_xconn);
/*!<
  \Description: This function returns the live XConnection running on the specified destination.
  \Parameters:
      \- pDest		: IN   Reference to the destination for which live viewing is queried.
      \- pLive_xconn   : OUT  The unique identifier of the live viewing running on the given destination,
 							XCONNECTION_INVALID if there is no live viewing.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_GetLiveTuner(
		_in_ XLOCATOR *pDest,
		_out_ XULONG *pTuner_num);
/*!<
  \Description: This function returns the number of the tuner used for live viewing for the given destination.
  \Parameters:
      \- pDest		: IN   Reference for the destination for which live viewing is queried
      \- pTuner_num   : OUT  Number of the tuner used for live viewing.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_GetTuningState(
		_out_ XPVR_TUNING_STATE *pTuningConnState,
		_out_ XDURATION *pStateDuration);
/*!<
  \Description: Returns the tuning (signal) state of the system, and how much time elapsed from the previous change of the tuning state.
  \Parameters:
      \- pTuningConnState   : OUT  The tuning state of the system.
      \- pStateDuration     : OUT  The time elapsed since the last change to the tuning state of the system.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_StartReviewBuffer (
		_in_ XLOCATOR *pSrc,
		_out_ XCONNECTION *pRb_rec_xconn);
/*!<
  \Description: Initiates a review buffer recording.
 				This function is asynchronous, therefore the notify function is called when the request is completed.
  \Parameters:
      \- pSrc   		: IN   Reference for the event on which to start review buffer recording.
      \- pRb_rec_xconn	: OUT  The unique handle that identifies the review buffer recording.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_StopReviewBuffer (_in_ XLOCATOR *pSrc);

/*!<
  \Description: Stops a review buffer recording.
 				This function is asynchronous, therefore the notify function is called when the request is completed.
  \Parameters:
      \- rb_rec_xconn	: IN  The reference to the service on which the review buffer is recording.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_GetReviewBufferInfo (
		_in_ XLOCATOR *pSrc,
		_out_ XPROGRAM_ID *pReview_Buffer_id,
		_out_ XCONNECTION *pRb_rec_xconn);
/*!<
  \Description: Returns information regarding the current review buffer recording.
  \Parameters:
      \- pSrc    			: IN   The reference to the service on which a review buffer is recording.
      \- pReview_Buffer_id	: OUT  The identifier of the program currently recording on the specified review buffer.
      \- pRb_rec_xconn		: OUT  unique handle that identifies the review buffer recording for the specified review buffer.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_GetSaveRB_NumItems (
		_in_ XLOCATOR *pSrc,
		_out_ XULONG *pSaveRB_NumItems,
		_out_ XULONG *pTotalRB_NumItems);
/*!<
  \Description: Returns the total number of events within a review buffer recording and the number of events it contains that need to be saved.
  \Parameters:
      \- pSrc    			: IN   The reference to the service on which the review buffer is recording.
      \- pSaveRB_NumItems	: OUT  The number of events that are to be saved from the review buffer recording.
      \- pTotalRB_NumItems	: OUT  The total number of events in the review buffer recording.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_StartPlayReviewBuffer(
			_in_  XLOCATOR 		  *play_dest,
			_in_  XLOCATOR 			*pSrc,
            _in_  XLONG            speed,
            _in_  XPOSITION_OFFSET origin,
            _in_  XLONG            position_in_ms,
            _out_ XCONNECTION      *pRb_play_xconn );
/*!<
  \Description: Starts playback of the specified review buffer recording from the PSC. This function is asynchronous, therefore the notify function is called
                when the request is completed.
  \Parameters:
      \- play_dest     		: IN  The destination of the playback.
      \- pSrc    			: IN  The reference to the service on which the review buffer is recording.
      \- speed         		: IN  The speed at which to start playing the recording (in milliseconds).
      \- origin        		: IN  Where the position_in_ms is relative to.
      \- position_in_ms		: IN  offset in milli-seconds from which to play
      \- pRb_play_xconn  	: OUT The unique handle that identifies this playback request.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XPVR_IsInReviewBufferDepth (
		_in_ XCONNECTION rb_play_xconn,
		_out_ XBOOL * pb_IsInRBDepth);
/*!<
  \Description: Returns whether the current playback position is within the depth of the review buffer.
 				This position is used by the PSC as a criteria for determining the extent of recording included in the review buffer,
 				and is used by the EPG to determine when to warn the viewer prior to deleting part of the review buffer recording.

  \Parameters:
      \- rb_play_xconn		: IN   The reference for the playback of the review buffer.
      \- pb_IsInRBDepth	    : OUT  Whether the current playback position is within the review buffer depth.
 									XTRUE if the current playback position is within the review buffer depth, XFALSE otherwise.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_IsXconUsedByReviewBuffer (_in_ XCONNECTION	xcon, _out_ XBOOL *pIsUsed);
/*!<
  \Description: Check if the Conn is part of review buffer xconnections Play/Rec
  \Parameters:
      \- value : xconnection to check
  \Returns:
	  XBOOL					pIsUsed = true / false
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* XCLIENT functions section */


/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Add(_in_ XUCHAR * client_name,
		_out_ XCLIENT_ID *pClient_id);
/*!<
  \Description: Add a new client to the clients DB.
    NOTE: if this function is called again with the same client name it will
    return the existing client id
  \Parameters:
      \- client_name	: IN   client unique name
      \- pClient_id	: OUT  the new client id
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Delete(_in_ XCLIENT_ID client_id);
/*!<
  \Description: Delete a client from the clients DB.
    NOTE: This will also cleanup all resources associated with the client.
  \Parameters:
      \- client_id	: IN  client id
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_FindByName(_in_ XUCHAR * client_name,
				   _out_ XCLIENT_ID *pClient_id);
/*!<
  \Description: Find a client in the clients DB.
  \Parameters:
      \- client_name	: IN   client unique name
      \- pClient_id	: OUT  the new client id
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Open(_in_ XCLIENT_ID client_id,
		_in_ XCLIENT_NOTIFY_TYPE notify_type,
		_in_ XCLIENT_notifyFUNC func);
/*!<
  \Description: Open a client session.
    NOTE: if this function is called with the same client id twice it will return an error.
  \Parameters:
      \- client_id	: IN  client id
      \- notify_type	: IN   The type of event notifications to the client.
      \- func		: IN   The client notify function, if notify_type is E_XCLIENT_NOTIFY_TYPE_FUNCTION.
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Close(_in_ XCLIENT_ID client_id);
/*!<
  \Description: Close the client session.
    NOTE: This call will also cleanup XTV resources associated with the client (e.g. catalog handles).
  \Parameters:
      \- client_id	: IN   client id
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_IsOpen(_in_ XCLIENT_ID client_id,
							   _out_ XBOOL* pIsOpen);
/*!<
  \Description: Check if the client is currently opened.
  \Parameters:
      \- client_id	: IN   client id
      \- pIsOpen	: OUT XTRUE if the client is opened, XFALSE if not
  \Returns:
      XSTATUS_OK             	upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_SetPropNumber(_in_ XCLIENT_ID     client_id,
		_in_ XCLIENT_PROP prop_num,
		_in_ XULONG         val);
/*!<
  \Description: Set a number property for the client.
  \Parameters:
      \- client_id	: IN   client id
      \- prop_num	: IN   property number
      \- val		: IN   new value for the property
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_GetPropNumber(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XULONG         *pVal);
/*!<
  \Description: Get a number property for the client.
  \Parameters:
      \- client_id : IN   client id
      \- prop_num : IN   property number
      \- pVal : OUT  property value
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_SetPropString( _in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP  prop_num,
            _in_ XUCHAR         *str);
/*!<
  \Description: Set a string property for the client.
  \Parameters:
      \- client_id : IN   client id
      \- prop_num : IN   property number
      \- str        : IN   new value for the property
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_GetPropString(_in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _out_ XUCHAR         *pStr);
/*!<
  \Description: Get a string property for the client.
  \Parameters:
      \- client_id : IN   client id
      \- prop_num : IN   property number
      \- pStr        : OUT  property value
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_SetPropData( _in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _in_ XCDATA         *pData);
/*!<
  \Description: Set a data property for the client.
  \Parameters:
      \- client_id : IN   client id
      \- prop_num : IN   property number
      \- pData      : IN   new value for the property
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_GetPropData(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XDATA          *pData);
/*!<
  \Description: Get a data property for the client.
  \Parameters:
      \- client_id : IN   client id
      \- prop_num : IN   property number
      \- pData      : OUT  property value
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Lock(void);
/*!<
  \Description: Locks the clients DB (prevents other threads from accessing the DB).
  \Parameters:
      \- void :
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_Unlock(void);
/*!<
  \Description: Unlocks the clients DB (allows other threads to access the DB).
  \Parameters:
      \- void :
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_GetPropertyInfo (_in_ XCLIENT_PROP prop_num,
		_out_ XUSHORT *pNum_items,
		_out_ XPROP_TYPE *pProp_type);
/*!<
  \Description: Return the size and type of a specific property.
  \Parameters:
      \- prop_num    : IN   The property for which information is requested
      \- pNum_items  : OUT  Number of items the property contains
	NOTE: for regular numeric properties the number will be one,
	for array properties the number will be the maximal allocated number of array elements and the type will be numeric,
	for string properties the number will be the maximal allocated number of characters in the string.
      \- pProp_type  : OUT  type of property.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* XQUOTA functions section */


/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInKB(XQUOTA_ID id, XULONG* pSize);
/*!<
  \Description:		Gets max size of the quota in KB
  \Parameters:
      \- id :		Quota`s identifier
      \- size :		Max size of the quota
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInKB(XQUOTA_ID id, XULONG* pSize);
/*!<
  \Description:		Gets size of the free space in the quota
  \Parameters:
      \- id :		Quota`s identifier
      \- size :		Free size of the quota
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInKB(XQUOTA_ID id, XULONG* pSize);
/*!<
  \Description:		Gets size of the used space in the quota
  \Parameters:
      \- id :		Quota`s identifier
      \- size :		Used size of the quota
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInSeconds(XQUOTA_ID id, XDURATION* pDuration);
/*!<
  \Description:		Gets max size of a space in the quota in seconds
  \Parameters:
      \- id :		Quota`s identifier
      \- duration : Max duration of the quota
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInSeconds(XQUOTA_ID id, XDURATION* pDuration);
/*!<
  \Description:		Gets size of the free space in the quota in seconds
  \Parameters:
      \- id :		Quota`s identifier
      \- duration : Free duration of the quota
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInSeconds(XQUOTA_ID id, XDURATION* pDuration);
/*!<
  \Description:		Gets size of the free space in the quota in seconds
  \Parameters:
      \- id :		Quota`s identifier
      \- duration : Used duration of the quota
  \Returns:
\*===========================================================================*/


/*****************************************************************************/
/* XKEYWORDS functions section */


/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_Open ( _in_		XKEYWORDS_TABLE		keywords_table,
                                _in_out_	XKEYWORDS_HANDLE	*p_keywords_handle,
                                _in_		XCHAR				*keywords_name);
/*!<
  \Description: Opens a new keywords table context.
  \Parameters:
	  \- keywords_table :	  IN	The keywords table on which to open the view.
      \- p_keywords_handle	: IN	Pointer to the new view handle.
      \- keywords_name	: The name for the new keywords view - for debug purposes only.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_Close ( _in_ XKEYWORDS_HANDLE keywords_handle);
/*!<
  \Description: Closes a keyword view.
  \Parameters:
      \- keywords_handle : IN The handle for the keywords view.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_AddKeyword (
			_in_	XKEYWORDS_HANDLE	keywords_handle,
			_in_	XKEYWORDS_DATA		*p_keyword_data,
			_out_	XKEYWORDS_KEY		*p_keyword_key);
/*!<
  \Description: Inserts keyword_data into the data base.
				NOTE: There is no need to check for duplicate values before
				inserting keyword_data with XKEYWORDS_AddKeyword() because
				this function does the check and returns an appropriate
				XSTATUS if a duplicate exists.
  \Parameters:
      \- keywords_handle :IN   a handle to a previously opened keyword view
      \- p_keyword_data	: IN   the keyword data that should be added
      \- p_keyword_key	: OUT  a key uniquely identifying the data. In case
						  of failure key will be invalid.
  \Returns:
      XSTATUS_OK             upon successful completion
	  XKEYWORDS_ERR_KEYWORD_EXISTS	if data already exists in data base
      other XSTATUS value if other error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_DeleteKeyword (
			_in_	XKEYWORDS_HANDLE	keywords_handle,
			_in_	XKEYWORDS_KEY		*p_keyword_key);
/*!<
  \Description: Delete the record identified by Keyword_key
  \Parameters:
      \- keywords_handle :IN   a handle to a previously opened keyword view
      \- p_keyword_key	: IN   pointer to key uniquely identifying the keyword
								record to be deleted

  \Returns:
      XSTATUS_OK             upon successful completion
	  XKEYWORDS_ERR_NO_SUCH_KEYWORD	if key doesn't exist in data base
      other XSTATUS value if other error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_GetKeyword (
			_in_	XKEYWORDS_HANDLE	keywords_handle,
			_in_	XKEYWORDS_KEY		*p_keyword_key,
			_out_	XKEYWORDS_DATA		*p_keyword_data);
/*!<
  \Description: gets the data associated with a given keyword key
  \Parameters:
      \- keywords_handle :IN   a handle to the keyword view
      \- p_keyword_key	: IN   a key uniquely identifying the requested data
      \- p_keyword_data	: OUT  the data associated with the provided key. In case
						  of failure data will be invalid.
  \Returns:
      XSTATUS_OK             upon successful completion
      XKEYWORDS_ERR_NO_SUCH_KEYWORD	if key doesn't exist in data base
	  other XSTATUS value if other error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XKEYWORDS_SetFilterSortData(
			_in_ XKEYWORDS_HANDLE		keywords_handle,
			_in_ XKEYWORDS_FILTER_DATA	*p_filter_data,
			_in_ XKEYWORDS_SORT_DATA	*p_sort_data);
/*!<
  \Description: Filters and sorts the keyword view according to the cretiria
	given in the filter and sort data

          NOTE: This function modifies the context of the view handle.
  \Parameters:
      \- keywords_handle	: IN	The handle for the view to be sorted.
      \- p_filter_data		: IN	Pointer to the filtering data.
	  \- p_sort_data		: IN	Pointer to the sorting data.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS  XKEYWORDS_FindNextInView (
			_in_  XKEYWORDS_HANDLE	keywords_handle,
			_in_  XKEYWORDS_KEY		*p_prev_keyword_key,
			_out_ XKEYWORDS_KEY		*p_next_keyword_key,
			_out_ XKEYWORDS_DATA	*p_next_keyword_data) ;
/*!<
  \Description: Iterates over a given keyword view
  \Parameters:
      \- keywords_handle	: IN   The handle of the view to be iterated
      \- p_prev_keyword_key	: IN   a key identifying where the iterator should start
                                   for the first entry use the invalid key.
      \- p_next_keyword_key	: OUT  the key after pPrev_keyword_key in the view identified by
                                   keywords_handle. In case  of failure key will be invalid.
	  \- p_next_keyword_data: OUT  the data after pPrev_keyword_key in the view identified by
                                   keywords_handle. In case of failure data will be invalid.

  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if other error occured
\*===========================================================================*/


/*****************************************************************************/
/* General utility functions section */


/*===========================================================================*/
PKGFUNC XSTATUS XUTIL_DiskSizeInSeconds (_out_ XDURATION *pDuration);
/*!<
  \Description: Retrieves the disk size in seconds. This value is based on the assumed bitrate.
  \Parameters:
      \- pDuration  : OUT   The disk size in seconds.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XUTIL_DiskUsedSizeInSeconds (_out_ XDURATION *pDuration);
/*!<
  \Description: Returns the disk used size in seconds.  This value is based on the assumed bitrate.
  \Parameters:
      \- pDuration  : OUT   The disk size used in seconds.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS XUTIL_DiskFreeSizeInSeconds (_out_ XDURATION *pDuration);
/*!<
  \Description: Returns the disk free size in seconds. This value is based on the assumed bitrate.
  \Parameters:
      \- pDuration  : OUT   The disk free size in seconds.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskSizeInKB (_out_ XULONG *pSize);
/*!<
  \Description: Returns the disk size.
  \Parameters:
      \- pSize  : OUT   The size of the disk (in KB).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskFreeSizeInKB (_out_ XULONG *pSize);
/*!<
  \Description: Returns the free disk size.
  \Parameters:
      \- pSize  : OUT   The amount of free disk (in KB).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskUsedSizeInKB (_out_ XULONG *pSize);
/*!<
  \Description: Retrieves the used disk size.
  \Parameters:
      \- pSize : OUT  The amount of disk used (in KB).
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskFormat(void);
/*!<
  \Description: Executes a hard disk format.
  \Parameters:
      \- void :
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_Restart(void);
/*!<
  \Description: Causes the PSC to free all catalog handles and stop the current
 				playback and review buffer. This function can be used as a recovery action when the EPG crashes.
  \Parameters:
      \- void :
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XUTIL_GetCaHandleByCaServiceId (_in_ XDATA caServiceId, _out_ XDATA *pCaHandle);
/*!<
  \Description: Returns a handle for the CA record handle that corresponds to the given CA Service ID.
  \Parameters:
      \- caServiceId		: IN   The CA Service Id received from the Verifier.
      \- pCaHandle	    : OUT  The handle to the CA record handle that matches the CA Service ID.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XUTIL_GetVersionString (_out_ XSTRING version_string );
/*!<
  \Description: Returns the XTV PVR Services version string.
  \Parameters:
      \- version_string		: OUT   The XTV PVR Services version string.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskCleanUp(void);
/*!<
  \Description: Executes the Clean Up Process.
  \Parameters:
      \- void :
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_Delay(_in_ XULONG value);
/*!<
  \Description: Delay taks
  \Parameters:
      \- value : num of Delay - (millsec)
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

#endif      /* #ifndef _XTV1_037_H_ */

