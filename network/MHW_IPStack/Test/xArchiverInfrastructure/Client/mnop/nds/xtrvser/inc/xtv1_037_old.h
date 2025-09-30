/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: old XT-T037 definitions

  ===========================================================================
  VSS file:    $Workfile: xtv1_037_old.h $    $Revision: 7 $
  VSS last change:    $Author: Rnimrod $    $Date: 7/26/04 2:40p $    $Modtime: 7/26/04 2:31p $

\*****************************************************************************/


#ifndef _XTV1_037_OLD_H_
#define _XTV1_037_OLD_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************/

#define PSC_MAX_FILE_NAME	XFILE_NAME_MAX_LEN


/*****************************************************************************/
/* support old reason names */

typedef XRECORD_REASON    E_RECORD_REASON;

#define E_REC_ERR_REASON_OKAY    E_XREC_ERR_REASON_OK
#define E_REC_ERR_REASON_REQUESTED    E_XREC_ERR_REASON_REQUESTED
#define E_REC_ERR_REASON_RESTARTED    E_XREC_ERR_REASON_RESTARTED
#define E_REC_ERR_REASON_TIME_PASSED    E_XREC_ERR_REASON_TIME_PASSED
#define E_REC_ERR_REASON_NO_DISK    E_XREC_ERR_REASON_NO_DISK
#define E_REC_ERR_REASON_NO_CONNECTION    E_XREC_ERR_REASON_NO_CONNECTION
#define E_REC_ERR_REASON_RECORD_NEVER_ENDED    E_XREC_ERR_REASON_RECORD_NEVER_ENDED
#define E_REC_ERR_REASON_STOP_BEFORE_START    E_XREC_ERR_REASON_STOP_BEFORE_START
#define E_REC_ERR_REASON_TIMEOUT    E_XREC_ERR_REASON_TIMEOUT
#define E_REC_ERR_REASON_TUNER_NOT_RELEASED    E_XREC_ERR_REASON_TUNER_NOT_RELEASED
#define E_REC_ERR_RETRY_FAILED    E_XREC_ERR_RETRY_FAILED
#define E_REC_ERR_UNREALIZE_FAIL    E_XREC_ERR_UNREALIZE_FAIL
#define E_REC_ERR_REALIZE_FAIL    E_XREC_ERR_REALIZE_FAIL
#define E_REC_ERR_SVL_FAIL    E_XREC_ERR_SVL_FAIL
#define E_REC_ERR_SVL_INDEX_FAIL    E_XREC_ERR_SVL_INDEX_FAIL
#define E_REC_ERR_CURRENT_EVENT_IS_LATER    E_XREC_ERR_CURRENT_EVENT_IS_LATER
#define E_REC_ERR_REASON_EIT_OK    E_XREC_ERR_REASON_EIT_OK
#define E_REC_WARN_REASON_WRONG_TIMING    E_XREC_WARN_REASON_WRONG_TIMING
#define E_REC_WARN_REASON_TUNE_FAILED    E_XREC_WARN_REASON_TUNE_FAILED
#define E_REC_WARN_REASON_SERVICE_FAILED    E_XREC_WARN_REASON_SERVICE_FAILED
#define E_REC_WARN_REASON_RECORD_FAILED    E_XREC_WARN_REASON_RECORD_FAILED
#define E_REC_WARN_REASON_PROGRAM_FAILED    E_XREC_WARN_REASON_PROGRAM_FAILED
#define E_REC_WARN_REASON_STREAM_FAILED    E_XREC_WARN_REASON_STREAM_FAILED
#define E_REC_WARN_REASON_RECORD_STOPPED    E_XREC_WARN_REASON_RECORD_STOPPED
#define E_REC_WARN_REASON_CA_NEED_CARD    E_XREC_WARN_REASON_CA_NEED_CARD
#define E_REC_WARN_REASON_CA_NO_ALLOW    E_XREC_WARN_REASON_CA_NO_ALLOW
#define E_REC_WARN_REASON_CA_UNKNOWN    E_XREC_WARN_REASON_CA_UNKNOWN
#define E_REC_WARN_REASON_PROGRAM_DELETED    E_XREC_WARN_REASON_PROGRAM_DELETED
#define E_REC_WARN_REASON_CONFLICT    E_XREC_WARN_REASON_CONFLICT
#define E_REC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE    E_XREC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE
#define E_REC_WARN_REASON_SERVICE_NON_AVAILABLE    E_XREC_WARN_REASON_SERVICE_NON_AVAILABLE
#define E_REC_ERR_REASON_UNKNOWN    E_XREC_ERR_REASON_UNKNOWN
#define E_REC_WARN_REASON_UNKNOWN    E_XREC_WARN_REASON_UNKNOWN


