/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: 			transcode.c
  Originated by  	:        	On  : 21/03/2013
  $Version      	:           $$From:                $$By:                 $
  ==============================================================================
  \Implementation Details:
	Transcode plugin is a component which implements the transcoding specific interfaces of unified player.
	It is responsible for calling required X48 APIs for transcoding xconnection management.

\******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
/* project include files */
#include "pvr_common.h"
#include "fsm.h"
#include "xinfo.h"
#include "ctlg.h"
#include "pvr.h"
#include "live.h"
#include "rcm.h"
#include "transcode.h"
#include "tv_core.h"
#include "xutils.h"
#include "xinit_int.h"
#include "uplayer.h"
#include "uplugin.h"
#include "psc_rcm.h"
#include "apicontext.h"
#include "appfunc.h"
#include "content_util.h"
#include "xca.h"
#include "pscca.h"
#include "event.h"
#include "xi64api.h"
#include "meta_srv.h"
#include "xtvfsapi.h"
#include "pvp_transcode.h"
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
#include "meta_sublicense_index.h"
#endif
#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
#include "rb.h"
#endif


MW_ALARM_TAG  Alarmtag;

/******************************************************************************\
  \Definitions
\******************************************************************************/

/*Transcode recovery reasons  */
typedef enum TRNSCD_RECOVER_REASON_ {
    TRNSCD_RECOVER_REASON_NULL,
    TRNSCD_RECOVER_REASON_PMT_UPDATE,
    TRNSCD_RECOVER_REASON_LICENSE_UNAUTHORISED,
    TRNSCD_RECOVER_REASON_RB_UNAVAILABLE    /*set when transcode failed to join as RB client*/
} TRNSCD_RECOVER_REASON;

/* Possible state machine inputs */
typedef enum E_TRANSCODE_INP_ {
    E_TRANSCODE_INP_NULL,          /* Unused */
    E_TRANSCODE_INP_SUSPEND,       /* Occurs when resources are not available for transcode*/
	E_TRANSCODE_INP_START,	       /* Occurs when resources are available for transcode on session start and on resource retry*/
    E_TRANSCODE_INP_STOP,     	   /* Occurs when a request is issued to stop transcode*/
	E_TRANSCODE_INP_STARTED,       /* Occurs when PANEL reports that transcode xconnection is running */
	E_TRANSCODE_INP_STOPPED,       /* Occurs when PANEL reports that transcode xconnection is released */
	E_TRANSCODE_INP_RECOVER,       /* Occurs when PANEL reports that PMT change or license not authorized*/
    E_TRANSCODE_INP_RB_STOPPED,     /*Occurs if transcoding event is part of RB and RB has been stopped*/
    E_TRANSCODE_INP_RB_STARTED,      /*Occurs if transcoding event is part of RB and RB has been started*/
    E_TRANSCODE_INP_RB_WAIT_FOR_RETRY,
    E_TRANSCODE_INP_START_ERROR
} E_TRANSCODE_INPUT;

/* State machine states */

/* Transcode states reflect the state and interaction of the transcode plugin
 * with the underlying (software) machinery used to manage and transcode the program. */

typedef enum E_TRANSCODE_INT_ST_ {
	E_TRANSCODE_INT_ST_NULL,			/* Idle. (Resources released) */
    E_TRANSCODE_INT_ST_SUSPEND,  		/* Transcode requested. (Waiting for resource availability) */
	E_TRANSCODE_INT_ST_STARTING,	    /* Transcode requested. (Waiting for "started" response) */
    E_TRANSCODE_INT_ST_RUNNING,         /* Transcode is active and Running. */
    E_TRANSCODE_INT_ST_STOPPING,	    /* Transcode stop requested. (Waiting for "stopped" response) */
    E_TRANSCODE_INT_ST_WAIT_SUSPEND,	/* Transcode suspend requested. (Waiting for "stopped" response) */
    E_TRANSCODE_INT_ST_WAIT_RECOVER,	/* Transcode recover requested. (Waiting for "stopped" response) */
    E_TRANSCODE_INT_ST_WAIT_FOR_RB,     /*transcode is wating for rb started notification for transcode of rb event*/
    E_TRANSCODE_INT_ST_CLEANUP,         /*transcode is performing RB cleanup; valid for transcode of rb event*/
    E_TRANSCODE_INT_ST_SUSPEND_CLEANUP,  /*transcode is performing rb cleanup when moving to suspend state*/
    E_TRANSCODE_INT_ST_ERROR_IN_START    /*transcode encountered error in RB start*/
} E_TRANSCODE_INT_STATES;


/* structure stored per transcode */
typedef struct _TRANSCODE_SESSION_ {
	TRANSCODE_SESSION_ID   session_id;			/* ID of the current transcode session */

	/* internal data */
	XPROGRAM_ID 	       src_prog_id; 		/* Catalog ID of the source program*/
	XPROGRAM_ID 	       dest_prog_id; 		/* Catalog ID of the destination program*/
	CONTEXT_ID		       context_id;			/* Context ID of the xconnection details*/
	XCONNECTION 	       xcon; 				/* Xconnection on which the program is transcoding */
    XPVR_DRIVE_HANDLE 	   drive_handle;		/*Handle for PANEL_PowerDeviceON/OFF */
	XRECORD_REASON  	   stop_reason;			/* Reason for stop. */
	XRECORD_REASON  	   suspend_reason;		/* Reason for suspend. */
	TRNSCD_RECOVER_REASON  recovery_reason;		/* Reason for recovery. */
	XCONNID				   conn_id;				/* Xconnid to start xconncetion*/
	XBOOL		   	       is_transcoded;		/* Indicates whether EOF reached*/
	XLONG				   unique_id;			/* Unified player unique-Id of present session*/
	PSC_RCM_JOB_HANDLE 	   job_handle;			/* PSC_RCM job handle of transcoding*/
	PLAYER_STOP_MODE	   stop_mode;			/* Stop mode received from Unified player*/
	XULONG 				   stop_error;			/* Stop error received from Unified player*/
    ALARM_REL              retry_alarm;         /* Alarm struct for the decoder retry alarm */
                                                /*Alarm struct also used when transcode is not able to join
                                                   as RB client since RB is in stopping process*/
	ALARM_REL			   pmt_search_timer;	/* Alarm for PMT not found time out */
    ALARM_REL			   progress_update_timer;	/* Alarm for PMT not found time out */
	XI64				   PMT_packet_num;		/* Packet number of PMT change*/
	/* State machine */
	XHANDLE       		   fsm;               	/* Handle of the state machine that manages transcode */
	XBOOL				is_partial_transcoding;
	XDURATION			start_offset_in_ms;
	XDURATION			end_offset_in_ms;

#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
    RB_HANDLE           rb_handle;
#endif
} TRANSCODE_SESSION;


/* Message TYPEs sent to Transcode Sessions  */
typedef enum E_TRANSCODE_MSG_TYPE_ {
	E_TRANSCODE_MSG_TYPE_FSM = E_PSC_NOTIFY_INTERNAL_TRANSCODE_MODULE_RANGE_START,   	  /* message containing FSM input */
	E_TRANSCODE_MSG_TYPE_TIMER = E_PSC_NOTIFY_INTERNAL_TRANSCODE_MODULE_RANGE_START + 1,   /* message containing timer call*/
	E_TRANSCODE_MSG_TYPE_CONFIG_TIMER = E_PSC_NOTIFY_INTERNAL_TRANSCODE_MODULE_RANGE_START + 2,   /* message containing timer call*/
	E_TRANSCODE_MSG_TYPE_UPDATE_PROGRESS_TIMER = E_PSC_NOTIFY_INTERNAL_TRANSCODE_MODULE_RANGE_START + 3   /* message containing timer call*/
} E_TRANSCODE_MSG_TYPE;

/* Parts of a message sent to the Transcode Module */
#define TRANSCODE_MSG_TYPE XTYPE           /* The TYPE of message being sent to the Transcode session */
#define TRANSCODE_MSG_SESSION_ID info.l[1] /* The ID of the Transcode session to receive the message */
#define TRANSCODE_MSG_FSM_INPUT info.s[1]  /* The input to be sent to the the Transcode session's FSM */
#define TRANSCODE_MSG_PROG_ID 	info.l[0]  /* The ID of the program to retry */

/***********************************************************/
/* Definitions for Debug printouts */

/* File name */
XDEBUG_DEFINE_FILE("Transcode", PVR)

/******************************************************************************\
  \Constants
\******************************************************************************/

#define TRANSCODE_SESSION_ID_ILLEGAL 0		/*Illegal sesion ID*/

#define TRANSCODE_DECODER_RETRY_TIME 10000	/*Retry time on decoder availability*/
#define	TRANSCODE_CONFIGURE_SEARCH_TIMEOUT 5000
#define TRANSCODE_UPDATE_PROGRESS_TIMEOUT 5000
#define TRANSCODE_RB_JOIN_RETRY_TIME 1000    /*used when RB is in stopping process; donot join RB during this time; retry after
                                        1 sec; check if event is still part of RB, join again*/

#ifndef XTVSER_CONFIG_TRANSCODE_DRM_SKIP_TIME_IN_SEC
#define XTVSER_CONFIG_TRANSCODE_DRM_SKIP_TIME_IN_SEC 60 /*Default skip time if license is unauthorised*/
#endif

#ifndef XTVSER_CONFIG_TRANSCODE_PMT_UPDATE_SKIP_PCKTS
#define XTVSER_CONFIG_TRANSCODE_PMT_UPDATE_SKIP_PCKTS 10 /*Default skip packets if PMT is updated*/
#endif

#ifndef XTVSER_CONFIG_TRANSCODE_EOF_THRESHHOLD_IN_SEC
#define XTVSER_CONFIG_TRANSCODE_EOF_THRESHHOLD_IN_SEC 10 /*Default threshhold to simulate EOF*/
#endif

/******************************************************************************\
  \Function prototypes
\******************************************************************************/

/*----------------------------------------------------*/
/*  State transition functions */
/*----------------------------------------------------*/

PRVFUNC void TranscodeHandleStarting(_in_out_ TRANSCODE_SESSION *this);
PRVFUNC void TranscodeHandleRunning(_in_out_ TRANSCODE_SESSION *this);
PRVFUNC void TranscodeHandleStopping(_in_out_ TRANSCODE_SESSION *this);
PRVFUNC void TranscodeStartSuspend(_in_out_ TRANSCODE_SESSION *this);
PRVFUNC void TranscodeRunSuspend(_in_out_ TRANSCODE_SESSION *this);
PRVFUNC void TranscodeHandleEnded(_in_out_ TRANSCODE_SESSION *this);
PRVFUNC void TranscodeSuspendStop(_in_out_ TRANSCODE_SESSION *this);
PRVFUNC void TranscodeHandleRecovery(_in_out_ TRANSCODE_SESSION *this);

/*----------------------------------------------------------------------------*\
  Notification handling functions
\*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS TranscodeHandleXconnChanged(_in_ E_PSC_EVENT event,
												_in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS TranscodeHandleOffsetChanged(_in_out_ TRANSCODE_SESSION *this ,
	                                                    _in_ XDURATION offset);
PRVFUNC XSTATUS TranscodeHandleError(_in_out_ TRANSCODE_SESSION *this,
														PLAYER_ERROR_REASON reason);
PRVFUNC XSTATUS TranscodeHandleWarning(_in_out_ TRANSCODE_SESSION *this,
														PLAYER_ERROR_REASON reason);
PRVFUNC XSTATUS TranscodeHandleEdgeReached(_in_out_ TRANSCODE_SESSION *this);

/*----------------------------------------------------------------------------*\
  Transcode management functions
\*----------------------------------------------------------------------------*/

PRVFUNC STATUS TranscodeStart (_in_ PLUGIN_SESSION_START_PARAM* st_param,
                                            _out_ PLAYER_SESSION_HANDLE* pHandle );
PRVFUNC STATUS TranscodeStop ( _in_ PLAYER_SESSION_HANDLE pHandle,
	                      _in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error);
PRVFUNC XSTATUS TranscodeStartNew(_in_ TRANSCODE_SESSION *this);
PRVFUNC XSTATUS TranscodeAllocateResources(_in_ TRANSCODE_SESSION *this);
PRVFUNC XSTATUS TranscodeStartXconn(_in_ TRANSCODE_SESSION *this);
PRVFUNC XSTATUS TranscodeConfigNRunXconn(_in_ TRANSCODE_SESSION *this);
PRVFUNC XSTATUS TranscodeRetry(_in_  XPROGRAM_ID prog_id);
PRVFUNC XSTATUS TranscodeConfigTimeout (_in_ XPROGRAM_ID prog_id);


/*----------------------------------------------------------------------------*\
  General functions
\*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeGetFileSize(_in_ XCATHANDLE  cat_handle, _in_ XPROGHANDLE prog_handle,
																	_out_ XULONG *file_size);

PRVFUNC XSTATUS TranscodeSetEventFailed(_in_ XPROGHANDLE prog_handle);

PRVFUNC XSTATUS TranscodeTimerCallback (struct _ALARM_REL *pTimer);

PRVFUNC XSTATUS TranscodeUpdateSrcSessionCount(_in_ XPROGRAM_ID prog_id,
																_in_ XBOOL is_increase);

PRVFUNC XSTATUS TranscodeGetCatalogHandle(_out_ XCATHANDLE *pCat_handle);
PRVFUNC	XSTATUS TranscodeGetProgramHandles(_in_ TRANSCODE_SESSION *this,
														  _out_ XCATHANDLE  *pCat_handle,
														  _out_ XPROGHANDLE *pProg_handle);
PRVFUNC XSTATUS TranscodeFindThisBySessionId(_in_ TRANSCODE_SESSION_ID session_id,
												_out_ TRANSCODE_SESSION **ppTranscode_session);
PRVFUNC XSTATUS TranscodeFindThisByProgram(_in_ XPROGRAM_ID prog_id,
												_out_ TRANSCODE_SESSION **ppTranscode_session);

PRVFUNC E_TRANSCODE_MSG_TYPE getMsgType(XMSG *pMsg);
PRVFUNC void setMsgType(XMSG *pMsg, E_TRANSCODE_MSG_TYPE type);
PRVFUNC TRANSCODE_SESSION_ID getMsgSessionId(XMSG *pMsg);
PRVFUNC void setMsgSessionId(XMSG *pMsg, TRANSCODE_SESSION_ID session_id) ;
PRVFUNC XPROGRAM_ID getMsgProgId(XMSG *pMsg);
PRVFUNC void setMsgProgId(XMSG *pMsg, XPROGRAM_ID prog_id) ;
PRVFUNC E_TRANSCODE_INPUT getMsgFsmInput(XMSG *pMsg);
PRVFUNC void setMsgFsmInput(XMSG *pMsg, E_TRANSCODE_INPUT fsm_input);
PRVFUNC XSTATUS TranscodeSendMessage(_in_  XMSG *pMsg);
PRVFUNC XSTATUS TranscodeLock(void);
PRVFUNC XSTATUS TranscodeUnlock(void);
PRVFUNC PLAYER_ERROR_REASON RecordToPlayerReason(XRECORD_REASON rReason);
PRVFUNC STATUS TranscodeConvertXstatusToPstatus(XSTATUS Xstat);

PRVFUNC XSTATUS TranscodeUpdateProgressTimerCallback (struct _ALARM_REL *pTimer);
PRVFUNC XSTATUS TranscodeUpdateProgress(_in_  XPROGRAM_ID prog_id);
PRVFUNC XSTATUS TranscodeSetUpdateTimer(_in_ XPROGRAM_ID prog_id);
PRVFUNC XSTATUS Transcode_ConfigureTimeoutAlarmStart ( _in_ XPROGRAM_ID prog_id );

#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
PRVFUNC XSTATUS Transcode_FindThisByRBHandle(_in_ RB_HANDLE rb_handle, _out_ TRANSCODE_SESSION **ppTranscode_session);
PRVFUNC XSTATUS Transcode_GetTranscodeFileDuration(_in_ RB_HANDLE rb_handle, _out_ XDURATION *file_duration);
PRVFUNC XSTATUS Transcode_GetRecordStartGTOffset(_in_ RB_HANDLE rb_handle, _out_ XDURATION *start_offset);
#endif
/*----------------------------------------------------------------------------*\
  FSM Management functions
\*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS TranscodeHandleFSMInput(_in_ TRANSCODE_SESSION * this,
									 _in_ E_TRANSCODE_INPUT fsm_input, _in_ XBOOL is_async);


/*----------------------------------------------------*/
/*    Transcode object Management functions           */
/*----------------------------------------------------*/
PRVFUNC XSTATUS TranscodeAllocateNew	(_in_ PLUGIN_SESSION_START_PARAM* st_param,
					_out_ TRANSCODE_SESSION **ppNew_Transcode_session, _out_ XBOOL *pIs_new );
PRVFUNC XSTATUS TranscodeFree	( _in_ TRANSCODE_SESSION *this );
PRVFUNC XSTATUS TranscodeInitializeEntry ( _in_ TRANSCODE_SESSION *this );
PRVFUNC XSTATUS Transcode_FindByXconn(_in_  XCONNECTION xconn,
								   _out_ TRANSCODE_HANDLE * transcode_handle);
PRVFUNC XSTATUS Transcode_GetSourceContentType(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info);
PRVFUNC XSTATUS Transcode_GetSourceContentInfo(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info);
PRVFUNC XSTATUS Transcode_IsResumed(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info);
PRVFUNC XSTATUS Transcode_IsAppended(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info);
PRVFUNC XSTATUS Transcode_GetResumePosition(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info);
PRVFUNC XSTATUS Transcode_GetStreamInfo(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info);
PRVFUNC XSTATUS Transcode_SetStreamInfo(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info);

#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
/*Following functions are used when transcoding event is part of RB*/
PRVFUNC XSTATUS  TranscodeJoinExistingRB(TRANSCODE_SESSION * this);
PRVFUNC void TranscodeHandleCleanup(_in_out_ TRANSCODE_SESSION *this);

PRVFUNC XSTATUS TranscodeHandleRBEvent(_in_ E_PSC_EVENT event,
                                       _in_ PSC_EVENT_DATA *pEventData);

PRVFUNC void TranscodeLeaveRB(TRANSCODE_SESSION * this);
PRVFUNC void Transcode_SetTimerForRBAvailability(TRANSCODE_SESSION * this);
PRVFUNC void TranscodeHandleStartFailed(_in_ TRANSCODE_SESSION *this);
PRVFUNC XBOOL  TranscodeGetReviewBufferItemParamters(XPROGRAM_ID prog_id,
                                                                    XBOOL *pIs_review_buffer_item,
                                                                    XDURATION* pStart_offset,
                                                                    XDURATION* pEnd_offset);

PRVFUNC XSTATUS TranscodeCleanupRB(TRANSCODE_SESSION * this);
PRVFUNC void TranscodeStartFailedCleanup(TRANSCODE_SESSION * this);

#endif

/******************************************************************************\
  \Variables
\******************************************************************************/

static FSM_ENTRY TranscodeEntries[] = {

	/* Termination (1 entry) */
    E(  FSM_ALL_STATES,                 	  /* state */
        E_TRANSCODE_INP_STOP,                 /* input */
        E_TRANSCODE_INT_ST_STOPPING,   		  /* new state */
        (FSM_ACTION)TranscodeHandleStopping), /* action */

	/* Spectial termination (1 entry) */
    E(  E_TRANSCODE_INT_ST_SUSPEND,           /* state */
        E_TRANSCODE_INP_STOP,                 /* input */
        E_TRANSCODE_INT_ST_NULL,			  /* new state */
        (FSM_ACTION)TranscodeSuspendStop),    /* action */

	/* Standard flow (3 entries) */
    E(  E_TRANSCODE_INT_ST_NULL,			  /* state */
        E_TRANSCODE_INP_START,  			  /* input */
        E_TRANSCODE_INT_ST_STARTING,		  /* new state */
        (FSM_ACTION)TranscodeHandleStarting), /* action */

    E(  E_TRANSCODE_INT_ST_STARTING,   		  /* state */
        E_TRANSCODE_INP_STARTED,   			  /* input */
        E_TRANSCODE_INT_ST_RUNNING,			  /* new state */
        (FSM_ACTION)TranscodeHandleRunning),  /* action */

	/* Alternate flow (9 entries) */
	E(	E_TRANSCODE_INT_ST_NULL,			  /* state */
        E_TRANSCODE_INP_SUSPEND,   			  /* input */
        E_TRANSCODE_INT_ST_SUSPEND,           /* new state */
		(FSM_ACTION)TranscodeStartSuspend),   /* action */

    E(  E_TRANSCODE_INT_ST_STARTING,          /* state */
        E_TRANSCODE_INP_SUSPEND,   			  /* input */
        E_TRANSCODE_INT_ST_WAIT_SUSPEND,      /* new state */
		(FSM_ACTION)TranscodeHandleStopping), /* action */

    E(  E_TRANSCODE_INT_ST_RUNNING,        	  /* state */
        E_TRANSCODE_INP_SUSPEND,   			  /* input */
        E_TRANSCODE_INT_ST_WAIT_SUSPEND,      /* new state */
		(FSM_ACTION)TranscodeHandleStopping), /* action */

	E(	E_TRANSCODE_INT_ST_SUSPEND,		      /* state */
		E_TRANSCODE_INP_SUSPEND,			  /* input */
		E_TRANSCODE_INT_ST_SUSPEND,		      /* new state */
		(FSM_ACTION)TranscodeStartSuspend),	  /* action */

	E(  E_TRANSCODE_INT_ST_STARTING,          /* state */
        E_TRANSCODE_INP_RECOVER,   			  /* input */
        E_TRANSCODE_INT_ST_WAIT_RECOVER,      /* new state */
		(FSM_ACTION)TranscodeHandleStopping), /* action */

	E(  E_TRANSCODE_INT_ST_RUNNING,        	  /* state */
        E_TRANSCODE_INP_RECOVER,   			  /* input */
        E_TRANSCODE_INT_ST_WAIT_RECOVER,      /* new state */
		(FSM_ACTION)TranscodeHandleStopping), /* action */

    E(  E_TRANSCODE_INT_ST_WAIT_RECOVER,      /* state */
        E_TRANSCODE_INP_STOPPED,   			  /* input */
        E_TRANSCODE_INT_ST_STARTING,          /* new state */
		(FSM_ACTION)TranscodeHandleRecovery), /* action */

	/* Null effects (4 entries) */
    E(  E_TRANSCODE_INT_ST_WAIT_SUSPEND,      /* state */
        E_TRANSCODE_INP_STOP,   			  /* input */
        E_TRANSCODE_INT_ST_STOPPING,          /* new state */
		(FSM_ACTION) XNULL),				  /* action */

	E(  E_TRANSCODE_INT_ST_WAIT_RECOVER,      /* state */
        E_TRANSCODE_INP_STOP,   			  /* input */
        E_TRANSCODE_INT_ST_STOPPING,          /* new state */
		(FSM_ACTION) XNULL),				  /* action */

	E(  E_TRANSCODE_INT_ST_WAIT_RECOVER,      /* state */
        E_TRANSCODE_INP_SUSPEND,   			  /* input */
        E_TRANSCODE_INT_ST_WAIT_SUSPEND,      /* new state */
		(FSM_ACTION) XNULL),				  /* action */

    E(  E_TRANSCODE_INT_ST_STOPPING,          /* state */
        E_TRANSCODE_INP_STOP,   			  /* input */
        E_TRANSCODE_INT_ST_STOPPING,          /* new state */
		(FSM_ACTION) XNULL),				  /* action */

    E(  E_TRANSCODE_INT_ST_SUSPEND,           /* state */
        E_TRANSCODE_INP_START,                /* input */
        E_TRANSCODE_INT_ST_STARTING,          /* new state */
        (FSM_ACTION)TranscodeHandleStarting), /* action */

#ifndef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO

    E(  E_TRANSCODE_INT_ST_STOPPING,          /* state */
        E_TRANSCODE_INP_STOPPED,              /* input */
        E_TRANSCODE_INT_ST_NULL,              /* new state */
        (FSM_ACTION)TranscodeHandleEnded),    /* action */

    E(  E_TRANSCODE_INT_ST_WAIT_SUSPEND,      /* state */
        E_TRANSCODE_INP_STOPPED,              /* input */
        E_TRANSCODE_INT_ST_SUSPEND,           /* new state */
        (FSM_ACTION)TranscodeRunSuspend),     /* action */

#else
    /*whne  transcoding content is part of RB; the usecase arrives if transcode is not able to
    join as RB client*/
    E(  E_TRANSCODE_INT_ST_NULL,              /* state */
        E_TRANSCODE_INP_RB_WAIT_FOR_RETRY,    /* input */
        E_TRANSCODE_INT_ST_WAIT_FOR_RB,          /* new state */
        (FSM_ACTION)Transcode_SetTimerForRBAvailability), /* action */

    E(  E_TRANSCODE_INT_ST_WAIT_FOR_RB,       /* state */
        E_TRANSCODE_INP_START,                /* input */
        E_TRANSCODE_INT_ST_STARTING,          /* new state */
        (FSM_ACTION)TranscodeHandleStarting), /* action */

    /*this happens when we freshly start transcode and
    RB has been joined and we receive error in configuring the xconnection*/
    E(  E_TRANSCODE_INT_ST_NULL,              /* state */
        E_TRANSCODE_INP_START_ERROR,            /* input */
        E_TRANSCODE_INT_ST_ERROR_IN_START,
        (FSM_ACTION)TranscodeLeaveRB),

    E(  E_TRANSCODE_INT_ST_ERROR_IN_START,              /* state */
        E_TRANSCODE_INP_RB_STOPPED,            /* input */
        E_TRANSCODE_INT_ST_NULL,
        (FSM_ACTION)TranscodeStartFailedCleanup),

    /*TODO: MEGHA: see the possbility of below state transition*/
    E(  E_TRANSCODE_INT_ST_WAIT_FOR_RB,              /* state */
        E_TRANSCODE_INP_SUSPEND,              /* input */
        E_TRANSCODE_INT_ST_SUSPEND,           /* new state */
        (FSM_ACTION)TranscodeStartSuspend),   /* action */

    E(  E_TRANSCODE_INT_ST_STOPPING,          /* state */
        E_TRANSCODE_INP_STOPPED,              /* input */
        E_TRANSCODE_INT_ST_CLEANUP,               /* new state */
        (FSM_ACTION)TranscodeHandleCleanup),      /* action */

    E(  E_TRANSCODE_INT_ST_CLEANUP,          /* state */
        E_TRANSCODE_INP_RB_STOPPED,               /* input */
        E_TRANSCODE_INT_ST_NULL,              /* new state */
        (FSM_ACTION)TranscodeHandleEnded),    /* action */

    E(  E_TRANSCODE_INT_ST_WAIT_SUSPEND,      /* state */
        E_TRANSCODE_INP_STOPPED,              /* input */
        E_TRANSCODE_INT_ST_SUSPEND_CLEANUP,           /* new state */
        (FSM_ACTION)TranscodeHandleCleanup),     /* action */

    E(  E_TRANSCODE_INT_ST_SUSPEND_CLEANUP,      /* state */
        E_TRANSCODE_INP_RB_STOPPED,              /* input */
        E_TRANSCODE_INT_ST_SUSPEND,           /* new state */
        (FSM_ACTION)TranscodeRunSuspend),     /* action */

    E(  E_TRANSCODE_INT_ST_SUSPEND,           /* state */
        E_TRANSCODE_INP_RB_WAIT_FOR_RETRY,                /* input */
        E_TRANSCODE_INT_ST_WAIT_FOR_RB,          /* new state */
        (FSM_ACTION)Transcode_SetTimerForRBAvailability), /* action */
#endif
};

