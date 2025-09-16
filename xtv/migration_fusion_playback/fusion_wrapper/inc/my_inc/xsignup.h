/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV signup list
*  Task/Module Name    :
*  File Name           :  XPUSH
*  Author              :
*  Originated          :  8/21/01 17:50
*
*  Description         : XPUSH main include file
*					   :
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 18 $$Author: Mfriedma $$Date: 10/04/04 12:24p $
*
******************************************************************************/

#ifndef XPUSH_H
#define XPUSH_H


#define CLASS_START(classname) /*class classname {private: char _dummyattribute;  public:*/
#define CLASS_END(classname) /*};*/

#include "tv_core.h"
#include "xpush_types.h"


CLASS_START(SignupManager)



typedef XULONG F_BOOKING_PLAY_FLAGS;

/*define xpush bits to be used in catalog*/
#define F_XPUSH_CATALOG_BITS_SAVED (0x1)
#define F_XPUSH_CATALOG_BITS_RESERVE1 (0x2)
#define F_XPUSH_CATALOG_BITS_RESERVE2 (0x4)
#define F_XPUSH_CATALOG_BITS_RESERVE3 (0x8)
#define F_XPUSH_CATALOG_BITS_RESERVE4 (0x10)
#define F_XPUSH_CATALOG_BITS_RESERVE5 (0x20)
#define F_XPUSH_CATALOG_BITS_RESERVE6 (0x40)
#define F_XPUSH_CATALOG_BITS_RESERVE7 (0x80)



typedef enum _XSIGNUP_FILTER_FUNC_TYPE{
	XSIGNUP_FILTER_NONE=0,
	XSIGNUP_FILTER_PRIORITIZER,
	XSIGNUP_FILTER_MANUAL_DELETED,		/*to be used with delete scenario- NOT IMPLEMENTED YET*/
	XSIGNUP_FILTER_MANUAL_NOT_DELETED,	/*to be used with delete scenario- NOT IMPLEMENTED YET*/
	XSIGNUP_FILTER_MANUAL_REC,
        XSIGNUP_FILTER_NON_EXPLICIT_DEL,       /* signups that were not deleted by the user (expired, active, temporary)*/
	XSIGNUP_FILTER_NON_DEL, /* signup that are not deleted */
	XSIGNUP_FILTER_PUSH,	/* signups from PUSH type */
        XSIGNUP_FILTER_DYNAMIC,
	XSIGNUP_FILTER_ACTIVE_SIGNUPS,      /* signups that are their content is being resolved */

        XSIGNUP_FILTER_PROJECT_1,
	XSIGNUP_FILTER_PROJECT_2,
	XSIGNUP_FILTER_PROJECT_3,
	XSIGNUP_FILTER_PROJECT_4,
	XSIGNUP_FILTER_PROJECT_5,
	XSIGNUP_FILTER_PROJECT_6,
	XSIGNUP_FILTER_PROJECT_7,

	XSIGNUP_FILTER_LAST
/* -- End of change -- */
} XSIGNUP_FILTER_FUNC_TYPE;


typedef enum _XSIGNUP_SORT_FUNC_TYPE{
	XSIGNUP_SORT_PRIORITY=0,
	XSIGNUP_SORT_EXPIRATION_TIME,		/*to be used internally if at all-NOT IMPLEMENTED YET*/
	XSIGNUP_SORT_NAME,
	XSIGNUP_SORT_BOOKING_TIME,
	XSIGNUP_SORT_BOOKING_TIME_REVERSE,  /*Sort the booking time reverse(Decending Order of time: Recently booked Series@Top) */

	XSIGNUP_SORT_PROJECT_1=101,
	XSIGNUP_SORT_PROJECT_2,
	XSIGNUP_SORT_PROJECT_3,
	XSIGNUP_SORT_PROJECT_4,
	XSIGNUP_SORT_PROJECT_5,
	XSIGNUP_SORT_PROJECT_6,
	XSIGNUP_SORT_PROJECT_7,

	XSIGNUP_SORT_LAST
/* -- End of change -- */
}XSIGNUP_SORT_FUNC_TYPE;

/*action on deletion*/
typedef enum _E_XSIGNUP_DELETION_ACTION_{
	E_XSIGNUP_DELETION_ACTION_NONE=0,
	E_XSIGNUP_DELETION_ACTION_BOOKED,
	E_XSIGNUP_DELETION_ACTION_ALL,
	E_XSIGNUP_DELETION_ACTION_ALL_BUT_SAVED,
	E_XSIGNUP_DELETION_ACTION_ROLLBACK_SAME_AS_USUAL,/*this should be set for deletion action on rollback only- not for deleteion action*/
#ifdef XTVSER_CONFIG_PROJECT_SKYIT
	E_XSIGNUP_DELETION_ACTION_MAKE_EXPIRY, /*Used for lowering the priorities for SKIT PVOD events in case of reqion bit changes */
#endif /*XTVSER_CONFIG_PROJECT_SKYIT*/
#ifdef XTVSER_FEATURE_BDL
	E_XSIGNUP_DELETION_ACTION_SUSPENDED,
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	E_XSIGNUP_DELETION_ACTION_TRANSCODE_BOOKED,
	E_XSIGNUP_DELETION_ACTION_TRANSCODE_ALL,
#endif
	E_XSIGNUP_DELETION_ACTION_RECORDED_ONLY, /* recorded entries would be ONLY deleted (signup entry RETAINED)  */
	E_XSIGNUP_DELETION_ACTION_BOOKED_BUT_SIGNUP, /* for deletion of all bookings other than signup*/

	E_XSIGNUP_DELETION_ACTION_LAST
} _E_XSIGNUP_DELETION_ACTION;
typedef XUCHAR E_XSIGNUP_DELETION_ACTION;


#if (defined(XTVSER_FEATURE_SIDELOADING_SUPPORT) || defined(FEATURE_SERIES_TRANSCODE_SUPPORT))

typedef enum _E_XSIGNUP_ADD_ACTION_{
	E_XSIGNUP_ADD_ACTION_NONE=0,
	E_XSIGNUP_ADD_ACTION_TO_BE_REC,
	E_XSIGNUP_ADD_ACTION_TO_BE_REC_N_EXT_SERIES_REC,
	E_XSIGNUP_ADD_ACTION_TO_BE_REC_N_EXT_SERIES_REC_N_USER_REC,
	E_XSIGNUP_ADD_ACTION_LAST
} _E_XSIGNUP_ADD_ACTION;

typedef XUCHAR E_XSIGNUP_ADD_ACTION;
#endif

#define XSIGNUP_TRAILER_TOLERANCE_LENGTH (10*MILI_PER_SEC) /* Trailer corruption tolerance for partial recordings */
#define XSIGNUP_CONTENT_TOLERANCE_LENGTH (10*MILI_PER_SEC) /* contnent corruption tolerance for partial recordings */

#define	F_XSIGNUP_BOOKING_DELETION_CRITERIA_NONE			(0x0)
#define F_XSIGNUP_BOOKING_DELETION_CRITERIA_FAILED			(0x1)
#define F_XSIGNUP_BOOKING_DELETION_CRITERIA_PARTIAL			(0x2)
#define F_XSIGNUP_BOOKING_DELETION_CRITERIA_XPUSH_PARTIAL			(0x4)

