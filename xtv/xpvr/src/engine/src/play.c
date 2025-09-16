/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: 			play.c
  Originated by  	:        	On  : 12/31/2002
  $Version      	:           $$From:                $$By:                 $
  ==============================================================================
  \Implementation Details:
   		This module is responsible for management of the PSC actions done for playback
 	and of the states the program goes through during the playback time.
		Per each playback session, a separate object is created, which stores the
 	relevant data for the playback and the state - machine of the event. A playback
	session is identified by program id + destination.
\******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
#include "pvr_common.h"
/* project include files */
#include "fsm.h"
#include "xinfo.h"
#include "xsetup.h"
#include "ctlg.h"
#include "event.h"
#include "xca.h"
#include "pscca.h"
#include "pvr.h"
#include "expiry.h"
#include "rcm.h"
#include "tv_core.h"
#include "record.h"
#include "play.h"
#include "play_pbag.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"
#ifdef XTVSER_FEATURE_XADS
#include "dsm_api.h"
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
/* project include files */
#include "rb_streaming.h"
#include "type2str.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"
#include "uplayer.h"
#include "uplugin.h"
#include "apicontext.h"
#include "live.h"
#include "rb.h"
#include "psc_rcm.h"
#include "alarm.h"
#include "apisienq.h"
#include "content_util.h"

#define	UPPER_16(no)	((no>>16)&0x0000ffff)
#define LOWER_16(no)	(no&0x0000ffff)
#endif
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
#include "meta_sublicense_index.h"
#endif
/******************************************************************************\
  \Definitions
\******************************************************************************/
/* Possible state machine inputs */
typedef enum E_PLAY_INP_ {
    E_PLAY_INP_NULL,            /* Unused */
    E_PLAY_INP_RUN,             /* Occurs when a request is issued to PANEL to start program Play */
    E_PLAY_INP_ABORT,     		/* Occurs when a request is issued to PANEL to stop Play */
	E_PLAY_INP_ERROR,     		/* Occurs when an error is received from PANEL or MW */
	E_PLAY_INP_RUNNING,         /* Occurs when PANEL or MW reports Play is running */
	E_PLAY_INP_STOPPED,         /* Occurs when PANEL or MW reports that Play stopped normally */
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
	E_PLAY_INP_RB_STOPPED,
	E_PLAY_INP_RB_CLEANED,
#endif
	E_PLAY_INP_RELEASED,	        /* Occurs when Play PANEL & MW resources have been released */
} E_PLAY_INPUT;

/* State machine states */

/* Play states reflect the state and interaction of the Play module
 * with the underlying (software) machinery used to manage and play the program. */

typedef enum E_PLAY_INT_ST_ {
	E_PLAY_INT_ST_NULL,			/* Idle. (Resources released) */
    E_PLAY_INT_ST_WAIT_RUN,		/* Play requested. (Waiting/Check for "Running" response) */
    E_PLAY_INT_ST_RUNNING,      /* Play is active and Running. */
    E_PLAY_INT_ST_WAIT_STOP,    /* Stop of Play requested. (Waiting/Check for "Stopped" response) */
    E_PLAY_INT_ST_WAIT_RELEASE,	/* Release of Xconnection requested. (Waiting/Check for Release) */
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    E_PLAY_INT_ST_STOPPING_RB,
    E_PLAY_INT_ST_CLEANING_RB,
#endif
} E_PLAY_INT_STATES;

/* maximum length of the string describing a state */
#define MAX_STATE_STRING_LEN 30

typedef XULONG PLAY_SESSION_ID;

#ifdef XTVSER_FEATURE_DRM_ABR_VOD

	typedef struct _PLAY_HFECM_TYPE
	{
		XUCHAR  data[MAX_PURCHASE_BUNDLE_SIZE];
		XUSHORT length;
	}PLAY_HFECM_TYPE;

	typedef struct _PLAY_PHYSICAL_CONTENT_ID
	{
		XUCHAR  physical_content_identifier[512];
		XUSHORT length;

	}PLAY_PHYSICAL_CONTENT_ID;

#endif
typedef struct _PLAYER_POSITION_MONITOR
{
	XBOOL	IsInUse;
	XBOOL	IsNotified;
	XBOOL 	start_boundary;
	XBOOL	end_boundary;
	XPVR_OFFSET_NOTIFY_TYPE	notify_type;
	XULONG	prev_offset;
	XULONG	Offset;
	XUSHORT	UserParam;

} PLAYER_POSITION_MONITOR;

#ifndef MAX_NO_OF_POSITION_MONITORING_CLIENTS
#define MAX_NO_OF_POSITION_MONITORING_CLIENTS  2
#endif

/* structure stored per playback */
typedef struct PLAY_SESSION_ {
	PLAY_SESSION_ID		session_id;						/* id of the current playback session */

	/* internal data */
	XPROGRAM_ID 	prog_id; 						/* Catalog ID of the program (required) */
	XLOCATOR		src;							/* MRDVR SOURCE LOCATOR*/
	XLOCATOR		dest;							/* playback destination */
	XCONNECTION 	xcon; 							/* Xconnection on which the program is playing */
	XRECORD_REASON	last_xcon_reason;   			/* Status: reason for (last) stop/error/warning. */
	XRECORD_REASON	last_interruption_reason;		/* last reason code for the sent interruption message */
	XRECORD_REASON	last_msg_interruption_reason;	/* last reason code received in part 1 of the interruption message */
	XUCHAR			file_name [PSC_MAX_FILE_NAME]; 	/* playback file name (needed mostly for the split scenario */
  XUCHAR      full_path_name [XFILE_FULL_PATH_NAME_MAX_LEN]; /* playback full path name (including drive letter) */
  XPVR_DRIVE_HANDLE drive_handle;					/* handle for PANEL_PowerDeviceON/OFF */
	XSTOP_MODE 		stop_mode;						/* Selection: stop mode (freeze/black/default) */
	XLED_MODE		led_mode;						/* Selection: how to (if to) display LEDs for this playback. */
	XBOOL			is_preview;						/* Flag: whether the playback is a preview or not */
	XBOOL			has_been_stopped; 				/* Flag: whether the playback is requested to stop. */
	XBOOL			is_rb;        					/* whether the playback is a review buffer playback or not */
	XBOOL			is_start_msg_sent;				/* whether a start message was sent for that playback xconnection */
	XBOOL			is_first; 						/* whether the program is the first one running on the xconnection */
	XBOOL			is_last; 						/* whether the program is the last one running on the xconnection */
	XBOOL 			is_mrdvr;						/* whether it is mrdvr playback*/
	XBOOL			is_abrVod;
#ifdef XTVSER_FEATURE_DRM_ABR_VOD
	XULONG          offer_id;                       /* Offer ID to obtain offer specific DRM delivery information for the content instance*/
	XUCHAR 		    content_id[MAX_CONTENT_ID_LEN]; /* unique content identifier for play back*/
	XUCHAR			content_id_len;                 /* length of the content id not more than 64 bytes */
	XUSHORT         drm_flags;						/* Encryption scheme CA,DRM,..  */
	PLAY_HFECM_TYPE   hfcem;						/* future ecm, verifier use to decrypt*/
//	PLAY_PBAG_KEY_FILE_URI key_file_uri;            /* may be used in future */
	PLAY_PHYSICAL_CONTENT_ID physical_content_id;   /* Actual path of content id*/
	XULONG				delivery_type;
#endif
	XLONG				initial_play_position;		/* Initial playback position from where the playback should start */
	XULONG			monitor_offset;					/* Position needs to be monitored */
	PLAYER_POSITION_MONITOR	position_monitor [MAX_NO_OF_POSITION_MONITORING_CLIENTS];
	/* State machine */
	XHANDLE       	fsm;               				/* Handle of the state machine that manages playback */
	XDECODER_TYPE			decoder_type;			/* Type of the decoder needed for playback */
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
    RB_HANDLE       rb_handle;
    XDURATION       start_offset_in_ms;
    XDURATION       last_viewed_offset_in_ms; /*this offset needed for resuming the playback of on-going recording */
    XDURATION       end_offset_in_ms;
    XBOOL           is_playback_of_content_from_rb; /* used to distinguish following two use cases:
                                                     *   i) rb playback (live pause or trick mode)
                                                     *   ii) playback of recorded or recording content which is still a part of RB
                                                     */
#endif
    XPVR_REMOTE_PLAYBACK_DETAILS remote_playback_detail;
} PLAY_SESSION;

/* Illegal session identifier */
#define PLAY_SESSION_ID_ILLEGAL 0

/* Message TYPEs sent to Playback Sessions (as of writing, there is only one: FSM Input) */
typedef enum E_PLAY_MSG_TYPE_ {
	E_PLAY_MSG_TYPE_FSM = E_PSC_NOTIFY_INTERNAL_PLAY_MODULE_RANGE_START   /* message containing FSM input */
} E_PLAY_MSG_TYPE;

/* Parts of a message sent to the Play Module */
#define PLAY_MSG_TYPE XTYPE           /* The TYPE of message being sent to the Play session */
#define PLAY_MSG_SESSION_ID info.l[1] /* The ID of the Play session to receive the message */
#define PLAY_MSG_FSM_INPUT info.s[1]  /* The input to be sent to the the Play session's FSM */

/* define to check whether the playback is playback of content from RB.
 * There are 4 cases in playback:
 * (a) RB playback (live pause and trick mode use cases in live)
 * (b) Playback of recording/recorded content which is still a part of RB
 * (c) Playback of recorded content which is not a part of RB
 *
 * The IS_PLAYBACK_OF_CONTENT_FROM_RB check will return XTRUE for the usecase (b)
 * and IS_RB_PLAYBACK check will return XTRUE for the usecase (a)
 */
#define IS_PLAYBACK_OF_CONTENT_FROM_RB(this) (((this->rb_handle)!=RB_HANDLE_ILLEGAL) && ((this->is_playback_of_content_from_rb)==XTRUE))

#define IS_RB_PLAYBACK(this) (((this->rb_handle)!=RB_HANDLE_ILLEGAL) && ((this->is_playback_of_content_from_rb)==XFALSE))
/***********************************************************/
/* Definitions for Debug printouts */

/* File name */
XDEBUG_DEFINE_FILE("PLAY", PVR)

/* Exception Processing Macros */

/* Error return */
#define EXIT_ON_ERROR {XDEBUG_ASSERT (stat == X_OK); if (stat != X_OK) {return;}}

/* To remove warnings for functions used only in */
/* DEBUG builds. See "pvr_utils.h"				 */
DEFINE_UNUSED_FUNCTION_VARIABLE_NAME;


#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

/******************************************************************************\
  \Constants
\******************************************************************************/


/******************************************************************************\
  \Function prototypes
\******************************************************************************/

/*extern functions*/
extern XSTATUS XCA_MonitorService (XCONNECTION play_xcon, XBOOL isStart _in_, XBOOL isManualRecord, XBOOL is_recording _in_, XCA_HANDLE_TYPE xcaHandle _in_);


/*----------------------------------------------------*/
/*  State transition functions */
/*----------------------------------------------------*/
PRVFUNC void PlayWaitRunState(_in_out_ PLAY_SESSION *this);
PRVFUNC void PlayRunningState(_in_out_ PLAY_SESSION *this);
PRVFUNC void PlayWaitStopState(_in_out_ PLAY_SESSION *this);
PRVFUNC void PlayWaitReleaseState(_in_out_ PLAY_SESSION *this);
PRVFUNC void PlayHandleEnded(_in_out_ PLAY_SESSION *this);
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PRVFUNC void PlayHandleRBStop(_in_out_ PLAY_SESSION *this);
PRVFUNC void PlayHandleRBCleanup(_in_out_ PLAY_SESSION *this);
PRVFUNC void PlayHandleRbCleaned (_in_out_ PLAY_SESSION *this );

#endif



/*----------------------------------------------------*/
/*             Session management functions           */
/*----------------------------------------------------*/
PRVFUNC XSTATUS PlayAllocateNew					( _in_ XPROGRAM_ID prog_id,_in_ XBOOL is_mrdvr,
												_in_ XLOCATOR *pSrc,
												  _in_ XLOCATOR *pDest,
												  _out_ PLAY_SESSION **ppNew_play_session,
												  _out_ XBOOL *pIs_new );

PRVFUNC XSTATUS PlayFree						( _in_ PLAY_SESSION *this );

PRVFUNC XSTATUS PlayInitializeEntry				( _in_ PLAY_SESSION *this );

PRVFUNC XBOOL	PlayEventIsPlayable				( _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);

PRVFUNC XSTATUS PlayStartNewPlayback			( _in_ PLAY_SESSION *this, _in_ PBAG_HANDLE pbag_handle);

PRVFUNC XSTATUS PlayStartAnotherPlayback		( _in_ PLAY_SESSION *this,
												  _in_ PLAY_SESSION *pExisting_playback );

PRVFUNC XSTATUS PlayAssignXconnid				( _in_ PLAY_SESSION *this,
												  _out_ XCONNID *pXconnid );

PRVFUNC XSTATUS PlayStartPlaying				( _in_ PLAY_SESSION *this, _in_ PBAG_HANDLE pbag_handle);

PRVFUNC XSTATUS PlayPrepareToStop(_in_ PLAY_SESSION *this);

/*----------------------------------------------------*/
/*    Handles, session, and pvr_index lookup functions    */
/*----------------------------------------------------*/

PRVFUNC	XSTATUS PlayGetProgramHandles			( _in_ PLAY_SESSION *this,
												  _out_ XCATHANDLE *pCat_handle,
												  _out_ XPROGHANDLE *pProg_handle );

PRVFUNC XSTATUS PlayGetPlayHandle(_in_ PLAY_SESSION * this,
										_out_ PLAY_HANDLE *pPlay_handle);

PRVFUNC XSTATUS PlayGetFromPlayHandle(_in_ PLAY_HANDLE play_handle,
											_out_ PLAY_SESSION **ppPlay_session) ;

PRVFUNC XSTATUS PlayFindThisBySessionId(_in_  PLAY_SESSION_ID session_id,
								   _out_ PLAY_SESSION **ppPlay_session);

PRVFUNC XSTATUS PlayGetIndexFromHandle			( _in_ PLAY_HANDLE play_handle,
												  _out_ int *pIndex );

/*----------------------------------------------------*/
/*          Session data retrieval functions          */
/*----------------------------------------------------*/
PRVFUNC XSTATUS PlayGetPlayState				( _in_  PLAY_SESSION *this,
												  _out_ PLAY_STATE *pPlay_state );

PRVFUNC XSTATUS PlayGetPosition					( _in_ PLAY_SESSION *this,
												  _out_ XDURATION  *pPosition_in_ms );

PRVFUNC XSTATUS PlayGetFSMState					( _in_ PLAY_SESSION *this,
												  _out_ E_PLAY_INT_STATES *pInternal_play_state );

PRVFUNC XSTATUS PlayGetStateStr					( _in_ PLAY_STATE  play_state,
 												  _out_ char *state_str );

/*----------------------------------------*/
/* Message Parsing/Construction functions */
/*----------------------------------------*/
PRVFUNC E_PLAY_MSG_TYPE getMsgType				(XMSG *pMsg);
PRVFUNC void			setMsgType				(XMSG *pMsg, E_PLAY_MSG_TYPE type);

PRVFUNC PLAY_SESSION_ID getMsgSessionId			(XMSG *pMsg);
PRVFUNC void			setMsgSessionId			(XMSG *pMsg, PLAY_SESSION_ID session_id);

PRVFUNC E_PLAY_INPUT	getMsgFsmInput			(XMSG *pMsg);
PRVFUNC void			setMsgFsmInput			(XMSG *pMsg, E_PLAY_INPUT fsm_input);

/*----------------------------------------------------*/
/*             Message sending functions              */
/*----------------------------------------------------*/


PRVFUNC XSTATUS PlaySendNotify					( _in_ PLAY_SESSION *this,
												  _in_ E_PSC_EVENT psc_event,
												  _in_ XBOOL is_another_on_xcon );

PRVFUNC XSTATUS PlaySendMessage					( _in_  XMSG *pMsg );

PRVFUNC XSTATUS PlayHandleFSMInput				( _in_ PLAY_SESSION *this,
												  _in_ E_PLAY_INPUT fsm_input,
 												  _in_ XBOOL is_async );

/*----------------------------------------------------*/
/*             Message handling functions             */
/*----------------------------------------------------*/

/* Xconnection Message Handler */
PRVFUNC XSTATUS PlayHandleXconnChanged			( _in_ E_PSC_EVENT event,
												  _in_ PSC_EVENT_DATA *pEventData );

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PRVFUNC XSTATUS PlayHandleDrmLicenseChanged	( _in_ E_PSC_EVENT event,
												  _in_ PSC_EVENT_DATA *pEventData );

#endif

/* Change of speed on Xconnection */
PRVFUNC XSTATUS PlayHandleSpeedChanged			( _in_ XLOCATOR *dest,
												  _in_ XCONNECTION xcon,
												  _in_ XLONG speed );

/* Change of position on Xconnection */
PRVFUNC XSTATUS PlayHandleOffsetChanged			( _in_ XLOCATOR *dest,
												  _in_ XCONNECTION xcon,
												  _in_ XDURATION offset );

/* Beginning/End of playback */
PRVFUNC XSTATUS PlayHandleEdgeReached			( _in_ XLOCATOR *dest,
												  _in_ XCONNECTION xcon,
												  _in_ XBOOL is_end );

PRVFUNC XSTATUS PlayHandleInterruptionReached	( _in_ PLAY_SESSION *this,
												  _in_ XDURATION position );

/*----------------------------------------------------*/
/*           Front-panel LED support functions        */
/*----------------------------------------------------*/
/* Front panel LED support */
PRVFUNC XSTATUS PlayIsPrimary					( _in_ PLAY_SESSION *this,
												  _out_ XBOOL *pIs_primary );

/*----------------------------------------------------*/
/*              Review buffer support functions       */
/*----------------------------------------------------*/

PRVFUNC XSTATUS PlayCheckIfFirstInRb			( _in_ PLAY_SESSION *this,
												  _out_ PLAY_SESSION **ppSecond_playback,
												  _out_ XBOOL *is_first );

PRVFUNC XSTATUS PlayIsSameRBDestAndId			( _in_ PLAY_SESSION *first_session,
												  _in_ PLAY_SESSION *second_session,
												  _out_ XBOOL *is_same );

PRVFUNC XSTATUS PlayIsExistAnotherXcon(_in_ PLAY_SESSION *this,
												  _in_ XBOOL is_check_stopped,
												  _out_ XBOOL *pIs_another_xcon );

PRVFUNC XSTATUS PlayIsExistAnotherProg			( _in_ PLAY_SESSION *this,
												  _out_ XBOOL *pIs_another_prog );
PRVFUNC XSTATUS Play_SessionConfigure(_in_ PLAY_SESSION *this,_in_  PBAG_HANDLE pbag_handle);

PRVFUNC XSTATUS Play_NotifyTimeOffset (	_in_	XCONNECTION xcon, XDURATION offset );

PRVFUNC XSTATUS Play_HandleRecordEndedEvent (_in_ E_PSC_EVENT event,
			   _in_ PSC_EVENT_DATA *pEventData);

/*----------------------------------------------------*/
/*              Module locking functions              */
/*----------------------------------------------------*/
PRVFUNC XSTATUS PlayLock						(void);
PRVFUNC XSTATUS PlayUnlock						(void);

/******************************************************************************\
  \Variables
\******************************************************************************/
static FSM_ENTRY PlayEntries[] = {

	/* Normal termination (1 entry) */
    E(  FSM_ALL_STATES,                 	/* state */
        E_PLAY_INP_ABORT,               	/* input */
        E_PLAY_INT_ST_WAIT_STOP,   			/* new state */
        (FSM_ACTION)PlayWaitStopState ),	/* action */

	/* Abnormal termination (1 entry) */
    E(  FSM_ALL_STATES,                 	/* state */
        E_PLAY_INP_ERROR,               	/* input */
        E_PLAY_INT_ST_WAIT_RELEASE,			/* new state */
        (FSM_ACTION)PlayWaitReleaseState), 	/* action */

	/* Standard flow (5 entries) */
    E(  E_PLAY_INT_ST_NULL,					/* state */
        E_PLAY_INP_RUN,  			 		/* input */
        E_PLAY_INT_ST_WAIT_RUN,				/* new state */
        (FSM_ACTION)PlayWaitRunState ),  	/* action */

    E(  E_PLAY_INT_ST_WAIT_RUN,   			/* state */
        E_PLAY_INP_RUNNING,   				/* input */
        E_PLAY_INT_ST_RUNNING,				/* new state */
        (FSM_ACTION)PlayRunningState ), 	/* action */

	E(	E_PLAY_INT_ST_WAIT_RUN,				/* state */
        E_PLAY_INP_STOPPED,   				/* input */
        E_PLAY_INT_ST_WAIT_RELEASE,         /* new state */
		(FSM_ACTION)PlayWaitReleaseState), 	/* action */

    E(  E_PLAY_INT_ST_WAIT_STOP,        	/* state */
        E_PLAY_INP_STOPPED,   				/* input */
        E_PLAY_INT_ST_WAIT_RELEASE,         /* new state */
		(FSM_ACTION)PlayWaitReleaseState), 	/* action */
#ifndef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    E(  E_PLAY_INT_ST_WAIT_RELEASE,        	/* state */
        E_PLAY_INP_RELEASED,   				/* input */
        E_PLAY_INT_ST_NULL,          		/* new state */
		(FSM_ACTION)PlayHandleEnded),		/* action */
#else
    E(  E_PLAY_INT_ST_WAIT_RELEASE,         /* state */
        E_PLAY_INP_RELEASED,                /* input */
        E_PLAY_INT_ST_STOPPING_RB,                 /* new state */
        (FSM_ACTION)PlayHandleRBStop),       /* action */

    E(  E_PLAY_INT_ST_STOPPING_RB,         /* state */
        E_PLAY_INP_RB_STOPPED,                /* input */
        E_PLAY_INT_ST_CLEANING_RB,                 /* new state */
        (FSM_ACTION)PlayHandleRBCleanup),       /* action */

    E(  E_PLAY_INT_ST_CLEANING_RB,         /* state */
        E_PLAY_INP_RB_CLEANED,                /* input */
        E_PLAY_INT_ST_NULL,                 /* new state */
        (FSM_ACTION)PlayHandleRbCleaned),       /* action */
#endif
	/* Null effects (4 entries) */
    E(  E_PLAY_INT_ST_NULL,					/* state */
        E_PLAY_INP_ABORT,  			 		/* input */
        E_PLAY_INT_ST_NULL,					/* new state */
        (FSM_ACTION)XNULL ),  				/* action */

    E(  E_PLAY_INT_ST_WAIT_STOP,        	/* state */
        E_PLAY_INP_ABORT,   				/* input */
        E_PLAY_INT_ST_WAIT_STOP,        	/* new state */
		(FSM_ACTION) XNULL),				/* action */

    E(  E_PLAY_INT_ST_WAIT_RELEASE,        	/* state */
        E_PLAY_INP_ABORT,   				/* input */
        E_PLAY_INT_ST_WAIT_RELEASE,         /* new state */
		(FSM_ACTION)XNULL),					/* action */

    E(  E_PLAY_INT_ST_WAIT_RELEASE,        	/* state */
        E_PLAY_INP_ERROR,   				/* input */
        E_PLAY_INT_ST_WAIT_RELEASE,        	/* new state */
		(FSM_ACTION) XNULL)					/* action */
};

/* Play sessions */
#ifndef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
static PLAY_SESSION PlaySessions[PLAY_MAX_HANDLES_NUM];
#else
static PLAY_SESSION *PlaySessions=NULL;
#endif
/* Number of "living" Play sessions */
static XUSHORT play_num_sessions_in_use;

/* Running counter for allocating session ids */
static XULONG play_next_session_id = 0;

/* Cleanup Process: Playback disable */
static XBOOL IsPlaybackDisabled = XFALSE;


/* Primary playback destination locator */
static XLOCATOR play_primary_dest;

/* Message status counters. */
static	XULONG		play_sent_int_msg;      /* Count of internal messages sent */
static  XULONG		play_received_int_msg;  /* Count of internal messages received */
static  XULONG		play_delivered_int_msg; /* Count of internal messages delivered */


static 	XBOOL	isPlay_in_Livemode_initialised = XFALSE; /*introduced during MRDVR playback. */
static 	XBOOL	isPlay_in_PVRmode_initialised = XFALSE; /*introduced during MRDVR playback. */