/* Transcode sessions */
static TRANSCODE_SESSION TranscodeSessions[TRANSCODE_MAX_HANDLES_NUM];

/* Number of "living" Transcode sessions */
static XUSHORT Transcode_num_sessions_in_use = 0;

/* Running counter for allocating session ids */
static XULONG Transcode_next_session_id = 0;

/*Transcode module initialization variable*/
static XBOOL Is_transcode_init = XFALSE;

/* Cleanup Process: Transcode disable */
static XBOOL Is_transcode_disabled = XFALSE;

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_Init(void)
{
	XDEBUG_DEFINE_FUNC("Transcode_Init")

  	XSTATUS	stat = X_OK;
  	int		i = 0;
  	FSM_INIT	init; /* FSM initialization structure */
	PLAYER_PLUGIN_PARAMS player_parm={XNULL};

	if(Is_transcode_init == XFALSE)
	{
	  	/* Initialize the entire TranscodeSessions list to null values. */
	  	memset(TranscodeSessions, 0, sizeof(TRANSCODE_SESSION) * TRANSCODE_MAX_HANDLES_NUM);

		/* Set the common parts of the FSM Initialization for all Transcode Sessions. */
		memset( &init, 0, sizeof(FSM_INIT));
		init.num_entries  = XELEMENTS(TranscodeEntries);
		init.entries      = TranscodeEntries;
		strcpy((char *)init.name, "");

		/* For each potential Transcode Session create an associated finite state machine.     */

	  	for (i = 0; i < TRANSCODE_MAX_HANDLES_NUM; i++) {
	  		init.data						= (void *)(&(TranscodeSessions[i]));
	  		TranscodeSessions[i].fsm 		= FSM_Init(&init);
			TranscodeSessions[i].session_id = TRANSCODE_SESSION_ID_ILLEGAL;   /* Initially unused */

#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
            TranscodeSessions[i].rb_handle = RB_HANDLE_ILLEGAL;
#endif
	  	}

		Transcode_num_sessions_in_use = 0;

		if(stat == X_OK)
		{
			memset( &player_parm, 0, sizeof(PLAYER_PLUGIN_PARAMS));

			/*Register the transcode plugin with unfied player*/
			player_parm.fp_player_start = TranscodeStart;
			player_parm.fp_player_stop = TranscodeStop;
			stat = (XSTATUS)PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_SIDELOAD, &player_parm );
		}

	    if(stat == X_OK)
			Is_transcode_init = XTRUE;

		XDEBUG_LOW_REPORT_1(0u,"Transcode module is initialized with status =  %d",stat);
	}
	else
	{
		XDEBUG_ERROR_0(0u,"Transcode module is already initialized");
		stat = X_OK;
	}

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_Term(_in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason)
{
	 XDEBUG_DEFINE_FUNC("Transcode_Term")

	 XULONG    ticksPerTenthSec = 0;
	 XBOOL 	   PendingStop = XTRUE;
	 XSTATUS   stat		  = X_OK;
	 XUSHORT   i = 0;
     ULONG     StopReason=PLAYER_ERROR_REASON_USER_REQUESTED;
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
     E_TRANSCODE_INT_STATES tc_state = E_TRANSCODE_INT_ST_NULL;
#endif/*XTVSER_FEATURE_MEDIA_GATEWAY_SERVER*/

	 if(Is_transcode_init == XTRUE)
	 {
		 ticksPerTenthSec = X_NDS_OS_Time_Tick_Per_Sec() / 10;

		 /* Issue stop orders for all transcode sessions, and wait until all have stopped. */
		 while (PendingStop == XTRUE)
		 {
		  	 PendingStop = XFALSE;

			 for (i = 0 ; i < TRANSCODE_MAX_HANDLES_NUM ; i++)
			 {
               if((TranscodeSessions[i].session_id != TRANSCODE_SESSION_ID_ILLEGAL)
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
                && (X_OK == FSM_GetState (TranscodeSessions[i].fsm, (XUSHORT*)&tc_state)) && !(tc_state == E_TRANSCODE_INT_ST_SUSPEND)
#endif/*XTVSER_FEATURE_MEDIA_GATEWAY_SERVER*/
                )
			   {
			   		PendingStop = XTRUE;

                    if(StopRecReason==E_XREC_WARN_REASON_DEVICE_ACTIVITY_STOPPED)
                    {
                        StopReason = PLAYER_ERROR_REASON_DEVICE_ACTIVITY_STOPPED;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE)
                    {
                        StopReason = PLAYER_ERROR_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_THERMAL_SHUTDOWN)
                    {
                        StopReason = E_XREC_WARN_REASON_THERMAL_SHUTDOWN;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_STOPPED_FOR_SCANNING)
                    {
                        StopReason = PLAYER_ERROR_REASON_STOPPED_FOR_SCANNING;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_CARD_REMOVED)
                    {
                        StopReason = PLAYER_ERROR_REASON_CARD_REMOVED;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_FEATURE_DISABLED)
                    {
                        StopReason = PLAYER_ERROR_REASON_FEATURE_DISABLED;
                    }
                    else if(StopRecReason==E_XREC_ERR_REASON_REQUESTED)
                    {
                        StopReason = PLAYER_ERROR_REASON_USER_REQUESTED;
                    }


#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
                    /* All transcode sessions are suspended in case of Software Update */
                    if(StopReason == PLAYER_ERROR_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE)
                    {
                        Transcode_Stop((TRANSCODE_HANDLE)TranscodeSessions[i].session_id, E_XREC_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE);
                    }
                    else
#endif/*XTVSER_FEATURE_MEDIA_GATEWAY_SERVER*/
					{
						stat = (XSTATUS)PLAYER_Notify(
									(PLAYER_SESSION_HANDLE)TranscodeSessions[i].session_id,
									TranscodeSessions[i].unique_id,
									PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_FATAL,
									StopReason);
						XDEBUG_LOW_REPORT_1(0u,"Stopping transcode session = %d ",TranscodeSessions[i].session_id);
					}
	  		   }
			 }

			 if(PendingStop == XTRUE)
			 X_NDS_OS_Time_Delay(ticksPerTenthSec);

		  }
		 if(IsTerm==XTRUE)
		 {
			 /*Unregister the transcode plugin with unfied player*/
			 if(stat == X_OK)
				stat = (XSTATUS)PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_SIDELOAD);

			 /* Clear finite state machines for all transcode sessions. */
			 for( i = 0; i < TRANSCODE_MAX_HANDLES_NUM; i++ )
			 {
				 if( 0 != TranscodeSessions[ i ].fsm ) {
					FSM_Term( TranscodeSessions[ i ].fsm );
					TranscodeSessions[ i ].fsm = 0;
				 }
			 }

			 if(stat == X_OK)
		 	 {
				 Transcode_next_session_id = 0;
				 Is_transcode_disabled = XFALSE;
			 	 Is_transcode_init = XFALSE;
		 	 }
		 }
		 XDEBUG_LOW_REPORT_1(0u,"Transcode module is terminated with status =	%d",stat);
	 }
	 else
	 {
		 XDEBUG_ERROR_0(0u,"Transcode module is already terminated");
		 stat = X_OK;
	 }

	 return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_DebugDisplay(void)
{
	XDEBUG_DEFINE_FUNC("Transcode_DebugDisplay")

	XSTATUS stat = X_OK;

#ifdef PSC_DEBUG_ON

	XSTATUS lock_stat 					= X_ERROR;
	E_TRANSCODE_INT_STATES	tc_state	= E_TRANSCODE_INT_ST_NULL;
	XUSHORT 		i					= 0;
	XUSHORT		count					= 0;							  /* count of active sessions */

	/* Lock the transcode module data. */
	if (stat == X_OK) {
		lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	XDEBUG_LOW_REPORT_0(0u,"========== transcode sessions =========\n");

	/* Print session count. */
	XDEBUG_LOW_REPORT_2(0u, "Sessions in use (used): %d (%d)\n",
					Transcode_num_sessions_in_use, Transcode_next_session_id);

	/* Print information on each valid session. */
	for (i=0; i<TRANSCODE_MAX_HANDLES_NUM; i++) {
		if (TranscodeSessions[i].session_id != TRANSCODE_SESSION_ID_ILLEGAL) {
			count++;

			/* get state from the FSM */
			if (stat == X_OK) {
				stat = FSM_GetState (TranscodeSessions[i].fsm, (XUSHORT*)&tc_state);
			}

			/* Print the session information. */
			XDEBUG_LOW_REPORT_9
				(0u, "%d] session: %lu, src_prog_id: %d"
				 "   dest_prog_id: %d  xcon: %d, state: %d stop_reason: %d, suspend_reason: %d,recovery_reason: %d\n",
				i,  TranscodeSessions[i].session_id,
				TranscodeSessions[i].src_prog_id,TranscodeSessions[i].dest_prog_id, TranscodeSessions[i].xcon,
				tc_state, TranscodeSessions[i].stop_reason,TranscodeSessions[i].suspend_reason,TranscodeSessions[i].recovery_reason);
		}
	}

	if (count != Transcode_num_sessions_in_use) {
		XDEBUG_LOW_REPORT_2(0u,"Critical error: should be %d sessions in use, but found %d.\n",
						Transcode_num_sessions_in_use, count);
	}

	XDEBUG_LOW_REPORT_0(0u,"======================================\n");

	/* Unlock the transcode module data. */
	if (lock_stat == X_OK) {
		lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

#endif /* PSC_DEBUG_ON */

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
{
	XDEBUG_DEFINE_FUNC("Transcode_Notify")

  	XSTATUS	stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;

	/* Lock the transcode module data. */
	if (stat == X_OK) {
        lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		/* Pass notification to the appropriate function according to type of change */
		switch (event) {
			case  E_PSC_EVENT_XCON_TRANSCODE_CREATED:
			case  E_PSC_EVENT_XCON_TRANSCODE_DESTROYED:
			case  E_PSC_EVENT_XCON_TRANSCODE_START:
			case  E_PSC_EVENT_XCON_TRANSCODE_STOPPED:
			case  E_PSC_EVENT_XCON_TRANSCODE_WARNING:
			case  E_PSC_EVENT_XCON_TRANSCODE_ERROR:
			case  E_PSC_EVENT_XCON_TRANSCODE_OFFSET_CHANGED:
			case  E_PSC_EVENT_XCON_TRANSCODE_END_REACHED:

            	stat = TranscodeHandleXconnChanged (event, pEventData);
				break;

#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
            case E_PSC_EVENT_RB_STARTED:
            case E_PSC_EVENT_RB_STOPPED:
                stat = TranscodeHandleRBEvent(event, pEventData);
                break;
#endif

			default:
				break;
  		} /* switch */
	}

	/* Unlock the transcode module data. */
	if (lock_stat == X_OK) {
        lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_ReceiveMsg (_in_  XMSG *msg)
{
	XDEBUG_DEFINE_FUNC("Transcode_ReceiveMsg")

  	XSTATUS	stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
  	TRANSCODE_SESSION *this = XNULL; /* Transcode session to receive the message */

	/* lock the transcode module data */
	if (stat == X_OK) {
        lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	/* Dispatch the message to the appropriate handler. */
	if (stat == X_OK) {
  		switch (getMsgType(msg)) {

			case E_TRANSCODE_MSG_TYPE_FSM:

			    stat = TranscodeFindThisBySessionId (getMsgSessionId(msg), &this);

				if (stat == X_OK) {
					stat = TranscodeHandleFSMInput (this, getMsgFsmInput(msg), XFALSE);
				}
				break;

			case E_TRANSCODE_MSG_TYPE_TIMER:
				stat = TranscodeRetry(getMsgProgId(msg));
				break;

			case E_TRANSCODE_MSG_TYPE_CONFIG_TIMER:
				stat = TranscodeConfigTimeout(getMsgProgId(msg));
				break;

            case E_TRANSCODE_MSG_TYPE_UPDATE_PROGRESS_TIMER:
                stat = TranscodeUpdateProgress(getMsgProgId(msg));
                break;

			default:
				XDEBUG_ASSERT_ZERO ("Unknown message type");
				break;
  		}
	}

	/* unlock the transcode module data */
	if (lock_stat == X_OK) {
        lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_GetHandles(_in_  XULONG max_num,
									 _out_ TRANSCODE_HANDLE * pTranscode_handles,
									 _out_ XULONG *pNum_handles)
{
	XDEBUG_DEFINE_FUNC("Transcode_GetHandles")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	int i = 0;

	*pNum_handles = 0;

	/* Lock the transcode module data. */
	if (stat == X_OK) {
        lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	/* Iterate through sessions data structure to find all valid entries. */
	for (i = 0; (stat == X_OK) && (i < TRANSCODE_MAX_HANDLES_NUM); i++) {
		if (TranscodeSessions[i].session_id != TRANSCODE_SESSION_ID_ILLEGAL) {
			/* If past the size limit - stop and return error. */
			if (*pNum_handles >=  max_num) {
				stat = XSTATUS_ERROR;
				break;
			}
			pTranscode_handles[*pNum_handles] = (TRANSCODE_HANDLE)TranscodeSessions[i].session_id;
		    (*pNum_handles)++;
		}
	}

	/* unlock the transcode module data */
	if (lock_stat == X_OK) {
        lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	XDEBUG_HIGH_REPORT_2(0u,"Number of handles:%d, stat:%d \n",	*pNum_handles, stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_GetProgram(_in_  TRANSCODE_HANDLE tcHandle,
								  _out_ XPROGRAM_ID *pProg_id)
{
	XDEBUG_DEFINE_FUNC("Transcode_GetProgram")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	TRANSCODE_SESSION *this = XNULL;   /* Transcode session object */

	*pProg_id = XPROGRAM_ID_ILLEGAL;

	/* Lock the transcode module data. */
	if (stat == X_OK) {
        lock_stat = TranscodeLock();
		stat = lock_stat;
	}

	/* Fetch the associated Transcode session object. */
	if (stat == X_OK)
		stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)tcHandle, &this);

	/* Return the program id. */
	if (stat == X_OK) {
		*pProg_id = this->dest_prog_id;
	}

	/* Unlock the transcode module data. */
	if (lock_stat == X_OK) {
        lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}
	XDEBUG_HIGH_REPORT_3(0u,"tcHandle:%lu, Prog_id:%d, stat:%d \n",tcHandle, *pProg_id, stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_GetXcon(_in_  TRANSCODE_HANDLE tcHandle,
								  _out_ XCONNECTION *pxconn)
{
	XDEBUG_DEFINE_FUNC("Transcode_GetXcon")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	TRANSCODE_SESSION *this = XNULL;   /* Transcode session object */

	*pxconn = XCONNECTION_INVALID;

	/* Lock the transcode module data. */
	if (stat == X_OK) {
        lock_stat = TranscodeLock();
		stat = lock_stat;
	}

	/* Fetch the associated transcode session object. */
	if (stat == X_OK)
		stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)tcHandle,&this);

	/* Return the xconnection. */
	if (stat == X_OK) {
		*pxconn = this->xcon;
	}

	/* Unlock the transcode module data. */
	if (lock_stat == X_OK) {
        lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}
	XDEBUG_HIGH_REPORT_3(0u,"tcHandle:%lu, xconn:%d, stat:%d \n",tcHandle, *pxconn, stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_FindByProgram(_in_  XPROGRAM_ID prog_id,
									 _out_ TRANSCODE_HANDLE * pTranscodehandle)
{
	XDEBUG_DEFINE_FUNC("Transcode_FindByProgram")

	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	TRANSCODE_SESSION *this = XNULL;   /* Transcode program object */

	/* lock the transcode module data */
	if (stat == X_OK) {
        lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	*pTranscodehandle = TRANSCODE_HANDLE_ILLEGAL;

	/* locate object according to program id */
	if (stat == X_OK) {
        stat = TranscodeFindThisByProgram (prog_id, &this);
	}

	/* find the external handle of that object */
	if (stat == X_OK) {
        *pTranscodehandle = (TRANSCODE_HANDLE)this->session_id;
	}

	/* unlock the transcode module data */
	if (lock_stat == X_OK) {
        lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	XDEBUG_HIGH_REPORT_3(0u,"found prog_id:%d, transcode handle:%lu, stat:%d \n",	prog_id, *pTranscodehandle, stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_Stop(_in_ TRANSCODE_HANDLE tcHandle, XRECORD_REASON reason )
{
	XDEBUG_DEFINE_FUNC("Transcode_Stop")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	TRANSCODE_SESSION* this = XNULL;

	/* Lock the transcode module data. */
	if (stat == X_OK) {
        lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	/* locate object according to session id */
	if (stat == X_OK)
		stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)tcHandle, &this);

	/* Check if user not requested to stop*/
	if ((stat == X_OK) && (this->stop_reason != E_XREC_ERR_REASON_REQUESTED))
	{
        if ((reason == E_XREC_ERR_REASON_NO_DECODER)
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
            || (reason == E_XREC_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE)
#endif/*XTVSER_FEATURE_MEDIA_GATEWAY_SERVER*/
            )/*Check whether is called due to decoder unavailability or
            due to Software update*/
		{
			this->suspend_reason = reason;
			stat = TranscodeHandleFSMInput (this, E_TRANSCODE_INP_SUSPEND, XTRUE);/* Issue the SUSPEND message asynchronously. */
		}
		else
		{
			stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_FATAL,RecordToPlayerReason(reason));
		}
	}

	/* unlock the transcode module data */
	if (lock_stat == X_OK) {
		lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	XDEBUG_LOW_REPORT_3(0u,"stopped transcoding handle:%d, reason: %d, stat:%d \n", tcHandle, reason, stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_HandleRcmFailReason(_in_ TRANSCODE_HANDLE tcHandle, XRECORD_REASON rReason )
{
	XDEBUG_DEFINE_FUNC("Transcode_HandleRcmFailReason")

	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	TRANSCODE_SESSION *this = XNULL;   /* Transcode program object */

	/* lock the transcode module data */
	if (stat == X_OK) {
        lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	/* locate object according to session id */
	if (stat == X_OK)
		stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)tcHandle, &this);

	if ((stat == X_OK)	&& (this->stop_reason != E_XREC_ERR_REASON_REQUESTED) && (rReason == E_XREC_ERR_REASON_NO_DISK))
		stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_FATAL,RecordToPlayerReason(rReason));

	/* unlock the transcode module data */
	if (lock_stat == X_OK) {
		lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	XDEBUG_LOW_REPORT_2(0u,"handle:%d, stat:%d \n", tcHandle, stat);

	return stat;
}

PRVFUNC XSTATUS TranscodeConfigTimeout(_in_  XPROGRAM_ID prog_id)
{
	XDEBUG_DEFINE_FUNC("TranscodeConfigTimeout")

	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	TRANSCODE_SESSION *this = XNULL;   /* Transcode program object */

	/* lock the transcode module data */
	if (stat == X_OK)
	{
        lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	XDEBUG_LOW_REPORT_1 (0u, "prog_id:%d", prog_id );

	/* locate object according to program id */
	if (stat == X_OK)
	{
        stat = TranscodeFindThisByProgram (prog_id, &this);
	}

	XDEBUG_LOW_REPORT_2 (0u, "prog_id:%d stat:%d", prog_id, stat );

	if(stat==X_OK)
	{
		stat = TranscodeHandleError (this, PLAYER_ERROR_REASON_MDI_CORRUPTED);
	}

	/* unlock the transcode module data */
	if (lock_stat == X_OK)
	{
		lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

    return stat;
}

PRVFUNC XSTATUS TranscodeUpdateProgress(_in_  XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC("TranscodeUpdateProgress")

    XSTATUS     stat = X_OK;
    XSTATUS     lock_stat = X_ERROR;
    TRANSCODE_SESSION this = {0};   /* Transcode program object */
    XULONG file_size = 0;
    XULONG estimated_file_size = 0;
    XTRANSCODE_BOOKING_STATUS booking_status = E_XTRANSCODE_BOOKING_STATUS_ILLEGAL;
    XUSHORT transcode_percentage = 0;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

    /* lock the transcode module data */
    if (stat == X_OK)
    {
        lock_stat = TranscodeLock ();
        stat = lock_stat;
    }

    if(stat==X_OK)
    {
        XDEBUG_LOW_REPORT_1 (0u, "Transcode Percentage updating for :%d", prog_id );
        this.dest_prog_id = prog_id;
        TranscodeGetProgramHandles(&this,&cat_handle,&prog_handle);
        if(stat == X_OK)
        {
            if(stat == X_OK)
                stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,&estimated_file_size);
            if(stat == X_OK)
                stat = TranscodeGetFileSize(cat_handle,prog_handle,&file_size);
            if(0 != estimated_file_size)
            {
                XDEBUG_LOW_REPORT_2 (0u, "estimated_file_size :%d file_size:%d", estimated_file_size,file_size);
                transcode_percentage = (file_size*100)/estimated_file_size;
                if (transcode_percentage > 100)
                    transcode_percentage = 100;
                stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSFORM_PERCENTAGE,transcode_percentage);
            }
            if(stat == X_OK)
                stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS, (XULONG *)&booking_status);
            if((stat == X_OK) && (E_XTRANSCODE_BOOKING_STATUS_TRANSCODING == booking_status))
            {
                stat = TranscodeSetUpdateTimer(prog_id);
            }
            XDEBUG_LOW_REPORT_1 (0u, "Transcode Percentageis updated transcode_percentage:%d", transcode_percentage );
       }
    }

    /* unlock the transcode module data */
    if (lock_stat == X_OK)
    {
        lock_stat = TranscodeUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeConfigureTimerCallback (struct _ALARM_REL *pTimer)
{
	XDEBUG_DEFINE_FUNC("TranscodeConfigureTimerCallback")

	XSTATUS stat = X_OK;
    XMSG msg;

	setMsgType(&msg, E_TRANSCODE_MSG_TYPE_CONFIG_TIMER);
	setMsgProgId(&msg, (XPROGRAM_ID)pTimer->userdata);

	XDEBUG_LOW_REPORT_1 (0u, "PMT timeout happenned for transcoding session (prog_id:%d)", (XPROGRAM_ID)pTimer->userdata);
	stat = TranscodeSendMessage(&msg);

	XDEBUG_HIGH_REPORT_1(0u,"stat:%d \n",stat);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeUpdateProgressTimerCallback (struct _ALARM_REL *pTimer)
{
    XDEBUG_DEFINE_FUNC("TranscodeUpdateProgressTimerCallback")

    XSTATUS stat = X_OK;
    XMSG msg;

    setMsgType(&msg, E_TRANSCODE_MSG_TYPE_UPDATE_PROGRESS_TIMER);
    setMsgProgId(&msg, (XPROGRAM_ID)pTimer->userdata);

    XDEBUG_LOW_REPORT_1 (0u, "Update progress for transcoding session (prog_id:%d)", (XPROGRAM_ID)pTimer->userdata);
    stat = TranscodeSendMessage(&msg);

    XDEBUG_HIGH_REPORT_1(0u,"stat:%d \n",stat);
    return stat;
}

PRVFUNC XSTATUS Transcode_ConfigureTimeoutAlarmStart ( _in_ XPROGRAM_ID prog_id )
{
	XDEBUG_DEFINE_FUNC("Transcode_PmtTimeoutAlarmStart");
	XSTATUS 	stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	TRANSCODE_SESSION *this = XNULL;   /* Transcode program object */

	/* lock the transcode module data */
	if (stat == X_OK)
	{
        lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	/* locate object according to program id */
	if (stat == X_OK)
	{
        stat = TranscodeFindThisByProgram (prog_id, &this);
	}



	if (stat == X_OK)
	{
		(this->pmt_search_timer).milli = TRANSCODE_CONFIGURE_SEARCH_TIMEOUT;
		(this->pmt_search_timer).repeat = XFALSE;
		(this->pmt_search_timer).timer_proc = TranscodeConfigureTimerCallback;
		(this->pmt_search_timer).userdata = (void*)prog_id;

		 stat = ALARM_SetREL(&(this->pmt_search_timer));
		XDEBUG_LOW_REPORT_1 (0u, "Transcode PMT timeout timer is configured stat:%d", stat );
	}

	/* unlock the transcode module data */
	if (lock_stat == X_OK)
	{
        lock_stat = TranscodeUnlock ();
		if (stat == X_OK)
		{
			stat = lock_stat;
		}
	}

	XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_ResourceRetry(_in_  XPROGRAM_ID prog_id)
{
	XDEBUG_DEFINE_FUNC("Transcode_ResourceRetry")

	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	TRANSCODE_SESSION *this = XNULL;   /* Transcode program object */

	/* lock the transcode module data */
	if (stat == X_OK) {
        lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	/* locate object according to program id */
	if (stat == X_OK) {
        stat = TranscodeFindThisByProgram (prog_id, &this);
	}

	if ((stat == X_OK) && (this->suspend_reason == E_XREC_ERR_REASON_NO_DECODER))
	{
        (this->retry_alarm).milli = TRANSCODE_DECODER_RETRY_TIME;
        (this->retry_alarm).repeat = XFALSE;
        (this->retry_alarm).timer_proc = TranscodeTimerCallback;
        (this->retry_alarm).userdata = (void*)prog_id;

         stat = ALARM_SetREL(&(this->retry_alarm));

	}
	else if ((stat == X_OK) && (this->suspend_reason == E_XREC_ERR_REASON_NO_DISK))
	{
		stat = TranscodeRetry(prog_id);
	}

	/* unlock the transcode module data */
	if (lock_stat == X_OK) {
        lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	XDEBUG_LOW_REPORT_2(0u,"prog_id:%d, stat:%d \n", prog_id, stat);

	return stat;
}


/*===========================================================================*/
PUBFUNC XBOOL Transcode_GetIsTranscodeDisabled(void) {
    XDEBUG_DEFINE_FUNC("Transcode_GetIsTranscodeDisabled")

	XDEBUG_HIGH_REPORT_1(0u,"Is_transcode_disabled:%d \n",Is_transcode_disabled);

    return Is_transcode_disabled;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_SetIsTranscodeDisabled(XBOOL new_value) {
    XDEBUG_DEFINE_FUNC("Transcode_SetIsTranscodeDisabled")

    Is_transcode_disabled = new_value;

	XDEBUG_HIGH_REPORT_1(0u,"Is_transcode_disabled:%d \n",Is_transcode_disabled);
    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transcode_HandlePMTChange(_in_ XCONNECTION xcon,_in_ XI64 packet_num)
{
	XDEBUG_DEFINE_FUNC("Transcode_HandlePMTChange")

	XSTATUS stat = X_OK;
	TRANSCODE_HANDLE   transcode_handle = TRANSCODE_HANDLE_ILLEGAL;
  	XSTATUS		lock_stat = X_ERROR;
	TRANSCODE_SESSION *this = XNULL;   /* Transcode program object */

	/* lock the transcode module data */
	if (stat == X_OK) {
        lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	if(stat == X_OK)
		stat = Transcode_FindByXconn(xcon,&transcode_handle);

	if(stat == X_OK)
		stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)transcode_handle,&this);

	/*Recover only if user not requetsed to stop and not in wait suspend due to decoder unavailable*/
	if( (stat == X_OK) && (this->stop_reason != E_XREC_ERR_REASON_REQUESTED) && (this->suspend_reason != E_XREC_ERR_REASON_NO_DECODER))
	{
		this->recovery_reason = TRNSCD_RECOVER_REASON_PMT_UPDATE;
		this->PMT_packet_num = packet_num;
		stat = TranscodeHandleFSMInput (this, E_TRANSCODE_INP_RECOVER, XTRUE);/* Issue the RECOVER message asynchronously. */
	}

	/* unlock the transcode module data */
	if (lock_stat == X_OK) {
		lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	XDEBUG_LOW_REPORT_2(0u,"xcon:%d, stat:%d \n", xcon, stat);

	return stat;
}

/*===========================================================================*/

/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
  State transition functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC void TranscodeHandleStarting(_in_out_ TRANSCODE_SESSION *this)
/*!<
  \Parameters:
		this - Transcode session which is waiting for its associated Xconnection to run.
  \Returns: None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeHandleStarting")

	XSTATUS stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	if(stat == X_OK)
		stat = TranscodeGetProgramHandles (this, &cat_handle, &prog_handle);

	if(stat == X_OK) /*Increment active transcode session count of source*/
		stat = TranscodeUpdateSrcSessionCount(this->src_prog_id,XTRUE);

	if(stat == X_OK) /*Set the transcode status to STARTING*/
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE);

	if(stat==X_OK)
		stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_STARTING,RecordToPlayerReason(E_XREC_ERR_REASON_OK));

	XDEBUG_LOW_REPORT_1(0u,"stat:%d \n",stat);

	XDEBUG_ASSERT(stat == X_OK);

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void TranscodeHandleRunning(_in_out_ TRANSCODE_SESSION *this)
/*!<
  \Description: Handles entering (or re-entering) the running state:

  \Parameters:
		this - the transcode session which is changing states.
  \Returns: None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeHandleRunning")

	XSTATUS stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	if(stat == X_OK)
		stat = TranscodeGetProgramHandles (this, &cat_handle, &prog_handle);

	if(stat == X_OK) /*Set the transcode status to TRANSCODING*/
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_XTRANSCODE_BOOKING_STATUS_TRANSCODING);


	if(stat==X_OK)
		stat = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_LAST_POSITION, 0);

	if(stat == X_OK)
    {
        stat = TranscodeSetUpdateTimer(this->dest_prog_id);

#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
        if(this->is_partial_transcoding)
        {
            /*transcoding a RB event; set the transcode db prop to indicate that transcoding initiated on RB event*/

            TRANSCODE_SetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_TRANSCODE_RB_EVENT_TRANSCODE, XTRUE);
        }
        else
        {
            /*reset the property; possibility that the transcoding event is no longer an rb event*/
            /*transcoding on normal event; reset the transcode db prop to indicate that transcoding happening on normal event*/

            TRANSCODE_SetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_TRANSCODE_RB_EVENT_TRANSCODE, XFALSE);
        }
#endif
        stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_RUNNING,RecordToPlayerReason(E_XREC_ERR_REASON_OK));
     }

	XDEBUG_LOW_REPORT_1(0u,"stat:%d \n",stat);

	XDEBUG_ASSERT(stat == X_OK);

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void TranscodeHandleStopping(_in_out_ TRANSCODE_SESSION *this)
/*!<
  \Description: Handles entering to stopping state:
				- stop the xconnection.
  \Parameters:
		this - the transcode session which is changing states.
  \Returns: None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeHandleStopping")

	XSTATUS stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	/* perform the actions that need to be done before a program is stopped  */
	if(stat == X_OK)
		stat = TranscodeGetProgramHandles (this, &cat_handle, &prog_handle);

	if(stat == X_OK)
	{
		if(this->xcon != XCONNECTION_INVALID)/*Call panel to stop the transcode xconnection*/
		{
			stat = PANEL_TranscodeStop(this->xcon, (XSTOP_MODE)this->stop_mode);
			XDEBUG_HIGH_REPORT_2(0u,"PANEL_TranscodeStop, xcon:%d, stat:%d \n",this->xcon, stat);

			if(stat == X_OK)
			{
				stat = PANEL_AllowRelease(this->xcon);
			}
		}
		else //Simulate Xconnection stopped
		{
			stat = TranscodeHandleFSMInput (this, E_TRANSCODE_INP_STOPPED, XTRUE);
		}
	}

	if(stat == X_OK) /*Set the transcode status to STOPPING*/
        stat = XCATALOG_SetPropNumber(cat_handle,
                                    prog_handle,
                                    E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,
                                    E_XTRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE);

	XDEBUG_LOW_REPORT_1(0u,"stat:%d \n",stat);

	XDEBUG_ASSERT(stat == X_OK);

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void TranscodeStartSuspend(_in_out_ TRANSCODE_SESSION *this)
/*!<
  \Description: Handles entering the suspend state in start:
  \Parameters:
		this - the transcode session which is changing states.
  \Returns: None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeStartSuspend")

	XSTATUS stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	if(stat == X_OK)
		stat = TranscodeGetProgramHandles (this, &cat_handle, &prog_handle);

	if(stat == X_OK)/*Set the transcode status to SUSPENDED*/
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_XTRANSCODE_BOOKING_STATUS_SUSPENDED);

	if(stat == X_OK) /*Notify unified player that the session is suspended*/
		stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_START_SUSPENDED,RecordToPlayerReason(this->suspend_reason));

	XDEBUG_LOW_REPORT_1(0u,"stat:%d \n",stat);

	XDEBUG_ASSERT(stat == X_OK);

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void TranscodeRunSuspend(_in_out_ TRANSCODE_SESSION *this)
/*!<
  \Description: Handles entering the suspend state from running:
  \Parameters:
		this - the transcode session which is changing states.
  \Returns: None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeRunSuspend")

	XSTATUS stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XDURATION 		duration = 0;

	if(stat == X_OK)
		this->xcon = XCONNECTION_INVALID;

	if(stat == X_OK)
		stat = TranscodeGetProgramHandles (this, &cat_handle, &prog_handle);

#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
        /*if transcode is happening in RB content; ensure cleanup of RB*/
    stat = TranscodeCleanupRB(this);

    if(stat != X_OK)
    {
        XDEBUG_HIGH_REPORT_2(0u,"RB Cleanup failed for rbhandle[%d] stat[%d]\n",this->rb_handle, stat);
        /*override stat; still want further cleanup yto happen*/
        stat = X_OK;
    }
#endif

	if(stat == X_OK)/*Begin releasing transcode resources*/
	{
		stat = PSC_RCM_ReleaseTranscodeResources(this->job_handle,XTRUE);
		XDEBUG_HIGH_REPORT_2(0u,"PSC_RCM_ReleaseTranscodeResources, job_handle:0x%x, stat:%d \n",this->job_handle, stat);
	}

	if(stat == X_OK)/*Complete releasing resources*/
	{
		stat = PSC_RCM_ReleaseTranscodeResources(this->job_handle,XFALSE);
		XDEBUG_HIGH_REPORT_2(0u,"PSC_RCM_ReleaseTranscodeResources, job_handle:0X%x, stat:%d \n",this->job_handle, stat);
	}

	if(stat == X_OK) /*Request deviceman to change the power request to OFF*/
		PANEL_PowerDeviceOFF(E_XPVR_DRIVE_USER_PLAY,this ->drive_handle);

	if(stat == X_OK)
	{
		/*Get the transcode duration*/
		stat = PVR_GetFileDuration(cat_handle,prog_handle,&duration);
		if(stat == X_OK)
			stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,duration);

		if(duration != 0) /*Set the transcode content staus*/
			stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,E_XCONTENT_STATUS_PARTIAL);
		else
			stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,E_XCONTENT_STATUS_NO_CONTENT);
	}

	if(stat == X_OK) /*Set the transcode status to SUSPENDED*/
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_XTRANSCODE_BOOKING_STATUS_SUSPENDED);

	if(stat == X_OK) /*Decrement active transcode session count of source*/
		stat = TranscodeUpdateSrcSessionCount(this->src_prog_id,XFALSE);

    if(stat == X_OK)
        TranscodeUpdateProgress(this->dest_prog_id);

	if(stat == X_OK) /*Notify unified player that the session is suspended*/
		stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_RUN_SUSPENDED,RecordToPlayerReason(this->suspend_reason));

	XDEBUG_LOW_REPORT_1(0u,"stat:%d \n",stat);

	XDEBUG_ASSERT(stat == X_OK);

	return;
}

#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO

/*----------------------------------------------------------------------------*\
  Notification handling functions
\*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS TranscodeHandleRBEvent(_in_ E_PSC_EVENT event,
                                       _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("TranscodeHandleRBEvent")

    XSTATUS stat = X_OK;
    XULONG  index;

    XDEBUG_LOW_REPORT_1(0u, "RB event [%d]", event);

    for(index = 0; index < TRANSCODE_MAX_HANDLES_NUM; index++)
    {
        if(TranscodeSessions[index].rb_handle == pEventData ->rb_data.rb_handle)
        {
            if(event == E_PSC_EVENT_RB_STOPPED)
            {
                XDEBUG_LOW_REPORT_1(0u,"Posting RB_STOPPED notification to transcode FSM at index %d", index);

                /*TODO: megha: check if async post is required here*/
                stat = TranscodeHandleFSMInput((TRANSCODE_SESSION*)&TranscodeSessions[index], E_TRANSCODE_INP_RB_STOPPED, XTRUE);
            }

            if(event == E_PSC_EVENT_RB_STARTED)
            {
                /*no handling required for this event*/
                XDEBUG_LOW_REPORT_2(0u,"Transcode at index %d has been joined as an RB client with rbhandle[%d]",
                    index,
                    TranscodeSessions[index].rb_handle);
            }
            /*TODO: megha: check hndling of other events like error on RB or warning on RB*/
        }
    }

    return stat;
}

PRVFUNC void TranscodeHandleCleanup(_in_out_ TRANSCODE_SESSION *this)
{

    XDEBUG_DEFINE_FUNC("TranscodeHandleCleanup")

    /*if transcode is happening in RB content; ensure cleanup of RB*/
    if((this->is_partial_transcoding) && (this->rb_handle != RB_HANDLE_ILLEGAL))
    {
        TranscodeLeaveRB(this);
    }
    else
    {
        /*simulate RB stopped */
        TranscodeHandleFSMInput((TRANSCODE_SESSION*)this, E_TRANSCODE_INP_RB_STOPPED, XFALSE);
    }
}
#endif

/*----------------------------------------------------------------------------*/
PRVFUNC void TranscodeHandleEnded(_in_out_ TRANSCODE_SESSION *this)
/*!<
  \Description: Handles a transcode which has ended:
  \Parameters:
		this - the transcode session which is changing states.
  \Returns: None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeHandleEnded")

	XSTATUS stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XDURATION 	duration = 0;
	XULONG		file_size = 0;

	if(stat == X_OK)
		stat = TranscodeGetProgramHandles (this, &cat_handle, &prog_handle);

#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
    /*if transcode is happening in RB content; ensure cleanup of RB*/
    stat = TranscodeCleanupRB(this);

    if(stat != X_OK)
    {
        XDEBUG_HIGH_REPORT_2(0u,"RB Cleanup failed for rbhandle[%d] stat[%d]\n",this->rb_handle, stat);
        /*override stat; still want further cleanup yto happen*/
        stat = X_OK;
    }
#endif

	if(stat == X_OK)/*Begin releasing transcode resources*/
	{
		stat = PSC_RCM_ReleaseTranscodeResources(this->job_handle,XTRUE);
		XDEBUG_HIGH_REPORT_2(0u,"PSC_RCM_ReleaseTranscodeResources, job_handle:0x%x, stat:%d \n",this->job_handle, stat);
	}

	if(stat == X_OK) /*Complete releasing resources*/
	{
		stat = PSC_RCM_ReleaseTranscodeResources(this->job_handle,XFALSE);
		XDEBUG_HIGH_REPORT_2(0u,"PSC_RCM_ReleaseTranscodeResources, job_handle:0X%x, stat:%d \n",this->job_handle, stat);
	}

	if(stat == X_OK) /*Request deviceman to change the power request to OFF*/
		PANEL_PowerDeviceOFF(E_XPVR_DRIVE_USER_PLAY,this->drive_handle);

	if(stat == X_OK) /*Destroy the transcode job*/
	{
		stat = PSC_RCM_DestroyJob(this->job_handle);
		XDEBUG_HIGH_REPORT_2(0u,"PSC_RCM_DestroyJob, job_handle:0X%x, stat:%d \n",this->job_handle, stat);
	}

	if ((stat == X_OK) && (this->stop_error == PLAYER_STOP_REASON_FAILED))
	{
			stat = TranscodeSetEventFailed(prog_handle);/*Set the event as failed if user is not requested to stop*/
	}
	else if(stat == X_OK)
	{
		/*Get the transcode duration*/
		stat = PVR_GetFileDuration(cat_handle,prog_handle,&duration);

		if(stat == X_OK)
			stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,duration);

		if ((stat == X_OK) && (this->stop_error == PLAYER_STOP_REASON_STOPPED))
		{
			XDEBUG_LOW_REPORT_1 (0u, "stop_error is PLAYER_STOP_REASON_STOPPED. Duration:%d", duration );
			if(duration != 0) /*Set the transcode content staus*/
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,E_XCONTENT_STATUS_PARTIAL);
			else
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,E_XCONTENT_STATUS_NO_CONTENT);

			if(stat == X_OK)
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_XTRANSCODE_BOOKING_STATUS_SUSPENDED);
			XDEBUG_LOW_REPORT_0 (0u, "BOOKING STATUS is SUSPENDED" );
		}
		else if((stat == X_OK) && (this->stop_error == PLAYER_STOP_REASON_COMPLETED))
		{
			XDEBUG_LOW_REPORT_0 (0u, "Stop error is COMPLETED");
			XDEBUG_LOW_REPORT_2 (0u, "this->is_transcoded:%d duration:%d", this->is_transcoded, duration );
			if(this->is_transcoded)
			{
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,E_XCONTENT_STATUS_ALL);
			}
			else
			{
				if(duration != 0) /*Set the transcode content staus*/
					stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,E_XCONTENT_STATUS_PARTIAL);
				else
					stat = TranscodeSetEventFailed(prog_handle); /*Set the event as failed if duration is zero.*/
			}

			if(stat == X_OK)
			{
				/*
				 * The return error code is not assigned bcoz due to any reason, if the folder is deleted or becomes empty
				 * which results on failure of XTVFS file system API on getting file info, it should not have
				 * any impact on PVR or unified player functionality.
				 * Note: The code above TranscodeSetEventFailed deletes the folder which may result in same failure
				 */
				TranscodeGetFileSize(cat_handle,prog_handle,&file_size);
			}
			if(stat == X_OK) /*Update the file size to actual size*/
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,file_size);

			if(stat == X_OK)
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_XTRANSCODE_BOOKING_STATUS_ENDED);
		}

        TranscodeUpdateProgress(this->dest_prog_id);
	}

	if(stat == X_OK) /*Decrement active transcode session count of source*/
		stat = TranscodeUpdateSrcSessionCount(this->src_prog_id,XFALSE);

	if(stat == X_OK) /*Notify unified player that the session is ended*/
	{
		XDEBUG_LOW_REPORT_1 (0u, "Notifying STATE_CHANGE to NONE reason:%d", RecordToPlayerReason(this->stop_reason));
		stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_NONE,RecordToPlayerReason(this->stop_reason));
	}

	/* release the entry - to be reused */
	TranscodeFree (this);

	XDEBUG_LOW_REPORT_1(0u,"stat:%d \n",stat);

	XDEBUG_ASSERT(stat == X_OK);

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void TranscodeSuspendStop(_in_out_ TRANSCODE_SESSION *this)
/*!<
  \Description: Handles a transcode which has ended from suspend state:
  \Parameters:
		this - the transcode session which is changing states.
  \Returns: None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeSuspendStop")

	XSTATUS stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XULONG			file_size = 0;
	XDURATION 		duration = 0;

	if(stat == X_OK)
		stat = TranscodeGetProgramHandles (this, &cat_handle, &prog_handle);

	if (stat == X_OK)/*Destroy the transcode job*/
	{
		stat = PSC_RCM_DestroyJob(this->job_handle);
		XDEBUG_HIGH_REPORT_2(0u,"PSC_RCM_DestroyJob, job_handle:0X%x, stat:%d \n",this->job_handle, stat);
	}

	if ((stat == X_OK) && (this->stop_error == PLAYER_STOP_REASON_FAILED))
	{
		stat = TranscodeSetEventFailed(prog_handle);/*Set the event as failed if user is not requested to stop*/
	}
	else if ((stat == X_OK) && (this->stop_error == PLAYER_STOP_REASON_STOPPED))
	{
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_XTRANSCODE_BOOKING_STATUS_SUSPENDED);
	}
	else if((stat == X_OK) && (this->stop_error == PLAYER_STOP_REASON_COMPLETED))
	{
		/*Get the transcode duration*/
		stat = PVR_GetFileDuration(cat_handle,prog_handle,&duration);

		if ((stat == X_OK) && (duration == 0))
		{
			stat = TranscodeSetEventFailed(prog_handle);/*Set the event as failed if duration is zero*/
	}

	if(stat == X_OK) /*Update the file size to actual size*/
	{
		stat = TranscodeGetFileSize(cat_handle,prog_handle,&file_size);

			if(stat != X_OK)
			{
				file_size = 0;
				stat = X_OK;
			}

		if(stat == X_OK)
			stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,file_size);
	}

		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_XTRANSCODE_BOOKING_STATUS_ENDED);
	}

	if(stat == X_OK)/*Notify unified player that the session is ended*/
	{
		stat = (XSTATUS)PLAYER_Notify(\
				(PLAYER_SESSION_HANDLE)this->session_id,
				this->unique_id,
				PLAYER_EVENT_STATE_CHANGED,
				PLAYER_SESSION_STATE_NONE,
				RecordToPlayerReason(this->stop_reason));
	}

	/* release the entry - to be reused */
	TranscodeFree (this);

	XDEBUG_LOW_REPORT_1(0u,"stat:%d \n",stat);

	XDEBUG_ASSERT(stat == X_OK);

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void TranscodeHandleRecovery(_in_out_ TRANSCODE_SESSION *this)
/*!<
  \Description: Handles a transcode recovery dute to PMT change or license not authorized:
  \Parameters:
		this - the transcode session which is changing states.
  \Returns: None.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeHandleRecovery")

	XSTATUS stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
	XCATHANDLE  pvr_cat_handle = XCATHANDLE_ILLEGAL;
	XULONG 		duration = 0;
	XULONG 		last_skip_pos = 0;
	XULONG		new_skip_pos = 0;
	XUCHAR		full_path_name [XFILE_FULL_PATH_NAME_MAX_LEN] = "";
	META_PACKET_NUM new_packet_num;
	META_TIME time_offset;
	XLONG	  high = 0;
	META_PACKET_NUM packets_to_add;
	META_PACKET_NUM packets_offset;

	if(stat == X_OK)
		this->xcon = XCONNECTION_INVALID;

	if(stat == X_OK)
		stat = TranscodeGetProgramHandles (this, &cat_handle, &prog_handle);

	if(stat == X_OK)
	{
		/*Get the transcode duration*/
		stat = PVR_GetFileDuration(cat_handle,prog_handle, (XDURATION*)&duration);

		XDEBUG_HIGH_REPORT_2(0u,"PVR_GetFileDuration, duration:%u, stat:%d \n",duration, stat);

		/*Get the last skip position*/
		if(stat == X_OK)
			stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_LAST_POSITION,&last_skip_pos);

		if((stat==X_OK)&&(this->recovery_reason==TRNSCD_RECOVER_REASON_LICENSE_UNAUTHORISED)&&(last_skip_pos==0)&&(duration!=0))
			last_skip_pos = duration;

		XDEBUG_HIGH_REPORT_2(0u,"Previos skip position:%u, stat:%d \n",last_skip_pos, stat);

		if(stat == X_OK)/*Get pvr catalog handle*/
			stat = PVR_GetCatalogHandle(&pvr_cat_handle);

		if(stat == X_OK)
			stat = XCATALOG_FindById (pvr_cat_handle,&src_prog_handle,this->src_prog_id);

		if(stat == X_OK)/*Get the source full file path from catalog*/
			stat = XPVR_GetFileNameProperty(pvr_cat_handle,src_prog_handle,full_path_name);

		if(stat == X_OK)
		{
			if(this->recovery_reason == TRNSCD_RECOVER_REASON_LICENSE_UNAUTHORISED)
			{
				/*Add time to skip*/
				new_skip_pos = last_skip_pos + (XTVSER_CONFIG_TRANSCODE_DRM_SKIP_TIME_IN_SEC * 1000);

				XDEBUG_HIGH_REPORT_2(0u,"New skip position:%u, stat:%d \n",new_skip_pos, stat);

				if(stat == X_OK)
					stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_LAST_POSITION,new_skip_pos);

				if(stat == X_OK)
					stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,duration);

			}
			else if(this->recovery_reason == TRNSCD_RECOVER_REASON_PMT_UPDATE)
			{
				if(stat == X_OK)
				{
					/*Add pakets to skip*/
					XI64SetLong(&packets_to_add,0,(XULONG)XTVSER_CONFIG_TRANSCODE_PMT_UPDATE_SKIP_PCKTS);

					XI64Add(&packets_offset,&(this->PMT_packet_num),&packets_to_add);

					/*Converts pakets to time offset*/
					stat = (XSTATUS)MetaSrvConvertPacket((META_FILE_DIR)full_path_name,packets_offset,&time_offset,&new_packet_num);
				}

				if(stat == X_OK)
				{
					XI64GetLong(&time_offset,&high,&new_skip_pos);

					XDEBUG_HIGH_REPORT_2(0u,"After packet addition: new_skip_pos:%u, stat:%d \n",new_skip_pos, stat);

					duration = 	new_skip_pos - 	last_skip_pos;	/*Duration is stored temporaraly as actual duration + added pakets duration */

					if(stat == X_OK)
						stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,duration);

					XDEBUG_HIGH_REPORT_2(0u,"New duration:%u, stat:%d \n",duration, stat);
				}
			}
			else
			{
				stat = XSTATUS_ERROR;
			}
		}

		if(stat == X_OK) /*start the xcon*/
			stat = TranscodeConfigNRunXconn(this);

		if(stat == X_OK) /*Set the transcode status to STARTING*/
		{
			stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_XTRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE);
		}
		else if(stat == TRANSCODE_ERR_ALREADY_CMPLTD)/*Simulate EOF*/
		{
            stat = PVR_GetFileDuration(cat_handle,prog_handle, (XDURATION*)&duration);
            if((duration == 0)&&(this->recovery_reason == TRNSCD_RECOVER_REASON_LICENSE_UNAUTHORISED))
            {
            /* In case, full recorded content is not authorised we reach this point where we skip and reach source eof. Hence we check if
            there is any transcoding done at all if not inform player about unauthorised content and stop the chain */
                stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_FATAL,PLAYER_ERROR_REASON_CONTENT_NOT_AUTHORISED);
            }
            else
            {
                this->is_transcoded = XTRUE;
                stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_POSITION_EOF,0);
            }
        }

	}

	XDEBUG_LOW_REPORT_1(0u,"stat:%d \n",stat);

	XDEBUG_ASSERT(stat == X_OK);

	return;
}

