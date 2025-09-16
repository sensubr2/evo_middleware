/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: CATALOG package functions (for PSC use only)

  ===========================================================================
  VSS file:    $Workfile: CTLG.h $    $Revision: 96 $
  VSS last change:    $Author: Snovogro $    $Date: 1/09/04 20:05 $    $Modtime: 1/09/04 19:50 $

\*****************************************************************************/

#ifndef CATALOG_P_H
#define CATALOG_P_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtv1_037.h"
#include "xtvser_common.h" /* For XMSG */
#include "ctlg_defines.h"
#include "ctlg_msp.h"
#include "ctlg_import.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#if ((XDEBUG_CONFIG_COMPILE_LEVEL+1u) > (XDEBUG_LEVEL_NONE+1u))	/* if some debug code needs to be generated */
	#define CATALOG_DEBUG_DISPLAY_INTERNAL(cat_handle,is_full) CATALOG_DisplayInternal(cat_handle,is_full)
	#define CATALOG_DEBUG_DISPLAY_PROG(cat_handle,prog_handle)	CATALOG_DisplayProg(cat_handle,prog_handle)
	#define CATALOG_DEBUG_SHORT_DISPLAY_PROP(cat_handle,prog_handle) 	CATALOG_ShortDisplayProg(cat_handle,prog_handle)
#else
	#define CATALOG_DEBUG_DISPLAY_INTERNAL(cat_handle,is_full)
	#define CATALOG_DEBUG_DISPLAY_PROG(cat_handle,prog_handle)
	#define CATALOG_DEBUG_SHORT_DISPLAY_PROP(cat_handle,prog_handle)
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

#ifdef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
#define XPVR_MAX_CONTEXTS 10
#endif

/* catalog xtv internal properties */


/* those properties should be obsolete after remove usage on XTV code */
#define XCATALOG_CONFIG_USE_BITMASK_PROPS /* Use bitmasks instead of Boolean properties */
#ifdef XCATALOG_CONFIG_USE_BITMASK_PROPS
#define 	E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY ((XCATALOG_PROP)78)
#define 	E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY ((XCATALOG_PROP)80)
#endif

/* If this enum has changed please correct type2str.c file */
typedef enum _E_XCATALOG_PROP_XTV
{
	E_XCATALOG_PROP_DST=XCATALOG_PROP_XTVSER_RANGE_START,	/*	|  XBOOL |	*/
	E_XCATALOG_PROP_TEMP_PLAYED_RB,				/*	|  XBOOL |	*/
	E_XCATALOG_PROP_LANG_NAME,					/*N | XUCHAR*|	Language descriptor (Max string size=3).*/
	E_XCATALOG_PROP_NEW,						/*  |  XBOOL |	Program newly added*/

//TODO: check if we can take this one off, (it is not used) E_XCATALOG_PROP_CANCELLED is used instead
	E_XCATALOG_PROP_CANCEL,						/*	|  XBOOL |	Program was in middle of recording and got cancel*/


	E_XCATALOG_PROP_DELETION_TIME_ENDED,		/*ER| XULONG |	When program is expired (seconds of XTIME).*/
	E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,		/*P | XULONG |	Record status (see internal E_INTERNAL_REC enum).*/
    E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED,    /*  |  XBOOL |	true if the event is waiting to be reschedule */
	E_XCATALOG_PROP_CONFLICT_EXISTS,			/*N	| XUCHAR |	Is the conflict resolved (if relevant).*/
	E_XCATALOG_PROP_LEAD_ID,					/*	| XULONG |	*/
	E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,	/*	| XULONG |	*/
	E_XCATALOG_PROP_RB_END_TIME_EVENT,			/*	| XULONG |	*/
#if !(defined CATALOG_SIM_EXPOSE_FILE_NAME || defined XTVSER_CONFIG_PROJECT_MOR)
	/* Expose E_XCATALOG_PROP_FILE_NAME on x37_prop.h only for PULLVOD simulation using Hard Disk  */
	E_XCATALOG_PROP_FILE_NAME,					/*	| XUCHAR*|	XFILE_NAME_MAX_LEN*/
#endif /* CATALOG_SIM_EXPOSE_FILE_NAME */
    E_XCATALOG_PROP_RB_ID,                      /*  | XUCHAR |  id of the RB or RB_ID_ILLEGAL if the event is not RB event (support for multiple review buffers) */
    E_XCATALOG_PROP_FG_DEST_ID,             /*  | XULONG |  Destination ID, for FG recordings or XPVR_DEST_ID_ILLEGAL if the event is not a foreground recording */
    E_XCATALOG_PROP_FG_DEST_XLOCATOR,            /*  | XLOCATOR (data) |  virtual prop, read only, getting this prop using getPropData returns the XLOCATOR assosiated with the event E_XCATALOG_PROP_FG_DEST_ID
                                                (if the event is not a FG recording XDATA.length = 0) */
	E_XCATALOG_PROP_INTERNAL_REMIND_STATUS,		/*	| XULONG |	*/
	E_XCATALOG_PROP_TEMP_SRB,					/*	|  XBOOL |	*/
    E_XCATALOG_PROP_IS_TEMP_BACKGROUND,         /*  | XBOOL  |  TRUE while converting the event from foreground to background recording */
    E_XCATALOG_PROP_TEMP_CLIENT_ID,             /*  | XULONG |  id of the client that moved the event to temp status (raise the temp flag) */
    E_XCATALOG_PROP_RECORD_STATE,               /*  | XUCHAR |  record status (internal) */

	E_XCATALOG_PROP_PPVMAN_ID,					/*	| XULONG |	*/
	E_XCATALOG_PROP_DELETE_STRATEGY,			/*	| XULONG |	*/
	E_XCATALOG_PROP_RB_RECORD_START_POSITION,	/*	| XULONG |	*/
    E_XCATALOG_PROP_RECORD_END_GT_OFFSET,       /*	| XULONG |	the offset from the start of the file where the EGT occur */
    E_XCATALOG_PROP_RECORD_START_REX_OFFSET,    /*	| XULONG |	the offset from the start of the file where the SREX occur */
    E_XCATALOG_PROP_RECORD_END_REX_OFFSET,      /*	| XULONG |	the offset from the start of the file where the EREX occur */

#ifdef RECORD_EXTENSIONS
	E_XCATALOG_PROP_START_TIME_EXTENDED,		/*	| XULONG |	internal start time includes start record extension */
	E_XCATALOG_PROP_DURATION_EXTENDED,			/*	| XULONG |	internal duration includes start and end record extensions */
#endif
	E_XCATALOG_PROP_PED,				/* RW | XULONG	| PIP expiration date - program must be CA converted before that date */
	E_XCATALOG_PROP_IS_RE_PURCHASABLE,		/* RW | XBOOL	| is this event can be repurchase = ("keep until med" in sky) */
	E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,		/* RW | XBOOL	| will i delete this event immediately or should i recalc the expiration date */


/* PECM conversion properties */
	E_XCATALOG_PROP_PECM_STATE,					/*  | XUCHAR |  internal state of PECM conversion for an event */
	E_XCATALOG_PROP_RETRY_TIME,					/*  | XULONG |  time, when new conversion retry should occur */

	E_XCATALOG_PROP_IS_TO_BE_REMOVED,              /*  RW | XBOOL |  mark program to be removed */

	E_XCATALOG_PROP_SPECIAL_MSG_OLD_DONT_USE,  /* RW | XSTRING | DONT USE THIS PROP !!
											   the old SPECIAL_MSG was 41 bytes. instead now its 257 bytes.
											   this is the old 41 bytes and it is obsolete.
											   this prop is only used by the ctlg upgrade func to copy the
											   old content to the new place in the DB. */
	/* project-specific properties */

#ifdef XCATALOG_CONFIG_USE_BITMASK_PROPS
	E_XCATALOG_PROP_UPDATES_TEMPORARY,
	E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY,
#endif
	E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,		/*  |  XBOOL |  */
#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)
	E_XCATALOG_PROP_IS_EIT_ARRIVED,					/*  |  XBOOL |  */

#define SKY_TEMPORARY_PROPERTIES

/*Temporary properties is declared for support backward compatibility for Sky+
They may be removed in the NEXT version of the system.*/
#ifdef SKY_TEMPORARY_PROPERTIES
	E_XCATALOG_PROP_NETWORK_ID_TEMPORARY,			/* ??? | XUSHORT|																			  */
	E_XCATALOG_PROP_TRANSPORT_ID_TEMPORARY,			/* ??? | XUSHORT|																			  */
	E_XCATALOG_PROP_SERVICE_ID_TEMPORARY,			/* ??? | XUSHORT|																			  */
#endif

#endif
	E_XCATALOG_PROP_STRATEGY_BACKGROUND,			/*	|  XBOOL |	*/

	/*whether the schedule info is valid or not*/
	E_XCATALOG_PROP_SCHEDULE_INFO_IS_INVALID,		/*  |  XBOOL |  */

	E_XCATALOG_PROP_RB_BOOKING_STATUS, /* General | XULONG | RB event booking status. Value is relevant only event is
									   RB_UseRbEventStatus() returns XTRUE*/
//tmp- virtual property to calculate new event status
	E_XCATALOG_PROP_EVENT_BOOKING_STATUS, /* General | XULONG | Virtual property for calculating event booking status */

	//tmp for PDl builds. property moved to x37.
#ifndef E_XCATALOG_PROP_IS_QUOTA_RESERVED
	E_XCATALOG_PROP_IS_QUOTA_RESERVED, /* PDL | XBOOL | Whether amount of quota is reserved for that item.
									   Set by RCM only after checking that there enough disk space for the item. */
#endif /* E_XCATALOG_PROP_IS_QUOTA_RESERVED */

	E_XCATALOG_PROP_FULL_FILE_PATH,				/* EXTERNAL DISK | XUCHAR*|	XFILE_FULL_PATH_NAME_MAX_LEN */

	E_XCATALOG_PROP_EXTENDED_EVENT_INFO_ADDITIONAL, /* General | XDATA | XINFO_EXTENDED_INFO_PROP_2_LEN = 3072 bytes
													To store the extended event info of 4kBytes the additional 3 Kbytes is stored in this prop */
	E_XCATALIOG_PROP_ACTUAL_BODY_START_TIME,			/*| XULONG |  The accurate time when body program started (seconds in UTC)*/

	/* XTVSER_FEATURE_BDL properties */
	E_XCATALOG_PROP_CE_POSITION_IN_TE,			/* BDL | XUSHORT | Position in broadcast order of CE within TE, where 0 is the first CE within the TE. */
	E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE,	/* BDL | XUSHORT | Expected size of BDL content in bytes modulo 1024. */
	E_XCATALOG_PROP_BDL_MGR_STATUS, 			/* BDL | XULONG | Private status bits for use by BDL manager. */
	E_XCATALOG_PROP_LAST_TRANMISSION_TIME,			/* BDL | ULONG | Last time the content can be transmitted */
	E_XCATALOG_PROP_PARTIAL_CHUNK_POLICY,			/* BDL | ULONG | Enum-E_INTERNAL_PARTIAL_CHUNK_POLICY -The policy for deciding whether a chunk is partially recorded */
	E_XCATALOG_PROP_IS_DATA_CONTENT,				/* BDL | XBOOL |  Indicates content of the asset is data and not A/V */

	/* end */
	E_XCATALOG_PROP_INTERNAL_LAST				/*  Last element in XCATALOG internal properties */
}E_XCATALOG_PROP_XTV;

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
#define E_XCATALOG_PROP_INT_LAST_IN_ARRAY E_XCATALOG_PROP_IMPEXP_LAST_IN_ARRAY+54
#endif