/*****************************************************************************/
/* event booking strategy values */
typedef enum _F_E_STRATEGY{
	F_E_STRATEGY_XTV = 0,
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	F_E_STRATEGY_SOFTWARE_DOWNLOAD = 1,
#endif
	F_E_STRATEGY_TUNER_HOLDER = 2,
	F_E_STRATEGY_LINK = 3,
	F_E_STRATEGY_SERIES = 4,
	F_E_STRATEGY_RESUME_RECORDING = 5,
	F_E_STRATEGY_XTV_REMIND = 7
} F_E_STRATEGY;

#define STRATEGY_SET_XTV(val)				X_SET_BIT(val,F_E_STRATEGY_XTV)
#define STRATEGY_SET_SOFTWARE_DOWNLOAD(val)	X_SET_BIT(val,F_E_STRATEGY_SOFTWARE_DOWNLOAD)
#define STRATEGY_SET_TUNER_HOLDER(val)		X_SET_BIT(val,F_E_STRATEGY_TUNER_HOLDER)
#define STRATEGY_SET_XTV_REMIND(val)		X_SET_BIT(val,F_E_STRATEGY_XTV_REMIND)
#define STRATEGY_SET_LINK(val)				X_SET_BIT(val,F_E_STRATEGY_LINK)
#define STRATEGY_SET_SERIES(val)            X_SET_BIT(val,F_E_STRATEGY_SERIES)
#define STRATEGY_SET_RESUME_RECORDING(val)	X_SET_BIT(val,F_E_STRATEGY_RESUME_RECORDING)

#define STRATEGY_CLR_XTV(val)				X_CLR_BIT(val,F_E_STRATEGY_XTV)
#define STRATEGY_CLR_SOFTWARE_DOWNLOAD(val)	X_CLR_BIT(val,F_E_STRATEGY_SOFTWARE_DOWNLOAD)
#define STRATEGY_CLR_TUNER_HOLDER(val)		X_CLR_BIT(val,F_E_STRATEGY_TUNER_HOLDER)
#define STRATEGY_CLR_XTV_REMIND(val)		X_CLR_BIT(val,F_E_STRATEGY_XTV_REMIND)
#define STRATEGY_CLR_LINK(val)				X_CLR_BIT(val,F_E_STRATEGY_LINK)
#define STRATEGY_CLR_SERIES(val)            X_CLR_BIT(val,F_E_STRATEGY_SERIES)
#define STRATEGY_CLR_RESUME_RECORDING(val)	X_CLR_BIT(val,F_E_STRATEGY_RESUME_RECORDING)

#define STRATEGY_IS_XTV(val)				X_IS_BIT_SET(val,F_E_STRATEGY_XTV)
#define STRATEGY_IS_SOFTWARE_DOWNLOAD(val)	X_IS_BIT_SET(val,F_E_STRATEGY_SOFTWARE_DOWNLOAD)
#define STRATEGY_IS_TUNER_HOLDER(val)		X_IS_BIT_SET(val,F_E_STRATEGY_TUNER_HOLDER)
#define STRATEGY_IS_XTV_REMIND(val)			X_IS_BIT_SET(val,F_E_STRATEGY_XTV_REMIND)
#define STRATEGY_IS_LINK(val)				X_IS_BIT_SET(val,F_E_STRATEGY_LINK)
#define STRATEGY_IS_SERIES(val)             X_IS_BIT_SET(val,F_E_STRATEGY_SERIES)
#define STRATEGY_IS_RESUME_RECORDING(val)	X_IS_BIT_SET(val,F_E_STRATEGY_RESUME_RECORDING)


/*****************************************************************************/
/* program extended status */