/*----------------------------------------------------------------------------*\
  Notification handling functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeHandleXconnChanged(_in_ E_PSC_EVENT event,
									   _in_ PSC_EVENT_DATA *pEventData)
/*!<
  \Description: Handles changes to xconnection status:
  \Parameters:
		this - the transcode session which is changing states.
		pEventData - data of the change
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeHandleXconnChanged")

  	XSTATUS	stat = X_OK;
	int		   i = 0;
	TRANSCODE_SESSION	*xcon_Transcode_session	= XNULL;


	for (i=0; i < TRANSCODE_MAX_HANDLES_NUM; i++) {

		/* If the Xconnection matches ... */
		if ((TranscodeSessions[i].session_id != TRANSCODE_SESSION_ID_ILLEGAL) &&
			(TranscodeSessions[i].xcon == pEventData ->xcon_data.xcon)) {

			xcon_Transcode_session = &(TranscodeSessions[i]);

			switch (event) {

				case E_PSC_EVENT_XCON_TRANSCODE_CREATED:
					ALARM_ClearREL(&(xcon_Transcode_session->pmt_search_timer));
					break;

				case E_PSC_EVENT_XCON_TRANSCODE_START:
					ALARM_ClearREL(&(xcon_Transcode_session->pmt_search_timer));
					/* Asynchronous start */ /* Issue the STARTED message asynchronously. */
					stat = TranscodeHandleFSMInput (xcon_Transcode_session, E_TRANSCODE_INP_STARTED, XTRUE);
					break;

				case E_PSC_EVENT_XCON_TRANSCODE_DESTROYED:
					/* Asynchronous release */  /* Issue the STOPPED message asynchronously. */
					stat = TranscodeHandleFSMInput (xcon_Transcode_session, E_TRANSCODE_INP_STOPPED, XTRUE);
					break;

				case E_PSC_EVENT_XCON_TRANSCODE_ERROR:
					/* Asynchronous error handling */
					ALARM_ClearREL(&(xcon_Transcode_session->pmt_search_timer));
                	stat = TranscodeHandleError (xcon_Transcode_session, (PLAYER_ERROR_REASON) pEventData ->xcon_data.extra);
					break;

				case E_PSC_EVENT_XCON_TRANSCODE_WARNING:
					/* Asynchronous warning handling */
					ALARM_ClearREL(&(xcon_Transcode_session->pmt_search_timer));
                	stat = TranscodeHandleWarning (xcon_Transcode_session, (PLAYER_ERROR_REASON) pEventData ->xcon_data.extra);
					break;

				case  E_PSC_EVENT_XCON_TRANSCODE_OFFSET_CHANGED:
                	stat = TranscodeHandleOffsetChanged (xcon_Transcode_session, (XDURATION)pEventData ->xcon_data.extra);
				break;

				case  E_PSC_EVENT_XCON_TRANSCODE_END_REACHED:
                	stat = TranscodeHandleEdgeReached (xcon_Transcode_session);
				break;

				default:
					break;

			} /* switch */
			break;
		}
	}

	XDEBUG_HIGH_REPORT_4(0u,"xcon: %d, event:%d, extra:%d, stat:%d \n",
			pEventData ->xcon_data.xcon, event, pEventData ->xcon_data.extra, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeHandleOffsetChanged(_in_out_ TRANSCODE_SESSION *this , _in_ XDURATION offset)
/*!<
  \Description: Handles reception of offset changed notification.
				   - send message to client
  \Parameters:
		this - the transcode session whose offset is changed.
		offset - new offset
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeHandleOffsetChanged")

	XSTATUS stat = X_OK;

	XDEBUG_HIGH_REPORT_3(0u,"session: %lu, offset:%d, stat:%d \n",
			this->session_id, offset, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeHandleError(_in_out_ TRANSCODE_SESSION *this, PLAYER_ERROR_REASON reason)
/*!<
  \Description: Handles error on xconnection.
  \Parameters:
  			this - the transcode session.
  			reason - failure reason
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeHandleError")

	XSTATUS stat = X_OK;

	if(stat == X_OK)
	{
		/*Recover if license authorization is failed*/
		if( (reason == PLAYER_ERROR_REASON_CONTENT_NOT_AUTHORISED) || (reason == PLAYER_ERROR_REASON_DRM_LICENSE_LOCALISATION_NOT_ALLOWED)
				|| (reason == PLAYER_ERROR_REASON_DRM_NOT_ENTITLED) || (reason == PLAYER_ERROR_REASON_DRM_ACCESS_DENIED))
		{
			/*Recover only if user not requetsed to stop and not in wait suspend due to decoder unavailable*/
			if( (this->stop_reason != E_XREC_ERR_REASON_REQUESTED) && (this->suspend_reason != E_XREC_ERR_REASON_NO_DECODER))
			{
				this->recovery_reason = TRNSCD_RECOVER_REASON_LICENSE_UNAUTHORISED;
				stat = TranscodeHandleFSMInput (this, E_TRANSCODE_INP_RECOVER, XTRUE);/* Issue the RECOVER message asynchronously. */
			}
		}
		else
		{
			stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_FATAL,reason);
		}

	}

	XDEBUG_HIGH_REPORT_2(0u,"session: %lu, stat:%d \n",this->session_id, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeHandleWarning(_in_out_ TRANSCODE_SESSION *this, PLAYER_ERROR_REASON reason)
/*!<
  \Description: Handles warning on xconnection.
  \Parameters:
  			this - the transcode session.
  			reason - warning reason
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeHandleWarning")

	XSTATUS stat = X_OK;

	if(stat == X_OK)
		stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_NOTIFY_WARNING,reason, 0);

	XDEBUG_HIGH_REPORT_2(0u,"session: %lu, stat:%d \n",this->session_id, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeHandleEdgeReached(_in_out_ TRANSCODE_SESSION *this)
/*!<
  \Description: Handles reception of reached edge notification.
				   - send message to client
  \Parameters:
  			this - the transcode session whose end is changed.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeHandleEdgeReached")

	XSTATUS stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XTIME current_time ={0,0};

	if(stat == X_OK)
		stat = TranscodeGetProgramHandles (this, &cat_handle, &prog_handle);

	if(stat == X_OK)
		stat = TDATE_GetCurrent (&current_time);

	if(stat == X_OK)
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME,current_time.time);

	if(stat == X_OK)/*Set the EOF reached*/
		this->is_transcoded = XTRUE;

	if(stat == X_OK)
		stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_POSITION_EOF,0);

	XDEBUG_HIGH_REPORT_2(0u,"session: %lu, stat:%d \n",this->session_id, stat);

	return stat;
}