/* Device user handle assigned to the pvr_record by xdevman */
XDEVMAN_USER_HANDLE play_phDeviceUser;

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS Play_Init(_in_ XSYSTEM_MODE_BITMASK mode)
{
	XDEBUG_DEFINE_FUNC("Play_Init")

  	XSTATUS	stat = X_OK;
  	int		i = 0;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

  	FSM_INIT	init; /* FSM initialization structure */
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
        isPlay_in_PVRmode_initialised = XFALSE;
#endif

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	if( PlaySessions  == NULL)
	{
		PlaySessions = (PLAY_SESSION *) xcalloc(sizeof(PLAY_SESSION),PLAY_MAX_HANDLES_NUM);
	}
#endif

/*For MRDVR , Dvrlite boxes , Play module will be initialised in LIVE mode .Now , if the dvrlite box enters
		FULL PVR mode we should not be re-initialising stuffs which are already initialsed.Hence the check*/

	if(isPlay_in_Livemode_initialised == XFALSE){

		XDEBUG_LOW_REPORT_0(0u,"FIRST PLAY_INIT IN LIVE MODE ");

	  	/* Initialize the entire PlaySessions list to null values. */
	  	memset(PlaySessions, 0, sizeof(PLAY_SESSION) * PLAY_MAX_HANDLES_NUM);

		/* Set the common parts of the FSM Initialization for all Play Sessions. */
	  		memset( &init, 0, sizeof(FSM_INIT));

	  		init.num_entries  = XELEMENTS(PlayEntries);
	  		init.entries      = PlayEntries;
	  		init.data		  = (void *)(&(PlaySessions[i]));
	  		strcpy((char *)init.name, "");

		/* For each potential Play Session create   */
		/* an associated finite state machine.     */

	  	for (i = 0; i < PLAY_MAX_HANDLES_NUM; i++) {
			if(PlaySessions[i].fsm != 0){
				FSM_Term(PlaySessions[i].fsm );
				PlaySessions[i].fsm =0;

				}
	  		init.data						= (void *)(&PlaySessions[i]);
	  		PlaySessions[i].fsm = FSM_Init(&init);
			PlaySessions[i].session_id 	= PLAY_SESSION_ID_ILLEGAL;   /* Initially unused */
			PlaySessions[i].drive_handle = XPVR_DRIVE_HANDLE_ILLEGAL; /* Initially power off */
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
            PlaySessions[i].rb_handle = RB_HANDLE_ILLEGAL;
            PlaySessions[i].is_playback_of_content_from_rb = XFALSE;
#endif
	  	}
		play_num_sessions_in_use = 0;

		/* Set the primary Play destination. */

#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR

		XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_MakeDecoder. decoder_id:%u", XPVR_PRIMARY_DECODER_ID);

		XMW_LOCATOR_MakeDecoder (XPVR_PRIMARY_DECODER_ID, &play_primary_dest);

		TYPE2STR_EAPI_XLOCATOR(&play_primary_dest, src_str);
		XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_MakeDecoder. xlocator:%s", src_str);


#else
		XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_MakeContext. context_id:%u", 0 /*Default value*/);

		XMW_LOCATOR_MakeContext(0, &play_primary_dest);

		TYPE2STR_EAPI_XLOCATOR(&play_primary_dest, src_str);
		XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_MakeContext. xlocator:%s", src_str);

#endif
		/* Initialize internal message counters. */
		play_sent_int_msg	 = 0;
		play_received_int_msg  = 0;
		play_delivered_int_msg = 0;

		isPlay_in_Livemode_initialised = XTRUE;
	}

	if(mode == SYSTEM_MODE_FULL_PVR){
#ifdef XTVSER_FEATURE_USE_TMPFS
		XDEVMAN_AddDevicesUser((XCHAR *)"PVR_PLAY", E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_RAM, &play_phDeviceUser);
#else /* XTVSER_FEATURE_USE_TMPFS */
		XDEVMAN_AddDevicesUser((XCHAR *)"PVR_PLAY", E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL, &play_phDeviceUser);
#endif /* XTVSER_FEATURE_USE_TMPFS */
		isPlay_in_PVRmode_initialised = XTRUE;
		XDEBUG_LOW_REPORT_1(0u,"Added user PVR_PLAY to XDEVMAN, play_phDeviceUser=%d",play_phDeviceUser);
	}

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_Term(_in_ XBOOL term_fsm) {
/* This Function must not be called by PSC itself */
	XDEBUG_DEFINE_FUNC("Play_Term")

    PLAY_HANDLE   playHandles[PLAY_MAX_HANDLES_NUM];
    unsigned long	ticksPerTenthSec;
    XBOOL           PendingStop = XTRUE;
 	XSTATUS			stat 		= X_OK;
	XULONG          num = 0;
	XUSHORT         i = 0;

	ticksPerTenthSec = X_NDS_OS_Time_Tick_Per_Sec() / 10;

	/* Issue stop orders for all Plays, and wait until all have stopped. */
    while (PendingStop == XTRUE) {
        PendingStop = XFALSE;
        stat = Play_GetHandles(PLAY_MAX_HANDLES_NUM, playHandles, &num);
        if (stat == X_OK) {
        	PendingStop = (num > 0) ? XTRUE : XFALSE;

            for (i = 0 ; i < num ; i++) {
                stat = Play_Stop(playHandles[i]);
                /* Ignore Play_Stop status */
                stat = X_OK;
            }
        }

		X_NDS_OS_Time_Delay(ticksPerTenthSec);
  	}
  if (term_fsm == XTRUE)
  {
	  /* Clear finite state machines for all Play sessions. */
	  for( i = 0; i < PLAY_MAX_HANDLES_NUM; i++ )
	  {
		  if( 0 != PlaySessions[ i ].fsm ) {
			  FSM_Term( PlaySessions[ i ].fsm );
			  PlaySessions[ i ].fsm = 0;
		  }
	  }
  }

  isPlay_in_Livemode_initialised = XFALSE;

	if(isPlay_in_PVRmode_initialised == XTRUE)/*only if play is in pvr mode ,remove from xdevman*/
	{
		XDEVMAN_RemoveDevicesUser(play_phDeviceUser, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
		isPlay_in_PVRmode_initialised = XFALSE;
	}
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	if( PlaySessions  != NULL)
	{
		xfree(PlaySessions);
		PlaySessions=NULL;
	}
#endif

  	return stat;
}

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
PUBFUNC XSTATUS Play_ReleaseFsm(void)
{
    int i =0;
    /* Clear the FSMs for the record modules. */
    for( i = 0; i < PLAY_MAX_HANDLES_NUM; i++ )
    {
        if( 0 == PlaySessions[i].fsm )
            continue;
        FSM_Term( PlaySessions[i].fsm );
        PlaySessions[i].fsm = 0;
    }

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	if( PlaySessions  != NULL)
	{
		xfree(PlaySessions);
		PlaySessions=NULL;
	}
#endif

	isPlay_in_Livemode_initialised = XFALSE;

    return X_OK;

}
#endif
#endif

/*===========================================================================*/
PUBFUNC XSTATUS Play_DebugDisplay(void)
{
	XDEBUG_DEFINE_FUNC("Play_DebugDisplay")

  	XSTATUS	stat = X_OK;

#ifdef PSC_DEBUG_ON

  	XSTATUS	lock_stat = X_ERROR;
	PLAY_HANDLE play_handle = PLAY_HANDLE_ILLEGAL;				/* current entry's handle */
	PLAY_STATE  play_state	= E_PLAY_STATE_UNDEF;

	int			i 			= 0;
	int			count		= 0;							  /* count of active sessions */

	char state_str [MAX_STATE_STRING_LEN] = "";         /* string representing entry state*/
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
	XUCHAR			file_name[PSC_MAX_FILE_NAME] = "";			/* rec file name */

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	XDEBUG_LOW_REPORT_0(0u,"========== playing sessions =========\n");

	/* Print internal message counters. */
	XDEBUG_LOW_REPORT_3(0u, "--- Internal messages sent/received/delivered = %lu/%lu/%lu ---",
					play_sent_int_msg, play_received_int_msg, play_delivered_int_msg );
	if( (play_sent_int_msg >= 0x7FFFFFFF)     ||
		(play_received_int_msg >= 0x7FFFFFFF) ||
		(play_delivered_int_msg >= 0x7FFFFFFF) )	{
		XDEBUG_LOW_REPORT_0(0u, "------ Resetting Internal message counters -------" );
		play_sent_int_msg	   = 0;
		play_received_int_msg  = 0;
		play_delivered_int_msg = 0;
	}

	/* Print session count. */
	XDEBUG_LOW_REPORT_2(0u, "Sessions in use (used): %d (%d)\n",
					play_num_sessions_in_use, play_next_session_id);

	/* Print information on each valid session. */
  	for (i=0; i<PLAY_MAX_HANDLES_NUM; i++) {
		if (PlaySessions[i].session_id != PLAY_SESSION_ID_ILLEGAL) {
			count++;
            stat = PlayGetPlayHandle (&(PlaySessions[i]), &play_handle);

			/* Obtain the external state and convert it to string. */
			if (stat == X_OK) {
                stat = PlayGetPlayState (&(PlaySessions[i]), &play_state);
			}

			if (stat == X_OK) {
                stat = PlayGetStateStr (play_state, state_str);
			}

			/* Convert the item's destination to a string. */
			if (stat == X_OK) {
				stat = TYPE2STR_Xlocator (&(PlaySessions[i].dest), dest_str);
			}

			if (stat == X_OK) {
                stat = Play_GetFileName (play_handle, file_name);
			}

			/* Print the session information. */
			XDEBUG_LOW_REPORT_10
				(0u, "%d] play_handle:0x%x, session: %lu, prog_id: %d, is_mrdvr %d,is_abrVod %d"
				 "xcon: %d, state: %s, dest: %s, file name: %s\n",
				i, play_handle,	PlaySessions[i].session_id,
				PlaySessions[i].prog_id,PlaySessions[i].is_mrdvr,PlaySessions[i].is_abrVod,PlaySessions[i].xcon,
				state_str, dest_str, file_name);
		}
	}

	if (count != play_num_sessions_in_use) {
		XDEBUG_LOW_REPORT_2(0u,"Critical error: should be %d sessions in use, but found %d.\n",
						play_num_sessions_in_use, count);
	}

	XDEBUG_LOW_REPORT_0(0u,"======================================\n");

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

#endif /* PSC_DEBUG_ON */

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
    {
    XDEBUG_DEFINE_FUNC("Play_Notify")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;

    /* Lock the Play module data. */
    if (stat == X_OK) {
        lock_stat = PlayLock ();
        stat = lock_stat;
    }

    if (stat == X_OK) {
        /* Pass notification to the appropriate function according to type of change */
        switch (event) {
            case  E_PSC_EVENT_XCON_PLAY_CREATED:
            case  E_PSC_EVENT_XCON_PLAY_DESTROYED:
            case  E_PSC_EVENT_XCON_PLAY_START:
            case  E_PSC_EVENT_XCON_PLAY_STOPPED:
            case  E_PSC_EVENT_XCON_PLAY_WARNING:
            case  E_PSC_EVENT_XCON_PLAY_ERROR:
            case  E_PSC_EVENT_XCON_PLAY_SPEED_CHANGED:
            case  E_PSC_EVENT_XCON_PLAY_OFFSET_CHANGED:
            case  E_PSC_EVENT_XCON_PLAY_BEGIN_REACHED:
            case  E_PSC_EVENT_XCON_PLAY_END_REACHED:
            case  E_PSC_EVENT_XCON_INTERRUPTION_REACHED_1:
            case  E_PSC_EVENT_XCON_INTERRUPTION_REACHED_2:
            case  E_PSC_EVENT_XCON_CONTENT_INFO_REACHED:
            case  E_PSC_EVENT_NETWORK_PLAY_EOB_REACHED:
            case  E_PSC_EVENT_ABR_BUFFER_UNDERFLOW:
            case  E_PSC_EVENT_ABR_BUFFER_UNDERFLOW_RECOVERED:
            case  E_PSC_EVENT_OFFSET_REACHED:
                stat = PlayHandleXconnChanged (event, pEventData);
                break;
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
            case E_PSC_EVENT_DRM_LICENSE_UPDATE:
                stat = PlayHandleDrmLicenseChanged(event, pEventData);
                break;
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
            case E_PSC_EVENT_RB_STARTED:
            case E_PSC_EVENT_RB_STOPPED:
            case E_PSC_EVENT_RB_START_WARNING:
            case E_PSC_EVENT_RB_PLAY_WARNING:
                stat = RBHandleRBEvent (event, pEventData );
                break;
            case E_PSC_EVENT_SAVED_FROM_RB:
            case E_PSC_EVENT_RECORD_ENDED:
                XDEBUG_LOW_REPORT_0 (0u, "E_PSC_EVENT_RECORD_ENDED is received");
                stat = Play_HandleRecordEndedEvent(event, pEventData);
                break;
#endif

            default:
                break;
            } /* switch */
    }

    /* Unlock the Play module data. */
    if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

        return stat;
    }

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PRVFUNC XSTATUS RBHandleRBEvent (_in_ E_PSC_EVENT event,
               _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("RBHandleRBEvent")
    XSTATUS stat=X_OK;
    int i=0;
    PLAY_SESSION *play_session;

    for (i=0; i < PLAY_MAX_HANDLES_NUM; i++)
    {
        /* If the Xconnection matches ... */
        play_session = &(PlaySessions[i]);

        /* RB notifications are needed only for recording content playback / playback of content which is still a part of RB
         * In case of RB playback (pause and trick modes in live) and playback of recorded content which is not a part of RB,
         * RB_Start() and RB_Stop() won't be called and hence the RB notifications are irrelevant.
         */
        if (IS_PLAYBACK_OF_CONTENT_FROM_RB(play_session))
        {
            if (play_session->rb_handle==pEventData ->rb_data.rb_handle)
            {
                switch (event)
                {
                    case E_PSC_EVENT_RB_STARTED:
                        //  commented the below line because play will just join as a client to an existing RB
                        //  stat = PlayHandleFSMInput (prbstreaming_session,E_RBSTREAMING_INP_RB_STARTED,XTRUE);
                        break;
                    case E_PSC_EVENT_RB_STOPPED:
                        XDEBUG_LOW_REPORT_1 (0u, "Received E_PSC_EVENT_RB_STOPPED for RB %d", play_session->rb_handle );
                        PlayHandleFSMInput(play_session,E_PLAY_INP_RB_STOPPED,XTRUE);
                        break;
                    case E_PSC_EVENT_RB_START_WARNING:

                        break;
                   case E_PSC_EVENT_RB_PLAY_WARNING:
                         break;
                    default :
                    break;
                }
            }
        }
    }

    return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS Play_HandleRecordEndedEvent (_in_ E_PSC_EVENT event,
                _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("Play_HandleRecordEndedEvent")
    XCONNECTION     xconn;
    XPROGRAM_ID     progId;
    XULONG          i;
    XCONN_EXT_INFO  ext_info;
    XSTATUS         stat=XSTATUS_OK;
    XCATHANDLE      cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle = XPROGHANDLE_ILLEGAL;
    PANEL_XCON_STATUS   panel_state = PANEL_XCON_STATUS_UNDEFINED;
    PLAY_SESSION *play_session = NULL;

    /* Retrieve the xconn and prog id of the stopped event */
    if (stat==X_OK)
    {
        xconn = (pEventData->play_record_data).xcon;
        progId = (pEventData->play_record_data).prog_id;
    }

    XDEBUG_LOW_REPORT_2(0u, "xcon:%d prog_id:%d", xconn, progId );

    if(stat==X_OK)
    {
        stat = PVR_GetCatalogHandle(&cat_handle);
    }

    for (i=0; i < PLAY_MAX_HANDLES_NUM; i++)
    {
        /* If the Xconnection matches ... */
        play_session = &(PlaySessions[i]);

        if (IS_PLAYBACK_OF_CONTENT_FROM_RB(play_session) && (play_session->prog_id == progId) && (play_session->end_offset_in_ms == XDURATION_MAX))
        {
            stat = PANEL_GetXConStatus (play_session->xcon, &panel_state);
            if(stat == X_OK && panel_state == PANEL_XCON_STATUS_ACTIVE)
            {
                XDEBUG_LOW_REPORT_0 (0u, "Match found");
                ext_info.INFO.boundary_info.start_position_in_ms = play_session->start_offset_in_ms;

                if(stat==X_OK)
                {
                    stat = XCATALOG_FindById(cat_handle, &prog_handle, progId );

                }

                if(stat == X_OK )
                {
                    stat = XCATALOG_GetPropNumber(
                                            cat_handle,
                                            prog_handle,
                                            E_XCATALOG_PROP_RECORD_END_GT_OFFSET,
                                            &(ext_info.INFO.boundary_info.end_position_in_ms));
                }

                if(stat == X_OK && ext_info.INFO.boundary_info.end_position_in_ms == XDURATION_MAX)
                {
                    stat = XCATALOG_GetPropNumber(
                                            cat_handle,
                                            prog_handle,
                                            E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,
                                            &(ext_info.INFO.boundary_info.end_position_in_ms));
                }

                XDEBUG_LOW_REPORT_3(
                            0u,
                            "New boundary is set to current playback (%d:%d), xconn = %d",
                            ext_info.INFO.boundary_info.start_position_in_ms,
                            ext_info.INFO.boundary_info.end_position_in_ms,
                            play_session->xcon);

                XMW_SetXconnExtendedInfo(
                                play_session->xcon,
                                PB_FILE_VIRTUAL_BOUNDARY_INFO,
                                &ext_info);

                /*Access mode will not be set to XPVR_RB_ACCESS_MODE_PLAYBACK in case RB playback*/

                RB_SetAccessMode(play_session->rb_handle, XPVR_RB_ACCESS_MODE_PLAYBACK);
            }
        }
    }
    return stat;
}
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
/*===========================================================================*/
/*!<
  \Description: Returns whether the playback is playback of content from RB or normal playback
  \Parameters: xconn : xconn of the playback
  \Returns: XTRUE if the playback is playback of content from RB or else returns XFALSE
\*===========================================================================*/
PUBFUNC XBOOL Play_IsContentPlayedFromRB (_in_ XCONNECTION xconn )
{
    XDEBUG_DEFINE_FUNC("Play_IsContentPlayedFromRB")

    XSTATUS stat = X_OK;
    XUCHAR idx;
    XSTATUS lock_stat = X_ERROR;
    RB_HANDLE rbHandle=RB_HANDLE_ILLEGAL;
    PLAY_SESSION *play_session = NULL;
    /* lock the transcode module data */
    if (stat == X_OK)
    {
        lock_stat = PlayLock ();
        stat = lock_stat;
    }

    if (stat==X_OK)
    {
        stat=RB_FindByXconn(xconn,&rbHandle);
    }

    /* locate object according to program id */
    for (idx = 0; idx < PLAY_MAX_HANDLES_NUM; idx ++)
    {
        play_session = &(PlaySessions[idx]);

        if(play_session->rb_handle == rbHandle && IS_PLAYBACK_OF_CONTENT_FROM_RB(play_session))
        {
             /* Unlock the play module data. */
            if (lock_stat == X_OK)
            {
                lock_stat = PlayUnlock ();
                if (stat == X_OK)
                {
                    stat = lock_stat;
                }
            }
            return XTRUE;
        }
    }

     /* Unlock the play module data. */
    if (lock_stat == X_OK)
    {
        lock_stat = PlayUnlock ();
        if (stat == X_OK)
        {
            stat = lock_stat;
        }
    }
    return XFALSE;
}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS Play_ReceiveMsg (_in_  XMSG *msg)
{
	XDEBUG_DEFINE_FUNC("Play_ReceiveMsg")

  	XSTATUS	stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
  	PLAY_SESSION *this = XNULL; /* Play session to receive the message */

	/* lock the play module data */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		play_received_int_msg++;  /* Count the internal message as received. */
	}

	/* Locate the message target. */
	if (stat == X_OK) {
        stat = PlayFindThisBySessionId (getMsgSessionId(msg), &this);
	}

	/* Dispatch the message to the appropriate handler. */
	if (stat == X_OK) {
  		switch (getMsgType(msg)) {
			case E_PLAY_MSG_TYPE_FSM:
				stat = PlayHandleFSMInput (this, getMsgFsmInput(msg), XFALSE);
				if (stat == X_OK) {
					play_delivered_int_msg++;  /* Count the internal message as delivered */
				}

				break;
			default:
				XDEBUG_ASSERT_ZERO ("Unknown message type");
				break;
  		}
	}

	/* unlock the play module data */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_Start(
						   _in_  XPROGRAM_ID prog_id,
						   _in_  XLOCATOR  *pDest,
						   _in_  PBAG_HANDLE pbag_handle,
						   _in_  XBOOL is_rb_playback,
						   _out_ PLAY_HANDLE *pPlay_handle)
{
	XDEBUG_DEFINE_FUNC("Play_Start")

	XSTATUS				stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	PLAY_SESSION *		pPlaySession = XNULL;	/* the play session object */
	XBOOL				is_new = XFALSE; /* whether this is a new playback or not */
	XBOOL				isPVREnabled = XTRUE;
	XPVR_ENABLED_INFO	enabledInfo;		/* which PVR activity is enabled/disabled */
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    RB_HANDLE           rbHandle = RB_HANDLE_ILLEGAL;
    XDURATION           start_offset_in_ms=XDURATION_MAX;
    XDURATION           last_viewed_offset_in_ms=XDURATION_MAX;
    XDURATION           end_offset_in_ms=XDURATION_MAX;
    XBOOL               is_playback_of_content_from_rb=XFALSE;
#endif

#ifdef XTVSER_FEATURE_HDD_EXTENDER
	XBOOL 				isEntitled=XFALSE ;
    XCATHANDLE          playCatalogHandle = XCATHANDLE_ILLEGAL;
	XULONG              content_move_state =E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;
	XPROGHANDLE			prog_handle = XPROGHANDLE_ILLEGAL;

#endif

	/* Milestone information */

	/* The following variables are encased in #if to prevent compiler warnings when not used. */
	#if defined(XDEBUG_MILESTONES) || defined(XDEBUG_FLD_COMPILE_LEVEL)
	XUCHAR			 dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
	#endif

	#ifdef XDEBUG_MILESTONES
	XCONNECTION		 xconn;
	#endif

	#if defined(XDEBUG_FLD_COMPILE_LEVEL) || defined(XDEBUG_MILESTONES)
	XLONG			 speed;
	XPOSITION_OFFSET origin;
	XDURATION		 position_in_ms;
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    XDURATION        end_position;
#endif
	#endif
	*pPlay_handle = PLAY_HANDLE_ILLEGAL;

	/* Check if playback is disabled. */
    if (Play_GetIsPlaybackDisabled() == XTRUE) {
        stat = X_ERROR;
    }

	/* lock the play module data */
	if (stat == X_OK)
    {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    Play_Pbag_GetBoundaryPBInformation(pbag_handle,
                                       &rbHandle,
                                       &start_offset_in_ms,
                                       &last_viewed_offset_in_ms,
                                       &end_offset_in_ms);
    Play_Pbag_GetIs_playback_of_content_from_rb(pbag_handle,
                                                &is_playback_of_content_from_rb);
    XDEBUG_LOW_REPORT_1 (0u, "is_playback_of_content_from_rb:%d", is_playback_of_content_from_rb );
#endif

	/* Check PVR functionality permission (CA-controlled). */
	if (stat == X_OK)
		stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);
	if ((stat == X_OK) && (isPVREnabled == XFALSE) &&
		(enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL ||
		 enabledInfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY))
		stat = XSTATUS_PVR_NOT_ENABLED;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
	stat = Play_GetCatalogHandle(&playCatalogHandle);
	if((stat == X_OK)&&(playCatalogHandle!=XCATHANDLE_ILLEGAL))
	{
    	stat = XCATALOG_FindById(playCatalogHandle,&prog_handle,prog_id);
		if(stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber(playCatalogHandle,prog_handle,E_XCATALOG_PROP_CONTENT_MOVE_STATE,(XULONG *)&content_move_state);
			if((stat == X_OK)&&(content_move_state == E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE))
			{/* incase the content has moved to external disk check for ehdd entitlement*/

			      stat = XSETUP_GetEntitlement(XSETUP_FEATURE_EHDD_ENTITLEMENT,&isEntitled);
				  if ((stat == X_OK) && (isEntitled == XFALSE))
			  	  {
			  	 	stat = XSTATUS_EHDD_NOT_ENABLED ;
			  	    XDEBUG_LOW_REPORT_3(0u,"Ehdd disabled for prog_id:%d, play handle:0x%x, stat:%d \n",prog_id, *pPlay_handle, stat);
			  	  }

			}
		}
	}
#endif
	/* Allocate a new playback (or return existing playback session). */
	if (stat == X_OK)
    {
        stat = PlayAllocateNew (prog_id,XFALSE ,XNULL,pDest, &pPlaySession, &is_new);
	}
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    pPlaySession->rb_handle = rbHandle;
    pPlaySession->is_playback_of_content_from_rb = is_playback_of_content_from_rb;
#endif
	/* If this is a new playback configure and start it. */
	if ((stat == X_OK) && (is_new == XTRUE)) {

		/* Extract the information needing to be saved from the Pbag. */
		stat = Play_Pbag_GetIsPreviewMode(pbag_handle, &pPlaySession->is_preview);
		stat = Play_Pbag_GetLedMode(pbag_handle, &pPlaySession->led_mode);

		/* Get the chosen stop mode, if any. If none, ignore stat. Stop
		 * mode will be left unchanged (see PlayInitializeEntry)
		 * Note: XSTOP_MODE_INVALID may not be used.
		 */
		stat = Play_Pbag_GetStopMode(pbag_handle, &pPlaySession->stop_mode);
		if (stat == XSTATUS_NOT_INITIALIZED)
			stat = X_OK;

		if( ( ((int)pPlaySession->stop_mode) < XSTOP_MODE_DEFAULT ) ||
			( pPlaySession->stop_mode >= XSTOP_MODE_INVALID ) )
		{
			XDEBUG_ERROR_1(0u,"Illegal stop mode: %d", pPlaySession->stop_mode);
			XDEBUG_ASSERT(0);
			stat = XSTATUS_PARAM_ERROR;
		}

		stat = Play_Pbag_GetDecoderType(pbag_handle, &pPlaySession->decoder_type);
		if (stat == XSTATUS_NOT_INITIALIZED)
			stat = X_OK;
		if( ( ((int)pPlaySession->decoder_type) < XDECODER_TYPE_DEFAULT ) ||
			( pPlaySession->decoder_type > XDECODER_TYPE_4K ) )
		{
			XDEBUG_ERROR_1(0u,"Illegal DECODER_TYPE: %d", pPlaySession->decoder_type);
			XDEBUG_ASSERT(0);
			stat = XSTATUS_PARAM_ERROR;
		}
		pPlaySession -> is_rb = is_rb_playback;
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
      if(is_playback_of_content_from_rb)
        {
            pPlaySession ->start_offset_in_ms = start_offset_in_ms;
            pPlaySession ->last_viewed_offset_in_ms = last_viewed_offset_in_ms;
            pPlaySession ->end_offset_in_ms = end_offset_in_ms;
        }
#endif
		if (stat == X_OK) {
			/* Set properties, setup/start xconnection & state machine function. */
			stat = PlayStartPlaying (pPlaySession, pbag_handle);

			if (stat == X_OK) {
				/*  Return the play handle .*/
				stat = PlayGetPlayHandle (pPlaySession, pPlay_handle);
			} else {	/* Error during Start Play. */

				/* Release the xconnection if the start failed. */
				if ((pPlaySession -> is_first) && (pPlaySession -> xcon != XCONNECTION_INVALID)) {
					PANEL_Stop (pPlaySession -> xcon, pPlaySession -> stop_mode);
					PANEL_AllowRelease (pPlaySession -> xcon);
				}
			}
		}

		/* If the play start failed... */
		if (stat != X_OK) {
			/* Release the play session. */
            PlayFree (pPlaySession);
		}

	} else {
		/* If playback already exists return an error. */
		if (stat == X_OK) {
			stat = PLAY_ERR_ALREADY_PLAYING;
		}
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"started playing prog_id:%d, play handle:0x%x, stat:%d \n",prog_id, *pPlay_handle, stat);

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	if (stat == X_OK) {
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
		TYPE2STR_Xlocator( &(pPlaySession->dest), dest_str);
		stat = Play_Pbag_GetAll(pbag_handle, &speed, &origin, &position_in_ms, &end_position, XNULL, XNULL, XNULL, XNULL, XNULL);
		XDEBUG_LOW_REPORT_9(
			XDEBUG_LEVEL_MILESTONE,
			"started playing prog_id:%d, xcon:%d, play handle:0x%x, speed:%d, "
			"origin:%d, position_in_ms:%d,end_position:%d, dest:%s, stat:%d \n",
			prog_id, pPlaySession->xcon, *pPlay_handle, speed,
			origin, position_in_ms,end_position, dest_str, stat);
#else
		TYPE2STR_Xlocator( &(pPlaySession->dest), dest_str);
		stat = Play_Pbag_GetAll(pbag_handle, &speed, &origin, &position_in_ms, XNULL, XNULL, XNULL);
		XDEBUG_LOW_REPORT_8(
			XDEBUG_LEVEL_MILESTONE,
			"started playing prog_id:%d, xcon:%d, play handle:0x%x, speed:%d, "
			"origin:%d, position_in_ms:%d, dest:%s, stat:%d \n",
			prog_id, pPlaySession->xcon, *pPlay_handle, speed,
			origin, position_in_ms, dest_str, stat);
#endif
	}
	else {
		XDEBUG_MILESTONE_3( 0u,
			"started playing prog_id:%d, play handle:0x%x, stat:%d \n",
			prog_id, *pPlay_handle, stat);
	}
#endif

#ifdef XDEBUG_MILESTONES
	TYPE2STR_Xlocator( pDest, dest_str);
	if (pPlaySession != XNULL) {
		xconn = pPlaySession->xcon;
	} else {
		xconn = XCONNECTION_INVALID;
	}
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
	stat = Play_Pbag_GetAll(pbag_handle, &speed, &origin, &position_in_ms,&end_position, XNULL, XNULL, XNULL,&rbHandle);

	MIL_LOG_8(
		stat,
		START_PLAY_REQUEST__PROG_ID_d_XCON_d_DEST_s_ORIGIN_d_OFFSET_IN_MS_d_SPEED_d_IS_RB_d,
		prog_id,		xconn,		dest_str,	origin,
		position_in_ms, end_position,	speed,		is_rb_playback);
#else
	stat = Play_Pbag_GetAll(pbag_handle, &speed, &origin, &position_in_ms, XNULL, XNULL, XNULL);

	MIL_LOG_7(
		stat,
		START_PLAY_REQUEST__PROG_ID_d_XCON_d_DEST_s_ORIGIN_d_OFFSET_IN_MS_d_SPEED_d_IS_RB_d,
		prog_id,		xconn,		dest_str,	origin,
		position_in_ms,	speed,		is_rb_playback);
#endif
#endif


	return stat;
}


/*===========================================================================*/

PUBFUNC XSTATUS Play_StartProgramEx(
						   _in_  XLOCATOR		 *pSrc,
						   _in_  XLOCATOR 	     *pDest,
						   _in_  PBAG_HANDLE pbag_handle,
						   _out_ PLAY_HANDLE *pPlay_handle)
{
	XDEBUG_DEFINE_FUNC("Play_StartProgramEx")

	XSTATUS				stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	PLAY_SESSION *		pPlaySession = XNULL;	/* the play session object */
	XBOOL				is_new = XFALSE; /* whether this is a new playback or not */


	/* Milestone information */

	/* The following variables are encased in #if to prevent compiler warnings when not used. */
	#if defined(XDEBUG_MILESTONES) || defined(XDEBUG_FLD_COMPILE_LEVEL)
	XUCHAR			 dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
	#endif

	#ifdef XDEBUG_MILESTONES
	XCONNECTION		 xconn;
	#endif

	#if defined(XDEBUG_FLD_COMPILE_LEVEL) || defined(XDEBUG_MILESTONES)
	XLONG			 speed;
	XPOSITION_OFFSET origin;
	XDURATION		 position_in_ms;
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    XDURATION		 end_position;
#endif
	#endif
	*pPlay_handle = PLAY_HANDLE_ILLEGAL;

#if 0
/*commented for MRDVR*/
	/* Check if playback is disabled. */
    if (Play_GetIsPlaybackDisabled() == XTRUE) {
        stat = X_ERROR;
    }
#endif

	/* lock the play module data */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

#if 0
	/*commented for MRDVR*/


	/* Check PVR functionality permission (CA-controlled). */
	if (stat == X_OK)
		stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);


	if ((stat == X_OK) && (isPVREnabled == XFALSE) &&
		(enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL ||
		 enabledInfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY))
		stat = XSTATUS_PVR_NOT_ENABLED;

#endif




	/* Allocate a new playback (or return existing playback session). */
	if (stat == X_OK) {
        stat = PlayAllocateNew (XPROGRAM_ID_ILLEGAL,XTRUE,pSrc,pDest, &pPlaySession, &is_new);
	}
	pPlaySession -> is_mrdvr = XTRUE;

	/* If this is a new playback configure and start it. */
	if ((stat == X_OK) && (is_new == XTRUE)) {

		/* Extract the information needing to be saved from the Pbag. */
		stat = Play_Pbag_GetIsPreviewMode(pbag_handle, &pPlaySession->is_preview);
		stat = Play_Pbag_GetLedMode(pbag_handle, &pPlaySession->led_mode);

		/**Storing extra info to play session required for AMS logging*/
		stat = Play_Pbag_GetRemoteLoggingContent(pbag_handle, pPlaySession->remote_playback_detail.ex_content_logging_details);

		/* Get the chosen stop mode, if any. If none, ignore stat. Stop
		 * mode will be left unchanged (see PlayInitializeEntry)
		 * Note: XSTOP_MODE_INVALID may not be used.
		 */
		stat = Play_Pbag_GetStopMode(pbag_handle, &pPlaySession->stop_mode);
		if (stat == XSTATUS_NOT_INITIALIZED)
			stat = X_OK;

		if( ( ((int)pPlaySession->stop_mode) < XSTOP_MODE_DEFAULT ) ||
			( pPlaySession->stop_mode >= XSTOP_MODE_INVALID ) )
		{
			XDEBUG_ERROR_1(0u,"Illegal stop mode: %d", pPlaySession->stop_mode);
			XDEBUG_ASSERT(0);
			stat = XSTATUS_PARAM_ERROR;
		}

		stat = Play_Pbag_GetDecoderType(pbag_handle, &pPlaySession->decoder_type);
		if (stat == XSTATUS_NOT_INITIALIZED)
			stat = X_OK;
		if( ( ((int)pPlaySession->decoder_type) < XDECODER_TYPE_DEFAULT ) ||
			( pPlaySession->decoder_type > XDECODER_TYPE_4K ) )
		{
			XDEBUG_ERROR_1(0u,"Illegal DECODER_TYPE: %d", pPlaySession->decoder_type);
			XDEBUG_ASSERT(0);
			stat = XSTATUS_PARAM_ERROR;
		}
		pPlaySession -> is_rb = XFALSE;

		if (stat == X_OK) {
			/* Set properties, setup/start xconnection & state machine function. */
			stat = PlayStartPlaying (pPlaySession, pbag_handle);

			if (stat == X_OK) {
				/*  Return the play handle .*/
				stat = PlayGetPlayHandle (pPlaySession, pPlay_handle);
			} else {	/* Error during Start Play. */

				/* Release the xconnection if the start failed. */
				if ((pPlaySession -> is_first) && (pPlaySession -> xcon != XCONNECTION_INVALID)) {
					PANEL_Stop (pPlaySession -> xcon, pPlaySession -> stop_mode);
					PANEL_AllowRelease (pPlaySession -> xcon);
				}
			}
		}

		/* If the play start failed... */
		if (stat != X_OK) {
			/* Release the play session. */
            PlayFree (pPlaySession);
		}

	} else {
		/* If playback already exists return an error. */
		if (stat == X_OK) {
			stat = PLAY_ERR_ALREADY_PLAYING;
		}
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

	XDEBUG_LOW_REPORT_2(0u,"started MRDVR  playing , play handle:0x%x, stat:%d \n",*pPlay_handle, stat);

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	if (stat == X_OK) {
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
		TYPE2STR_Xlocator( &(pPlaySession->dest), dest_str);
		stat = Play_Pbag_GetAll(pbag_handle, &speed, &origin, &position_in_ms,&end_position, XNULL, XNULL, XNULL, XNULL, XNULL);
		XDEBUG_LOW_REPORT_8(
			XDEBUG_LEVEL_MILESTONE,
			"started playing  xcon:%d, play handle:0x%x, speed:%d, "
			"origin:%d, position_in_ms:%d,end_position:%d, dest:%s, stat:%d \n",
			pPlaySession->xcon, *pPlay_handle, speed,
			origin, position_in_ms,end_position, dest_str, stat);
#else
		TYPE2STR_Xlocator( &(pPlaySession->dest), dest_str);
		stat = Play_Pbag_GetAll(pbag_handle, &speed, &origin, &position_in_ms, XNULL, XNULL, XNULL);
		XDEBUG_LOW_REPORT_7(
			XDEBUG_LEVEL_MILESTONE,
			"started playing  xcon:%d, play handle:0x%x, speed:%d, "
			"origin:%d, position_in_ms:%d, dest:%s, stat:%d \n",
			pPlaySession->xcon, *pPlay_handle, speed,
			origin, position_in_ms, dest_str, stat);

#endif
	}
	else {
		XDEBUG_MILESTONE_2( 0u,
			"started playing play handle:0x%x, stat:%d \n",*pPlay_handle, stat);
	}
#endif

	return stat;
}


PUBFUNC XSTATUS Play_StartProgramABRVOD( _in_  XLOCATOR		 *pSrc,
						   _in_  XLOCATOR 	     *pDest,
						   _in_  PBAG_HANDLE pbag_handle,
						    _in_ XPROGRAM_ID prog_id,
						   _out_ PLAY_HANDLE *pPlay_handle)


{
	XDEBUG_DEFINE_FUNC("Play_Start")

	XSTATUS				stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	PLAY_SESSION *		pPlaySession = XNULL;	/* the play session object */
	XBOOL				is_new = XFALSE; /* whether this is a new playback or not */
	XBOOL				isPVREnabled = XTRUE;
	XPVR_ENABLED_INFO	enabledInfo;		/* which PVR activity is enabled/disabled */

	/* Milestone information */

	/* The following variables are encased in #if to prevent compiler warnings when not used. */
	#if defined(XDEBUG_MILESTONES) || defined(XDEBUG_FLD_COMPILE_LEVEL)
	XUCHAR			 dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
	#endif

	#ifdef XDEBUG_MILESTONES
	XCONNECTION		 xconn;
	#endif

	#if defined(XDEBUG_FLD_COMPILE_LEVEL) || defined(XDEBUG_MILESTONES)
	XLONG			 speed;
	XPOSITION_OFFSET origin;
	XDURATION		 position_in_ms;
	#endif
	*pPlay_handle = PLAY_HANDLE_ILLEGAL;

#ifdef XTVSER_FEATURE_DRM_ABR_VOD
	HFECM_TYPE temp_HFECM_TYPE;
	PHYSICAL_CONTENT_ID temp_PHYSICAL_CONTENT_ID;
#endif



	#if 0
	/* Check if playback is disabled. */
    if (Play_GetIsPlaybackDisabled() == XTRUE) {
        stat = X_ERROR;
    }

	#endif

	/* lock the play module data */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	#if 0
	commenting for abrvod
	/* Check PVR functionality permission (CA-controlled). */
	if (stat == X_OK)
		stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);

	if ((stat == X_OK) && (isPVREnabled == XFALSE) &&
		(enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL ||
		 enabledInfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY))
		stat = XSTATUS_PVR_NOT_ENABLED;

	#endif

	/* Allocate a new playback (or return existing playback session). */
	/*Passing XTRUE as the second argument so that this works like mrdvr*/
	if (stat == X_OK) {
        stat = PlayAllocateNew (XPROGRAM_ID_ILLEGAL,XTRUE ,pSrc,pDest, &pPlaySession, &is_new);
	}

	pPlaySession->is_abrVod = XTRUE;

	//if (stat == X_OK)
		//stat = Play_SessionConfigure(pPlaySession,pbag_handle);

	/*A new session has to be configured*/

	/* If this is a new playback configure and start it. */
	if ((stat == X_OK) && (is_new == XTRUE)) {

		/* Extract the information needing to be saved from the Pbag. */
		stat = Play_Pbag_GetIsPreviewMode(pbag_handle, &pPlaySession->is_preview);
		stat = Play_Pbag_GetLedMode(pbag_handle, &pPlaySession->led_mode);

#ifdef XTVSER_FEATURE_DRM_ABR_VOD

		temp_HFECM_TYPE.data = pPlaySession->hfcem.data;
		temp_PHYSICAL_CONTENT_ID.physical_content_identifier = pPlaySession->physical_content_id.physical_content_identifier;

		stat = Play_Pbag_GetAbrVodFields(pbag_handle, &(pPlaySession->offer_id),
										 &(pPlaySession->drm_flags),
										 (XUCHAR *)&(pPlaySession->content_id),
										 &(pPlaySession->content_id_len),
									     &temp_HFECM_TYPE,
										 &temp_PHYSICAL_CONTENT_ID,
										 &pPlaySession->initial_play_position,
										 &pPlaySession->delivery_type
										 );

		if(stat == X_OK) {
			pPlaySession->hfcem.length = temp_HFECM_TYPE.length;
			pPlaySession->physical_content_id.length = temp_PHYSICAL_CONTENT_ID.length;
		}
#endif

		/* Get the chosen stop mode, if any. If none, ignore stat. Stop
		 * mode will be left unchanged (see PlayInitializeEntry)
		 * Note: XSTOP_MODE_INVALID may not be used.
		 */
		stat = Play_Pbag_GetStopMode(pbag_handle, &pPlaySession->stop_mode);
		if (stat == XSTATUS_NOT_INITIALIZED)
			stat = X_OK;

		if( ( ((int)pPlaySession->stop_mode) < XSTOP_MODE_DEFAULT ) ||
			( pPlaySession->stop_mode >= XSTOP_MODE_INVALID ) )
		{
			XDEBUG_ERROR_1(0u,"Illegal stop mode: %d", pPlaySession->stop_mode);
			XDEBUG_ASSERT(0);
			stat = XSTATUS_PARAM_ERROR;
		}


		pPlaySession -> is_rb = XFALSE;

		if (stat == X_OK) {
			/* Set properties, setup/start xconnection & state machine function. */
			stat = PlayStartPlaying (pPlaySession, pbag_handle);

			if (stat == X_OK) {
				/*  Return the play handle .*/
				stat = PlayGetPlayHandle (pPlaySession, pPlay_handle);
			} else {	/* Error during Start Play. */

				/* Release the xconnection if the start failed. */
				if ((pPlaySession -> is_first) && (pPlaySession -> xcon != XCONNECTION_INVALID)) {
					PANEL_Stop (pPlaySession -> xcon, pPlaySession -> stop_mode);
					PANEL_AllowRelease (pPlaySession -> xcon);
				}
			}
		}

		/* If the play start failed... */
		if (stat != X_OK) {
			/* Release the play session. */
            PlayFree (pPlaySession);
		}

	} else {
		/* If playback already exists return an error. */
		if (stat == X_OK) {
			stat = PLAY_ERR_ALREADY_PLAYING;
		}
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

	XDEBUG_LOW_REPORT_2(0u,"started playing Abrvod, play handle:0x%x, stat:%d \n",*pPlay_handle, stat);
#if 0
#ifdef XDEBUG_FLD_COMPILE_LEVEL
	if (stat == X_OK) {
		TYPE2STR_Xlocator( &(pPlaySession->dest), dest_str);
		stat = Play_Pbag_GetAll(pbag_handle, &speed, &origin, &position_in_ms, XNULL, XNULL, XNULL);
		XDEBUG_LOW_REPORT_8(
			XDEBUG_LEVEL_MILESTONE,
			"started playing prog_id:%d, xcon:%d, play handle:0x%x, speed:%d, "
			"origin:%d, position_in_ms:%d, dest:%s, stat:%d \n",
			prog_id, pPlaySession->xcon, *pPlay_handle, speed,
			origin, position_in_ms, dest_str, stat);
	}
	else {
		XDEBUG_MILESTONE_2( 0u,
			"started playing play handle:0x%x, stat:%d \n",*pPlay_handle, stat);
	}
#endif

#endif

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_Stop(_in_  PLAY_HANDLE play_handle)
{
	XDEBUG_DEFINE_FUNC("Play_Stop")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION		*this = XNULL;   /* playback session object */
	XBOOL				is_another_xconn = XFALSE;

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated Play session object. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}

	/* Set the reason as "requested". */
	if ((stat==X_OK) && (PVR_IsReasonOK (this -> last_xcon_reason) == XTRUE)) {
		this -> last_xcon_reason = E_REC_ERR_REASON_REQUESTED;
	}
	/* Check for another playback on the same xconnection, even one that has stopped. */
    if (stat==X_OK) {
        stat = PlayIsExistAnotherXcon (this, XFALSE, &is_another_xconn);
	}

	/* Send an internal message to initiate the stop process. */
	if (stat == X_OK) {
	  	/* Send an internal message to initiate the requested stop process. */

		/* If there is another playback on the same xconnection, then the abort
		   request needs to be executed synchronously to avoid a race condition. */

        stat = PlaySendNotify (this, E_PSC_EVENT_PLAY_STOPPING, is_another_xconn);

		if (is_another_xconn == XTRUE) {
			/* Issue the ABORT message synchronously. */
			stat = PlayHandleFSMInput (this, E_PLAY_INP_ABORT, XFALSE);
		} else {
			/* Issue the ABORT message asynchronously. */
			stat = PlayHandleFSMInput (this, E_PLAY_INP_ABORT, XTRUE);
		}
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	if (stat == X_OK) {
		XDEBUG_MILESTONE_4( 0u,
			"stopped playing prog_id:%d, xcon:%d, play handle:0x%x, stat:%d \n",
			this->prog_id, this->xcon, play_handle, stat);
	}
	else {
		XDEBUG_MILESTONE_3( 0u,
			"stopped Play of prog_id:%d, play handle:0x%x, stat:%d \n",
			this -> prog_id, play_handle, stat);
	}

	XDEBUG_HIGH_REPORT_3(0u,"stopped playing prog_id:%d, play handle:0x%x, stat:%d \n",	this -> prog_id, play_handle, stat);
	if (this != XNULL) {
		MIL_LOG_2(stat, STOP_PLAY_REQUEST__PROG_ID_d_XCON_d, this->prog_id, this->xcon);
	}
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_ConfigUpdate(XCONNECTION xconn, PBAG_HANDLE handle) {
	XDEBUG_DEFINE_FUNC("Play_ConfigUpdate")
	XSTATUS				stat						= X_OK;
	int					pvr_index;

	XLED_MODE			led_mode;
	XSTOP_MODE			stop_mode;

	XBOOL				speed_isSet					= XFALSE;
	XBOOL				origin_isSet				= XFALSE;
	XBOOL				position_in_ms_isSet		= XFALSE;
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    XBOOL				end_position_in_ms_isSet	= XFALSE;
#endif
	XBOOL				preview_isSet				= XFALSE;
	XBOOL				led_mode_isSet				= XFALSE;
	XBOOL				stop_mode_isSet				= XFALSE;

	XBOOL				isFound						= XFALSE;
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    XBOOL               rbHandle_isSet              = XFALSE;
    XBOOL               is_recorded_play_back_isSet  =XFALSE;
#endif
	E_PLAY_INT_STATES	internal_play_state = E_PLAY_INT_ST_NULL;
	PLAY_SESSION		*this;
	PLAY_HANDLE			play_handle;

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
	XPVR_STAT_GO( Play_Pbag_GetAllSetItems(handle,
										   XNULL,			&speed_isSet,
										   XNULL,			&origin_isSet,
										   XNULL,			&position_in_ms_isSet,
										   XNULL,           &end_position_in_ms_isSet,
										   XNULL,			&preview_isSet,
										   &led_mode,		&led_mode_isSet,
										   &stop_mode,		&stop_mode_isSet,
										   XNULL,           &rbHandle_isSet,
										   XNULL,           &is_recorded_play_back_isSet) );
#else
	XPVR_STAT_GO( Play_Pbag_GetAllSetItems(handle,
										   XNULL,			&speed_isSet,
										   XNULL,			&origin_isSet,
										   XNULL,			&position_in_ms_isSet,
										   XNULL,			&preview_isSet,
										   &led_mode,		&led_mode_isSet,
										   &stop_mode,		&stop_mode_isSet) );

#endif
	/* Check for illegal/unsupported settings. */
	if (preview_isSet) {
		XDEBUG_ASSERT_ZERO("Illegal update of preview mode.");
	}

	if (speed_isSet) {
		XDEBUG_ASSERT_ZERO("Speed update not supported.");
	}

	if (origin_isSet || position_in_ms_isSet) {
		XDEBUG_ASSERT_ZERO("Position update not supported.");
	}

	for (pvr_index = 0; pvr_index < PLAY_MAX_HANDLES_NUM; pvr_index++) {
		this = &PlaySessions[pvr_index];
		if ((this->session_id != PLAY_SESSION_ID_ILLEGAL) && (this->xcon == xconn)) {
			XPVR_STAT_GO( PlayGetFSMState (this, &internal_play_state) );

			if (internal_play_state == E_PLAY_INT_ST_RUNNING) {
				isFound = XTRUE;
				PlayGetPlayHandle(this, &play_handle);

				/* Update internal information */
				if (stop_mode_isSet)
					this->stop_mode = stop_mode;

				if (led_mode_isSet) {
					this->led_mode = led_mode;
					XPVR_STAT_GO( PVR_SetLED () );
				}
			}
		}
	}

XPVR_EXIT_POINT;
	/* If no play entity found, return NOT FOUND error code. */
	if (!isFound)
		XPVR_STAT_UPDATE(PLAY_ERR_NOT_FOUND);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_SetSpeed(_in_  PLAY_HANDLE play_handle,
			  	_in_  XLONG  speed)
{
	XDEBUG_DEFINE_FUNC("Play_SetSpeed")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;   /* playback session object */

	/* internal state - (whether playback running) */
	E_PLAY_INT_STATES internal_play_state = E_PLAY_INT_ST_NULL;

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated Play session object */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}
	/* Check the state - speed may be set only if the connection is running. */
	if (stat == X_OK) {
        stat = PlayGetFSMState (this, &internal_play_state);
	}

	if (stat == X_OK) {
		/* If currently running, call the PANEL to set the speed. */
		if (internal_play_state == E_PLAY_INT_ST_RUNNING) {
			stat = PANEL_PlaySetSpeed (this -> xcon, speed);
		} else {
			stat = PLAY_ERR_NOT_RUNNING;
		}
	}

	/* Unlock the play module data */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	if (stat == X_OK) {
		XDEBUG_MILESTONE_5( 0u,
						"set speed:%d, prog_id:%d, xcon:%d, play handle:0x%x, stat:%d \n",
						speed, this->prog_id, this->xcon, play_handle, stat);
	}
	else {
		XDEBUG_MILESTONE_3( 0u, "set speed:%d, play handle:0x%x, stat:%d \n",
						speed, play_handle, stat);
	}

	XDEBUG_HIGH_REPORT_3(0u,"finished speed:%d, play handle:0x%x, stat:%d \n",	speed, play_handle, stat);
	if (this != XNULL) {
		MIL_LOG_2(stat, SET_PLAY_SPEED_REQUEST__XCON_d_SPEED_d, this->xcon, speed);
	}
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_SetPosition(_in_  PLAY_HANDLE play_handle,
 						_in_  XPOSITION_OFFSET pos_origin,
 						_in_  XDURATION  pos_in_ms)
{
	XDEBUG_DEFINE_FUNC("Play_SetPosition")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;   /* playback session object */

	E_PLAY_INT_STATES internal_play_state = E_PLAY_INT_ST_NULL; /* internal state */

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated play session object. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}

	if (stat == X_OK) {
        stat = PlayGetFSMState (this, &internal_play_state);
	}
	/* Check the state - offset may be set only if the connection is running. */
	if (stat == X_OK) {
		/* If currently running, call panel to set the offset. */
		if (internal_play_state == E_PLAY_INT_ST_RUNNING) {
			stat = PANEL_PlaySetOffset (this -> xcon, pos_origin, pos_in_ms);
		} else {
			stat = PLAY_ERR_NOT_RUNNING;
		}
	}
	/* unlock the play module data */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	if (stat == X_OK) {
		XDEBUG_MILESTONE_6( 0u,
			"set position origin:%d, position:%d, prog_id:%d, xcon:%d, play handle:0x%x, stat:%d \n",
			pos_origin, pos_in_ms, this->prog_id, this->xcon, play_handle, stat);
	}
	else {
		XDEBUG_MILESTONE_4( 0u,
			"set position origin:%d, position:%d, play handle:0x%x, stat:%d \n",
			pos_origin, pos_in_ms, play_handle, stat);
	}

	XDEBUG_HIGH_REPORT_4(0u,"finished origin:%d, position:%d, play handle:0x%x, stat:%d \n", pos_origin, pos_in_ms, play_handle, stat);
	if (this != XNULL) {
		MIL_LOG_3(stat, SET_PLAY_POSITION_REQUEST__XCON_d_ORIGIN_d_OFFSET_IN_MS_d, this->xcon, pos_origin, pos_in_ms);
	}
	return stat;
}

/* 22032013: Change done for MRDVR CD:Bill On View Start */
/*===========================================================================*/
PUBFUNC XSTATUS Play_SetTriggerOffset(
						_in_  PLAY_HANDLE play_handle,
 						_in_  XDURATION  pos_in_ms,
 						_in_  XPOSITION_OFFSET pos_origin,
 						_in_  XUSHORT	user_param,
 						_in_  XPVR_OFFSET_NOTIFY_TYPE		notify_type )
{
	XDEBUG_DEFINE_FUNC("Play_SetTriggerOffset")

	XSTATUS 			stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	PLAY_SESSION 		*this = XNULL;   /* playback session object */
	E_PLAY_INT_STATES 	internal_play_state = E_PLAY_INT_ST_NULL; /* internal state */
	XUCHAR				mon_index;
	XDURATION			temp_position;

	XDEBUG_LOW_REPORT_5 (
		0u,
		"play_handle:%d pos_in_ms:%d pos_origin:%d user_param:%d notify_type:%d",
		play_handle,
		pos_in_ms,
		pos_origin,
		user_param,notify_type );


	/* Prerequest : Lock the play module data. */
	if (stat == X_OK)
	{
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Step 1 : Get play instance  */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}
	XDEBUG_LOW_REPORT_2 ( 0u, "playing program id:%d stat:%d", this->prog_id, stat );



	/* Step 2 : Get the state of play instance */
	if(stat==X_OK)
	{
        stat = PlayGetFSMState (this, &internal_play_state);
	}
	XDEBUG_LOW_REPORT_2 ( 0u, "stat:%d play_state:%d", stat, internal_play_state );

	/* Step 3 : Return failure if the state is not RUNNING */
	if (stat == X_OK)
			{
		if(internal_play_state != E_PLAY_INT_ST_RUNNING)
				{
			XDEBUG_LOW_REPORT_0 (0u , "Given play session is not in RUNNING state" );
			stat = PLAY_ERR_NOT_RUNNING;
		}
				}

	/* Step 4 : Return failure if the offset is not from START */
	if(stat==X_OK)
	{
		if (pos_origin!=XPOSITION_OFFSET_START)
				{
			XDEBUG_LOW_REPORT_0 (0u, "Offset type is not supported" );

			stat = XSTATUS_INVALID_PARAMS;
				}
	}

	/* Step 5 : Add a new monitoring client. Return failure of max clients reached */
	if(stat==X_OK)
	{
		for (mon_index = 0; mon_index < MAX_NO_OF_POSITION_MONITORING_CLIENTS; mon_index ++ )
		{
			if(this ->position_monitor[mon_index].IsInUse==XFALSE)
			{
				break;
			}
		}
		if(mon_index >= MAX_NO_OF_POSITION_MONITORING_CLIENTS )
		{
			XDEBUG_LOW_REPORT_0 ( 0u, "No free monitoring index found" );

			stat = XSTATUS_OVER_SIZE;
		}
		else
		{
			XDEBUG_LOW_REPORT_1 (0u, "New monitoring session started on index : %d", mon_index );

			this ->position_monitor[mon_index].IsInUse = XTRUE;
			this ->position_monitor[mon_index].Offset = pos_in_ms;
			this ->position_monitor[mon_index].UserParam = user_param;
			this ->position_monitor[mon_index].prev_offset = 0;
			this ->position_monitor[mon_index].notify_type = notify_type;
		}
	}

	/* Step 7 : Start monitoring  */
	if(stat==X_OK)
	{
		XDEBUG_LOW_REPORT_1 ( 0u, "calling panel to start monitoring on xcon %d", this->xcon);

		stat = PANEL_PositionMonitoring (this ->xcon, XTRUE );
	}

	if(stat == X_OK )
	{
		XDEBUG_LOW_REPORT_1 ( 0u, "calling panel to get current position xcon %d", this->xcon);

		stat = PANEL_PlayGetOffset(this ->xcon, &temp_position);
	}


	/* Post request : unlock the play module data */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}


	XDEBUG_LOW_REPORT_4(0u,"finished origin:%d, position:%d, play handle:0x%x, stat:%d \n", pos_origin, pos_in_ms, play_handle, stat);


	if (this != XNULL)
	{
		MIL_LOG_3(stat, SET_PLAY_POSITION_REQUEST__XCON_d_ORIGIN_d_OFFSET_IN_MS_d, this->xcon, pos_origin, pos_in_ms);
	}
	return stat;
}

/* 22032013: Change done for MRDVR CD:Bill On View End */

/*===========================================================================*/
PUBFUNC XSTATUS Play_SetStopMode(_in_  PLAY_HANDLE play_handle,
							  	 _in_  XSTOP_MODE stop_mode)
{
	XDEBUG_DEFINE_FUNC("Play_SetStopMode")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;   /* playback session object */

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated Play session object */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}

	if (stat == X_OK) {
		this -> stop_mode = stop_mode;
	}

	/* Unlock the play module data */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	if (stat == X_OK) {
		XDEBUG_MILESTONE_5( 0u,
						"set stop mode:%d, prog_id:%d, xcon:%d, play handle:0x%x, stat:%d \n",
						stop_mode, this->prog_id, this->xcon, play_handle, stat);
	}
	else {
		XDEBUG_MILESTONE_3( 0u, "set stop mode:%d, play handle:0x%x, stat:%d \n",
						stop_mode, play_handle, stat);
	}

	XDEBUG_HIGH_REPORT_3(0u,"finished stop mode:%d, play handle:0x%x, stat:%d \n",	stop_mode, play_handle, stat);
	if (this != XNULL) {
/*		MIL_LOG_2(stat, SET_PLAY_STOP_MODE_REQUEST__XCON_d_STOP_MODE_d, this->xcon, stop_mode);
*/
	}
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetState(_in_  PLAY_HANDLE play_handle,
								_out_ PLAY_STATE *pPlay_state)
{
	XDEBUG_DEFINE_FUNC("Play_GetState")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;   /* playback session object */

	*pPlay_state = E_PLAY_STATE_UNDEF;

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated Play session object. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}

   if (stat == X_OK) {
		stat = PlayGetPlayState(this, pPlay_state);
				}

	/* Unlock the Play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

   return stat;
}
/*==========================================================================*/
PUBFUNC XSTATUS Play_IsMRDVR(_in_ PLAY_HANDLE play_handle,
							 _out_ XBOOL *is_mrdvr)
{

	XDEBUG_DEFINE_FUNC("Play_IsMRDVR")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;
	*is_mrdvr = XFALSE;
	if(stat == X_OK){
		lock_stat = PlayLock ();
		stat = lock_stat;
	}
	/* Fetch the associated Play session object. */
	if (stat == X_OK) {
		stat = PlayGetFromPlayHandle (play_handle, &this);
	}
	if (stat == X_OK){
		*is_mrdvr = this->is_mrdvr;
		}
	/* Unlock the Play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

   return stat;
}
PUBFUNC XSTATUS Play_IsAbrVod(_in_ PLAY_HANDLE play_handle,
							 _out_ XBOOL *is_abrVod)
{

	XDEBUG_DEFINE_FUNC("Play_IsAbrVod")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;
	*is_abrVod = XFALSE;
	if(stat == X_OK){
		lock_stat = PlayLock ();
		stat = lock_stat;
	}
	/* Fetch the associated Play session object. */
	if (stat == X_OK) {
		stat = PlayGetFromPlayHandle (play_handle, &this);
	}
	if (stat == X_OK){
		*is_abrVod = this->is_abrVod;
		}
	/* Unlock the Play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

   return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetProgram(_in_  PLAY_HANDLE play_handle,
								  _out_ XPROGRAM_ID *pProg_id)
{
	XDEBUG_DEFINE_FUNC("Play_GetProgram")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;   /* playback session object */

	*pProg_id = XPROGRAM_ID_ILLEGAL;

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated play session object. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}

	/* Return the program id. */
	if (stat == X_OK) {
		*pProg_id = this -> prog_id;
	}

	/* Unlock the Play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetXcon(_in_  PLAY_HANDLE play_handle,
							   _out_ XCONNECTION *pXcon)
{
	XDEBUG_DEFINE_FUNC("Play_GetXcon")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;   /* playback session object */

	*pXcon = XCONNECTION_INVALID;

	/* lock the play module data */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated play session object. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}

	/* Retrieve the XConnection. */
	if (stat == X_OK) {
		*pXcon = this -> xcon;
	}

	/* Unlock the Play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetDest(_in_  PLAY_HANDLE play_handle,
							 _out_ XLOCATOR  *pDest)
{
	XDEBUG_DEFINE_FUNC("Play_GetDest")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;   /* playback session object */

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated Play session object. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}

	/* Return the destination. */
	if (stat == X_OK) {

		TYPE2STR_EAPI_XLOCATOR(&(this->dest), src_str);
		XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

		stat = XMW_LOCATOR_Copy (pDest, &(this->dest));

		TYPE2STR_EAPI_XLOCATOR(pDest, dest_str);
		XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_Copy. status:%d, dest:%s", stat, dest_str);
	}

	/* Unlock the Play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetSpeed(_in_  PLAY_HANDLE play_handle,
							  _out_ XLONG  *pSpeed)
{
	XDEBUG_DEFINE_FUNC("Play_GetSpeed")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;   /* playback session object */
	E_PLAY_INT_STATES	internal_play_state = E_PLAY_INT_ST_NULL; /* internal state */
	PANEL_XCON_STATUS	panel_state			= PANEL_XCON_STATUS_UNDEFINED;

	*pSpeed = 0;

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated Play session object. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}

	/* Check the state - Speed may be obtained only if the connection is currently running. */
	if (stat == X_OK) {
        stat = PlayGetFSMState (this, &internal_play_state);
	}

	if (stat == X_OK) {
		/* Call the PANEL to get the speed. Only permitted if running or waiting to stop. */
		switch (internal_play_state) {
			case E_PLAY_INT_ST_RUNNING:
			stat = PANEL_PlayGetSpeed (this -> xcon, pSpeed);
				break;

			case E_PLAY_INT_ST_WAIT_STOP:
				stat = PANEL_GetXConStatus (this -> xcon, &panel_state);
				if ((stat == X_OK) && (panel_state == PANEL_XCON_STATUS_STOPPING)) {
			stat = PANEL_PlayGetSpeed (this -> xcon, pSpeed);
				}
				break;

			default:
			stat = PLAY_ERR_NOT_RUNNING;
				break;
		}
	}

	/* Unlock the Play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	XDEBUG_HIGH_REPORT_3(0u,"Finished. speed:%d, play handle:0x%x, stat:%d \n",	*pSpeed, play_handle, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetPosition(_in_  PLAY_HANDLE play_handle,
                 _out_ XDURATION  *pPosition_in_ms)
{
	XDEBUG_DEFINE_FUNC("Play_GetPosition")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;   /* playback session object */

	E_PLAY_INT_STATES internal_play_state = E_PLAY_INT_ST_NULL; /* internal state */

	*pPosition_in_ms = 0;

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the Play session object to which the handle refers. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}

 	/* Check the state - offset may be obtained only if connection is currently running. */
	if (stat == X_OK) {
        stat = PlayGetFSMState (this, &internal_play_state);
	}

	if (stat == X_OK) {
		if (internal_play_state == E_PLAY_INT_ST_RUNNING) {
			/* Call the PANEL to get the offset. */
            stat = PlayGetPosition (this, pPosition_in_ms);
		} else {
			stat = PLAY_ERR_NOT_RUNNING;
		}
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	XDEBUG_HIGH_REPORT_3(0u,"finished. position:%d, play handle:0x%x, stat:%d \n",
  					*pPosition_in_ms, play_handle, stat);
	return stat;
}
/*===========================================================================*/
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS Play_GetCurrentPlayPoint(_in_  PLAY_HANDLE play_handle,
                 _out_ XDURATION  *current_play_point)
{
    XDEBUG_DEFINE_FUNC("Play_GetCurrentPlayPoint")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    PLAY_SESSION *this = XNULL;   /* playback session object */
    XCONNECTION playXconn;
    XDURATION play_point = 0;

    /* Lock the play module data. */
    if (stat == X_OK) {
        lock_stat = PlayLock ();
        stat = lock_stat;
    }

    /* Fetch the Play session object to which the handle refers. */
    if (stat == X_OK)
    {
        stat = PlayGetFromPlayHandle (play_handle, &this);
    }

    if(stat == X_OK)
    {
        stat = Play_GetXcon(play_handle,&playXconn);
    }

    if (stat == X_OK)
    {
        stat = PANEL_PlayGetOffset (playXconn, &play_point);
        if(this->start_offset_in_ms > 0 && this->start_offset_in_ms < XDURATION_MAX)
        {
          *current_play_point = play_point + (this->start_offset_in_ms) ;
        }
        else
        {
          *current_play_point = play_point;
        }
    }


    /* Unlock the play module data. */
    if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    XDEBUG_LOW_REPORT_3(0u,"finished. position:%d, play handle:0x%x, stat:%d \n",
                    *current_play_point, play_handle, stat);
    return stat;
}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS Play_GetInitialPosition(_in_  PLAY_HANDLE play_handle,
                 _out_ XDURATION  *pPosition_in_ms)
{
    XDEBUG_DEFINE_FUNC("Play_GetInitialPosition")

    XSTATUS stat = X_OK;
    PLAY_SESSION *this = XNULL;   /* playback session object */

    /* Fetch the Play session object to which the handle refers. */
    if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
    }

    *pPosition_in_ms = this->initial_play_position;
    XDEBUG_HIGH_REPORT_1(0u,"finished. pPosition_in_ms = %ld \n", *pPosition_in_ms);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetOffsetAndRecordTime(_in_  PLAY_HANDLE play_handle,
											_out_ XLONG	*pOffset,
											_out_ XTIME	*pRecord_time)
{
	XDEBUG_DEFINE_FUNC("Play_GetOffsetAndRecordTime")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;   /* playback session object */
	E_PLAY_INT_STATES internal_play_state = E_PLAY_INT_ST_NULL; /* internal state - to check if running */

	*pOffset = 0;
	pRecord_time->time = 0;
	pRecord_time->milli = 0;

	/* lock the play module data */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the play session object according to the play handle. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}
	/* Record time may be obtained only if connection is currently running. */
	if (stat == X_OK) {
        stat = PlayGetFSMState (this, &internal_play_state);
	}
	if (stat == X_OK) {
		if (internal_play_state == E_PLAY_INT_ST_RUNNING) {
			/* Call the panel to receive the offset and record time. */
			stat = PANEL_PlayGetOffsetAndRecordTime(this->xcon, pOffset, pRecord_time);
		} else {
			stat = PLAY_ERR_NOT_RUNNING;
		}
	}
	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

	XDEBUG_HIGH_REPORT_4(0u,"finished offset %d and record time:%d, play handle:0x%x, stat:%d \n",
		*pOffset, pRecord_time->time, play_handle, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetInterruptionReason(_in_  PLAY_HANDLE play_handle,
 									_out_ XRECORD_REASON  *pReason)
{
	XDEBUG_DEFINE_FUNC("Play_GetInterruptionReason")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;   /* playback session object */

	*pReason = E_REC_ERR_REASON_OKAY;

	/* lock the play module data */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the play session object according to the play handle. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}

	/* Return the last interruption reason. */
	if (stat == X_OK) {
		*pReason = this -> last_interruption_reason;
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetFileName(_in_  PLAY_HANDLE play_handle,
 									_out_ XUCHAR  *pFile_name)
{
	XDEBUG_DEFINE_FUNC("Play_GetFileName")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;   /* playback session object */

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the play session object according to the play handle. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}

	/* Return the file name. */
	if (stat == X_OK) {
		memcpy (pFile_name, this -> file_name, PSC_MAX_FILE_NAME);
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetFileFullPath(_in_  PLAY_HANDLE play_handle,
                                 _out_ XUCHAR  *pFull_path_name)
{
	XDEBUG_DEFINE_FUNC("Play_GetFileFullPath")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *this = XNULL;   /* playback session object */

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the play session object according to the play handle. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}

	/* Return the file name. */
	if (stat == X_OK) {
		memcpy (pFull_path_name, this -> full_path_name, XFILE_FULL_PATH_NAME_MAX_LEN);
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_FindByProgramAndDest(_in_  XPROGRAM_ID prog_id,
 								  _in_  XLOCATOR  *pDest,
 								  _out_ PLAY_HANDLE *pPlay_handle)
{
	XDEBUG_DEFINE_FUNC("Play_FindByProgramAndDest")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XBOOL is_found 	  = XFALSE;  /* whether the input prog_id/destination match a playback object. */
	int				i = 0;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Locate the object according to program id and destination. */
	for (i = 0; (i < PLAY_MAX_HANDLES_NUM) && (stat == X_OK); i++) {
			if ((PlaySessions[i].session_id != PLAY_SESSION_ID_ILLEGAL) &&
				(PlaySessions[i].prog_id == prog_id)) {

				/* Compare destinations. */
				TYPE2STR_EAPI_XLOCATOR(&(PlaySessions[i].dest), src_str);
				TYPE2STR_EAPI_XLOCATOR(pDest, dest_str);
				XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

				stat = XMW_LOCATOR_IsSame (&(PlaySessions[i].dest), pDest, &is_found);

				XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_found));

			if ((stat == X_OK) && (is_found == XTRUE)) {
				/* Save the matching session's play handle. */
                    stat = PlayGetPlayHandle (&(PlaySessions[i]), pPlay_handle);
						break;
					}
				}
			}

	if ((stat == X_OK) && (is_found == XFALSE)) {
		*pPlay_handle = PLAY_HANDLE_ILLEGAL;
		stat = PLAY_ERR_NOT_FOUND;
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

	XDEBUG_HIGH_REPORT_3(0u,"result: prog_id:%d, play handle:0x%x, stat:%d \n", prog_id, *pPlay_handle, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_FindByProgram(_in_  XPROGRAM_ID prog_id,
								   _in_  PLAY_HANDLE prev_play_handle,
								   _out_ PLAY_HANDLE * pPlay_handle)
{
	XDEBUG_DEFINE_FUNC("Play_FindByProgram")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PLAY_SESSION *prev_playback = XNULL; /* object of previous handle */
	XBOOL is_prev_found = XFALSE;  /* whether the search loop reached
								 	  the previous playback position
									*/
	XBOOL is_found = XFALSE;    /* whether entry was found */
	int				i = 0;


	/* lock the play module data */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	if (prev_play_handle == PLAY_HANDLE_ILLEGAL) {
		/* set previous found flag to true so that first entry will be retrieved */
		is_prev_found = XTRUE;
	} else {
        stat = PlayGetFromPlayHandle (prev_play_handle, &prev_playback);
	}
	/* Search for the program id. */
	if (stat == X_OK) {
  		for (i=0; i<PLAY_MAX_HANDLES_NUM; i++) {
			if ((PlaySessions[i].session_id != PLAY_SESSION_ID_ILLEGAL) &&
				(PlaySessions[i].prog_id == prog_id)) {
					if (is_prev_found == XTRUE) {
						/* if past previous item - return current item */
                        stat = PlayGetPlayHandle (&(PlaySessions[i]), pPlay_handle);
						is_found = XTRUE;
						break;
				} else {  /* no previous match found */
					/* if now found a previous item - mark that a  previous item was found */
						if ((&(PlaySessions[i])) ==  prev_playback) {
							is_prev_found = XTRUE;
						} /*if ==  prev_playback */
					} /* else */
			} /* if == prog_id && != PLAY_SESSION_ID_ILLEGAL */
		} /*for*/
	} /*if stat == X_OK */

	/* If not found return illegal handle + error. */
	if ((stat == X_OK) && (is_found == XFALSE)) {
		*pPlay_handle = PLAY_HANDLE_ILLEGAL;
		stat = PLAY_ERR_NOT_FOUND;
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

	XDEBUG_HIGH_REPORT_4(0u,"result: prog_id:%d, prev_play_handle:0x%x, play handle:0x%x, stat:%d \n",
						prog_id, prev_play_handle, *pPlay_handle, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_FindByXcon(_in_  XCONNECTION xcon,
 						_in_  PLAY_HANDLE prev_play_handle,
						_out_ PLAY_HANDLE * pPlay_handle)
{
	XDEBUG_DEFINE_FUNC("Play_FindByXcon")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	E_PLAY_INT_STATES	internal_play_state = E_PLAY_INT_ST_NULL; /* internal state of current program */
	int					prev_index = -1;   /* pvr_index of the previous play handle in the array */

	int					temp_found_index	= -1;  /* pvr_index of the last object found - used when
													  searching for the first program, since this
													  should be the program which is in body state
													  (if there is such a program) */

	int current_index = -1;  /* current pvr_index inspected while searching the array */
	int					i = 0;

	if (pPlay_handle == XNULL) {
		return X_ERROR;
	}

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}


	/* There are two types of searches: a "first search", with no previous play handle,
	 * and a "second search", where the previous search result is passed in as
	 * prev_play_handle. A second search will match on a play session even if not
	 * in running state.  A first search prefers a running play session, but if there
	 * is no matching running play session, it will match on a non-running play session.
	 */

	/* For a second search, retrieve the pvr_index of the previous handle */
	if ((stat == X_OK) && (prev_play_handle != PLAY_HANDLE_ILLEGAL)) {
        stat = PlayGetIndexFromHandle (prev_play_handle, &prev_index);
	}

	if (stat == X_OK) {

		*pPlay_handle = PLAY_HANDLE_ILLEGAL;

		for (i=0; i < PLAY_MAX_HANDLES_NUM; i++) {

			/* start searching at the pvr_index past the previous program (zero if this is a "first search") */
			current_index = (i + prev_index + 1) % PLAY_MAX_HANDLES_NUM;

			/* If the xcon matches a valid entry (in a second search, it matches
			   only if it's a different session than the previous one)... */

			if ((PlaySessions[current_index].xcon == xcon) &&
				(PlaySessions[current_index].session_id != PLAY_SESSION_ID_ILLEGAL) &&
				(current_index != prev_index)){

                stat = PlayGetFSMState (&(PlaySessions[current_index]), &internal_play_state);

				/* if the match is a running play session... */
				if ((stat == X_OK) && (internal_play_state == E_PLAY_INT_ST_RUNNING)) {
					/* NOTE: !!! if more than two programs run on the same connection and
					  code is called in a loop then it will run forever. */

					/* if a first search or a first match: item found, stop search... */
					/* NOTE: This condition could be removed, since it's always TRUE. */
					if ((prev_play_handle == PLAY_HANDLE_ILLEGAL) || (temp_found_index == -1)) {
						temp_found_index = current_index;
						break;
					}
					/* ...but, if not a first search or first match, ignore this running playback. */

				} else {  /* not a running playback */
					/* if this is the first match, select this one. */
					if ((stat == X_OK) && (temp_found_index == -1)) {
						temp_found_index = current_index;
					}

					/* if this is a "second search" - stop searching. */
					if (prev_play_handle != PLAY_HANDLE_ILLEGAL) {
						break;
					}
					/* ...but continue searching for a better match (i.e. one that is running.) */
				}
			}
		}
	}

	/* If a match was found, set the play handle. */
		if (stat == X_OK) {
		if (temp_found_index != -1) {
        stat = PlayGetPlayHandle (&(PlaySessions[temp_found_index]), pPlay_handle);
		} else { /* No match: indicate error */
			stat = PLAY_ERR_NOT_FOUND;
		}
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

	XDEBUG_HIGH_REPORT_4(0u,"result: xcon: %d, play handle:0x%x, previous play handle:0x%x, stat:%d \n",
						xcon, *pPlay_handle, prev_play_handle, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_FindBySrc(_in_  XLOCATOR  *pSrc,
								 _out_ XULONG		*pNum_Play_handles,
								 _out_ PLAY_HANDLE	*pPlay_handle_buf )
{
	XDEBUG_DEFINE_FUNC("Play_FindBySrc")
	XSTATUS			stat;
	XSTATUS			lock_stat;
	PLAY_HANDLE		*p = pPlay_handle_buf;
	XUSHORT			num;
	XBOOL			is_same;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR input_loc_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR session_loc_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */
	XDEBUG_HIGH_REPORT_0(0u,": Start");
	if( ! XDEBUG_CHECK_ABORT(	( XNULL != pSrc ) &&
								( XNULL != pNum_Play_handles ) &&
								( XNULL != pPlay_handle_buf ) ) )
	{
		return XSTATUS_PARAM_ERROR;
	}
	stat = PlayLock ();
	lock_stat = stat;
	for( num = 0, *pNum_Play_handles = 0; (stat == X_OK) && (num < PLAY_MAX_HANDLES_NUM); num++ ) {
		if( PLAY_SESSION_ID_ILLEGAL == PlaySessions[ num ].session_id ) {
			continue;
	}
		TYPE2STR_EAPI_XLOCATOR(pSrc, input_loc_str);
		TYPE2STR_EAPI_XLOCATOR(&PlaySessions[ num ].src, session_loc_str);
		XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_IsSame. input_loc_str:%s, session_loc_str of session %d:%s", input_loc_str, session_loc_str,num);
		stat = XMW_LOCATOR_IsSame( pSrc, &PlaySessions[ num ].src, &is_same );
		XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same));
		if( (stat == X_OK) && (is_same == XTRUE) ) {
			stat = PlayGetPlayHandle(&PlaySessions[ num ], p);
			p++;
	if (stat == X_OK) {
				(*pNum_Play_handles)++;
				if( *pNum_Play_handles > PLAY_MAX_NUM_OF_HANDLES_PER_SRC )	{
					Play_DebugDisplay();
					XDEBUG_ASSERT( PLAY_MAX_NUM_OF_HANDLES_PER_SRC >= (*pNum_Play_handles) );
						break;
					}
				}
			}
		}
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}
		if (stat == X_OK) {
		stat = lock_stat;
	}
	XDEBUG_HIGH_REPORT_2(0u,"found %d Play handles, stat:%d\n", *pNum_Play_handles, stat);
	return stat;
}
PUBFUNC XSTATUS Play_GetDecoderType_BySrcLoc(_in_	XLOCATOR	*pSrc,
																XDECODER_TYPE	*decoder_type )
{
	XDEBUG_DEFINE_FUNC("Play_GetDecoderType_BySrcLoc")
	XSTATUS 		stat = X_ERROR;
	XULONG		    Num_Play_handles = 0;
	PLAY_HANDLE     pPlay_handle_buf[PLAY_MAX_NUM_OF_HANDLES_PER_SRC];
	PLAY_SESSION    *this      = XNULL;

	if( ! XDEBUG_CHECK_ABORT(	( XNULL != pSrc ) &&
								( XNULL != decoder_type ) ))
	{
		return XSTATUS_PARAM_ERROR;
	}

	memset( pPlay_handle_buf, PLAY_HANDLE_ILLEGAL, PLAY_MAX_NUM_OF_HANDLES_PER_SRC);

	stat = Play_FindBySrc(pSrc,&Num_Play_handles,pPlay_handle_buf);

	if((stat == X_OK)&& ( Num_Play_handles > 0))
	{
		stat = PlayGetFromPlayHandle (pPlay_handle_buf[0], &this); // Assumption is that play hadles with the same source locator will have the same decoder type
	}
	else
	{
		stat = X_ERROR;
	}
	if(stat == X_OK)
	{
		*decoder_type = (this)->decoder_type;
	}
	return stat;
}
PUBFUNC XSTATUS Play_FindByDest(_in_  XLOCATOR  *pDest,
								 _out_ XULONG		*pNum_Play_handles,
								 _out_ PLAY_HANDLE	*pPlay_handle_buf )
{
	XDEBUG_DEFINE_FUNC("Play_FindByDest")
	XSTATUS			stat;
	XSTATUS			lock_stat;

	PLAY_HANDLE		*p = pPlay_handle_buf;
	XUSHORT			num;
	XBOOL			is_same;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEBUG_HIGH_REPORT_0(0u,": Start");


	if( ! XDEBUG_CHECK_ABORT(	( XNULL != pDest ) &&
								( XNULL != pNum_Play_handles ) &&
								( XNULL != pPlay_handle_buf ) ) )
	{
		return XSTATUS_PARAM_ERROR;
	}

	/* Lock the Play module data. */
	stat = PlayLock ();
	lock_stat = stat;

	for( num = 0, *pNum_Play_handles = 0; (stat == X_OK) && (num < PLAY_MAX_HANDLES_NUM); num++ ) {
		if( PLAY_SESSION_ID_ILLEGAL == PlaySessions[ num ].session_id ) {
			continue;
	}
		TYPE2STR_EAPI_XLOCATOR(pDest, src_str);
		TYPE2STR_EAPI_XLOCATOR(&PlaySessions[ num ].dest, dest_str);
		XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

		stat = XMW_LOCATOR_IsSame( pDest, &PlaySessions[ num ].dest, &is_same );

		XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same));

		if( (stat == X_OK) && (is_same == XTRUE) ) {
			stat = PlayGetPlayHandle(&PlaySessions[ num ], p);
			p++;

	if (stat == X_OK) {
				(*pNum_Play_handles)++;
				if( *pNum_Play_handles > PLAY_MAX_NUM_OF_HANDLES_PER_DEST )	{
					Play_DebugDisplay();
					XDEBUG_ASSERT( PLAY_MAX_NUM_OF_HANDLES_PER_DEST >= (*pNum_Play_handles) );
						break;
					}
				}

			}
		}

	/* Unlock the Play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

		if (stat == X_OK) {
		stat = lock_stat;
	}

	XDEBUG_HIGH_REPORT_2(0u,"found %d Play handles, stat:%d\n", *pNum_Play_handles, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_GetHandles(_in_  XULONG max_num,
									 _out_ PLAY_HANDLE * pPlay_handles,
									 _out_ XULONG *pNum_handles)
{
	XDEBUG_DEFINE_FUNC("Play_GetHandles")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	int i = 0;
	*pNum_handles = 0;

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Iterate through sessions data structure to find all valid entries. */
	for (i = 0; (stat == X_OK) && (i < PLAY_MAX_HANDLES_NUM); i++) {
		if (PlaySessions[i].session_id != PLAY_SESSION_ID_ILLEGAL) {
			/* If past the size limit - stop and return error. */
			if (*pNum_handles >=  max_num) {
				stat = XSTATUS_ERROR;
				break;
			}

			/* Place the valid playback handle in the return array */
			stat = PlayGetPlayHandle (&(PlaySessions[i]), &(pPlay_handles[*pNum_handles]));
			if (stat == X_OK) {
				(*pNum_handles)++;
			}
		}
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_IsTriggerForLED(_in_ PLAY_HANDLE play_handle, _out_ XBOOL *pIs_trigger)
{
	XDEBUG_DEFINE_FUNC("Play_IsTriggerForLED")

	XSTATUS			 stat = X_OK;
  	XSTATUS			lock_stat = X_ERROR;

	PLAY_SESSION	*play_session;

	/* Lock the Play module data. */
    lock_stat = PlayLock ();
    stat =  lock_stat;

	if (stat == X_OK) {
		stat = PlayGetFromPlayHandle(play_handle, &play_session);
	}

	if (stat == X_OK) {
		if (play_session->led_mode == E_XLED_MODE_NORMAL)
		{
			stat =  PlayIsPrimary(play_session, pIs_trigger);
		} else {
			*pIs_trigger = XFALSE;
		}
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XBOOL Play_GetIsPlaybackDisabled(void) {
    XDEBUG_DEFINE_FUNC("Play_GetIsPlaybackDisabled")

    return IsPlaybackDisabled;
}

/*===========================================================================*/
PUBFUNC XSTATUS Play_SetIsPlaybackDisabled(XBOOL new_value) {
    XDEBUG_DEFINE_FUNC("Play_SetIsPlaybackDisabled")

    IsPlaybackDisabled = new_value;
    return X_OK;
}


/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
  State transition functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC void PlayWaitRunState(_in_out_ PLAY_SESSION *this)
/*!<
  \Description: Handles entering (or re-entering) the Wait Run state:
				- check whether need to move immediately to the running state.
	WaitRun State represents waiting for the PANEL (and underlying
	middleware) to configure and run the requested XConnection. In some
	cases (user ABORT or PANEL STOPPED), this will never happen. In such a case
	this function issues a corresponding event to the state machine which will
	cause a transition to a new state (ABORT leads to WaitStop, STOPPED leads to
	WaitRelease).
  \Parameters:
		this - the Play session which was waiting for its associated Xconnection to run.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayWaitRunState")

	XSTATUS stat = X_OK;
	PANEL_XCON_STATUS con_status = PANEL_XCON_STATUS_UNDEFINED; /* status of the current playing connection */

	/* if the connection is already running - go to the next state synchronously*/
	if (stat == X_OK) {
		stat = PANEL_GetXConStatus(this -> xcon, &con_status);
	}

	XDEBUG_HIGH_REPORT_3(0u,"current conn status prog_id:%d, con_status:%d, stat:%d \n",
		this -> prog_id, con_status, stat);
	EXIT_ON_ERROR;

	switch (con_status) {
		case PANEL_XCON_STATUS_CONFIGURING:
		case PANEL_XCON_STATUS_CONFIGURED:
		case PANEL_XCON_STATUS_ACTIVATING:
			/* Do nothing but wait for connection to start. */
			break;
		case PANEL_XCON_STATUS_ACTIVE:
			/* If connection is already running then move to running state synchronously. */
			stat = PlayHandleFSMInput (this, E_PLAY_INP_RUNNING, XFALSE);
			break;
		case PANEL_XCON_STATUS_STOPPING:
			/* If connection is already stopping then move to wait stopping state synchronously. */
			stat = PlayHandleFSMInput (this, E_PLAY_INP_ABORT, XFALSE);
			break;
		case PANEL_XCON_STATUS_STOPPED:
		case PANEL_XCON_STATUS_RELEASING:
			/* If connection is already stopped then move to stopped state synchronously. */
			stat = PlayHandleFSMInput (this, E_PLAY_INP_STOPPED, XFALSE);
			break;
		default:
			XDEBUG_ASSERT_ZERO ("Unknown conn state");
			break;
	}

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void PlayRunningState(_in_out_ PLAY_SESSION *this)
/*!<
  \Description: Handles entering (or re-entering) the running state:
				- update catalog relevant properties.
				- Store last viewed program.
				- set led.
				- notify clients about the playback
  \Parameters:
		this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PlayRunningState")

    XSTATUS stat = X_OK;
    XSTATUS handle_stat = X_ERROR;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    int i = 0;
#ifdef XTVSER_FEATURE_XADS
    DSM_PlayList_Id playlist_id;
    DSM_FileName dsm_filename;
#endif

    /* If the playback is not a review buffer or if it is recording content playback, and its not a preview play, */
    /* update the viewed flag and last played program.       */
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    if (((IS_RB_PLAYBACK(this) == XFALSE) || IS_PLAYBACK_OF_CONTENT_FROM_RB(this)) && (this -> is_preview == XFALSE) && (this -> is_mrdvr == XFALSE) &&
        (this ->is_abrVod == XFALSE))
#else
    if ((this -> is_rb == XFALSE) && (this -> is_preview == XFALSE) && (this -> is_mrdvr == XFALSE) &&
        (this ->is_abrVod == XFALSE))
#endif
    {
        /* Fetch handles assocated with the session. */
        handle_stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);
        stat = handle_stat;

        if (stat == X_OK) {
            stat=CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_VIEWED, XTRUE, XTRUE);
        }

        /* Free program and catalog handle. */
        if (handle_stat == X_OK) {
            XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
        } /* If catalog update is needed. */

        /* old use of last view flag, for backward compatibility */
        if (stat==X_OK) {
            stat=XSETUP_SetLastPlayedProg(this -> prog_id);
        }
    }

    /* Update led status. */
    if (stat==X_OK) {
        stat = PVR_SetLED ();
    }

    if (stat==X_OK) {
        if (this -> is_first) {
            /* Notify the PSC that playback started. */
            /* Notify, indicating that this is the only play on the Xconn. */
            stat=PlaySendNotify (this, E_PSC_EVENT_PLAY_STARTED, XFALSE);

#ifdef XTVSER_FEATURE_XADS
            if( X_OK == stat ) {
                strncpy ((char *)dsm_filename.file_name, (char *)this -> file_name, PSC_MAX_FILE_NAME);
                stat = DSM_NotifyEvent (DSM_SRC_TYPE_XPVR,
                                        DSM_EVENT_TYPE_PLAYBACK_RUN,
                                        XNULL,
                                        &dsm_filename,
                                        (DSM_Connection_Id)(this->xcon),
                                        &playlist_id);
            }

            XDEBUG_HIGH_REPORT_2(0u,"DSM_NotifyEvent called for PLAY DSM_EVENT_TYPE_PLAYBACK_RUN xconn:%d, playlist_handle:%d ", this->xcon, playlist_id);

#endif /* #ifdef XTVSER_FEATURE_XADS */
        } else {
            /* Notify, indicating that there are other plays on the Xconn. */
            stat=PlaySendNotify (this, E_PSC_EVENT_PLAY_STARTED, XTRUE);
        }
    }

    /* Notify clients that Play has started on the Xconnection */
    /* (only once per Xconnection).							   */
    if ((stat==X_OK) && (this -> is_start_msg_sent == XFALSE)) {
        stat = XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_START_PLAY, this -> xcon,
                                                     this -> last_xcon_reason, XCLIENT_ILLEGAL_ID,
                                                     &(this -> dest));
        XDEBUG_MILESTONE_3( 0u,
             "E_XPVR_NOTIFY_START_PLAY prog_id:%d, xcon:%d, reason:%d\n",
             this ->prog_id, this -> xcon, this -> last_xcon_reason);

        MIL_LOG_3(stat, STARTED_PLAY__PROG_ID_d_XCON_d_REC_REASON_d, this->prog_id, this->xcon, this->last_xcon_reason);

            /* Mark all other play sessions using the same Xconnection as "start msg sent". */
            if (stat == X_OK) {
                for (i=0; i < PLAY_MAX_HANDLES_NUM; i++) {
                    if ((PlaySessions[i].session_id != PLAY_SESSION_ID_ILLEGAL) &&
                        (PlaySessions[i].xcon == this -> xcon)) {
                        PlaySessions[i].is_start_msg_sent = XTRUE;
                    }
                }
            }
    }

    return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void PlayWaitStopState(_in_out_ PLAY_SESSION *this)
/*!<
  \Description: Handles entering (or re-entering) the wait stop state:
				- stop the xconnection or move to the stop state immediately.
  \Parameters:
		this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayWaitStopState")

	XSTATUS stat = X_OK;
	XBOOL is_another_xconn = XFALSE;  /* whether there is another playback on the same xconnection */

	/* perform the actions that need to be done before a program is stopped  */
    stat = PlayPrepareToStop (this);

	/* Mark that we are stopping, not starting. */
	this -> has_been_stopped = XTRUE;

	/* Search for another playback that has not yet been stopped on the same xconnection. */
    stat = PlayIsExistAnotherXcon (this, XTRUE, &is_another_xconn);

	EXIT_ON_ERROR;

	/* if such a recording exists - go synchronously to the stopped state. */
	if (is_another_xconn == XTRUE)   {
		stat = PlayHandleFSMInput (this, E_PLAY_INP_STOPPED, XFALSE);
	} else {
		/* Last playback on the xconnection - call the PANEL for stop. */
		stat = PANEL_Stop (this -> xcon, this -> stop_mode);

		XDEBUG_HIGH_REPORT_2(0u,"after calling panel stop xcon:%d, stat:%d \n",	this -> xcon, stat);
	}

	EXIT_ON_ERROR;

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void PlayWaitReleaseState(_in_out_ PLAY_SESSION *this)
/*!<
  \Description: Handles entering the wait released state:
				- if this is the last playback on the xconnection - request release.
  \Parameters:
		this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayWaitReleaseState")

	XSTATUS stat = X_OK;
	XBOOL is_another_xconn = XFALSE;  /* whether there is another program running on the same connection */
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XCA_HANDLE_TYPE xcaHandle;
#ifdef XTVSER_FEATURE_XADS
	DSM_PlayList_Id playlist_id;
	DSM_FileName dsm_filename;
#endif
	/* Search for another playback on the same xconnection */
    if (stat==X_OK) {
        stat = PlayIsExistAnotherXcon (this, XFALSE, &is_another_xconn);
	}

	if (this->has_been_stopped == XFALSE) {
		XDEBUG_LOW_REPORT_0(0u,"Playback was stopped by E_PLAY_INP_ERROR\n");
		this -> has_been_stopped = XTRUE;
	}

	/* Set whether this is the last session on the xconnection. */
	if ((stat == X_OK) && (is_another_xconn == XFALSE)) {
		this -> is_last = XTRUE;
	} else {
		this ->is_last = XFALSE;
	}

	if((this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE)){

	/* Fetch handles assocated with the session. */
		handle_stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);
		stat = handle_stat;
	}

	/* Notify CA that playback was stopped. */
	if ((stat == X_OK) && (this -> is_last == XTRUE)){
	 	if(this->is_mrdvr == XTRUE){
			xcaHandle.ca_info_length = 0;
			/*call CA monitor directly for MRDVR*/
			stat = XCA_MonitorService (this -> xcon,XFALSE,XFALSE,XFALSE, xcaHandle);
			XDEBUG_LOW_REPORT_1(0u,"XCA_Monitore returbed stat %d ",stat);
		}
	 	else if(this->is_abrVod == XFALSE) {
        	stat = PSCCA_Play (cat_handle, prog_handle, this -> xcon, XFALSE);
	 	}
	}

	/* free program and catalog handle */
	if (handle_stat == X_OK && (this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE)) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}

	/* If this is the last event on the xconnection then permit the xconnection's release. */
    if ((stat==X_OK) && (this -> is_last == XTRUE)) {
		stat = PANEL_AllowRelease (this -> xcon);

#ifdef XTVSER_FEATURE_XADS

		if( X_OK == stat ) {
		strncpy ((char *)dsm_filename.file_name, (char *)this -> file_name, PSC_MAX_FILE_NAME);
			stat = DSM_NotifyEvent (DSM_SRC_TYPE_XPVR,
									DSM_EVENT_TYPE_PLAYBACK_STOP,
									XNULL,
									&dsm_filename,
									(DSM_Connection_Id)(this->xcon),
									&playlist_id);
		}

		XDEBUG_HIGH_REPORT_2(0u,"DSM_NotifyEvent called for PLAY DSM_EVENT_TYPE_PLAYBACK_STOP xconn:%d, playlist_handle:%d ", this->xcon, playlist_id);


#endif

		}
		else
		{
		/* if this is not the last event then go to next state synchronously. */
		stat = PlayHandleFSMInput (this, E_PLAY_INP_RELEASED, XFALSE);
	}
	XDEBUG_HIGH_REPORT_3(0u,"prog_id:%d, is_another_xconn:%d, stat:%d \n",
					this -> prog_id, is_another_xconn, stat);
	return;
}
/*----------------------------------------------------------------------------*/
PRVFUNC void PlayHandleEnded(_in_out_ PLAY_SESSION *this)
/*!<
  \Description: Handles a playback which has ended:
				- send message to client.
 				- update catalog

  \Parameters:
		this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayHandleEnded")

	XSTATUS stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	XBOOL pIs_another_prog = XFALSE;
#ifdef XTVSER_FEATURE_XADS
	DSM_PlayList_Id playlist_id;
	DSM_FileName dsm_filename;
#endif

	if((this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE)){
		/* Fetch handles assocated with the session. */
		handle_stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);
		stat = handle_stat;


		if (stat == X_OK) {
			/* Determine if this is the only session using the Xconnection. */
			stat = PlayIsExistAnotherProg(this, &pIs_another_prog);

			/* If required, set the internal status of the program to "not playing". */
			if ((stat == X_OK) && (pIs_another_prog == XFALSE) && (this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE)) {
#if defined(XTVSER_FEATURE_SUPPORT_PLAY_IN_LIVE	)||defined(XTVSER_FEATURE_CSTREAMING_SUPPORT)
				stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle,
													E_XCATALOG_PROP_IS_LOCAL_PLAYBACK, XFALSE, XTRUE);
#else
				stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle,
													E_XCATALOG_PROP_PLAYING, XFALSE, XTRUE);
#endif

			}
			if(stat == XSTATUS_ASYNCHRONOUS)
				stat = X_OK;
		}
	}

	/* If this is the last event on the Xconnection... */
    if ((stat==X_OK) && (this -> is_last == XTRUE)) {


		/* Fix the file name according to file name rules. */
		if((this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE))
          stat = PVR_SetStopPlayFileName(cat_handle, prog_handle, this -> xcon);

        /* Notify clients that playback has stopped. Also occurs if start fails. */
        if (stat == X_OK) {
            stat = XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_STOP_PLAY,
                    this -> xcon, this -> last_xcon_reason, XCLIENT_ILLEGAL_ID, &(this -> dest));

            XDEBUG_MILESTONE_3( 0u,
                "E_XPVR_NOTIFY_STOP_PLAY prog_id:%d, xcon:%d, reason:%d\n",
                this ->prog_id, this -> xcon, this -> last_xcon_reason);

            MIL_LOG_3(stat, STOPPED_PLAY__PROG_ID_d_XCON_d_REC_REASON_d,
                this->prog_id, this->xcon, this->last_xcon_reason);

        }
    }

    /* Notify the PSC that playback stopped. */
    if (stat==X_OK) {
        if (this -> is_last) {
            /* Notify, indicating that this is the only play on the Xconn. */
            stat=PlaySendNotify (this, E_PSC_EVENT_PLAY_ENDED, XFALSE);
        } else {
            /* Notify, indicating that there are other plays on the Xconn. */
            stat=PlaySendNotify (this, E_PSC_EVENT_PLAY_ENDED, XTRUE);
        }
    }

    /* If this is the last session using the Xconnection... */
    if ((stat==X_OK) && (this -> is_last == XTRUE)) {
        /* Notify clients that the Play session is destroyed. */
        stat = XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_DESTROYED_PLAY,
                this -> xcon, 0, XCLIENT_ILLEGAL_ID, &(this -> dest));