typedef XUCHAR       XEVENT_EXT_STATUS; /* bit mask of the values below */

typedef enum {
	F_E_EXT_COPY=0,			/*is program to be copied or not*/
	F_E_EXT_COPIED,			/*was program copied or not*/
	F_E_EXT_VIEWED,			/*was program viewed or not*/
	F_E_EXT_KEEP,			/*is program kept or not*/
	F_E_EXT_TAPING_ALLOWED, /*is program allowed to be taped*/
	F_E_EXT_CA_VIEWED,		/*is ppv program viewed (i.e. charged)*/
	F_E_EXT_SCHEDULE_CHANGED, /*was program schedule changed*/
	F_E_EXT_PARENT_EVENT_VALID /* parent event id is valid */
} F_E_EXT_STAT;

#define EXT_STAT_SET_COPY(val)				X_SET_BIT(val,F_E_EXT_COPY)
#define EXT_STAT_SET_COPIED(val)			X_SET_BIT(val,F_E_EXT_COPIED)
#define EXT_STAT_SET_VIEWED(val)			X_SET_BIT(val,F_E_EXT_VIEWED)
#define EXT_STAT_SET_KEEP(val)				X_SET_BIT(val,F_E_EXT_KEEP)
#define EXT_STAT_SET_TAPING_ALLOWED(val)	X_SET_BIT(val,F_E_EXT_TAPING_ALLOWED)
#define EXT_STAT_SET_CA_VIEWED(val)			X_SET_BIT(val,F_E_EXT_CA_VIEWED)
#define EXT_STAT_SET_SCHEDULE_CHANGED(val)	X_SET_BIT(val,F_E_EXT_SCHEDULE_CHANGED)
#define EXT_STAT_SET_PARENT_EVENT_VALID(val)	X_SET_BIT(val,F_E_EXT_PARENT_EVENT_VALID)

#define EXT_STAT_CLR_COPY(val)				X_CLR_BIT(val,F_E_EXT_COPY)
#define EXT_STAT_CLR_COPIED(val)			X_CLR_BIT(val,F_E_EXT_COPIED)
#define EXT_STAT_CLR_VIEWED(val)			X_CLR_BIT(val,F_E_EXT_VIEWED)
#define EXT_STAT_CLR_KEEP(val)				X_CLR_BIT(val,F_E_EXT_KEEP)
#define EXT_STAT_CLR_TAPING_ALLOWED(val)	X_CLR_BIT(val,F_E_EXT_TAPING_ALLOWED)
#define EXT_STAT_CLR_CA_VIEWED(val)			X_CLR_BIT(val,F_E_EXT_CA_VIEWED)
#define EXT_STAT_CLR_SCHEDULE_CHANGED(val)	X_CLR_BIT(val,F_E_EXT_SCHEDULE_CHANGED)
#define EXT_STAT_CLR_PARENT_EVENT_VALID(val)	X_CLR_BIT(val,F_E_EXT_PARENT_EVENT_VALID)

#define EXT_STAT_IS_COPY(val)				X_IS_BIT_SET(val,F_E_EXT_COPY)
#define EXT_STAT_IS_COPIED(val)				X_IS_BIT_SET(val,F_E_EXT_COPIED)
#define EXT_STAT_IS_VIEWED(val)				X_IS_BIT_SET(val,F_E_EXT_VIEWED)
#define EXT_STAT_IS_KEEP(val)				X_IS_BIT_SET(val,F_E_EXT_KEEP)
#define EXT_STAT_IS_TAPING_ALLOWED(val)		X_IS_BIT_SET(val,F_E_EXT_TAPING_ALLOWED)
#define EXT_STAT_IS_CA_VIEWED(val)			X_IS_BIT_SET(val,F_E_EXT_CA_VIEWED)
#define EXT_STAT_IS_SCHEDULE_CHANGED(val)	X_IS_BIT_SET(val,F_E_EXT_SCHEDULE_CHANGED)
#define EXT_STAT_IS_PARENT_EVENT_VALID(val)	X_IS_BIT_SET(val,F_E_EXT_PARENT_EVENT_VALID)


/*****************************************************************************/
/* program extended flags */

typedef XUCHAR       X_EXT_FLAGS; /* bit mask of the values below */

