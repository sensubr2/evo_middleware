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
#define E_REC_WARN_REASON_THERMAL_SHUTDOWN    E_XREC_WARN_REASON_THERMAL_SHUTDOWN

/*****************************************************************************/
/* event booking strategy values */
typedef enum _F_E_STRATEGY{
	F_E_STRATEGY_XTV = 0,
	F_E_STRATEGY_SOFTWARE_DOWNLOAD = 1,
#ifndef XTVSER_CONFIG_PROJECT_DIRECTV
	F_E_STRATEGY_BACKGROUND_REC = 2,
	F_E_STRATEGY_LINK = 3,
#else
/* different values in DTV to support b/w compatibility */
	F_E_STRATEGY_TUNER_HOLDER = 2,
	F_E_STRATEGY_BACKGROUND_REC = 3,
#endif
	F_E_STRATEGY_SERIES = 4,
	F_E_STRATEGY_RESUME_RECORDING = 5,
    F_E_STRATEGY_FOREGROUND_REC = 6,
	F_E_STRATEGY_XTV_REMIND = 7
} F_E_STRATEGY;

#define STRATEGY_SET_XTV(val)				X_SET_BIT(val,F_E_STRATEGY_XTV)
#define STRATEGY_SET_SOFTWARE_DOWNLOAD(val)	X_SET_BIT(val,F_E_STRATEGY_SOFTWARE_DOWNLOAD)
#define STRATEGY_SET_BACKGROUND_RECORDING(val)	X_SET_BIT(val,F_E_STRATEGY_BACKGROUND_REC)
#define STRATEGY_SET_XTV_REMIND(val)		X_SET_BIT(val,F_E_STRATEGY_XTV_REMIND)
#define STRATEGY_SET_LINK(val)				X_SET_BIT(val,F_E_STRATEGY_LINK)
#define STRATEGY_SET_SERIES(val)            X_SET_BIT(val,F_E_STRATEGY_SERIES)
#define STRATEGY_SET_RESUME_RECORDING(val)	X_SET_BIT(val,F_E_STRATEGY_RESUME_RECORDING)
#define STRATEGY_SET_FOREGROUND_RECORDING(val)	X_SET_BIT(val,F_E_STRATEGY_FOREGROUND_REC)

#define STRATEGY_CLR_XTV(val)				X_CLR_BIT(val,F_E_STRATEGY_XTV)
#define STRATEGY_CLR_SOFTWARE_DOWNLOAD(val)	X_CLR_BIT(val,F_E_STRATEGY_SOFTWARE_DOWNLOAD)
#define STRATEGY_CLR_BACKGROUND_RECORDING(val)	X_CLR_BIT(val,F_E_STRATEGY_BACKGROUND_REC)
#define STRATEGY_CLR_XTV_REMIND(val)		X_CLR_BIT(val,F_E_STRATEGY_XTV_REMIND)
#define STRATEGY_CLR_LINK(val)				X_CLR_BIT(val,F_E_STRATEGY_LINK)
#define STRATEGY_CLR_SERIES(val)            X_CLR_BIT(val,F_E_STRATEGY_SERIES)
#define STRATEGY_CLR_RESUME_RECORDING(val)	X_CLR_BIT(val,F_E_STRATEGY_RESUME_RECORDING)
#define STRATEGY_CLR_FOREGROUND_RECORDING(val)	X_CLR_BIT(val,F_E_STRATEGY_FOREGROUND_REC)


#define STRATEGY_IS_XTV(val)				X_IS_BIT_SET(val,F_E_STRATEGY_XTV)
#define STRATEGY_IS_SOFTWARE_DOWNLOAD(val)	X_IS_BIT_SET(val,F_E_STRATEGY_SOFTWARE_DOWNLOAD)
#define STRATEGY_IS_BACKGROUND_RECORDING(val)	X_IS_BIT_SET(val,F_E_STRATEGY_BACKGROUND_REC)
#define STRATEGY_IS_XTV_REMIND(val)			X_IS_BIT_SET(val,F_E_STRATEGY_XTV_REMIND)
#define STRATEGY_IS_LINK(val)				X_IS_BIT_SET(val,F_E_STRATEGY_LINK)
#define STRATEGY_IS_SERIES(val)             X_IS_BIT_SET(val,F_E_STRATEGY_SERIES)
#define STRATEGY_IS_RESUME_RECORDING(val)	X_IS_BIT_SET(val,F_E_STRATEGY_RESUME_RECORDING)
#define STRATEGY_IS_FOREGROUND_RECORDING(val)	X_IS_BIT_SET(val,F_E_STRATEGY_FOREGROUND_REC)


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
	F_E_EXT_RESERVED_1     = 6,     //this was F_E_EXT_TEMP_DELETION_STATE and was moved to RCM
	F_E_EXT_REC_RB_REQ		=7		/*RB_SAVE*/
} F_E_EXT_FLAGS;