#ifdef XTVSER_FEATURE_XADS

		if( X_OK == stat ) {
		strncpy ((char *)dsm_filename.file_name, (char *)this -> file_name, PSC_MAX_FILE_NAME);
			stat = DSM_NotifyEvent (DSM_SRC_TYPE_XPVR,
									DSM_EVENT_TYPE_PLAYBACK_DESTROY,
									XNULL,
									&dsm_filename,
									(DSM_Connection_Id)(this->xcon),
									&playlist_id);
		}

		XDEBUG_HIGH_REPORT_2(0u,"DSM_NotifyEvent called for PLAY DSM_EVENT_TYPE_PLAYBACK_DESTROY xconn:%d, playlist_handle:%d ", this->xcon, playlist_id);


#endif

	}
	XDEBUG_HIGH_REPORT_2(0u,"playback ended prog_id:%d, stat:%d \n",	this -> prog_id, stat);

	/* release the entry - to be reused */
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    /*if(this->rb_handle==RB_HANDLE_ILLEGAL)
        PlayFree (this);*/
    /* For XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT, PlayFree() will be called in PlayHandleRbCleaned() */
#else
    PlayFree (this);
#endif

	/* turn off the LED if needed */
    PVR_SetLED ();

	if((this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE)){


	    /* disk can be turned off since playback has finished. */
		PANEL_PowerDeviceOFF(E_XPVR_DRIVE_USER_PLAY,this -> drive_handle);
		this -> drive_handle = XPVR_DRIVE_HANDLE_ILLEGAL;
		/* free program and catalog handle */
		if (handle_stat == X_OK) {
	        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	  	}
	}

	return;
}

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
/*----------------------------------------------------------------------------*/
PRVFUNC void PlayHandleRBStop(_in_out_ PLAY_SESSION *this)
/*!<
  \Description: Handles a playback which has ended:
				- send message to client.
 				- update catalog

  \Parameters:
		this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayHandleRBStop")

	XSTATUS stat = X_OK;

    PlayHandleEnded(this);

    stat=stat; /*To suppress warning*/

    if(IS_PLAYBACK_OF_CONTENT_FROM_RB(this))
    {
        XDEBUG_LOW_REPORT_0(0u, "calling RB_Stop" );
        stat = RB_Stop(this->rb_handle);
    }
    else
    {
        stat = PlayHandleFSMInput (this, E_PLAY_INP_RB_STOPPED, XFALSE);
    }
    return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void PlayHandleRBCleanup(_in_out_ PLAY_SESSION *this)
