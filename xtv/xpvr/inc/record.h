/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Record module API

  ===========================================================================
  VSS file:    $Workfile: record.h $    $Revision: 7 $
  VSS last change:    $Author: Snovogro $    $Date: 24/05/04 12:13 $    $Modtime: 23/05/04 18:27 $

\*****************************************************************************/


#ifndef _RECORD_H_
#define _RECORD_H_

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* a recording handle */
#ifdef ENABLE_LP64_SUPPORT
typedef intptr_t RECORD_HANDLE;
/* illegal recording handle value */
#define RECORD_HANDLE_ILLEGAL (-1L)
#else
typedef int RECORD_HANDLE;
/* illegal recording handle value */
#define RECORD_HANDLE_ILLEGAL (-1)
#endif

/* maximum number of recording programs (RCM*FGtuners + 1*(num tuners-FGtuners)) */
#define RECORD_MAX_HANDLES_NUM ((RCM_MAX_SHARING_JOBS_WITH_RB*MW_MAX_DECODERS) + (MW_MAX_TUNERS-MW_MAX_DECODERS))
#define TUNER_ID_INVALID (0)


/* error codes */
#define RECORD_MODULE 28

#define RECORD_ERR_PARAM_ERROR X_ERR_CREATE(RECORD_MODULE, XSTATUS_INVALID_PARAMS, "record: Bad parameters")
#define RECORD_ERR_NOT_FOUND   X_ERR_CREATE(RECORD_MODULE, XSTATUS_NO_MATCH, "record: no matching handle found")
#define RECORD_ERR_XTV_NOT_ENTITLED		X_ERR_CREATE(RECORD_MODULE,XSTATUS_XTV_NOT_ENTITLED,"record: xtv not entitled")
#define RECORD_ERR_OUT_OF_DISK		X_ERR_CREATE(RECORD_MODULE,XSTATUS_DISK_FAIL,"record: not enough free disk")
#define RECORD_ERR_ALREADY_RECORDING   X_ERR_CREATE(RECORD_MODULE, XSTATUS_CONNECTION_IS_USED, "record: program is already recording")
#define RECORD_ERR_UNSUPPORTED_STREAM_TYPE X_ERR_CREATE(RECORD_MODULE, XSTATUS_UNSUPPORTED_STREAM_TYPE, "record: unsupported stream type")

#define RECORD_AUDIO_LANG_COUNT         (10)/*!< @brief max count for #E_XCATALOG_PROP_AUDIO_LANGUAGE */
#define RECORD_AUDIO_LANG_LENGTH        (4) /*!< @brief max length for #E_XCATALOG_PROP_AUDIO_LANGUAGE */

#define RECORD_SUBTITLE_LANG_COUNT         (10)/*!< @brief max count for #E_XCATALOG_PROP_SUBTITLE_LANGUAGE */
#define RECORD_SUBTITLE_LANG_LENGTH        (4) /*!< @brief max length for #E_XCATALOG_PROP_SUBTITLE_LANGUAGE */

/* message payload parts */
/* message type enum*/
typedef enum E_RECORD_MSG_TYPE_ {
	E_RECORD_MSG_TYPE_FSM = E_PSC_NOTIFY_INTERNAL_RECORD_MODULE_RANGE_START, /* message containing FSM input */
	E_RECORD_MSG_TYPE_PROCESS_EIT_INFO,  /* message to re-process EIT info */
	E_RECORD_MSG_TYPE_MARK_SCHEDULE_OFFSET,  /* message to re-process EIT info */
	E_RECORD_MSG_TYPE_BDL_FSM, /* message containing BDL FSM input */
	E_RECORD_MSG_TYPE_BDL_NOTIFY_BDLM_CONTENT_STATE, /* recordBDL message - notify BDLM on CE content status change */
	E_RECORD_MSG_TYPE_BDL_NOTIFY_BDLM_SESSION_STATE /* recordBDL message - notify BDLM on session status change */
} E_RECORD_MSG_TYPE;

/* The specific record message type. */
#define RECORD_MSG_TYPE XTYPE
/* The id of the program to which this message is related. */
#define RECORD_MSG_PROGRAM_ID info.l[0]
/* The input to the FSM for that program */
#define RECORD_MSG_FSM_INPUT info.s[2]
/* The CE index (for BDL) */
#define RECORD_BDL_MSG_CE_ID info.s[2]