typedef enum {
	F_E_EXT_OPPV			=0,		/*is program is OPPV or not*/
	F_E_EXT_MANUAL_REC		=1,		/*NEW_MANREC*/
	F_E_EXT_REVIEW_BUFFER	=2,		/*NEW_RB*/
	F_E_EXT_DST				=3,		/*NEW_DST*/
	F_E_EXT_TEMP_PLAYED_RB	=4,		/*NEW_DST*/
	F_E_EXT_INFO_AVAILABLE	=5,		/*NEW_SL*/ /* If information is available for this program or not.*/
	F_E_EXT_TEMP_DELETION_STATE = 6,
	F_E_EXT_REC_RB_REQ		=7		/*RB_SAVE*/
} F_E_EXT_FLAGS;

#define EXT_FLAGS_SET_OPPV(val)				X_SET_BIT(val,F_E_EXT_OPPV)		/*NEW_OPPV*/
#define EXT_FLAGS_SET_MANUAL_REC(val)		X_SET_BIT(val,F_E_EXT_MANUAL_REC)		/*NEW_MANREC*/
#define EXT_FLAGS_SET_REVIEW_BUFFER(val)	X_SET_BIT(val,F_E_EXT_REVIEW_BUFFER)		/*NEW_RB*/
#define EXT_FLAGS_SET_DST(val)				X_SET_BIT(val,F_E_EXT_DST)		/*NEW_DST*/
#define EXT_FLAGS_SET_TEMP_PLAYED_RB(val)	X_SET_BIT(val,F_E_EXT_TEMP_PLAYED_RB)		/*NEW_RB*/
#define EXT_FLAGS_SET_INFO_AVAILABLE(val)	X_SET_BIT(val,F_E_EXT_INFO_AVAILABLE)		/*NEW_SL*/
#define EXT_FLAGS_SET_TEMP_DELETE(val)      X_SET_BIT(val,F_E_EXT_TEMP_DELETION_STATE)
#define EXT_FLAGS_SET_REC_RB_REQ(val)		X_SET_BIT(val,F_E_EXT_REC_RB_REQ)		/*RB_SAVE*/

#define EXT_FLAGS_CLR_OPPV(val)				X_CLR_BIT(val,F_E_EXT_OPPV)		/*NEW_OPPV*/
#define EXT_FLAGS_CLR_MANUAL_REC(val)		X_CLR_BIT(val,F_E_EXT_MANUAL_REC)		/*NEW_MANREC*/
#define EXT_FLAGS_CLR_REVIEW_BUFFER(val)	X_CLR_BIT(val,F_E_EXT_REVIEW_BUFFER)		/*NEW_RB*/
#define EXT_FLAGS_CLR_DST(val)				X_CLR_BIT(val,F_E_EXT_DST)		/*NEW_DST*/
#define EXT_FLAGS_CLR_TEMP_PLAYED_RB(val)	X_CLR_BIT(val,F_E_EXT_TEMP_PLAYED_RB)		/*NEW_RB*/
#define EXT_FLAGS_CLR_INFO_AVAILABLE(val)	X_CLR_BIT(val,F_E_EXT_INFO_AVAILABLE)		/*NEW_SL*/
#define EXT_FLAGS_CLR_TEMP_DELETE(val)      X_CLR_BIT(val,F_E_EXT_TEMP_DELETION_STATE)
#define EXT_FLAGS_CLR_REC_RB_REQ(val)		X_CLR_BIT(val,F_E_EXT_REC_RB_REQ)		/*RB_SAVE*/