/*!<
  \Description: Handles a playback which has ended:
				- send message to client.
 				- update catalog

  \Parameters:
		this - the playback session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayHandleRBCleanup")

	XSTATUS stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

    if(IS_PLAYBACK_OF_CONTENT_FROM_RB(this))
    {
        XDEBUG_LOW_REPORT_0(0u, "calling RbcleanupRBfile" );
        stat=RbcleanupRBfile((this->rb_handle),XTRUE);
    }

    stat = PlayHandleFSMInput (this, E_PLAY_INP_RB_CLEANED, XFALSE);
    return;
}


PRVFUNC void PlayHandleRbCleaned (_in_out_ PLAY_SESSION *this )
{
    XDEBUG_DEFINE_FUNC("PlayHandleRbCleaned")
    XDEBUG_LOW_REPORT_0(0u, "Freeing play session" );
    PlayFree(this);
    return;
}


#endif
/*----------------------------------------------------------------------------*\
  Notification handling functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHandleXconnChanged(_in_ E_PSC_EVENT event,
									   _in_ PSC_EVENT_DATA *pEventData)
/*!<
  \Description: Handles changes to xconnection status:
  \Parameters:
		event - the type of the change.
		pEventData - data of the change
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayHandleXconnChanged")

  	XSTATUS	stat = X_OK;
	E_PLAY_INT_STATES internal_play_state = E_PLAY_INT_ST_NULL;
	int					i = 0;
	PLAY_SESSION		*xcon_play_session	= XNULL;
	XLOCATOR			*pDest				= XNULL;

	/* Handling xconnection changes takes two forms:
	 * 1. A Play session response (for each play session on the Xconnection)
	 * 2. A destination-specific response
	 *
	 * Per-play session response issues the same behavior
	 * for each play session on the xconnection.
	 *
	 * A general response to the change in the xconnection also takes
	 * place.  This is a notification to the client (EPG),
	 * with LED update).
	 */

	/* Per-play session responses: All objects on the xconnection */

	/* Find all the Play sessions on the Xconnection. */
	for (i=0; i < PLAY_MAX_HANDLES_NUM; i++) {

		/* If the Xconnection matches ... */
		if ((PlaySessions[i].session_id != PLAY_SESSION_ID_ILLEGAL) &&
			(PlaySessions[i].xcon == pEventData -> xcon_data.xcon)) {

			xcon_play_session = &(PlaySessions[i]);
			pDest = &(xcon_play_session->dest);

			switch (event) {

				case E_PSC_EVENT_XCON_PLAY_START:
					/* Asynchronous start */
					stat = PlayHandleFSMInput (xcon_play_session, E_PLAY_INP_RUNNING, XTRUE);
					break;

				case E_PSC_EVENT_XCON_PLAY_STOPPED:
					/* If stop was not requested set reason to "error" */
					if ((PVR_IsReasonOK (PlaySessions[i].last_xcon_reason) == XTRUE) &&
						(PlaySessions[i].last_xcon_reason != E_REC_ERR_REASON_REQUESTED)) {
						PlaySessions[i].last_xcon_reason = E_XREC_ERR_REASON_UNKNOWN;
					}
					/* Assert a precondition: the current state is WAIT_STOP. */
					stat = PlayGetFSMState (&(PlaySessions[i]), &internal_play_state);
					XDEBUG_ASSERT ((stat == X_OK) && (internal_play_state == E_PLAY_INT_ST_WAIT_STOP));

					/* Asynchronous final stop */
					stat = PlayHandleFSMInput (xcon_play_session, E_PLAY_INP_STOPPED, XTRUE);
					break;

				case E_PSC_EVENT_XCON_PLAY_DESTROYED:
					/* Asynchronous release */
					stat = PlayHandleFSMInput (xcon_play_session, E_PLAY_INP_RELEASED, XTRUE);
					break;

				case E_PSC_EVENT_XCON_PLAY_ERROR:
					/* Asynchronous error handling */
					PlaySessions[i].last_xcon_reason = (XRECORD_REASON) pEventData -> xcon_data.extra;
					stat = PlayHandleFSMInput (xcon_play_session, E_PLAY_INP_ERROR, XTRUE);
					break;

				case E_PSC_EVENT_XCON_PLAY_WARNING:
					/* Set warning reason. */
					PlaySessions[i].last_xcon_reason = (XRECORD_REASON) pEventData -> xcon_data.extra;
					break;

				case  E_PSC_EVENT_XCON_INTERRUPTION_REACHED_1:
					/* Save interrupt reason */
					PlaySessions[i].last_msg_interruption_reason =
						(XRECORD_REASON) pEventData -> xcon_data.extra;
					break;

				case  E_PSC_EVENT_XCON_INTERRUPTION_REACHED_2:
					/* Set interrupt reason */
                    stat = PlayHandleInterruptionReached (xcon_play_session,  (XDURATION) pEventData -> xcon_data.extra);
                    break;

				default:
					break;

			} /* switch */
			/* Even if found, continue searching for more play session on the Xconnection. */
		}
	}

	/* General XConnection responses: notifications */
    if (stat==X_OK) {
        switch (event)
        {
            case E_PSC_EVENT_XCON_PLAY_CREATED:
                stat = XPVR_XCLIENT_NotifyEventByDestination(
                        E_XPVR_NOTIFY_CREATED_PLAY,
                        pEventData -> xcon_data.xcon,
                        0, XCLIENT_ILLEGAL_ID, pDest);
                break;

            case  E_PSC_EVENT_XCON_PLAY_SPEED_CHANGED:
                stat = PlayHandleSpeedChanged (
                       pDest, pEventData -> xcon_data.xcon, pEventData -> xcon_data.extra);
                break;

            case  E_PSC_EVENT_XCON_PLAY_OFFSET_CHANGED:
                stat = PlayHandleOffsetChanged (
                       pDest, pEventData -> xcon_data.xcon, pEventData -> xcon_data.extra);
                break;

            case  E_PSC_EVENT_XCON_PLAY_BEGIN_REACHED:
                stat = PlayHandleEdgeReached (pDest, pEventData -> xcon_data.xcon, XFALSE);
                break;

            case  E_PSC_EVENT_XCON_PLAY_END_REACHED:
                stat = PlayHandleEdgeReached (pDest, pEventData -> xcon_data.xcon, XTRUE);
                break;

            case  E_PSC_EVENT_XCON_INTERRUPTION_REACHED_2:
                /* send notification only for real interruptions and not for the initial start record */
                if (pEventData -> xcon_data.extra > 0) {
                    stat = XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_REACHED_INTERRUPTION,
                        pEventData -> xcon_data.xcon, pEventData -> xcon_data.extra, XCLIENT_ILLEGAL_ID,
                        pDest);

                    XDEBUG_MILESTONE_1( 0u, "E_XPVR_NOTIFY_REACHED_INTERRUPTION xcon:%d \n",
                        pEventData -> xcon_data.xcon);

                    MIL_LOG_3(
                        stat,
                        NOTIFY_PLAY_INTERRUPTION_REACHED__PROG_ID_d_XCON_d_DURATION_x,
                        xcon_play_session->prog_id, pEventData->xcon_data.xcon, pEventData->xcon_data.extra);
                }
                break;

            case  E_PSC_EVENT_XCON_CONTENT_INFO_REACHED:
                /* send notification on PR6 - CGMS-A bits */
                stat = XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_REACHED_CONTENT_INFO, pEventData -> xcon_data.xcon, pEventData -> xcon_data.extra, XCLIENT_ILLEGAL_ID, &(xcon_play_session -> dest));
                XDEBUG_MILESTONE_2( 0u, "E_XPVR_NOTIFY_REACHED_CONTENT_INFO xcon:%d, bits: %d \n", pEventData -> xcon_data.xcon, pEventData -> xcon_data.extra);
                break;

            case  E_PSC_EVENT_NETWORK_PLAY_EOB_REACHED:

                /* MR-DVR: Send notification with E_XREC_ERR_IP_HTTP_REQUEST_TIMED_OUT as payload
                 * as end of buffer has reached due to network bandwidth issue during network playback.*/
                stat = XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_WARN_PLAY, pEventData -> xcon_data.xcon, E_XREC_ERR_IP_HTTP_REQUEST_TIMED_OUT, XCLIENT_ILLEGAL_ID, pDest);
                XDEBUG_MILESTONE_1( 0u, "E_XPVR_NOTIFY_WARN_PLAY xcon:%d \n", pEventData -> xcon_data.xcon);
                break;

            case E_PSC_EVENT_ABR_BUFFER_UNDERFLOW:

                stat = XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_WARN_PLAY, pEventData -> xcon_data.xcon, E_XREC_WARN_REASON_UNDERFLOW, XCLIENT_ILLEGAL_ID, pDest);
                XDEBUG_MILESTONE_1( 0u, "E_XPVR_NOTIFY_WARN_PLAY xcon:%d \n", pEventData -> xcon_data.xcon);
                break;

            case E_PSC_EVENT_ABR_BUFFER_UNDERFLOW_RECOVERED:

                stat = XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_WARN_PLAY, pEventData -> xcon_data.xcon, E_XREC_WARN_REASON_UNDERFLOW_RECOVERED, XCLIENT_ILLEGAL_ID, pDest);
                XDEBUG_MILESTONE_1( 0u, "E_XPVR_NOTIFY_WARN_PLAY xcon:%d \n", pEventData -> xcon_data.xcon);
                break;

            case E_PSC_EVENT_OFFSET_REACHED:

                Play_NotifyTimeOffset(pEventData -> xcon_data.xcon, pEventData -> xcon_data.extra );
                XDEBUG_LOW_REPORT_2 ( 0u, "Posted E_PSC_EVENT_OFFSET_REACHED for xcon:%d offset:%d",pEventData -> xcon_data.xcon, pEventData -> xcon_data.extra );
                break;

            default:
                break;
        }
    }
	XDEBUG_HIGH_REPORT_4(0u,"xcon: %d, event:%d, extra:%d, stat:%d \n",
			pEventData -> xcon_data.xcon, event, pEventData -> xcon_data.extra, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHandleSpeedChanged(_in_ XLOCATOR *pDest, _in_ XCONNECTION xcon, _in_ XLONG speed)
/*!<
  \Description: Handles reception of speed notification.
				   - send message to client
				   - set the speed led according to current speed
  \Parameters:
 		xcon - the connection whose speed has changed.
		speed - the new speed.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayHandleSpeedChanged")

	XSTATUS stat = X_OK;

	/* Turn on leds if needed. */
	if ((stat==X_OK)&& (isPlay_in_PVRmode_initialised == XTRUE)){
		stat = PVR_SetSpeedLED(xcon, speed);
	}

	MIL_LOG_2(stat, PLAY_SPEED_HAS_BEEN_SET__XCON_d_SPEED_d, xcon, speed);

	/* Send notification to clients. */
    if (stat==X_OK) {
        stat = XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_SPEED, xcon, speed,
													 XCLIENT_ILLEGAL_ID, pDest);
    }
	XDEBUG_HIGH_REPORT_2(0u,"notified speed changed speed: %d, stat: %d \n",speed,stat);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHandleOffsetChanged(_in_ XLOCATOR *pDest, _in_ XCONNECTION xcon, _in_ XDURATION offset)