#define F_XSIGNUP_BOOKING_DELETION_CRITERIA_PARTIAL_AND_FAILED (F_XSIGNUP_BOOKING_DELETION_CRITERIA_FAILED |F_XSIGNUP_BOOKING_DELETION_CRITERIA_PARTIAL)
#define F_XSIGNUP_BOOKING_DELETION_CRITERIA_XPUSH_PARTIAL_AND_FAILED (F_XSIGNUP_BOOKING_DELETION_CRITERIA_FAILED | F_XSIGNUP_BOOKING_DELETION_CRITERIA_PARTIAL | F_XSIGNUP_BOOKING_DELETION_CRITERIA_XPUSH_PARTIAL)


typedef enum _E_XSIGNUP_MSG_TYPE {
	E_XSIGNUP_MSG_TYPE_NONE=290,
	E_XSIGNUP_MSG_TYPE_DELETE,
	E_XSIGNUP_MSG_TYPE_TIMER,
	E_XSIGNUP_MSG_TYPE_CRIDRES_INIT,
	E_XSIGNUP_MSG_TYPE_CRIDRES_RESOLVE,
	E_XSIGNUP_MSG_TYPE_MODIFY_CRIDRES,
	E_XTAG_MSG_TYPE_CHECK_NEXT,
	E_XSIGNUP_MSG_TYPE_DELETE_TRANSCODE,
	E_XSIGNUP_MSG_TYPE_ADD_TRANSCODE,
	E_XSIGNUP_MSG_TYPE_LAST
}E_XSIGNUP_MSG_TYPE;

typedef XUCHAR F_XSIGNUP_BOOKING_DELETION_CRITERIA;

/*make signup visible*/
#ifdef XTVSER_FEATURE_XADS
#define XAD_REDUCED_RESOLUTION_WINDOW_SEC (15*TD_MINUTE)
#endif

#define	F_XSIGNUP_VISIBILITY_FLAGS_NONE			(0x0)
#define	F_XSIGNUP_VISIBILITY_FLAGS_PRIORITIZER	(0x1)
typedef XUCHAR F_XSIGNUP_VISIBILITY_FLAGS;

/* [SY@NDS, 30/06/05] Added for SkyLA */
#ifdef XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER
/*distinguish between implicit and explicit deletions*/
#define	F_XSIGNUP_DELETION_FLAGS_NONE   	(0x0)
#define	F_XSIGNUP_DELETION_FLAGS_EXPLICIT	(0x1)
#define	F_XSIGNUP_DELETION_FLAGS_IMPLICIT	(0x2)
typedef XUCHAR F_XSIGNUP_DELETION_FLAGS;
#endif /*XPUSH_CONFIG_NON_EXPLICIT_DEL_FILTER*/
/* -- End of change -- */

typedef enum _E_XSIGNUP_BOOKING_SAVE_{
	E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL=0,	/*booking is save till disk is full or max num of entires is apssed*/
	E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE=1,	/*booking is save till user choose to delete*/
	E_XSIGNUP_BOOKING_SAVE_TILL_DATE=2			/*not supported at this phase*/
}_E_XSIGNUP_BOOKING_SAVE;
typedef XUCHAR E_XSIGNUP_BOOKING_SAVE;

/*don't book criteria*/
#define F_XSIGNUP_DONT_BOOK_CRITERIA_NEVER					(0x0)
#define F_XSIGNUP_DONT_BOOK_CRITERIA_IF_SUPPRESS			(0x1)
typedef XUCHAR F_XSIGNUP_DONT_BOOK_CRITERIA_FLAGS;

#define XSIGNUP_PRIV_RAM_SIZE	16			/*size of private data on RAM*/
#define XSIGNUP_PRIV_DISK_SIZE	17			/*size of private data on DISK*/


/*signup properties. if not mentioned :disk, properties are stored in ram*/
typedef enum _E__EXT_XSIGNUP_PROP{
	E_XSIGNUP_PROP_AUTO_ID=0,						/* XULONG-AutoNum*/
	E_XSIGNUP_PROP_ID=E_XSIGNUP_PROP_AUTO_ID,						/* XULONG-AutoNum*/
	E_XSIGNUP_PROP_CRID=1,						/* XSTRING-Null-Terminated STRING STRINGSIZE - disk*/
	E_XSIGNUP_PROP_TYPE,						/* XULONG-one of:series,push,pull,reoccuring*/
	E_XSIGNUP_PROP_BRANDING_ID,					/* XULONG-represnt signup logo*/
	E_XSIGNUP_PROP_SHORT_NAME,					/* XSTRING-string names*/
	E_XSIGNUP_PROP_BOOKING_TIME,				/* XULONG - Time this crid was booked by the STB*/
	E_XSIGNUP_PROP_EXPIRE_TIME,					/* XULONG - Time this entry will be removed from the DB*/
	E_XSIGNUP_PROP_DELETION_ACTION,				/* XUCHAR-one of: delete future,delete all but but viewed ppv,delete all*/
	E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA,	/* XUCHAR-any of: delete failed, delete partial*/
	E_XSIGNUP_PROP_DONT_BOOK_CRITERIA,			/* XUCHAR-any of: none, if suppressed*/
	E_XSIGNUP_PROP_NUM_CONTENT,					/* XULONG-max num of content- a number*/
	E_XSIGNUP_PROP_BOOKING_PRIORITY,			/* XULONG-booking priority*/
	E_XSIGNUP_PROP_START_EXT,					/* XULONG-recording extention start in milli seconds*/
	E_XSIGNUP_PROP_END_EXT,						/* XULONG-recording extention start in milli seconds*/
	E_XSIGNUP_PROP_DISK_QUOTA,					/* XULONG-disk quota (user,network etc...)*/
	E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS,		/* XUCHAR-bitmask*/
	E_XSIGNUP_PROP_PLANNER_VISIBILITY,			/* XUCHAR-bit mask*/
	E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,			/* XUCHAR-bitmask*/
	E_XSIGNUP_PROP_BOOKING_STRATEGY,			/* XUCHAR-bitmask*/
	E_XSIGNUP_PROP_BOOKING_SAVE,				/* XUCHAR-save bookings*/
	E_XSIGNUP_PROP_RESOLVE,						/* bool - part of bits*/
	E_XSIGNUP_PROP_PRIV_DATA_RAM,				/* XDATA-data size=XSIGNUP_PRIV_RAM_SIZE*/
	E_XSIGNUP_PROP_PRIV_DATA_DISK,				/* XDATA-data size=XSIGNUP_PRIV_DISK_SIZE*/
	E_XSIGNUP_PROP_LONG_NAME,					/* XSTRING-string names-disk*/
	E_XSIGNUP_PROP_HISTORY_STATE,				/* XULONG-history state of signup*/
	E_XSIGNUP_PROP_IS_GUARD_TIME_ON,			/* XBOOL - is GuardTime used*/
	E_XSIGNUP_PROP_IS_GT_AUTOMATIC_MODE_ON,		/* XBOOL -is automatic mode of GT is used*/
	E_XSIGNUP_PROP_IS_RECORD_LED_ON,			/* XBOOL -is record led on when contnent is recorded*/
	E_XSIGNUP_PROP_IS_ACTIVE,							/* XBOOL -Reserved for future use*/
	E_XSIGNUP_PROP_SUPPORTED_FEATURES,			/*XULONG-what features this entry uses*/
	E_XSIGNUP_PROP_DELETION_ACTION_ON_ROLLBACK,	/*XUCHAR-what should be deleted incase of rollback if this entry isn't supported*/
	E_XSIGNUP_PROP_MANREC_REOCCUR_SELECT_DAYS,	/*Property which contains bit fields representing recurring days of TBR.LSB-Sunday, next LSB-Monday etc.
												Used only for selected days recurring TBRs, that is,
												when (E_XSIGNUP_PACK_PROP_MANREC_REOCCUR == E_MANREC_REOCCUR_SELECT_DAYS)
												Added for TrueVision requirement*/

	E_XSIGNUP_PROP_PARTIAL_CHUNK_POLICY,	    /*XUSHORT-The policy for deciding whether a chunk is partially recorded*/
	E_XSIGNUP_PROP_REPLACE_SUSPENDED_POLICY,    /*XBOOL -The policy for deciding whether how to handle another instance of a suspended content */
	E_XSIGNUP_PROP_REDUCED_RESOLUTION_WINDOW,   /*XBOOL -TRUE means to use a reduced crid resolution window of 15 minutes, FALSE means to use the default crid resolution window */
	E_XSIGNUP_PROP_XTAG_HANDLE,					/* XULONG value which specify the taghandle to be associated*/
	E_XSIGNUP_PROP_IS_PARENTAL_LOCK,			/* XBOOL - TRUE means parental lock is set in catalog else set as FALSE */
	E_XSIGNUP_PACK_PROP_DELETED,                /* XBOOL - TRUE means signup is deleted */
	E_XSIGNUP_PROP_IS_TRANSCODE,				/* XBOOL - TRUE means signup is transcode */
 	E_XSIGNUP_PROP_XDB_DP_SYNC ,                /*only used for EMD projects.This is not added to xdb.used as only a mapping to DP */
    E_XSIGNUP_PROP_EPISODE_START_TIME,          /*XULONG - broadcast start time of the last booked episode of this crid for which recording started.*/
    E_XSIGNUP_PROP_MEDIA_URL,                   /* XSTRING- series or group poster url received in RMD group.db and to be stored in signup.db */
	E_XSIGNUP_PROP_LAST							/* last*/
} E_EXT_XSIGNUP_PROP;

