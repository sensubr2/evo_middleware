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

#include "X37_Prop.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* catalog internal properties */
typedef enum _E_XCATALOG_PROP_INTERNAL
{
	E_XCATALOG_PROP_DST=E_XCATALOG_PROP_LAST+1,	/*	|  XBOOL |	*/
	E_XCATALOG_PROP_TEMP_PLAYED_RB,				/*	|  XBOOL |	*/
	E_XCATALOG_PROP_LANG_NAME,					/*N | XUCHAR*|	Language descriptor (Max string size=3).*/
	E_XCATALOG_PROP_DELETE,						/*	|  XBOOL |	Program needs to be deleted (after we stopped recording it)*/
	E_XCATALOG_PROP_NEW,						/*  |  XBOOL |	Program newly added*/
	E_XCATALOG_PROP_CANCEL,						/*	|  XBOOL |	Program was in middle of recording and got cancel*/
	E_XCATALOG_PROP_DELETION_TIME_ENDED,		/*ER| XULONG |	When program is expired (seconds of XTIME).*/
	E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,		/*P | XULONG |	Record status (see internal E_INTERNAL_REC enum).*/
	E_XCATALOG_PROP_INTERNAL_PLAY_STATUS,		/*P | XULONG |	Playback status (see internal E_INTERNAL_PLAY enum).*/
	E_XCATALOG_PROP_CONFLICT_EXISTS,			/*N	| XUCHAR |	Is the conflict resolved (if relevant).*/
	E_XCATALOG_PROP_LEAD_ID,					/*	| XULONG |	*/
	E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,	/*	| XULONG |	*/
	E_XCATALOG_PROP_RB_END_TIME_EVENT,			/*	| XULONG |	*/
	E_XCATALOG_PROP_FILE_NAME,					/*	| XUCHAR*|	XFILE_NAME_MAX_LEN*/
	E_XCATALOG_PROP_INTERNAL_REMIND_STATUS,		/*	| XULONG |	*/
/*	E_XCATALOG_PROP_CA_PURCHASE_PACKET,		  *//*	| XUCHAR*|	size=MW_MAX_PURCHASE_DATA_SIZE*/
/*	E_XCATALOG_PROP_CA_PURCHASE_PACKET_LENGTH,*//*	| XULONG |	*/
	E_XCATALOG_PROP_TEMP_SRB,					/*	|  XBOOL |	*/
	E_XCATALOG_PROP_PPVMAN_ID,					/*	| XULONG |	*/
	E_XCATALOG_PROP_DELETE_STRATEGY,			/*	| XULONG |	*/
	E_XCATALOG_PROP_RB_RECORD_START_POSITION,	/*	| XULONG |	*/
	E_XCATALOG_PROP_SCHEDULED_START_OFFSET,		/*	| XULONG |	*/
	E_XCATALOG_PROP_SCHEDULED_END_OFFSET,		/*	| XULONG |	*/
#ifdef RECORD_EXTENSIONS
	E_XCATALOG_PROP_START_TIME_EXTENDED,		/*	| XULONG |	internal start time includes start record extension */
	E_XCATALOG_PROP_DURATION_EXTENDED,			/*	| XULONG |	internal duration includes start and end record extensions */
#endif
    E_XCATALOG_PROP_STRATEGY_TUNER_HOLDER ,     /* ERW | XBOOL  |Whether a Tuner holder  is set for the event.*/
	E_XCATALOG_PROP_MED,				/* RW | XULONG	| CA Maximum Entitlement Date (must purchase before this date) */
	E_XCATALOG_PROP_PED,				/* RW | XULONG	| PIP expiration date - program must be CA converted before that date */
	E_XCATALOG_PROP_FED,				/* RW | XULONG	| CA Final Expiration Date (end of all entitlements) */
	E_XCATALOG_PROP_IS_RE_PURCHASABLE,		/* RW | XBOOL	| is this event can be repurchase = ("keep until med" in sky) */
	E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,		/* RW | XBOOL	| will i delete this event immediately or should i recalc the expiration date */
	

/* PECM conversion properties */
	E_XCATALOG_PROP_PECM_STATE,					/*  | XUCHAR |  internal state of PECM conversion for an event */
	E_XCATALOG_PROP_RETRY_TIME,					/*  | XULONG |  time, when new conversion retry should occur */

	/* project-specific properties */

#ifdef XCATALOG_CONFIG_USE_BITMASK_PROPS
	E_XCATALOG_PROP_UPDATES_TEMPORARY,
	E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY,
#endif

#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS

#define SKY_TEMPORARY_PROPERTIES
#define OLD_STYLE_XINFO

/*Temporary properties is declared for support backward compatibility for Sky+
They may be removed in the NEXT version of the system.*/
#ifdef SKY_TEMPORARY_PROPERTIES
	E_XCATALOG_PROP_NETWORK_ID_TEMPORARY,			/* ??? | XUSHORT|																			  */
	E_XCATALOG_PROP_TRANSPORT_ID_TEMPORARY,			/* ??? | XUSHORT|																			  */
	E_XCATALOG_PROP_SERVICE_ID_TEMPORARY,			/* ??? | XUSHORT|																			  */
#endif

#ifdef OLD_STYLE_XINFO
	E_XCATALOG_PROP_EVENT_ID_TEMPORARY,
	E_XCATALOG_PROP_CHANNEL_KEY_SKY_TEMPORARY,
	E_XCATALOG_PROP_SERVICE_LIST_SKY_TEMPORARY,
#endif

#endif

	/* end */
	E_XCATALOG_PROP_INTERNAL_LAST				/*  Last element in XCATALOG internal properties */
}E_XCATALOG_PROP_INTERNAL;