/*----------------------------------------------------------------------------*\
  Transcode management functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PRVFUNC STATUS TranscodeStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* pHandle)
{
/*!<
  \Description: Start a transcoding.
  \Parameters:
		st_param - Input params to start transcode.
		pHandle - session handle to return.
  \Returns: PLAYER_STATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC("TranscodeStart")

	XSTATUS 			stat = X_OK;
	XSTATUS 			lock_stat = X_ERROR;
	TRANSCODE_SESSION *		pTranscodeSession = XNULL; /* the Transcode session object */
	XBOOL				is_new = XFALSE; /* whether this is a new Transcode or not */
    XBOOL isPVREnabled = XTRUE;
    XPVR_ENABLED_INFO enabledInfo;

	/* lock the transcode module data */
	if (stat == X_OK) {
		lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	XDEBUG_LOW_REPORT_1(0u,"Enter with UP unique id: %d\n",st_param->unique_id);

	*pHandle = (PLAYER_SESSION_HANDLE)TRANSCODE_HANDLE_ILLEGAL;

    if (stat == X_OK)
        stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);

    if (stat == X_OK && isPVREnabled == XFALSE
        &&     (enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL ||
     enabledInfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY))
        stat = XSTATUS_PVR_NOT_ENABLED;

	/* Check if transcode is disabled. */
    if ((Transcode_GetIsTranscodeDisabled() == XTRUE)
        || (Is_transcode_init == XFALSE))
    {
		stat = XSTATUS_PVR_NOT_ENABLED;
	}

	/* Allocate a new transcode session. */
    if (stat == X_OK)
    {
		stat = TranscodeAllocateNew (st_param, &pTranscodeSession, &is_new);
		if (stat == X_OK)
		{
			*pHandle = (PLAYER_SESSION_HANDLE)pTranscodeSession->session_id;
		}
		XDEBUG_LOW_REPORT_3(0u,"is_new: %d, session_id:%lu, stat: %d\n",is_new,*pHandle,stat);
	}


	/* If this is a new transcode configure and start it. */
    if ((stat == X_OK) && (is_new == XTRUE))
    {
			/* Set properties, setup/start xconnection */
			stat = TranscodeStartNew(pTranscodeSession);

			XDEBUG_LOW_REPORT_1(0u,"TranscodeStartNew : stat: %d\n",stat);

			if (stat != X_OK)
			{
            XDEBUG_LOW_REPORT_3(0u,"Transcoding start failed prog_id:%d, handle:%d, stat:%d \n",
                            pTranscodeSession->dest_prog_id,
                            *pHandle,
                            stat);

#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
            TranscodeHandleStartFailed(pTranscodeSession);
#else
				TranscodeFree(pTranscodeSession);/*Free session in error case*/
#endif
				*pHandle = (PLAYER_SESSION_HANDLE)TRANSCODE_HANDLE_ILLEGAL;
			}
			else
			{
            XDEBUG_LOW_REPORT_3(0u,"started transcoding prog_id:%d, handle:%d, stat:%d \n",
                pTranscodeSession->dest_prog_id,
                *pHandle,
                stat);
			}
		}
    else
    {
		/* If Transcode already exists return an error. */
        if (stat == X_OK)
        {
			stat = TRANSCODE_ERR_ALREADY_RUNNING;
		}
	}

	/* unlock the transcode module data */
    if (lock_stat == X_OK)
    {
        lock_stat = TranscodeUnlock ();

        if (stat == X_OK)
        {
			stat = lock_stat;
		}
	}

	XDEBUG_LOW_REPORT_1(0u,"ended with stat: %d \n", stat);

	return TranscodeConvertXstatusToPstatus(stat);
}


/*===========================================================================*/
PRVFUNC STATUS TranscodeStop ( _in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error)
{
/*!<
  \Description: Stop a transcoding.
  \Parameters:
		pHandle - session handle.
		stop_mode - stop mode
		stop_error - stop error
  \Returns: PLAYER_STATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC("TranscodeStop")

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	TRANSCODE_SESSION		*this = XNULL;	 /* transcode session object */

	/* Lock the transcode module data. */
	if (stat == X_OK) {
		lock_stat = TranscodeLock ();
		stat = lock_stat;
	}
	XDEBUG_LOW_REPORT_1(0u,"Enter with session handle %d\n",pHandle);

	/* Fetch the associated transcode session object. */
	if (stat == X_OK) {
		stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)pHandle, &this);
	}

	if (stat==X_OK){ /*Set the stop_mode and stop_error*/
		PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, 0);
		this->stop_mode = stop_mode;
		this->stop_error = stop_error;
		this->stop_reason = E_XREC_ERR_REASON_REQUESTED;
	}

	/* Issue the STOP message asynchronously. */
	if (stat == X_OK)
		stat = TranscodeHandleFSMInput (this, E_TRANSCODE_INP_STOP, XTRUE);


	/* Unlock the transcode module data. */
	if (lock_stat == X_OK) {
		lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	XDEBUG_LOW_REPORT_2(0u,"stopped transcoding handle:%d, stat:%d \n", pHandle, stat);

	return TranscodeConvertXstatusToPstatus(stat);
}

PRVFUNC XSTATUS  TranscodeSetCatalogProperties(TRANSCODE_SESSION * this)
{
	XSTATUS stat = X_OK;
	XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XCATHANDLE  pvr_cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
	XULONG		tc_profile_id = 0;
	XDURATION 	src_duration	= 0;
	XULONG		expected_size_kb = 0;

		stat = TranscodeGetProgramHandles(this,&cat_handle,&prog_handle);

	if(stat == X_OK)/*Get pvr catalog handle*/
		stat = PVR_GetCatalogHandle(&pvr_cat_handle);

	if(stat == X_OK)
		stat = XCATALOG_FindById (pvr_cat_handle,&src_prog_handle,this->src_prog_id);

	if(stat == X_OK)/*Get the transcode profile id from catalog*/
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_PROFILE_ID,&tc_profile_id);

	if(stat == X_OK)/*Get the source record duration*/
		stat = XCATALOG_GetPropNumber(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_DURATION_REAL,(XULONG*)&src_duration);

    /* source duration of a SFRB content can change anytime before rb chop and save based on recordings of next and
    previous events event after transcode has started hence alway conside the virtual boundaries set for estimating file size */
    if((stat ==X_OK) && (this->is_partial_transcoding== XTRUE))
    {
        src_duration = this->end_offset_in_ms - this->start_offset_in_ms;
    }

	if((stat == X_OK)&&(src_duration==0))
		stat = TRANSCODE_ERR_NO_CONTENT;
	if(stat == X_OK)/*Get the expected size of transcoded entry*/
		stat = XMW_GetExpectedTranscodeSize(tc_profile_id,src_duration,&expected_size_kb);

	if(stat == X_OK)/*Set the expected size of transcoded entry in catalog*/
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,expected_size_kb);

	if(stat == X_OK) /*Set the transcode status to TO_TRANSCODE*/
        stat = XCATALOG_SetPropNumber(cat_handle,
                                    prog_handle,
                                    E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,
                                    E_XTRANSCODE_BOOKING_STATUS_TO_TRANSCODE);

    return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeStartNew(_in_ TRANSCODE_SESSION *this)
/*!<
  \Description: Initiates transcode of a program(Set properties, setup/start xconnection).
  \Parameters:
        this - the transcode session which needs to start transcode.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("TranscodeStartNew")

    XSTATUS stat = X_OK;
    XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XDURATION   src_duration    = 0;
    XULONG      expected_size_kb = 0;

    stat = TranscodeSetCatalogProperties(this);

	if (stat == X_OK) /*Create the transcode job*/
	{
		stat = PSC_RCM_CreateTranscodeJob(this->dest_prog_id,&this->job_handle);
		XDEBUG_LOW_REPORT_3(0u,"prog_id: %d, job_handle: 0x%x, stat: %d\n",this->dest_prog_id,this->job_handle,stat);
	}

#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO

    /*if item is part of review buffer; join to RB before allocating actual transcode resources*/
    /*TODO:check the relevance of partial streaming field*/
    if((stat == X_OK) && (this->is_partial_transcoding))
    {
        stat = TranscodeJoinExistingRB(this);
    }
#endif

	if (stat == X_OK) /*Allocate resources for the job*/
	{
		stat =  TranscodeAllocateResources(this);
		XDEBUG_LOW_REPORT_1(0u,"TranscodeAllocateResources stat: %d\n",stat);
	}

	if (stat == X_OK) /*Start a new xconnection if resources are available*/
	{
		stat =	TranscodeStartXconn(this);

		XDEBUG_LOW_REPORT_1(0u,"TranscodeStartXconn stat: %d\n",stat);

		if(stat == X_OK)
		{
			/* Issue the START message asynchronously. */
			stat = TranscodeHandleFSMInput (this, E_TRANSCODE_INP_START,XTRUE);
		}
		else if(stat == TRANSCODE_ERR_ALREADY_CMPLTD)
		{
			/*Get the transcode duration*/
			stat = PVR_GetFileDuration(cat_handle,prog_handle,&src_duration);

			if(stat == X_OK)
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,src_duration);

			if(stat == X_OK)
				stat = TranscodeGetFileSize(cat_handle,prog_handle,&expected_size_kb);

			if(stat == X_OK) /*Update the file size to actual size*/
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,expected_size_kb);

			if(stat == X_OK)
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_XTRANSCODE_BOOKING_STATUS_ENDED);

			if(stat == X_OK)
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,E_XCONTENT_STATUS_ALL);

			if(stat == X_OK)
				stat = TRANSCODE_ERR_ALREADY_CMPLTD;
		}
	}
	else if((stat == PSC_RCM_ERR_NO_DECODER) || (stat == PSC_RCM_ERR_WAIT_DISK_RETRY))
	{
		/* Issue the SUSPEND message asynchronously if resource are unavailable. */
		stat = TranscodeHandleFSMInput (this, E_TRANSCODE_INP_SUSPEND, XTRUE);
	}

#ifdef XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
    /*below error occurs as part of RB join if RB is in stopping process*/
    else if(RB_ERR_CANT_SHARE == stat)
    {
        /*this means RB is already in stopping process; lets retry after sometime;
        no need for async post*/
        /*stat is overridden since we donot want cleanup to happen*/
        stat = TranscodeHandleFSMInput (this, E_TRANSCODE_INP_RB_WAIT_FOR_RETRY, XFALSE );
    }
#else
    if (stat != X_OK)
    {
        /* Release the xconnection if the start failed. */
        if (this->xcon != XCONNECTION_INVALID)
        {
            PANEL_TranscodeStop (this->xcon, this->stop_mode);
            PANEL_AllowRelease (this->xcon);
        }

        /* Destroy the job  if the start failed. */
        if (this->job_handle != PSC_RCM_JOB_HANDLE_ILLEGAL)
        {
            PSC_RCM_DestroyJob(this->job_handle);
        }
    }

#endif
	XDEBUG_LOW_REPORT_1(0u,"stat:%d \n",stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeAllocateResources(_in_ TRANSCODE_SESSION *this)
/*!<
  \Description: Allocates resources for transcode job.
  \Parameters:
		this		- Transcode Session for which needs to start.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeAllocateResources")

	XSTATUS     stat			= X_OK;
	XQUOTA_PART_HANDLE part_handle = XQUOTA_PART_ILLEGAL;
	XCATHANDLE	cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XCATHANDLE  pvr_cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL  is_quota_reserved = XFALSE;
	XULONG		expected_size_kb = 0;
	XULONG		source_tot_size_kb = 0;

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	 XDEVMAN_LOGICAL_DEVICE_HANDLE	   logical_device_handle = XDEVMAN_ILLEGAL_HANDLE;

	#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
		  XUCHAR	 DiskLabel[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN]="";
		  XDATA      device_data;
	#else
		  XUCHAR	 DiskLabel[XTV_DISK_LABEL_LENGTH]="";
		  XDEVMAN_LOGICAL_DEVICE_INFO 		logical_device_info;
	#endif

#endif

	if(stat == X_OK)
		stat = TranscodeGetProgramHandles(this,&cat_handle,&prog_handle);

	if(stat == X_OK)/*Get is quota already reserved*/
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_QUOTA_RESERVED,&is_quota_reserved);

	if(stat == X_OK) /*Allocate resources for the job*/
	{
		stat = PSC_RCM_AssignTranscodeResources(this->job_handle,&this->conn_id,&part_handle);
		XDEBUG_LOW_REPORT_4(0u,"PSC_RCM_AssignTranscodeResources, job_handle: 0x%x, conn_id: %d, part_handle: 0x%x, stat: %d\n",
																this->job_handle, this->conn_id, part_handle, stat);
	}
      /* save disk label in catalog*/
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK

    if ((stat == X_OK) && (part_handle != XQUOTA_PART_ILLEGAL)) {
      stat = XQUOTA_GetPartDeviceHandle (part_handle, &logical_device_handle);

      if (stat == X_OK) {
	  #ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
			device_data.data = DiskLabel;
			device_data.length = XDEVMAN_MAX_UNIQUE_DISK_ID_LEN;

			stat = XDEVMAN_GetLogicalDeviceProp(logical_device_handle,XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,&device_data);

			if (stat == X_OK)
				stat = CATALOG_SetPropStringInternal (cat_handle,prog_handle, E_XCATALOG_PROP_UNIQUE_DISK_ID,
	                                        DiskLabel, XTRUE);

			 XDEBUG_LOW_REPORT_2(0u,"After AssignDisk: label = %s, part_handle = %ld",DiskLabel, part_handle);
	 #else
	        stat = XDEVMAN_GetDeviceInfo(logical_device_handle,  &logical_device_info);

	        stat = CATALOG_SetPropStringInternal (cat_handle,prog_handle, E_XCATALOG_PROP_DISK_LABEL,
	                                              logical_device_info.deviceSpec.diskInfo.diskLabel, XTRUE);

	      	XDEBUG_LOW_REPORT_2(0u,"After AssignDisk: label = %s, part_handle = %ld",logical_device_info.deviceSpec.diskInfo.diskLabel, part_handle);
	 #endif
      }
    }