#ifdef XTVSER_FEATURE_EMD_SUPPORT
typedef enum _E_PACK_SIGNUP_PROP{
	E_XSIGNUP_PACK_PROP_HASHED_CRID=E_XSIGNUP_PROP_LAST,
	E_XSIGNUP_PACK_PROP_CRIDRES_STATE,
	E_XSIGNUP_PACK_PROP_TEMP,
	E_XSIGNUP_PACK_PROP_MANREC_TIME,
	E_XSIGNUP_PACK_PROP_MANREC_DURATION,
	E_XSIGNUP_PACK_PROP_MANREC_LOCATOR,
	E_XSIGNUP_PACK_PROP_MANREC_REOCCUR,
	E_XSIGNUP_PACK_PROP_MANREC,
/* [SY@NDS, 30/06/05] Added for SkyLA */
	E_XSIGNUP_PACK_PROP_SIGNUP_DELETION_FLAGS,
	/*[MF@NDS, 30/03/08] added for MOR - to avoid adding manrec crids to cridres when doing rollback*/
	E_XSIGNUP_PACK_PROP_EXPIRE_TIME_OLD,
	E_XSIGNUP_PACK_PROP_UTC_OFFSET_LAST_BOOK,
	E_XSIGNUP_PACK_PROP_TRANSCODE_PROFILES,		/*XDATA - data size = MAX_TRANSCODE_PROFILES * size of (XULONG)*/
	E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_ADD,  /* XBOOL - TRUE means signup is in addition of transcode items*/
	E_XSIGNUP_PACK_PROP_IS_TEMP_TRANSCODE_DEL, /* XBOOL - TRUE means signup is in deletion of transcode items*/
	E_XSIGNUP_PACK_PROP_LAST
}E_PACK_SIGNUP_PROP;
#endif
typedef XULONG E_XSIGNUP_PROP;  /*this is used as we have package and private props too*/


#define SIGNUP_SHORT_NAME_SIZE			64

#define SIGNUP_LONG_NAME_SIZE			256

#define SIGNUP_MEDIA_URL_SIZE           1024

#define MAX_NUM_CONTENT_ALL				((XULONG) 0xffffffff)

typedef void* XSIGNUP_LIST_HANDLE;		/*work as the cursor to db*/

#define XSIGNUP_LIST_ILLEGAL       ((XSIGNUP_LIST_HANDLE) 0) /* illegal catalog handle value */

#define XSIGNUP_ILLEGAL_ROW ((XUSHORT) 0xffff)			/*illegal signup row*/

#define XSIGNUP_ILLEGAL_ID (0)			/*illegal signup id*/

#define XSIGNUP_ILLEGAL_HANDLE {XSIGNUP_ILLEGAL_ID,XSIGNUP_ILLEGAL_ROW}	/*illegal handle*/

#define MAX_TRANSCODE_PROFILES		1

#define TRANSCODE_PROFILE_ILLEGAL   0xFFFFFFFF

#define MAX_LANG_NAME_LENGTH        4

/* define filter function for signup handler, used for series handler only.
NOTE:function access signup db, therefore it requires db read lock*/
typedef XSTATUS (*XSIGNUP_RESOLVE_FILTER_FUNC)/*\XRPC_CB SYNC*/ (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XSIGNUP_HANDLE signup_handle,
										_in_ XRESOLVE_INFO *info                     /* \XRPC IN */ ,
										_in_out_ XBOOL *pContinue_array              /* \XRPC IN OUT SIZEPARAM(array_size) */ ,
										_in_ XULONG array_size);



#define BEST_EVENT_IS_PROGRAM_ID			((XULONG) 0xffffffff)

/* define best event func.
NOTE:function access catalog,so it needs to access psc*/
typedef XSTATUS (*XSIGNUP_BEST_EVENT_FUNC) /*\XRPC_CB SYNC*/ (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											_in_ XSIGNUP_HANDLE signup_handle,
											_in_ XRESOLVE_INFO *info                          /* \XRPC IN */ ,
											_in_ XPROGRAM_ID prog_id,
											_in_ XBOOL *continue_array                        /* \XRPC IN SIZEPARAM(array_size) */ ,
											_in_ XULONG array_size,
											_out_ XULONG *pBestEventIndex                     /* \XRPC OUT */ );

/*XPUSH READY*/
typedef XSTATUS (*XSIGNUP_READY_FUNC) /* \XRPC_CB ASYNC*/ (void);