#define EXT_FLAGS_IS_OPPV(val)				X_IS_BIT_SET(val,F_E_EXT_OPPV)	/*NEW_OPPV*/
#define EXT_FLAGS_IS_MANUAL_REC(val)		X_IS_BIT_SET(val,F_E_EXT_MANUAL_REC)	/*NEW_MANREC*/
#define EXT_FLAGS_IS_REVIEW_BUFFER(val)		X_IS_BIT_SET(val,F_E_EXT_REVIEW_BUFFER) /*NEW_RB*/
#define EXT_FLAGS_IS_DST(val)				X_IS_BIT_SET(val,F_E_EXT_DST) /*NEW_DST*/
#define EXT_FLAGS_IS_TEMP_PLAYED_RB(val)	X_IS_BIT_SET(val,F_E_EXT_TEMP_PLAYED_RB)		/*NEW_RB*/
#define EXT_FLAGS_IS_INFO_AVAILABLE(val)	X_IS_BIT_SET(val,F_E_EXT_INFO_AVAILABLE)		/*NEW_SL*/
#define EXT_FLAGS_IS_TEMP_DELETION_STATE(val) X_IS_BIT_SET(val,F_E_EXT_TEMP_DELETION_STATE)		/*NEW 2SR*/
#define EXT_FLAGS_IS_REC_RB_REQ(val)		X_IS_BIT_SET(val,F_E_EXT_REC_RB_REQ)		/*RB_SAVE*/


/*****************************************************************************/
/* Catalog sort functions */

#define E_XSORT_TUNER	E_XSORT_TUNER_PRIORITY
#define E_XSORT_DISK	E_XSORT_DISK_PRIORITY
#define E_XSORT_BY_PRIORITIES	E_XSORT_RESERVED_2


#ifndef RECORD_EXTENSIONS
#define E_XSORT_TIME_EXTENDED		E_XSORT_TIME
#endif


/*****************************************************************************/
/* event priority values */

typedef enum E_XPRIORITY_ {
    E_XPRIORITY_NULL=0,
	E_XPRIORITY_RESERVED_1=1,
	E_XPRIORITY_RESERVED_2=2,
    E_XPRIORITY_LIVE=3,
	E_XPRIORITY_LOW=4,	/*For APP usage*/
	E_XPRIORITY_MID=5,	/*For APP usage*/
	E_XPRIORITY_HIGH=6,	/*For APP usage*/

	E_XPRIORITY_LAST	 /* dummy - last enum value */
} E_XPRIORITY;

#define E_XPRIORITY_IDLE	E_XPRIORITY_LIVE

#define PRIORITIES_DEFINED  /* this definition must be removed when E_XPRIORITY will be removed from PSC */


/*****************************************************************************/
/* XCONFLICT definitions section */

/* event conflicts flags */
typedef enum XCATALOG_CONFLICT_ {
	F_XCATALOG_CONFLICT_NONE=0,
	F_XCATALOG_CONFLICT_TUNER = 0x01, /* current tuner conflict */
	F_XCATALOG_CONFLICT_BOOKING = 0x02, /* predicted tuner conflict between booked programs*/
	F_XCATALOG_CONFLICT_DISK = 0x04 /* disk conflict */
} XCATALOG_CONFLICT;


/*****************************************************************************/

/* old conflict types */
#define E_XCONFLICT_TUNER 0
#define E_XCONFLICT_DISK 1
#define E_XCONFLICT_TUNER_ALL 2
#define E_XCONFLICT_OUT_OF_DISK_SPACE 3
#define E_XCONFLICT_BOOKING 4
#define E_XCONFLICT_RESERVED_1 5
#define E_XCONFLICT_TUNER_BY_PRIORITIES 6
#define E_XCONFLICT_BOOKING_BY_PRIORITIES 7


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XCATALOG_GetProgramId (
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XPROGRAM_ID    *pProg_id);
/*!<
  \Description: Get the program ID of a given program handle.
          NOTE: Same as get property of E_XCATALOG_PROP_PROGRAM_ID
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
      \- prog_handle: IN   The handle of the item to be updated
      \- pProg_id   : OUT  Program ID of the given program.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_ResolveItem(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _out_ XULONG		 *pConflicts);
/*!<
  \Description: Determines whether any conflict exists and returns the types of the conflicts.

  \Parameters:
      \- cat_handle   : IN   The handle for the catalog
      \- prog_handle  : IN   Handle of the item to check
      \- pConflicts   : OUT  A bitmask of conflict types, the PSC will turn on the bits that
 							 match the conflicts that exist for this program.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*============================================================================*/
XSTATUS XCATALOG_SetSaveItemFromRB (
		_in_ XCATHANDLE cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_in_ XBOOL bRecordSaveRequested);