/* Possible state machine inputs */
typedef enum E_RECORD_INP_ {
    E_RECORD_INP_NULL,
    E_RECORD_INP_RUN,                   /* Initial input to start running the FSM */
    E_RECORD_INP_ABORT,     			/* request to abort the FSM */
	E_RECORD_INP_ERROR,     			/* Error was received from lower layers */
	E_RECORD_INP_WARN,     				/* Warning was received from lower layers */
	E_RECORD_INP_EIT,       			/* EIT for the event has arrived */
	E_RECORD_INP_NEXT_EIT,  			/* EIT for the next event has arrived */
	E_RECORD_INP_PREV_EIT,    			/* EIT for the previous event has arrived */
	E_RECORD_INP_SGT_ARRIVED, 			/* program (start time - SGT) has arrived */
#ifdef RECORD_EXTENSIONS
	E_RECORD_INP_SREX_ARRIVED, 			/* program (start time - SREX) has arrived */
#endif
	E_RECORD_INP_START_TIME_ARRIVED,   	/* program start time has arrived */
	E_RECORD_INP_END_TIME_ARRIVED,     	/* program end time has arrived (start time + duration) */
#ifdef RECORD_EXTENSIONS
	E_RECORD_INP_EREX_ARRIVED,         	/* program (end time + EREX) has arrived */
#endif
	E_RECORD_INP_EGT_ARRIVED,         	/* program (end time + EGT) has arrived */
	E_RECORD_INP_RUNNING,             	/* running message was received */
	E_RECORD_INP_STOPPED,             	/* stop message was received */
	E_RECORD_INP_RELEASED,           	/* unrealized message was received */
	E_RECORD_INP_SGT_CHANGED,  			/* start G.T. changed */
	E_RECORD_INP_EGT_CHANGED,     		/* end G.T. changed */
#ifdef RECORD_EXTENSIONS
	E_RECORD_INP_SREX_CHANGED,  		/* start REX changed */
	E_RECORD_INP_EREX_CHANGED,     		/* end REX changed */
#endif
	E_RECORD_INP_EIT_CHANGED,  			/* EIT availability state or EIT data has changed */
	E_RECORD_INP_START_TIME_CHANGED,  	/* event start time changed */
	E_RECORD_INP_DURATION_CHANGED,   	/* event duration changed */
	E_RECORD_INP_RB_STATE_CHANGED,   	/* rb state of event had changed */
	E_RECORD_INP_BDL_CES_STOPPED		/* (for BDL) all CE's for this TE are stopped */
} E_RECORD_INPUT;

/* Possible state machine states */
typedef enum E_RECORD_INT_ST_ {
	E_RECORD_INT_ST_NULL,
    E_RECORD_INT_ST_PRE_TUNE,		/* event is in pre - tune state and is not supposed to be recording */
    E_RECORD_INT_ST_SGT,            /* event is after its start guard time has arrived */
#ifdef RECORD_EXTENSIONS
    E_RECORD_INT_ST_SREX,           /* event is after its start REX has arrived */
#endif
   	E_RECORD_INT_ST_BODY,           /* event is within its actual body. */
#ifdef RECORD_EXTENSIONS
    E_RECORD_INT_ST_EREX,           /* event has ended but is still recording in REX */
#endif
    E_RECORD_INT_ST_EGT,            /* event has ended but is still recording in G.T. */
	E_RECORD_INT_ST_WAIT_STOP_BDL_CES, /* event has requested to stop CE's of this TE to be stopped (BDL) */
    E_RECORD_INT_ST_WAIT_STOP,      /* event has requested to stop being recorded */
    E_RECORD_INT_ST_WAIT_RELEASE  	/* event is waiting for unrealizing its connection */
} E_RECORD_INT_STATES;