#endif
	if ((stat == X_OK) && (!is_quota_reserved))
	{
		if(stat == X_OK)/*Get the expected size of transcoded entry*/
			stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,&expected_size_kb);

		if(stat == X_OK)/*Get pvr catalog handle*/
			stat = PVR_GetCatalogHandle(&pvr_cat_handle);

		if(stat == X_OK)
			stat = XCATALOG_FindById (pvr_cat_handle,&src_prog_handle,this->src_prog_id);

		if(stat == X_OK)/*Get the source total size*/
			stat = XCATALOG_GetPropNumber(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_TOTAL_TRANSCODE_SIZE_KB,&source_tot_size_kb);

		if(stat == X_OK)/*Add the transcode entry size to the source total size*/
		{
			source_tot_size_kb = source_tot_size_kb + expected_size_kb;
			stat = XCATALOG_SetPropNumber(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_TOTAL_TRANSCODE_SIZE_KB,source_tot_size_kb);
		}
	}
	else if(stat == PSC_RCM_ERR_WAIT_DISK_RETRY)
	{
	    /*Update the reason*/
		this->suspend_reason = E_XREC_ERR_REASON_NO_DISK;
	}
	else if(stat == PSC_RCM_ERR_NO_DECODER)
	{
		/*Update the reason*/
		this->suspend_reason = E_XREC_ERR_REASON_NO_DECODER;
	}

	XDEBUG_LOW_REPORT_1(0u,"stat:%d \n",stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeStartXconn(_in_ TRANSCODE_SESSION *this)
/*!<
  \Description:  setup and start xconnection .
  \Parameters:
		this	- transcode session, which  needs to start.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeStartXconn")

	XSTATUS     stat			= X_OK;
	XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XUCHAR		full_path_name [XFILE_FULL_PATH_NAME_MAX_LEN] = "";
	CONTEXT 	tc_context;
	XSTATUS 	lock_stat = X_ERROR;
#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XDEVMAN_LOGICAL_DEVICE_HANDLE	hLDevice = XDEVMAN_ILLEGAL_HANDLE;
#endif
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;

	if(stat == X_OK)
		stat = TranscodeGetProgramHandles(this,&cat_handle,&prog_handle);

	if(stat == X_OK)/*Create the destination file name*/
		stat = CATALOG_ConvertProgramIdToFileName(this->dest_prog_id,full_path_name);

	if(stat == X_OK)/*Set the destination file name in catalog*/
		stat = XCATALOG_SetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,full_path_name);

	if(stat == X_OK)/*Get the destination full file path from catalog*/
	{
		stat = XPVR_GetFileNameProperty(cat_handle,prog_handle,full_path_name);
		XDEBUG_LOW_REPORT_1(0u,"Transcode destination file name %s", full_path_name);
	}

	if(stat == X_OK)/*Get the context using ID*/
	{
		/* Unlock the transcode module data. */
    	if (stat == X_OK) {
    		lock_stat = TranscodeUnlock ();
    	    stat = lock_stat;
    	}
		stat = (XSTATUS)APIGetContext(this->context_id,CONTEXT_TYPE_PLAYER,&tc_context);
		XDEBUG_LOW_REPORT_1(0u,"APIGetContext, stat: %d\n",stat);
		/* Lock the transcode module data. */
        if (lock_stat == X_OK) {
            lock_stat = TranscodeLock ();
            if (stat == X_OK) {
    			stat = lock_stat;
    		}
        }
	}

	if(stat == X_OK)/*Set destination full file path in context */
		strncpy((char*)tc_context.player_context.param.transcode.dest_folder_name,(char*)full_path_name,XFILE_FULL_PATH_NAME_MAX_LEN);

	if(stat == X_OK)/*Update the context back*/
	{
		/* Unlock the transcode module data. */
    	if (stat == X_OK) {
    		lock_stat = TranscodeUnlock ();
    	    stat = lock_stat;
    	}
		stat = (XSTATUS)APIUpdateContext(this->context_id,&tc_context,CONTEXT_TYPE_PLAYER);
		XDEBUG_LOW_REPORT_1(0u,"APIUpdateContext, stat: %d\n",stat);
		/* Lock the transcode module data. */
        if (lock_stat == X_OK) {
            lock_stat = TranscodeLock ();
            if (stat == X_OK) {
    			stat = lock_stat;
    		}
        }
	}

	if (stat == X_OK)
	{
	/* TBD - to change to appropriate one while supporting more than one internal PVRable drives */
#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK

		stat = XINIT_GetPVRLogicalDeviceHandle(&hLDevice); /*Get PVR device handle*/
		XDEBUG_HIGH_REPORT_1(0u,"Device Handle %d ",hLDevice);

		if(hLDevice == XDEVMAN_ILLEGAL_HANDLE)
		{
			XDEBUG_WARNING_0 (0u,"Got illegal device handle ");
			XDEBUG_ASSERT_ZERO("hLDevice == XDEVMAN_ILLEGAL_HANDLE");
			stat = X_ERROR;
		}

		if(stat == X_OK)
			stat = XDEVMAN_GetDeviceInfo(hLDevice,&devInfo);
#else
		strncpy((char*)devInfo.deviceSpec.diskInfo.driveLetter,(char*)full_path_name, DRIVE_LETTER_PREFIX_LEN - 1);
		devInfo.deviceSpec.diskInfo.driveLetter[DRIVE_LETTER_PREFIX_LEN - 1] = '\0';
#endif

		if(stat == X_OK)/*Find drive handle*/
			stat = PANEL_FindDriveHandle((XUCHAR *)devInfo.deviceSpec.diskInfo.driveLetter, &(this->drive_handle));

		if (stat == X_OK)/*Request deviceman to change the power request to ON*/
			stat = PANEL_PowerDeviceON(E_XPVR_DRIVE_USER_PLAY,this->drive_handle);
	}

	if(stat == X_OK) /*start the xcon*/
		stat = TranscodeConfigNRunXconn(this);

	XDEBUG_LOW_REPORT_1(0u,"stat:%d \n",stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeConfigNRunXconn(_in_ TRANSCODE_SESSION *this)
/*!<
  \Description:  start the xconnection .
  \Parameters:
		this	- transcode session, which  needs to start.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeConfigNRunXconn")

	XSTATUS     stat			= X_OK;
	XCATHANDLE  pvr_cat_handle = XCATHANDLE_ILLEGAL;
	XLOCATOR 	dest;
	XLOCATOR 	src;
	XCDATA		xcdata_src;
	XUCHAR		full_path_name [XFILE_FULL_PATH_NAME_MAX_LEN] = "";
	XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
	XDURATION 	src_duration	= 0;
	XCONN_EXT_INFO ext_info;
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
    XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE dest_prog_handle = XPROGHANDLE_ILLEGAL;
    CONTEXT tc_context;
#endif


	if(stat == X_OK)/*Get pvr catalog handle*/
		stat = PVR_GetCatalogHandle(&pvr_cat_handle);

	if(stat == X_OK)
		stat = XCATALOG_FindById (pvr_cat_handle,&src_prog_handle,this->src_prog_id);

	if(stat == X_OK)/*Get resume position*/
		stat = Transcode_GetResumePosition((TRANSCODE_HANDLE)this->session_id,&ext_info);

	if(stat == X_OK)/*Get the source record duration*/
		stat = XCATALOG_GetPropNumber(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_DURATION_REAL,(XULONG*)&src_duration);

	XDEBUG_HIGH_REPORT_2(0u,"Source FileDuration, duration:%u, stat:%d \n",src_duration, stat);

	//Check whether resume position is wih in threshhold of source duration
	if ((stat == X_OK) && (((ext_info.INFO.transcode.position + (XTVSER_CONFIG_TRANSCODE_EOF_THRESHHOLD_IN_SEC * 1000)) > (XULONG)src_duration)))
		stat = TRANSCODE_ERR_ALREADY_CMPLTD;


	if(stat == X_OK)/*Get the source full file path from catalog*/
		stat = XPVR_GetFileNameProperty(pvr_cat_handle,src_prog_handle,full_path_name);

	if (stat == X_OK)
	{
		/* Prepare the source locator from the file name. */
		xcdata_src.data   = full_path_name;
		xcdata_src.length = strlen((char *)(full_path_name));
		XDEBUG_LOW_REPORT_1(0u,"Transcode source file name %s", full_path_name);

		/* Create the source locator based on the file name. */
		XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_MakeFile. file_name_length:%u, file_name:%s, file_open_type:%u",
			xcdata_src.length, xcdata_src.data, XFILE_OPEN_MODE_LINEAR_APPEND);

		stat = XMW_LOCATOR_MakeFile (XCDATA_MakeConst(&xcdata_src), XFILE_OPEN_MODE_LINEAR_APPEND, &src);
	}

#if defined(XTVSER_FEATURE_MEDIA_GATEWAY_SERVER) || defined(XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO)
    /* Below piece of code is added to handle resume transcode case if incase MDI files are not proper, so if transcode duration is zero instead
        starting in resume mode deleting partially transcoded content and starting as a fresh transcoding */
    /* Below peice of code also handles the transcode restrat in case of RB event transcode; so that if the chop and save
    has happened on RB event; delete the alreasy transcoded content and start afresh.*/
    if(ext_info.INFO.transcode.position == 0)
    {
        XDEBUG_HIGH_REPORT_0(0u,"Run transcode : restart or resume:position retrieved as 0");

        stat = (XSTATUS)APIGetContext(this->context_id, CONTEXT_TYPE_PLAYER, &tc_context);

         /*We will be deleting the partially transcoded content and setting the duration to 0 so that the DRM treats
        it as a fresh transcoding.*/

        if(stat == X_OK)
            stat = PANEL_DeleteFile((XCHAR*)tc_context.player_context.param.transcode.dest_folder_name);

        if(stat == X_OK)
            stat = TranscodeGetProgramHandles(this,&cat_handle, &dest_prog_handle);

        /*reset the transcode duration to 0; to mark a fresh beginnning*/
        if(stat == X_OK)
            stat = XCATALOG_SetPropNumber(cat_handle,dest_prog_handle,E_XCATALOG_PROP_DURATION_REAL,0);
    }
#endif

	if(stat == X_OK)
		stat = XMW_LOCATOR_MakeContext(this->context_id,&dest);

	/* Configure and run the Transcode. */
	if (stat == X_OK)
	{
		stat = PANEL_TranscodeConfigure (this->conn_id,&src,&dest,&(this->xcon),this->is_partial_transcoding,
			                                                 this->start_offset_in_ms,this->end_offset_in_ms);
		XDEBUG_LOW_REPORT_1(0u,"PANEL_TranscodeConfigure, stat: %d\n",stat);
	}

	if(stat==XSTATUS_ASYNCHRONOUS)
	{
		/* Do not overrite stat variable */
		Transcode_ConfigureTimeoutAlarmStart (this->dest_prog_id);
	}

	if((stat == X_OK) || (stat == XSTATUS_ASYNCHRONOUS))
	{
#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
        if(this->is_partial_transcoding==XTRUE)
        {
            RbSetPlayParams( this->rb_handle, this->xcon, (XULONG)this);
        }
#endif
		stat = PANEL_AllowRun (this->xcon);
	}

	XDEBUG_LOW_REPORT_1(0u,"stat:%d \n",stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeRetry(_in_  XPROGRAM_ID prog_id)
/*!<
  \Description: Retries the resource allocation.
  \Parameters:
		\- prog_id	 - program id to retry
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeRetry")

	XSTATUS		stat = X_OK;
	TRANSCODE_SESSION *this = XNULL;   /* Transcode program object */
	XRECORD_REASON prevReason = E_XREC_ERR_REASON_UNKNOWN;

#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
    XBOOL is_review_buffer_item = XFALSE;
#endif

	/* locate object according to program id */
    if (stat == X_OK)
    {
        stat = TranscodeFindThisByProgram (prog_id, &this);
	}

	/* Check if user not requested to stop*/
	if ((stat == X_OK) && ( this->stop_reason != E_XREC_ERR_REASON_REQUESTED))
	{
		prevReason = this->suspend_reason;

#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO

        stat = TranscodeGetReviewBufferItemParamters(this->src_prog_id, &is_review_buffer_item, NULL, NULL);

        if(is_review_buffer_item)
        {
            /*transcoding of RB event*/
            this->is_partial_transcoding = XTRUE;

            stat = TranscodeJoinExistingRB(this);
        }
        else if(stat == X_OK)
        {
            /*After retry of joining to RB, item is no longer a part of RB; reset the session params*/
            this->is_partial_transcoding = XFALSE;
            this->start_offset_in_ms = XDURATION_NULL;
            this->end_offset_in_ms = XDURATION_NULL;
        }
#endif

		/*Retry to allocate resources for the session*/
		if (stat == X_OK)
			stat =  TranscodeAllocateResources(this);

		if (stat == X_OK)
		{
			/*Start xconnection if resources are available*/
			stat =	TranscodeStartXconn(this);

			if(stat == X_OK)
			{
				/* Issue the START message asynchronously. */
				this->suspend_reason = E_XREC_ERR_REASON_UNKNOWN;
				this->recovery_reason = TRNSCD_RECOVER_REASON_NULL;
				stat = TranscodeHandleFSMInput (this, E_TRANSCODE_INP_START,XTRUE);
			}
			else if(stat == TRANSCODE_ERR_ALREADY_CMPLTD)/*Simulate EOF*/
			{
				this->is_transcoded = XTRUE;
				stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_POSITION_EOF,0);
			}
		}
		else if(stat == PSC_RCM_ERR_NO_DISK)
		{
			stat = (XSTATUS)PLAYER_Notify((PLAYER_SESSION_HANDLE)this->session_id,this->unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_FATAL,RecordToPlayerReason(E_XREC_ERR_REASON_NO_DISK));

		}
		else if((stat == PSC_RCM_ERR_NO_DECODER) || (stat == PSC_RCM_ERR_WAIT_DISK_RETRY))
		{
			if(prevReason != this->suspend_reason)
				stat = TranscodeHandleFSMInput (this, E_TRANSCODE_INP_SUSPEND,XTRUE);
		}

#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
        /*below error occurs as part of RB join if RB is in stopping process*/
        else if(RB_ERR_CANT_SHARE == stat)
        {
            /*this means RB is already in stopping process; lets retry after sometime;
            no need for async post*/
            /*not putting the finite number of retries; should never occur that we are unable to join to RB
            forever*/
            /*stat is overridden*/
            stat = TranscodeHandleFSMInput (this, E_TRANSCODE_INP_RB_WAIT_FOR_RETRY, XFALSE );
        }
#endif
	}

	XDEBUG_LOW_REPORT_2(0u,"prog_id:%d, stat:%d \n", prog_id, stat);

	return stat;
}

/*----------------------------------------------------------------------------*\
  General functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeSetEventFailed(_in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Sets a transcode event failed.
  \Parameters:
		prog_handle  - program handle of transcode event.
  \Returns: XSTATUS_OK if ok, other if error.
/*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeSetEventFailed")

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XUCHAR		full_path_name [XFILE_FULL_PATH_NAME_MAX_LEN] = "";
	XCATHANDLE  pvr_cat_handle = XCATHANDLE_ILLEGAL;
	XBOOL  is_quota_reserved = XFALSE;
	XULONG		expected_size_kb = 0;
	XULONG		source_tot_size_kb = 0;
	XPROGRAM_ID	src_prog_id   = XPROGRAM_ID_ILLEGAL;
	XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;

	if (stat == X_OK)
		stat = TranscodeGetCatalogHandle(&cat_handle);

	if(stat == X_OK)/*Set the transcode failed*/
	{
		stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_FAILED,XTRUE);
	}

	if(stat == X_OK)
	{
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,E_XCONTENT_STATUS_NO_CONTENT);
	}

	if(stat == X_OK)/*Set the transcode status to ENDED*/
	{
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS,E_XTRANSCODE_BOOKING_STATUS_ENDED);
	}

	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME, full_path_name);
	}

	if ((stat == X_OK) && (full_path_name[0] != '\0'))
	{
		stat = XPVR_GetFileNameProperty(cat_handle,prog_handle,full_path_name);

		if (stat == X_OK)/*delete the file*/
			PANEL_DeleteFile((XCHAR*)full_path_name);

		if (stat == X_OK)
			stat = XCATALOG_SetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,(XUCHAR*)"");

		if(stat == X_OK)/*Get is quota already reserved*/
			stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_QUOTA_RESERVED,&is_quota_reserved);

		if ((stat == X_OK) && (is_quota_reserved))
		{
			if(stat == X_OK)/*Get the expected size of transcoded entry*/
				stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,&expected_size_kb);

			if(stat == X_OK)/*Get the source program id*/
				stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_SOURCE_PROG_ID,&src_prog_id);

			if(stat == X_OK)/*Get pvr catalog handle*/
				stat = PVR_GetCatalogHandle(&pvr_cat_handle);

			if(stat == X_OK)
				stat = XCATALOG_FindById (pvr_cat_handle,&src_prog_handle,src_prog_id);

			if(stat == X_OK)/*Get the source total size*/
				stat = XCATALOG_GetPropNumber(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_TOTAL_TRANSCODE_SIZE_KB,&source_tot_size_kb);

			if(stat == X_OK)/*Delete the transcode entry size to the source total size*/
			{
				source_tot_size_kb = source_tot_size_kb - expected_size_kb;
				stat = XCATALOG_SetPropNumber(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_TOTAL_TRANSCODE_SIZE_KB,source_tot_size_kb);
			}

			if(stat == X_OK)
				stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_QUOTA_RESERVED,XFALSE);

			if(stat == X_OK)
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,0);

			if(stat == X_OK)
				stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_SIZE_KB,0);
		}
	}

	XDEBUG_LOW_REPORT_2(0u,"prog_handle:%d, stat:%d \n", prog_handle, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeGetFileSize(_in_ XCATHANDLE  cat_handle, _in_ XPROGHANDLE prog_handle, _out_ XULONG *file_size)
/*!<
  \Description: Get the transcode fiel size
  \Parameters:
	  \- cat_handle : catalog handle
	  \- prog_handle : program handle
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeGetFileSize")

	XSTATUS stat = X_OK;
	XUCHAR		full_path_name [XFILE_FULL_PATH_NAME_MAX_LEN] = "";
	XUCHAR		str_file_path [XFILE_FULL_PATH_NAME_MAX_LEN + 13] = "";
	XTVFSFileStatus fileInfo;
	XLONG  high;

	if(stat == X_OK)
		stat = XPVR_GetFileNameProperty(cat_handle,prog_handle,full_path_name);

	if(stat == X_OK)
	{
		sprintf((char*)str_file_path,"%s\\stream.str",(char*)full_path_name);
		stat = XTVFS_stat((char*)str_file_path,&fileInfo);
	}

	if(stat == X_OK) /*Update the file size to actual size*/
	{
		XI64ShiftR(&(fileInfo.st_size), &(fileInfo.st_size), 10); /* for size in kilobytes */
		XI64GetLong(&(fileInfo.st_size),&high,file_size);
	}

	XDEBUG_HIGH_REPORT_1(0u,"stat:%d \n",stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeTimerCallback (struct _ALARM_REL *pTimer)
/*!<
  \Description: Alarm's callback, done from the alarm's context
  \Parameters:
      \- pTimer : the alarm descriptor (see alarm.h)
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeTimerCallback")

	XSTATUS stat = X_OK;
    XMSG msg;

	setMsgType(&msg, E_TRANSCODE_MSG_TYPE_TIMER);
	setMsgProgId(&msg, (XPROGRAM_ID)pTimer->userdata);

	stat = TranscodeSendMessage(&msg);

	XDEBUG_HIGH_REPORT_1(0u,"stat:%d \n",stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeSetUpdateTimer(_in_ XPROGRAM_ID prog_id)
/*!<
  \Description: Set Alarm for updating transcoding progress
  \Parameters: prog_id : Transcode prog id
  \Returns: X_OK
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("TranscodeSetUpdateTimer")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    TRANSCODE_SESSION *this = XNULL;   /* Transcode program object */

    /* lock the transcode module data */
    if (stat == X_OK)
    {
        lock_stat = TranscodeLock ();
        stat = lock_stat;
    }

    /* locate object according to program id */
    if (stat == X_OK)
    {
        stat = TranscodeFindThisByProgram (prog_id, &this);
    }

    this->progress_update_timer.milli = TRANSCODE_UPDATE_PROGRESS_TIMEOUT;
    this->progress_update_timer.repeat = XFALSE;
    this->progress_update_timer.timer_proc = TranscodeUpdateProgressTimerCallback;
    this->progress_update_timer.userdata = (void*)(this->dest_prog_id);
    stat = ALARM_SetREL(&this->progress_update_timer);

    /* unlock the transcode module data */
    if (lock_stat == X_OK)
    {
        lock_stat = TranscodeUnlock ();
        if (stat == X_OK)
        {
        stat = lock_stat;
        }
    }

    XDEBUG_LOW_REPORT_1 (0u, "Transcode Progress Update timer is configured stat:%d", stat);

    return stat;
}


/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS TranscodeUpdateSrcSessionCount(_in_ XPROGRAM_ID prog_id,
																	_in_ XBOOL is_increase)
/*!<
  \Description: Updates the active transcode session count of source program.
  \Parameters:
		\- prog_id	 -	source program id
		\- is_increase  -   increase/decrease
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeUpdateSrcSessionCount")

	XSTATUS stat = X_OK;
	XCATHANDLE	pvr_cat_handle = XCATHANDLE_ILLEGAL;
	XULONG		session_count = 0;
	XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;

	if(stat == X_OK)/*Get pvr catalog handle*/
		stat = PVR_GetCatalogHandle(&pvr_cat_handle);

	if(stat == X_OK)
		stat = XCATALOG_FindById (pvr_cat_handle,&src_prog_handle,prog_id);

	if(stat == X_OK)/*Get the source session count*/
		stat = XCATALOG_GetPropNumber(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_ACTIVE_TRANSCODE_SESSIONS_COUNT,&session_count);

	if(stat == X_OK)/*Update the source session count*/
	{
		if(is_increase)
		session_count = session_count + 1;
		else
		session_count = session_count - 1;

		stat = XCATALOG_SetPropNumber(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_ACTIVE_TRANSCODE_SESSIONS_COUNT,session_count);
	}

	XDEBUG_LOW_REPORT_1(0u,"stat:%d \n",stat);

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeGetCatalogHandle(_out_ XCATHANDLE *pCat_handle)
/*!<
  \Description: Returns the catalog handle to be used by the transcode module functions.
  \Parameters:
		pCat_handle - the catalog handle.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeGetCatalogHandle")

	XSTATUS	stat = X_OK;

	stat = CATALOG_GetTranscodeHandle(pCat_handle);

	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC	XSTATUS TranscodeGetProgramHandles(_in_ TRANSCODE_SESSION *this,
									  _out_ XCATHANDLE  *pCat_handle,
									  _out_ XPROGHANDLE *pProg_handle)
/*!<
  \Description: Retrieves catalog and program handles for the session.
  \Parameters:
		\- this			- the session
		\- pCat_handle	- the associated catalog handle
		\- pProg_handle - the associated program handle
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeGetProgramHandles")

	XSTATUS stat = X_OK;

	if ( this->dest_prog_id != XPROGRAM_ID_ILLEGAL ) {
		/* Get the catalog handle */
		stat = TranscodeGetCatalogHandle (pCat_handle);

		if (stat == X_OK)
			/* Get a handle to the program associated with the session */
	        stat = XCATALOG_FindById (*pCat_handle, pProg_handle, this->dest_prog_id);
    }
	else
		stat = TRANSCODE_ERR_PARAM_ERROR;

	XDEBUG_HIGH_REPORT_1(0u,"stat:%d \n",stat);

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeFindThisBySessionId(_in_ TRANSCODE_SESSION_ID session_id,
										_out_ TRANSCODE_SESSION **ppTranscode_session)