#ifdef XPUSH_CONFIG_NO_PUSH_TASK
#define XPUSHSEQ_NOTIFY_CLASS BGTASK_MSG_CLASS_XPUSH /* XPUSH Ready message */
#else
#define XPUSHSEQ_NOTIFY_CLASS 256 /* XPUSH Ready message */
#endif
#define XPUSHSEQ_MSG_TYPE_READY E_XPUSH_NOTIFY_READY



/*
The application whish to know about the content which arrived
so the only thing needed the contnent handle, from which we can get client_id etc
*/
/*typedef XSTATUS (*XPUSH_PROGRAM_NOTIFY_FUNC) (XPROGRAM_ID content_handle);*/

#define E_XSIGNUP_NO_MORE_LISTS		171	/*no more xsignup db views*/
#define E_XSIGNUP_INVALID_LIST		172	/*list handle is invalid*/
#define E_XSIGNUP_CANT_SET_PROP		173	/*can't set this property*/
#define E_XSIGNUP_WRONG_TYPE		174	/*property type is wrong*/
#define E_XSIGNUP_INVALID_HANDLE	175 /*handle to row is invalid*/
#define W_XSIGNUP_NO_ITEM			176 /*item not found in db*/
#define W_XSIGNUP_SIGNUP_EXIST		177	/*trying to add an already existing item*/
#define W_XSIGNUP_NOT_READY_YET		178	/*xsignup isn't ready yet*/

/* [SY@NDS, 30/06/05] Added for SkyLA */
/* The following defenition is found in xsignupdb.c*/
#define W_XSIGNUP_DB_FULL			179
#define W_XSIGNUP_ALREADY_DELETED	180

/* [SY@NDS, 10/10/07] Added for the XSIGNUP_TrimToDoList API */
#define W_XSIGNUP_CANT_DEL			181
#define W_XSIGNUP_OVER_SIZE			182

#define E_XSIGNUP_ILLEGAL_PROFILE	183

#define	F_XSIGNUP_EVENT_TYPE_BOOKED      1
#define	F_XSIGNUP_EVENT_TYPE_RECORDED	 2
#define	F_XSIGNUP_EVENT_TYPE_ALL         (F_XSIGNUP_EVENT_TYPE_BOOKED|F_XSIGNUP_EVENT_TYPE_RECORDED)

/* -- End of change -- */

/*added by NA@NDS for Yes phase 3 [5/23/2006 10:45:44 AM]*/
typedef enum _E_XSIGNUP_DYNAMIC_FILTER_COMPARE_ACTION{
	XSIGNUP_DYNAMIC_FILTER_COMPARE_EQUAL =0,
	XSIGNUP_DYNAMIC_FILTER_COMPARE_SMALLER =1,
	XSIGNUP_DYNAMIC_FILTER_COMPARE_BIGGER =2
} E_XSIGNUP_DYNAMIC_FILTER_COMPARE_ACTION;

typedef struct _XSIGNUP_DYNAMIC_FILTER
{
    E_XSIGNUP_PROP prop_num; /*the signup property*/
    void *value;  /* The value of the property - will be converted according to the property*/
    E_XSIGNUP_DYNAMIC_FILTER_COMPARE_ACTION action; /*The compare action */
}XSIGNUP_DYNAMIC_FILTER;

/*The data inserted for sort variable should be as followed:*/
typedef struct _XSIGNUP_DYNAMIC_SORT
{
    XSIGNUP_SORT_FUNC_TYPE   sort_type;
}XSIGNUP_DYNAMIC_SORT;
/*End of adding*/

/* This datasructure holds information about the signup, when a recurring manual recording is being booked -- change originally done for Astro 2B
  * It is used by the XSIGNUP_GET_SERVICE_INFO_FUNC callback to EPGE
  */
typedef struct _XSIGNUP_SERVICE_INFO
{
	 XUSHORT channel_number; 	/* value of E_XCATALOG_PROP_LOGICAL_CHANNEL  for the signup */
	 XUCHAR channel_name[MW_MAX_EVENT_NAME]; 	/* value of E_XCATALOG_PROP_CHANNEL_NAME for the signup */
} XSIGNUP_SERVICE_INFO;


typedef XSTATUS (*XSIGNUP_GET_SERVICE_INFO_FUNC) /* \XRPC_CB SYNC */ ( XPROGHANDLE prog_handle,  XSIGNUP_SERVICE_INFO *signup_service_info);
 /*!<
  \Description: Get the Service related information (like LCN, channel name) from EPGE through this callback to EPGE
  \Parameters:
      \- XSIGNUP_SERVICE_INFO - the strucutre which holds value of  LCN and channel name
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS		 value if error occured
\*===========================================================================*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetReadyFunc (XSIGNUP_READY_FUNC func                                /* \XRPC CALLBACK(300) */ );
/*!<
  \Description: Set ready func
  \Parameters:
      \- func- a callback function initiated when XPUSH finish it initialization.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Term (void);
/*!<
  \Description: Terminates Xpush
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Open ( _out_ XSIGNUP_LIST_HANDLE *signup_list_handle                          /* \XRPC OUT */ ,
                               _in_ XSTRING app_name                                     /* \XRPC IN SIZENULL SIZECONST(256) */  );
/*!<
  \Description: Opens new signup list context
  \Parameters:
      \- psignup_list_handle : The handle for the new signup list
      \- name : A name for the new signup list (can be application name)- for debug purposes only.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Close ( _in_ XSIGNUP_LIST_HANDLE signup_list_handle);
/*!<
  \Description: Closes a signup list context
  \Parameters:
      \- signup_list_handle : IN      The handle for the signup list
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_StartProcess ( _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle);
/*!<
  \Description: Startprocessing changes made to a signup.
                Should be called when an item is changed.
  \Parameters:
      \- signup_list_handle : IN      The handle for the signup list
      \- signup_handle: IN      Handle of the item changed
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FinishProcess ( _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
                                        _in_ XSIGNUP_HANDLE signup_handle,
										_in_ XBOOL do_commit);
/*!<
  \Description: Finish processing changes made to a signup.
                Should be called when an item is added/changed.
  \Parameters:
      \- signup_list_handle : IN      The handle for the signup list
      \- signup_handle: IN      Handle of the item changed
	  \- do_commit: IN      commit change into db , or cancell action

  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FilterSortType(
            _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
            _in_ XSIGNUP_FILTER_FUNC_TYPE filter_type,
            _in_ XSIGNUP_SORT_FUNC_TYPE   sort_type);
/*!<
  \Description: Filter the items in the PSC to create a smaller
                signup list handle and sort the contents of it.

          NOTE: This function modifies the context of the signup list handle.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- filter_type: IN   How to filter the signup list items
      \- sort_type  : IN   How to sort the signup list items
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FilterSortDynamic(
                                          _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                          _in_ void* prop,
                                          _in_ void* sort);
/*!<
  \Description: Filter the signups dynamiclly according to a property and sort.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- prop- IN   the property filtering - should be XSIGNUP_DYNAMIC_FILTER structure
      \- sort- IN   the sort function - should be XSIGNUP_DYNAMIC_SORT structure
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
/*****************************************************************************/
/* XSIGNUP find functions */

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FindFirst (
            _in_  XSIGNUP_LIST_HANDLE       signup_list_handle,
            _out_ XSIGNUP_HANDLE   *pSignup_handle                                              /* \XRPC OUT */ ) ;