#ifndef RECORD_EXTENSIONS
#define E_XCATALOG_PROP_START_TIME_EXTENDED		E_XCATALOG_PROP_START_TIME
#define E_XCATALOG_PROP_DURATION_EXTENDED		E_XCATALOG_PROP_DURATION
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
/* Attempting to delete a program when it is already being deleted by a different client. */
#define E_CATALOG_CAN_NOT_DELETE_PROGRAM X_ERR_CREATE(_XCATALOG_MODULE,XSTATUS_CANT_DEL,"")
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

typedef enum {
	E_COMMIT_ADD=1,
	E_COMMIT_DEL,
	E_COMMIT_CHANGE_SORT,
	E_COMMIT_CHANGE_FILTER
} E_COMMIT_TYPE;


/*****************************************************************************/
/* Properties types to be used by SetProp function. */

typedef enum _E_PROP_FLAGS {
    E_PROP_COMMIT_SORT=0x01, /* Do commit sort when changing this property. */
    E_PROP_COMMIT_FILTER=0x02,/* Do commit filter when changing this property.*/
    E_PROP_WRITE_PROTECT=0x04,/* Property is write-protected. */
    E_PROP_SET_UPDATES=0x08,/* Changes to this property requires to change
								some update flags. */
    E_PROP_PSC_UPDATE_NEEDED=0x10 /* Changes to property require special
									call to PSC. */
} E_PROP_FLAGS;

typedef XUCHAR X_PROP_FLAGS;


/*****************************************************************************/

typedef enum _E_DEL_STRATEGY {
	E_DEL_STRATEGY_DEL_CA		= 0x01,
	E_DEL_STRATEGY_CANCEL_SRB	= 0x02,
	E_DEL_STRATEGY_IGNORE_RUNNING	= 0x04   /* delete even if program is running */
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
}E_INTERNAL_REC;

typedef enum E_INTERNAL_REMIND_ {
	E_INTERNAL_REM_NONE,
	E_INTERNAL_REM_TO_REMIND,
	E_INTERNAL_REM_REMINDED
}E_INTERNAL_REMIND;

typedef enum E_INTERNAL_PLAY_ {
	E_INTERNAL_PLAY_NONE,
	E_INTERNAL_PLAY_START_REQ,
	E_INTERNAL_PLAY_PLAYING,
	E_INTERNAL_PLAY_STOP_REQ
}E_INTERNAL_PLAY;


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

#define CATALOG_MAX_NAME_SIZE 20

#define CATALOG_ALL_CACHED_DATA 0

typedef XBOOL (*conflictFilterFUNC) (XCATHANDLE,XPROGHANDLE,XPROGHANDLE);
typedef XLONG (*prioritySortFUNC)   (XCATHANDLE,XPROGHANDLE,XPROGHANDLE);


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
	F_E_CONFLICT_HIDDEN			=0,		/*is the program hidden from conflicts*/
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

#define CONFLICT_FLAGS_SET_HIDDEN(val)		X_SET_BIT(val,F_E_CONFLICT_HIDDEN)
#define CONFLICT_FLAGS_SET_TEMP_SRB(val)	X_SET_BIT(val,F_E_TEMP_SRB)
#define CONFLICT_FLAGS_SET_PURCHASE_PACKET_VALID(val)	X_SET_BIT(val,F_E_PURCHASE_PACKET_VALID)
#define CONFLICT_FLAGS_SET_PARENTAL_LOCK(val)	X_SET_BIT(val,F_E_PARENTAL_LOCK)
#define CONFLICT_FLAGS_SET_RADIO_SERVICE(val)	X_SET_BIT(val,F_E_RADIO_SERVICE)

#define CONFLICT_FLAGS_CLR_HIDDEN(val)		X_CLR_BIT(val,F_E_CONFLICT_HIDDEN)
#define CONFLICT_FLAGS_CLR_TEMP_SRB(val)	X_CLR_BIT(val,F_E_TEMP_SRB)
#define CONFLICT_FLAGS_CLR_PURCHASE_PACKET_VALID(val)	X_CLR_BIT(val,F_E_PURCHASE_PACKET_VALID)
#define CONFLICT_FLAGS_CLR_PARENTAL_LOCK(val)	X_CLR_BIT(val,F_E_PARENTAL_LOCK)
#define CONFLICT_FLAGS_CLR_RADIO_SERVICE(val)	X_CLR_BIT(val,F_E_RADIO_SERVICE)