/*!<
  \Description: Set / unset item as SFRB item.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
      \- prog_handle: IN   handle of program to set / unset as SFRB.
      \- bRecordSaveRequested  : IN   XTRUE, if requested to save event, XFALSE, if requesting to cancel saving the event.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
*============================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_DeleteTempItems(_in_ XCATHANDLE cat_handle);
/*!<
  \Description: Delete all temporarily items from catalog.
				NOTE: This function should be called for a catalog which contains
					only bookings that belong to the calling client, otherwise it may
					interfere with other client's catalog operations.
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XCONFLICT_Cancel (_in_ XCONHANDLE conHandle);
/*!<
  \Description: Cancels the current conflict session and removes the program
 				that caused the conflict.
  \Parameters:
      \- conHandle      : IN  A handle to the conflict resource.
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsTempItem ( _in_  XCATHANDLE     cat_handle,
                                     _in_  XPROGHANDLE prog_handle,
                                     _out_ XBOOL          *pIs_temp);
/*!<
  \Description: Has FinishProcess() been called on this item since AddItem
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
      \- prog_handle: IN   Handle of the item to check
      \- pIs_temp   : OUT  XTRUE if the item is temp
  \Returns:
      XSTATUS_OK             upon successful completion
      XSTATUS_PARAM_ERROR    if one of the parameters was incorrect
      XSTATUS_ERROR          otherwise
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsManualRecordItem (
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle);
/*!<
  \Description:
  \Parameters:
      \- cat_handle : IN   The handle for the catalog
      \- prog_handle: IN   Handle of the item to check
  \Returns:
      XTRUE if the item is manual recording
\*===========================================================================*/

/*-----------------------------------------------------*/
/*is program is a Pay-Per-View program*/
PUBFUNC  XSTATUS CATALOG_IsPPVItem (XCATHANDLE cat_handle _in_ ,/*catalog handle*/
										  XPROGHANDLE prog_handle _in_,/*program handle*/
										  XBOOL *b_live _out_  /*out:if program is PPV XTRUE,else XFLASE*/
										  );

/*------------------------------------------------------*/
PUBFUNC XSTATUS CATALOG_Refresh (/*refresh catalog to hold all items according to filter and sort*/
								 XCATHANDLE cat_handle /*catalogHandle*/
								 );

/*-----------------------------------------------------*/
/*check if program has conflicts*/
PUBFUNC  XSTATUS CATALOG_HasConflict (
									  XPROGRAM_ID prog_id _in_,/*program id*/
									  XBOOL *isTuner _out_,		/*out-is tuner/timer conflict exist*/
									  XBOOL *isDisk _out_,		/*is disk space conflict exist*/
									  XBOOL *isBooking _out_
									 );
/*------------------------------------------*/
PUBFUNC  XSTATUS CATALOG_IsDeletedItem (/*return true if program is marked as deleted*/
							    XCATHANDLE cat_handle,
							    XPROGHANDLE prog_handle,
							  XBOOL *isDeleted /*return if program is marked as deleted*/
							);

/*-----------------------------------------------------*/
PUBFUNC  XSTATUS CATALOG_GetProgramRealSize (/*size on disk of programs (for already recorded programs),0 otherwise*/
							     XCATHANDLE cat_handle,
							     XPROGHANDLE prog_handle,
							   XULONG *size
							   );

/*-----------------------------------------------------*/
PUBFUNC  XSTATUS CATALOG_IsManualRecordingItem (XCATHANDLE cat_handle _in_ ,/*catalog handle*/
										  XPROGHANDLE prog_handle _in_,/*program handle*/
										  XBOOL *b_ManualRec _out_  /*out:if program is live XTRUE,else XFLASE*/
										  );
PUBFUNC  XSTATUS CATALOG_IsReviewBufferItem (XCATHANDLE cat_handle _in_,
										  XPROGHANDLE prog_handle _in_,
										  XBOOL *b_ReviewBuffer _out_);

/*-----------------------------------------------------*/

PUBFUNC  XSTATUS CATALOG_UpdateNewPSCVersion(XBOOL is_Bridge _in_);