/*!<
  \Description: Returns the maching transcode session with given session id.
  \Parameters:
	  \- session_id   -  session id to match
	  \- ppTranscode_session  - matching transcode session
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeFindThisBySessionId")

	XSTATUS			stat = X_OK;
	XBOOL is_found = XFALSE;  /* whether object was found */
	int				i = 0;

	if(session_id == TRANSCODE_SESSION_ID_ILLEGAL) {
		*ppTranscode_session = XNULL;
		stat = TRANSCODE_ERR_NOT_FOUND;
	}

	/* Search for the transcode object. */
	if (stat == X_OK) {
  		for (i = 0; i < TRANSCODE_MAX_HANDLES_NUM; i++) {
			if (TranscodeSessions[i].session_id == session_id) {
				*ppTranscode_session = &(TranscodeSessions[i]);
				is_found = XTRUE;
				break;
			}
		}
	}

	/* If not found - set return object to null and return error. */
	if ((stat == X_OK) && (is_found == XFALSE)) {
		*ppTranscode_session = XNULL;
		stat = TRANSCODE_ERR_NOT_FOUND;
	}

	XDEBUG_HIGH_REPORT_1(0u,"stat:%d \n",stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeFindThisByProgram(_in_ XPROGRAM_ID prog_id,
										_out_ TRANSCODE_SESSION **ppTranscode_session)
/*!<
  \Description: Returns the maching transcode session with given program id.
  \Parameters:
	  \- prog_id   -   program id to match
	  \- ppTranscode_session  - matching transcode session
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeFindThisByProgram")

	XSTATUS			stat = X_OK;
	XBOOL is_found = XFALSE;  /* whether object was found */
	int				i = 0;

    if(prog_id == XPROGRAM_ID_ILLEGAL)
    {
		*ppTranscode_session = XNULL;
		stat = TRANSCODE_ERR_NOT_FOUND;
	}

	/* Search for the transcode object. */
    if (stat == X_OK)
    {
        for (i = 0; i < TRANSCODE_MAX_HANDLES_NUM; i++)
        {
            if (TranscodeSessions[i].dest_prog_id == prog_id)
            {
				*ppTranscode_session = &(TranscodeSessions[i]);
				is_found = XTRUE;
				break;
			}
		}
	}

	/* If not found - set return object to null and return error. */
    if ((stat == X_OK) && (is_found == XFALSE))
    {
		*ppTranscode_session = XNULL;
		stat = TRANSCODE_ERR_NOT_FOUND;
	}

	XDEBUG_HIGH_REPORT_1(0u,"stat:%d \n",stat);

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC E_TRANSCODE_MSG_TYPE getMsgType(XMSG *pMsg) {
/*!<
  \Description: Extracts the message type from a message.
  \Parameters:
		pMsg - the message.
  \Returns:the Transcode message type from the message.
\*----------------------------------------------------------------------------*/
	return (E_TRANSCODE_MSG_TYPE) pMsg->TRANSCODE_MSG_TYPE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgType(XMSG *pMsg, E_TRANSCODE_MSG_TYPE type) {
/*!<
  \Description: Sets the message type of a message.
  \Parameters:
		pMsg - the message to be sent.
		type - the message type
  \Returns: none.
\*----------------------------------------------------------------------------*/
	pMsg->TRANSCODE_MSG_TYPE = type;
}

/*----------------------------------------------------------------------------*/
PRVFUNC TRANSCODE_SESSION_ID getMsgSessionId(XMSG *pMsg) {
/*!<
  \Description: Extracts the session Id from a message.
  \Parameters:
		pMsg - the message.
  \Returns: the session id.
\*----------------------------------------------------------------------------*/
	return (TRANSCODE_SESSION_ID) pMsg->TRANSCODE_MSG_SESSION_ID;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgSessionId(XMSG *pMsg, TRANSCODE_SESSION_ID session_id) {
/*!<
  \Description: Sets the session Id of a message.
  \Parameters:
		pMsg - the message to be sent.
		session_id - the session id.
  \Returns: none.
\*----------------------------------------------------------------------------*/
	pMsg->TRANSCODE_MSG_SESSION_ID = session_id;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XPROGRAM_ID getMsgProgId(XMSG *pMsg) {
/*!<
  \Description: Extracts the program Id from a message.
  \Parameters:
		pMsg - the message.
  \Returns: the program id.
\*----------------------------------------------------------------------------*/
	return (XPROGRAM_ID) pMsg->TRANSCODE_MSG_PROG_ID;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgProgId(XMSG *pMsg, XPROGRAM_ID prog_id) {
/*!<
  \Description: Sets the program Id of a message.
  \Parameters:
		pMsg - the message to be sent.
		program_id - the program id.
  \Returns: none.
\*----------------------------------------------------------------------------*/
	pMsg->TRANSCODE_MSG_PROG_ID = prog_id;
}

/*----------------------------------------------------------------------------*/
PRVFUNC E_TRANSCODE_INPUT getMsgFsmInput(XMSG *pMsg) {
/*!<
  \Description: Extracts the fsm input from a  message.
  \Parameters:
		pMsg - the message.
  \Returns: the fsm input from the message.
\*----------------------------------------------------------------------------*/
	return (E_TRANSCODE_INPUT) pMsg->TRANSCODE_MSG_FSM_INPUT;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgFsmInput(XMSG *pMsg, E_TRANSCODE_INPUT fsm_input) {
/*!<
  \Description: Sets the fsm input of a message.
  \Parameters:
		pMsg - the message to be sent
		fsm_input - the transcode fsm input
  \Returns: noner.
\*----------------------------------------------------------------------------*/
	pMsg->TRANSCODE_MSG_FSM_INPUT = fsm_input;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeSendMessage(_in_  XMSG *pMsg)
/*!<
  \Description: Sends an internal message to the transcode module.
  \Parameters:
		pMsg - the message to be sent.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeSendMessage")

	XSTATUS	stat = X_OK;

	/* Add general fields used for all the messages of the transcode module. */
	pMsg -> XCLASS = PSC_MSG_CLASS;

	/* send the message */
	if (stat == X_OK) {
		stat = XTV_SendMessage (pMsg);
	}

	XDEBUG_HIGH_REPORT_1(0u,"stat:%d \n",stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeLock(void)
/*!<
  \Description: Locks the transcode module internal data, using the catalog lock.
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeLock")

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = TranscodeGetCatalogHandle (&cat_handle);
	}
	if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"TranscodeLock");
	}

	XDEBUG_ASSERT (stat == X_OK);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeUnlock(void)
/*!<
  \Description: Unlocks the transcode module internal data, using the catalog lock, to avoid dead-locks
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeUnlock")

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = TranscodeGetCatalogHandle (&cat_handle);
	}
	/* Unlock the module data. */
	if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"TranscodeUnlock");
	}

	XDEBUG_ASSERT (stat == X_OK);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC PLAYER_ERROR_REASON RecordToPlayerReason(XRECORD_REASON rReason)
/*!<
  \Description: Converts record reason to player reason
  \Parameters:
 		 rReason - Record reason.
  \Returns: PLAYER_ERROR_REASON.
\*----------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC("RecordToPlayerReason")

	PLAYER_ERROR_REASON pReason = PLAYER_ERROR_REASON_UNKNOWN;

	switch(rReason)
	{
		case E_XREC_ERR_REASON_REQUESTED:
								    pReason = PLAYER_ERROR_REASON_USER_REQUESTED;
								    break;
		case E_XREC_ERR_REASON_MW_SHUTDOWN:
									pReason = PLAYER_ERROR_REASON_MW_SHUTDOWN;
									break;
		case E_XREC_ERR_REASON_NO_DECODER:
									pReason = PLAYER_ERROR_REASON_DECODER_UNAVAILABLE;
									break;
        case E_XREC_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE:
                                    pReason = PLAYER_ERROR_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE;
                                    break;
		case E_XREC_ERR_REASON_NO_DISK:
									pReason = PLAYER_ERROR_REASON_NO_DISK_SPACE;
									break;
		case E_XREC_ERR_REASON_OK:
									pReason = PLAYER_ERROR_REASON_OK;
									break;
		default:
								    pReason = PLAYER_ERROR_REASON_UNKNOWN;
	}

	XDEBUG_LOW_REPORT_2(0u,"rReason:%d, pReason:%d \n",rReason,pReason);

	return pReason;

}

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS TranscodeConvertXstatusToPstatus(XSTATUS Xstat)
/*!<
  \Description: Converts XSTATUS to STATUS
  \Parameters:
		 Xstat -XTV status.
  \Returns: STATUS.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeConvertXstatusToPstatus")

	STATUS Pstat = PLAYER_STATUS_OK;

	switch(Xstat)
	{
		case XSTATUS_OK:
						 Pstat = PLAYER_STATUS_OK;
						 break;
		case TRANSCODE_ERR_ALREADY_RUNNING:
						 Pstat = PLAYER_ERROR_ENTRY_EXISTS_ALREADY;
						 break;
		case XSTATUS_PVR_NOT_ENABLED:
						 Pstat = PLAYER_ERROR_NOT_INITIALIZED;
						 break;
		case PSC_RCM_ERR_NO_DISK:
						 Pstat = PLUGIN_TRANSCD_ERROR_DISK_UNAVAILABLE;
						 break;
		case TRANSCODE_ERR_NOT_FOUND:
						 Pstat = PLAYER_ERROR_PROG_NOT_FOUND;
						 break;
		case TRANSCODE_ERR_PARAM_ERROR:
						 Pstat = PLAYER_ERROR_BADPARAM;
						 break;
		case TRANSCODE_ERR_NO_CONTENT:
						 Pstat = PLAYER_ERROR_NO_CONTENT;
						 break;
		case TRANSCODE_ERR_ALREADY_CMPLTD:
						  Pstat = PLUGIN_TRANSCD_ERROR_ALREADY_CMPLTD;
						  break;
		default:
			             Pstat = PLAYER_ERROR_UNKNOWN;
	}

	XDEBUG_LOW_REPORT_2(0u,"Xstat:%d, Pstat:%d \n",Xstat,Pstat);

	return Pstat;
}

/*----------------------------------------------------------------------------*\
  FSM Management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeHandleFSMInput(_in_ TRANSCODE_SESSION * this,
									 _in_ E_TRANSCODE_INPUT fsm_input, _in_ XBOOL is_async)
/*!<
  \Description: Handles input to the FSM of the transcode session.
  \Parameters:
		this - the session to handle input for.
		fsm_input - the input for the program.
		is_async - whether to forward the message in a synchronous way or via a message call.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
/* WARNING: if is_asynch is set to XFALSE this function will change the state of the FSM,
			 so no actions which are state-dependent may be done by the calling function
			 after this function has been called. */
{
	XDEBUG_DEFINE_FUNC("TranscodeHandleFSMInput")

	XSTATUS stat = X_OK;
	XMSG msg;     /* message to be sent in case of asynchronous handling */

	if (is_async == XTRUE) {
		/* send message to handle state transitions */
  		setMsgType(&msg, E_TRANSCODE_MSG_TYPE_FSM);
		setMsgSessionId(&msg, this ->session_id);
		setMsgFsmInput(&msg, fsm_input);
		stat = TranscodeSendMessage (&msg);
	} else {
		/* Process the input by the FSM immediately. */
		stat = FSM_Input( this->fsm, (XUSHORT)fsm_input );
	}

	XDEBUG_HIGH_REPORT_1(0u,"stat:%d \n",stat);

	return stat;
}


/*----------------------------------------------------------------------------*\
  Transcode object Management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeAllocateNew	(_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ TRANSCODE_SESSION **ppNew_Transcode_session, _out_ XBOOL *pIs_new )
/*!<
  \Description: Allocates new entry for transcode session and sets initial values.
   If there is already a session with the same program and destination -
   returns the existing transcode object.

  \Parameters:
		st_param  - Transcode start param.
		ppNew_Transcode_session - the new transcode object.
		pIs_new - whether this is a newly allocated object or an existing one.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeAllocateNew")

	XSTATUS	stat = X_OK;
	int i = 0;
	int new_index = -1;  /* index of the new object */
	int old_index = -1;  /* index of the old object (if found) */
	XPROGRAM_ID	dest_prog_id = XPROGHANDLE_ILLEGAL;
	XPROGRAM_ID	src_prog_id = XPROGHANDLE_ILLEGAL;
	XBOOL			is_review_buffer_item = XFALSE;
	XDURATION     start_offset = XDURATION_NULL;
	XDURATION     end_offset = XDURATION_NULL;
#ifndef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
    XCATHANDLE  pvr_cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
#endif

	if (stat == X_OK)/*Get destination program id from destination content id*/
	{
		stat = (XSTATUS)CU_GetContentReference(st_param->start_param.transcode.dest_content_id,CU_GET_REF_TYPE_PROGRAM_ID,(void*)&dest_prog_id, sizeof(XPROGRAM_ID));
		XDEBUG_LOW_REPORT_2(0u,"Transcode destination prog ID: %d and stat: %d", dest_prog_id,stat);
	}
	if (stat == X_OK)/*Get source program id from source content id*/
	{
		stat = (XSTATUS)CU_GetContentReference(st_param->content_id,CU_GET_REF_TYPE_PROGRAM_ID,(void*)&src_prog_id, sizeof(XPROGRAM_ID));
		XDEBUG_LOW_REPORT_2(0u,"Transcode source prog ID: %d and stat: %d", src_prog_id,stat);
	}

#ifndef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO

	if(stat == X_OK)/*Get pvr catalog handle*/
		stat = PVR_GetCatalogHandle(&pvr_cat_handle);
	if(stat == X_OK)
		stat = XCATALOG_FindById (pvr_cat_handle,&src_prog_handle,src_prog_id);
	if(stat==X_OK)
	{
		stat = CATALOG_IsReviewBufferItem(pvr_cat_handle,src_prog_handle, &is_review_buffer_item);
		XDEBUG_LOW_REPORT_2 (0u, "<PARTIALTRANSCODING> stat:%d is_review_buffer_item:%d", stat, is_review_buffer_item );
	}
	if(is_review_buffer_item==XTRUE)
	{
		stat = XCATALOG_GetPropNumber(pvr_cat_handle, src_prog_handle, E_XCATALOG_PROP_RECORD_START_GT_OFFSET, &(start_offset));
#if 0
		if(start_offset==0)
		{
			start_offset = 1000;
		}
#endif
		if(stat == X_OK )
		{
			stat = XCATALOG_GetPropNumber(pvr_cat_handle, src_prog_handle, E_XCATALOG_PROP_RECORD_END_GT_OFFSET, &(end_offset));
		}
	}

#else
    stat = TranscodeGetReviewBufferItemParamters(src_prog_id, &is_review_buffer_item, &start_offset, &end_offset);
#endif

	/* Search for an open slot in the transcode session list and for an */
	/* existing transcode session (if any) which matches the new one.   */
	if(stat == X_OK)
	{
		for (i=0; i < TRANSCODE_MAX_HANDLES_NUM; i++)
		{
			if (TranscodeSessions[i].session_id == TRANSCODE_SESSION_ID_ILLEGAL)
			{
				if (new_index == -1) {
					new_index = i;  /* Save the open slot; continue search for a match. */
				}
			}
			else if(TranscodeSessions[i].dest_prog_id == dest_prog_id) /* Check if the program ID is the same. */
			{
				old_index = i;  /* Note the matching session number. Stop the search. */
				break;
			}

		} /* Search loop (for) */
	}

	if (stat == X_OK)
	{
		if (old_index == -1) /* if there was no match */
		{
			if (new_index == -1) /* If there is no free slot for a new session return error. */
			{
				stat = TRANSCODE_ERR_NOT_FOUND;
			}
			else /* Allocate a new session source id. */
			{
				Transcode_next_session_id++;
				if (Transcode_next_session_id == TRANSCODE_SESSION_ID_ILLEGAL)
					Transcode_next_session_id++;

				TranscodeSessions[new_index].session_id = Transcode_next_session_id;
				Transcode_num_sessions_in_use++;

				*pIs_new = XTRUE;
				/*Initialize the session to default values*/
				stat = TranscodeInitializeEntry ( &TranscodeSessions[new_index] );

				if(stat == X_OK)/*Update the session with actual values*/
				{
					TranscodeSessions[new_index].dest_prog_id = dest_prog_id;
					TranscodeSessions[new_index].src_prog_id = src_prog_id;
					TranscodeSessions[new_index].context_id = (CONTEXT_ID)st_param->context_id;
					TranscodeSessions[new_index].unique_id = st_param->unique_id;
					TranscodeSessions[new_index].is_partial_transcoding = is_review_buffer_item;
					TranscodeSessions[new_index].start_offset_in_ms = start_offset;
					TranscodeSessions[new_index].end_offset_in_ms = end_offset;
				}
				else
				{
					TranscodeFree(&TranscodeSessions[new_index]);
				}
			}

		}
		else /* There was a match - return its index. */
		{
			*pIs_new  = XFALSE;
			new_index = old_index;
		}

		/* Return the session object address. */
		if (stat == X_OK)
		*ppNew_Transcode_session = &(TranscodeSessions[new_index]);
	}

    XDEBUG_LOW_REPORT_2(0u, "<PARTIALTRANSCODING> boundary(%d,%d)",
        TranscodeSessions[new_index].start_offset_in_ms,
        TranscodeSessions[new_index].end_offset_in_ms );

	XDEBUG_LOW_REPORT_2(0u,"is_new: %d, stat: %d", *pIs_new,stat);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeInitializeEntry( _in_ TRANSCODE_SESSION *this)
/*!<
  \Description: Initializes data for a new transcode object.
  \Parameters:
		this - the object to initialize data for.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeInitializeEntry")

	XCHAR name_str[20] = "";


	/* set default connection */
		this->xcon = XCONNECTION_INVALID;

	/* set to default values */

		this->stop_reason = E_XREC_ERR_REASON_UNKNOWN;
		this->suspend_reason = E_XREC_ERR_REASON_UNKNOWN;
		this->recovery_reason = TRNSCD_RECOVER_REASON_NULL;
		this->drive_handle = XPVR_DRIVE_HANDLE_ILLEGAL;
		this->src_prog_id = XPROGRAM_ID_ILLEGAL;
		this->dest_prog_id = XPROGRAM_ID_ILLEGAL;
		this->context_id = CONTEXT_ID_INVALID;
		this->is_transcoded = XFALSE;
		this->conn_id	= 0;
		this->unique_id = 0;
		this->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
		this->stop_mode = PLAYER_STOP_MODE_DEFAULT;
		this->stop_error = PLAYER_STOP_REASON_STOPPED;
		this->is_partial_transcoding = XFALSE;
		this->start_offset_in_ms = XDURATION_NULL;
		this->end_offset_in_ms = XDURATION_NULL;

#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
        this->rb_handle = RB_HANDLE_ILLEGAL;
#endif
		sprintf ((char *)name_str, "Transcode:%lu", this->dest_prog_id);
		FSM_SetName (this->fsm, name_str);

		XDEBUG_HIGH_REPORT_0(0u,"Initialized");

	return X_OK;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TranscodeFree(_in_ TRANSCODE_SESSION * this)
/*!<
  \Description: Releases an entry of transcode session.
  \Parameters:
		this - the entry to free.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TranscodeFree")

	/* Protect against duplicate counting. */
	if (this->session_id != TRANSCODE_SESSION_ID_ILLEGAL)
	{
		Transcode_num_sessions_in_use--;

        ALARM_ClearREL(&(this->retry_alarm));
		ALARM_ClearREL(&(this->pmt_search_timer));

		this->session_id = TRANSCODE_SESSION_ID_ILLEGAL;
        this->xcon = XCONNECTION_INVALID;

#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
        this->rb_handle = RB_HANDLE_ILLEGAL;
#endif
	}

	XDEBUG_HIGH_REPORT_0(0u,"Freed");

	return X_OK;
}


PUBFUNC  XSTATUS TRANSCODE_SetLicense(_in_  XCONNECTION xcon,
									_out_ XCONN_EXT_INFO *xconn_ext_info)
{
	XSTATUS stat = X_OK;
	TRANSCODE_HANDLE   transcode_handle = TRANSCODE_HANDLE_ILLEGAL;
	XCDATA		ldata;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	TRANSCODE_SESSION *this = XNULL;
	XULONG		expiration_time = 0;
  	XSTATUS		lock_stat = X_ERROR;

	/* lock the transcode module data */
	if (stat == X_OK) {
        lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	if(stat == X_OK)
		stat = Transcode_FindByXconn(xcon,&transcode_handle);

	if(stat == X_OK){
		stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)transcode_handle,&this);
			if(stat == X_OK){
				stat = TranscodeGetProgramHandles(this,&cat_handle,&prog_handle);
				if((stat == X_OK)&&((xconn_ext_info->INFO.drm_info.drm_license_blob)!=NULL)){
					ldata.data = xconn_ext_info->INFO.drm_info.drm_license_blob;
					ldata.length = (XUSHORT)xconn_ext_info->INFO.drm_info.drm_license_blob_length;
					stat = XCATALOG_SetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_LICENSE_BLOB,&ldata);
				}
				if((stat == X_OK)&&((xconn_ext_info->INFO.drm_info.drm_sublicense_index)!=NULL)){
					ldata.data = xconn_ext_info->INFO.drm_info.drm_sublicense_index;
					ldata.length = (XUSHORT)xconn_ext_info->INFO.drm_info.drm_sublicense_index_length;
					stat = XCATALOG_SetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&ldata);
				}

				if(stat == X_OK){
					expiration_time = xconn_ext_info->INFO.drm_info.expiration_time;
					stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_EXPIRATION_TIME,expiration_time);
				}
			}
			else
				stat = XSTATUS_NO_MATCH;
	}
	else
		stat = XSTATUS_NO_MATCH;

	/* unlock the transcode module data */
	if (lock_stat == X_OK) {
		lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

PRVFUNC XSTATUS Transcode_FindByXconn(_in_  XCONNECTION xconn,
								   _out_ TRANSCODE_HANDLE * transcode_handle)
{
	XDEBUG_DEFINE_FUNC("Transcode_FindByXconn")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XBOOL is_found = XFALSE;    /* whether entry was found */
	int	i = 0;


	/* lock the transcode module data */
	if (stat == X_OK) {
        lock_stat = TranscodeLock();
		stat = lock_stat;
	}

		/* Search for the program id. */
	if (stat == X_OK) {
  		for (i=0; i<TRANSCODE_MAX_HANDLES_NUM; i++) {
			if (TranscodeSessions[i].xcon == xconn)
			 {
					*transcode_handle = (TRANSCODE_HANDLE)TranscodeSessions[i].session_id;
					is_found = XTRUE;
					break;
			}
		} /*for*/
	} /*if stat == X_OK */

	/* If not found return illegal handle + error. */
	if ((stat == X_OK) && (is_found == XFALSE)) {
		*transcode_handle = TRANSCODE_HANDLE_ILLEGAL;
		stat = TRANSCODE_ERR_NOT_FOUND;
	}

	/* Unlock the transcode module data. */
	if (lock_stat == X_OK) {
        lock_stat = TranscodeUnlock ();
	}
	XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);
	return stat;
}

PUBFUNC XSTATUS TRANSCODE_GetInfo(
				_in_  XCONNECTION xconnection,
				_in_  XCONN_EXT_INFO_TYPE xcon_type,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{
	XDEBUG_DEFINE_FUNC("TRANSCODE_GetInfo")

	XSTATUS stat = X_OK;
	TRANSCODE_HANDLE transcode_handle = TRANSCODE_HANDLE_ILLEGAL;
	XSTATUS 	lock_stat = X_ERROR;

	/* lock the transcode module data */
	if (stat == X_OK) {
		lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	if(stat == X_OK)
		stat = Transcode_FindByXconn(xconnection,&transcode_handle);

	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_SOURCE_CONTENT_TYPE))
	{
		stat = Transcode_GetSourceContentType(transcode_handle,xconn_ext_info);
	}
	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_IS_RESUME))
	{
		stat = Transcode_IsResumed(transcode_handle,xconn_ext_info);
	}
	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_IS_APPEND))
	{
		stat = Transcode_IsAppended(transcode_handle,xconn_ext_info);
	}
	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_RESUME_POSITION))
	{
		stat = Transcode_GetResumePosition(transcode_handle,xconn_ext_info);
	}
	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_SOURCE_CONTENT_INFO))
	{
		stat = Transcode_GetSourceContentInfo(transcode_handle,xconn_ext_info);
	}

	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_DRM_LICENSE_INFO))
	{
		stat = PVR_GetDRM_LicenseInfo(xconnection,xcon_type,xconn_ext_info);
	}

	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_STREAM_INFO))
	{
		stat = Transcode_GetStreamInfo(transcode_handle,xconn_ext_info);
	}
	if(stat != X_OK)
		stat = XSTATUS_NO_MATCH;

	/* unlock the transcode module data */
	if (lock_stat == X_OK) {
		lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);

	return stat;
}