/*!<
  \Description: Handles reception of offset changed notification.
				   - send message to client
  \Parameters:
 		xcon - the connection whose offset has changed.
		offset - the new offset reported.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayHandleOffsetChanged")

	XSTATUS stat = X_OK;

	MIL_LOG_2(0, PLAY_POSITION_HAS_BEEN_SET__XCON_d_OFFSET_IN_MS_d, xcon, offset);
	if (stat==X_OK) {
        stat = XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_OFFSET, xcon, offset,
													 XCLIENT_ILLEGAL_ID, pDest);
    }

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHandleEdgeReached(_in_ XLOCATOR *pDest, _in_ XCONNECTION xcon, _in_ XBOOL is_end)
/*!<
  \Description: Handles reception of reached edge notification.
				   - send message to client
  \Parameters:
		dest - the destination associated with the program playback.
 		xcon - the connection whose edge was reached.
		is_end - whether the end of the file was reached.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayHandleEdgeReached")

	XSTATUS stat = X_OK;
	XNOTIFY_TYPE msg_type;

#ifdef XDEBUG_MILESTONES
	PLAY_HANDLE   play_handle   = PLAY_HANDLE_ILLEGAL;
	PLAY_SESSION *pPlay_session = XNULL;
#endif

#ifdef XDEBUG_MILESTONES
	if (stat == X_OK)
	{
		stat = Play_FindByXcon(xcon,
 						PLAY_HANDLE_ILLEGAL,
						&play_handle);
		XDEBUG_ASSERT (stat == X_OK);
	}

	if (stat == X_OK)
	{
		stat = PlayGetFromPlayHandle(play_handle, &pPlay_session);
		XDEBUG_ASSERT (stat == X_OK);
	}
#endif

	if (is_end == XTRUE) {
	   	msg_type = E_XPVR_NOTIFY_REACHED_END;
		XDEBUG_MILESTONE_1( 0u, "E_XPVR_NOTIFY_REACHED_END xcon:%d \n", xcon);
		MIL_LOG_2(stat, NOTIFY_PLAY_END_REACHED__PROG_ID_d_XCON_d, pPlay_session->prog_id, xcon);
	} else {
		msg_type = E_XPVR_NOTIFY_REACHED_BEGIN;
		XDEBUG_MILESTONE_1( 0u, "E_XPVR_NOTIFY_REACHED_BEGIN xcon:%d \n", xcon);
		MIL_LOG_2(stat, NOTIFY_PLAY_BEGINNING_REACHED__PROG_ID_d_XCON_d, pPlay_session->prog_id, xcon);
	}

    if (stat==X_OK) {
        stat = XPVR_XCLIENT_NotifyEventByDestination((XUSHORT)msg_type, xcon, 0, XCLIENT_ILLEGAL_ID, pDest);
    }

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHandleInterruptionReached(_in_ PLAY_SESSION * this,	_in_ XDURATION position)
/*!<
  \Description: Handles saving interruption reasons when an interruption position has been reached.
  \Parameters:
 		this - the program whose interruption position has been reached.
		position - the offset of the interruption.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayHandleInterruptionReached")

	XSTATUS stat = X_OK;

	/* handles only real interruption and not notification at the beginning of the file */
	if ((stat==X_OK) && (position>0)) {
		if (this -> last_msg_interruption_reason == E_REC_ERR_REASON_OKAY) {
            this -> last_interruption_reason =  E_REC_ERR_REASON_RESTARTED;
		} else {
			this -> last_interruption_reason = this -> last_msg_interruption_reason;
		}
	}

    XDEBUG_HIGH_REPORT_4(0u,"xcon:%d,reason:%d,offset:%d,status:0x%x\n",this -> xcon,this -> last_interruption_reason,position,stat);
	return stat;
}