/*!<
  \Description: Search through the items in the signup list and find the
                first item that would appear in the specific list view
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
      \- pSignup_handle: OUT  The first item in the signup list.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FindNext (
            _in_  XSIGNUP_LIST_HANDLE       signup_list_handle,
            _in_  XSIGNUP_HANDLE   signup_old,
            _out_ XSIGNUP_HANDLE   *pSignup_new                                                  /* \XRPC OUT */ ) ;
/*!<
  \Description: Search through the items in the signup list and find the
                next item that would appear in specific list view.
  \Parameters:
      \- signup_list_handle: IN   The handle for the signup list
      \- signup_old  : IN   The previous item in the sort order
      \- pSignup_new : OUT  The next item in the sort order
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Add (
								  _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
                                  _in_ XPUSH_CRID		*crid                          /* \XRPC IN */ ,
                                  _out_ XSIGNUP_HANDLE 	        *pSignup_handle                /* \XRPC OUT */
);
/*!<
  \Description: add new signup to signup db
  \Parameters:
	\- signup_list_handle -handle to signup list
    \- crid : crid added
    \- signup_policy : signup policy-if null use default
    \- expiry date : expiray date- if
    \- private_data : signup private data , to be used by application
    \- signup_handle : unique signup id in db
  \Returns: XSTATUS_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FindById ( _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
                                   _out_ XSIGNUP_HANDLE *pSignup_handle                        /* \XRPC OUT */ ,
                                   _in_  XSIGNUP_ID    id);
/*!<
  \Description: Get the handle for the given signupID
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
      \- pSignup_handle: OUT  The handle of the item specified
      \- id          : IN   The signupID to find.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#ifndef XTVSER_FEATURE_EMD_SUPPORT
/*===========================================================================*/
XSTATUS XSIGNUP_AddTranscode (_in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XSIGNUP_HANDLE signup_handle,
										_in_ XULONG* transcode_profileIDs, _in_ XUSHORT no_of_profiles,
																		_in_ E_XSIGNUP_ADD_ACTION action);
/*!<
  \Description: Add the given profies to the transcode signup and sign up itself marked as transcode if it is not transcode signup.
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
      \- signup_handle	    : IN   The handle of the signup
      \-transcode_profileIDs: IN   The transcode profileIds to signup
      \-no_of_profiles	    : IN   The number of profiles.
 	 \-action			    : IN   The type of signup add(see enum E_XSIGNUP_ADD_ACTION)..
  \Returns:
      XSTATUS_OK             			upon successful completion
      E_XSIGNUP_INVALID_LIST 		sign up list handle is invalid
      E_XSIGNUP_INVALID_HANDLE	sign up handle is invalid
      W_XSIGNUP_ALREADY_DELETED	sign up is already deleted
      E_XSIGNUP_ILLEGAL_PROFILE	illegal profile ID is received.
      W_XSIGNUP_SIGNUP_EXIST		given profile is already added
      W_XSIGNUP_OVER_SIZE			max number profiles are already added.
      other XSTATUS value if error occured

\*===========================================================================*/
XSTATUS XSIGNUP_DeleteTranscode (_in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XSIGNUP_HANDLE signup_handle,
												_in_ XULONG* transcode_profileIDs, _in_ XUSHORT no_of_profiles);
/*!<
  \Description: Delete the given profies from the transcode signup and transcode signup itself is deleted if no more profiles exist.
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
      \- signup_handle	    : IN   The handle of the signup
      \-transcode_profileIDs: IN   The transcode profileIds to delete
      \-no_of_profiles	    : IN   The number of profiles.
  \Returns:
      XSTATUS_OK             			upon successful completion
      E_XSIGNUP_INVALID_LIST 		sign up list handle is invalid
      E_XSIGNUP_INVALID_HANDLE	sign up handle is invalid
      W_XSIGNUP_ALREADY_DELETED	sign up is already deleted
      E_XSIGNUP_ILLEGAL_PROFILE	illegal profile ID is received.
      W_XSIGNUP_NO_ITEM			given profilr doesn`t exist in signup
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XSIGNUP_GetTranscodeProfiles (_in_ XSIGNUP_LIST_HANDLE signup_list_handle, _in_ XSIGNUP_HANDLE signup_handle,
                                                            _out_ XULONG* transcode_profileIDs, _out_ XUSHORT* no_of_profiles);
/*!<
  \Description: Get the transcode profiles booked for given signup.
  \Parameters:
      \- signup_list_handle  : IN    The handle for the signup list
      \- signup_handle	    : IN    The handle of the signup
      \-transcode_profileIDs: OUT  The transcode profileIds of signup
      \-no_of_profiles	    : OUT  The number of profiles.
  \Returns:
      XSTATUS_OK             			upon successful completion
      E_XSIGNUP_INVALID_LIST 		sign up list handle is invalid
      E_XSIGNUP_INVALID_HANDLE	sign up handle is invalid
      other XSTATUS value if error occured
\*===========================================================================*/
#else
#ifdef XTVSER_FEATURE_SERIES_TRANSCODE_SUPPORT
PUBFUNC XSTATUS XSIGNUP_PostMsgForTranscodeSignup(_in_ XULONG *src_signup_id,_in_ XULONG *trans_signup_id,_in_ E_XSIGNUP_MSG_TYPE msg_type);
/*!<
  \Description: Posts internal msg to
                a) transcode the existing planner entries which matches the given source signup (or)
                b) to delete the transcodes matching the transcode_signup.

                In case of add transcode, this function will internally post the msg
                "E_XSIGNUP_MSG_TYPE_ADD_TRANSCODE" to xsignup which will inturn call
                XSIGNUP_HandleTempAddTranscodeEx. XSIGNUP_HandleTempAddTranscodeEx will
                take care of adding the planner entries matching the source signup for transcoding.

                In case of delete transcode, this function will internally post the msg
                "E_XSIGNUP_MSG_TYPE_DELETE_TRANSCODE" to xsignup which will inturn call
                XSIGNUP_HandleTempDelTranscodeEx. XSIGNUP_HandleTempDelTranscodeEx will
                take care of deleting the transcode entries corresponding to the trans-signup.

  \Parameters:
      \- src_signup_id        : IN Source signup ID
      \- trans_signup_id      : IN Transcode signup ID
      \- msg_type             : IN Msg type denoting whether to do
                                E_XSIGNUP_MSG_TYPE_ADD_TRANSCODE or
                                E_XSIGNUP_MSG_TYPE_DELETE_TRANSCODE

  \Returns:
      X_OK                        upon successful msg posting
      XSTATUS_ERROR               when error occurs

\*===========================================================================*/
#endif
#endif
#endif
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_FindByCrid (
        _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
        _out_ XSIGNUP_HANDLE	*pSignup_handle                                    /* \XRPC OUT */ ,
        _in_  XPUSH_CRID          *crid                                            /* \XRPC IN */ );