#define CONFLICT_FLAGS_IS_HIDDEN(val)		X_IS_BIT_SET(val,F_E_CONFLICT_HIDDEN)
#define CONFLICT_FLAGS_IS_TEMP_SRB(val)		X_IS_BIT_SET(val,F_E_TEMP_SRB)
#define CONFLICT_FLAGS_IS_PURCHASE_PACKET_VALID(val)	X_IS_BIT_SET(val,F_E_PURCHASE_PACKET_VALID)
#define CONFLICT_FLAGS_IS_PARENTAL_LOCK(val)	X_IS_BIT_SET(val,F_E_PARENTAL_LOCK)
#define CONFLICT_FLAGS_CLR_RADIO_SERVICE(val)	X_CLR_BIT(val,F_E_RADIO_SERVICE)

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV

#define CONFLICT_FLAGS_SET_CA_ENTITLED(val)				X_SET_BIT(val,F_E_CA_ENTITLED)
#define CONFLICT_FLAGS_IS_CA_ENTITLED(val)				X_IS_BIT_SET(val,F_E_CA_ENTITLED)
#define CONFLICT_FLAGS_CLR_CA_ENTITLED(val)				X_CLR_BIT(val,F_E_CA_ENTITLED)

#endif	/*XTVSER_CONFIG_PROJECT_DIRECTV*/

/*****************************************************************************/
/* XINFO_16BITS_BITMASK_1 flags enum (16 miscellaneous flags) */

typedef enum _F_16BITS_BITMASK_1 {
	F_16BITS_BITMASK_1_IS_TEMP_BACKGROUND = 0,	/* Do not use! reserved by dual decode */
    F_16BITS_BITMASK_1_IS_PLAYING = 1,			/* Do not use! reserved by dual decode */
    F_16BITS_BITMASK_1_IS_WAIT_FOR_RESCHED = 2,	/* Do not use! reserved by dual decode */

    F_16BITS_BITMASK_1_IS_EVENT_TRACKED = 3, 	/* is event tracked (eg. a child event) */
    F_16BITS_BITMASK_1_IS_RE_PURCHASABLE = 4, 	/* is the event can be repurchased */
    F_16BITS_BITMASK_1_RECALC_EXPIRATION_TIME = 5, 	/* is the expiration time should be recalculated */
    F_16BITS_BITMASK_1_CONFLICT_INFO_AVAILABLE = 6, /* do we have info for showing in conflict (duration etc.) - set by remote booking */
    F_16BITS_BITMASK_1_IS_SERVICE_INFO_AVAILABLE = 7, 	/* service info for the event is available already (used by XSEMS module) */
    F_16BITS_BITMASK_1_TEMP_REX	 = 8,					/* is recording extention set as temp */
    
    F_16BITS_BITMASK_1_RESERVED_9 = 9,
    F_16BITS_BITMASK_1_RESERVED_10 = 10,
    F_16BITS_BITMASK_1_RESERVED_11 = 11,
    F_16BITS_BITMASK_1_RESERVED_12 = 12,
    F_16BITS_BITMASK_1_RESERVED_13 = 13,
    F_16BITS_BITMASK_1_RESERVED_14 = 14,
    F_16BITS_BITMASK_1_RESERVED_15 = 15
} F_16BITS_BITMASK_1;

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


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_Init (void);
/*!<
  \Description: Initialize DataBase and all other catalog resources.
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_Term (void);
/*!<
  \Description: terminate the catalog (should term DataBase ,etc)
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_ReceiveMessage (XMSG *msg _in_,
										XBOOL *b_used _out_);
/*!<
  \Description: receive internal messages
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_OpenInternal ( XCATHANDLE *cat_handle _out_,
									  	filterFUNC filter _in_,
									  	sortFUNC sort _in_,
										_in_ XUCHAR *cat_name );
/*!<
  \Description:
  \Parameters:
			dup_cat_handle:		handle for duplicating filter and sort,
								 XCATHANDLE_ILLEGAL - create new index
								 with new filter and sort
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_AddItemInternal (_in_  XCATHANDLE        cat_handle,
										 _out_ XPROGHANDLE    *pProg_handle,
										 _in_  XLOCATOR_EVENT    *pEvent_ref,
										 _in_  XTIME             *pTime,
										 _in_  XDURATION         duration,
										 _in_  XBOOKING_STRATEGY strategy,
										 _in_  XUSHORT           channelNumber,
										 _in_  XBOOL	bAllowedDuplicate);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_ResolveItemInternal (XCATHANDLE cat_handle,
                                              XPROGHANDLE prog_handle,
                                              XBOOL b_wait,
                                              XULONG *pConflicts);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*============================================================================*/
XSTATUS XCATALOG_SetSaveItemFromRBInternal (
		_in_ XCATHANDLE cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XBOOL bRecordSaveRequested);