/* structure stored per recording program */
typedef struct RECORD_PROG_ {
	XPROGRAM_ID 	prog_id; 			/* id of the recording program */

	XCONNECTION 	xcon; 				/* connection on which the program is recording */

	/* event data - to be stored for handling change cases */
	XLOCATOR_EVENT	event_locator;		/* event locator of program */
	XTIME 			start_time;   		/* program start time */
	XDURATION		duration;     		/* program duration */
	XBOOL			is_rb;        		/* whether the  program is a review buffer program */
	XUCHAR			rb_id;				/* if it's a RB program, its xpvr handle (rb_id) */
	XBOOL			is_to_be_stored; 	/* whether the program should be stored after recording is finished (e.g. user booked program, SFRB) */
	XBOOL			is_man_record;		/* whether the recording program is a manual record program */
	XDURATION		start_guard_time;	/* program start guard time */
	XDURATION		end_guard_time;		/* program end guard time */
#ifdef RECORD_EXTENSIONS
	XDURATION		start_rex;			/* program start recording extenstion */
	XDURATION		end_rex;			/* program end recording extenstion */
#endif
	XBOOL			is_auto_sgt;		/* whether in auto SGT mode */
	XBOOL			is_auto_egt;		/* whether in auto EGT mode */
	XBOOL			is_led_on;			/* whether the recording efects the recording led */

	/* internal data */
	XCONNID			conn_id;			/* the connection id of the allocated tuner */
	XBOOL			is_cancel; 			/* whether to reset the event state to "booked" after the recording was finished */
	XBOOL			is_start_offset_stored;	/* whether the event start position was stored in the metadata */
	XRECORD_REASON	last_xcon_reason;   /* holds the last xconnection related reason, which was received either from the
										 * panel or from an explicit user request */
	XBOOL			kept_last_xcon_reason;  /* signals if the last xconnection reason has been written to the database */
	XBOOL			signal_status;         /* variable to check wether the last xconnection reason to be retained */
	XTIME			actual_end_time; 	/* the time when the recording had actually ended (needed in case a recording has moved
										 	to "pending" state due to a warning). */
	PANEL_EVENT_INFO eit_linked_info;  /* information about the event which is linked to this event */
	XDURATION		file_duration;		/*the actual file duration*/
	XBOOL			is_set_failed;		/* whether event was set as "failed" by the record module */

	XBOOL			is_eit_arrived;		/* whether EIT for htis event has already arrived */
	XBOOL			is_cgms_stored;		/* whether new pr6 - cgms-a bits had arrived on the xconn, and weren't stored at metadata yet*/


	/* flags used for synchronizing cases when more than one event is running on the xconnection */
	XBOOL			is_first; 			/* whether the event is the first event running on the xconnection */
	XBOOL			is_last; 			/* whether the event is the last event running on the xconnection */
	XBOOL			has_been_stopped; 	/* whether the event has been set as "stopped" */

	/* state machine data */
	XHANDLE       	fsm;               /* handle of finite state machine */
	ALARM_ABS		fsm_timer;         /* timer to be used by the FSM for triggering transitions */
	ALARM_ABS		store_offsets_timer;  /* timer to be used by the PSC for triggering storing of SKEVT start & end offsets. */
	E_RECORD_INPUT	timer_next_input;  /* the input to be sent by the fsm_timer when it expires */

	XUCHAR    rec_DiskLabel[XTV_DISK_LABEL_LENGTH]; /*disk label*/
	XPVR_DRIVE_HANDLE drive_handle;		/* handle for PANEL_PowerDeviceON/OFF */
	E_RECORD_INT_STATES	prev_internal_rec_state;  /* previous  internal FSM state:will be used to know if we moved from PTT state to SGT state*/
	XBOOL PFR_Start_Offset;	/*Skevt start offset is not set before reboot*/
	XBOOL is_PFR;			/*Is the event is PFR*/
	XBOOL is_appended;      /*Whether event is an appended record*/
	XDURATION initial_play_position ; /* Initial playback position from where the playback should start */
#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
	XBOOL set_karaoke_faild;
#endif
	XULONG tuner;
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	XDURATION	nexus_file_duration;
	ALARM_REL	nexus_rec_timer;
	XBOOL		is_timer_initialized;
#endif
} RECORD_PROG;


typedef struct _record_audio_langs_
{
    XUSHORT num_of_lang;
    XUCHAR  audio_lang_list[RECORD_AUDIO_LANG_COUNT][RECORD_AUDIO_LANG_LENGTH];
} RECORD_AUDIO_LANGS;