/*!<
  \Description: Get the handle for the given signup
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
      \- pSignup_handle: OUT  The handle of the item specified
      \- pCrid       : IN   The signup crid
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
#ifdef XPUSH_CONFIG_SUPPORT_MATERIAL_ID
PUBFUNC XSTATUS XSIGNUP_FindByMID(
						_in_   XSIGNUP_HANDLE  signup_handle,
						_in_   XCATHANDLE      catalog_handle,
						_in_   XUSHORT         material_id,
						_in_   XUCHAR		   version,
						_out_  XPROGHANDLE     *pProgram_handle);

#endif /*XPUSH_CONFIG_SUPPORT_MATERIAL_ID*/
/*!<
\Description: find the program id of the given signup's material_id.
\Parameters:
	\- signup_handle   : IN  The handle to the signup
	\- catalog_handle  : IN  The handle to the catalog
	\- material_id     : IN  The signup's material_id
	\- version		   : IN  The material id version (0 is a wild-card)
	\- pProgram_handle : OUT The program handle if the material_id in the catalog

\Returns:
	XSTATUS_OK					upon successful completion
	E_XSIGNUP_INVALID_HANDLE	invalid signup handle
other         if an error has occurred
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetPropData(
            _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_ XSIGNUP_HANDLE signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _in_ XDATA         *data                                               /* \XRPC IN */          );
/*!<
  \Description: Set a data property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to set.
      \- pData      : IN   The new data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetPropString(
            _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
            _in_ XSIGNUP_HANDLE			signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _in_ XSTRING				str                                             /* \XRPC IN SIZENULL SIZECONST(256)*/ );
/*!<
  \Description: Set a string property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to set.
      \- str        : IN   The new data for that property (max length depends on the property)
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetPropNumber(
        _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
        _in_ XSIGNUP_HANDLE			signup_handle,
        _in_ E_XSIGNUP_PROP     prop_num,
        _in_ XULONG					val);
/*!<
  \Description: Set a number property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to set.
      \- val        : IN   The new data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetPropBool(
        _in_ XSIGNUP_LIST_HANDLE		signup_list_handle,
        _in_ XSIGNUP_HANDLE			signup_handle,
        _in_ E_XSIGNUP_PROP     prop_num,
        _in_ XBOOL					val);
/*!<
  \Description: Set a bool property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to set.
      \- val        : IN   The new data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropData(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE			signup_handle,
            _in_  E_XSIGNUP_PROP    prop_num,
            _out_ XDATA					*pData                          /* \XRPC OUT */ );
/*!<
  \Description: Get a data property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- pData      : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropString(
            _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_ XSIGNUP_HANDLE			signup_handle,
            _in_ E_XSIGNUP_PROP     prop_num,
            _out_ XSTRING str                                                                /* \XRPC OUT SIZENULL SIZECONST(256) */  );
/*!<
  \Description: Get a string property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- str        : IN   The current data for that property (max length depends on the property)
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropNumber(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XULONG         *pVal                                                      /* \XRPC OUT */ );
/*!<
  \Description: Get a number property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- pVal       : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropBool(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XBOOL         *pVal                                                       /* \XRPC OUT */ );
/*!<
  \Description: Get a bool property for the signup handle given.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to get.
      \- pVal       : OUT  The current data for that property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_IsPropInitilized(
            _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_  XSIGNUP_HANDLE signup_handle,
            _in_  E_XSIGNUP_PROP     prop_num,
            _out_ XBOOL          *pVal                                              /* \XRPC OUT */ );
/*!<
  \Description: Find out if proprty has been set for a given signup
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be updated
      \- prop_num   : IN   The property to check.
      \- pVal       : OUT  XTRUE if the property has been set.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/

/*****************************************************************************/
/* XSIGNUP deletion */

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_CommitDeleteItem(
            _in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
            _in_ XSIGNUP_HANDLE signup_handle);
/*!<
  \Description: Really delete a signup from the signup list. This will
                remove the CATALOG entry and delete the video too.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
      \- signup_handle: IN   The handle of the item to be deleted.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_DeleteAll (_in_ XSIGNUP_LIST_HANDLE signup_list_handle);
/*!<
  \Description: Really delete all of the signups in this signup list.
  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS XSIGNUP_CommitDeleteItemEx( _in_ XCHAR *handle_buffer,
                            _in_  E_XSIGNUP_DELETION_ACTION signup_deletion_action,
							_in_  XBOOL consider_explicit_bookings ,
							_in_ void * contextPtr);
/*!<
  \Description: Extended deletion API for series deletion with flexibility to delete explicitly booked user events
  \Parameters:
  \-handle_buffer : This parameter can have the below formats
	  "series_id:///[series_id in string]"
	  "signup_handle:///[signup_id]//[signup_row]"
	   // NOT SUPPORTED > / "content_id:///[content_id string]"

   \-Signup_deletion_action: The deletion action have one of the values
      E_XSIGNUP_DELETION_ACTION__BOOKED
      E_XSIGNUP_DELETION_ACTION_ALL
      E_XSIGNUP_DELETION_ACTION_RECORDED_ONLY
      E_XSIGNUP_DELETION_ACTION_BOOKED_BUT_SIGNUP

    \-Consider_explicit_bookings: whether to consider user booking/recordings for deletion
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_PropagatePropertyEx (_in_ XCHAR *handle_buffer,
														_in_  XCHAR *prop_name_value,
								  _in_ XBOOL consider_explicit_bookings,
								  _in_ XUSHORT typeof_events);


/*!<
  \Description: Get Lock Status Property API for series based groups.
  \Parameters:
  \-handle_buffer : This parameter can have the below formats
	  "series_id:///[series_id in string]"
	   // NOT SUPPORTED > / "signup_handle:///[signup_id]//[signup_row]"
	   // NOT SUPPORTED > / "content_id:///[content_id string]"

    \-if_any_event_locked: if TRUE, any event if it is locked, GROUP will be considered as LOCKED.
                           if FALSE, if all events arelocked, GROUP will be considered as LOCKED.
    \-pNum: Pointer where the value will be copied.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetGroupLockStatus (_in_ XCHAR *handle_buffer,
                                            _in_ XBOOL if_any_event_locked,
                                            _out_ XBOOL *pNum);

/*===========================================================================*/
#ifdef XPUSH_CONFIG_SUPPORT_MATERIAL_ID
PUBFUNC XSTATUS XSIGNUP_DeleteContentByCrid(
						_in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
						_in_ XSIGNUP_HANDLE	         signup_handle,
						_in_ XUSHORT		         material_id,
						_in_ XUCHAR			         version,
						_in_ E_XSIGNUP_DELETION_ACTION deletion_action);