/*============================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_FindByRefFirstInternal(XCATHANDLE cat_handle,
											   XPROGHANDLE *prog_handle,
											   XLOCATOR_EVENT *event_ref,
											   XTIME *time);
/*!<
  \Description: Get the handle for the first occurence of the given Event.
  \Parameters:
		 In:
		   cat_handle:		The handle for the catalog
		   event_ref:		The Event to find.
		   time:			The approximate program broadcast time.
		 Out:
		   prog_handle:		The handle of the item specified
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_FindByRefNextInternal(XCATHANDLE cat_handle,
											  XPROGHANDLE old_prog_handle,
											  XPROGHANDLE *prog_handle,
											  XLOCATOR_EVENT *event_ref,
											  XTIME *time);
/*!<
  \Description: Get the handle for the next occurence of the given Event.
		 In:
		   cat_handle:		The handle for the catalog
		   old_prog_handle:	Last found program handle
		   event_ref:		The Event to find.
		   time:			The approximate program broadcast time.
		 Out:
		   prog_handle:		The handle of the item specified
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetCachedData(_in_ XCATHANDLE cat_handle,
                                       _in_ XPROGHANDLE prog_handle,
                                       _in_ const MW_CACHED_PRIVATE_DATA *pData);
/*!<
  \Description: Set the cached MW data for the program handle given.
  \Parameters:
		In:
		   cat_handle:		The handle for the catalog
		   prog_handle:		The handle of the item to be updated
		   pData:			The new mw cached data for that program.
  \Returns:
		   XSTATUS_OK             on successful completion
		   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
		   XSTATUS_ERROR          otherwise

\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_SetExtendedData(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
                                         _in_ const MW_EXTENDED_PRIVATE_DATA *pData);
/*!<
  \Description: Set the extended MW data for the program handle given.
  \Parameters:
		In:
		   cat_handle:		The handle for the catalog
		   prog_handle:		The handle of the item to be updated
		   pData:			The new mw extended data for that program.
  \Returns:
		   XSTATUS_OK             on successful completion
		   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
		   XSTATUS_ERROR          otherwise

\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetCachedData(_in_ XCATHANDLE cat_handle,
                                       _in_ XPROGHANDLE prog_handle,
                                       _out_ MW_CACHED_PRIVATE_DATA *pData) ;
/*!<
  \Description: Retrieve the cached MW data for the program handle given.
  \Parameters:
		In:
		   cat_handle:		The handle for the catalog
		   prog_handle:		The handle of the item to be updated
		   pData:			The mw cached data for that program.
  \Returns:
		   XSTATUS_OK             on successful completion
		   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
		   XSTATUS_ERROR          otherwise

\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetExtendedData(_in_ XCATHANDLE cat_handle,
                                         _in_ XPROGHANDLE prog_handle,
                                         _out_ MW_EXTENDED_PRIVATE_DATA *pData );
/*!<
  \Description: Retrieve the extended MW data for the program handle given.
  \Parameters:
		In:
		   cat_handle:		The handle for the catalog
		   prog_handle:		The handle of the item to be updated
		   pData:			The mw extended data for that program.
  \Returns:
		   XSTATUS_OK             on successful completion
		   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
		   XSTATUS_ERROR          otherwise

\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_SetPropDataInternal(XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XCATALOG_PROP prop_num,
											 XCDATA *data,
											 XBOOL do_commit _in_) ;
/*!<
  \Description: Set a data property for the program handle given.
  \Parameters:
		In:
		   cat_handle:		The handle for the catalog
		   prog_handle:		The handle of the item to be updated
		   prop_num:		The property to set.
		   data:			The new data for that property.
  \Returns:
		   XSTATUS_OK             on successful completion
		   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.
		   XSTATUS_ERROR          otherwise

\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPropStringInternal(XCATHANDLE cat_handle _in_,
											  XPROGHANDLE prog_handle _in_,
											  XCATALOG_PROP prop_num _in_,
											  XUCHAR *str _in_,
											  XBOOL do_commit _in_);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPropNumberInternal (XCATHANDLE cat_handle _in_,
											   XPROGHANDLE prog_handle _in_,
											   XCATALOG_PROP prop_num _in_,
											   XULONG val _in_,
											   XBOOL do_commit _in_);
/*!<
  \Description:
  \Parameters:
      \- cat_handle :		catalog handle
      \- prog_handle :		program handle
      \- prop_num :			property number
      \- val :				property value
      \- do_commit :		do commit if property is effecting
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetPropBooleanInternal(XCATHANDLE cat_handle _in_,
                                               XPROGHANDLE prog_handle _in_,
                                               XCATALOG_PROP prop_num _in_,
                                               XBOOL val _in_,
                                               XBOOL do_commit _in_);
/*!<
  \Description: sets boolean property
  \Parameters:
      \- _in_ :
      \- _in_ :
      \- _in_ :
      \- _in_ :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_GetPropertiesInternal(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XCATALOG_PROP *properties_num,
											   XULONG num_properties,
											   XULONG buffer_size,
											   XUSHORT *properties_index,
											   XUCHAR *properties_buffer);
/*!<
  \Description:
  \Parameters:
		In:
		  \- cat_handle :
		  \- prog_handle :
		  \- properties_num :		array of properties to get
		  \- num_properties :		number of properties to get
		  \- buffer_size :			size of properties buffer
		Out:
		  \- properties_index :		index where property is in the array
									 (size=num_properties+1)
		  \- properties_buffer :	buffer of received properties
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_SetPropertiesInternal(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XCATALOG_PROP *properties_num,
											   XULONG num_properties,
											   XULONG buffer_size,
											   XUSHORT *properties_index,
											   XUCHAR *properties_buffer);
/*!<
  \Description:
  \Parameters:
      \- cat_handle :
      \- prog_handle :
      \- properties_num :		array of properties to set
      \- num_properties :		number of properties to set
      \- buffer_size :			size of properties buffer
      \- properties_index :		index where property is in the array
								 (size=num_properties+1)
      \- properties_buffer :	buffer of values to set for the properties
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_CommitDeleteItemInternal(XCATHANDLE cat_handle,
												  XPROGHANDLE prog_handle,
												  XULONG delete_strategy);
/*!<
  \Description: Really delete a program from the PSC. If program is currently
				during record or playback, function will return
				W_CATALOG_WAIT_STOP_RECORD / W_CATALOG_WAIT_STOP_PLAY.
  \Parameters:
		 In:
		   cat_handle:		The handle for the catalog
		   prog_handle:		The handle of the item to be deleted.
		   delete_strategy:	Strategy of deletion.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
XSTATUS CATALOG_ApproxedFreeQuotaInternal (XCATHANDLE cat_handle _in_,
                                           XBOOL addDeleted _in_ ,
                                           XBOOL removeBooked _in_,
                                           XQUOTA_ID quota_id,
                                           XULONG *size _out_);
/*!<
  \Description:
  \Parameters:
		In:
			cat_handle:		catalogHandle
			addDelted:		add to free size the marked to delete program
			removeBooked:	remove future booked programs
			quota_id:		free size is calculated for this quota
		Out:
			size:			size of program
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetRefCountInternal(XCATHANDLE cat_handle,
											XLOCATOR_EVENT *event_ref,
											XTIME *time,
											XULONG *count);
/*!<
  \Description: Get the number of events for a given event ref
  \Parameters:
		 In:
		   cat_handle:		The handle for the catalog
		   event_ref:		The Event to find.
		   time:			The approximate program broadcast time.
		 Out:
		   count:			The number of items for that event ref.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_UpdateNewPSCVersion(XBOOL is_Bridge _in_);
/*!<
  \Description: Do all updates required if upgrading from previous version.
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
/*FOR DEBUG PURPOSES ONLY */
PUBFUNC XSTATUS CATALOG_DisplayInternal (XCATHANDLE cat_handle,
										 XBOOL is_full);