/*****************************************************************************/
/* module XSTATUS codes */

#define XSTATUS_CLIENT_ALREADY_SET 100
#define XSTATUS_WRONG_CONTEXT      101
#define XSTATUS_FILE_DOESNT_EXIST      102

/* old version of xtv1_037.h catalog error codes - to be removed when all names are converted */
#define E_CATALOG_INVALID_PARAMS XCATALOG_ERR_INVALID_PARAMS
#define E_CATALOG_NULL_POINTER XCATALOG_ERR_NULL_POINTER
#define E_CATALOG_DB_FULL XCATALOG_ERR_DB_FULL
#define E_CATALOG_CANT_SET_PROP XCATALOG_ERR_CANT_SET_PROP

#define W_CATALOG_PROP_UNINIT XCATALOG_WARN_PROP_UNINIT
#define W_CATALOG_WAIT_STOP_RECORD XCATALOG_WARN_WAIT_STOP_RECORD
#define W_CATALOG_WAIT_STOP_PLAY XCATALOG_WARN_WAIT_STOP_PLAY
#define W_CATALOG_PROGRAM_ALREADY_EXIST XCATALOG_WARN_PROGRAM_ALREADY_EXIST

/* Client is already set for this catalog. */
#define E_CATALOG_CLIENT_ALREADY_SET X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_CLIENT_ALREADY_SET,"")
/* There is no such catalog handle open. */
#define E_CATALOG_NO_SUCH_HANDLE X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_NO_MATCH,"")
/* Closing catalog from context different than the one it was opened. */
#define CATALOG_ERR_WRONG_CONTEXT X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_WRONG_CONTEXT,"")
/* requesting file name for a program that doesn't have any file attached */
#define XCATALOG_ERR_FILE_DOESNT_EXIST X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_FILE_DOESNT_EXIST,"")


/* diffrent find failures from db*/
#define W_CATALOG_DIDNT_FIND_FIRST			XINFO_ERR_NO_SUCH_PROG
#define W_CATALOG_DIDNT_FIND_NEXT			XINFO_ERR_NO_SUCH_PROG

/* In case using a handle pointing to non-valid entry. */
#define W_CATALOG_NO_SUCH_PROG				XINFO_ERR_NO_SUCH_PROG
#define W_CATALOG_NO_INDEX					DB_ERR_NO_REC

/*to many program handles are used*/
#define E_CATALOG_TO_MANY_PROG_HANDLES		DB_ERR_HANDLE_FAIL


/*****************************************************************************/
/* commit type */

typedef enum _E_COMMIT_TYPE {
	E_COMMIT_ADD=1,
	E_COMMIT_DEL,
	E_COMMIT_CHANGE_SORT,
	E_COMMIT_CHANGE_FILTER
} E_COMMIT_TYPE;

/*****************************************************************************/

typedef enum _E_DEL_STRATEGY {
	E_DEL_STRATEGY_DEL_CA		= 0x01,
	E_DEL_STRATEGY_CANCEL_SRB		= 0x02,   /* only perform partial delete if RB */
	E_DEL_STRATEGY_IGNORE_RUNNING	= 0x04,   /* delete even if program is running */
	E_DEL_STRATEGY_DELETE_CONTENT	= 0x08,   /* delete content only for the entry */
	E_DEL_STRATEGY_RB_FULL_DELETE	= 0x10,    /* full delete even if RB event*/
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	E_DEL_STRATEGY_CANCEL_CSER = 0x20	 /* Perform partial delete if it is prime time */
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
} E_DEL_STRATEGY;

/* the default PSC delete strategy */
#define CATALOG_DEFAULT_DELETE_STRATEGY  E_DEL_STRATEGY_DEL_CA


/*****************************************************************************/
/* event internal status values for various strategies */

typedef enum E_INTERNAL_REC_ {
	E_INTERNAL_REC_NONE,
	E_INTERNAL_REC_TO_RECORD,
	E_INTERNAL_REC_START_REQ,
	E_INTERNAL_REC_RECORDING,
	E_INTERNAL_REC_STOP_REQ,
	E_INTERNAL_REC_RECORDED,
	E_INTERNAL_LIVE_CHANNEL
#ifdef ENABLE_LP64_SUPPORT
    ,E_INTERNAL_REC_64BIT_LAST = 0xFFFFFFFFFFFFFFFFUL
#endif /* ENABLE_LP64_SUPPORT */
}E_INTERNAL_REC;

typedef enum E_INTERNAL_REMIND_ {
	E_INTERNAL_REM_NONE,
	E_INTERNAL_REM_TO_REMIND,
	E_INTERNAL_REM_REMINDED
#ifdef ENABLE_LP64_SUPPORT
    ,E_INTERNAL_REM_64BIT_LAST = 0xFFFFFFFFFFFFFFFFUL
#endif /* ENABLE_LP64_SUPPORT */
}E_INTERNAL_REMIND;

#ifdef RECORD_EXTENSIONS
/*****************************************************************************/
/* REX status of a program */
typedef enum E_XCATALOG_REX_STATE_ {
	E_XCATALOG_REX_STATE_UNDEF = 0,
	E_XCATALOG_REX_STATE_START,
	E_XCATALOG_REX_STATE_MIDDLE, /* i.e. during recording */
	E_XCATALOG_REX_STATE_END
} XCATALOG_REX_STATE;

/*****************************************************************************/
#endif

#define CATALOG_MAX_NAME_SIZE XCATALOG_MAX_HANDLE_DESC_NAME

#define CATALOG_ALL_CACHED_DATA 0


/*****************************************************************************/

typedef struct CATALOG_LINKED_INFO_ {
	XLOCATOR_EVENT event_locator;
	XTIME start_time;
	XDURATION duration;

	XBOOL is_cached_valid;
	MW_CACHED_PRIVATE_DATA cached_data;
	XBOOL is_extended_valid;
	MW_EXTENDED_PRIVATE_DATA extended_data;
} CATALOG_LINKED_INFO;


typedef struct _CATALOG_BUNCH_DATA_TYPES
{
	XCATALOG_PROP xcat_prop;
	union
	{
		XBOOL 	*boolPtr;
		XCHAR 	*charPtr;
		XUCHAR  *ucharPtr;
		XCHAR 	*charStringPtr;
		XSHORT 	*shortPtr;
		XUSHORT *ushortPtr;
		XLONG 	*longPtr;
		XULONG 	*ulongPtr;
		XDATA 	*udata;
	}u;
}CATALOG_BUNCH_DATA_TYPES,*PCATALOG_BUNCH_DATA_TYPES;