#endif /*XPUSH_CONFIG_SUPPORT_MATERIAL_ID*/
/*!<
  \Description: delete the content of the signup, without deleting the signup from the
			    signup database. material_id == 0 is used as a wild-card and all signup's
				content will be deleted according to the deletion_action.
  \Parameters:
  \-signup_list_handle - handle to the signup database
  \-signup_handle	   - handle to the signup
  \-material_id        - event's material_id
  \-version			   - material_id version
  \-deletion_action    - delete all signup's content (booked and future) or delete only booked 						 events by this signup.
 \Returns:
      XSTATUS_OK         upon successful completion
      XSTATUS_ERROR      otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_Cleanup (_in_ XSIGNUP_LIST_HANDLE signup_list_handle);
/*!<
  \Description: Delete all temporarily items from signup list.
				NOTE: If signups bookings aren't made under a locked session
				(i.e. write lock add ... finish process write unlock)
				Calling this function may ruin a signup booking.

  \Parameters:
      \- signup_list_handle : IN   The handle for the signup list
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetPropertyInfo (
								_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
								_in_ E_XSIGNUP_PROP prop_num,
								_out_ XUSHORT *pNum_items                                                          /* \XRPC OUT */ ,
								_out_ XPROP_TYPE *pProp_type                                                       /* \XRPC OUT */ );
/*!<
  \Description: Return the size and type of a specific property.
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
      \- prop_num    : IN   The property for which information is requested
      \- pNum_items  : OUT  Number of items the property contains
			NOTE: for regular numeric properties the number will be one,
				  for array properties the number will be the array size and the type will be numeric,
				  for string properties the number will be maximum number of characters in the string.
      \- pProp_type  : OUT  type of property.
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_PropagateProperty (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										   _in_ XCATHANDLE cat_handle,
										   _in_ XSIGNUP_HANDLE signup_handle,
										   _in_ E_XSIGNUP_PROP prop);
/*!<
  \Description: change properties of programs which belong to signup
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
     \- cat_handle  : IN   The handle for the catalog
     \- signup_handle  : IN   The handle for specific signup
     \- prop  : IN   The specific property to change

  \Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_PropagatePriorities (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										   _in_ XCATHANDLE cat_handle);
/*!<
  \Description: change catalog priorities upon signups
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
     \- cat_handle  : IN   The handle for the catalog

  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetServiceRefFromSignup(
                         _in_ XSIGNUP_LIST_HANDLE   signup_list_handle,
                         _in_ XSIGNUP_HANDLE signup_handle,
                         _out_ XLOCATOR_EVENT * service_ref);
/*!<
  \Description: Get service reference from signup
  \Parameters:
      \- signup_list_handle  : IN   The handle for the signup list
     \- signup_handle  : IN   signup handle of any signup
	\- service_ref	: service reference
  \Returns: status X_OK on success , X_ERROR otherwise
 \*===========================================================================*/

 /*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_OverrideBooking (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										   _in_ XCATHANDLE cat_handle,
										   _in_ XSIGNUP_HANDLE signup_handle,
										   _in_ XPROGHANDLE prog_handle);
/*!<
  \Description: steal series events when series is booked as a signup
  \Parameters:
      \- signup_list_handle : signup view
      \- cat_handle : catalog handle
      \- signup_handle : signup handle of series
	  \-prog handle: handle for program
      \- ser_id : series id to steal
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_TrimToDoList(_in_ XULONG max_todo_size);
/*!<
\Description: Cancel as many events that were booked by a recurring booking as
              necessary to get to the max_todo_size requested.
			  This is done by cancelling the events that are furthest in the
			  future and then lowest priority if there is more than one with
			  the same start time. The UCRIDs of the cancelled events will be
			  reported to the CRID Resolver so that they can be re-reported and
			  booked when space becomes available in the ToDo list.
			  If, after deleting all recurring bookings from the ToDo list, the
			  list is still not at the level requested then the function returns
			  W_XSIGNUP_OVER_SIZE.
			  If there are no recurring bookings that can be deleted then the function
			  returns W_XSIGNUP_CANT_DEL.

\Parameters:
  \- max_todo_size - the maximum required size of non-explicit bookings in ToDo
                     list.
\Returns: XSTATUS_OK          if ToDo list does not exceed max_todo_size.
		  W_XSIGNUP_OVER_SIZE the list is still not at the level requested.
		  W_XSIGNUP_CANT_DEL  there are no recurring bookings that can be deleted
		  XSTATUS_ERROR       otherwise
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_GetNumItems ( _in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
				      _out_ XULONG *pNum                                                                                                      /* \XRPC OUT */    );
/*!<
  \Description: return num of items in current view
  \Parameters:
      \- signup_list_handle : handle to view
      \- pNum : number of items in view
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
#ifndef XPUSH_CONFIG_UCRIDS_EXPIRATION_ON  	/* [SY@NDS, 30/06/05] Added for SkyLA */
PUBFUNC XSTATUS XSIGNUP_CheckContentConflict (
									_in_  XSIGNUP_LIST_HANDLE     signup_list_handle,
									_in_ XCATHANDLE cat_handle,
									_in_ XPROGHANDLE new_prog_handle,
									_in_ XPUSH_UCRID new_ucrid,
									_out_ XBOOL *is_conf                                                   /* \XRPC OUT */ );
#endif /*XPUSH_CONFIG_UCRIDS_EXPIRATION_ON*/
/*!<
  \Description: check if there is a contnent conflcit and delete lower content
  \Parameters:
  \signup_list_handle-handle to view
  \cat_handle-catalog handle
  \new_prog_handle-new program to check if conflicting
  \new_ucrid - ucrid of new program
  \is_conf-return true if there were higher programs which conflicted with this program
  \Returns:
\*===========================================================================*/


/*===========================================================================*/
#ifndef XPUSH_CONFIG_UCRIDS_EXPIRATION_ON  	/* [SY@NDS, 30/06/05] Added for SkyLA */
PUBFUNC XSTATUS XSIGNUP_DelContentConflict (
									_in_ XCATHANDLE cat_handle,
									_in_ XPROGHANDLE new_prog_handle,
			                        _in_ XPUSH_UCRID new_ucrid);
#endif /*XPUSH_CONFIG_UCRIDS_EXPIRATION_ON*/
/*!<
  \Description: delete lower content
  \Parameters:
    \-cat_handle-catalog handle
    \-new_prog_handle-new program to check if conflicting
    \-new_ucrid - ucrid of new program
  \Returns:
\*===========================================================================*/

/*the following functions can't run using bridge as they include locator as a parameter*/
#ifndef XPUSH_CONFIG_BRIDGE

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_SetBestEventFunc (XSIGNUP_BEST_EVENT_FUNC func);
/*!<
  \Description: Set system best event func
  \Parameters:
      \- func-func for finding best event in system
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occurred
\*===========================================================================*/

/*===========================================================================*/
#define XSIGNUP_SetResolveFilterFunc XSIGNUP_SetSeriesFilterFunc
PUBFUNC XSTATUS XSIGNUP_SetResolveFilterFunc (XSIGNUP_RESOLVE_FILTER_FUNC func);
/*!<
  \Description: Set resolution filter func
  \Parameters:
      \- func-filter func for series type
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_CheckContentConflictEx (
											_in_ XSIGNUP_LIST_HANDLE signup_list_handle						/* \XRPC IN */,
											_in_ XCATHANDLE          cat_handle								/* \XRPC IN */,
											_in_ XPROGHANDLE         new_prog_handle,
						_in_ XPUSH_CONTENT_REF *new_content_ref                                            /* \XRPC IN */ ,
						_out_ XBOOL *is_conf                                                               /* \XRPC OUT */ );