/*!<
  \Description: display all events in catalog
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsSaveRequestFromRBInternal (_in_ XCATHANDLE    hCatalog ,
													 _in_ XPROGHANDLE hProgram ,
													 _out_ XBOOL	*pbRecordRequested );
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetTempSRBInternal (XCATHANDLE cat_handle _in_,
											XPROGHANDLE prog_handle _in_,
											_in_ XBOOL bTempSRB );
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_IsTempSRBInternal (XCATHANDLE cat_handle _in_,
											XPROGHANDLE prog_handle _in_,
											XBOOL *b_TempSaveReviewBuffer _out_);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_Run (void);
/*!<
  \Description: run the catalog (free threads)
				update all lists, and start runing up
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_TimeArrived(void);
/*!<
  \Description: run after time exist
				update scheduler
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_DeleteCleanup (XCATHANDLE cat_handle _in_);
/*!<
  \Description: delete all live paused and to delete programs from catalog
				Cleanup catalog from remains of previous runs
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_DeleteFailedAndHideEventsFile (XCATHANDLE cat_handle _in_);
/*!<
  \Description: Delete all files with failed status event.
                The entry in the catalog remains.
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_IsToBeDeletedItem(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XBOOL *is_to_del _out_ );
/*!<
  \Description: is program going to be deleted soon
				(because its currentlly recording,playing)
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_FilterSort(XCATHANDLE cat_handle,
									filterFUNC filter,
									sortFUNC sort);
/*!<
  \Description: filter and sort catalog.if one of parameters is null,
				no action is done
				NOTE: calling this function twice will create
				filter1&filter2 working. to do only filter 2 ,one needs
				to call clean filter before calling this function again
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetFilterSort (XCATHANDLE cat_handle,
									   filterFUNC *filter,
									   sortFUNC *sort);
/*!<
  \Description: get current filter and sort functions of catalog
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_CleanFilterSort (XCATHANDLE cat_handle, /**/
										 XBOOL b_filter,			/**/
										 XBOOL b_sort			/**/);
/*!<
  \Description: Clean the current filter and/or sort
				(i.e. retrieve all programs in catalog, if you do that
				and refresh afterwards)
  \Parameters:
      \- cat_handle :		catalog handle
      \- b_filter :			clean filter
      \- b_sort :			clean sort
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_FindFirst (XCATHANDLE cat_handle,
									sortFUNC sort,
									XPROGHANDLE *prog_handle);
/*!<
  \Description: find first in sort using pointer to functions
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_FindNext (XCATHANDLE cat_handle,
								   sortFUNC sort,
								   XPROGHANDLE prog_old,
								   XINFOPROGHANDLE *prog_new);
/*!<
  \Description: find next using pointer to functions
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_FindRecByRef(XCATHANDLE cat_handle,
									 XPROGHANDLE *prog_handle,
									 XLOCATOR_EVENT *event_ref,
									 XTIME *time);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetChangesLoop (XBOOL is_loop _in_);
/*!<
  \Description: set changes in a loop to on or off
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsChangesLoop (XBOOL *is_loop _out_);
/*!<
  \Description: is changes in a loop are on or off
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_ChangeLoopCommit (XCATHANDLE cat_handle _in_);
/*!<
  \Description: commit changes done in change loop
				When we have a loop that changes many events in the catalog,
				in order to avoid multiple updates during the loop,
				we turn this flag on, and do the changes, only after
				the update has finished.
				Do all the things that should be done after a change loop.
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS  CATALOG_CommitItem (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle,
									 E_COMMIT_TYPE type);
/*!<
  \Description: commit changes in catalog for one program
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_IsHiddenItem  (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										XBOOL *ishidden);
/*!<
  \Description: is program hidden (shouldn't be seen by application)
  \Parameters:
			ishidden:	is program hidden
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_IsDisappearedItem  (XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XBOOL *is_disappeared);
/*!<
  \Description: is program disappeared from SEMS
  \Parameters:
  \Returns:
\*===========================================================================*/