PUBFUNC  XSTATUS CATALOG_GetProperties(XCATHANDLE cat_handle,
                                       XPROGHANDLE prog_handle,
                                       XCATALOG_PROP *properties_num, /* array of properties to get */
                                       XULONG num_properties, /* number of properties to get. */
                                       XULONG buffer_size, /* size of properties buffer */
                                       XUSHORT *properties_index, /* index where property is in the array (size=num_properties+1) */
                                       XUCHAR *properties_buffer); /* buffer of received properties */

PUBFUNC  XSTATUS CATALOG_SetProperties(XCATHANDLE cat_handle,
                                       XPROGHANDLE prog_handle,
                                       XCATALOG_PROP *properties_num, /* array of properties to set */
                                       XULONG num_properties, /* number of properties to set. */
                                       XULONG buffer_size, /* size of properties buffer */
                                       XUSHORT *properties_index, /* index where property is in the array (size=num_properties+1) */
                                       XUCHAR *properties_buffer); /* buffer of values to set for the properties */


PUBFUNC XSTATUS CATALOG_SetPPVProp  (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_, XBOOL is_PPV _in_);

PUBFUNC XSTATUS CATALOG_SetOPPVProp  (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_, XBOOL is_OPPV _in_);
PUBFUNC XSTATUS CATALOG_GetOPPVProp	 (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_, XBOOL * is_OPPV _out_);

PUBFUNC XSTATUS CATALOG_InTempDeletionState	(XCATHANDLE cat_handle _in_,  XPROGHANDLE prog_handle _in_,XBOOL *InTempDeletionState _out_);
PUBFUNC XSTATUS CATALOG_SetTempDelete (XCATHANDLE cat_handle _in_,  XPROGHANDLE prog_handle _in_);
PUBFUNC XSTATUS CATALOG_UnSetTempDelete (XCATHANDLE cat_handle _in_,  XPROGHANDLE prog_handle _in_);

PUBFUNC XSTATUS CATALOG_IsSetHiddenForBooking(XCATHANDLE cat_handle _in_,  XPROGHANDLE prog_handle _in_,XBOOL *InHiddenForBooking _out_);
PUBFUNC XSTATUS CATALOG_SetHiddenForBooking(XCATHANDLE cat_handle _in_,  XPROGHANDLE prog_handle _in_);
PUBFUNC XSTATUS CATALOG_UnsetHiddenForBooking  (XCATHANDLE cat_handle _in_,  XPROGHANDLE prog_handle _in_);


PUBFUNC XSTATUS PSC_NotifyExtraSchedule(XBOOL is_available);


/*********************************************************************/
/* Function: BRIDGE_GetEPGClientHandle                               */
/*                                                                   */
/* Description: Get EPG Client Handle.                               */
/*                                                                   */
/* Returns:                                                          */
/*   XSTATUS_OK             on successful completion                 */
/*   XSTATUS_PARAM_ERROR    if one of the parameters was incorrect.  */
/*   XSTATUS_ERROR          otherwise                                */
/*                                                                   */
/* Parameters:                                                       */
/*   XCLIENT_ID   OUT   EPG client id.                       */
/*********************************************************************/
PUBFUNC XSTATUS BRIDGE_GetEPGClientHandle(XCLIENT_ID *clientID);


/************************** CONFLICT*********************************/
/*--------------------------------------------------------*/
/*was done to make conflict access easier                 */
#define CONFLICT_FindFirstType	ConflictFindFirstType
#define CONFLICT_GetItem        ConflictGetItem
#define CONFLICT_GetSize        ConflictGetSize
#define CONFLICT_Delete         ConflictDelete

/*---------------------------------------------------------*/
XSTATUS ConflictFindFirstType (XCONHANDLE conHandle,XSORT_FUNC_TYPE sort_type,XPROGHANDLE *progH) ;
XSTATUS ConflictGetItem(XCONHANDLE conHandle,XPROGHANDLE *progHandle,XULONG index);
XSTATUS ConflictGetSize(XCONHANDLE conHandle,XULONG *size);
XSTATUS ConflictDelete(XCONHANDLE conHandle,XPROGHANDLE progHandle) ;


/*************************** Setup **********************************/
/*------------------------------------------*/
PUBFUNC XSTATUS XSETUP_SetLastPlayedProg(/*last played (from disk) program*/
										 XPROGRAM_ID progId /*program is*/
										 );

#endif /* _XTV1_037_OLD_H_ */