#define EXT_FLAGS_SET_OPPV(val)				X_SET_BIT(val,F_E_EXT_OPPV)		/*NEW_OPPV*/
#define EXT_FLAGS_SET_MANUAL_REC(val)		X_SET_BIT(val,F_E_EXT_MANUAL_REC)		/*NEW_MANREC*/
#define EXT_FLAGS_SET_REVIEW_BUFFER(val)	X_SET_BIT(val,F_E_EXT_REVIEW_BUFFER)		/*NEW_RB*/
#define EXT_FLAGS_SET_DST(val)				X_SET_BIT(val,F_E_EXT_DST)		/*NEW_DST*/
#define EXT_FLAGS_SET_TEMP_PLAYED_RB(val)	X_SET_BIT(val,F_E_EXT_TEMP_PLAYED_RB)		/*NEW_RB*/
#define EXT_FLAGS_SET_INFO_AVAILABLE(val)	X_SET_BIT(val,F_E_EXT_INFO_AVAILABLE)		/*NEW_SL*/
#define EXT_FLAGS_SET_REC_RB_REQ(val)		X_SET_BIT(val,F_E_EXT_REC_RB_REQ)		/*RB_SAVE*/

#define EXT_FLAGS_CLR_OPPV(val)				X_CLR_BIT(val,F_E_EXT_OPPV)		/*NEW_OPPV*/
#define EXT_FLAGS_CLR_MANUAL_REC(val)		X_CLR_BIT(val,F_E_EXT_MANUAL_REC)		/*NEW_MANREC*/
#define EXT_FLAGS_CLR_REVIEW_BUFFER(val)	X_CLR_BIT(val,F_E_EXT_REVIEW_BUFFER)		/*NEW_RB*/
#define EXT_FLAGS_CLR_DST(val)				X_CLR_BIT(val,F_E_EXT_DST)		/*NEW_DST*/
#define EXT_FLAGS_CLR_TEMP_PLAYED_RB(val)	X_CLR_BIT(val,F_E_EXT_TEMP_PLAYED_RB)		/*NEW_RB*/
#define EXT_FLAGS_CLR_INFO_AVAILABLE(val)	X_CLR_BIT(val,F_E_EXT_INFO_AVAILABLE)		/*NEW_SL*/
#define EXT_FLAGS_CLR_REC_RB_REQ(val)		X_CLR_BIT(val,F_E_EXT_REC_RB_REQ)		/*RB_SAVE*/

#define EXT_FLAGS_IS_OPPV(val)				X_IS_BIT_SET(val,F_E_EXT_OPPV)	/*NEW_OPPV*/
#define EXT_FLAGS_IS_MANUAL_REC(val)		X_IS_BIT_SET(val,F_E_EXT_MANUAL_REC)	/*NEW_MANREC*/
#define EXT_FLAGS_IS_REVIEW_BUFFER(val)		X_IS_BIT_SET(val,F_E_EXT_REVIEW_BUFFER) /*NEW_RB*/
#define EXT_FLAGS_IS_DST(val)				X_IS_BIT_SET(val,F_E_EXT_DST) /*NEW_DST*/
#define EXT_FLAGS_IS_TEMP_PLAYED_RB(val)	X_IS_BIT_SET(val,F_E_EXT_TEMP_PLAYED_RB)		/*NEW_RB*/
#define EXT_FLAGS_IS_INFO_AVAILABLE(val)	X_IS_BIT_SET(val,F_E_EXT_INFO_AVAILABLE)		/*NEW_SL*/
#define EXT_FLAGS_IS_REC_RB_REQ(val)		X_IS_BIT_SET(val,F_E_EXT_REC_RB_REQ)		/*RB_SAVE*/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif /* _XTV1_037_OLD_H_ */