typedef struct _record_subtitle_langs_
{
    XUSHORT num_of_lang;
    XUCHAR  subtitle_lang_list[RECORD_SUBTITLE_LANG_COUNT][RECORD_SUBTITLE_LANG_LENGTH];
} RECORD_SUBTITLE_LANGS;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS Record_Init(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_Term(void);
/*!<
  \Description: Terminate module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_Notify(_in_  E_PSC_EVENT event,
							  _in_  PSC_EVENT_DATA * pEventData);
/*!<
  \Description: Notify the module about an event
  \Parameters:
      \- event : event
      \- eventData : event data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_ReceiveMsg (_in_  XMSG *msg);
/*!<
  \Description: Notify the module about a received message
  \Parameters:
      \- msg :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS Record_Start(_in_  XPROGRAM_ID prog_id,
							 _out_ RECORD_HANDLE * pRec_handle);
/*!<
  \Description: Start a recording of a catalog program
  \Parameters:
      \- prog_id : program id of the catalog event to be recorded
      \- pRec_handle : pointer to the returned recording handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_Stop(_in_  RECORD_HANDLE rec_handle,
							_in_  XBOOL is_cancel);
/*!<
  \Description: Stop a recording
  \Parameters:
      \- rec_handle : recording handle
      \- is_cancel : XTRUE if the recording is to be canceled, XFALSE otherwise
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if the action will be performed asynchronously
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_RetryResourceAllocation(_in_  RECORD_HANDLE rec_handle);
/*!<
  \Description: Retry resource allocation for the recording
  \Parameters:
      \- rec_handle : recording handle to retry
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetState(_in_  RECORD_HANDLE rec_handle,
								_out_ RECORD_STATE *pRecord_state);
/*!<
  \Description: Get the recording state
  \Parameters:
      \- rec_handle : recording handle
      \- pRecord_state : pointer to the returned recording state
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetSetState(_in_  RECORD_HANDLE rec_handle,
							       _out_ RECORD_STATE *pRecord_state);
/*!<
  \Description: Returns external state of recording program.
				Also might change the state
  \Parameters:
		\- rec_handle : recording handle
		\- pRecord_state : pointer to the returned recording state
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS Record_GetProgram(_in_  RECORD_HANDLE rec_handle,
								  _out_ XPROGRAM_ID *pProg_id);
/*!<
  \Description: Get the recording program id
  \Parameters:
      \- rec_handle : recording handle
      \- pProg_id : pointer to the returned program id
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetXcon(_in_  RECORD_HANDLE rec_handle,
							   _out_ XCONNECTION *pXcon);
/*!<
  \Description: Get the recording xconnection
  \Parameters:
      \- rec_handle : recording handle
      \- pXcon : pointer to the returned xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetFileName(_in_  RECORD_HANDLE rec_handle,
							   _out_ XUCHAR *file_name);
/*!<
  \Description: Get the recording file name
  \Parameters:
      \- rec_handle : recording handle
      \- file_name : pointer to the returned file name
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS Record_GetStrategyCimp(_in_  RECORD_HANDLE rec_handle,
							   _out_ XBOOL *strategy_cimp);
/*!<
  \Description: Get the recording file name
  \Parameters:
      \- rec_handle : recording handle
      \- file_name : pointer to the returned file name
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS Record_GetFullFilePath(_in_  RECORD_HANDLE rec_handle,
							   _out_ XUCHAR *full_file_path);
/*!<
  \Description: Get the recording full path file name
  \Parameters:
      \- rec_handle : recording handle
      \- file_name : pointer to the returned file name
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_FindByProgram(_in_  XPROGRAM_ID prog_id,
									 _out_ RECORD_HANDLE * pRec_handle);
/*!<
  \Description: Find a recording by its program id
  \Parameters:
      \- prog_id : program id
      \- pRec_handle : pointer to the returned recording handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_FindByXcon(_in_  XCONNECTION xcon,
 						_in_  RECORD_HANDLE prev_rec_handle,
						_out_ RECORD_HANDLE * pRec_handle);
/*!<
  \Description: Find a recording by its xconnection
    NOTE: currently there may be a few recordings that answer this criteria - this API allows to find each of them
  \Parameters:
      \- xcon : xconnection
      \- prev_rec_handle : recording handle returned in a previous call to this API, or
	    RECORD_HANDLE_ILLEGAL to find the first recording
      \- pRec_handle : pointer to the returned recording handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_FindByService(_in_  XLOCATOR_EVENT service_ref,
 						_in_  RECORD_HANDLE prev_rec_handle,
						_out_ RECORD_HANDLE * pRec_handle);
/*!<
  \Description: Find a recording by its service
    NOTE: currently there may be a few recordings that answer this criteria - this API allows to find each of them
  \Parameters:
      \- service_ref : service reference
      \- prev_rec_handle : recording handle returned in a previous call to this API, or
	    RECORD_HANDLE_ILLEGAL to find the first recording
      \- pRec_handle : pointer to the returned recording handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetHandles(_in_  XULONG max_num,
									 _out_ RECORD_HANDLE * pRec_handles,
									 _out_ XULONG *pNum_handles);
/*!<
  \Description: Return all record handles.
  \Parameters:
      \- max_num : maximum number of handles (array size).
      \- pRec_handles : array containing record handles
      \- pNum_handles : number of returned handles.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_UpdateAllCurrentlyRecordingsReason ( _in_ XRECORD_REASON rec_reason);
/*!<
  \Description: Set the reason for all currrently recording programs
  \Parameters:
		\-	rec_reason - the reason to be set
  \Returns:
      X_OK					upon successful completion
      other XSTATUS value	if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL Record_GetIsRecordDisabled(void);
/*!<
  \Description:
  \Parameters:
  \Returns: XTRUE indicates record disabled
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_SetIsRecordDisabled( _in_ XBOOL new_value);
/*!<
  \Description:
  \Parameters: XBOOL to set if record disabled
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_IsSFRBIsGoingON ( _in_ XULONG	rbHandle, _in_ XBOOL *is_Active_SFRB_exists );
/*!<
  \Description:
  \Parameters: XBOOL to set if record disabled
  \Returns:
\*===========================================================================*/

#ifdef XTVSER_FEATURE_BDL

/*===========================================================================*/
PUBFUNC XBOOL RecordIsDataXPush(XPROGRAM_ID prog_id);
/*!<
  \Description:
  \Parameters:
  \Returns: XTRUE indicates it is data xpush event - E_XCATALOG_PROP_DATA_CONTENT true in catalog
\*===========================================================================*/

PKGFUNC void RecordNotifyCEsStopped(_in_ RECORD_HANDLE record_handle);
/*!<
  \Description: Notification sent by recordBDL module that all CE's are stopped
  \Parameters:
  \Returns:
\*===========================================================================*/

PUBFUNC XBOOL Record_IsBDLEvent(XPROGRAM_ID prog_id);

#endif
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
PUBFUNC XSTATUS Record_ReleaseFsm(void);
#endif

/*===========================================================================*/
PUBFUNC XSTATUS Record_PROGisappended(RECORD_HANDLE rec_handle, XBOOL * isAppended);

/*!<
  \Description:
  \Parameters: XBOOL to set if record is appended.
  \Returns: XSTATUS

\*===========================================================================*/

PUBFUNC XSTATUS Record_PROGisMANREC(RECORD_HANDLE rec_handle, XBOOL * isManRec);


/*!<
  \Description:
  \Parameters: XBOOL to set if event is manual recording.
  \Returns:

\*===========================================================================*/

PUBFUNC XSTATUS Record_PROG_is_to_be_stored(RECORD_HANDLE rec_handle, XBOOL * is_to_be_stored);


/*!<
  \Description:
  \Parameters: XBOOL to set if event is_to_be_stored (SFRB)
  \Returns:

\*===========================================================================*/
PUBFUNC XSTATUS	Record_SetProgInfo(
						_in_  XCONNECTION xconnection,
						_out_ XCONN_EXT_INFO *xconn_ext_info);

PUBFUNC XSTATUS Record_GetEncryptionType(_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info);
/*!<
  \Description: to get the encryotion type
  \Parameters:
		xcon - record xconnection for which license data needs to be stored.
		xconn_ext_info - License blob and sublicense index to be stored
  \Returns:
\*===========================================================================*/


#ifdef XTVSER_FEATURE_PVR_WITH_DRM

PUBFUNC  XSTATUS RECORD_SetLicense(_in_ XCONNECTION xcon,_in_ XCONN_EXT_INFO *xconn_ext_info);
/*!<
  \Description: Sets the DRM license blob and sublicense index to catalog
  \Parameters:
		xcon - record xconnection for which license data needs to be stored.
		xconn_ext_info - License blob and sublicense index to be stored
  \Returns:
\*===========================================================================*/

PUBFUNC XSTATUS RECORD_GetLicense(
                _in_  XCONNECTION xcon,
                _out_ XCONN_EXT_INFO *xconn_ext_info);
/*!<
  \Description: Gets the DRM license blob and sublicense index from catalog
  \Parameters:
        xcon - record xconnection for which license data needs to be fetched.
        xconn_ext_info - License blob and sublicense index to be fetched
  \Returns:
\*===========================================================================*/


#endif

#endif /* _RECORD_H_ */