/*****************************************************************************/
/* program update flags */

typedef enum F_UPDATE_ {
	F_UPDATE_SCHED=0,		/*SCHEDULER needs to be updated*/
	F_UPDATE_SEMS,		/*SEMS needs to be updated*/
	F_UPDATE_PPV,			/*program is PPV*/
	F_UPDATE_DEL,			/*program needs to be deleted (after we stopped recording it)*/
    F_UPDATE_NEW,         /*program newly added*/   /* MULTI CLIENT */
    F_UPDATE_DISAPP,      /*program dissappeared (SEMS message)*/
	F_UPDATE_TEMP,		/*program is temporary*/
	F_UPDATE_CANCEL		/*program was in middle of recording and got cancel*/
} F_UPDATE;

/* macros to set/clear the above bits */

#define UPDATE_DEFAULT (0)

#define UPDATE_SET_SCHED(val)		X_SET_BIT(val,F_UPDATE_SCHED)
#define UPDATE_SET_SEMS(val)		X_SET_BIT(val,F_UPDATE_SEMS)
#define UPDATE_SET_PPV(val)			X_SET_BIT(val,F_UPDATE_PPV)
#define UPDATE_SET_DEL(val)			X_SET_BIT(val,F_UPDATE_DEL)
#define UPDATE_SET_NEW(val)         X_SET_BIT(val,F_UPDATE_NEW)  /* MULTI CLIENT */
#define UPDATE_SET_DISAPP(val)      X_SET_BIT(val,F_UPDATE_DISAPP)
#define UPDATE_SET_TEMP(val)		X_SET_BIT(val,F_UPDATE_TEMP)
#define UPDATE_SET_CANCEL(val)		X_SET_BIT(val,F_UPDATE_CANCEL)

#define UPDATE_CLR_SCHED(val)		X_CLR_BIT(val,F_UPDATE_SCHED)
#define UPDATE_CLR_SEMS(val)		X_CLR_BIT(val,F_UPDATE_SEMS)
#define UPDATE_CLR_PPV(val)			X_CLR_BIT(val,F_UPDATE_PPV)
#define UPDATE_CLR_DEL(val)			X_CLR_BIT(val,F_UPDATE_DEL)
#define UPDATE_CLR_NEW(val)         X_CLR_BIT(val,F_UPDATE_NEW)  /* MULTI CLIENT */
#define UPDATE_CLR_DISAPP(val)      X_CLR_BIT(val,F_UPDATE_DISAPP)
#define UPDATE_CLR_TEMP(val)		X_CLR_BIT(val,F_UPDATE_TEMP)
#define UPDATE_CLR_CANCEL(val)		X_CLR_BIT(val,F_UPDATE_CANCEL)

#define UPDATE_IS_SCHED(val)		X_IS_BIT_SET(val,F_UPDATE_SCHED)
#define UPDATE_IS_SEMS(val)			X_IS_BIT_SET(val,F_UPDATE_SEMS)
#define UPDATE_IS_PPV(val)			X_IS_BIT_SET(val,F_UPDATE_PPV)
#define UPDATE_IS_DEL(val)			X_IS_BIT_SET(val,F_UPDATE_DEL)
#define UPDATE_IS_NEW(val)          X_IS_BIT_SET(val,F_UPDATE_NEW)   /* MULTI CLIENT */
#define UPDATE_IS_DISAPP(val)       X_IS_BIT_SET(val,F_UPDATE_DISAPP)
#define UPDATE_IS_TEMP(val)			X_IS_BIT_SET(val,F_UPDATE_TEMP)
#define UPDATE_IS_CANCEL(val)		X_IS_BIT_SET(val,F_UPDATE_CANCEL)


/*****************************************************************************/

/* program conflict flags */

typedef XUCHAR       X_CONFLICT_FLAGS;  /* bit mask of the values below */

typedef enum {
	F_E_RESERVED_1                  =0,		/* this was F_E_CONFLICT_HIDDEN and was moved to RCM */
	F_E_TEMP_SRB					=1,		/*is the program save RB program - before check conflicts*/
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	F_E_CA_ENTITLED					=2,		/*is the program entitled according to CA rules */
#endif
	F_E_PURCHASE_PACKET_VALID		=3,		/* is PIPs info are valid */
	F_E_IS_CANCELLED				=4,		/* event was cancelled */
	F_E_IS_PARENTAL_LOCK			=5,		/* event needs parental lock to access */
	F_E_IS_RADIO_SERVICE			=6,		/* event is on a radio service - currently supported only for MR programs */
	F_E_MULTI_PART					=7		/* multi part event */
} F_E_CONFLICT_FLAGS;

#define CONFLICT_FLAGS_SET_TEMP_SRB(val)	X_SET_BIT(val,F_E_TEMP_SRB)
#define CONFLICT_FLAGS_SET_PURCHASE_PACKET_VALID(val)	X_SET_BIT(val,F_E_PURCHASE_PACKET_VALID)
#define CONFLICT_FLAGS_SET_PARENTAL_LOCK(val)	X_SET_BIT(val,F_E_PARENTAL_LOCK)
#define CONFLICT_FLAGS_SET_RADIO_SERVICE(val)	X_SET_BIT(val,F_E_RADIO_SERVICE)

#define CONFLICT_FLAGS_CLR_TEMP_SRB(val)	X_CLR_BIT(val,F_E_TEMP_SRB)
#define CONFLICT_FLAGS_CLR_PURCHASE_PACKET_VALID(val)	X_CLR_BIT(val,F_E_PURCHASE_PACKET_VALID)
#define CONFLICT_FLAGS_CLR_PARENTAL_LOCK(val)	X_CLR_BIT(val,F_E_PARENTAL_LOCK)
#define CONFLICT_FLAGS_CLR_RADIO_SERVICE(val)	X_CLR_BIT(val,F_E_RADIO_SERVICE)

#define CONFLICT_FLAGS_IS_TEMP_SRB(val)		X_IS_BIT_SET(val,F_E_TEMP_SRB)
#define CONFLICT_FLAGS_IS_PURCHASE_PACKET_VALID(val)	X_IS_BIT_SET(val,F_E_PURCHASE_PACKET_VALID)
#define CONFLICT_FLAGS_IS_PARENTAL_LOCK(val)	X_IS_BIT_SET(val,F_E_PARENTAL_LOCK)
#define CONFLICT_FLAGS_IS_RADIO_SERVICE(val)			X_IS_BIT_SET(val,F_E_RADIO_SERVICE)

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV

#define CONFLICT_FLAGS_SET_CA_ENTITLED(val)				X_SET_BIT(val,F_E_CA_ENTITLED)
#define CONFLICT_FLAGS_IS_CA_ENTITLED(val)				X_IS_BIT_SET(val,F_E_CA_ENTITLED)
#define CONFLICT_FLAGS_CLR_CA_ENTITLED(val)				X_CLR_BIT(val,F_E_CA_ENTITLED)

#endif	/*XTVSER_CONFIG_PROJECT_DIRECTV*/

/*****************************************************************************/
/* XRECORD_REASON update policy */
typedef enum _XREC_REASON_POLICY {
	E_XREC_REASON_POLICY_UNDEF = 0,
	E_XREC_REASON_POLICY_DEFAULT,			/* as defined in RecResDefPolicy */
	E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK,	/* keep first non-OK reason */
	E_XREC_REASON_POLICY_KEEP_LAST_NON_OK,	/* keep the last non-OK reason */
	E_XREC_REASON_POLICY_OVERRIDE,			/* override current reason with the given one, even if it's OK */
	E_XREC_REASON_POLICY_LAST				/* dummy value */
} XREC_REASON_POLICY;

/*****************************************************************************/
/* DVB standard text emphasize start/end characters */

#define DVB_EMPHASIZE_START		(0x86) /* used to identify the begining of sort string */
#define DVB_EMPHASIZE_START2	(0x09) /* another char used to identify the begining of sort string */
#define DVB_EMPHASIZE_END	(0x87) /* used to identify the end of sort string */


/*****************************************************************************/
/* XTV Catalog filter and sort functions */


/* XTV Catalog filter functions */
#define	E_XFILTER_CACONVERT ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 0)) /*!< @brief Filters in events that needs conversion */
#define	E_XFILTER_EXPIRED ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 1)) /*!< @brief Filters in events with valid expiration date */
#define	E_XFILTER_PSC_RCM_RECORD_STATES ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 2)) /*!< @brief Filter for the record states catalog */
#define	E_XFILTER_SCHEDULER ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 3)) /*!< @brief Filter Function to get scheduled next programs */
#define	E_XFILTER_SEMS ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 4)) /*!< @brief Filter in all programs which needs to be in SEMS */
#define	E_XFILTER_ADD_REVIEW_BUFFER ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 5)) /*!< @brief Filter for add RB item process */
#define	E_XFILTER_REVIEW_BUFFER_AND_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 6)) /*!< @brief Filter in programs marked as review buffer and had foreground startegy */

#ifdef CATALOG_TEST
#define	E_XFILTER_TEST_2STR ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 7)) /*!< @brief ... */
#endif /* CATALOG_TEST */