#ifdef RECORD_EXTENSIONS
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetREXState (
					_in_ XCATHANDLE cat_handle,
					_in_ XPROGHANDLE prog_handle,
					_out_ XCATALOG_REX_STATE *pProgram_rex_state);
/*!<
  \Description: Returns whether a recording is currently in recording extension.
  \Parameters:
      \- cat_handle    		 : IN   The handle for the catalog.
      \- prog_handle   		 : IN   The handle of the program.
      \- pProgram_rex_state : OUT  REX status of the program.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
 #endif

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetHandle (XCATHANDLE *cat_handle _out_);
/*!<
  \Description: return the global, unfiltered catalog handle
  \Parameters:
		Out:
			cat_handle:		the handle of the catalog
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_ComputeBitrates (XCATHANDLE cat_handle _in_,
										 XPROGHANDLE prog_handle _in_,
										 XULONG *maxBitrate _out_,
										 XULONG *maxAverage _out_);
/*!<
  \Description: compute estimations how much bitrate does a program
				of this kind takes.

				NOTE:

				this function can be implemented by adding this attribute
				to the catalog propertiies, or by doing somekind
				of computation (may be by using applictaion function)
				for example based on janers.
				Current implementation will be constant values.
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_ComputeApproxSizeByBitrate (XDURATION duration,
													XULONG max_bitrate,
													XULONG max_average,
													XULONG* size _out_);
/*!<
  \Description: use bit rate calculation to compute program size in kilobytes
  \Parameters:
		In:
			duration:		duration in seconds
			max_bitrate:	bits per second (maximum)
			max_average:	bits per second (average)
		Out:
			size:			size in KB
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_ComputeApproxDurationByBitrate (XULONG size,
														XULONG max_bitrate,
														XULONG max_average,
														XDURATION *duration _out_);
/*!<
  \Description: compute approximate duration by disk size & bitrate
				use bit rate calculation to compute program size in seconds
  \Parameters:
		In:
			size:			size in KB
			max_bitrate:	bits per second (maximum)
			max_average:	bits per second (average)
		Out:
			duration:		duration in seconds

  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_OpenPSCCatalog (XCATHANDLE *cat_handle _out_,
										filterFUNC filter _in_,
										sortFUNC sort _in_,
										_in_ XUCHAR *cat_name);
/*!<
  \Description: opens a catalog for PSC internal use.
  \Parameters:
		 Out:
		   cat_handle:		The handle of the catalog.
		 In:
		   filter:			Filter function for filtering that catalog.
		   sort:			Sort function for sorting that catalog.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_AddLinkedEvent (XCATHANDLE cat_handle,
										XPROGHANDLE prog_handle,
										CATALOG_LINKED_INFO *info _in_);
/*!<
  \Description: add linked event (from EIT info)
  \Parameters:
		In:
			cat_handle:		catalog handle
			prog_handle:	program handle of head of linked event
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_deleteRecordFile (XCATHANDLE cat_handle _in_ ,
										  XPROGHANDLE prog_handle _in_,
										  XBOOL			ignoreRB);
/*!<
  \Description: delete record file using catalog
  \Parameters:
		In:
			cat_handle:		catalog handle
			prog_handle:	program handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
/*FOR DEBUG PURPOSES ONLY */
PUBFUNC XSTATUS CATALOG_DisplayDiskSizes (void);
/*!<
  \Description: display disk sizes
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
/*FOR DEBUG PURPOSES ONLY */
PUBFUNC XSTATUS CATALOG_DisplayProg (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle);
/*!<
  \Description: display one program
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
/*FOR DEBUG PURPOSES ONLY */
PUBFUNC XSTATUS CATALOG_ShortDisplayProg (XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle);
/*!<
  \Description: display one program shortly
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_GetSize(XCATHANDLE cat_handle,
								 XULONG *num);
/*!<
  \Description: size of catalog
				NOTE: same for all filters!!!
  \Parameters:
		Out:
			num:	number of all events in catalog
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
/* MULTI CLIENT */
PUBFUNC XSTATUS CATALOG_CloseClientCatalogs(XCLIENT_ID clientID _in_);
/*!<
  \Description: Close all catalogs connected to a client.
  \Parameters:
		 In:
		   clientID:	ID of a client to close catalogs for.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetItemBookingClient(XPROGRAM_ID prog_id,
											 XCLIENT_ID *client_id);
/*!<
  \Description: Get booking client for that item.
  \Parameters:
		In:
		  \- prog_id :			program id.
		Out:
		  \- client_id :		id of booking client of that program.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetEventRef (XCATHANDLE cat_handle _in_,
									 XPROGHANDLE prog_handle _in_,
									 XLOCATOR_EVENT event_ref _in_);
/*!<
  \Description: Set Event refrence
  \Parameters:
		In:
			cat_handle:		catalog handle
			prog_handle:	program handle
			event_ref:		event ref of program
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetEventRef (XCATHANDLE cat_handle _in_,
									 XPROGHANDLE prog_handle _in_,
									 XLOCATOR_EVENT *event_ref _out_);
/*!<
  \Description: Get  Event refrence
  \Parameters:
		In:
			cat_handle:		catalog handle
			prog_handle:	program handle
		Out:
			event_ref:		event ref of program
  \Returns:
\*===========================================================================*/