PUBFUNC XSTATUS TRANSCODE_GetLicense(_in_  XCONNECTION xcon,
                                    _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("TRANSCODE_GetLicense")
    XSTATUS stat = X_OK;
    TRANSCODE_HANDLE   transcode_handle = TRANSCODE_HANDLE_ILLEGAL;
    XDATA   ldata;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    TRANSCODE_SESSION *this = XNULL;
    XUCHAR  *license = NULL;
    XUCHAR      sub_license[MAX_DRM_SUB_LICENSE_LEN];
    XULONG      expiration_time = 0;
    XSTATUS     lock_stat = X_ERROR;
    XCONN_EXT_INFO ext_info;
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
    XUCHAR      full_path_name [XFILE_FULL_PATH_NAME_MAX_LEN] = "";
    SUBLICENSE_ASSIGNMENT subLicenseAssignment;
    XDATA   sublicenseData;
    META_TIME play_position;
#endif

    /* lock the transcode module data */
    if (stat == X_OK) {
        lock_stat = TranscodeLock ();
        stat = lock_stat;
    }

    if(stat == X_OK)
        stat = Transcode_FindByXconn(xcon,&transcode_handle);

    if(stat == X_OK)
    {
        stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)transcode_handle,&this);
        if(stat == X_OK)
        {
            stat = Transcode_IsResumed((TRANSCODE_SESSION_ID)transcode_handle,&ext_info);
            if(stat == X_OK)
                stat = TRANSCODE_GetEncryptionType(xcon, &ext_info);
            /*In case of CA transcode to disk license will be set only in case of resume and license will be of the partially transcoded content */
            if((stat == X_OK) && (ext_info.INFO.program.prog_info.encryption_type == XCONTENT_ENCRYPTION_TYPE_CA))
            {
                stat = TranscodeGetProgramHandles(this,&cat_handle,&prog_handle);
                if((stat==X_OK)&&(xconn_ext_info->INFO.drm_info.drm_license_blob)!=NULL)
                {
                    license = xcalloc(sizeof(XUCHAR),MAX_DRM_LICENSE_LEN);
                    if(license == NULL)
                    {
                        return X_ERROR;
                    }
                    ldata.data = license;
                    ldata.length = MAX_DRM_LICENSE_LEN;
                    stat = XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_LICENSE_BLOB,&ldata);

                    if(stat == X_OK)
                    {
                        memcpy(xconn_ext_info->INFO.drm_info.drm_license_blob,ldata.data,ldata.length);
                        xconn_ext_info->INFO.drm_info.drm_license_blob_length = (XULONG)ldata.length;
                        if(ldata.length==0)
                        {
                            stat = XSTATUS_NOT_AVAILABLE;
                        }
                    }
                    if(license != NULL)
                    {
                        xcfree(license);
                    }
                }
                else
                {
                    stat = XSTATUS_NULL_POINTER;
                }
                XDEBUG_LOW_REPORT_2 ( 0u, "catalog handle:%d prog_handle:%d", cat_handle, prog_handle );
                if(stat == X_OK )
                {
                    if((xconn_ext_info->INFO.drm_info.drm_sublicense_index)!=NULL)
                    {
                       /* Sublicense is queried and got from MDI
                        * When sublicense is queried after start transcoding (resuming after suspension), get it based on last transcoded position
                        */
                        ldata.data = sub_license;
                        ldata.length = MAX_DRM_SUB_LICENSE_LEN;
                        stat = XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&ldata);

                        if(stat == X_OK)
                        {
                            memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,ldata.data,ldata.length);
                            xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)ldata.length;
                            if(ldata.length==0)
                            {
                                stat = XSTATUS_NOT_AVAILABLE;
                            }
                        }
                    }
                    else
                    {
                        stat = XSTATUS_NULL_POINTER;
                    }
                }
                if(stat == X_OK)
                {
                    stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_EXPIRATION_TIME,&expiration_time);
                    xconn_ext_info->INFO.drm_info.expiration_time = expiration_time;
                }
            }
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
            else if((stat == X_OK) && (ext_info.INFO.program.prog_info.encryption_type == XCONTENT_ENCRYPTION_TYPE_DRM))
            {
                /* In case of Drm content recorded content license has to be set for both resume and non resume cases */
                if(ext_info.INFO.transcode.is_resume == XTRUE)
                {
                    stat = TranscodeGetProgramHandles(this,&cat_handle,&prog_handle);
                    /* Only in case of resume of drm content we are setting transcoded content license also */
                    if((stat==X_OK)&&(xconn_ext_info->INFO.drm_info.drm_transcoding_license_blob)!=NULL)
                    {
                        license = xcalloc(sizeof(XUCHAR),MAX_DRM_LICENSE_LEN);
                        if(license == NULL)
                        {
                            stat = X_ERROR;
                        }
                        ldata.data = license;
                        ldata.length = MAX_DRM_LICENSE_LEN;
                        stat = XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_LICENSE_BLOB,&ldata);
                        if(stat == X_OK)
                        {
                            memcpy(xconn_ext_info->INFO.drm_info.drm_transcoding_license_blob,ldata.data,ldata.length);
                            xconn_ext_info->INFO.drm_info.drm_transcoding_license_blob_length = (XULONG)ldata.length;
                            if(ldata.length==0)
                            {
                                stat = XSTATUS_NOT_AVAILABLE;
                            }
                        }
                        if(license != NULL)
                        {
                            xcfree(license);
                        }
                    }
                    else
                    {
                        stat = XSTATUS_NULL_POINTER;
                    }
                }
                XDEBUG_LOW_REPORT_2 ( 0u, "transcode catalog handle:%d prog_handle:%d", cat_handle, prog_handle );
                /* In case of both resume and non resume cases recorded contetn license has to be set*/
                stat = PVR_GetCatalogHandle(&cat_handle);
                if(stat == X_OK)
                {
                    stat = XCATALOG_FindById(cat_handle,&prog_handle,this->src_prog_id);
                }
                if((stat==X_OK)&&(xconn_ext_info->INFO.drm_info.drm_license_blob)!=NULL)
                {
                    license = xcalloc(sizeof(XUCHAR),MAX_DRM_LICENSE_LEN);
                    if(license == NULL)
                    {
                        stat = X_ERROR;
                    }
                    ldata.data = license;
                    ldata.length = MAX_DRM_LICENSE_LEN;
                    stat = XPVR_GetLicenseData(cat_handle, prog_handle, ldata.data, &ldata.length);
                    if(stat == X_OK)
                    {
                        memcpy(xconn_ext_info->INFO.drm_info.drm_license_blob,ldata.data,ldata.length);
                        xconn_ext_info->INFO.drm_info.drm_license_blob_length = (XULONG)ldata.length;
                        if(ldata.length==0)
                        {
                            stat = XSTATUS_NOT_AVAILABLE;
                        }
                    }
                    if(license != NULL)
                    {
                        xcfree(license);
                    }
                }
                else
                {
                    stat = XSTATUS_NULL_POINTER;
                }
                XDEBUG_LOW_REPORT_2 ( 0u, "catalog handle:%d prog_handle:%d", cat_handle, prog_handle );
                if(stat == X_OK )
                {
                    if((xconn_ext_info->INFO.drm_info.drm_sublicense_index)!=NULL)
                    {
                        /*
                        * Sublicense is queried and got from MDI
                        * When sublicense is queried after start transcoding (resuming after suspension), get it based on last transcoded position
                        */
                        if(ext_info.INFO.transcode.is_resume == XFALSE)
                        {
                            if(stat == X_OK)
                            {
                                stat = XPVR_GetFileNameProperty(cat_handle,prog_handle,full_path_name);
                            }
                            subLicenseAssignment.pData = sub_license;
                            subLicenseAssignment.data_length= MAX_DRM_SUB_LICENSE_LEN;
                            XI64SetLong(&play_position,0x00,0x00);
                            stat = MetaSrvGetSubLicenseByDir(full_path_name,play_position,&subLicenseAssignment);
                            if(stat == X_OK)
                            {
                                if(subLicenseAssignment.data_length > MAX_DRM_SUB_LICENSE_LEN)
                                {
                                    XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid SUB_LICENSE_BLOB length! rounded off to MAX" );
                                    subLicenseAssignment.data_length = MAX_DRM_SUB_LICENSE_LEN;
                                }
                                if(NULL != xconn_ext_info->INFO.drm_info.drm_sublicense_index)
                                {
                                    memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,subLicenseAssignment.pData,subLicenseAssignment.data_length);
                                    xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)subLicenseAssignment.data_length;
                                }
                            }
                            /*TO DO : In future we need to remove this part of code and
                            Once MDI expose the API to Set and Get both license and Sublicense in finalize*/
                            else
                            {
                                sublicenseData.data = &sub_license;
                                sublicenseData.length= MAX_DRM_SUB_LICENSE_LEN;
                                /*Try to Fetch sublicense entry from Catalog*/
                                stat = XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&sublicenseData);
                                XDEBUG_LOW_REPORT_2 ( 0u, "SUB_LICENSE_BLOB stat:%d len:%d", stat, sublicenseData.length );
                                if(stat == X_OK)
                                {
                                    if(sublicenseData.length > MAX_DRM_SUB_LICENSE_LEN)
                                    {
                                        XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid SUB_LICENSE_BLOB length! rounded off to MAX" );
                                        sublicenseData.length = MAX_DRM_SUB_LICENSE_LEN;
                                    }
                                    memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,sublicenseData.data,sublicenseData.length);
                                    xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)sublicenseData.length;
                                }
                            }
                        }
                        else
                        {
                            stat = XPVR_GetFileNameProperty(cat_handle,prog_handle,full_path_name);
                            subLicenseAssignment.pData = sub_license;
                            subLicenseAssignment.data_length= MAX_DRM_SUB_LICENSE_LEN;
                            XI64SetLong(&play_position,0x00,ext_info.INFO.transcode.position);
                            stat = MetaSrvGetSubLicenseByDir(full_path_name,play_position,&subLicenseAssignment);
                            if(stat == X_OK)
                            {
                                if(subLicenseAssignment.data_length > MAX_DRM_SUB_LICENSE_LEN)
                                {
                                    XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid SUB_LICENSE_BLOB length! rounded off to MAX" );
                                    subLicenseAssignment.data_length = MAX_DRM_SUB_LICENSE_LEN;
                                }
                                if(NULL != xconn_ext_info->INFO.drm_info.drm_sublicense_index)
                                {
                                    memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,subLicenseAssignment.pData,subLicenseAssignment.data_length);
                                    xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)subLicenseAssignment.data_length;
                                }
                            }
                        }
                    }
                    else
                    {
                        stat = XSTATUS_NULL_POINTER;
                    }
                }
                if(stat == X_OK)
                {
                    stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_EXPIRATION_TIME,&expiration_time);
                    xconn_ext_info->INFO.drm_info.expiration_time = expiration_time;
                }
            }
#endif
        }
        else
        {
            stat = XSTATUS_NO_MATCH;
        }
    }
    else
    {
        stat = XSTATUS_NO_MATCH;
    }
    /* unlock the transcode module data */
    if (lock_stat == X_OK) {
        lock_stat = TranscodeUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);
    return stat;
}


PRVFUNC XSTATUS Transcode_GetSourceContentType(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info)
{
	XDEBUG_DEFINE_FUNC("Transcode_GetSourceContentType")
	XSTATUS stat = X_OK;
	TRANSCODE_SESSION *this = XNULL;
	XCATHANDLE pvr_cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL is_pdl = XFALSE;
	XBOOL is_mannual_record = XFALSE;
	XBOOL is_sfrb = XFALSE;

	if(stat == X_OK)
		stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)transcode_handle,&this);

	if(stat == X_OK){
		stat = PVR_GetCatalogHandle(&pvr_cat_handle);

		if(stat == X_OK)
			stat = XCATALOG_FindById(pvr_cat_handle,&src_prog_handle,this->src_prog_id);
		if(stat == X_OK)
			stat = XCATALOG_GetPropBool(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&is_pdl);

		if((stat == X_OK)&&(is_pdl)){
			xconn_ext_info->INFO.transcode.content_type = CONTENT_TYPE_PDL;
			return stat;
		}
		if(stat == X_OK){
			stat = XCATALOG_GetPropBool(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_MANUAL_RECORD,&is_mannual_record);
			if((stat == X_OK)&&(is_mannual_record)){
		 		xconn_ext_info->INFO.transcode.content_type = CONTENT_TYPE_TBR;
				return stat;
			}
		}
		if(stat == X_OK){
			stat = CATALOG_IsSaveRequestFromRB(pvr_cat_handle, src_prog_handle,&is_sfrb);
			if((stat == X_OK)&&(is_sfrb)){
				xconn_ext_info->INFO.transcode.content_type = CONTENT_TYPE_RB;
				return stat;
			}
		}
		if(stat == X_OK)
			xconn_ext_info->INFO.transcode.content_type = CONTENT_TYPE_EBR;
	}
	else
		stat = XSTATUS_NO_MATCH;

	XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);
	return stat;
}

PRVFUNC XSTATUS Transcode_GetSourceContentInfo(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info)
{
	XDEBUG_DEFINE_FUNC("Transcode_GetSourceContentInfo")
	XSTATUS stat = X_OK;
	TRANSCODE_SESSION *this = XNULL;
	XCATHANDLE pvr_cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL is_pdl = XFALSE;
	XDATA  asset_id;
	XLOCATOR_EVENT	event_locator;
	XBOOL			valid_event_id = XFALSE;
	MW_EVENT_REF mw_evt_ref;

	stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)transcode_handle,&this);

	if(stat == X_OK){
		stat = PVR_GetCatalogHandle(&pvr_cat_handle);

		if(stat == X_OK)
			stat = XCATALOG_FindById(pvr_cat_handle,&src_prog_handle,this->src_prog_id);

		if(stat == X_OK)
			stat = XCATALOG_GetPropBool(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&is_pdl);

		if((stat == X_OK)&&(is_pdl)){
			if((xconn_ext_info->INFO.transcode.content_info.asset_id.data)!=NULL){
				asset_id.data = xconn_ext_info->INFO.transcode.content_info.asset_id.data;
				asset_id.length = xconn_ext_info->INFO.transcode.content_info.asset_id.length;
				stat = XCATALOG_GetPropData(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_XTV_S_ASSET_ID,&asset_id);
				xconn_ext_info->INFO.transcode.content_info.asset_id.length = asset_id.length;
				return stat;
			}
			else
				stat = XSTATUS_NULL_POINTER;
		}
		else if(stat == X_OK){
			stat = CATALOG_GetEventRef(pvr_cat_handle,src_prog_handle,&event_locator);
			if(stat == X_OK){
				stat = XMW_LOCATOR_EVENT_Read(&event_locator,&valid_event_id,&mw_evt_ref);
				xconn_ext_info->INFO.transcode.content_info.event_ref = mw_evt_ref;
			}
		}
	}

	else
		stat = XSTATUS_NO_MATCH;

	XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);
	return stat;
}

/* Is resume will be set when the transcoding needs to be resumed after a jump/skip due to DRM licensing  */
PRVFUNC XSTATUS Transcode_IsResumed(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info)
{
	XDEBUG_DEFINE_FUNC("Transcode_IsResumed")
	XSTATUS stat = X_OK;
	TRANSCODE_SESSION *this = XNULL;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XULONG	duration = 0;
	XULONG	last_skip_pos = 0;

	stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)transcode_handle,&this);

	if(stat == X_OK){
		stat = TranscodeGetProgramHandles(this,&cat_handle,&prog_handle);

		if(stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,&duration);
		}

		if(stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_LAST_POSITION,&last_skip_pos);
		}
		if ((stat == X_OK) && ((duration != 0) || (last_skip_pos != 0)))
		{
			xconn_ext_info->INFO.transcode.is_resume = XTRUE;
		}
		else
			xconn_ext_info->INFO.transcode.is_resume = XFALSE;
	}

	else
		stat = XSTATUS_NO_MATCH;

	XDEBUG_HIGH_REPORT_4(\
				0u,\
				"return stat. stat:%d is_resume:%d duration:%d last_skip_pos:%d",\
				stat,\
				xconn_ext_info->INFO.transcode.is_resume, \
				duration, \
				last_skip_pos );

	return stat;
}

/* Is append will be set when the transcoding needs to be resumed some stop/interruption  */
PRVFUNC XSTATUS Transcode_IsAppended(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info)
{
	XDEBUG_DEFINE_FUNC("Transcode_IsAppended")
	XSTATUS stat = X_OK;
	TRANSCODE_SESSION *this = XNULL;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XULONG		duration = 0;
	XULONG		last_skip_pos = 0;
	XULONG		license_length = 0;

	stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)transcode_handle,&this);

	if(stat == X_OK){
		stat = TranscodeGetProgramHandles(this,&cat_handle,&prog_handle);

		if(stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,&duration);
		}

		if(stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_LAST_POSITION,&last_skip_pos);
		}

		if(stat==X_OK)
		{
			stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_LICENSE_BLOB_LENGTH,&license_length);
		}


		if ((stat == X_OK) \
				&& (\
					((duration != 0) && (last_skip_pos == 0))\
					||((duration != 0) && (last_skip_pos != 0)&&(license_length!=0))\
				    )\
			)
		{
			xconn_ext_info->INFO.transcode.is_append= XTRUE;
		}
		else
			xconn_ext_info->INFO.transcode.is_append = XFALSE;
	}

	else
		stat = XSTATUS_NO_MATCH;

	XDEBUG_HIGH_REPORT_5(\
					0u,\
					"return stat. stat:%d is_append:%d duration:%d license_length:%d skip_position:%d",\
					stat,\
					xconn_ext_info->INFO.transcode.is_append,\
					duration,
					license_length,
					last_skip_pos );

	return stat;

}


PRVFUNC XSTATUS Transcode_GetResumePosition(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("Transcode_GetResumePosition")
    XSTATUS stat = X_OK;
    TRANSCODE_SESSION *this = XNULL;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XULONG  duration = 0;
    XULONG  last_skip_pos = 0;

#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
    XBOOL isrbeventtrn = XFALSE;
    XCATHANDLE  pvr_cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
    XBOOL isreviewbufferitem = XFALSE;
#endif

    stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)transcode_handle,&this);

    if(stat == X_OK)
    {
        stat = TranscodeGetProgramHandles(this,&cat_handle,&prog_handle);

        if(stat == X_OK)
        {
            stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,&duration);
        }

        if(stat == X_OK)
        {
            stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_LAST_POSITION,&last_skip_pos);
        }

#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
        /*check if transcoding earlier initiated on RB event for resume usecase*/
        if(stat == X_OK)
        {
            TRANSCODE_GetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_TRANSCODE_RB_EVENT_TRANSCODE, &isrbeventtrn);
        }

        if (stat == X_OK)
            stat = PVR_GetCatalogHandle(&pvr_cat_handle);

        if(stat == X_OK)
            stat = XCATALOG_FindById (pvr_cat_handle, &src_prog_handle, this->src_prog_id);

        /*check if item still a part of review buffer; checkif chop and save has happened from the last time event
        had begun transcoding*/
        if(stat == X_OK)
            stat = CATALOG_IsReviewBufferItem(pvr_cat_handle, src_prog_handle, &isreviewbufferitem);

        XDEBUG_HIGH_REPORT_4(0u,
            "before Run transcode: get resume position : duration[%d] last_skip_pos[%d] isrbeventtrn[%d], isreviewbufferitem[%d]\n",
            duration, last_skip_pos, isrbeventtrn, isreviewbufferitem);
#endif

        if (stat == X_OK)
        {
            xconn_ext_info->INFO.transcode.position = duration + last_skip_pos;

#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
            /*reset the position only if chop and save has happened on the event where transcoding initiated on RB file*/
            if((isrbeventtrn == XTRUE) && (isreviewbufferitem != XTRUE))
            {
                XDEBUG_HIGH_REPORT_1(0u,"resetting the transcode start/resume position from [%d] to 0",
                    xconn_ext_info->INFO.transcode.position);

                xconn_ext_info->INFO.transcode.position = 0;
            }
#endif
        }
        else
        {
            xconn_ext_info->INFO.transcode.position = 0;
        }
    }
    else
        stat = XSTATUS_NO_MATCH;

    XDEBUG_HIGH_REPORT_2(0u,"return stat. poistion:%u and stat:%d",xconn_ext_info->INFO.transcode.position,stat);
    return stat;
}

PRVFUNC XSTATUS Transcode_GetStreamInfo(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("Transcode_GetStreamInfo")
    XSTATUS stat = X_OK;
    TRANSCODE_SESSION *this = XNULL;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XTVSTREAM_INFO audio_stream_info;
    XTVSTREAM_INFO subtitle_stream_info;

    stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)transcode_handle,&this);

    if(stat == X_OK)
    {
        stat = TranscodeGetProgramHandles(this,&cat_handle,&prog_handle);

        if(stat == X_OK)
        {
            if(XNULL!=(xconn_ext_info->INFO.transcode.cur_transcode_stream_info.audio_stream_info_array))
            {
                if(stat == X_OK)
                {
                    /*Get the encoding type*/
                    stat = XCATALOG_GetProp32(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_AUDIO_ENCODING_TYPE, (uint32_t *)&(audio_stream_info.encoding_type));
                }
                if(stat == X_OK)
                {
                    /*Get the audio language*/
                    stat = XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_AUDIO_LANGUAGE,audio_stream_info.lang);
                }
                if(stat == X_OK)
                {
                    xconn_ext_info->INFO.transcode.cur_transcode_stream_info.num_of_audio_stream_info = 1;
                    memcpy((xconn_ext_info->INFO.transcode.cur_transcode_stream_info.audio_stream_info_array),&audio_stream_info,sizeof(XTVSTREAM_INFO));
                }
            }

            if (XNULL!=(xconn_ext_info->INFO.transcode.cur_transcode_stream_info.subtitle_stream_info_array))
            {
                if(stat == X_OK)
                {
                    /*Get the encoding type*/
                    stat = XCATALOG_GetProp32(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_SUBTITLE_ENCODING_TYPE, (uint32_t *)&(subtitle_stream_info.encoding_type));
                }
                if(stat == X_OK)
                {
                    /*Get the subtitle language*/
                    stat = XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_SUBTITLE_LANGUAGE,subtitle_stream_info.lang);
                }
                if(stat == X_OK)
                {
                    xconn_ext_info->INFO.transcode.cur_transcode_stream_info.num_of_subtitle_stream_info = 1;
                    memcpy((xconn_ext_info->INFO.transcode.cur_transcode_stream_info.subtitle_stream_info_array),&subtitle_stream_info,sizeof(XTVSTREAM_INFO));
                }
            }

            if ((xconn_ext_info->INFO.transcode.cur_transcode_stream_info.subtitle_stream_info_array == NULL) &&
                (xconn_ext_info->INFO.transcode.cur_transcode_stream_info.audio_stream_info_array == NULL))
            {
                stat = XSTATUS_NULL_POINTER;
            }
        }
        else
        {
            stat = XSTATUS_NO_MATCH;
        }
    }
    else
    {
        stat = XSTATUS_NO_MATCH;
    }
    XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);

    return stat;
}