#define	E_XFILTER_XPVR ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 8)) /*!< @brief: Filter in all programs that are relevant to XPVR module*/
#define	E_XFILTER_PSCHED ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 9)) /*!< @brief Filter in all programs that are relevant to PSCHED module */
//tmp for PDL compilation, need to remove when moving to x37 seeprated version.
#ifndef E_XFILTER_STRATEGY_CIMP
#define	E_XFILTER_STRATEGY_CIMP ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 10))
#endif /* E_XFILTER_STRATEGY_CIMP */

#define	E_XFILTER_FILE_NAME_EXIST ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 11)) /*!< @brief Filter in programs which have not empty file name property*/
#define	E_XFILTER_PPVMAN_ID_EXIST ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 12)) /*!< @brief Filter in programs which have not PPVMAN_ILLEGAL_ID*/

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
#define E_XFILTER_SCHEDULERR ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 13)) /*!< @brief Filter in programs which have not PPVMAN_ILLEGAL_ID*/
#define E_XFILTER_PSCRCM ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 14))
#define E_XFILTER_SEMS_DISAPPEARED ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 15))
#define E_XFILTER_RB_AND_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 16))
#endif
#ifdef XTVSER_FEATURE_HDD_EXTENDER
#define E_XFILTER_EXTERNAL_DEVICE_SPECIFIC_RECORD ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 17)) /*!<@brief Filter in events with specific device handle*/
#endif
#define E_XFILTER_FILENAME_EXIST_FULL_DB ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_INTERNAL_RANGE_START + 18))

/* XTV Catalog sort functions */

#define 	   	E_XSORT_CACONVERT ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_INTERNAL_RANGE_START + 0)) /*!< @brief Sorts events to be converted */
#define 	   	E_XSORT_EXPIRED ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_INTERNAL_RANGE_START + 1)) /*!< @brief Sort catalog by expiration date */
#define 	   	E_XSORT_SCHEDULER_NEXT ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_INTERNAL_RANGE_START + 2)) /*!< @brief Sort the programs so that next program to schedule comes first */
#define 	   	E_XSORT_PROGRAM_ID ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_INTERNAL_RANGE_START + 3)) /*!< @brief Sort the programs by prog_id */
#define 	   	E_XSORT_LOCATOR ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_INTERNAL_RANGE_START + 4)) /*!< @brief Sort the programs by locator */
#define 	   	E_XSORT_FILE_NAME ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_INTERNAL_RANGE_START + 5)) /*!< @brief Sort the programs by file name */
#define 	   	E_XSORT_PPVMAN_ID ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_INTERNAL_RANGE_START + 6)) /*!< @brief Sort the programs by ppvman ID (E_XCATALOG_PROP_PPVMAN_ID) */

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
#define 	   	E_XSORT_EXPRIED ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_INTERNAL_RANGE_START + 7)) /*!< @brief Sort the programs by ppvman ID (E_XCATALOG_PROP_PPVMAN_ID) */
#define 	   	E_XSORT_PSCRCM_RECORDSTATE ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_INTERNAL_RANGE_START + 8)) /*!< @brief Sort the programs by ppvman ID (E_XCATALOG_PROP_PPVMAN_ID) */
#define 	   	E_XSORT_SCHEDULER ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_INTERNAL_RANGE_START + 9)) /*!< @brief Sort the programs by ppvman ID (E_XCATALOG_PROP_PPVMAN_ID) */
#endif

#define         E_XSORT_UPID ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_INTERNAL_RANGE_START + 10)) /*!< @brief Sort the programs by crid, used for ads */