/*---------------------------------------------------------------------------*/
#ifdef PURCHASE_FROM_DISK
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetCAPurchasePacket (XCATHANDLE cat_handle _in_,
											 XPROGHANDLE prog_handle _in_,
											 XUCHAR *purchase_packet _in_,
											 XULONG purchase_packet_length _in_);
/*!<
  \Description: Set purchase packet (FECM)for a program
  \Parameters:
		In:
		   cat_handle:				catalog handle.
		   prog_handle:				program handle.
		   purchase_packet:			purchase packet.
		   purchase_packet_length:	length of purchase packet.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetCAPurchasePacket (XCATHANDLE cat_handle _in_,
											 XPROGHANDLE prog_handle _in_,
											 XUCHAR *purchase_packet _out_,
											 XULONG *purchase_packet_length _out_);
/*!<
  \Description: get program ca purchase packet
  \Parameters:
		In:
		   cat_handle:				catalog handle.
		   prog_handle:				program handle.
		Out:
		   purchase_packet:			purchase packet.
		   purchase_packet_length:	length of purchase packet.
  \Returns:
\*===========================================================================*/
 #endif
/*---------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetLinkedNetworkIDs (XCATHANDLE cat_handle _in_,
											 XPROGHANDLE prog_handle _in_,
											 XPROGHANDLE next_prog_handle _in_);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_WriteToDisk (XCATHANDLE cat_handle);
/*!<
  \Description: write catalog to disk
  \Parameters:
			cat_handle:		catalog handle
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetManualRecordLinkedInfo (XCATHANDLE cat_handle _in_,
												   XPROGHANDLE prog_handle _in_,
												   CATALOG_LINKED_INFO *info _out_);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_AdjustManualRecordItemsTimeZone(XDURATION dst _in_);
/*!<
  \Description: SkyPlus specific functions
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_AddManualLinkedEvent (_in_ XCATHANDLE cat_handle,
                                              _in_ XPROGHANDLE prog_handle);
/*!<
  \Description: Adds linked manual record event to the PSC.
  \Parameters:
		In:
			cat_handle: PSC catalog handle
			prog_handle: the manual record program to add a linked event to.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
/*NEW_RB*/
PUBFUNC  XBOOL CATALOG_IsReviewBuffer (XCATHANDLE cat_handle _in_,
									   XPROGHANDLE prog_handle _in_);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XBOOL CATALOG_IsReviewBufferItemByProgId (XPROGRAM_ID prog_id _in_);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_AddReviewBuffer(XCATHANDLE cat_handle,
                                        XPROGHANDLE *prog_handle,
                                        XLOCATOR_EVENT *event_ref);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
/*NEW_RB*/
PUBFUNC  XSTATUS CATALOG_SetTempPlayedRbItem (XCATHANDLE cat_handle _in_,
											  XPROGHANDLE prog_handle _in_,
											  XBOOL	TempPlayedRb _in_);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
/*NEW_RB*/
PUBFUNC  XSTATUS CATALOG_IsTempPlayedRbItem (XCATHANDLE cat_handle _in_,
											 XPROGHANDLE prog_handle _in_,
											 XBOOL * TempPlayedRb);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*---------------------------------------------------------------------------*/
/* New functions added by Joshua Males for "save from RB"*/
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetIsReviewBuffer (_in_ XCATHANDLE hCatalog ,
										   _in_ XPROGHANDLE hProgram ,
										   _in_ XBOOL bIsReviewBuffer );
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetSaveRequestFromRB (_in_ XCATHANDLE hCatalog ,
											  _in_ XPROGHANDLE hProgram ,
											  _in_ XBOOL bRecordRequested );
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_IsSaveRequestFromRB (_in_ XCATHANDLE hCatalog ,
											  _in_ XPROGHANDLE hProgram ,
											  _out_ XBOOL *pbRecordRequested );
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*---------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsLiveItem (XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle,
									XBOOL *isLive);