/*----------------------------------------------------------------------------*\
  Playback management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayStartPlaying(_in_ PLAY_SESSION *this, _in_ PBAG_HANDLE pbag_handle)
/*!<
  \Description: Initiates playback of a program .
  \Parameters:
		this - the playback session which needs to start playing.
		pbag_handle - playback parameters (such as speed and starting position).
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayStartPlaying")

	XSTATUS stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	PLAY_SESSION *second_playback = XNULL; /* object of the second playback for the same xconnection */
	XBOOL is_first;



if(( this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE )){
	/* Fetch the handles associated with the session. */
	handle_stat = PlayGetProgramHandles(this, &cat_handle, &prog_handle);
	stat = handle_stat;

	/* Check if the program can be played back. */

	if (stat==X_OK) {
		if (PlayEventIsPlayable(cat_handle, prog_handle) == XFALSE) {
			/*Added is_RB check for CQ974651. To prevent PB failure on an RB event with event status FAILED.*/
			if(this->is_rb == XFALSE) {
				stat = PLAY_ERR_PARAM_ERROR;
			}
		}

		if (stat != X_OK) {
			XDEBUG_ERROR_2(0u,"PLAY_ERR_PARAM_ERROR prog_id= %d, stat = %d  \n", this->prog_id, stat);
		}
	}
}

	/* Determine if there is already an Xconnection playing this program. */
	if (stat == X_OK)  {
		if (this->is_rb == XFALSE) {
			this->is_first = XTRUE;
		}
		else {
			stat = PlayCheckIfFirstInRb (this, &second_playback, &is_first);
			this->is_first = is_first; /* Ignore stat. */
		}
	}

	if (stat==X_OK) {
		/* If playback requires a new XConnection... */
		if (this -> is_first == XTRUE) {
			/* Initiate the program playback on a new Xconnection. */

			if((this -> is_mrdvr == XFALSE ) && (this->is_abrVod == XFALSE )){
				/* Obtain the file name containing the program. */
				stat=CATALOG_GetProgramFileName (cat_handle, prog_handle, this -> file_name);
				if (stat == XCATALOG_ERR_FILE_DOESNT_EXIST) {
					XDEBUG_ERROR_2(0u,"XCATALOG_ERR_FILE_DOESNT_EXIST prog_id= %d, stat = %d  \n",
								this->prog_id, stat);
				}
      			stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FULL_FILE_PATH, this->full_path_name);
	  			if (stat != X_OK) {
		    		XDEBUG_ERROR_2(0u,"error while getting E_XCATALOG_PROP_FULL_FILE_PATH prog_id= %d, stat = %d  \n",
        			this->prog_id, stat);
					UNUSED_ARG(stat)
	  			}
			}

			/* Create the new XConn and start the playback. */
			if (stat == X_OK) {
				stat = PlayStartNewPlayback (this, pbag_handle);
			}

		} else {
			/* Start the playback on an existing XConn, duplicating session XConn information. */
			if (stat == X_OK) {
				/* If the Xconn is stopping, however, don't allow the start play. */
				if (this->has_been_stopped == XFALSE) {
					stat = PlayStartAnotherPlayback (this, second_playback);
				} else {
					stat = PLAY_ERR_IN_TRANSITION;
				}
			}
		}
	}

	if((this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE )){
		/* Set the catalog status of the program to PLAYING. */
		if (stat==X_OK) {
#if defined(XTVSER_FEATURE_SUPPORT_PLAY_IN_LIVE	)||defined(XTVSER_FEATURE_CSTREAMING_SUPPORT)
			stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_IS_LOCAL_PLAYBACK,
												XTRUE, XTRUE);
#else
			stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING,
												XTRUE, XTRUE);
#endif
		}

		/* Free the program and the catalog handle. */
		if (handle_stat == X_OK) {
        	XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  		}
	}

	if (stat == X_OK) {
		/* Generate a synchronous FSM event to begin the play back. */
		stat = PlayHandleFSMInput (this, E_PLAY_INP_RUN, XFALSE);
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL PlayEventIsPlayable(XCATHANDLE cat_handle, XPROGHANDLE prog_handle)
/*!<
  \Description: Checks whether the event can be played.
  \Parameters:
		cat_handle	- Catalog handle.
		prog_handle - the program to start.
  \Returns:
		XTRUE  - if the event can be started.
		XFALSE - if the event cannot be started or if the catalog lookup failed.
\*----------------------------------------------------------------------------*/
{
	XSTATUS		  stat			= X_OK;
	XBOOL		  is_playable   = XFALSE;
	XBOOL		  strategy_cimp = XFALSE;
	XBOOL		  strategy_bdl = XFALSE;


	XDEBUG_DEFINE_FUNC("PlayEventIsPlayable")

	/*
	 * Check if program can be played. To be played, the program
	 * must be either recorded or in the process of recording and
	 * must not be a failed event.  Even if a program is in record
	 * state it might still be failed. Alternatively, an Import event
	 * may be played (STRATEGY_CIMP).
	 */
#ifdef XTVSER_FEATURE_PDL
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, &strategy_cimp);
#endif
#ifdef XTVSER_FEATURE_BDL
stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &strategy_bdl);
#endif
	if (stat == X_OK) {
		/* Import Event */
		if (strategy_cimp == XTRUE && strategy_bdl == XFALSE) {
			is_playable = XTRUE;
		} else {
			/* Block playback of suspended BDL or currently recording items */
			if (strategy_bdl==XTRUE)
			{
				if(EVENT_IsRecorded(cat_handle, prog_handle))
					is_playable = XTRUE;
			}
			else
			{
			/* If Event is recorded/recording. */
			/* As a safety measure: also allow playback if the recording is in recorded state and not failed... */
 			if (  EVENT_IsRecorded(cat_handle, prog_handle) ||
				  EVENT_IsRecording(cat_handle, prog_handle)||
				  (EVENT_InRecordedState(cat_handle, prog_handle) && !EVENT_IsFailed(cat_handle, prog_handle)) )
			{
				 is_playable = XTRUE;
			}
		}
	}
	}

	 return is_playable;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayStartNewPlayback(_in_ PLAY_SESSION *this, _in_ PBAG_HANDLE pbag_handle)
/*!<
  \Description: Initiates playback of a program .
  \Parameters:
		this		- Play Session for which play needs to start.
		pbag_handle - parameters defining the starting conditions.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayStartNewPlayback")

	XSTATUS stat			= X_OK;
	XSTATUS handle_stat		= X_ERROR;
	XCATHANDLE cat_handle	= XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    XCATHANDLE          playCatalogHandle = XCATHANDLE_ILLEGAL;
#endif
	XLONG speed;
	XPOSITION_OFFSET origin;
	XLONG position_in_ms;
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    XLONG   end_position;
    XULONG rbHandle;
    XBOOL is_recorded_play_back;
#endif
	XCONNID 	connid		= E_XCONNID_UNDEF;

	XLOCATOR 	src;     		/* source locator for the playback */
	XCDATA		xcdata_src;		/* data for creating the source locator */

	XCA_HANDLE_TYPE xcaHandle;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR xloc_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEVMAN_LOGICAL_DEVICE_HANDLE	hLDevice = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
        XCONNECTION subt_reuse_xconn = XCONNECTION_INVALID;

	if((this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE )){
		/* Prepare the source locator from the file name. */
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
		XDEBUG_LOW_REPORT_1(0u,"sizeof(this->full_path_name):%d", sizeof(this->full_path_name));
		xcdata_src.data   = this -> full_path_name;
		xcdata_src.length = strlen((char *)(this -> full_path_name));
  		XDEBUG_LOW_REPORT_1(0u,"Start playback with file name %s", this -> full_path_name);
#else
		xcdata_src.data   = this -> file_name;
		xcdata_src.length = strlen((char *)(this -> file_name));
  		XDEBUG_LOW_REPORT_1(0u,"Start playback with file name %s", this -> file_name);
#endif
		/* Create the source locator based on the file name. */
		if (stat == X_OK) {

			XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_MakeFile. file_name_length:%u, file_name:%s, file_open_type:%u",
				xcdata_src.length, xcdata_src.data, XFILE_OPEN_MODE_LINEAR_APPEND);

			stat = XMW_LOCATOR_MakeFile (XCDATA_MakeConst(&xcdata_src), XFILE_OPEN_MODE_LINEAR_APPEND, &src);
            if (stat == X_OK) {
                stat = XMW_LOCATOR_Copy (&this->src, &src);  //caching the source locator in play session to provide decod
            }
			TYPE2STR_EAPI_XLOCATOR(&src, xloc_str);
			XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeFile. status:%d, xlocator:%s", stat, xloc_str);
		}
	}
	else{
			XDEBUG_EXTBEFORE_0(0u,"For mrdvr copy source locator from play session ");
			stat = XMW_LOCATOR_Copy (&src,&this->src);

			TYPE2STR_EAPI_XLOCATOR(&src, xloc_str);
			XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_Copy. status:%d, xlocator:%s", stat, xloc_str);
	}

	/* Assign the XCONNID. */
	if (stat == X_OK) {
		stat = PlayAssignXconnid (this, &connid);
	}

	if((this->is_mrdvr == XFALSE ) && (this->is_abrVod == XFALSE )){

		if (stat == X_OK) {
		/* TBD - to change to appropriate one while supporting more than one internal PVRable drives */
#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
				stat = XINIT_GetPVRLogicalDeviceHandle(&hLDevice);
				XDEBUG_HIGH_REPORT_1(0u,"Device Handle %d ",hLDevice);

				if(hLDevice == XDEVMAN_ILLEGAL_HANDLE){
					XDEBUG_WARNING_0 (0u,"Got illegal device handle ");
					XDEBUG_ASSERT_ZERO("hLDevice == XDEVMAN_ILLEGAL_HANDLE");
					stat = X_ERROR;
				}
				if(stat == X_OK)
					stat = XDEVMAN_GetDeviceInfo(hLDevice,&devInfo);
#else
				strncpy((char*)devInfo.deviceSpec.diskInfo.driveLetter,(char*)this -> full_path_name, DRIVE_LETTER_PREFIX_LEN - 1);
				devInfo.deviceSpec.diskInfo.driveLetter[DRIVE_LETTER_PREFIX_LEN - 1] = '\0';
#endif

#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
				if(stat == X_OK)
					stat = PANEL_FindDriveHandle((XUCHAR *)devInfo.deviceSpec.diskInfo.driveLetter, &(this->drive_handle));


				if (stat == X_OK)
					stat = PANEL_PowerDeviceON(E_XPVR_DRIVE_USER_PLAY,this->drive_handle);
#endif
		}
	}

	/* Configure and run the playback. */
	if (stat == X_OK) {
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
         stat = Play_GetCatalogHandle(&playCatalogHandle);
        if((stat == X_OK)&&(playCatalogHandle!=XCATHANDLE_ILLEGAL))
            stat = XCATALOG_FindById(playCatalogHandle,&prog_handle,this->prog_id);
        if(stat == X_OK && CATALOG_IsReviewBuffer(playCatalogHandle, prog_handle))
        {
			stat = Play_Pbag_GetAll(pbag_handle, &speed, &origin, &position_in_ms, &end_position ,XNULL, XNULL, XNULL,&rbHandle,&is_recorded_play_back);
        }
        else
        {
            stat = Play_Pbag_GetAll(pbag_handle, &speed, &origin, &position_in_ms, XDURATION_NULL ,XNULL, XNULL, XNULL,RB_HANDLE_ILLEGAL,XFALSE);
        }
		if ((stat == X_OK) && IS_PLAYBACK_OF_CONTENT_FROM_RB(this))
        {
			XDEBUG_HIGH_REPORT_2(0u,"start_offset_in_ms:%d last_viewed_offset_in_ms:%d",this->start_offset_in_ms,this->last_viewed_offset_in_ms);

			if ( this->last_viewed_offset_in_ms !=XDURATION_NULL )
			{
				this->initial_play_position = this->last_viewed_offset_in_ms;
				stat = PANEL_PlayConfigure (
							connid,
							&src,
							&(this -> dest),
							speed,
							XPOSITION_OFFSET_START,
							this->last_viewed_offset_in_ms,
							XFALSE,
                                                        subt_reuse_xconn,
							&(this -> xcon));
			}
			else
			{
				this->initial_play_position = this->start_offset_in_ms+1000;
				stat = PANEL_PlayConfigure (
							connid,
							&src,
							&(this -> dest),
							speed,
							XPOSITION_OFFSET_START,
							this->start_offset_in_ms+1000,
							XFALSE,
                                                        subt_reuse_xconn,
							&(this -> xcon));
			}
        }
        else
        {
            if(origin==XPOSITION_OFFSET_START)
            {
                this->initial_play_position = position_in_ms;
            }
            else if(origin == XPOSITION_OFFSET_END)
            {
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
                PANEL_GetFileDuration(this->full_path_name, &this->initial_play_position);
#else
                PANEL_GetFileDuration(this->file_name, &this->initial_play_position);
#endif
                this->initial_play_position = this->initial_play_position - position_in_ms;
			}
            stat = PANEL_PlayConfigure (
						connid, &src, &(this -> dest),
						speed, origin, position_in_ms, XFALSE,
                                                subt_reuse_xconn,
						&(this -> xcon));
        }
#else
		if (stat == X_OK)
			stat = Play_Pbag_GetAll(pbag_handle, &speed, &origin, &position_in_ms, XNULL, XNULL, XNULL);

        if(origin==XPOSITION_OFFSET_START)
        {
            this->initial_play_position = position_in_ms;
        }
        else if(origin == XPOSITION_OFFSET_END)
        {
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
            PANEL_GetFileDuration(this->full_path_name, &this->initial_play_position);
#else
            PANEL_GetFileDuration(this->file_name, &this->initial_play_position);
#endif
            this->initial_play_position = this->initial_play_position - position_in_ms;
        }

		if (stat == X_OK)
			stat = PANEL_PlayConfigure (
						connid, &src, &(this -> dest),
						speed, origin, position_in_ms,XFALSE,
                                                subt_reuse_xconn,
						&(this -> xcon));
#endif
	}

	if (stat == X_OK) {
		stat = PANEL_AllowRun (this -> xcon);
	}

	/* Notify CA about the starting playback. */
	if (stat == X_OK && (this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE )) {
		/* Fetch handles assocated with the session. */
		handle_stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);
		stat = handle_stat;

        stat = PSCCA_Play (cat_handle,prog_handle, this -> xcon, XTRUE);

		/* Free the program and catalog handle. */
		if (handle_stat == X_OK) {
			XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  		}
	}
	else if(this->is_mrdvr == XTRUE){
		xcaHandle.ca_info_length = 0;
		/*call CA monitor directly for MRDVR*/

		stat = XCA_MonitorService (this -> xcon,XTRUE,XFALSE,XFALSE, xcaHandle);
		XDEBUG_LOW_REPORT_1(0u,"XCA_Monitore returbed stat %d ",stat);
	}

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayAssignXconnid (_in_ PLAY_SESSION *this, _out_ XCONNID *pXconnid)
/*!<
  \Description: Assigns XCONNID for the play session
  \Parameters:
		this - the playback session for which needs to assign a XCONNID
		pXconnid - the assigned XCONNID
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayAssignXconnid")

	XSTATUS stat = X_OK;
	XBOOL is_primary = XFALSE;

	*pXconnid = E_XCONNID_UNDEF;


	if (this->is_abrVod == XTRUE )
	{
		*pXconnid = E_XCONNID_ABR_VOD_PLAY;
	}
	else
	{
	if (stat == X_OK) {
		stat = PlayIsPrimary(this, &is_primary);
	}

	if (stat == X_OK) {
		if (is_primary == XTRUE) {
			*pXconnid = E_XCONNID_PLAY1;
		} else {
			*pXconnid = E_XCONNID_PLAY2;
		}

		}
	}

    return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PlayStartAnotherPlayback(_in_ PLAY_SESSION *this, _in_ PLAY_SESSION *pExisting_playback)
/*!<
  \Description: Initiates playback of a program on an existing xconnection.
  \Parameters:
		this - the playback session which needs to start playing.
		pExisting_playback - the second playback already running on the requested xconnection
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayStartAnotherPlayback")

	XSTATUS stat = X_OK;

	/* Copy xconnection-related data from the existing playback to the new one. */
	this -> xcon = pExisting_playback -> xcon;
	this -> last_xcon_reason = pExisting_playback -> last_xcon_reason;
	this -> last_interruption_reason = pExisting_playback -> last_interruption_reason;
	this -> last_msg_interruption_reason = pExisting_playback -> last_msg_interruption_reason;
	this -> is_start_msg_sent = pExisting_playback -> is_start_msg_sent;

	memcpy (this -> file_name, pExisting_playback -> file_name, PSC_MAX_FILE_NAME);
       memcpy (this -> full_path_name , pExisting_playback -> full_path_name, XFILE_FULL_PATH_NAME_MAX_LEN);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayCheckIfFirstInRb(_in_  PLAY_SESSION *this,
								     _out_ PLAY_SESSION **ppSecond_playback,
								     _out_ XBOOL *is_first)