/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Initialize DataBase and all other catalog resources.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC  XSTATUS CATALOG_Init (void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Terminate the catalog (should term DataBase ,etc).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC  XSTATUS CATALOG_Term (void);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Receive internal messages
    @param[in]  msg
    @param[out] b_used
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CATALOG_ReceiveMessage (XMSG *msg,
										XBOOL *b_used);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Adds a new item to the supplied catalog handle.
    @param[in] cat_handle     The handle for the catalog. {HANDLE}
    @param[out] pProg_handle  Pointer to the handle for the new item.
    @param[in] pEvent_ref     Pointer to an identifier for the event within the schedule.
    @param[in] pTime          Pointer to the scheduled start time for the event.
    @param[in] duration       The duration of the event.
    @param[in] strategy       The booking strategy.
    @param[in] pvrRbHandle		Handle of PVR review buffer
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XCATALOG_AddItem(), XCATALOG_FinishProcess(), XCATALOG_FinishProcessAll()

 	The new item is added as a temporary item until XCATALOG_FinishProcess() is called.
*/
PUBFUNC XSTATUS CATALOG_AddItemInternal (_in_  XCATHANDLE			cat_handle,
										 _out_ XPROGHANDLE			*pProg_handle,
										 _in_  XLOCATOR_EVENT		*pEvent_ref,
										 _in_  XTIME				*pTime,
										 _in_  XDURATION			duration,
										 _in_  XBOOKING_STRATEGY	strategy,
                                         _in_  XPVR_RB_HANDLE		pvrRbHandle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Set the cached MW data for the program handle given.
    @param[in]	cat_handle	The handle for the catalog {HANDLE}
    @param[in]	prog_handle	The handle of the item to be updated
    @param[in]	pData		The new mw cached data for that program.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XSTATUS_PARAM_ERROR    If one of the parameters was incorrect.
    @return Other #XSTATUS value otherwise.
    @see
*/
PUBFUNC XSTATUS XCATALOG_SetCachedData(_in_ XCATHANDLE cat_handle,
                                       _in_ XPROGHANDLE prog_handle,
                                       _in_ const MW_CACHED_PRIVATE_DATA *pData);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Set the extended MW data for the program handle given.
    @param[in]	cat_handle	The handle for the catalog {HANDLE}
    @param[in]	prog_handle	The handle of the item to be updated
    @param[in]	pData		The new mw extended data for that program.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XSTATUS_PARAM_ERROR    If one of the parameters was incorrect.
    @return Other #XSTATUS value otherwise.
    @see
*/
PUBFUNC XSTATUS XCATALOG_SetExtendedData(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
                                         _in_ const MW_EXTENDED_PRIVATE_DATA *pData);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieve the cached MW data for the program handle given.
    @param[in]	cat_handle	The handle for the catalog {HANDLE}
    @param[in]	prog_handle	The handle of the program
    @param[out]	pData		The mw cached data for that program.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XSTATUS_PARAM_ERROR    If one of the parameters was incorrect.
    @return Other #XSTATUS value otherwise.
    @see
*/
PUBFUNC XSTATUS XCATALOG_GetCachedData(_in_ XCATHANDLE cat_handle,
                                       _in_ XPROGHANDLE prog_handle,
                                       _out_ MW_CACHED_PRIVATE_DATA *pData) ;
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieve the extended MW data for the program handle given.
    @param[in]	cat_handle	The handle for the catalog {HANDLE}
    @param[in]	prog_handle	The handle of the program
    @param[out]	pData		The mw extended data for that program.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XSTATUS_PARAM_ERROR    If one of the parameters was incorrect.
    @return Other #XSTATUS value otherwise.
    @see
*/
PUBFUNC XSTATUS XCATALOG_GetExtendedData(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
                                         _out_ MW_EXTENDED_PRIVATE_DATA *pData );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Set a data property for the program handle given.
    @param[in]	cat_handle	The handle for the catalog {HANDLE}
    @param[in]	prog_handle	The handle of the item to be updated
    @param[in]	prop_num	The property to set.
    @param[in]	data		The new data for that property.
    @param[in]	do_commit	If to commit the change.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_SetPropDataInternal(XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XCATALOG_PROP prop_num,
											 XCDATA *data,
											 XBOOL do_commit _in_) ;
/*==========================================================================*/


/*===========================================================================*/
/** @brief Sets a null-terminated string property for the specified program handle.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle   The handle for the item to be updated.
    @param[in] prop_num      The property to set.
    @param[in] str	The new data for that property.
	@param[in] do_commit	If to commit the change.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 	XCATALOG_GetPropString(), XCATALOG_SetPropBool(),XCATALOG_SetPropData(),
  		XCATALOG_SetPropNumber()
*/
PUBFUNC XSTATUS CATALOG_SetPropStringInternal(XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XCATALOG_PROP prop_num,
											  XUCHAR *str,
											  XBOOL do_commit);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Set a numeric property for the program handle given.
    @param[in]	cat_handle	The handle for the catalog {HANDLE}
    @param[in]	prog_handle	The handle of the item to be updated
    @param[in]	prop_num	The property to set.
    @param[in]	val			The new value for that property.
    @param[in]	do_commit	If to commit the change.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_SetPropNumberInternal (XCATHANDLE cat_handle _in_,
											   XPROGHANDLE prog_handle _in_,
											   XCATALOG_PROP prop_num _in_,
											   XULONG val _in_,
											   XBOOL do_commit _in_);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Set a boolean property for the program handle given.
    @param[in]	cat_handle	The handle for the catalog {HANDLE}
    @param[in]	prog_handle	The handle of the item to be updated
    @param[in]	prop_num	The property to set.
    @param[in]	val			The new value for that property.
    @param[in]	do_commit	If to commit the change.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_SetPropBooleanInternal(XCATHANDLE cat_handle _in_,
                                               XPROGHANDLE prog_handle _in_,
                                               XCATALOG_PROP prop_num _in_,
                                               XBOOL val _in_,
                                               XBOOL do_commit _in_);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Set a XI64 property for the program handle given.
@param[in]	cat_handle	The handle for the catalog {HANDLE}
@param[in]	prog_handle	The handle of the item to be updated
@param[in]	prop_num	The property to set.
@param[in]	pVal			The new value for that property.
@param[in]	do_commit	If to commit the change.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see
*/
PUBFUNC XSTATUS CATALOG_SetPropXI64Internal(XCATHANDLE cat_handle _in_,
											   XPROGHANDLE prog_handle _in_,
											   XCATALOG_PROP prop_num _in_,
											   XI64*	pVal _in_,
											   XBOOL do_commit _in_);
/*==========================================================================*/
/*===========================================================================*/
/** @brief  Really delete a program from the PSC. If program is currently
				during record or playback, function will return
				W_CATALOG_WAIT_STOP_RECORD / W_CATALOG_WAIT_STOP_PLAY.
		  \NOTE The caller of this function must be aware of the fact that the
		        actual deletion of the event may only occur at a later point in
				time (for example, if the event is a RB event and the RB is
				still running); and until that occurs, the event could be
				rebooked. Therefore, the record should be left in a consistent
				state, even though it is "being deleted".
    @param[in]	cat_handle	The handle for the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the item to be deleted.
    @param[in]	delete_strategy	Strategy of deletion.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_CommitDeleteItemInternal(XCATHANDLE cat_handle,
												  XPROGHANDLE prog_handle,
												  XULONG delete_strategy);
/*==========================================================================*/


/*===========================================================================*/
/** @brief
    @param[in] cat_handle	catalogHandle {HANDLE}
    @param[in] addDelted	add to free size the marked to delete program
    @param[in] removeBooked	remove future booked programs
    @param[in] quota_id		free size is calculated for this quota
    @param[out]	size		size of program
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
XSTATUS CATALOG_ApproxedFreeQuotaInternal (XCATHANDLE cat_handle,
                                           XBOOL addDeleted,
                                           XBOOL removeBooked,
                                           XQUOTA_ID quota_id,
                                           XULONG *size);
/*==========================================================================*/

/*===========================================================================*/
//TBD-remove this function and get E_XCATALOG_PROP_SAVE_FROM_RB directly instead.
/*===========================================================================*/
/** @brief
    @param[in] hCatalog    The handle for the catalog.  {HANDLE}
    @param[in] hProgram
    @param[out] pbRecordRequested
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_IsSaveRequestFromRBInternal (_in_ XCATHANDLE    hCatalog ,
													 _in_ XPROGHANDLE hProgram ,
													 _out_ XBOOL	*pbRecordRequested);
/*===========================================================================*/

/*===========================================================================*/
/** @brief
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle
    @param[in] bTempSRB
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_SetTempSRBInternal (XCATHANDLE cat_handle _in_,
											XPROGHANDLE prog_handle _in_,
											_in_ XBOOL bTempSRB );
/*===========================================================================*/

/*===========================================================================*/
/** @brief
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[in] prog_handle
    @param[out] b_TempSaveReviewBuffer
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_IsTempSRBInternal (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XBOOL *b_TempSaveReviewBuffer);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Run the catalog (free threads) update all lists, and start runing up
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_Run (void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Run after time exist update scheduler
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_TimeArrived(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Delete all live paused and to delete programs from catalog
				Cleanup catalog from remains of previous runs
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_DeleteCleanup (void);
/*===========================================================================*/
#ifdef XTVSER_REDUCE_NW_QUOTA

/*===========================================================================*/
/** @brief Delete the entries in catalog which occupies more than TOTAL_RELEASED_SPACE in network Quota.
				Added if there is reduction in TOTAL_RELEASED_SPACE defined by client
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_ReduceQuotaSize(XQUOTA_ID	quota_id);
/*===========================================================================*/
#endif
/*===========================================================================*/
/** @brief Delete all files with failed status event.
                The entry in the catalog remains.
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_DeleteFailedAndHideEventsFile (void);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Is program going to be deleted soon (because its currentlly recording,playing)
    @param[in] cat_handle    The handle for the catalog.  {HANDLE}
    @param[out] is_to_del	Is program going to be deleted soon
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_IsToBeDeletedItem(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XBOOL *is_to_del);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Filter and sort catalog.if one of parameters is null,
				no action is done
				NOTE: calling this function twice will create
				filter1&filter2 working. to do only filter 2 ,one needs
				to call clean filter before calling this function again
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] filter	The filter function to filter with
    @param[in] sort		The sort function to sort with
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_FilterSort(XCATHANDLE cat_handle,
									filterFUNC filter,
									sortFUNC sort);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Get current filter and sort functions of catalog
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[out] filter		The filter function.
    @param[out] sort		The sort function.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_GetFilterSort (XCATHANDLE cat_handle,
									   filterFUNC *filter,
									   sortFUNC *sort);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Clean the current filter and/or sort
				(i.e. retrieve all programs in catalog, if you do that
				and refresh afterwards)
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] b_filter		If to clean filter
    @param[in] b_sort		If to clean sort
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_CleanFilterSort (XCATHANDLE cat_handle,
										 XBOOL b_filter,
										 XBOOL b_sort);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Find first in sort using pointer to functions
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] sortFUNC		sort function
    @param[out] prog_handle	 program handle
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_FindFirst (XCATHANDLE cat_handle,
									sortFUNC sort,
									XPROGHANDLE *prog_handle);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Find next using pointer to functions
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] sortFUNC		sort function
    @param[in] prog_old		last program handle
    @param[out] prog_new	new program handle
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_FindNext (XCATHANDLE cat_handle,
								   sortFUNC sort,
								   XPROGHANDLE prog_old,
								   XINFOPROGHANDLE *prog_new);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Find previous using pointer to functions
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] sortFUNC		sort function
    @param[in] prog_old		last program handle
    @param[out] prog_new	new program handle
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_FindPrev (XCATHANDLE cat_handle,
								  sortFUNC sort,
								  XPROGHANDLE prog_old,
								  XINFOPROGHANDLE *prog_new);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set changes in a loop to on or off
    @param[in] is_loop
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_SetChangesLoop (XBOOL is_loop _in_);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Is changes in a loop are on or off
    @param[out] is_loop
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_IsChangesLoop (XBOOL *is_loop);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Commit changes done in change loop
				When we have a loop that changes many events in the catalog,
				in order to avoid multiple updates during the loop,
				we turn this flag on, and do the changes, only after
				the update has finished.
				Do all the things that should be done after a change loop.
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_ChangeLoopCommit (XCATHANDLE cat_handle _in_);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Commit changes in catalog for one program
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] prog_handle
    @param[in] type
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS  CATALOG_CommitItem (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle,
									 E_COMMIT_TYPE type);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Is program hidden (shouldn't be seen by application).
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] prog_handle
    @param[out]	ishidden	is program hidden
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_IsHiddenItem  (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										XBOOL *ishidden);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Is program disappeared from SEMS
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] prog_handle
    @param[out]	is_disappeared	is program disappeared from SEMS
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_IsDisappearedItem  (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XBOOL *is_disappeared);


PUBFUNC XSTATUS CATALOG_IsTranscodeProgID (XPROGRAM_ID prog_id,
                                           XBOOL *isTranscodeId _out_);

/*===========================================================================*/

#ifdef RECORD_EXTENSIONS
/*===========================================================================*/
/** @brief Returns whether a recording is currently in recording extension.
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] prog_handle	The handle of the program.
    @param[out] pProgram_rex_state REX status of the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS XCATALOG_GetREXState (
					_in_ XCATHANDLE cat_handle,
					_in_ XPROGHANDLE prog_handle,
					_out_ XCATALOG_REX_STATE *pProgram_rex_state);
/*===========================================================================*/
 #endif


/*===========================================================================*/
/** @brief Return the global, catalog handle, filterd by E_XFILTER_BROADCAST filter
    @param[out] cat_handle	The handle of the catalog.  {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_GetHandle (XCATHANDLE *cat_handle);

/** @brief Compute estimations how much bitrate does a program
				of this kind takes.

				NOTE:

				this function can be implemented by adding this attribute
				to the catalog propertiies, or by doing somekind
				of computation (may be by using applictaion function)
				for example based on janers.
				Current implementation will be constant values.
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] prog_handle	The handle of the program.
    @param[out] max_bitrate
    @param[out] ave_bitrate
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_ComputeBitrates (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XULONG *max_bitrate,
											XULONG *ave_bitrate);
/*===========================================================================*/

/** @brief Open a catalog for PSC internal use.
    @param[out] cat_handle	The handle of the catalog.  {HANDLE}
    @param[in] filter	Filter function for filtering that catalog.
    @param[in] sort		Sort function for sorting that catalog.
    @param[in] cat_name Catalog name, should be maximum CATALOG_MAX_NAME_SIZE length.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_OpenPSCCatalog (XCATHANDLE *cat_handle,
										filterFUNC filter,
										sortFUNC sort,
										XUCHAR *cat_name);
/*===========================================================================*/

/** @brief Add linked event (from EIT info)
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] prog_handle	Program handle of head of linked event
    @param[in] info
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_AddLinkedEvent (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										CATALOG_LINKED_INFO *info);
/*===========================================================================*/

/** @brief Delete record file using catalog
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] prog_handle	Program handle
    @param[in] ignoreRB
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_deleteRecordFile (XCATHANDLE cat_handle _in_ ,
										  XPROGHANDLE prog_handle _in_,
										  XBOOL			ignoreRB);
/*===========================================================================*/
/*TBD move debug functions to internal catalog header and ctlg.h user will use only macros.*/
/*#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	*/ /* if some debug code needs to be generated */
/*===========================================================================*/
/** @brief display all events in catalog. FOR DEBUG PURPOSES ONLY.
@param[in] cat_handle    The handle for the catalog.  {HANDLE}
@param[in] is_full	     If to print full debug or short.
@return #XSTATUS_OK             Upon successful completion.
@return Other #XSTATUS value if an error occurred.
@see
*/
PUBFUNC XSTATUS CATALOG_DisplayInternal (XCATHANDLE cat_handle,
										 XBOOL is_full);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Display one program. FOR DEBUG PURPOSES ONLY.
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] prog_handle	The program handle
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_DisplayProg (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Display one program shortly. FOR DEBUG PURPOSES ONLY.
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[in] prog_handle	The program handle
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_ShortDisplayProg (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle);
/*============================================ ===============================*/
/* #endif*/ /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	*/
/*===========================================================================*/
/** @brief Size of catalog
				NOTE: same for all filters!!!
    @param[in] cat_handle	The handle for the catalog.  {HANDLE}
    @param[out] num			number of all events in catalog
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_GetSize(XCATHANDLE cat_handle,
								 XULONG *num);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Close all catalogs connected to a client. MULTI CLIENT
    @param[in]	clientID ID of a client to close catalogs for.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_CloseClientCatalogs(XCLIENT_ID clientID _in_);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get booking client for that item.
    @param[in]	prog_id		program id.
    @param[out] client_id id of booking client of that program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_GetItemBookingClient(XPROGRAM_ID prog_id,
											 XCLIENT_ID *client_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set Event refrence
    @param[in] cat_handle	catalog handle  {HANDLE}
    @param[in] prog_handle	program handle
    @param[in] event_ref	event ref of progra
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_SetEventRef (XCATHANDLE cat_handle _in_,
									 XPROGHANDLE prog_handle _in_,
									 XLOCATOR_EVENT event_ref _in_);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get Event refrence
    @param[in]	cat_handle	catalog handle {HANDLE}
    @param[in]	prog_handle program handle
    @param[out] event_ref	event ref of program
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_GetEventRef (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle,
									 XLOCATOR_EVENT *event_ref);
/*===========================================================================*/

/*---------------------------------------------------------------------------*/
#ifdef PURCHASE_FROM_DISK

/*===========================================================================*/
/** @brief Set purchase packet (FECM)for a program
    @param[in] cat_handle catalog handle. {HANDLE}
    @param[in] prog_handle	program handle.
    @param[in] purchase_packet	purchase packet. {SIZEPARAM(purchase_packet_length)}
    @param[in] purchase_packet_length	length of purchase packet.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_SetCAPurchasePacket (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XUCHAR *purchase_packet,
											 XULONG purchase_packet_length);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get program ca purchase packet
    @param[in] cat_handle catalog handle. {HANDLE}
    @param[in] prog_handle	program handle.
    @param[out] purchase_packet	purchase packet. {SIZEPARAM(purchase_packet_length)}
    @param[out] purchase_packet_length	length of purchase packet.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_GetCAPurchasePacket (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XUCHAR *purchase_packet,
											 XULONG *purchase_packet_length);
/*===========================================================================*/
 #endif
/*---------------------------------------------------------------------------*/

/*===========================================================================*/
/** @brief
    @param[out]
    @param[in]
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_SetLinkedNetworkIDs (XCATHANDLE cat_handle _in_,
											 XPROGHANDLE prog_handle _in_,
											 XPROGHANDLE next_prog_handle _in_);
/*===========================================================================*/

//TBD- move to catalog_common.h
/*===========================================================================*/
/** @brief Write catalog to disk
    @param[in] cat_handle	catalog handle {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_WriteToDisk (XCATHANDLE cat_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief
    @param[in] cat_handle catalog handle. {HANDLE}
    @param[in] prog_handle	program handle.
    @param[out]	info	linked info.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_GetManualRecordLinkedInfo (XCATHANDLE cat_handle,
												   XPROGHANDLE prog_handle,
												   CATALOG_LINKED_INFO *info);
/*===========================================================================*/

/*===========================================================================*/
/** @brief SkyPlus specific functions
    @param[in] dst
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_AdjustManualRecordItemsTimeZone(XDURATION dst _in_);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Adds linked manual record event to the PSC.
    @param[in]	cat_handle	The Catalog handle {HANDLE}
    @param[in]	prog_handle	The manual record program to add a linked event to.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_AddManualLinkedEvent (_in_ XCATHANDLE cat_handle,
                                              _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  (NEW_RB)
    @param[in] cat_handle catalog handle. {HANDLE}
    @param[in] prog_handle	program handle.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XBOOL CATALOG_IsReviewBuffer (XCATHANDLE cat_handle _in_,
									   XPROGHANDLE prog_handle _in_);
/*===========================================================================*/

/*===========================================================================*/
/** @brief
    @param[in]	prog_id
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XBOOL CATALOG_IsReviewBufferItemByProgId (XPROGRAM_ID prog_id _in_);
/*===========================================================================*/

/*===========================================================================*/
/** @brief
    @param[in]	cat_handle	The handle for the catalog. {HANDLE}
    @param[out]	prog_handle	Pointer to the handle for the new item.
    @param[in]	event_ref	Pointer to an identifier for the event within the schedule.
    @param[in] pvrRbHandle	Handle of PVR review buffer
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_AddReviewBuffer(XCATHANDLE		cat_handle,
                                        XPROGHANDLE		*prog_handle,
                                        XLOCATOR_EVENT	*event_ref,
										XPVR_RB_HANDLE	pvrRbHandle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief (NEW_RB)
    @param[in]
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_SetTempPlayedRbItem (XCATHANDLE cat_handle _in_,
											  XPROGHANDLE prog_handle _in_,
											  XBOOL	TempPlayedRb _in_);
/*===========================================================================*/

/*===========================================================================*/
/** @brief (NEW_RB)
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	TempPlayedRb
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_IsTempPlayedRbItem (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XBOOL * TempPlayedRb);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set default BG strategy of a program.
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_SetDefaultBGStrategy (_in_ XCATHANDLE		cat_handle,
										   _in_ XPROGHANDLE		prog_handle  );
/*===========================================================================*/

/** @brief Set RB/RB_ID event or unset.
    @param[in]	hCatalog	The handle of the catalog. {HANDLE}
    @param[in]	hProgram	The handle of the program.
    @param[in]	pvrRbHandle is relevant only if setting isRB ON.
    @param[in]	bIsReviewBuffer
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_SetIsReviewBuffer (_in_ XCATHANDLE hCatalog ,
										   _in_ XPROGHANDLE hProgram ,
										   _in_ XPVR_RB_HANDLE pvrRbHandle,
										   _in_ XBOOL bIsReviewBuffer);
/*===========================================================================*/


/** @brief
    @param[in]	hCatalog	The handle of the catalog. {HANDLE}
    @param[in]	hProgram	The handle of the program.
    @param[in]	bRecordRequested
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_SetSaveRequestFromRB (_in_ XCATHANDLE hCatalog ,
											  _in_ XPROGHANDLE hProgram ,
											  _in_ XBOOL bRecordRequested );
/*===========================================================================*/

/** @brief
    @param[in]	hCatalog	The handle of the catalog. {HANDLE}
    @param[in]	hProgram	The handle of the program.
    @param[out]	pbRecordRequested
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC  XSTATUS CATALOG_IsSaveRequestFromRB (_in_ XCATHANDLE hCatalog ,
											  _in_ XPROGHANDLE hProgram ,
											  _out_ XBOOL *pbRecordRequested );
/*===========================================================================*/

/** @brief
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	isLive
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_IsLiveItem (XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle,
									XBOOL *isLive);
/*===========================================================================*/

/** @brief
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	start_guard_time
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_GetProgStartGuardTime (XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XDURATION* start_guard_time);
/*===========================================================================*/

/** @brief
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	stop_guard_time
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_GetProgStopGuardTime (XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XDURATION* stop_guard_time);
/*===========================================================================*/

/** @brief Get the automatic guard time settings for a program
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	is_auto_start_guard_time Whether auto start guard time should be used for the given program
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_GetProgStartAutoGuardTime(
	_in_  XCATHANDLE cat_handle,
	_in_  XPROGHANDLE prog_handle,
    _out_ XBOOL* is_auto_start_guard_time);
/*===========================================================================*/

/** @brief Get the automatic guard time settings for a program
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	is_auto_end_guard_time Whether auto end guard time should be used for the given program
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_GetProgEndAutoGuardTime(
    _in_ XCATHANDLE cat_handle,
	_in_ XPROGHANDLE prog_handle,
    _out_ XBOOL* is_auto_end_guard_time);
/*===========================================================================*/

/** @brief Get program file name
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	file_name	The program file name. {SIZENULL SIZECONST(XFILE_NAME_MAX_LEN)}
    @return #XSTATUS_OK             Upon successful completion.
    @return #XCATALOG_ERR_FILE_DOESNT_EXIST If file not exist
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_GetProgramFileName(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XUCHAR *file_name) ;
/*===========================================================================*/
/** @brief Get full file path name
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of the program.
    @param[out]	file_name	The program file name. {SIZENULL SIZECONST(XFILE_FULL_PATH_NAME_MAX_LEN)}
    @return #XSTATUS_OK             Upon successful completion.
    @return #XCATALOG_ERR_FILE_DOESNT_EXIST If file not exist
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_GetFullFilePathName(XCATHANDLE cat_handle,
                                            XPROGHANDLE prog_handle,
                                           XUCHAR *full_file_name);
/*===========================================================================*/

/** @brief Check if this catalog belongs to PSC client.
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[out]	is_psc		Is this a PSC catalog or not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_IsPscCatalog(XCATHANDLE cat_handle,
									 XBOOL *is_psc);
/*===========================================================================*/

/** @brief
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_CloseProgramHandles (XCATHANDLE cat_handle);
/*===========================================================================*/

//TBD- move to catalog_common.h
/** @brief Mark program as deleted, and treat it as deleted
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of program to be deleted
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_DeleteItem(XCATHANDLE cat_handle,
								   XPROGHANDLE prog_handle);
/*===========================================================================*/

//TBD- move to catalog_common.h
/** @brief Mark program as not deleted and resume work on it
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of program to un-deleted
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_UndeleteItem(XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle);
/*===========================================================================*/

/** @brief Handles setting event status to Failed including change status and send message.
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of program to be set as failed
    @param[in]	reason		The failure reason.
    @param[in]	policy		The record reason updating policy
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PKGFUNC XSTATUS CATALOG_SetFailedEvent(_in_ XCATHANDLE cat_handle ,
                                       _in_ XPROGHANDLE prog_handle,
                                       _in_ XRECORD_REASON reason,
									   _in_	XREC_REASON_POLICY	policy) ;
/*===========================================================================*/

/** @brief Converts program id to file name
    @param[in]	prog_id		program id to be converted
    @param[out]	file_name	   File name matching the program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PKGFUNC XSTATUS CATALOG_ConvertProgramIdToFileName (_in_  XPROGRAM_ID prog_id,
                                                    _out_ XSTRING file_name);
/*===========================================================================*/

/** @brief
    @param[in]	hCatalog	The handle of the catalog. {HANDLE}
    @param[in]	hProgram	The handle of program to be set as failed
    @param[out]	pbRecordRequested
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_IsSavedOrSaveingItemFromRB (_in_ XCATHANDLE         hCatalog ,
													_in_ XPROGHANDLE		hProgram ,
													_out_ XBOOL				*pbRecordRequested );
/*===========================================================================*/

/** @brief Checks if the filename exists in a Catalog Entry
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_id
    @param[in]	FileName	Filename to search in the catalog {SIZENULL SIZECONST(XFILE_NAME_MAX_LEN)}
    @param[out]	b_isFileInUse	Boolean to indicate whether the filename is found or not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_IsFileNameInCatalog(_in_ XCATHANDLE cat_handle,
                                            _in_ XPROGRAM_ID prog_id,
                                            _in_ XUCHAR * FileName,
                                            _out_ XBOOL * b_isFileInUse);
/*===========================================================================*/

/** @brief Checks if the filename exists in a Viewed Catalog Entry
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_id
    @param[in]	FileName	Filename to search in the catalog {SIZENULL SIZECONST(XFILE_NAME_MAX_LEN)}
    @param[out]	b_isFileInUse	Boolean to indicate whether the filename is found or not
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_IsFileNameInViewedCatalog(_in_ XCATHANDLE cat_handle,
                                                  _in_ XPROGRAM_ID prog_id,
                                                  _in_ XUCHAR * FileName,
                                                  _out_ XBOOL * b_isFileInUse);
/*===========================================================================*/

/** @brief
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @return #XTRUE if booking disabled
    @return #XBOOL otherwise
    @see
*/
PUBFUNC XBOOL CATALOG_GetIsBookingDisabled(void);
/*===========================================================================*/

/** @brief
    @param[in]	new_value	Value to set for indicating if booking disabled
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_SetIsBookingDisabled( _in_ XBOOL new_value);
/*===========================================================================*/

/** @brief Updates a programs record_reason in the catalog according to
	the default policy, or the given policy.
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of program.
    @param[in]	new_reason	The new record reason
    @param[in]	policy		The record reason updating policy
    @param[in]	do_commit	TRUE if need to commit the record reason.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_UpdateRecReason(_in_	XCATHANDLE			cat_handle,
										_in_	XPROGHANDLE			prog_handle,
										_in_	XRECORD_REASON		new_reason,
										_in_	XREC_REASON_POLICY	policy,
										_in_	XBOOL				do_commit);
/*===========================================================================*/

/** @brief This func refresh the scheduler, sems, and expiry moudles
    @param[in]	cat_handle	The handle of the catalog. {HANDLE}
    @param[in]	prog_handle	The handle of program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_RefreshProgram(
        _in_  XCATHANDLE  cat_handle,
        _in_  XPROGHANDLE prog_handle);
/*===========================================================================*/

/** @brief Get the foreground recordings id associated with the destination locator
	@param[in]	pFgDestLocator	IN pointer to the destination locator
	@param[out]	pFgDestId	OUT pointer to the returned foreground id
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS XCATALOG_ConvertDestLocatorToDestId(
    _in_ XLOCATOR *pFgDestLocator,
    _out_ XULONG  *pFgDestId);
/*===========================================================================*/

/** @brief Get the foreground recording locator associated with the FG destination id
	@param[in]	fgDestId	IN the FG destination ID
	@param[out]	pFgDestLocator	OUT pointer to the FG destination locator
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS XCATALOG_ConvertDestIdToDestLocator(
    _in_ XULONG fgDestId,
    _out_ XLOCATOR *pFgDestLocator);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the number of program handles whose event reference matches the event locator given.
	 @param[in] cat_handle   The handle for the catalog. {HANDLE}
	 @param[in] pEventRef  Pointer to the event reference to find.
     @param[in] pEventTime       Pointer to the approximate broadcast time for the event.
	 @param[out] pNumItemsFound Number of handles found, which shall not exceed #XCATALOG_MAX_SAME_REF_ITEMS.
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
     @see  XCATALOG_FindByRefAll()

     @note The #XTIME* parameter is used as an extra event identifier in case
          the event described by the #XLOCATOR_EVENT is a past event.
*/
PUBFUNC XSTATUS CATALOG_GetNumOfProgsWithSameRef(
        _in_  XCATHANDLE  cat_handle,
        _in_  XLOCATOR_EVENT *pEventRef,
        _in_  XTIME *pEventTime,
        _out_ int *pNumItemsFound);
/*===========================================================================*/


/*===========================================================================*/
/** @brief Calculates expiration date for the program.
				Depends from MED, FED and EED values
	 @param[in] cat_handle   The handle for the catalog. {HANDLE}
	 @param[in] prog_handle  The handle of the program
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_CalculateExpirationDate(XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get the program ID of a given program handle.
          NOTE: Same as get property of E_XCATALOG_PROP_PROGRAM_ID
	 @param[in] cat_handle  The handle of the catalog. {HANDLE}
	 @param[in] prog_handle The handle of the program
	 @param[out]	pProg_id	Program ID of the given program.
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XCATALOG_GetProgramId (
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XPROGRAM_ID    *pProg_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Has FinishProcess() been called on this item since AddItem
	 @param[in] cat_handle  The handle of the catalog. {HANDLE}
	 @param[in] prog_handle The handle of the program
	 @param[out] pIs_temp	XTRUE if the item is temp
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CATALOG_IsTempItem ( _in_  XCATHANDLE     cat_handle,
                                     _in_  XPROGHANDLE prog_handle,
                                     _out_ XBOOL          *pIs_temp);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Has FinishProcess() been called on this item since AddItem
	 @param[in] cat_handle  The handle of the catalog. {HANDLE}
	 @param[in] prog_handle The handle of the program
     @return #XTRUE If the item is manual recording
     @return #XFALSE otherwise
*/
PUBFUNC XBOOL CATALOG_IsManualRecordItem (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Check whether a program is a Pay-Per-View program
	 @param[in] cat_handle  The handle of the catalog. {HANDLE}
	 @param[in] prog_handle The handle of the program
	 @param[out] b_live		XTRUE if the item is PPV item
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC  XSTATUS CATALOG_IsPPVItem (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XBOOL *b_live);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Check whether a program is marked as deleted
	 @param[in] cat_handle		The handle of the catalog. {HANDLE}
	 @param[in] prog_handle		The handle of the program
	 @param[out] pIsDeleted		XTRUE if the item is marked as deleted
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC  XSTATUS CATALOG_IsDeletedItem (
							    XCATHANDLE cat_handle,
							    XPROGHANDLE prog_handle,
							  XBOOL *pIsDeleted);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Returns the size on disk of programs (for already recorded programs),0 otherwise
	 @param[in] cat_handle		The handle of the catalog. {HANDLE}
	 @param[in] prog_handle		The handle of the program
	 @param[out] pSize			Size of the program
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC  XSTATUS CATALOG_GetProgramRealSize (
							     XCATHANDLE cat_handle,
							     XPROGHANDLE prog_handle,
							   XULONG *pSize);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Check whether a program is a manual record program
	 @param[in] cat_handle		The handle of the catalog. {HANDLE}
	 @param[in] prog_handle		The handle of the program
	 @param[out] pB_ManualRec	XTRUE if the item is a manual record program
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC  XSTATUS CATALOG_IsManualRecordingItem (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XBOOL *pB_ManualRec);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Check whether a program is a review buffer program
	 @param[in] cat_handle		The handle of the catalog. {HANDLE}
	 @param[in] prog_handle		The handle of the program
	 @param[out] b_ReviewBuffer	XTRUE if the item is a review buffer program
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC  XSTATUS CATALOG_IsReviewBufferItem (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XBOOL *b_ReviewBuffer);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Size of program in kilobytes.
  				This function returns the actual size of the file on disk.
				This means that it does not include any estimate of the
				remaining recording time; for RB events, the size returned
				is actually that of all events in the file, not only of the
				specific program.
	 @param[in] cat_handle		The handle of the catalog. {HANDLE}
	 @param[in] prog_handle		The handle of the program
	 @param[out] size			Program size in kilobytes
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PKGFUNC XSTATUS CATALOG_GetProgramSizeInKB (XCATHANDLE cat_handle,
											XPROGHANDLE prog_handle,
											XULONG *size);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Size of program remaining to record in kilobytes
	 @param[in] cat_handle		The handle of the catalog. {HANDLE}
	 @param[in] prog_handle		The handle of the program
	 @param[out] size			Program size in kilobytes
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_GetApproxRemainProgSize (XCATHANDLE cat_handle,
												  XPROGHANDLE prog_handle,
												  XULONG *size);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get the default strategy of the project (set the required bit on the input param)
	 @param[in,out] bookingStrategy	default booking strategy.
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CATALOG_getDefaultFG(_in_out_  XBOOKING_STRATEGY    *bookingStrategy);
/*===========================================================================*/
/*===========================================================================*/
/** @brief Start specific mode in xcatalog
	 @param[in] mode - The required mode to start
	 @param[in] action - The required action
	 @param[in] cb - A callback function to call at completetion, in case this EnterMode function is asynchronous.
	 @param[in] tag - Should be sent as a parameter to the above cb. For the caller-use.
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CATALOG_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode, _in_ XSYSTEM_MODE_ACTION action,
								   _in_ XINIT_CHANGE_MODE_CALLBACK cb, _in_ XULONG tag);
/*===========================================================================*/
/*===========================================================================*/
/** @brief Stop activity on a specific device
	 @param[in] hDevice - The stopped device
	 @param[in] reason - The reason for stopping the device
	 @param[in] cb_func - A callback function to call at completetion, in case this StopDeviceActivity function is asynchronous..
	 @param[in] compTag - Should be sent as a parameter to the above cb. For the caller-use.
     @return #XSTATUS_OK             Upon successful completion.
     @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CATALOG_StopDeviceActivity( _in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
												_in_	XSTOP_DEVICE_REASON				reason,
												_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
												_in_	XULONG							compTag);
/*===========================================================================*/
/*===========================================================================*/
/** @brief Initialize DataBase and all other catalog resources.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS CATALOG_Prepare (void);
/*===========================================================================*/
/*===========================================================================*/
/** @brief Finish process for all events which were added by a client.
    @param[in]	clientID ID of a client.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see
*/
PUBFUNC XSTATUS CATALOG_FinishProcessAllClient(XCLIENT_ID nClientID _in_);


/*===========================================================================*/

/* for type2str functions */

#define XCATALOG_PROP_PREFIX_LEN		(sizeof("E_XCATALOG_PROP_")-1)

PUBFUNC char *TYPE2STR_Xprop( _in_ /* E_XCATALOG_PROP &
									E_XCATALOG_PROP_INTERNAL*/
							  const int prop_num );
/*!<
  \Description: convert the value of the enum to string
  \Parameters:
      \- prop_num : The paramater to convert
  \Returns: The string
\*---------------------------------------------------------------------------*/

/* FIT-Begin*/

#ifndef XTVSER_FEATURE_FIT_SUPPORT
#define XCATALOG_FakeEventInit()				0
#define XCATALOG_AddFakeEvent(a, b, c, d, e)	0
#define XCATALOG_AddNumFakeEvents(a, b)			0
#define XCATALOG_SetNumFakeEvents(a,b)			0 /*obsolete*/

#else

/*===========================================================================*/
/** @brief Initializes global variables used for insertion of fake events
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC void XCATALOG_FakeEventInit(void);

/*===========================================================================*/
/** @brief Adds one fake event to the catalog (entry in catalog + dummy files)
    @param[in]  cat_handle     The handle for the catalog. {HANDLE}
    @param[out] pProg_handle   Pointer to the handle for the new item.
    @param[out]  file_size     File size of event in Bytes
    @param[out]  file_size     File size of event in KB
    @param[in]  quota_id       Quota in which the file will be created
    @param[in]  event_name     Event name(optional)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_AddFakeEvent(_in_  XCATHANDLE			cat_handle,
									  _out_ XPROGHANDLE			*pProg_handle,
                                      _in_out_  XULONG          *file_size,
                                      _in_  XQUOTA_ID            quota_id,
                                      _in_  char*                event_name);

/*==========================================================================*/
/** @brief Adds 'num_of_events' fake events to the catalog in a given quota
    @param[in]  quota_id		Quota id
    @param[in] num_of_events    Number of events to add
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_AddNumFakeEvents(XQUOTA_ID quota_id, XULONG num_of_events);
/*==========================================================================*/

/** @brief Returns whether an event is a fake event
    @param[in]  cat_handle
    @param[in] prog_handle
    @param[out] is_fake_event    true if event is fake
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XCATALOG_IsFakeEvent(_in_ XCATHANDLE			cat_handle,
									 _in_ XPROGHANDLE			prog_handle,
                                     _out_ XBOOL *is_fake_event);
/*==========================================================================*/

/*==========================================================================*/

/** @brief OBSOLETE function. Use XCATALOG_AddNumFakeEvents() instead
*/
PUBFUNC XSTATUS XCATALOG_SetNumFakeEvents(XULONG numOfPlannerEvents, XULONG numOfPVODEvents);
/*==========================================================================*/

#endif /*XTVSER_FEATURE_FIT_SUPPORT*/

/* FIT-End */

PUBFUNC XSTATUS CATALOG_GetProperties(_in_ XCATHANDLE			cat_handle,
									 _in_ XPROGHANDLE			prog_handle,
									 _in_ XUSHORT				numProperties,
									  PCATALOG_BUNCH_DATA_TYPES pdata);

PUBFUNC char *TYPE2STR_MSDBXcatalogPropType(XCATALOG_PROP prop);
PUBFUNC XSTATUS CATALOG_GetTranscodeHandle (XCATHANDLE *cat_handle _out_);
PUBFUNC XSTATUS CATALOG_GetTransJopaAllHandle (XCATHANDLE *cat_handle _out_);

#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC XSTATUS XCATALOG_GetPVRDBSessionHandle(XULONG *sessionHdl);
XBOOL CATALOG_IsDPSyncInProgress(void);
#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE

PUBFUNC XSTATUS CATALOG_GetBookingType(
									XCATHANDLE 	cat_handle,
									XPROGHANDLE prog_handle,
									XBOOL			*bIsCSERBookingType,
									XBOOL			*bIsCSERAndOtherBookingType );

PUBFUNC XSTATUS CATALOG_ClearCSERBookingType(
									XCATHANDLE 	cat_handle,
									XPROGHANDLE prog_handle);



PUBFUNC XSTATUS CATALOG_SetPlannerFlag (
								XCATHANDLE	cat_handle,
								XPROGHANDLE prog_handle,
								XULONG		planner_flags );


PUBFUNC XSTATUS CATALOG_SetCSERBookingType(
									XCATHANDLE 	cat_handle,
									XPROGHANDLE prog_handle);

PUBFUNC XSTATUS CATALOG_ResetNonCSERBooking(
									XCATHANDLE 	cat_handle,
									XPROGHANDLE prog_handle);


#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

PUBFUNC XSTATUS CATALOG_GetSortedByFileNameHandle (XCATHANDLE *cat_handle _out_);

#endif /* CATALOG_P_H */