/*!<
  \Description:
  \Parameters:
		In:
			cat_handle:		catalog handle
			prog_handle:	proram handle
		Out:
			isDeleted:		return is proram marked to be deleted or not
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetProgStartGuardTime (XCATHANDLE cat_handle _in_,
											   XPROGHANDLE prog_handle _in_,
											   XDURATION* start_guard_time _out_);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetProgStopGuardTime (XCATHANDLE cat_handle _in_,
											  XPROGHANDLE prog_handle _in_,
											  XDURATION* stop_guard_time _out_);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetProgramFileName(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XUCHAR *file_name) ;
/*!<
  \Description: get program file name
  \Parameters:
  \Returns: XCATALOG_ERR_FILE_DOESNT_EXIST if file not exist, X_OK otherwise.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsWriteProtect (XCATALOG_PROP prop_num _in_);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsPscCatalog(XCATHANDLE cat_handle,
									 XBOOL *is_psc);
/*!<
  \Description: Check if this catalog belongs to PSC client.
  \Parameters:
		In:
			cat_handle:		Handle of catalog.
		Out:
			is_psc:			Is this a PSC catalog or not
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_CloseProgramHandles (XCATHANDLE cat_handle);
/*!<
  \Description:
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_DeleteItem(XCATHANDLE cat_handle,
								   XPROGHANDLE prog_handle);
/*!<
  \Description: mark program as deleted , and treat it as deleted
  \Parameters:
		In:
			cat_handle:		catalog handle
			prog_handle:	handle of program to be deleted
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_UndeleteItem(XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle);
/*!<
  \Description: mark program as not deleted and resume work on it
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS CATALOG_SetFailedEvent(_in_ XCATHANDLE cat_handle ,
                                       _in_ XPROGHANDLE prog_handle,
                                       _in_ XRECORD_REASON reason,
									   _in_	XREC_REASON_POLICY	policy) ;
/*!<
  \Description: Handles setting event status to Failed including change status and send message
  \Parameters:
		In:
			cat_handle:		catalog handle
			prog_handle:	handle of program to be set as failed
			reason:			The failure reason.
			policy : The record reason updating policy

  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS CATALOG_ConvertProgramIdToFileName (_in_  XPROGRAM_ID prog_id,
                                                    _out_ XSTRING file_name);
/*!<
  \Description: converts program id to file name
  \Parameters: Handles setting event status to Failed including change status and send message
		In:
			prog_id:		program id to be converted
		Out:
			file_name:	   File name matching the program.
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsSavedOrSaveingItemFromRB (_in_ XCATHANDLE         hCatalog ,
													_in_ XPROGHANDLE		hProgram ,
													_out_ XBOOL				*pbRecordRequested );
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsEndlessTunerHolder(XCATHANDLE cat_handle,XPROGHANDLE prog_handle,XBOOL *isTunerOnly);
/*!<
  \Description: Checks if the prog handle is a tuner holder or not.
                This function checks if the strategy of the event
				is STRATEGY_TUNER_HOLDER and if the duration infinate (duration = MAX_DURATION)
  \Parameters:
      \- cat_handle :
      \- prog_handle : of the event to chceck
      \- isTunerOnly :  is it a tuner holder event
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsFileNameInCatalog(_in_ XCATHANDLE cat_handle,
                                            _in_ XPROGRAM_ID prog_id,
                                            _in_ XUCHAR * FileName,
                                            _out_ XBOOL * b_isFileInUse);
/*!<
  \Description: Checks if the filename exists in a Catalog Entry
  \Parameters:
      \- cat_handle : handle of the catalog
      \- prog_id :
      \- FileName : filename to search in the catalog
      \- b_isFileInUse : boolean to indicate whether the filename is found or not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsFileNameInViewedCatalog(_in_ XCATHANDLE cat_handle,
                                                  _in_ XPROGRAM_ID prog_id,
                                                  _in_ XUCHAR * FileName,
                                                  _out_ XBOOL * b_isFileInUse);
/*!<
  \Description: Checks if the filename exists in a Viewed Catalog Entry
  \Parameters:
      \- cat_handle : handle of the catalog
      \- prog_id :
      \- FileName : filename to search in the catalog
      \- b_isFileInUse : boolean to indicate whether the filename is found or not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_DeleteGhostFiles(_in_ XCATHANDLE cat_handle);
/*!<
  \Description:
  \Parameters:
   \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_GetIsBookingDisabled(void);
/*!<
  \Description:
  \Parameters:
  \Returns: XTRUE indicates booking disabled
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetIsBookingDisabled( _in_ XBOOL new_value);
/*!<
  \Description:
  \Parameters: XBOOL to set if booking disabled
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_UpdateRecReason(_in_	XCATHANDLE			cat_handle,
										_in_	XPROGHANDLE			prog_handle,
										_in_	XRECORD_REASON		new_reason,
										_in_	XREC_REASON_POLICY	policy,
										_in_	XBOOL				do_commit);
/*!<
  \Description: Updates a programs record_reason in the catalog according to
	the default policy, or the given policy.
  \Parameters:
      \- cat_handle :	Handle to catalog
      \- prog_handle :	Handle to program
      \- new_reason :	The new record reason
      \- policy : The record reason updating policy
	  \- do_commit :  TRUE if need to commit the record reason.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_CalculateExpirationDate(XCATHANDLE cat_handle,
												XPROGHANDLE prog_handle);
/*!<
  \Description: Calculates expiration date for the program.
				Depends from MED, FED and EED values
  \Parameters:
      \- cat_handle :	Handle to catalog
      \- prog_handle :	Handle to program
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

#endif