/*!<
  \Description: Sets the is_first value of the playback object and returns the second playback on
 				the same destination if exists.
  \Parameters:
 		this - the program querying for.
		ppSecond_playback - object of the existing playback for the same xconnection.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayCheckIfFirstInRb")

	XSTATUS stat = X_OK;
	XBOOL is_same_dest_and_RBid = XFALSE; /* whether both playbacks are to the same destination */
	int				i = 0;
	/* Search for another RB playback with the same ID, running to the same destination. */
		for (i=0; i < PLAY_MAX_HANDLES_NUM; i++) {
		if ((PlaySessions[i].session_id != PLAY_SESSION_ID_ILLEGAL) &&
			(PlaySessions[i].is_rb == XTRUE) &&
				(&(PlaySessions[i]) != this)) {
				stat = PlayIsSameRBDestAndId (&(PlaySessions[i]), this, &is_same_dest_and_RBid);
				if (stat != X_OK) {
					break;
				}

				if (is_same_dest_and_RBid == XTRUE) {
					*ppSecond_playback = &(PlaySessions[i]);
					break;
				}
			}
		}

	/* If a another (prior) playback is found, this new one is not "first" */
		if ((stat == X_OK) && (*ppSecond_playback == XNULL)) {
		*is_first = XTRUE;
		} else {
		*is_first = XFALSE;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayIsSameRBDestAndId(_in_ PLAY_SESSION *first_session,
									  _in_ PLAY_SESSION *second_session,
									  _out_ XBOOL *is_same)
/*!<
  \Description: Sets the is_same according to whether first_session and second_session
				have the same destinition and same RB_ID.
  \Parameters:
 		first_session	- first session
		second_session	- second session
		is_same			- whether or not first_session and second_session
						  have the same destinition and same RB_ID.
  \Returns:

 ----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayIsSameRBDestAndId")

	XSTATUS stat = X_OK;
	XSTATUS handle_stat		= X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	XBOOL is_same_dest = XFALSE;

	XUCHAR first_rb_id;
	XUCHAR second_rb_id;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	/* Check the destinations.  They must match. */
	if (stat == X_OK) {
		TYPE2STR_EAPI_XLOCATOR(&(first_session -> dest), src_str);
		TYPE2STR_EAPI_XLOCATOR(&(second_session -> dest), dest_str);
		XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

		stat = XMW_LOCATOR_IsSame (&(first_session -> dest), &(second_session -> dest), &is_same_dest);

		XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same_dest));
  	}

	/* If the destinations match, check the RB Id's.  They also must match. */
	if ((stat == X_OK) && (is_same_dest == XTRUE)) {

		/* Get the rb_id of the first session. */
	if (stat == X_OK) {
			/* Fetch handles assocated with the first session. */
			handle_stat = PlayGetProgramHandles (first_session, &cat_handle, &prog_handle);
			stat = handle_stat;
	}

	if (stat == X_OK) {
			stat = XCATALOG_GetPropU8 ( cat_handle, prog_handle,
											E_XCATALOG_PROP_RB_ID, (&first_rb_id) );
  	}

		/* Free the first session's program handle. */
		if (handle_stat == X_OK) {
	        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}

		/* Get the rb_id of the second session. */
	if (stat == X_OK) {
			/* Fetch handles assocated with the second session. */
			handle_stat = PlayGetProgramHandles (first_session, &cat_handle, &prog_handle);
		stat = handle_stat;
  	}

	if (stat == X_OK) {
				stat = XCATALOG_GetPropU8 ( cat_handle, prog_handle,
												E_XCATALOG_PROP_RB_ID, (&second_rb_id) );
	}

		/* Free the second session's program handle. */
		if (handle_stat == X_OK) {
		       XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		}

		/* If the RB Id's also match then mark it "same". */
		if ((stat == X_OK) && (first_rb_id == second_rb_id)) {
			*is_same = XTRUE;
		}
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayPrepareToStop(_in_ PLAY_SESSION *this)
/*!<
  \Description: Handle the actions that need to be done before stopping the playback of the program.
  \Parameters:
 		this - the playback session to be stopped.
  \Returns:
\*----------------------------------------------------------------------------*/
    {
    XDEBUG_DEFINE_FUNC("PlayPrepareToStop")

    XSTATUS stat = X_OK;
    XSTATUS handle_stat = X_ERROR;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XDURATION 	last_position	= 0;	/* last play position - for storage in the catalog */

    /* If the session is not a review buffer or if it is recording content playback, and it's not a preview play... */
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
        if (((IS_RB_PLAYBACK(this) == XFALSE) || IS_PLAYBACK_OF_CONTENT_FROM_RB(this)) && (this -> is_preview == XFALSE) && (this -> is_mrdvr == XFALSE) &&
            (this ->is_abrVod == XFALSE))
#else
        if ((this -> is_rb == XFALSE) && (this -> is_preview == XFALSE) && (this -> is_mrdvr == XFALSE) &&
            (this ->is_abrVod == XFALSE))
#endif
        {
        /* Fetch handles assocated with the session. */
        handle_stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);
        stat = handle_stat;

        /* Store the last playback position. */
        if (stat==X_OK) {
            stat=PlayGetPosition (this, &last_position);
        }



        if (stat==X_OK) {
            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
                        E_XCATALOG_PROP_LAST_POSITION, last_position, XTRUE);
        } else if (stat == PLAY_ERR_NOT_RUNNING) {
            /* Ignore the case when playback was stopped before it actually started. */
            stat = X_OK;
        }

#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
        if(stat != X_OK)
            stat = X_OK;
#endif
        /* Free the program and catalog handle. */
        if (handle_stat == X_OK) {
            XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
            }
        XDEBUG_HIGH_REPORT_3(0u,"Playback Stopped, play position updated: pid:%d,offset:%d,status:0x%x\n",
                        this->prog_id, last_position, stat);
        }
        else if (this->is_mrdvr == XTRUE)
        {
            stat = PlayGetPosition (this, &last_position);

            if(stat != X_OK) {
                last_position = 0;
            }
            this->remote_playback_detail.last_viewed_position = last_position;
        }

        XDEBUG_HIGH_REPORT_2(0u,"Playback Stopped, RB-no catalog update:pid:%d, status:0x%x\n",
                    this->prog_id, stat);
    return stat;
    }

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayGetPosition(_in_ PLAY_SESSION *this, _out_ XDURATION  *pPosition_in_ms)
/*!<
  \Description: Obtain current playback offset.
  \Parameters:
 		this - the session offset is requested for.
		pPosition_in_ms - the current playback offset.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PlayGetPosition")

    XSTATUS stat = X_OK;
    PANEL_XCON_STATUS con_status = PANEL_XCON_STATUS_UNDEFINED; /* panel status of the connection */

    /* obtain panel status */
    if (stat == X_OK) {
    	stat = PANEL_GetXConStatus(this->xcon, &con_status);
    }
    /* checking panel state to avoid calling panel if connection is not active */
    if (stat == X_OK) {
        switch (con_status) {
            case PANEL_XCON_STATUS_ACTIVE:
            /* Call the panel to obtain the current playback offset. */
                stat = PANEL_PlayGetOffset (this -> xcon,  pPosition_in_ms);
                if (X_OK != stat)
                {
                    XDEBUG_ERROR_2(0u,"PlayGetPosition: PANEL_PlayGetOffset: xcon = %d, stat = %d", this->xcon, stat);
                }
                break;
            default:
                stat = PLAY_ERR_NOT_RUNNING;
                break;
        } /* switch */
    }
    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlaySendNotify(	_in_ PLAY_SESSION *this,
								_in_ E_PSC_EVENT psc_event,
									_in_ XBOOL is_another_on_xcon)
/*!<
  \Description: send playback module notifications to the PSC.
  \Parameters:
 		this - the playback session to which the message relates.
 		psc_event - the relevant event.
 		is_another_on_xcon - whether there is another playback on the same xconnection
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlaySendNotify")

	XSTATUS stat = X_OK;
	PSC_EVENT_DATA event_data; /* data related to the notification */



	if (stat == X_OK && (this->is_mrdvr == XFALSE)) {/*dont send notification for mrdvr paly back*/
		event_data.play_record_data.xcon = this -> xcon;
		event_data.play_record_data.prog_id = this -> prog_id;
		event_data.play_record_data.is_another_on_xcon = is_another_on_xcon;
        stat = XTV_Notify (psc_event, &event_data);
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayIsPrimary(_in_ PLAY_SESSION *this, _out_ XBOOL *pIs_primary)
/*!<
  \Description: Returns whether the destination of this is the primary one
  \Parameters:
 		this - the session for which the primality check is requested for.
		is_primary - whether the destination of this is the primal.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayIsPrimary")

	XSTATUS stat = X_OK;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */


	TYPE2STR_EAPI_XLOCATOR(&(this -> dest), src_str);
	TYPE2STR_EAPI_XLOCATOR(&play_primary_dest, dest_str);
	XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

	stat = XMW_LOCATOR_IsSame(&(this -> dest), &play_primary_dest, pIs_primary);

	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(*pIs_primary));

	return stat;
}


/*----------------------------------------------------------------------------*\
  General functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS Play_GetCatalogHandle(_out_ XCATHANDLE *pCat_handle)
/*!<
  \Description: Allocates a catalog handle to be used by the play module functions.
  \Parameters:
		pCat_handle - the catalog handle.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("Play_GetCatalogHandle")

	XSTATUS	stat = X_OK;

	if (stat == X_OK) {
		stat = PVR_GetCatalogHandle (pCat_handle);
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC	XSTATUS PlayGetProgramHandles(_in_  PLAY_SESSION *this,
									  _out_ XCATHANDLE  *pCat_handle,
									  _out_ XPROGHANDLE *pProg_handle)
/*!<
  \Description: Retrieves catalog and program handles for the session.
  \Parameters:
		\- this			- the session
		\- pCat_handle	- the associated catalog handle
		\- pProg_handle - the associated program handle
  \Returns: X_OK if all is well, some other value is a problem occurs.
\*----------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;

	if ( this->prog_id != XPROGRAM_ID_ILLEGAL ) {
		/* Get the handle to the DB for Play. */
		stat = Play_GetCatalogHandle (pCat_handle);

		if (stat == X_OK)
			/* Get a handle to the program associated with the session */
	        stat = XCATALOG_FindById (*pCat_handle, pProg_handle, this->prog_id);
    }
	else
		stat = X_ERROR;

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayGetPlayHandle( _in_ PLAY_SESSION * this,
										_out_ PLAY_HANDLE *pPlay_handle)