PUBFUNC XSTATUS TRANSCODE_SetInfo(
				_in_  XCONNECTION xconnection,
				_in_  XCONN_EXT_INFO_TYPE xcon_type,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{
	XDEBUG_DEFINE_FUNC("TRANSCODE_SetInfo")

	XSTATUS stat = X_OK;
	TRANSCODE_HANDLE transcode_handle = TRANSCODE_HANDLE_ILLEGAL;
	XSTATUS 	lock_stat = X_ERROR;

	/* lock the transcode module data */
	if (stat == X_OK) {
		lock_stat = TranscodeLock ();
		stat = lock_stat;
	}

	if(stat == X_OK)
		stat = Transcode_FindByXconn(xconnection,&transcode_handle);

	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_SOURCE_CONTENT_TYPE))
	{
		stat = XSTATUS_NO_MATCH;
	}
	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_IS_RESUME))
	{
		stat = XSTATUS_NO_MATCH;
	}
	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_RESUME_POSITION))
	{
		stat =XSTATUS_NO_MATCH;
	}
	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_SOURCE_CONTENT_INFO))
	{
		stat = XSTATUS_NO_MATCH;
	}

	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_DRM_LICENSE_INFO))
	{
		stat = PVR_SetDRM_LicenseInfo(xconnection,xcon_type,xconn_ext_info);
	}

	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_STREAM_INFO))
	{
		stat = Transcode_SetStreamInfo(transcode_handle,xconn_ext_info);
	}

	if(stat != X_OK)
		stat = XSTATUS_NO_MATCH;

	/* unlock the transcode module data */
	if (lock_stat == X_OK) {
		lock_stat = TranscodeUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);

	return stat;
}

PRVFUNC XSTATUS Transcode_SetStreamInfo(TRANSCODE_HANDLE transcode_handle,XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("Transcode_SetStreamInfo")
    XSTATUS stat = X_OK;
    TRANSCODE_SESSION *this = XNULL;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XTVSTREAM_INFO audio_stream_info;
    XTVSTREAM_INFO subtitle_stream_info;

    stat = TranscodeFindThisBySessionId((TRANSCODE_SESSION_ID)transcode_handle,&this);

    if(stat == X_OK)
    {
        stat = TranscodeGetProgramHandles(this,&cat_handle,&prog_handle);

        if(stat == X_OK)
        {
            if(XNULL!=(xconn_ext_info->INFO.transcode.cur_transcode_stream_info.audio_stream_info_array))
            {
                if(xconn_ext_info->INFO.transcode.cur_transcode_stream_info.num_of_audio_stream_info!=1)
                    return XSTATUS_INCOMPATIBLE;

                if(stat == X_OK)
                {
                    memcpy(&audio_stream_info,(xconn_ext_info->INFO.transcode.cur_transcode_stream_info.audio_stream_info_array),sizeof(XTVSTREAM_INFO));
                }

                if(stat == X_OK)
                {
                    /*Set the encoding type*/
                    stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_AUDIO_ENCODING_TYPE,audio_stream_info.encoding_type);
                }
                if(stat == X_OK)
                {
                    /*Set the audio language*/
                    stat = XCATALOG_SetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_AUDIO_LANGUAGE,audio_stream_info.lang);
                }
            }

            if (XNULL!=(xconn_ext_info->INFO.transcode.cur_transcode_stream_info.subtitle_stream_info_array))
            {
                if(xconn_ext_info->INFO.transcode.cur_transcode_stream_info.num_of_subtitle_stream_info!=1)
                    return XSTATUS_INCOMPATIBLE;

                if(stat == X_OK)
                {
                    memcpy(&subtitle_stream_info,(xconn_ext_info->INFO.transcode.cur_transcode_stream_info.subtitle_stream_info_array),sizeof(XTVSTREAM_INFO));
                }

                if(stat == X_OK)
                {
                    /*Set the encoding type*/
                    stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_SUBTITLE_ENCODING_TYPE,subtitle_stream_info.encoding_type);
                }

                if(stat == X_OK)
                {
                    /*Set the subtitle language*/
                    stat = XCATALOG_SetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_TRANSCODE_SUBTITLE_LANGUAGE,subtitle_stream_info.lang);
                }
            }

            if ((xconn_ext_info->INFO.transcode.cur_transcode_stream_info.subtitle_stream_info_array == NULL) &&
                (xconn_ext_info->INFO.transcode.cur_transcode_stream_info.audio_stream_info_array == NULL))
            {
                stat = XSTATUS_NULL_POINTER;
            }
        }
        else
            stat = XSTATUS_NO_MATCH;
    }
    else
        stat = XSTATUS_NO_MATCH;
    XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);
    return stat;
}

/*Getting the content encryption type property for the catalog entries while playback*/
PUBFUNC XSTATUS TRANSCODE_GetEncryptionType(_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{

    XDEBUG_DEFINE_FUNC("TRANSCODE_GetEncryptionType")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    TRANSCODE_SESSION        *this;
	XUCHAR				idx = 0;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;

    XCONTENT_ENCRYPTION_TYPE encryption_type = XCONTENT_ENCRYPTION_TYPE_UNDEF;

   /* lock the transcode module data */
	TranscodeLock();

	/* locate object according to program id */
	for (idx = 0; idx < TRANSCODE_MAX_HANDLES_NUM; idx ++)
	{
		if(TranscodeSessions[idx].xcon==xcon)
		{
			this = &TranscodeSessions[idx];
		}
	}

	if(this==NULL)
	{
		stat = XSTATUS_NO_MATCH;
	}

	if(stat==X_OK)
	{
		stat = PVR_GetCatalogHandle(&cat_handle);
	}

	if(stat == X_OK)
	{
		stat = XCATALOG_FindById(cat_handle,&prog_handle,this->src_prog_id);
	}

	XDEBUG_LOW_REPORT_2 ( 0u, "catalog handle:%d prog_handle:%d", cat_handle, prog_handle );

        if(stat == X_OK)
        {
            stat = XCATALOG_GetPropChar(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE,&encryption_type);

            XDEBUG_LOW_REPORT_2 ( 0u, "encryption_type stat:%d type:%d", stat, encryption_type );

            if(stat == X_OK)
            {
                xconn_ext_info->INFO.program.prog_info.encryption_type = encryption_type;
            }
            else
            {
                XDEBUG_LOW_REPORT_1 ( 0u, "ERROR for E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE stat:%d", stat );
            }
        }

	 /* Unlock the play module data. */
	 TranscodeUnlock();

	 XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	 return stat;
}

#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
/*TODO: this fucniton could be moved to some utility*/
PRVFUNC XSTATUS  TranscodeFormEventLocatorFromProgID(XPROGRAM_ID prog_id, XLOCATOR* locator)
{
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS     stat = X_OK;
    XLOCATOR_EVENT  event_locator;
    XDATA           locator_data;

    XDEBUG_DEFINE_FUNC("TranscodeFormEventLocatorFromProgID");

    stat = PVR_GetCatalogHandle(&cat_handle);

    if(stat == X_OK)
    {
        /*locate the program in catalog to retrieve prog handle*/
        stat = XCATALOG_FindById(cat_handle, &prog_handle, prog_id);

        if(stat==X_OK)
        {
            stat=XMW_LOCATOR_MakeNull((XLOCATOR*)&event_locator);

            locator_data.data = (XUCHAR*)&event_locator;
            locator_data.length = sizeof(event_locator);

            stat = XCATALOG_GetPropData(
                                cat_handle,
                                prog_handle,
                                E_XCATALOG_PROP_LOCATOR_EVENT,
                                &locator_data );

            if(stat == X_OK)
            {
                if(XNULL != XMW_LOCATOR_MakeFromLocatorEvent(
                                            &event_locator,
                                            locator))
                {
                    XDEBUG_LOW_REPORT_3(0u, "TranscodeFormEventLocatorFromProgID progid[%d], event_id[0]:%d event_id[1]:%d",
                            prog_id,
                            locator->type.event.event_id[0],
                            locator->type.event.event_id[1]);
                }
            }
        }
    }

    XDEBUG_LOW_REPORT_2(0u, "TranscodeFormEventLocatorFromProgID progid[%d], stat:%d",prog_id, stat);

    return stat;
}

PRVFUNC void TranscodeStartFailedCleanup(TRANSCODE_SESSION * this)
{
    XULONG unique_id = this ->unique_id;

    TranscodeCleanupRB(this);

    TranscodeHandleStartFailed(this);

    /*Need to notify player on start error*/
    /*this enries are no longer valid; pass NULL*/
    PLAYER_Notify((PLAYER_SESSION_HANDLE)NULL, unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_NONE, 0);

}

PRVFUNC void TranscodeLeaveRB(TRANSCODE_SESSION * this)
{
    XSTATUS     stat = X_OK;

    XDEBUG_DEFINE_FUNC("TranscodeLeaveRB");
    stat = stat; /*To remove warning*/

    stat = RB_Stop(this->rb_handle);

    XDEBUG_LOW_REPORT_2(0u, "stop RB Called with handle %d, stat[%d]", this->rb_handle, stat);
}

PRVFUNC XSTATUS TranscodeCleanupRB(TRANSCODE_SESSION * this)
{
    XSTATUS     stat = X_OK;

    XDEBUG_DEFINE_FUNC("TranscodeCleanupRB");
    stat = stat; /*To remove warning*/

    /*if transcode is happening in RB content; ensure cleanup of RB*/
    if((this->is_partial_transcoding) && (this->rb_handle != RB_HANDLE_ILLEGAL))
    {
        /*Allow cleanup of RB file had transcoding been a last client to RB*/
        stat = RbcleanupRBfile(this->rb_handle, XTRUE);

        if(stat == X_OK)
        {
            /*reset; to avoid any confusions later; all cleanup realted to RB is over*/
            this->is_partial_transcoding = XFALSE;
            this->rb_handle = RB_HANDLE_ILLEGAL;
        }
    }

    XDEBUG_LOW_REPORT_2(0u, "cleanup RB Called with handle %d, stat[%d]", this->rb_handle, stat);

    return stat;
}


PRVFUNC void Transcode_SetTimerForRBAvailability(TRANSCODE_SESSION * this)
{
    XSTATUS     stat = X_OK;

    XDEBUG_DEFINE_FUNC("Transcode_SetTimerForRBAvailability")

    stat = stat; /*To remove warning*/
    /*introduced new recovery reason to indicate that transcode was unavailable to join as RB client;
    retry after sometime*/
    this->recovery_reason = TRNSCD_RECOVER_REASON_RB_UNAVAILABLE;

    (this->retry_alarm).milli = TRANSCODE_RB_JOIN_RETRY_TIME;
    (this->retry_alarm).repeat = XFALSE;
    (this->retry_alarm).timer_proc = TranscodeTimerCallback;
    (this->retry_alarm).userdata = (void*)this->dest_prog_id;

     stat = ALARM_SetREL(&(this->retry_alarm));

    XDEBUG_LOW_REPORT_2(0u,"Timer set to check RB availability again progid:%d, stat:%d \n", this->dest_prog_id, stat);

}


PRVFUNC XBOOL  TranscodeGetReviewBufferItemParamters(XPROGRAM_ID prog_id,
                                                                    XBOOL *pIs_review_buffer_item,
                                                                    XDURATION* pStart_offset,
                                                                    XDURATION* pEnd_offset)
{
    XSTATUS     stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XCATHANDLE  pvr_cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
    XDURATION               last_saved_point = 0;

    XDEBUG_DEFINE_FUNC("TranscodeGetReviewBufferItemParamters");

    /* lock the transcode module data */
    lock_stat = TranscodeLock ();
    stat = lock_stat;

    if (stat == X_OK)
        stat = PVR_GetCatalogHandle(&pvr_cat_handle);

    if(stat == X_OK)
        stat = XCATALOG_FindById (pvr_cat_handle, &src_prog_handle, prog_id);

    if(stat == X_OK)
        stat = CATALOG_IsReviewBufferItem(pvr_cat_handle, src_prog_handle, pIs_review_buffer_item);

    if(*pIs_review_buffer_item == XTRUE)
    {
        /*only if start offset is requested for*/
        if(pStart_offset != NULL)
        {
            stat = XCATALOG_GetPropNumber(pvr_cat_handle, src_prog_handle, E_XCATALOG_PROP_RECORD_START_GT_OFFSET, (XULONG*)pStart_offset);

            if(*pStart_offset==0)
            {
                /*Ask madhu if we can avoud skipping a sec*/
                *pStart_offset = 1000;
            }

            XDEBUG_LOW_REPORT_1(0u,"start offset [%lu]\n",
                               *pStart_offset);

        }

        /*only if end offset is requested for*/
        if((stat == X_OK ) && (pEnd_offset != NULL))
        {
            stat = XCATALOG_GetPropNumber(
                                pvr_cat_handle,
                                src_prog_handle,
                                E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,
                                (XULONG *)&last_saved_point);

            if(stat == X_OK && last_saved_point != 0)
            {
                *pEnd_offset = last_saved_point;
            }

            XDEBUG_LOW_REPORT_1(0u,"last saved point 1 [%lu]\n",
                               last_saved_point);

            if(*pEnd_offset == XDURATION_NULL)
            {
                stat = XCATALOG_GetPropNumber(pvr_cat_handle, src_prog_handle, E_XCATALOG_PROP_RECORD_END_GT_OFFSET, (XULONG*)pEnd_offset);
            }

            XDEBUG_LOW_REPORT_1(0u,"end offset[%lu]\n",
                               *pEnd_offset);
        }
    }

    if (lock_stat == X_OK)
    {
        lock_stat = TranscodeUnlock ();

        if (stat == X_OK)
        {
            stat = lock_stat;
        }
    }

    XDEBUG_LOW_REPORT_3(0u,"Is program part of RB progid:%d, ispartofRB[%d]  stat:%d \n",
                    prog_id,
                    *pIs_review_buffer_item,
                    stat);

    return stat;

}

PRVFUNC XSTATUS  TranscodeJoinExistingRB(TRANSCODE_SESSION * this)
{
    PBAG_HANDLE hRbPbag;
    XPVR_RB_CONFIG  RbConfig;
    XSTATUS     pbag_stat = X_OK;
    XSTATUS     stat = X_OK;
    XLOCATOR    src_locator;
    XLOCATOR    dest_locator;

    XDEBUG_DEFINE_FUNC("TranscodeJoinExistingRB");

    /*form parambag*/
    RB_GetDefaultRBConfigValues(&RbConfig);

    RbConfig.ClientProfile = XPVR_RB_CLIENT_PROFILE_TRANSCODE;

    /*transcode is a playback client; since transcode on an RB event starts only
    after the record is over, we just need the playback fucnitonality of rb*/
    RbConfig.rb_access_mode = XPVR_RB_ACCESS_MODE_PLAYBACK;

    if (stat == X_OK)
    {
        pbag_stat = Rb_Pbag_CreateFromRbConfig( &hRbPbag, &RbConfig);
        stat = pbag_stat;
    }

    if(stat == X_OK)
    {
        /*form src locator*/
        TranscodeFormEventLocatorFromProgID(this->src_prog_id, &src_locator);

        /*form dest locator; for transcode it would be null since we dont want to really destroy
        any r already running on destonation*/
        XMW_LOCATOR_MakeNull(&dest_locator);

        XDEBUG_LOW_REPORT_0 (0u, "Calling RB_Start from Transcode client");

        /*hook onto the existing RB; this is to ensure that rb related cleanup happens when all
        clients leave RB and only transcoding is going on*/
        stat = RB_Start(
            &src_locator,
            &dest_locator,
            hRbPbag,
            &this->rb_handle);

        /*setting the handle to illegal to handle the error scenarios in caller*/
        if(stat != X_OK)
        {
            this->rb_handle = RB_HANDLE_ILLEGAL;
        }

        /*3 return status to be handled differently: OK - transcode successfully joined as client
                                                     NOT OK -  some porblem in joining as client; proceed for cleanup
                                                     CANT SHARE - RB is in stopping porcess; retry after sometim*/

        XDEBUG_LOW_REPORT_2(0u, "TranscodeJoinExistingRB rbhandle[%d], stat[%d]", this->rb_handle, stat);
    }

    return stat;
}



PUBFUNC XSTATUS TranscodeIsFileUsedByAnyOtherActiveXcon(
                                        _in_ XCONNECTION    current_xcon,
                                        _in_ XCHAR          *file_name,
                                        _out_ XBOOL          *isused,
                                        _out_ XCONNECTION   *used_xconn)
{
    XSTATUS stat = X_OK;
    XUSHORT idx;
    PANEL_XCON_STATUS   eXconStatus = PANEL_XCON_STATUS_UNDEFINED;
    XUCHAR           RbPlayFileName[XFILE_NAME_MAX_LEN];

    XDEBUG_DEFINE_FUNC("RBstreamingIsFileUsedByAnyOtherActiveXcon");

    /* locate object according to program id */
    for (idx = 0; idx < TRANSCODE_MAX_HANDLES_NUM; idx ++)
    {
        if( (TranscodeSessions[idx].session_id != TRANSCODE_SESSION_ID_ILLEGAL) \
            && (TranscodeSessions[idx].xcon !=current_xcon)\
            && (TranscodeSessions[idx].rb_handle !=RB_HANDLE_ILLEGAL))
        {
            stat = RbGetPlayFileName(TranscodeSessions[idx].rb_handle, RbPlayFileName);

            if((stat == X_OK) && (strcmp((char*)RbPlayFileName, (char*)file_name)==0))
            {
                stat=PANEL_GetXConStatus(TranscodeSessions[idx].xcon, &eXconStatus);

                stat=X_OK;

                switch (eXconStatus)
                {
                    case PANEL_XCON_STATUS_CONFIGURING:
                    case PANEL_XCON_STATUS_CONFIGURED:
                    case PANEL_XCON_STATUS_ACTIVATING :
                    case PANEL_XCON_STATUS_ACTIVE:
                    case PANEL_XCON_STATUS_STOPPING:
                        *used_xconn = TranscodeSessions[idx].xcon;
                        *isused = XTRUE;
                        break;

                    default:
                        break;
                }
            }
        }
    }

    return stat;
}

/*This function is expected to be called only when Rb has been stopped and cleanup called if transcode had joined to RB*/
PRVFUNC void TranscodeFreeResources(_in_ TRANSCODE_SESSION *this)
{
    /* Release the xconnection if the start failed. */
    if (this->xcon != XCONNECTION_INVALID)
    {
        PANEL_TranscodeStop (this->xcon, this->stop_mode);
        PANEL_AllowRelease (this->xcon);
    }

    /* Destroy the job  if the start failed. */
    if (this->job_handle != PSC_RCM_JOB_HANDLE_ILLEGAL)
    {
        PSC_RCM_DestroyJob(this->job_handle);
    }

    TranscodeFree(this);/*Free session in error case*/
}


PRVFUNC void TranscodeHandleStartFailed(_in_ TRANSCODE_SESSION *this)
{
    /*cleanup code; if client was inable to join as RB client; can return error immediately*/
    /*or else if RB stopped has been recieved already*/
    if(this->rb_handle == RB_HANDLE_ILLEGAL)
    {
        TranscodeFreeResources(this);
    }
    else
    {
        /*Need to enter the FSM to ensure RB stop and RB cleanup*/
        TranscodeHandleFSMInput (this, E_TRANSCODE_INP_START_ERROR, XFALSE);
    }
}

#ifdef XDEBUG_LEVEL_EAPI_ENABLED

/*Below fucniton can be invoked on key press to check the current transcoding information*/
void TranscodeDebug()
{
    int i;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XBOOL isrbeventtrn = XFALSE;
    XCATHANDLE  pvr_cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGRAM_ID prog_id;
    XBOOL           is_review_buffer_item = XFALSE;

    XDEBUG_DEFINE_FUNC("TranscodeDebug");

    PVR_GetCatalogHandle(&pvr_cat_handle);

    for (i = 0; i < TRANSCODE_MAX_HANDLES_NUM; i++)
    {
        if(TranscodeSessions[i].session_id != TRANSCODE_SESSION_ID_ILLEGAL)
        {
            XDEBUG_LOW_REPORT_6(0u, "srcprgmid:[%d], dest[%x] partial[%d], start[%d], end[%d], rbhandle[%d]\n",
                TranscodeSessions[i].src_prog_id,
                TranscodeSessions[i].dest_prog_id, TranscodeSessions[i].is_partial_transcoding,
                TranscodeSessions[i].start_offset_in_ms, TranscodeSessions[i].end_offset_in_ms,
                TranscodeSessions[i].rb_handle);

            TranscodeGetProgramHandles (&TranscodeSessions[i], &cat_handle, &prog_handle);

            /*transcoding a RB event; set the transcode db prop to indicate that transcoding initiated on RB event*/

            TRANSCODE_GetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_TRANSCODE_RB_EVENT_TRANSCODE, &isrbeventtrn);

            XDEBUG_LOW_REPORT_1(0u, "transcoding initiated on rb event:[%d]\n", isrbeventtrn);

            XCATALOG_FindById (pvr_cat_handle, &src_prog_handle, TranscodeSessions[i].src_prog_id);

            CATALOG_IsReviewBufferItem(pvr_cat_handle, src_prog_handle, &is_review_buffer_item);

            XDEBUG_LOW_REPORT_1(0u, "is review buffer from planner item:[%d]\n", is_review_buffer_item);
        }
    }

}
#endif

PRVFUNC XSTATUS Transcode_FindThisByRBHandle(_in_ RB_HANDLE rb_handle, _out_ TRANSCODE_SESSION **ppTranscode_session)
{
    XSTATUS stat = X_ERROR;
    int idx = 0;

    XDEBUG_DEFINE_FUNC("Transcode_FindThisByRBHandle");

    if (RB_HANDLE_ILLEGAL != rb_handle)
    {
        /* Search for the transcode session. */
        for (idx = 0; idx < TRANSCODE_MAX_HANDLES_NUM; idx++) {
            if (TranscodeSessions[idx].rb_handle == rb_handle) {
                *ppTranscode_session = &(TranscodeSessions[idx]);
                stat = X_OK;
                break;
            }
        }
    }

    XDEBUG_LOW_REPORT_1(0u, "returns stat %d",stat);
    return stat;
}

PUBFUNC XSTATUS Transcode_GetCurrentPlayPoint(_in_ RB_HANDLE rb_handle, _out_ XDURATION *current_play_postn)
{
    XSTATUS stat = X_ERROR;
    XDURATION file_duration = XDURATION_NULL;
    XDURATION record_start_offset = XDURATION_NULL;

    XDEBUG_DEFINE_FUNC("Transcode_GetCurrentPlayPoint");

    /* Current play position shall be (Rec Start GT Offset + file duration transcoded till now)
                       RB
       <----------------------------------->
              E0                E1(Transcoding)
       |----------------|---------|-------|
         Start GT Offset| File Dur|
       <----------------><-------->                 */
    stat = Transcode_GetTranscodeFileDuration(rb_handle, &file_duration);
    if (stat == X_OK)
    {
        if (X_OK == Transcode_GetRecordStartGTOffset(rb_handle, &record_start_offset))
        {
            *current_play_postn = file_duration + record_start_offset;
            XDEBUG_LOW_REPORT_1(0u, "current_play_postn %d", *current_play_postn);
        }
        else
        {
            stat = X_ERROR;
        }
    }
    return stat;
}

PRVFUNC XSTATUS Transcode_GetTranscodeFileDuration(_in_ RB_HANDLE rb_handle, _out_ XDURATION *file_duration)
{
    TRANSCODE_SESSION *this = NULL;
    XCATHANDLE  catalog_handle;
    XPROGHANDLE prog_handle;
    XSTATUS stat = X_ERROR;

    XDEBUG_DEFINE_FUNC("Transcode_GetTranscodeFileDuration");

    if (X_OK == Transcode_FindThisByRBHandle(rb_handle, &this))
    {
        if (X_OK == (TranscodeGetProgramHandles(this, &catalog_handle, &prog_handle)))
        {
            PVR_GetFileDuration(catalog_handle, prog_handle, file_duration);
            XDEBUG_LOW_REPORT_1(0u, "PVR_GetFileDuration returns duration %d", *file_duration);
            stat = X_OK;
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u, "TranscodeGetProgramHandles returns ERROR!");
        }
    }

    XDEBUG_LOW_REPORT_1(0u, "Returns stat %d",stat);

    return stat;
}

PRVFUNC XSTATUS Transcode_GetRecordStartGTOffset(_in_ RB_HANDLE rb_handle, _out_ XDURATION *start_offset)
{
    TRANSCODE_SESSION *this = NULL;
    XSTATUS stat = X_ERROR;
    XBOOL pIs_review_buffer_item = FALSE;

    XDEBUG_DEFINE_FUNC("Transcode_GetRecordStartGTOffset");

    if (X_OK == Transcode_FindThisByRBHandle(rb_handle, &this))
    {
        TranscodeGetReviewBufferItemParamters(this->src_prog_id, &pIs_review_buffer_item, start_offset, NULL);
        stat = X_OK;
        XDEBUG_LOW_REPORT_1(0u, "Transcode_GetRecordStartGTOffset returns start_offset %ld", *start_offset);
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u, "Transcode_GetRecordStartGTOffset returns ERROR!!");
    }
    return stat;
}

#endif