/*!<
\Description: check if there is a contnent conflcit and delete lower content
\Parameters:
  \-signup_list_handle-handle to view
  \-cat_handle-catalog handle
  \-new_prog_handle-new program to check if conflicting
  \-new_content_ref - content_ref structure that contains ucrid of new program
  \-is_conf-return true if there were higher programs which conflicted with this program
\Returns:
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS XSIGNUP_DelContentConflictEx (	_in_ XCATHANDLE cat_handle,
											  _in_ XPROGHANDLE new_prog_handle,
						_in_ XPUSH_CONTENT_REF *new_content_ref                                         /* \XRPC IN */ );
/*!<
\Description: delete lower content
\Parameters:
  \-cat_handle-catalog handle
  \-new_prog_handle-new program to check if conflicting
  \-new_content_ref - content_ref structure that contains ucrid of new program
\Returns:
\*===========================================================================*/
                                                                                                       /* \XRPC_OFF */

/*===========================================================================*/
XSTATUS CRIDChannelToXLocator(XUCHAR* sub_str                                                          /* \XRPC IN OUT */ ,
			      XLOCATOR_EVENT* locator                                                   /* \XRPC IN OUT */ );
/* \Description:Callback function to be supplied by UI:
   CRIDChannelToXLocator
   ---------------------
   This is an externally defined conversion util to be used by XPush.
   The input string sub_str comes in the format
     "xxxxxxxxyyyyzz"
   where
     xxxxxxxx = 8 digit hex service id
     yyyy     = 4 digit hex network id
     zz       = 2 digit hex ts_id
   which is converted into an XLOCATOR_EVENT
  \Parameters:
  \sub_str-the string
  \locator-the event locator
  \Returns:
\*===========================================================================*/
                                                                                                        /* \XRPC_ON */
#endif

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS XSIGNUP_SignupRefresh (
						_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
						_in_ XSIGNUP_HANDLE      signup_handle);
/*!<
  \Description: Refresh signup resolutions. This function applies the signup's
			    configuration regarding future related content. It should be called after
				modifying any property that may affect future resolutions.
  \Parameters:
  \signup_list_handle - a handle to the signup database
  \signup_handle - a handle to the signup
  \Returns:
\*---------------------------------------------------------------------------*/


/*===========================================================================*/
/*Added by NA@NDS 20.6.2005 in order to enable the EPGE to lock and unlock the signup db see CQ1431  */
PUBFUNC XSTATUS XSIGNUP_LockDB (_in_ XSIGNUP_LIST_HANDLE signup_list_handle);

/*!<
  \Description: lock signup database
  \Parameters:
      \- signup_list_handle : The handle for the signup list
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
/*Added by NA@NDS 20.6.2005 in order to enable the EPGE to lock and unlock the signup db see CQ1431  */
PUBFUNC XSTATUS XSIGNUP_UnlockDB (_in_ XSIGNUP_LIST_HANDLE signup_list_handle);

/*!<
  \Description: unlock signup database
  \Parameters:
      \- signup_list_handle : The handle for the signup list
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
/*===========================================================================*/
 PUBFUNC XSTATUS XSIGNUP_MakeContentRef (_in_ XPUSH_UCRID            ucrid,
									      _in_ XTIME                  *ucrid_expiration_time                        /* \XRPC IN */  ,
									      _in_ XLOCATOR               *locator                                      /* \XRPC IN */  ,
									      _in_ XTIME                  *locator_expiration_time                      /* \XRPC IN */  ,
									      _out_ XPUSH_CONTENT_REF     *content_ref                                  /* \XRPC OUT */  );
/*!<
\Description: Create a content ref structure with the provided parameters
\Parameters:
  \- ucrid:
  \- ucrid_expiration_time:
  \- locator:
  \- locator_expiration_time:
  \- content_ref:
\Returns: XSTATUS_OK if ok, other if error
\=============================================================================*/

#ifdef XPUSH_CONFIG_PVOD

typedef struct _XPUSH_XSIGNUP_INFO {
	XPUSH_CRID crid;
    XULONG      priority;
}XPUSH_XSIGNUP_INFO;

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_RegisterPVOD (_in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
				      _in_ XPUSH_XSIGNUP_INFO	* signup_info                                        /* \XRPC IN */ ,
				      _out_ XSIGNUP_HANDLE *pSignup_handle                                           /* \XRPC OUT */ );

/*!<
  \Description: Register a signup with application defaults
  \Parameters:
      \- signup_list_handle : The handle for the signup list
      \- signup_info : The application non default values
      \- pSignup_handle : The signup handle
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_UnRegisterPVOD (_in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
								_in_ XSIGNUP_HANDLE signup_handle);

/*!<
  \Description: Register a signup with application defaults
  \Parameters:
      \- psignup_list_handle : The handle for the signup list
      \- signup_handle : the signup_handle
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_RegisterPromoPVOD (_in_ XSIGNUP_LIST_HANDLE	   signup_list_handle,
						  _in_ XPUSH_XSIGNUP_INFO	* signup_info										 /* \XRPC IN */ ,
						  _out_ XSIGNUP_HANDLE *pSignup_handle											 /* \XRPC OUT */ );

/*!<
 \Description: Register a signup with application defaults
 \Parameters:
  \- signup_list_handle : The handle for the signup list
  \- signup_info : The application non default values
  \- pSignup_handle : The signup handle
  \Returns:
  XSTATUS_OK			 upon successful completion
  other XSTATUS value if error occured
\*===========================================================================*/


#endif
PUBFUNC XSTATUS XSIGNUP_SetServiceInfoFunc(XSIGNUP_GET_SERVICE_INFO_FUNC func);

/*!<
  \Description: Set the callback func to get the service informtion for the signup in manual recording
  \Parameters:
      \-  func- the callback function to EPGE
      \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

CLASS_END(SignupManager)


#ifdef XTVSER_FEATURE_EMD_SUPPORT
PUBFUNC  XSTATUS XSIGNUP_GetPropBoolFromEvoDB (
                            _in_ XSIGNUP_LIST_HANDLE        signup_list_handle,
                            _in_ XSIGNUP_HANDLE             signup_handle,
                            _in_ E_XSIGNUP_PROP             prop,
                            _out_ XBOOL                     *pVal
                            );

PUBFUNC XSTATUS XSIGNUP_SetDPSyncInProgress(XBOOL state);
XULONG XSIGNUP_GetDPSyncInProgress(void);
PUBFUNC XSTATUS XSIGNUP_DeleteCleanup(void);
PUBFUNC void XSIGNUP_GroupDeletionConfirmationCallback(void *trans_ids, XULONG num_of_ids, void *handle);
#endif

#endif /* XSIGNUP_H*/