/*!<
  \Description: Returns the external handle of a playback session.
  \Parameters:
		this - the session to get handle for.
		pPlay_handle - the external playback handle.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayGetPlayHandle")

	XSTATUS	stat = X_OK;

	if (this != XNULL) {
		*pPlay_handle = (PLAY_HANDLE) this;
	} else {
		*pPlay_handle = PLAY_HANDLE_ILLEGAL;
		stat = X_ERROR;
	}

	return stat;
		}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayGetFromPlayHandle( _in_ PLAY_HANDLE play_handle,
									   _out_ PLAY_SESSION **ppPlay_session)
/*!<
  \Description: Retrieves a playback sessiop object from external handle.
  \Parameters:
		play_handle 	- the external play handle
		ppPlay_session 	- the playback session
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayGetFromPlayHandle")

  	XSTATUS	stat = X_OK;

	/* Verify input. */
	if ((play_handle == PLAY_HANDLE_ILLEGAL) || (ppPlay_session == XNULL)) {
		stat = X_ERROR;
			}

	if (stat == X_OK) {
		/* Obtain a pointer to the session. */
		*ppPlay_session = (PLAY_SESSION *) play_handle;

		/* Verify and indicate whether the Play handle & session are valid. */

		/* Do this in two steps:
			1. Check that the input handle was legal.
			2. Check that the resulting session ID is legal.
		*/

		if ((*ppPlay_session) -> session_id == PLAY_SESSION_ID_ILLEGAL) {
			stat = X_ERROR;
		}
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayFindThisBySessionId(_in_  PLAY_SESSION_ID session_id,
										_out_ PLAY_SESSION **ppPlay_session)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayFindThisBySessionId")

		XSTATUS			stat = X_OK;
	XBOOL is_found = XFALSE;  /* whether object was found */
	int				i = 0;

	/* Search for the playback object. */
	if (stat == X_OK) {
  		for (i = 0; i < PLAY_MAX_HANDLES_NUM; i++) {
			if (PlaySessions[i].session_id == session_id) {
				*ppPlay_session = &(PlaySessions[i]);
				is_found = XTRUE;
				break;
			}
		}
	}

	/* If not found - set return object to null and return error. */
	if ((stat == X_OK) && (is_found == XFALSE)) {
		*ppPlay_session = XNULL;
		stat = PLAY_ERR_NOT_FOUND;
	}

		return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayGetIndexFromHandle(_in_ PLAY_HANDLE play_handle,
									   _out_ int *pIndex)
/*!<
  \Description: Returns the pvr_index in the play sessions array matching the given handle.
  \Parameters:
 		play_handle - the handle querying for.
		pIndex - the pvr_index which was found.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayGetIndexFromHandle")

	XSTATUS			stat = X_OK;

	PLAY_SESSION *Play_session;

	stat = PlayGetFromPlayHandle(play_handle, &Play_session);
	if (stat == X_OK) {
		*pIndex = Play_session - &(PlaySessions[0]);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PlayGetPlayState(PLAY_SESSION *this, _out_ PLAY_STATE *pPlay_state)
{
	XDEBUG_DEFINE_FUNC("PlayGetPlayState")

	XSTATUS	stat = X_OK;
	E_PLAY_INT_STATES internal_play_state;

	*pPlay_state = E_PLAY_STATE_UNDEF;

	/* Get external state according to internal state. */
	PlayGetFSMState (this, &internal_play_state);

	if (stat == X_OK) {
		switch (internal_play_state) {

			case  E_PLAY_INT_ST_WAIT_RUN:
				*pPlay_state = E_PLAY_STATE_STARTING;
				break;

			case  E_PLAY_INT_ST_RUNNING:
				*pPlay_state = E_PLAY_STATE_RUNNING;
				break;

			case  E_PLAY_INT_ST_WAIT_STOP:
			case  E_PLAY_INT_ST_WAIT_RELEASE:
				*pPlay_state = E_PLAY_STATE_STOPPING;
				break;
			case  E_PLAY_INT_ST_NULL:
				/* If event is just about to start, mark as starting; if just stopped mark as stopped. */
				*pPlay_state = (this -> has_been_stopped == XTRUE) ?
						E_PLAY_STATE_STOPPED : E_PLAY_STATE_STARTING;
				break;

			default:
				XDEBUG_ASSERT_ZERO ("unknown internal Play state\n");
				break;
		} /* switch */
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC E_PLAY_MSG_TYPE getMsgType(XMSG *pMsg) {
/*!<
  \Description: Extracts the message type from a play message.
  \Parameters:
		pMsg - the message.
  \Returns:
		the Play message type from the message.
\*----------------------------------------------------------------------------*/
	return (E_PLAY_MSG_TYPE) pMsg->PLAY_MSG_TYPE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgType(XMSG *pMsg, E_PLAY_MSG_TYPE type) {
/*!<
  \Description: Sets the message type of a message.
  \Parameters:
		pMsg - the message to be sent.
		type - the message type
  \Returns:
		none.
\*----------------------------------------------------------------------------*/
	pMsg->PLAY_MSG_TYPE = type;
}

/*----------------------------------------------------------------------------*/
PRVFUNC PLAY_SESSION_ID getMsgSessionId(XMSG *pMsg) {
/*!<
  \Description: Extracts the session Id from a message.
  \Parameters:
		pMsg - the message.
  \Returns:
		the session id.
\*----------------------------------------------------------------------------*/
	return (PLAY_SESSION_ID) pMsg->PLAY_MSG_SESSION_ID;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgSessionId(XMSG *pMsg, PLAY_SESSION_ID session_id) {
/*!<
  \Description: Sets the session Id of a message.
  \Parameters:
		pMsg - the message to be sent.
		session_id - the session id.
  \Returns:
		none.
\*----------------------------------------------------------------------------*/
	pMsg->PLAY_MSG_SESSION_ID = session_id;
}

/*----------------------------------------------------------------------------*/
PRVFUNC E_PLAY_INPUT getMsgFsmInput(XMSG *pMsg) {
/*!<
  \Description: Extracts the fsm input from a play message.
  \Parameters:
		pMsg - the message.
  \Returns:
		the fsm input from the message.
\*----------------------------------------------------------------------------*/
	return (E_PLAY_INPUT) pMsg->PLAY_MSG_FSM_INPUT;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgFsmInput(XMSG *pMsg, E_PLAY_INPUT fsm_input) {
/*!<
  \Description: Sets the fsm input of a message.
  \Parameters:
		pMsg - the message to be sent
		fsm_input - the play fsm input
  \Returns:
\*----------------------------------------------------------------------------*/
	pMsg->PLAY_MSG_FSM_INPUT = fsm_input;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlaySendMessage(_in_  XMSG *pMsg)
/*!<
  \Description: Sends an internal message to the play module.
  \Parameters:
		pMsg - the message to be sent.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlaySendMessage")

	XSTATUS	stat = X_OK;

	/* Add general fields used for all the messages of the play module. */
	pMsg -> XCLASS = PSC_MSG_CLASS;

	/* send the message */
	if (stat == X_OK) {
		stat = XTV_SendMessage (pMsg);
		if (stat == X_OK) {
			play_sent_int_msg++;  /* Count the internal message as sent. */
		}
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayLock(void)
/*!<
  \Description: Locks the play module internal data, using the catalog lock.
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayLock")

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = Play_GetCatalogHandle (&cat_handle);
	}
	/* Lock the play module. */
	if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"PlayLock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayUnlock(void)
/*!<
  \Description: Unlocks the play module internal data, using the catalog lock, to avoid dead-locks
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayUnlock")

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = Play_GetCatalogHandle (&cat_handle);
	}
	/* Unlock the module data. */
	if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"PlayUnlock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}

/*----------------------------------------------------------------------------*\
  FSM Management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHandleFSMInput(_in_ PLAY_SESSION * this,
									 _in_ E_PLAY_INPUT fsm_input, _in_ XBOOL is_async)
/*!<
  \Description: Handles input to the FSM of the playback session.
  \Parameters:
		this - the session to handle input for.
		fsm_input - the input for the program.
		is_async - whether to forward the message in a synchronous way or via a message call.
  \Returns:
\*----------------------------------------------------------------------------*/
/* WARNING: if is_asynch is set to XFALSE this function will change the state of the FSM,
			 so no actions which are state-dependent may be done by the calling function
			 after this function has been called. */
{
	XDEBUG_DEFINE_FUNC("PlayHandleFSMInput")

	XSTATUS stat = X_OK;
	XMSG msg;     /* message to be sent in case of asynchronous handling */

	if (is_async == XTRUE) {
		/* send message to handle state transitions */
  		setMsgType(&msg, E_PLAY_MSG_TYPE_FSM);
		setMsgSessionId(&msg, this -> session_id);
		setMsgFsmInput(&msg, fsm_input);
		stat = PlaySendMessage (&msg);
	} else {
		/* Process the input by the FSM immediately. */
		stat = FSM_Input( this->fsm, (XUSHORT)fsm_input );
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayGetFSMState(_in_ PLAY_SESSION * this,
									 _out_ E_PLAY_INT_STATES *pInternal_play_state)
/*!<
  \Description: Returns internal state of playback session.
  \Parameters:
		this - the session to query its state.
		pInternal_play_state - the current internal state of the session.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayGetFSMState")

	XSTATUS stat = X_OK;
	XUSHORT short_state = 0; /* the internal state of the session as stored by the FSM module */

	/* get state from the FSM */
	if (stat == X_OK) {
		stat = FSM_GetState (this -> fsm, &short_state);
	}
	/* convert to enum variable size */
	if (stat == X_OK) {
		*pInternal_play_state = (E_PLAY_INT_STATES) short_state;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayGetStateStr(_in_ PLAY_STATE  play_state, _out_ char *state_str)
/*!<
  \Description: Converts a playback state to a string (for debug purposes).
  \Parameters:
 		play_state - playback state.
		state_str - string describing that state
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayGetStateStr")

	XSTATUS stat = X_OK;

	switch (play_state) {

		case E_PLAY_STATE_UNDEF:
			strncpy (state_str, "E_PLAY_STATE_UNDEF", MAX_STATE_STRING_LEN);
			break;

		case E_PLAY_STATE_STARTING:
			strncpy (state_str, "E_PLAY_STATE_STARTING", MAX_STATE_STRING_LEN);
			break;

		case E_PLAY_STATE_RUNNING:
			strncpy (state_str, "E_PLAY_STATE_RUNNING", MAX_STATE_STRING_LEN);
			break;

		case E_PLAY_STATE_STOPPING:
			strncpy (state_str, "E_PLAY_STATE_STOPPING", MAX_STATE_STRING_LEN);
			break;

		case E_PLAY_STATE_STOPPED:
			strncpy (state_str, "E_PLAY_STATE_STOPPED", MAX_STATE_STRING_LEN);
			break;

		case E_PLAY_STATE_LAST:
			strncpy (state_str, "E_PLAY_STATE_LAST", MAX_STATE_STRING_LEN);
			break;

		default:
			strncpy (state_str, "", MAX_STATE_STRING_LEN);
			break;
	}

	REMOVE_UNUSED_FUNCTION_WARNING(PlayGetStateStr);

	return stat;
}

/*----------------------------------------------------------------------------*\
  Playback object Management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayAllocateNew(_in_ XPROGRAM_ID prog_id,_in_ XBOOL is_mrdvr,
								_in_ XLOCATOR *pSrc,
								_in_ XLOCATOR *pDest,
								_out_ PLAY_SESSION **ppNew_play_session,
								_out_ XBOOL *pIs_new)
/*!<
  \Description: Allocates new entry for playback session and sets initial values.
   If there is already a session with the same program and destination -
   returns the existing playback object.

  \Parameters:
		prog_id - the program to start playback.
		pDest - the destination to start playback on.
		ppNew_play_session - the new playback object.
		pIs_new - whether this is a newly allocated object or an existing one.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayAllocateNew")

	XSTATUS	stat = X_OK;
	XBOOL is_same_dest 	= XFALSE; /* matching destination */
	int i = 0;
	int new_index = -1;  /* pvr_index of the new object */
	int old_index = -1;  /* pvr_index of the old object (if found) */


#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	/* Search for an open slot in the Play session list and for an */
	/* existing play session (if any) which matches the new one.   */

	for (i=0; i < PLAY_MAX_HANDLES_NUM; i++) {
		if (PlaySessions[i].session_id == PLAY_SESSION_ID_ILLEGAL) {
			if (new_index == -1) {
				new_index = i;  /* Save the open slot; continue search for a match. */
			}
		} else { /* Check if the existing play session's program Id and
			  	  * destination are the same as the new request.
			  	  */

				if(is_mrdvr){
					if((PlaySessions[i].is_mrdvr == XTRUE) || (PlaySessions[i].is_abrVod == XTRUE)){
						old_index = i;  /* Note the matching session number. Stop the search. Cant allow second mrdvr*/
						break;
					}
				}
				else if(PlaySessions[i].prog_id == prog_id) {				/* Check if the program ID is the same. */
					is_same_dest = XFALSE;

					/* Check if the destination is the same. */
					TYPE2STR_EAPI_XLOCATOR(&(PlaySessions[i].dest), src_str);
					TYPE2STR_EAPI_XLOCATOR(pDest, dest_str);
					XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

					stat = XMW_LOCATOR_IsSame (&(PlaySessions[i].dest), pDest, &is_same_dest);

					XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same_dest));

					if (stat != X_OK) {
						break;
					}

					/* If the destination is also the same... */
					if (is_same_dest == XTRUE) {
                        old_index = i;  /* Note the matching session number. Stop the search. */
                        break;
					}
			}
		} /* Check for a match */

	} /* Search loop (for) */

	if (stat == X_OK) {
		if (old_index == -1) {  /* if there was no match */
		if (new_index == -1) {
				/* If there is no free slot for a new session return error. */
			stat = X_ERROR;
		} else {
				/* Allocate a new session source id. */
				play_next_session_id++;
				if (play_next_session_id == PLAY_SESSION_ID_ILLEGAL) {
					play_next_session_id++;
			}

				PlaySessions[new_index].session_id = play_next_session_id;
				play_num_sessions_in_use++;

			*pIs_new = XTRUE;

				/* Set the program ID and the destination. */
			PlaySessions[new_index].prog_id = prog_id;

			TYPE2STR_EAPI_XLOCATOR(pDest, src_str);
			XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

			stat = XMW_LOCATOR_Copy (&(PlaySessions[new_index].dest), pDest);

			TYPE2STR_EAPI_XLOCATOR(&(PlaySessions[new_index].dest), dest_str);
			XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_Copy. status:%d, dest:%s", stat, dest_str);


			if(is_mrdvr){
				TYPE2STR_EAPI_XLOCATOR(pSrc, src_str);
				XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

				stat = XMW_LOCATOR_Copy (&(PlaySessions[new_index].src), pSrc);

				TYPE2STR_EAPI_XLOCATOR(&(PlaySessions[new_index].src), dest_str);
				XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_Copy. status:%d, src:%s", stat, dest_str);


			}


				if (stat == X_OK) {
					stat = PlayInitializeEntry ( &PlaySessions[new_index] );
	}

		if (stat != X_OK) {
					PlayFree( &PlaySessions[new_index] );
				}
		}
		} else { /* There was a match - return its pvr_index. */
			*pIs_new  = XFALSE;
			new_index = old_index;
	}

		/* Return the session object address. */
	if (stat == X_OK) {
		*ppNew_play_session = &(PlaySessions[new_index]);
	}
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayInitializeEntry( _in_ PLAY_SESSION *this)
/*!<
  \Description: Initializes data for a new playback object.
  \Parameters:
		this - the object to initialize data for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayInitializeEntry")

	XCHAR name_str[20] = "";
	XUSHORT		mon_index;
	/* set default connection */
		this -> xcon = XCONNECTION_INVALID;

	/* set to default values */
		this -> is_rb = XFALSE;
		this -> is_preview = XFALSE;
		this -> is_start_msg_sent = XFALSE;

		this -> has_been_stopped				= XFALSE;
		this -> is_first						= XFALSE;
		this -> is_last							= XFALSE;

		this -> last_xcon_reason = E_REC_ERR_REASON_OKAY;
		this -> last_interruption_reason = E_REC_ERR_REASON_OKAY;
		this -> last_msg_interruption_reason = E_REC_ERR_REASON_OKAY;

		this -> stop_mode = XSTOP_MODE_DEFAULT;
		this -> is_mrdvr  = XFALSE;
		this -> is_abrVod= XFALSE;
		this -> monitor_offset = XDURATION_NULL;

		strncpy ((char *)this -> file_name, "", PSC_MAX_FILE_NAME);
    	strncpy ((char *)this -> full_path_name, "", XFILE_FULL_PATH_NAME_MAX_LEN);
		sprintf ((char *)name_str, "play:%lu", this -> prog_id);

#ifdef XTVSER_FEATURE_DRM_ABR_VOD
		this -> offer_id = 0;
		strncpy ((char *)this -> content_id, "", MAX_CONTENT_ID_LEN);
		this -> content_id_len = 0;
		this -> drm_flags = CLEAR;
		strncpy((char *)this -> physical_content_id.physical_content_identifier, "", 512);
		this -> physical_content_id.length = 0;
		strncpy ((char *)this -> hfcem.data, "", MAX_PURCHASE_BUNDLE_SIZE);
		this -> hfcem.length = 0;
#endif
		for ( mon_index = 0;mon_index<MAX_NO_OF_POSITION_MONITORING_CLIENTS;mon_index ++ )
		{
			this ->position_monitor [mon_index].IsInUse = XFALSE;
			this ->position_monitor [mon_index].end_boundary = 0;
			this ->position_monitor [mon_index].IsNotified = XFALSE;
			this ->position_monitor [mon_index].Offset = 0;
			this ->position_monitor [mon_index].prev_offset = 0;
			this ->position_monitor [mon_index].notify_type=XPVR_OFFSET_NOTIFICATION_TYPE_INVALID;
			this ->position_monitor [mon_index].start_boundary = 0;
			this ->position_monitor [mon_index].UserParam = 0;
		}
		this ->decoder_type = XDECODER_TYPE_DEFAULT;
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    this->rb_handle = RB_HANDLE_ILLEGAL;
    this->start_offset_in_ms = XDURATION_MAX;
    this->end_offset_in_ms = XDURATION_MAX;
    this->is_playback_of_content_from_rb = XFALSE;
#endif
		FSM_SetName (this -> fsm, name_str);

	return X_OK;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayFree(_in_ PLAY_SESSION * this)
/*!<
  \Description: Releases an  entry of playback session.
  \Parameters:
		this - the entry to free.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayFree")

	/* Protect against duplicate counting. */
	if (this->session_id != PLAY_SESSION_ID_ILLEGAL) {
		play_num_sessions_in_use--;
	}

		this->session_id = PLAY_SESSION_ID_ILLEGAL;
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
		this->rb_handle = RB_HANDLE_ILLEGAL;
#endif
	return X_OK;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayIsExistAnotherXcon(_in_ PLAY_SESSION *this,
										_in_ XBOOL is_check_stopped,
										_out_ XBOOL *pIs_another_xcon )
/*!<
  \Description: Returns whether there is another recording program with the same xconnection.
  \Parameters:
 		this - the program querying for.
		is_check_stopped - whether to include in the search entries which have already been stopped
		pIs_another_xcon - whether there is another program with the same xconnection.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	/* NOTE: lock has not been done here - it will be done by the calling function */
	XDEBUG_DEFINE_FUNC("PlayIsExistAnotherXcon")

	XSTATUS stat = X_OK;
	int i = 0;

	*pIs_another_xcon = XFALSE;

	for (i=0; i < PLAY_MAX_HANDLES_NUM; i++) {
		if ((PlaySessions[i].session_id != PLAY_SESSION_ID_ILLEGAL) &&
			(PlaySessions[i].session_id != this -> session_id) &&
			(PlaySessions[i].xcon == this -> xcon) &&
			((is_check_stopped == XFALSE) || (PlaySessions[i].has_been_stopped == XFALSE))) {
			*pIs_another_xcon = XTRUE;
			break;
		}
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayIsExistAnotherProg(_in_ PLAY_SESSION *this, _out_ XBOOL *pIs_another_prog)
/*!<
  \Description: Returns whether there is another play of the same program (non-stopped)
  \Parameters:
 		this - the program querying for.
		pIs_another_prog - whether there is another play with the same program
  \Returns:
\*----------------------------------------------------------------------------*/
{
	/* NOTE: lock has not been done here - it will be done by the calling function */
	XDEBUG_DEFINE_FUNC("PlayIsExistAnotherProg")

	XSTATUS stat = X_OK;
	int i = 0;

	*pIs_another_prog = XFALSE;

	for (i=0; i < PLAY_MAX_HANDLES_NUM; i++) {
		if ((PlaySessions[i].session_id != PLAY_SESSION_ID_ILLEGAL)
			&& (PlaySessions[i].session_id != this -> session_id)
			&& (PlaySessions[i].prog_id == this -> prog_id)
			&& (PlaySessions[i].has_been_stopped == XFALSE)) {
				*pIs_another_prog = XTRUE;
				break;
		}
	}

	return stat;
}

//=======================================================================================

PUBFUNC XSTATUS Play_sessionisRB(PLAY_HANDLE play_handle,XBOOL *isRB) {

	XSTATUS stat = X_OK;
	PLAY_SESSION *ppPlay_session;

	*isRB = XFALSE;

	stat = PlayGetFromPlayHandle(play_handle,&ppPlay_session);

	if(stat == X_OK) {
		if(ppPlay_session->is_rb == XTRUE) {
			*isRB = XTRUE;
		}
	}
	return stat;
}

//=======================================================================================
PUBFUNC XSTATUS play_sessionisMRDVR(PLAY_HANDLE play_handle, XBOOL *isMRDVR) {
	XSTATUS stat = X_OK;
	PLAY_SESSION *ppPlay_session;

	*isMRDVR = XFALSE;

	stat = PlayGetFromPlayHandle(play_handle,&ppPlay_session);

	if(stat == X_OK) {
		if(ppPlay_session->is_mrdvr== XTRUE) {
			*isMRDVR = XTRUE;
		}
	}

	return stat;

}

//=======================================================================================
PUBFUNC	XSTATUS play_sessionisMANREC(PLAY_HANDLE play_handle, XBOOL *isManRec) {

	XSTATUS stat = X_OK;
	PLAY_SESSION *ppPlay_session;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	*isManRec = XFALSE;

	stat = PlayGetFromPlayHandle(play_handle,&ppPlay_session);

	if(stat == X_OK) {
		stat = PVR_GetCatalogHandle (&cat_handle);
	}

	if(stat == X_OK) {
		stat = XCATALOG_FindById(cat_handle, &prog_handle, ppPlay_session->prog_id);
	}

	if(stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_MANUAL_RECORD, isManRec);
	}

	return stat;
}
//=======================================================================================
PUBFUNC XSTATUS play_IsResumed(PLAY_HANDLE play_handle, XBOOL * isResumed) {

    XSTATUS stat = X_OK;
    PLAY_SESSION *ppPlay_session;

    *isResumed = XFALSE;

    stat = PlayGetFromPlayHandle(play_handle,&ppPlay_session);

    if(stat == X_OK)
    {
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
        if(IS_PLAYBACK_OF_CONTENT_FROM_RB(ppPlay_session))
        {
            if(ppPlay_session->last_viewed_offset_in_ms > 0)
            {
              *isResumed = XTRUE;
            }
        }
        else
#endif
        {
            if(ppPlay_session->initial_play_position > 0)
            {
                *isResumed = XTRUE;
            }
        }
    }

    return stat;
}
//=======================================================================================
PUBFUNC	XSTATUS Play_GetStreamDefinitionType(PLAY_HANDLE play_handle, XSTREAM_DEFINITION_TYPE *streamDefinitionType) {

	XSTATUS stat = X_OK;
	PLAY_SESSION *this      = XNULL;
	XCATHANDLE cat_handle   = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	stat = PlayGetFromPlayHandle (play_handle, &this);
	/* Get the play instance from the play_handle */
	if (stat == X_OK)
	{
		stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);

		if (stat == X_OK) {
		    stat = XCATALOG_GetProp32 ( cat_handle, prog_handle,
	                                                  E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, (uint32_t *)streamDefinitionType);
		}
	}
	return stat;
}
//=======================================================================================

#ifdef XTVSER_FEATURE_DRM_ABR_VOD
PUBFUNC XSTATUS Play_GetABRconfigParams(PLAY_HANDLE play_handle, XCONN_EXT_INFO *xconn_ext_info) {

XSTATUS stat = X_OK;
PLAY_SESSION *ppPlay_session;

	stat = PlayGetFromPlayHandle(play_handle,&ppPlay_session);

	if(stat == X_OK && xconn_ext_info) {

		xconn_ext_info->INFO.abrvod_param.offer_id = ppPlay_session->offer_id;
		xconn_ext_info->INFO.abrvod_param.flags = ppPlay_session->drm_flags;


		memcpy( xconn_ext_info->INFO.abrvod_param.content_id,
			    ppPlay_session->content_id, (XUSHORT)ppPlay_session->content_id_len);

		xconn_ext_info->INFO.abrvod_param.fcem.length = ppPlay_session->hfcem.length;
		if(NULL != (xconn_ext_info->INFO.abrvod_param.fcem).data) {
			memcpy((xconn_ext_info->INFO.abrvod_param.fcem).data,
					ppPlay_session->hfcem.data,ppPlay_session->hfcem.length);
		}


	#if 0

		// Not deleting this line, may be future use.

		if(xconn_ext_info->INFO.abrvod_param.server_uri) {
			xconn_ext_info->INFO.abrvod_param.server_uri.length = ppPlay_session.key_file_uri.length;
			if(xconn_ext_info->INFO.abrvod_param.server_uri.uri) {
				memcpy(xconn_ext_info->INFO.abrvod_param.server_uri.uri,
					   ppPlay_session.key_file_uri.uri, ppPlay_session.key_file_uri.length);
			}
		}
	#endif


		xconn_ext_info->INFO.abrvod_param.physical_content_id.length = ppPlay_session->physical_content_id.length;

		if(NULL != (xconn_ext_info->INFO.abrvod_param.physical_content_id).physical_content_identifier) {
			memcpy(xconn_ext_info->INFO.abrvod_param.physical_content_id.physical_content_identifier,
					ppPlay_session->physical_content_id.physical_content_identifier,
					ppPlay_session->physical_content_id.length);
		}

		xconn_ext_info->INFO.abrvod_param.initial_playback_position = ppPlay_session->initial_play_position;
		xconn_ext_info->INFO.abrvod_param.delivery_type = ppPlay_session->delivery_type;
	}

return stat;
}
#endif


PRVFUNC XSTATUS Play_NotifyTimeOffset (	_in_	XCONNECTION xcon,  _in_ XDURATION offset )
{
	XDEBUG_DEFINE_FUNC("Play_NotifyTimeOffset")

	XSTATUS 			stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	PLAY_HANDLE			play_handle;
	PLAY_SESSION 		*this = XNULL;
	XUSHORT				mon_index;
	XDURATION			start_boundary;
	XDURATION			end_boundary;
	XULONG				offset_in_seconds;
	XULONG				user_offset;
	XULONG				speed;
	XBOOL				is_to_notify = XFALSE;

	/* Prerequest : Lock the play module data. */
	if (stat == X_OK)
	{
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	offset_in_seconds = offset / 1000;

	XDEBUG_LOW_REPORT_2 (0u, "offset_in_seconds:%d offset_in_milliseconds:%d", offset_in_seconds, offset );

	/* Step 1 : Get the play handle from the xconnection */
	if ( stat == X_OK )
	{
		stat = Play_FindByXcon(xcon, PLAY_HANDLE_ILLEGAL, &play_handle);
	}

	/* Step 2 : Get the play instance from the handle */
	if (stat == X_OK)
	{
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}
	XDEBUG_LOW_REPORT_2 ( 0u, "play_handle:%d stat:%d", play_handle, stat );


	/* Step 5 : Add a new monitoring client. Return failure of max clients reached */
	if(stat==X_OK)
	{
		for (mon_index = 0; mon_index < MAX_NO_OF_POSITION_MONITORING_CLIENTS; mon_index ++ )
		{
			is_to_notify = XFALSE;

			XDEBUG_LOW_REPORT_3 (
				0u ,
				"processing monitoring index : %d is_in_use:%d notify_type:%d",
				mon_index,
				this ->position_monitor[mon_index].IsInUse,
				this ->position_monitor [mon_index].notify_type);


			if(this ->position_monitor[mon_index].IsInUse==XTRUE)
			{
				user_offset = this ->position_monitor [mon_index].Offset;
				if(this ->position_monitor [mon_index].notify_type==XPVR_OFFSET_NOTIFICATION_TYPE_STREAM_INTEVAL)
				{
					start_boundary = (offset_in_seconds / user_offset  ) * user_offset;
					end_boundary = start_boundary + user_offset;

					XDEBUG_LOW_REPORT_5 (
								0u,
								"user_offset:%ld st_bound:%ld end_bound:%ld st_bound1:%ld end_bound1:%ld",
								user_offset,
								start_boundary,
								end_boundary,
								this ->position_monitor [mon_index].start_boundary,
								this ->position_monitor [mon_index].end_boundary );

					if (( this ->position_monitor [mon_index].start_boundary != start_boundary )&&
						( this ->position_monitor [mon_index].end_boundary != end_boundary ))
					{
						is_to_notify = XTRUE;
						this ->position_monitor [mon_index].start_boundary = start_boundary;
						this ->position_monitor [mon_index].end_boundary = end_boundary;
					}
				}
				else if(this ->position_monitor [mon_index].notify_type==XPVR_OFFSET_NOTIFYCATION_TYPE_ONCE)
				{
					if(offset_in_seconds==user_offset)
					{
						XDEBUG_LOW_REPORT_0 ( 0u, "current_offset and user_offset is same" );

						is_to_notify = XTRUE;
					}

					XDEBUG_LOW_REPORT_1 (0u, "prev_offset:%d", this ->position_monitor [mon_index].prev_offset );

					if(this ->position_monitor [mon_index].prev_offset!=0)
					{
						Play_GetSpeed(play_handle,&speed);

						XDEBUG_LOW_REPORT_1 ( 0u, "speed:%d", speed );

						if(speed<0)
						{
							if ((this ->position_monitor [mon_index].prev_offset > user_offset )&&
								(offset_in_seconds < user_offset ))
							{
								XDEBUG_LOW_REPORT_0 ( 0u, "boundary crossed in backward trick mode" );
								is_to_notify = XTRUE;
							}
						}
						else if(speed>0)
						{
							if ((this ->position_monitor [mon_index].prev_offset < user_offset )&&
								(offset_in_seconds > user_offset ))
							{
								XDEBUG_LOW_REPORT_0 ( 0u, "boundary crossed in forward trick mode" );

								is_to_notify = XTRUE;
							}
						}
					}

					this ->position_monitor [mon_index].prev_offset = offset_in_seconds;
				}
				else if(this ->position_monitor [mon_index].notify_type==XPVR_OFFSET_NOTIFICATION_TYPE_TIME_INTERVAL)
				{
					this ->position_monitor [mon_index].prev_offset ++;
					if((this ->position_monitor [mon_index].prev_offset%this ->position_monitor [mon_index].Offset)==0)
					{
						is_to_notify = XTRUE;
						this ->position_monitor [mon_index].prev_offset = 0;
					}
					XDEBUG_LOW_REPORT_3 (
						0u,
						"is_to_notify:%d prev_offset:%d offset:%d",
						is_to_notify,
						this ->position_monitor [mon_index].prev_offset,
						this ->position_monitor [mon_index].Offset );


				}
                else if(this->position_monitor[mon_index].notify_type == XPVR_OFFSET_NOTIFICATION_TYPE_NORMAL_SPEED_REPEAT)
                {
                    Play_GetSpeed(play_handle,&speed);
                    if(((offset_in_seconds >= user_offset) && (offset_in_seconds <= (user_offset+2))) && /* here 2 sec is allowed tolerance */
                       (1000 == speed) && (this->position_monitor[mon_index].IsNotified == XFALSE))
                    {
                        XDEBUG_LOW_REPORT_1 ( 0u, "current_offset and user_offset is same with normal speed, offset: %d", offset_in_seconds);

                        is_to_notify = XTRUE;

                        this->position_monitor[mon_index].IsNotified = XTRUE;
                    }
                    else if(((offset_in_seconds < user_offset) || (offset_in_seconds > (user_offset+2))) && /* here 2 sec is allowed tolerance */
                            (this->position_monitor[mon_index].IsNotified == XTRUE))
                    {
                        this->position_monitor[mon_index].IsNotified = XFALSE;
                    }
                }

				if ( is_to_notify )
				{
					XDEBUG_LOW_REPORT_2 (
						0u,
						"Notifying OFFSET_REACHED with param1:%d param2:%d",
						this ->position_monitor [mon_index].UserParam,
						offset );

#if 1
					XPVR_XCLIENT_NotifyEventByDestination(
							E_XPVR_NOTIFY_OFFSET_REACHED,
							xcon,
							(((this ->position_monitor [mon_index].UserParam<<16)&(0xFFFF0000))|(offset_in_seconds&0x0000FFFF)),
							XCLIENT_ILLEGAL_ID,
							&this ->dest );
#else
					XPVR_XCLIENT_NotifyEventByDestination(
							E_XPVR_NOTIFY_OFFSET_REACHED,
							xcon,
							(((offset_in_seconds<<16)&(0xFFFF0000))|(this ->position_monitor [mon_index].UserParam&0x0000FFFF)),
							XCLIENT_ILLEGAL_ID,
							&this ->dest );

#endif
							if(this ->position_monitor [mon_index].notify_type==XPVR_OFFSET_NOTIFYCATION_TYPE_ONCE)
				{
					XDEBUG_LOW_REPORT_1 (0u, "clearing monitoring index %d", mon_index );

					this ->position_monitor [mon_index].IsInUse = XFALSE;
					this ->position_monitor [mon_index].end_boundary = 0;
					this ->position_monitor [mon_index].IsNotified = XFALSE;
					this ->position_monitor [mon_index].Offset = 0;
					this ->position_monitor [mon_index].prev_offset = 0;
					this ->position_monitor [mon_index].notify_type=XPVR_OFFSET_NOTIFICATION_TYPE_INVALID;
					this ->position_monitor [mon_index].start_boundary = 0;
					this ->position_monitor [mon_index].UserParam = 0;
				}

				}


			}
		}
	}
		/* Unlock the play module data. */
	if (lock_stat == X_OK)
	{
        lock_stat = PlayUnlock ();
		if (stat == X_OK)
		{
			stat = lock_stat;
		}
	}

	XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	return stat;
}

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PUBFUNC XSTATUS Play_GetLicense(
				_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{
	XDEBUG_DEFINE_FUNC("Play_GetLicense")

	XSTATUS 			stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	PLAY_HANDLE			play_handle;
	PLAY_SESSION 		*this;
	XCATHANDLE 			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE 		prog_handle = XPROGHANDLE_ILLEGAL;

	XUCHAR		*license = NULL;
	XUCHAR		sub_license[MAX_DRM_SUB_LICENSE_LEN];
	XBIGDATA		licenseData;
    SUBLICENSE_ASSIGNMENT subLicenseAssignment;
	XDATA      sublicenseData;

    META_TIME play_position;

	if ( stat == X_OK )
	{
		stat = Play_FindByXcon(xcon, PLAY_HANDLE_ILLEGAL, &play_handle);
	}

	XDEBUG_LOW_REPORT_2 ( 0u, "play_handle:%d stat:%d", play_handle, stat );

	if (stat == X_OK)
	{
		lock_stat = PlayLock ();
		stat = lock_stat;
	}

	if (stat == X_OK)
	{
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}
	else
	{
		stat = XSTATUS_NO_MATCH;
	}

	if(stat==X_OK)
	{
		stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);
	}
	else
	{
		stat = XSTATUS_NO_MATCH;
	}

	XDEBUG_LOW_REPORT_2 ( 0u, "catalog handle:%d prog_handle:%d", cat_handle, prog_handle );

	if(stat == X_OK)
	{
		/*Fetch the License from License.dat from XTVFS*/
		if(NULL != (xconn_ext_info->INFO.drm_info.drm_license_blob))
		{
            license = xcalloc(sizeof(XUCHAR),MAX_DRM_LICENSE_LEN);
            if(license != NULL)
            {
            	licenseData.data = license;
				licenseData.length = MAX_DRM_LICENSE_LEN;
				stat = XPVR_GetLicenseData(cat_handle, prog_handle, licenseData.data, &licenseData.length);
				if(stat == X_OK)
				{
					XDEBUG_LOW_REPORT_2 ( 0u, "LICENSE_BLOB stat:%d len:%d", stat, licenseData.length );
					if(licenseData.length > MAX_DRM_LICENSE_LEN)
					{
						XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid LICENSE_BLOB length! rounded off to MAX" );
						licenseData.length = MAX_DRM_LICENSE_LEN;
					}
					memcpy(xconn_ext_info->INFO.drm_info.drm_license_blob,licenseData.data,licenseData.length);
					xconn_ext_info->INFO.drm_info.drm_license_blob_length = (XULONG)licenseData.length;
				}
				xcfree(license);
            }
			else
			{
				XDEBUG_LOW_REPORT_0 ( 0u, "error! xcalloc fails..." );
				return X_ERROR;
			}
		}
   		else
   		{
   			stat = XSTATUS_NULL_POINTER;
   		}

		/*Fetch the Sub license from MDI, if MDI fails then try to Fetch sublicense entry from Catalog**/
		if((NULL != (xconn_ext_info->INFO.drm_info.drm_sublicense_index)) && (stat == X_OK))
		{
			subLicenseAssignment.pData = sub_license;
            subLicenseAssignment.data_length= MAX_DRM_SUB_LICENSE_LEN;
                XI64SetLong(&play_position,0x00,this->initial_play_position);
            stat = MetaSrvGetSubLicenseByDir(this->full_path_name,play_position,&subLicenseAssignment);
            if(stat == X_OK)
            {
                if(subLicenseAssignment.data_length > MAX_DRM_SUB_LICENSE_LEN)
                {
                    XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid SUB_LICENSE_BLOB length! rounded off to MAX" );
                    subLicenseAssignment.data_length = MAX_DRM_SUB_LICENSE_LEN;
                }
                memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,subLicenseAssignment.pData,subLicenseAssignment.data_length);
                xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)subLicenseAssignment.data_length;
            }
			/*TO DO : In future we need to remove this part of code and
				Once MDI expose the APi to Set and Get both license and Sublicense in finalize*/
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
			stat = XSTATUS_NULL_POINTER;
		}
	}
	/* Unlock the play module data. */
	if (lock_stat == X_OK)
	{
		lock_stat = PlayUnlock ();
		if (stat == X_OK)
		{
			stat = lock_stat;
		}
	}

	XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	return stat;
}

PUBFUNC XSTATUS Play_SetLicense(_in_  XCONNECTION xcon,
                                _in_ DRM_LICENSE_INFO *drm_info)
{
    XDEBUG_DEFINE_FUNC("Play_SetLicense")

    XSTATUS             stat = X_OK;
  	XSTATUS	            lock_stat = X_ERROR;
    PLAY_HANDLE			play_handle;
    PLAY_SESSION        *this;
    XBIGDATA              ldata;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;

    stat = Play_FindByXcon(xcon, PLAY_HANDLE_ILLEGAL, &play_handle);

    if (stat == X_OK)
    {
        lock_stat = PlayLock ();
        stat = lock_stat;
    }

    if (stat == X_OK)
    {
        stat = PlayGetFromPlayHandle (play_handle, &this);
    }
    else
    {
    	stat = XSTATUS_NO_MATCH;
    }

    if(stat==X_OK)
    {
        stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);
    }
    else
    {
        stat = XSTATUS_NO_MATCH;
    }

    if((stat == X_OK) && (drm_info->drm_license_blob != NULL))
    {
        ldata.data = drm_info->drm_license_blob;
        ldata.length = drm_info->drm_license_blob_length;
        stat = XPVR_SetLicenseData(cat_handle, prog_handle, ldata.data, ldata.length);
        XDEBUG_LOW_REPORT_0 ( 0u, "Updating license info");
    }

	if((stat == X_OK) && (drm_info->drm_sublicense_index != NULL))
	{
		ldata.data = drm_info->drm_sublicense_index;
		ldata.length = drm_info->drm_sublicense_index_length;
		stat = XCATALOG_SetPropData(cat_handle, prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&ldata);
	}

    /* Unlock the play module data. */
    if (lock_stat == X_OK)
    {
        lock_stat = PlayUnlock ();
        if (stat == X_OK)
        {
        	stat = lock_stat;
        }
    }
    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
    return stat;
}


PRVFUNC XSTATUS PlayHandleDrmLicenseChanged ( _in_ E_PSC_EVENT event,
                                                _in_ PSC_EVENT_DATA *pEventData )
{
    XDEBUG_DEFINE_FUNC("PlayHandleDrmLicenseChanged")

    XSTATUS             stat = X_OK;
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
    XCONN_EXT_INFO      xconn_ext_info;
    RB_HANDLE           rbHandle;
    XUCHAR              idx = 0;
    PLAY_SESSION *this = NULL;

    /*  DRM license update notification send to all playsessions which has current running RB handle */

    stat= RbFindByProgId(pEventData->drm_license_data.prog_id, &rbHandle);

    XDEBUG_LOW_REPORT_4 ( 0u, "RbFindByProgId stat %d prog_id[%d] rb handle [%x] upper rb_handle[%x]",
        stat,pEventData->drm_license_data.prog_id,rbHandle,UPPER_16(rbHandle));

    if (X_OK == stat)
    {
         /* locate session according to rb handle */
         for (idx = 0; idx < PLAY_MAX_HANDLES_NUM; idx ++)
         {
             XDEBUG_LOW_REPORT_2( 0u, " [%d] in loop rb handle [%x]",idx, PlaySessions[idx].rb_handle);

             if(PlaySessions[idx].rb_handle != RB_HANDLE_ILLEGAL &&
                 (UPPER_16(PlaySessions[idx].rb_handle)== UPPER_16(rbHandle)))
             {
                 this = &PlaySessions[idx];
                 if(this != NULL)
                 {
                     XDEBUG_LOW_REPORT_2 ( 0u, " sending :XMW_SetXconnExtendedInfo [%d] rbHandle[%x]",idx,UPPER_16(rbHandle));
                     XMW_SetXconnExtendedInfo(this->xcon, DRM_LICENSE_EXT_INFO, &xconn_ext_info);
                 }
                 else
                 {
                     stat = XSTATUS_NO_MATCH;
                     XDEBUG_LOW_REPORT_0( 0u, "not updating the core about license change");
                 }
             }
         }
    }
#endif

    return stat;
}
#endif

/*Getting the content encryption type property for the catalog entries while playback*/
PUBFUNC XSTATUS Play_GetEncryptionType(_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{

    XDEBUG_DEFINE_FUNC("Play_GetEncryptionType")

        XSTATUS             stat = X_OK;
        XSTATUS             lock_stat = X_ERROR;
        PLAY_HANDLE         play_handle;
        PLAY_SESSION        *this;
        XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
        XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;

    XCONTENT_ENCRYPTION_TYPE encryption_type = XCONTENT_ENCRYPTION_TYPE_UNDEF;

    if ( stat == X_OK )
	{
		stat = Play_FindByXcon(xcon, PLAY_HANDLE_ILLEGAL, &play_handle);
	}

	XDEBUG_LOW_REPORT_3 ( 0u, "play_handle:%d stat:%d,xcon = %d", play_handle, stat,xcon );

	if (stat == X_OK)
	{
		lock_stat = PlayLock ();
		stat = lock_stat;
	}

	if (stat == X_OK)
	{
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}
	else
	{
		stat = XSTATUS_NO_MATCH;
	}

	if(stat==X_OK)
	{
		stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);
	}
	else
	{
		stat = XSTATUS_NO_MATCH;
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
        if (lock_stat == X_OK)
        {
            lock_stat = PlayUnlock ();
            if (stat == X_OK)
            {
                stat = lock_stat;
            }
        }

        XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

        return stat;
}
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
XSTATUS PLAY_GetBoundaryInfo (
                        _in_    PLAY_HANDLE			play_handle,
                        _out_   XBOOL               *p_is_boundary_playback,
                        _out_   XDURATION           *p_start_offset,
                        _out_   XDURATION           *p_end_offset )
{
    XDEBUG_DEFINE_FUNC("PLAY_GetBoundaryInfo")
    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    PLAY_SESSION        *this = XNULL;
	if (stat == X_OK)
	{
		lock_stat = PlayLock ();
		stat = lock_stat;
	}

    *p_is_boundary_playback = XFALSE;
    *p_start_offset = XDURATION_NULL;
    *p_end_offset = XDURATION_NULL;

	if (stat == X_OK)
	{
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}
	else
	{
		stat = XSTATUS_NO_MATCH;
	}

    if(this!=XNULL)
    {
        *p_is_boundary_playback = IS_PLAYBACK_OF_CONTENT_FROM_RB(this);
        if(*p_is_boundary_playback==XTRUE)
        {
            *p_start_offset = this->start_offset_in_ms;
            *p_end_offset = this->end_offset_in_ms;
        }
    }
     /* Unlock the play module data. */
    if (lock_stat == X_OK)
    {
        lock_stat = PlayUnlock ();
        if (stat == X_OK)
        {
            stat = lock_stat;
        }
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    return stat;
}
#endif


PUBFUNC XSTATUS Play_GetRemotePlaybackDetails(_in_  PLAY_HANDLE play_handle,
                                _out_ XPVR_REMOTE_PLAYBACK_DETAILS *remote_playback_detail)
{
    XDEBUG_DEFINE_FUNC("Play_GetRemotePlaybackDetails")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    PLAY_SESSION *this = XNULL;   /* playback session object */

    /* Lock the play module data. */
    if (stat == X_OK) {
        lock_stat = PlayLock ();
        stat = lock_stat;
    }

    /* Fetch the associated Play session object. */
    if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
    }

    if (remote_playback_detail != NULL){
        memcpy(remote_playback_detail, &this->remote_playback_detail, sizeof(XPVR_REMOTE_PLAYBACK_DETAILS));
    }
    else {
        stat = X_ERROR;
    }

    /* Unlock the Play module data. */
    if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

   return stat;
}
