/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: 			play.c
  Originated by  	: Amith       	On  : 2013-12-04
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
#include "rcm.h"
#include "tv_core.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"
#include "pplay.h"
#include "rb.h"
#include "live.h"
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
#include "meta_sublicense_index.h"
#endif

#define	MILLI_PER_SEC			1000

/*PLAY will be replace by  new module name*/

/******************************************************************************\
  \Definitions
\******************************************************************************/
/* Possible state machine inputs */
typedef enum E_PLAY_INP_ {
    E_PLAY_INP_NULL,            /* Unused */
    E_PLAY_INP_RUN,             /* Occurs when a request is issued to PANEL to start program PLAY */
    E_PLAY_INP_ABORT,     		/* Occurs when a request is issued to PANEL to stop PLAY */
	E_PLAY_INP_ERROR,     		/* Occurs when an error is received from PANEL or MW */
	E_PLAY_INP_RUNNING,         /* Occurs when PANEL or MW reports PLAY is running */
	E_PLAY_INP_STOPPED,         /* Occurs when PANEL or MW reports that PLAY stopped normally */
	E_PLAY_INP_RELEASED	        /* Occurs when PLAY PANEL & MW resources have been released */
} E_PLAY_INPUT;


/* State machine states */

/* PLAY states reflect the state and interaction of the PLAY module
 * with the underlying (software) machinery used to manage and PLAY the program. */

typedef enum E_PLAY_INT_ST_ {
	E_PLAY_INT_ST_NULL,			/* Idle. (Resources released) */
    E_PLAY_INT_ST_WAIT_RUN,		/* Play requested. (Waiting/Check for "Running" response) */
    E_PLAY_INT_ST_RUNNING,      /* Play is active and Running. */
    E_PLAY_INT_ST_WAIT_STOP,    /* Stop of Play requested. (Waiting/Check for "Stopped" response) */
    E_PLAY_INT_ST_WAIT_RELEASE	/* Release of Xconnection requested. (Waiting/Check for Release) */
} E_PLAY_INT_STATES;

/* maximum length of the string describing a state */
#define MAX_STATE_STRING_LEN 30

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


typedef XULONG PPLAY_SESSION_ID;

typedef struct _PPLAYER_POSITION_MONITOR
{
    XBOOL                   IsInUse;
    XPVR_OFFSET_NOTIFY_TYPE notify_type;
    XULONG                  prev_offset;
    XULONG                  Offset;
    XUSHORT                 UserParam;
} PPLAYER_POSITION_MONITOR;

#define MAX_NO_OF_POSITION_MONITORING_CLIENTS	2

/* structure stored per playback */
typedef struct PPLAY_SESSION_ {
	PPLAY_SESSION_ID		session_id;						/* id of the current playback session */
	XPROGRAM_ID 	prog_id;
	XLOCATOR		src;							/* Source  Locator*/
	XLOCATOR		dest;							/* playback destination */
	XCONNECTION 	xcon; 							/* Xconnection on which the program is playing */
	XRECORD_REASON	last_xcon_reason;   			/* Status: reason for (last) stop/error/warning. */
	XRECORD_REASON	last_interruption_reason;		/* last reason code for the sent interruption message */
	XRECORD_REASON	last_msg_interruption_reason;	/* last reason code received in part 1 of the interruption message */
	XUCHAR			file_name [PSC_MAX_FILE_NAME]; 	/* playback file name (needed mostly for the split scenario */
    XUCHAR      full_path_name [XFILE_FULL_PATH_NAME_MAX_LEN]; /* playback full path name (including drive letter) */
	PLAYER_STOP_MODE 		stop_mode;						/* Selection: stop mode (freeze/black/default) */
	XBOOL			has_been_stopped; 				/* Flag: whether the playback is requested to stop. */
	/* State machine */
	XLONG			player_unique_id;
	PLED_MODE		led_mode;						/* Selection: how to (if to) display LEDs for this playback. */
	XBOOL			is_preview;						/* Flag: whether the playback is a preview or not */
#ifdef XTVSER_FEATURE_DRM_ABR_VOD
		XULONG			offer_id;						/* Offer ID to obtain offer specific DRM delivery information for the content instance*/
		XUCHAR			content_id[MAX_CONTENT_ID_LEN]; /* unique content identifier for play back*/
		XUCHAR			content_id_len; 				/* length of the content id not more than 64 bytes */
		XUSHORT 		drm_flags;						/* Encryption scheme CA,DRM,..	*/
		PLAY_HFECM_TYPE   hfcem;						/* future ecm, verifier use to decrypt*/
	//	PLAY_PBAG_KEY_FILE_URI key_file_uri;			/* may be used in future */
		PLAY_PHYSICAL_CONTENT_ID physical_content_id;	/* Actual path of content id*/
		XULONG				delivery_type;
#endif
    XLONG               initial_play_position;      /* Initial playback position from where the playback should start */
	XHANDLE       	fsm;               				/* Handle of the state machine that manages playback */
	XUSHORT         conEntry;
	 XPVR_DRIVE_HANDLE drive_handle;
	XULONG stop_reason;
	XLONG speed;
	PLAYER_OFFSET origin;
	XLONG position_in_ms;
	XBOOL 			is_mrdvr;						/* whether it is mrdvr playback*/
	XBOOL			is_abrVod;
	XBOOL			is_rbplayback;					/* Whether the playback is started to play RB*/
	XPVR_RB_HANDLE	pvr_rb_handle;
	PPLAYER_POSITION_MONITOR    position_monitor[MAX_NO_OF_POSITION_MONITORING_CLIENTS];   /* Play Position monitor and notify if any trigger set */
} PPLAY_SESSION;

/* Illegal session identifier */
#define PPLAY_SESSION_ID_ILLEGAL 0

/* Message TYPEs sent to transfer Sessions (as of writing, there is only one: FSM Input) */

static PLAYER_PLUGIN_PARAMS function_table;


/* Message TYPEs sent to Playback Sessions (as of writing, there is only one: FSM Input) */
typedef enum E_PLAY_MSG_TYPE_ {
	E_PPLAY_MSG_TYPE_FSM = E_PSC_NOTIFY_INTERNAL_PPLAY_MODULE_RANGE_START   /* message containing FSM input */
} E_PPLAY_MSG_TYPE;


/* Parts of a message sent to the PLAY Module */
#define PLAY_MSG_TYPE XTYPE           /* The TYPE of message being sent to the PLAY session */
#define PLAY_MSG_SESSION_ID info.l[1] /* The ID of the PLAY session to receive the message */
#define PLAY_MSG_FSM_INPUT info.s[1]  /* The input to be sent to the the PLAY session's FSM */

/***********************************************************/
/* Definitions for Debug printouts */
/* File name */
XDEBUG_DEFINE_FILE("PPLAY", PVR)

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

/*----------------------------------------------------*/
/*  State transition functions */
/*----------------------------------------------------*/
PRVFUNC void PPlayWaitRunState(_in_out_ PPLAY_SESSION *this);
PRVFUNC void PPlayRunningState(_in_out_ PPLAY_SESSION *this);
PRVFUNC void PlayWaitStopState(_in_out_ PPLAY_SESSION *this);
PRVFUNC void PlayWaitReleaseState(_in_out_ PPLAY_SESSION *this);
PRVFUNC void PlayHandleEnded(_in_out_ PPLAY_SESSION *this);

/*----------------------------------------------------*/
/*             Session management functions           */
/*----------------------------------------------------*/
PRVFUNC XSTATUS PlayIsExistAnotherXcon(_in_ PPLAY_SESSION *this,
											_in_ XBOOL is_check_stopped,
											_out_ XBOOL *pIs_another_xcon );
PRVFUNC XSTATUS PlaySendNotify(	_in_ PPLAY_SESSION *this,
										_in_ E_PSC_EVENT psc_event,
										_in_ XBOOL is_another_on_xcon);
PRVFUNC XSTATUS PlayGetPlayHandle( _in_ PPLAY_SESSION * this,
										_out_ PPLAY_HANDLE *pplay_handle);
PRVFUNC XSTATUS PlayHandleXconnChanged(_in_ E_PSC_EVENT event,
									   _in_ PSC_EVENT_DATA *pEventData);

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PRVFUNC XSTATUS PlayHandleDrmLicenseChanged	( _in_ E_PSC_EVENT event,
												  _in_ PSC_EVENT_DATA *pEventData );
#endif

PRVFUNC XSTATUS PlayFindThisBySessionId(_in_  PPLAY_SESSION_ID session_id,
										_out_ PPLAY_SESSION **ppplay_session);
PRVFUNC XSTATUS PlaySendMessage(_in_  XMSG *pMsg);

PRVFUNC XSTATUS PlayGetFSMState(_in_ PPLAY_SESSION * this,
									 _out_ E_PLAY_INT_STATES *pInternal_play_state);
PRVFUNC XSTATUS PlayHandleFSMInput(_in_ PPLAY_SESSION * this,
									 _in_ E_PLAY_INPUT fsm_input, _in_ XBOOL is_async);
PRVFUNC XSTATUS PlayGetFromPlayHandle( _in_ PPLAY_HANDLE play_handle,
									   _out_ PPLAY_SESSION **pplay_session);
PRVFUNC XSTATUS PlayUnlock(void);
PRVFUNC XSTATUS PlayLock(void);
PRVFUNC XSTATUS PlayFree(_in_ PPLAY_SESSION * this);

PRVFUNC XSTATUS PPlayInitializeEntry( _in_ PPLAY_SESSION *this);
PRVFUNC XSTATUS PlayHandleSpeedChanged(_in_ PPLAY_SESSION *xcon_play_session, _in_ XCONNECTION xcon,_in_ XLONG speed);

PRVFUNC XSTATUS PlayStartNewPlayback(_in_ PPLAY_SESSION *this);

PRVFUNC XSTATUS PPlayAllocateNew(_in_ XPROGRAM_ID prog_id,_in_ XBOOL is_mrdvr,
								_in_ XLOCATOR *pSrc,
								_in_ XLOCATOR *pDest,
								_out_ PPLAY_SESSION **ppNew_play_session,
								_out_ XBOOL *pIs_new);
PRVFUNC XSTATUS PlayGetCatalogHandle(_out_ XCATHANDLE *pCat_handle);
PRVFUNC XSTATUS PlayIsPrimary(_in_ PPLAY_SESSION *this, _out_ XBOOL *pIs_primary);

PRVFUNC XSTATUS PlayGetPlayState(PPLAY_SESSION *this, _out_ PLAY_STATE *pPlay_state);
PRVFUNC XSTATUS PlayGetStateStr(_in_ PLAY_STATE  play_state, _out_ char *state_str);
PRVFUNC XSTATUS PlayPrepareToStop(_in_ PPLAY_SESSION *this);
PRVFUNC XSTATUS PlayStartPlaying(_in_ PPLAY_SESSION *this);
PRVFUNC STATUS PlayConvertXstatusToPstatus(XSTATUS Xstat);

PRVFUNC void setMsgFsmInput(XMSG *pMsg, E_PLAY_INPUT fsm_input) ;
PRVFUNC E_PLAY_INPUT getMsgFsmInput(XMSG *pMsg);
PRVFUNC void setMsgSessionId(XMSG *pMsg, PPLAY_SESSION_ID session_id) ;
PRVFUNC PPLAY_SESSION_ID getMsgSessionId(XMSG *pMsg);
PRVFUNC void setMsgType(XMSG *pMsg, E_PPLAY_MSG_TYPE type) ;
PRVFUNC E_PPLAY_MSG_TYPE getMsgType(XMSG *pMsg);
PRVFUNC XSTATUS PlayGetIndexFromHandle(_in_ PPLAY_HANDLE play_handle,
									   _out_ int *pIndex);
PRVFUNC XBOOL PlayEventIsPlayable(XCATHANDLE cat_handle, XPROGHANDLE prog_handle);
PRVFUNC XSTATUS PlayAssignXconnid (_in_ PPLAY_SESSION *this, _out_ XCONNID *pXconnid);

PRVFUNC	XSTATUS PlayGetProgramHandles(_in_  PPLAY_SESSION *this,
									  _out_ XCATHANDLE  *pCat_handle,
									  _out_ XPROGHANDLE *pProg_handle);

PRVFUNC XSTATUS PlayGetPosition(_in_ PPLAY_SESSION *this, _out_ XDURATION  *pPosition_in_ms);


#ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
PRVFUNC XSTATUS PPlay_NotifyTimeOffsetGetParam (
                            _in_    XCONNECTION xcon,
                            _in_    XDURATION   offset,
                            _out_   XULONG      *pMsg_param );
#endif	/* XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT */


/*----------------------------------------------------------------------------*/

/******************************************************************************\
  \Variables
\******************************************************************************/
static FSM_ENTRY playEntries[] = {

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
        (FSM_ACTION)PPlayWaitRunState ),  	/* action */

    E(  E_PLAY_INT_ST_WAIT_RUN,   			/* state */
        E_PLAY_INP_RUNNING,   				/* input */
        E_PLAY_INT_ST_RUNNING,				/* new state */
        (FSM_ACTION)PPlayRunningState ), 	/* action */

	E(	E_PLAY_INT_ST_WAIT_RUN,				/* state */
        E_PLAY_INP_STOPPED,   				/* input */
        E_PLAY_INT_ST_WAIT_RELEASE,         /* new state */
		(FSM_ACTION)PlayWaitReleaseState), 	/* action */

    E(  E_PLAY_INT_ST_WAIT_STOP,        	/* state */
        E_PLAY_INP_STOPPED,   				/* input */
        E_PLAY_INT_ST_WAIT_RELEASE,         /* new state */
		(FSM_ACTION)PlayWaitReleaseState), 	/* action */

    E(  E_PLAY_INT_ST_WAIT_RELEASE,        	/* state */
        E_PLAY_INP_RELEASED,   				/* input */
        E_PLAY_INT_ST_NULL,          		/* new state */
		(FSM_ACTION)PlayHandleEnded),		/* action */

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
static PPLAY_SESSION playSessions[PPLAY_MAX_HANDLES_NUM];

/* Number of "living" Play sessions */
static XUSHORT play_num_sessions_in_use=0;

/* Running counter for allocating session ids */
static XULONG play_next_session_id = 0;

/* Cleanup Process: Playback disable */
static XBOOL IsPlaybackDisabled = XFALSE;


/* Primary playback destination locator */
static XLOCATOR play_primary_dest;


/* Message status counters. */
static	XULONG		play_sent_int_msg =0;      /* Count of internal messages sent */
static  XULONG		play_received_int_msg=0;  /* Count of internal messages received */
static  XULONG		play_delivered_int_msg=0; /* Count of internal messages delivered */


static 	XBOOL	isPlay_in_Livemode_initialised = XFALSE; /*introduced during MRDVR playback. */
static 	XBOOL	isPlay_in_PVRmode_initialised = XFALSE; /*introduced during MRDVR playback. */
XDEVMAN_USER_HANDLE play_phDeviceUser;






/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS PPlay_Init(_in_ XSYSTEM_MODE_BITMASK mode)
{
	XDEBUG_DEFINE_FUNC("PPlay_Init")

    XSTATUS	stat = X_OK;
    int	i = 0;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	FSM_INIT	init; /* FSM initialization structure */


	/*For MRDVR , Dvrlite boxes , Play module will be initialised in LIVE mode .Now , if the dvrlite box enters
	  FULL PVR mode we should not be re-initialising stuffs which are already initialsed.Hence the check*/

	if(isPlay_in_Livemode_initialised == XFALSE){

		XDEBUG_LOW_REPORT_0(0u,"FIRST PPlay_Init IN LIVE MODE ");

		/* Initialize the entire PlaySessions list to null values. */
		memset(playSessions, 0, sizeof(PPLAY_SESSION) * PPLAY_MAX_HANDLES_NUM);

		/* Set the common parts of the FSM Initialization for all Play Sessions. */
		memset( &init, 0, sizeof(FSM_INIT));

		init.num_entries  = XELEMENTS(playEntries);
		init.entries      = playEntries;
		init.data		  = (void *)(&(playSessions[i]));
		strcpy((char *)init.name, "");

		/* For each potential Play Session create   */
		/* an associated finite state machine.     */

		for (i = 0; i < PPLAY_MAX_HANDLES_NUM; i++) {
			init.data	= (void *)(&playSessions[i]);
			playSessions[i].fsm = FSM_Init(&init);
			playSessions[i].session_id 	= PPLAY_SESSION_ID_ILLEGAL;   /* Initially unused */
			playSessions[i].drive_handle = XPVR_DRIVE_HANDLE_ILLEGAL;
		}

		play_num_sessions_in_use = 0;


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

		function_table.fp_player_start = PPlay_Start;
		function_table.fp_player_stop = PPlay_Stop;
		function_table.fp_player_setspeed = PPlay_SetSpeed;
		function_table.fp_player_setposition = PPlay_SetPosition;
		function_table.fp_player_setconfig	= PPlay_SetConfig;
		function_table.fp_player_getspeed	= PPlay_GetSpeed;
		function_table.fp_player_getposition = PPlay_GetPosition;
		function_table.fp_player_getconfig	 =	PPlay_GetConfig;
#ifdef ENABLE_RCE_SUPPORT
        function_table.fp_player_execute_cmd = PPLAY_ExecuteCmd;
#else
        function_table.fp_player_execute_cmd = NULL;
#endif /* ENABLE_RCE_SUPPORT */
		stat = PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_HDDPLAY,&function_table);
		//printf("\n amith PLAYER_RegisterPlugin return status %d \n",stat);
		play_sent_int_msg	 = 0;
		play_received_int_msg  = 0;
		play_delivered_int_msg = 0;

		if(stat == X_OK)
			isPlay_in_Livemode_initialised = XTRUE;


	}
	else
	{

		XDEBUG_ERROR_0(0u,"play module is already initialized");
		stat = X_OK;

	}

	if(mode == SYSTEM_MODE_FULL_PVR){
		XDEVMAN_AddDevicesUser((XCHAR *)"PVR_PLAY", E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL, &play_phDeviceUser);
		isPlay_in_PVRmode_initialised = XTRUE;
		XDEBUG_LOW_REPORT_1(0u,"Added user PVR_PLAY to XDEVMAN, play_phDeviceUser=%d",play_phDeviceUser);
	}
	return stat;
 }


/*===========================================================================*/
PUBFUNC XSTATUS PPlay_Term(_in_ XBOOL term_fsm) {
	/* This Function must not be called by PSC itself */
	XDEBUG_DEFINE_FUNC("Play_Term")

	PPLAY_HANDLE   playHandles[PPLAY_MAX_HANDLES_NUM];
	unsigned long	ticksPerTenthSec;
	XBOOL           PendingStop = XTRUE;
	XSTATUS			stat 		= X_OK;
	XULONG          num = 0;
	XUSHORT         i = 0;



		ticksPerTenthSec = X_NDS_OS_Time_Tick_Per_Sec() / 10;

		/* Issue stop orders for all Plays, and wait until all have stopped. */
		while (PendingStop == XTRUE) {
			PendingStop = XFALSE;
			stat = PPlay_GetHandles(PPLAY_MAX_HANDLES_NUM, playHandles, &num);
			if (stat == X_OK) {
				PendingStop = (num > 0) ? XTRUE : XFALSE;

				for (i = 0 ; i < num ; i++) {
					stat = Play_StopInternal(playHandles[i]);
					/* Ignore Play_Stop status */
					stat = X_OK;
				}
			}


			X_NDS_OS_Time_Delay(ticksPerTenthSec);
		}
		if (term_fsm == XTRUE)
		{
			 /* Clear finite state machines for all Play sessions. */
		 	for( i = 0; i < PPLAY_MAX_HANDLES_NUM; i++ )
		 	{
			  	if( 0 != playSessions[ i ].fsm ) {
				  FSM_Term( playSessions[ i ].fsm );
				  playSessions[ i ].fsm = 0;
			  	}
		  	}
		 }


		if(stat == X_OK)
			stat = PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_HDDPLAY);

		if(stat == X_OK)
			isPlay_in_Livemode_initialised = XFALSE;

		if(isPlay_in_PVRmode_initialised == XTRUE)/*only if play is in pvr mode ,remove from xdevman*/
		{
			XDEVMAN_RemoveDevicesUser(play_phDeviceUser, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
			isPlay_in_PVRmode_initialised = XFALSE;
		}



	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS PPlay_DebugDisplay(void)
{
	XDEBUG_DEFINE_FUNC("PPlay_DebugDisplay")

		XSTATUS	stat = X_OK;

#ifdef PSC_DEBUG_ON

	XSTATUS	lock_stat = X_ERROR;
	PPLAY_HANDLE play_handle = PPLAY_HANDLE_ILLEGAL;				/* current entry's handle */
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
	for (i=0; i<PPLAY_MAX_HANDLES_NUM; i++) {
		if (playSessions[i].session_id != PPLAY_SESSION_ID_ILLEGAL) {
			count++;
			stat = PlayGetPlayHandle (&(playSessions[i]), &play_handle);

			/* Obtain the external state and convert it to string. */
			if (stat == X_OK) {
				stat = PlayGetPlayState (&(playSessions[i]), &play_state);
			}

			if (stat == X_OK) {
				stat = PlayGetStateStr (play_state, state_str);
			}

			/* Convert the item's destination to a string. */
			if (stat == X_OK) {
				stat = TYPE2STR_Xlocator (&(playSessions[i].dest), dest_str);
			}

			if (stat == X_OK) {
				stat = PPlay_GetFileName (play_handle, file_name);
			}

			/* Print the session information. */
			XDEBUG_LOW_REPORT_7
				(0u, "%d] play_handle:0x%x, session: %lu,"
				 "xcon: %d, state: %s, dest: %s, file name: %s\n",
				 i, play_handle,	playSessions[i].session_id,playSessions[i].xcon,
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
PUBFUNC XSTATUS PPlay_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
{
	XDEBUG_DEFINE_FUNC("PPlay_Notify")

		XSTATUS	stat = X_OK;
	XSTATUS	lock_stat = X_ERROR;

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


PUBFUNC XSTATUS PPlay_ReceiveMsg (_in_  XMSG *msg)
{
	XDEBUG_DEFINE_FUNC("PPlay_ReceiveMsg")

  	XSTATUS	stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
  	PPLAY_SESSION *this = XNULL; /* Play session to receive the message */

	/* lock the play module data */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		play_received_int_msg++;  /* Count the internal message as received. */
	}

	//printf ( "\nMY_DEBUG %s %d > stat:%d\n", __FUNCTION__, __LINE__,stat );

	/* Locate the message target. */
	if (stat == X_OK) {
        stat = PlayFindThisBySessionId (getMsgSessionId(msg), &this);
	}
	//printf ( "\nMY_DEBUG %s %d > stat:%d getMsgType(msg):%d\n", __FUNCTION__, __LINE__,stat, getMsgType(msg) );
	/* Dispatch the message to the appropriate handler. */
	if (stat == X_OK) {
  		switch (getMsgType(msg)) {
			case E_PPLAY_MSG_TYPE_FSM:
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



/*----------------------------------------------------------------------------*\
  Begin External functions -called by Unified player
\*----------------------------------------------------------------------------*/



/*===========================================================================*/
PUBFUNC STATUS PPlay_Start(PLUGIN_SESSION_START_PARAM *st_param, PLAYER_SESSION_HANDLE *phandlePlugin )
{
	XDEBUG_DEFINE_FUNC("PPlay_Start")

		XSTATUS				stat = X_OK;
	XSTATUS				lock_stat = X_ERROR;
	PPLAY_SESSION *		pplaySession = XNULL;	/* the play session object */
	XBOOL				is_new = XFALSE; /* whether this is a new playback or not */
	XBOOL				isPVREnabled = XTRUE;
	XPVR_ENABLED_INFO	enabledInfo;		/* which PVR activity is enabled/disabled */
	XPROGRAM_ID 	prog_id = XPROGRAM_ID_ILLEGAL;
	XLOCATOR 		pDest;
	XLOCATOR		pSrc;
	/* Milestone information */
	CU_CONTENT_SOURCE	source = CU_CONTENT_SOURCE_INVALID;
	XBOOL is_mrdvr = XFALSE;
	XBOOL is_abrvod = XFALSE;
	XBOOL is_rbplayback = XFALSE;
	XLOCATOR_EVENT		srcLocator;
	XLOCATOR			dest;
	RB_HANDLE			rbHandle = RB_HANDLE_ILLEGAL;
#ifdef XDEBUG_MILESTONES
	XCONNECTION		 xconn;
#endif

#if defined(XDEBUG_FLD_COMPILE_LEVEL) || defined(XDEBUG_MILESTONES)
	XLONG			 speed;
	PLAYER_OFFSET origin;
	XDURATION		 position_in_ms;
#endif
	PBAG_HANDLE		pbag_handle = PBAG_HANDLE_ILLEGAL;
	XSTATUS 		pbag_stat = X_OK;
	XLOCATOR		temp_locator1;
	LIVE_HANDLE 	live_handle;


	*phandlePlugin = (PLAYER_SESSION_HANDLE)PPLAY_HANDLE_ILLEGAL;

	XDEBUG_LOW_REPORT_0 (0u, "started" );

	/* lock the play module data */
	if (stat == X_OK) {
		lock_stat = PlayLock ();
		stat = lock_stat;
	}

	if (stat == X_OK)
		stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);

	if ((stat == X_OK) && (isPVREnabled == XFALSE) &&
		(enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL ||
		 enabledInfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY))
	{
		stat = XSTATUS_PVR_NOT_ENABLED;
	}

	if ( (stat==X_OK)&&(st_param->start_param.hddplay.rb_handle != XPVR_RB_HANDLE_ILLEGAL ))
	{
		is_rbplayback = XTRUE;

		if (stat == X_OK)
		{
			stat = RB_GetHandleByPvrRbHandle(\
										(XPVR_RB_HANDLE)st_param->start_param.hddplay.rb_handle,
										&rbHandle);
		}

		XDEBUG_LOW_REPORT_3 (0u, "pvr_rb_handle:%d rb_handle:%d stat:%d", st_param->start_param.hddplay.rb_handle, 	rbHandle, stat );

		if(stat==X_OK)
		{
			RB_GetProgram(rbHandle, &prog_id);
		}

		XDEBUG_LOW_REPORT_2 (0u, "prog_id:%d stat:%d", prog_id, stat );
	}
	else if(stat == X_OK)
	{
		XDEBUG_LOW_REPORT_0 (0u, "playback is requested for some HDD recorded content" );

		stat = CU_GetContentSource(st_param->content_id,&source);

		if(stat == X_OK)
		{
			if(source == CU_CONTENT_SOURCE_MRDVR)
			{
				strncpy((char *)pSrc.type.file.file_name,(char *)st_param->start_param.hddplay.content_url,MAX_EVENT_FILE_NAME);
				pSrc.type.file.tag = XLOCATOR_TYPE_FILE;
				is_mrdvr = XTRUE;
			}
			if(source == CU_CONTENT_SOURCE_PPS)
			{
				strncpy((char *)pSrc.type.ip_program.data.uri,(char *)st_param->start_param.hddplay.content_url,MAX_URI_LEN);
				pSrc.type.ip_program.tag = XLOCATOR_TYPE_IP_PROGRAM_URI;
				is_abrvod = XTRUE;
			}
			else
			{
				/*interaction with content util to get the Prog ram id form the the Sorce locator and for the destination using cntext locator*/
				stat = CU_GetContentReference(st_param->content_id,CU_GET_REF_TYPE_PROGRAM_ID,&prog_id,sizeof(prog_id));
				if(stat!= X_OK)
				{
					stat =PPLAY_ERR_PARAM_ERROR;
				}
			}

		}
	}
	if(stat == X_OK)
		stat = XMW_LOCATOR_MakeContext(st_param->context_id,&pDest);

	/* Allocate a new playback (or return existing playback session). */
	if ((stat == X_OK)&&((is_abrvod == XTRUE)||(is_mrdvr == XTRUE)))
	{
		stat = PPlayAllocateNew (XPROGRAM_ID_ILLEGAL,XTRUE,NULL,&pDest,&pplaySession,&is_new);
	}
	else if(stat == X_OK)
	{
		stat = PPlayAllocateNew (prog_id,XFALSE,&pSrc,&pDest,&pplaySession,&is_new);
	}

	XDEBUG_LOW_REPORT_3 (0u, "prog_id:%d stat:%d is_new:%d", prog_id, stat, is_new );

	if(stat==X_OK)
	{
		/*
		 * Create live job if it is an RB playback
         * NOTE: Temporary code which will be removed once RB handling is moved to live plug-in
		 */
		if ( is_rbplayback == XTRUE )
		{
			pplaySession->pvr_rb_handle = rbHandle;

			/* search for the RB object */
			if (stat == X_OK)
			{
				stat = RB_GetSource(rbHandle, &srcLocator);
			}

			/* Get the destination */
			if (stat == X_OK)
			{
				stat = RB_GetDestination(rbHandle, &dest);
			}

			XDEBUG_LOW_REPORT_1 (0u, "stat:%d creating live param bag", stat );
			if(stat == X_OK)
			{
				pbag_stat = Live_Pbag_CreateFullPbag( \
											&pbag_handle,
											F_XPVR_LIVE_TUNER_ALLOCATE,
											F_XPVR_LIVE_STRATEGY_MONITOR,
											E_JOB_PRIORITY_LIVE_VIEWING,
											E_JOB_PRIORITY_LIVE_VIEWING,
											0,
											XSTOP_MODE_DEFAULT,
											XPVR_IP_LIVE_SPEED_ILLEGAL,
											XPVR_IP_LIVE_ORIGIN_ILLEGAL,
											XPVR_IP_LIVE_OFFSET_ILLEGAL,
											0);
			}

			XDEBUG_LOW_REPORT_1 (0u, "param_pag creation returns :%d", pbag_stat );


			if((stat==X_OK)&&(pbag_stat==X_OK))
			{
				if( X_OK == pbag_stat )
				{
					stat = LIVE_Start( \
								XMW_LOCATOR_MakeFromLocatorEvent( &srcLocator, &temp_locator1),
								(XLOCATOR*)&dest,
								pbag_handle,
								&live_handle );
				}
			}

            if ( X_OK == pbag_stat )
            {
                pbag_stat = Live_Pbag_Destroy( pbag_handle );
            }

			XDEBUG_LOW_REPORT_2 (0u, "After live start pbag_stat:%d stat:%d", pbag_stat, stat );

		}
	}

	XDEBUG_LOW_REPORT_2 (0u, "stat:%d is_new:%d", stat, is_new );

	/* If this is a new playback configure and start it. */
	if ((stat == X_OK) && (is_new == XTRUE)) {

		if (stat == X_OK)
		{
			 pplaySession->is_mrdvr = is_mrdvr;
			 pplaySession->is_abrVod = is_abrvod;
			 pplaySession->is_rbplayback = is_rbplayback;
			 pplaySession->player_unique_id = st_param->unique_id;
			 pplaySession->is_preview = st_param->start_param.hddplay.is_preview;
			 pplaySession->led_mode = st_param->start_param.hddplay.led_mode;
			 pplaySession->speed  =	st_param->start_param.hddplay.speed;
			 pplaySession->origin = st_param->start_param.hddplay.offset;
			 pplaySession->position_in_ms = st_param->start_param.hddplay.position_in_ms;
#ifdef XTVSER_FEATURE_DRM_ABR_VOD
			pplaySession->offer_id		= st_param->start_param.hddplay.offer_id;
			pplaySession->drm_flags		= st_param->start_param.hddplay.drmFlags;
			pplaySession->delivery_type	= st_param->start_param.hddplay.delivery_type;
			pplaySession->content_id_len = strlen((char *)st_param->content_id);
			strncpy((char *)pplaySession->content_id,(char *)st_param->content_id,(pplaySession->content_id_len+1));
            if (NULL != (st_param->start_param.hddplay.phfecm))
            {
                pplaySession->hfcem.length = (st_param->start_param.hddplay.phfecm)->length;
                memcpy((pplaySession->hfcem.data),(st_param->start_param.hddplay.phfecm)->data,
                    ((pplaySession->hfcem.length)));
            }
            if (NULL != (st_param->start_param.hddplay.physicalContentID))
            {
                pplaySession->physical_content_id.length = (st_param->start_param.hddplay.physicalContentID)->length;
                memcpy((pplaySession->physical_content_id.physical_content_identifier),(st_param->start_param.hddplay.physicalContentID)->data,
                    ((pplaySession->hfcem.length)));
            }
#endif
	/* Set properties, setup/start xconnection & state machine function. */
			stat = PlayStartPlaying (pplaySession);

			XDEBUG_LOW_REPORT_1 (0u, "PlayStartPlaying returns %d", stat );

			if (stat == X_OK) {
				/*  Return the play handle .*/
				stat = PlayGetPlayHandle (pplaySession, (PPLAY_HANDLE*)phandlePlugin);
				XDEBUG_LOW_REPORT_2 (0u, "phandlePlugin %d stat:%d", *phandlePlugin, stat );
				if((pplaySession->is_rbplayback) && (pplaySession->pvr_rb_handle != RB_HANDLE_ILLEGAL ))
				{
				#if defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT)
					stat = RbSetPlayParams(pplaySession->pvr_rb_handle, pplaySession->xcon, *phandlePlugin);
					stat = RbSetViewingFileName(pplaySession->pvr_rb_handle, pplaySession->file_name);
				#else
					stat = RbSetPlayXcon(pplaySession->pvr_rb_handle, pplaySession->xcon);
                                        stat = RbSetPlayFileName(pplaySession->pvr_rb_handle, pplaySession->file_name);
				#endif /* #if defined(XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT) || defined(XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT) */
				}
			} else {	/* Error during Start Play. */

				/* Release the xconnection if the start failed. */
				if (pplaySession -> xcon != XCONNECTION_INVALID) {
					PANEL_Stop (pplaySession -> xcon, pplaySession -> stop_mode);
					PANEL_AllowRelease (pplaySession -> xcon);
				}
			}
		}

		/* If the play start failed... */
		if (stat != X_OK) {
			/* Release the play session. */
			PlayFree (pplaySession);
		}

	} else {
		/* If playback already exists return an error. */
		if (stat == X_OK) {
			stat = PPLAY_ERR_ALREADY_PLAYING;
		}
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
		lock_stat = PlayUnlock ();
	}

	XDEBUG_LOW_REPORT_2(0u,"started playing  play handle:0x%x, stat:%d \n", *phandlePlugin, stat);


	return PlayConvertXstatusToPstatus(stat);
 }



PUBFUNC STATUS PPlay_Stop( PLAYER_SESSION_HANDLE pHandle,PLAYER_STOP_MODE stop_mode, ULONG stop_reason )
{
    XDEBUG_DEFINE_FUNC("PPlay_Stop")

        XSTATUS stat = X_OK;
        XSTATUS lock_stat = X_ERROR;
        PPLAY_SESSION        *this = XNULL;   /* transfer session object */

        /* Lock the transfer module data. */
        if (stat == X_OK) {
            lock_stat = PlayLock();
            stat = lock_stat;
        }

        /* Fetch the associated transfer session object. */
        if (stat == X_OK) {
            stat = PlayGetFromPlayHandle ((PPLAY_HANDLE)pHandle, &this);
        }
            if(stat == X_OK){
            this->stop_reason = stop_reason;
            this->stop_mode = stop_mode;
        }

        /* Set the reason as "requested". */
        if ((stat==X_OK) && (PVR_IsReasonOK (this->last_xcon_reason) == XTRUE)) {
            this ->last_xcon_reason = E_REC_ERR_REASON_REQUESTED;
        }
        /* Check for another transfer on the same xconnection, even one that has stopped. */


        /* Send an internal message to initiate the stop process. */
        if (stat == X_OK) {

                /* Issue the ABORT message synchronously. */
                stat = PlayHandleFSMInput(this, E_PLAY_INP_ABORT, XTRUE);
        }

        /* Unlock the transfer module data. */
        if (lock_stat == X_OK) {
            lock_stat =PlayUnlock();
            if (stat == X_OK) {
                stat = lock_stat;
            }
        }

        if (stat == X_OK) {
            XDEBUG_MILESTONE_3( 0u,
                "stopped transfering xcon:%d,  handle:0x%x, stat:%d \n",
                 this->xcon, (PPLAY_HANDLE)pHandle, stat);
        }

        XDEBUG_HIGH_REPORT_2(0u,"stopped ,  handle:0x%x, stat:%d \n",(PPLAY_HANDLE)pHandle, stat);

        return  PlayConvertXstatusToPstatus(stat);

}
PUBFUNC STATUS PPlay_SetSpeed(_in_  PLAYER_SESSION_HANDLE pHandle,
			  	_in_  XLONG  speed)
{
	XDEBUG_DEFINE_FUNC("PPlay_SetSpeed")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;   /* playback session object */

	/* internal state - (whether playback running) */
	E_PLAY_INT_STATES internal_play_state = E_PLAY_INT_ST_NULL;

	XDEBUG_LOW_REPORT_2 (0u, "pHandle: %d speed:%d", pHandle, speed );

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated Play session object */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle ((PPLAY_HANDLE)pHandle, &this);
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
			stat = PPLAY_ERR_NOT_RUNNING;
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
						speed, this->prog_id, this->xcon, pHandle, stat);
	}
	else {
		XDEBUG_MILESTONE_3( 0u, "set speed:%d, play handle:0x%x, stat:%d \n",
						speed, pHandle, stat);
	}

	XDEBUG_LOW_REPORT_3(0u,"finished speed:%d, play handle:0x%x, stat:%d \n",	speed, pHandle, stat);
	if (this != XNULL) {
		MIL_LOG_2(stat, SET_PLAY_SPEED_REQUEST__XCON_d_SPEED_d, this->xcon, speed);
	}
	return PlayConvertXstatusToPstatus(stat);
}

PUBFUNC STATUS PPlay_SetPosition(_in_  PLAYER_SESSION_HANDLE pHandle,
 						_in_  PLAYER_OFFSET pos_origin,
 						_in_  XLONG  pos_in_ms)
{
	XDEBUG_DEFINE_FUNC("PPlay_SetPosition")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;   /* playback session object */

	E_PLAY_INT_STATES internal_play_state = E_PLAY_INT_ST_NULL; /* internal state */

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated play session object. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (pHandle, &this);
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
			stat = PPLAY_ERR_NOT_RUNNING;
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
			pos_origin, pos_in_ms, this->prog_id, this->xcon, pHandle, stat);
	}
	else {
		XDEBUG_MILESTONE_4( 0u,
			"set position origin:%d, position:%d, play handle:0x%x, stat:%d \n",
			pos_origin, pos_in_ms, pHandle, stat);
	}

	XDEBUG_HIGH_REPORT_4(0u,"finished origin:%d, position:%d, play handle:0x%x, stat:%d \n", pos_origin, pos_in_ms, pHandle, stat);
	if (this != XNULL) {
		MIL_LOG_3(stat, SET_PLAY_POSITION_REQUEST__XCON_d_ORIGIN_d_OFFSET_IN_MS_d, this->xcon, pos_origin, pos_in_ms);
	}
	return PlayConvertXstatusToPstatus(stat);
}

PUBFUNC STATUS PPlay_GetSpeed(_in_  _in_  PLAYER_SESSION_HANDLE pHandle,
							  _out_ XLONG  *pSpeed)
{
	XDEBUG_DEFINE_FUNC("PPlay_GetSpeed")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;   /* playback session object */
	E_PLAY_INT_STATES	internal_play_state = E_PLAY_INT_ST_NULL; /* internal state */
	PANEL_XCON_STATUS	panel_state			= PANEL_XCON_STATUS_UNDEFINED;


	//printf ( "\nMY_DEBUG %s %d > pHandle:%d\n", __FUNCTION__, __LINE__, pHandle );



	*pSpeed = 0;

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}
	//printf ( "\nMY_DEBUG %s %d > stat:%d\n", __FUNCTION__, __LINE__, stat );

	/* Fetch the associated Play session object. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (pHandle, &this);
	}
	//printf ( "\nMY_DEBUG %s %d > stat:%d\n", __FUNCTION__, __LINE__, stat );

	/* Check the state - Speed may be obtained only if the connection is currently running. */
	if (stat == X_OK) {
        stat = PlayGetFSMState (this, &internal_play_state);
	}
	//printf ( "\nMY_DEBUG %s %d > stat:%d internal_play_state:%d\n", __FUNCTION__, __LINE__, stat, internal_play_state );

	if (stat == X_OK) {
		/* Call the PANEL to get the speed. Only permitted if running or waiting to stop. */
		switch (internal_play_state) {
			case E_PLAY_INT_ST_RUNNING:
			stat = PANEL_PlayGetSpeed (this -> xcon, pSpeed);
				//printf ( "\nMY_DEBUG %s %d > stat:%d\n", __FUNCTION__, __LINE__, stat );
				break;

			case E_PLAY_INT_ST_WAIT_STOP:
				stat = PANEL_GetXConStatus (this -> xcon, &panel_state);
				if ((stat == X_OK) && (panel_state == PANEL_XCON_STATUS_STOPPING)) {
						//printf ( "\nMY_DEBUG %s %d > stat:%d\n", __FUNCTION__, __LINE__, stat );
					stat = PANEL_PlayGetSpeed (this -> xcon, pSpeed);
						//printf ( "\nMY_DEBUG %s %d > stat:%d\n", __FUNCTION__, __LINE__, stat );
				}
				break;

			default:
			stat = PPLAY_ERR_NOT_RUNNING;
				break;
		}
	}
	//printf ( "\nMY_DEBUG %s %d > stat:%d\n", __FUNCTION__, __LINE__, stat );

	/* Unlock the Play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}
	//printf ( "\nMY_DEBUG %s %d > stat:%d\n", __FUNCTION__, __LINE__, stat );
	XDEBUG_LOW_REPORT_3(0u,"Finished. speed:%d, play handle:0x%x, stat:%d \n",	*pSpeed, pHandle, stat);
	return PlayConvertXstatusToPstatus(stat);
}
PUBFUNC STATUS PPlay_GetConfig(_in_    PLAYER_SESSION_HANDLE pHandle,
                 _out_ PLAYER_CONFIG_PARAM  *pConfigpConfig)
{
	XDEBUG_DEFINE_FUNC("PPlay_GetConfig")
	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;   /* playback session object */
	XCONNID	pCon_id;
	XDURATION pDuration;
	PANEL_XCON_STATUS con_status;
	PLAYER_XCON_INFO conn_info;

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
    XCONN_EXT_INFO xconn_ext_info;
    UBYTE          vfile_locator[FUSION_VFILE_LOCATOR_LEN] = {'\0'};
#endif

	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the Play session object to which the handle refers. */
	XDEBUG_LOW_REPORT_1(0u,"player config type %d",pConfigpConfig->config_type);

	if((stat == X_OK)&& (pConfigpConfig->config_type == PLAYER_CONFIG_TYPE_XCONN_INFO))
	{
		if (stat == X_OK) {
        	stat = PlayGetFromPlayHandle (pHandle, &this);
		}
			if(stat == X_OK){
				conn_info.con_type = CON_TYPE_PLAY;
				conn_info.conn = this->xcon;
				conn_info.prog_id = this->prog_id;
				if (stat == X_OK) {
				stat = PANEL_GetConIdByXcon (this->xcon, &pCon_id);
				}
				if(stat == X_OK){
				conn_info.conn_id = pCon_id;
				}
				if(stat == X_OK){
				stat = PANEL_GetXConStatus(this->xcon, &con_status);
				}
				if (stat == X_OK) {
				switch (con_status) {
					case PANEL_XCON_STATUS_UNDEFINED :
					conn_info.stream_status = CON_STATUS_UNDEFINED;
					break;
					case PANEL_XCON_STATUS_CONFIGURING :
					case PANEL_XCON_STATUS_CONFIGURED :
					case PANEL_XCON_STATUS_ACTIVATING :
					conn_info.stream_status = CON_STATUS_CONFIG_ONLY;
					break;
					case PANEL_XCON_STATUS_ACTIVE :
					case PANEL_XCON_STATUS_STOPPING :
					conn_info.stream_status = CON_STATUS_ACTIVE;
					break;
					case PANEL_XCON_STATUS_STOPPED :
					case PANEL_XCON_STATUS_RELEASING :
					conn_info.stream_status = CON_STATUS_STOPPED; /* TODO: should talk with danny about this new stat */
					break;
					default:
					XDEBUG_HIGH_REPORT_2(0u,"Error xcon=%d,con_status=%d",this->xcon, con_status);
					conn_info.stream_status = CON_STATUS_UNDEFINED;
					break;
				} /* switch (con_status) */
			}

			conn_info.file_duration = XDURATION_MAX;
			conn_info.file_cut_position = XDURATION_MAX;
			if ((stat == X_OK)&&(this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE)){
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
				stat = PANEL_GetFileDuration (this->full_path_name,&pDuration);
#else

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
                memset(&xconn_ext_info, 0x00, sizeof(xconn_ext_info));

                xconn_ext_info.INFO.program.prog_info_type = PROGRAM_INFO_FUSION_VFILE_LOCATOR;
                xconn_ext_info.INFO.program.prog_info.fusion_vfile_locator = vfile_locator;

                PPlay_GetFusionVfileLocator(this->xcon, &xconn_ext_info);

                if(xconn_ext_info.INFO.program.prog_info.fusion_vfile_locator[0] != '\0')
                {
                    stat = PPlay_GetFusionFileDuration(this->xcon, &pDuration);
                }
                else
#endif
                {
    				stat = PANEL_GetFileDuration (this->file_name,&pDuration);
                }
#endif
				conn_info.file_duration = pDuration;
			}
			memcpy(pConfigpConfig->plugin_config_param,&conn_info,sizeof(PLAYER_XCON_INFO));

		}
	}
	else
		stat = PPLAY_ERR_PARAM_ERROR;



	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}
	XDEBUG_LOW_REPORT_8(0u,"status:%d, progId:%d, duration:%d, cut_position:%d, xcon_type:%d, stream_status:%d, conn_id:%d, xconn %d",
		stat, conn_info.prog_id,
		conn_info.file_duration,
		conn_info.file_cut_position,
		conn_info.con_type,
		conn_info.stream_status,
		conn_info.conn_id,conn_info.conn);

	return PlayConvertXstatusToPstatus(stat);
}

#ifdef ENABLE_RCE_SUPPORT

PUBFUNC STATUS PPLAY_ExecuteCmd( PLAYER_SESSION_HANDLE pHandle, PLAYER_COMMAND cmd, void *cmd_data)
{
	XDEBUG_DEFINE_FUNC("PPLAY_ExecuteCmd")
	XSTATUS stat 		= X_OK;
	XSTATUS lock_stat	 = X_ERROR;
	PANEL_XCON_STATUS 	xconnection_status = PANEL_XCON_STATUS_UNDEFINED;
	PPLAY_SESSION 		*this = XNULL;
	PLAYER_CMD_DATA_GRABSCREEN *frame_grab_info;

	if (stat == X_OK)
	{
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	switch (cmd)
	{
		case PLAYER_COMMAND_GRAB_FRAME:
		{
			if(cmd_data==NULL)
			{
				stat = PLAYER_ERROR_BADPARAM;
			}

			if (stat == X_OK)
			{
				stat = PlayGetFromPlayHandle (pHandle, &this);
			}
			if(stat == X_OK)
			{
				stat = PANEL_GetXConStatus( this->xcon, &xconnection_status);
			}

			if(stat == X_OK && (PANEL_XCON_STATUS_UNDEFINED == xconnection_status))
			{
				stat == PLAYER_ERROR_INCORRECT_STATE;
			}

			if(stat == X_OK )
			{
				frame_grab_info = (PLAYER_CMD_DATA_GRABSCREEN *)cmd_data;
				stat = XMW_CONN_GrabScreen (this->xcon,(XMW_SCREENSHOT_PARAM*)frame_grab_info->in_param,1,frame_grab_info->img_buffer, frame_grab_info->max_len);
				stat = PlayConvertXstatusToPstatus(stat);
			}
		}
		break;

		default:
			stat = PLAYER_ERROR_NOT_SUPPORTED;
	}


	if (lock_stat == X_OK)
	{
        lock_stat = PlayUnlock ();
		if (stat == X_OK)
		{
			stat = lock_stat;
		}
	}

	return stat;
}
#endif /* ENABLE_RCE_SUPPORT */


PUBFUNC STATUS PPlay_SetConfig(_in_    PLAYER_SESSION_HANDLE pHandle,
                 _in_ PLAYER_CONFIG_PARAM  *pConfigpConfig)
{
	XDEBUG_DEFINE_FUNC("PPlay_GetPosition")
	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;   /* playback session object */
	PLUGIN_PLAY_CONFIG_PARAM config_param;

	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the Play session object to which the handle refers. */
	if((pConfigpConfig->config_type == PLAYER_CONFIG_TYPE_PLAY_CONFIG))
	{
		memcpy(&config_param,pConfigpConfig->plugin_config_param,sizeof(PLUGIN_PLAY_CONFIG_PARAM));
		stat = PPlay_SetTriggerOffset(pHandle, config_param.position_in_ms, config_param.position_type);
	}
    else if(pConfigpConfig->config_type == PLAYER_CONFIG_TYPE_RB_RETAINER_CONFIG)
    {
        stat = PlayGetFromPlayHandle (pHandle, &this);
        if(stat == X_OK)
        {
            stat = XPVR_InitiateFollowMe(this->xcon);
        }
    }

	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}
	return PlayConvertXstatusToPstatus(stat);
}


/*===========================================================================*/
PUBFUNC STATUS PPlay_GetPosition(_in_  _in_  PLAYER_SESSION_HANDLE pHandle,
                 _out_ XLONG  *pPosition_in_ms)
{
	XDEBUG_DEFINE_FUNC("PPlay_GetPosition")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;   /* playback session object */

	E_PLAY_INT_STATES internal_play_state = E_PLAY_INT_ST_NULL; /* internal state */

	*pPosition_in_ms = 0;

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the Play session object to which the handle refers. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (pHandle, &this);
	}

 	/* Check the state - offset may be obtained only if connection is currently running. */
	if (stat == X_OK) {
        stat = PlayGetFSMState (this, &internal_play_state);
	}

	if (stat == X_OK) {
		if (internal_play_state == E_PLAY_INT_ST_RUNNING) {
			/* Call the PANEL to get the offset. */
            stat = PANEL_PlayGetOffset (this -> xcon,  pPosition_in_ms);
		} else {
			stat = PPLAY_ERR_NOT_RUNNING;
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
  					*pPosition_in_ms, pHandle, stat);
	return PlayConvertXstatusToPstatus(stat);
}


/*----------------------------------------------------------------------------*\
  End External functions -called by Unified player
\*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayStartPlaying(_in_ PPLAY_SESSION *this)
{

	XDEBUG_DEFINE_FUNC("PlayStartPlaying")
	XSTATUS stat= X_OK;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	PPLAY_SESSION *second_playback = XNULL; /* object of the second playback for the same xconnection */
	XBOOL is_first;
	/*configuration*/

	if(( this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE )){
		handle_stat = PlayGetProgramHandles(this, &cat_handle, &prog_handle);
		stat = handle_stat;

	/*TODO ,add code here*/
		if (stat==X_OK) {
			if ((PlayEventIsPlayable(cat_handle, prog_handle) == XFALSE)&&(this->is_rbplayback==XFALSE)) {
			/*Added is_RB check for CQ974651. To prevent PB failure on an RB event with event status FAILED.*/
				stat = PPLAY_ERR_PARAM_ERROR;
			}

		if (stat != X_OK) {
			XDEBUG_ERROR_2(0u,"PPLAY_ERR_PARAM_ERROR prog_id= %d, stat = %d  \n", this->prog_id, stat);
			}
		}

		if(stat == X_OK){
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

	}
	XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	if (stat == X_OK)
	{
		stat = PlayStartNewPlayback (this);
	}

	XDEBUG_LOW_REPORT_1 (0u, "PlayStartNewPlayback returns %d", stat );



	if((stat==X_OK)&&(this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE )){
#if defined(XTVSER_FEATURE_SUPPORT_PLAY_IN_LIVE	)||defined(XTVSER_FEATURE_CSTREAMING_SUPPORT)
		stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_IS_LOCAL_PLAYBACK,XTRUE,XTRUE);
#else
		stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING,XTRUE,XTRUE);
#endif
	}

	/* Free the program and the catalog handle. */
	if (handle_stat == X_OK) {
            XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}

	if (stat == X_OK) {
	/* Generate a synchronous FSM event to begin the transfer . */
		stat = PlayHandleFSMInput (this, E_PLAY_INP_RUN, XFALSE);

	}

	return stat;

}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayStartNewPlayback(_in_ PPLAY_SESSION *this)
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

	XLONG speed;
	PLAYER_OFFSET origin;
	XLONG position_in_ms;

	XCONNID 	connid		= E_XCONNID_UNDEF;

	XLOCATOR 	src;     		/* source locator for the playback */
	XCDATA		xcdata_src;		/* data for creating the source locator */

	XCA_HANDLE_TYPE xcaHandle;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR xloc_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEVMAN_LOGICAL_DEVICE_HANDLE	hLDevice = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;

	if((this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE ))
	{
		/* Prepare the source locator from the file name. */
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
		xcdata_src.data   = this -> full_path_name;
		xcdata_src.length = strlen((char *)(this -> full_path_name));
  		XDEBUG_LOW_REPORT_1(0u,"Start playback with file name %s", this -> full_path_name);
#else
		xcdata_src.data   = this -> file_name;
		xcdata_src.length = strlen((char *)(this -> file_name));
  		XDEBUG_LOW_REPORT_1(0u,"Start playback with file name %s", this -> file_name);
#endif
		/* Create the source locator based on the file name. */
		if (stat == X_OK)
		{
			XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_MakeFile. file_name_length:%u, file_name:%s, file_open_type:%u",
				xcdata_src.length, xcdata_src.data, XFILE_OPEN_MODE_LINEAR_APPEND);

			stat = XMW_LOCATOR_MakeFile (XCDATA_MakeConst(&xcdata_src), XFILE_OPEN_MODE_LINEAR_APPEND, &src);

			TYPE2STR_EAPI_XLOCATOR(&src, xloc_str);
			XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeFile. status:%d, xlocator:%s", stat, xloc_str);
		}

		XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	}
	else
	{
			XDEBUG_EXTBEFORE_0(0u,"For mrdvr copy source locator from play session ");
			stat = XMW_LOCATOR_Copy (&src,&this->src);
			TYPE2STR_EAPI_XLOCATOR(&src, xloc_str);
			XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_Copy. status:%d, xlocator:%s", stat, xloc_str);
	}
	/* Assign the XCONNID. */
	if (stat == X_OK)
	{
		stat = PlayAssignXconnid (this, &connid);
	}
	XDEBUG_LOW_REPORT_2 (0u, "stat:%d conid:%d", stat, connid );

	if((this->is_mrdvr == XFALSE )&& (this->is_abrVod == XFALSE ))
	{
		if (stat == X_OK)
		{
			/* TBD - to change to appropriate one while supporting more than one drives */
#ifndef XTVSER_FEATURE_HDD_EXTENDER /*This change is required in DVRLite too*/
			stat = XINIT_GetPVRLogicalDeviceHandle(&hLDevice);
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
			strncpy((char*)devInfo.deviceSpec.diskInfo.driveLetter,(char*)this -> full_path_name, XDEVMAN_MAX_DRIVE_LETTER_LENGTH - 1);
			devInfo.deviceSpec.diskInfo.driveLetter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH - 1] = '\0';
#endif
			if(stat == X_OK)
				stat = PANEL_FindDriveHandle((XUCHAR *)devInfo.deviceSpec.diskInfo.driveLetter, &(this->drive_handle));

			if (stat == X_OK)
				stat = PANEL_PowerDeviceON(E_XPVR_DRIVE_USER_PLAY,this->drive_handle);
			XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
		}
	}
	XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	/* Configure and run the playback. */
	if (stat == X_OK)
	{
		if (stat == X_OK)
		{
			stat = PANEL_PlayConfigure (
						connid, &src, &(this -> dest),
						this->speed, this->origin, this->position_in_ms,XTRUE,
                                                XCONNECTION_INVALID,
						&(this -> xcon));
		}
		XDEBUG_LOW_REPORT_1 (0u, "PANEL_PlayConfigure returns %d", stat );
	}

	if (stat == X_OK)
	{
		stat = PANEL_AllowRun (this -> xcon);
	}

	/* Notify CA about the starting playback. */
	if (stat == X_OK && (this->is_mrdvr == XFALSE)&& (this->is_abrVod == XFALSE ))
	{
		/* Fetch handles assocated with the session. */
		handle_stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);

		stat = handle_stat;

        stat = PSCCA_Play (cat_handle,prog_handle, this -> xcon, XTRUE);

		XDEBUG_LOW_REPORT_1 (0u, "PSCCA_Play returns %d", stat );

		/* Free the program and catalog handle. */
		if (handle_stat == X_OK)
		{
			XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  		}
	}
	else if(this->is_mrdvr == XTRUE)
	{
		xcaHandle.ca_info_length = 0;
		/*call CA monitor directly for MRDVR*/

		stat = XCA_MonitorService (this -> xcon,XTRUE,XFALSE,XFALSE, xcaHandle);
		XDEBUG_LOW_REPORT_1(0u,"XCA_Monitore returbed stat %d ",stat);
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
PRVFUNC XSTATUS PlayAssignXconnid (_in_ PPLAY_SESSION *this, _out_ XCONNID *pXconnid)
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
	else{
		if (stat == X_OK)
		{
			stat = PlayIsPrimary(this, &is_primary);
		}

		if (stat == X_OK)
		{
			if (is_primary == XTRUE)
			{
				*pXconnid = E_XCONNID_PLAY1;
			}
			else
			{
				*pXconnid = E_XCONNID_PLAY2;
			}

		}
	}

	return stat;
}


/*----------------------------------------------------------------------------*/

PRVFUNC	XSTATUS PlayGetProgramHandles(_in_  PPLAY_SESSION *this,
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
		stat = PlayGetCatalogHandle (pCat_handle);

		if (stat == X_OK)
			/* Get a handle to the program associated with the session */
	        stat = XCATALOG_FindById (*pCat_handle, pProg_handle, this->prog_id);
    }
	else
		stat = X_ERROR;

	return stat;
}

PRVFUNC XSTATUS PlayGetCatalogHandle(_out_ XCATHANDLE *pCat_handle)
/*!<
  \Description: Allocates a catalog handle to be used by the play module functions.
  \Parameters:
		pCat_handle - the catalog handle.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayGetCatalogHandle")

	XSTATUS	stat = X_OK;

	if (stat == X_OK) {
		stat = PVR_GetCatalogHandle (pCat_handle);
	}
	return stat;
}

PRVFUNC XSTATUS PPlayAllocateNew(_in_ XPROGRAM_ID prog_id,_in_ XBOOL is_mrdvr,
								_in_ XLOCATOR *pSrc,
								_in_ XLOCATOR *pDest,
								_out_ PPLAY_SESSION **ppNew_play_session,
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
	XDEBUG_DEFINE_FUNC("PPlayAllocateNew")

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

	for (i=0; i < PPLAY_MAX_HANDLES_NUM; i++) {
		if (playSessions[i].session_id == PPLAY_SESSION_ID_ILLEGAL) {
			if (new_index == -1) {
				new_index = i;  /* Save the open slot; continue search for a match. */
			}
		} else { /* Check if the existing play session's program Id and
			  	  * destination are the same as the new request.
			  	  */

				if(is_mrdvr){
					if((playSessions[i].is_mrdvr == XTRUE) || (playSessions[i].is_abrVod == XTRUE)){
						old_index = i;  /* Note the matching session number. Stop the search. Cant allow second mrdvr*/
						break;
					}
				}
				else if(playSessions[i].prog_id == prog_id) {				/* Check if the program ID is the same. */
					is_same_dest = XFALSE;

					/* Check if the destination is the same. */
					TYPE2STR_EAPI_XLOCATOR(&(playSessions[i].dest), src_str);
					TYPE2STR_EAPI_XLOCATOR(pDest, dest_str);
					XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

					stat = XMW_LOCATOR_IsSame (&(playSessions[i].dest), pDest, &is_same_dest);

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
				if (play_next_session_id == PPLAY_SESSION_ID_ILLEGAL) {
					play_next_session_id++;
			}

				playSessions[new_index].session_id = play_next_session_id;
				play_num_sessions_in_use++;

			*pIs_new = XTRUE;

				/* Set the program ID and the destination. */
			playSessions[new_index].prog_id = prog_id;

			TYPE2STR_EAPI_XLOCATOR(pDest, src_str);
			XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

			stat = XMW_LOCATOR_Copy (&(playSessions[new_index].dest), pDest);

			TYPE2STR_EAPI_XLOCATOR(&(playSessions[new_index].dest), dest_str);
			XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_Copy. status:%d, dest:%s", stat, dest_str);


			if(is_mrdvr){
				TYPE2STR_EAPI_XLOCATOR(pSrc, src_str);
				XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

				stat = XMW_LOCATOR_Copy (&(playSessions[new_index].src), pSrc);

				TYPE2STR_EAPI_XLOCATOR(&(playSessions[new_index].src), dest_str);
				XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_Copy. status:%d, src:%s", stat, dest_str);


			}


				if (stat == X_OK) {
					stat = PPlayInitializeEntry ( &playSessions[new_index] );
	}

		if (stat != X_OK) {
					PlayFree( &playSessions[new_index] );
				}
		}
		} else { /* There was a match - return its pvr_index. */
			*pIs_new  = XFALSE;
			new_index = old_index;
	}

		/* Return the session object address. */
	if (stat == X_OK) {
		*ppNew_play_session = &(playSessions[new_index]);
	}
	}
	return stat;
}


PRVFUNC XSTATUS PPlayInitializeEntry( _in_ PPLAY_SESSION *this)
/*!<
  \Description: Initializes data for a new playback object.
  \Parameters:
		this - the object to initialize data for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PPlayInitializeEntry")

	XCHAR name_str[20] = "";
	XUSHORT		mon_index;

	/* set default connection */
	this -> xcon = XCONNECTION_INVALID;

	this -> has_been_stopped				= XFALSE;

	this -> last_xcon_reason = E_REC_ERR_REASON_OKAY;

	this -> stop_mode = PLAYER_STOP_MODE_DEFAULT;;

	this ->is_rbplayback = XFALSE;
	this ->pvr_rb_handle = XPVR_RB_HANDLE_ILLEGAL;
	strncpy ((char *)this -> file_name, "", PSC_MAX_FILE_NAME);
    strncpy ((char *)this -> full_path_name, "", XFILE_FULL_PATH_NAME_MAX_LEN);
	sprintf ((char *)name_str, "play");

    for (mon_index = 0; mon_index < MAX_NO_OF_POSITION_MONITORING_CLIENTS; ++mon_index )
    {
        this ->position_monitor [mon_index].IsInUse     = XFALSE;
        this ->position_monitor [mon_index].Offset      = 0;
        this ->position_monitor [mon_index].prev_offset = 0;
        this ->position_monitor [mon_index].notify_type = XPVR_OFFSET_NOTIFICATION_TYPE_INVALID;
        this ->position_monitor [mon_index].UserParam   = 0;
    }

	FSM_SetName (this -> fsm, name_str);

	return X_OK;
}
/*-------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayFree(_in_ PPLAY_SESSION * this)
/*!<
  \Description: Releases an  entry of playback session.
  \Parameters:
		this - the entry to free.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayFree")

	/* Protect against duplicate counting. */
	if (this->session_id != PPLAY_SESSION_ID_ILLEGAL) {
		play_num_sessions_in_use--;
	}

	this -> session_id = PPLAY_SESSION_ID_ILLEGAL;
	this -> is_rbplayback = XFALSE;
	this -> pvr_rb_handle = XPVR_RB_HANDLE_ILLEGAL;
	return X_OK;
}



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


/*===========================================================================*/
PUBFUNC XSTATUS Play_StopInternal(_in_  PPLAY_HANDLE play_handle)
{
	XDEBUG_DEFINE_FUNC("Play_Stop")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION		*this = XNULL;   /* playback session object */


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
	if ((stat==X_OK) && (PVR_IsReasonOK (this->last_xcon_reason) == XTRUE)) {
		this->last_xcon_reason = E_REC_ERR_REASON_REQUESTED;
	}

	/* Send an internal message to initiate the stop process. */
	if (stat == X_OK) {

		/* Issue the ABORT message synchronously. */
		stat = PlaySendNotify (this, E_PSC_EVENT_PLAY_STOPPING, XFALSE);
		if(stat == X_OK)
		stat = PlayHandleFSMInput (this, E_PLAY_INP_ABORT, XTRUE);

	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	if (stat == X_OK) {
		XDEBUG_MILESTONE_3( 0u,
			"stopped playing  xcon:%d, play handle:0x%x, stat:%d \n",
			 this->xcon, play_handle, stat);
	}
	else {
		XDEBUG_MILESTONE_2( 0u,
			"stopped Play  play handle:0x%x, stat:%d \n",
			 play_handle, stat);
	}

	XDEBUG_HIGH_REPORT_2(0u,"stopped playing , play handle:0x%x, stat:%d \n",	play_handle, stat);

	return stat;
}



PUBFUNC XSTATUS PPlay_GetProgram(_in_  PPLAY_HANDLE play_handle,
								  _out_ XPROGRAM_ID *pProg_id)
{
	XDEBUG_DEFINE_FUNC("PPlay_GetProgram")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;   /* playback session object */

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

PUBFUNC XSTATUS PPlay_GetXcon(_in_  PPLAY_HANDLE play_handle,
							   _out_ XCONNECTION *pXcon)
{
	XDEBUG_DEFINE_FUNC("PPlay_GetXcon")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;   /* playback session object */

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

PUBFUNC XSTATUS PPlay_GetDest(_in_  PPLAY_HANDLE play_handle,
							 _out_ XLOCATOR  *pDest)
{
	XDEBUG_DEFINE_FUNC("PPlay_GetDest")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;   /* playback session object */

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

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayGetFromPlayHandle( _in_ PPLAY_HANDLE play_handle,
									   _out_ PPLAY_SESSION **pplay_session)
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
	if ((play_handle == PPLAY_HANDLE_ILLEGAL) || (pplay_session == XNULL)) {
		stat = X_ERROR;
			}

	if (stat == X_OK) {
		/* Obtain a pointer to the session. */
		*pplay_session = (PPLAY_SESSION *) play_handle;

		/* Verify and indicate whether the Play handle & session are valid. */

		/* Do this in two steps:
			1. Check that the input handle was legal.
			2. Check that the resulting session ID is legal.
		*/

		if ((*pplay_session) -> session_id == PPLAY_SESSION_ID_ILLEGAL) {
			stat = X_ERROR;
		}
	}

	return stat;
}



/*----------------------------------------------------------------------------*\
  FSM Management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHandleFSMInput(_in_ PPLAY_SESSION * this,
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
  		setMsgType(&msg, E_PPLAY_MSG_TYPE_FSM);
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
PRVFUNC XSTATUS PlayGetFSMState(_in_ PPLAY_SESSION * this,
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
PRVFUNC E_PPLAY_MSG_TYPE getMsgType(XMSG *pMsg) {
/*!<
  \Description: Extracts the message type from a play message.
  \Parameters:
		pMsg - the message.
  \Returns:
		the Play message type from the message.
\*----------------------------------------------------------------------------*/
	return (E_PPLAY_MSG_TYPE) pMsg->PLAY_MSG_TYPE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgType(XMSG *pMsg, E_PPLAY_MSG_TYPE type) {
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
PRVFUNC PPLAY_SESSION_ID getMsgSessionId(XMSG *pMsg) {
/*!<
  \Description: Extracts the session Id from a message.
  \Parameters:
		pMsg - the message.
  \Returns:
		the session id.
\*----------------------------------------------------------------------------*/
	return (PPLAY_SESSION_ID) pMsg->PLAY_MSG_SESSION_ID;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgSessionId(XMSG *pMsg, PPLAY_SESSION_ID session_id) {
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
PRVFUNC XSTATUS PlayFindThisBySessionId(_in_  PPLAY_SESSION_ID session_id,
										_out_ PPLAY_SESSION **ppplay_session)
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
  		for (i = 0; i < PPLAY_MAX_HANDLES_NUM; i++) {
			if (playSessions[i].session_id == session_id) {
				*ppplay_session = &(playSessions[i]);
				is_found = XTRUE;
				break;
			}
		}
	}

	/* If not found - set return object to null and return error. */
	if ((stat == X_OK) && (is_found == XFALSE)) {
		*ppplay_session = XNULL;
		stat = PPLAY_ERR_NOT_FOUND;
	}

		return stat;
}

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
	PPLAY_SESSION		*xcon_play_session	= XNULL;
	XLOCATOR			*pDest				= XNULL;
	PLAYER_SESSION_HANDLE pplay_handle;
	PANEL_XCON_TYPE 	con_type = PANEL_XCON_TYPE_UNDEFINED;
	XULONG				user_param = 0;
	/* Find all the Play sessions on the Xconnection. */



		for (i=0; i < PPLAY_MAX_HANDLES_NUM; i++)
		{


			/* If the Xconnection matches ... */
			if ((playSessions[i].session_id != PPLAY_SESSION_ID_ILLEGAL) &&
			(playSessions[i].xcon == pEventData -> xcon_data.xcon))
			{

				xcon_play_session = &(playSessions[i]);
				pDest = &(xcon_play_session->dest);
				stat = PlayGetPlayHandle(&(playSessions[i]),
										  (PPLAY_HANDLE*)&pplay_handle);

				XDEBUG_ASSERT (stat == X_OK);
				switch (event) {

					case E_PSC_EVENT_XCON_PLAY_START:
					/* Asynchronous start */
						//printf ( "\nMY_DEBUG %s %d > Moving to next state by posting E_PLAY_INP_RUNNING\n", __FUNCTION__, __LINE__ );
						stat =  PlayHandleFSMInput (xcon_play_session,
													 E_PLAY_INP_RUNNING,
													 XTRUE);
					break;

					case  E_PSC_EVENT_XCON_PLAY_STOPPED:
						{

						/* If stop was not requested set reason to "error" */
						if ((PVR_IsReasonOK (playSessions[i].last_xcon_reason) == XTRUE) &&
							(playSessions[i].last_xcon_reason != E_REC_ERR_REASON_REQUESTED))
						{

							playSessions[i].last_xcon_reason = E_XREC_ERR_REASON_UNKNOWN;

						}
						/* Assert a precondition: the current state is WAIT_STOP. */
						stat = PlayGetFSMState (&(playSessions[i]), &internal_play_state);
						XDEBUG_ASSERT ((stat == X_OK) && (internal_play_state == E_PLAY_INT_ST_WAIT_STOP));
						/* Asynchronous final stop */

						/* Asynchronous final stop */
						stat = PlayHandleFSMInput (xcon_play_session,
														E_PLAY_INP_STOPPED, XTRUE);
						}
					break;

			   		case  E_PSC_EVENT_XCON_PLAY_CREATED:
				  	 	stat = PLAYER_Notify(pplay_handle,
				   			playSessions[i].player_unique_id,
				   			PLAYER_EVENT_STATE_CHANGED,
				   			PLAYER_SESSION_STATE_STARTING,0);

					break;
			  		case  E_PSC_EVENT_XCON_PLAY_DESTROYED:

					/* Asynchronous release */
						stat = PlayHandleFSMInput (xcon_play_session,
												E_PLAY_INP_RELEASED, XTRUE);

					break;
			  		case  E_PSC_EVENT_XCON_PLAY_WARNING:

						/* Set warning reason. */
						playSessions[i].last_xcon_reason = (PLAYER_ERROR_REASON)pEventData -> xcon_data.extra;
					break;

			   		case  E_PSC_EVENT_ABR_BUFFER_UNDERFLOW:

						stat = PLAYER_Notify(pplay_handle,
							playSessions[i].player_unique_id,
							PLAYER_EVENT_NOTIFY_WARNING,
							(PLAYER_ERROR_REASON)PLAYER_ERROR_REASON_UNDERFLOW,
							0);

					break;
			   		case  E_PSC_EVENT_ABR_BUFFER_UNDERFLOW_RECOVERED:

						stat = PLAYER_Notify(pplay_handle,
							playSessions[i].player_unique_id,
							PLAYER_EVENT_NOTIFY_WARNING,
							(PLAYER_ERROR_REASON)PLAYER_ERROR_REASON_UNDERFLOW_RECOVERED,
							0);
					break;
			   		case  E_PSC_EVENT_NETWORK_PLAY_EOB_REACHED:

						stat = PLAYER_Notify(pplay_handle,
							playSessions[i].player_unique_id,
							PLAYER_EVENT_NOTIFY_WARNING,
							(PLAYER_ERROR_REASON)PLAYER_ERROR_REASON_IP_HTTP_REQUEST_TIMED_OUT,
							0);
					break;
			   		case  E_PSC_EVENT_XCON_PLAY_ERROR:
										/* Asynchronous error handling */
						playSessions[i].last_xcon_reason = (XRECORD_REASON) pEventData -> xcon_data.extra;
					//if(stat == X_OK)
					//	stat = PlayHandleFSMInput (xcon_play_session, E_PLAY_INP_ERROR, XTRUE);
						if(stat == X_OK)

						stat = PLAYER_Notify(pplay_handle,
							playSessions[i].player_unique_id,
							PLAYER_EVENT_STATE_CHANGED,
							PLAYER_SESSION_STATE_FATAL,
							0
							);
					break;

					case  E_PSC_EVENT_XCON_PLAY_SPEED_CHANGED:
						stat = PlayHandleSpeedChanged (
							xcon_play_session, pEventData -> xcon_data.xcon, pEventData -> xcon_data.extra);
					break;
					case  E_PSC_EVENT_XCON_PLAY_OFFSET_CHANGED:
						stat = PLAYER_Notify(pplay_handle,playSessions[i].player_unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_OFFSET_CURRENT,pEventData -> xcon_data.extra);
					break;

					case  E_PSC_EVENT_XCON_PLAY_BEGIN_REACHED:
						stat = PLAYER_Notify(pplay_handle,playSessions[i].player_unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_OFFSET_BEGINNING,0);
					break;

					case  E_PSC_EVENT_XCON_PLAY_END_REACHED:
						//printf ( "\nMY_DEBUG %s %d > Pplay.c handleing of EOF for xcon:%d\n", __FUNCTION__, __LINE__,playSessions[i].xcon);
						stat = PLAYER_Notify(pplay_handle,playSessions[i].player_unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_OFFSET_END,0);
					break;

					case  E_PSC_EVENT_OFFSET_REACHED:
#ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
						stat = PPlay_NotifyTimeOffsetGetParam(pEventData ->xcon_data.xcon, pEventData ->xcon_data.extra, &user_param);
						XDEBUG_HIGH_REPORT_5(0u,"xcon: %d, event:%d, extra:%d, user_param:0x%X, stat:%u\n",
								pEventData ->xcon_data.xcon, event, pEventData ->xcon_data.extra, user_param, stat);
						if((X_OK == stat)&&(0 != user_param))
#endif /* XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT */
						{
							stat = PLAYER_Notify(pplay_handle,playSessions[i].player_unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_USER_OFFSET,user_param);
						}
					break;

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
                    case E_PSC_EVENT_DRM_LICENSE_UPDATE:
                        stat = PlayHandleDrmLicenseChanged(event, pEventData);
                        break;
#endif
					default:
						break;
				}
			}
		}


	XDEBUG_HIGH_REPORT_4(0u,"xcon: %d, event:%d, extra:%d, stat:%d \n",
			pEventData -> xcon_data.xcon, event, pEventData -> xcon_data.extra, stat);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayHandleSpeedChanged(_in_ PPLAY_SESSION *xcon_play_session, _in_ XCONNECTION xcon,_in_ XLONG speed)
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

	PLAYER_SESSION_HANDLE pplay_handle;

	/* Turn on leds if needed. */
	if (stat==X_OK){
		stat = PVR_SetSpeedLED(xcon, speed);
	}

	MIL_LOG_2(stat, PLAY_SPEED_HAS_BEEN_SET__XCON_d_SPEED_d, xcon, speed);

	/* Send notification to clients. */
    if (stat==X_OK) {

		stat = PlayGetPlayHandle(xcon_play_session,(PPLAY_HANDLE*)&pplay_handle);
		if(stat == X_OK)
			stat = PLAYER_Notify(pplay_handle,xcon_play_session->player_unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_SPEED,speed);
    }

	XDEBUG_HIGH_REPORT_2(0u,"notified speed changed speed: %d, stat: %d \n",speed,stat);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayGetPlayHandle( _in_ PPLAY_SESSION * this,
										_out_ PPLAY_HANDLE *pplay_handle)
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
		*pplay_handle = (PPLAY_HANDLE) this;
	} else {
		*pplay_handle = PPLAY_HANDLE_ILLEGAL;
		stat = X_ERROR;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlaySendNotify(	_in_ PPLAY_SESSION *this,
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


	event_data.play_record_data.xcon = this -> xcon;
	event_data.play_record_data.prog_id = this -> prog_id;
	event_data.play_record_data.is_another_on_xcon = is_another_on_xcon;
    stat = XTV_Notify (psc_event, &event_data);

	return stat;
}

PRVFUNC XSTATUS PlayGetPlayState(PPLAY_SESSION *this, _out_ PLAY_STATE *pPlay_state)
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

PUBFUNC XSTATUS PPlay_GetState(_in_  PPLAY_HANDLE play_handle,
								_out_ PLAY_STATE *pPlay_state)
{
	XDEBUG_DEFINE_FUNC("Play_GetState")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;   /* playback session object */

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

PUBFUNC XSTATUS PPlay_IsTriggerForLED(_in_ PPLAY_HANDLE play_handle, _out_ XBOOL *pIs_trigger)
{
	XDEBUG_DEFINE_FUNC("Play_IsTriggerForLED")

	XSTATUS			 stat = X_OK;
  	XSTATUS			lock_stat = X_ERROR;

	PPLAY_SESSION	*play_session;

	/* Lock the Play module data. */
    lock_stat = PlayLock ();
    stat =  lock_stat;

	if (stat == X_OK) {
		stat = PlayGetFromPlayHandle(play_handle, &play_session);
	}

	if (stat == X_OK) {
		if (play_session->led_mode == E_PLED_MODE_NORMAL)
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
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayIsPrimary(_in_ PPLAY_SESSION *this, _out_ XBOOL *pIs_primary)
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

PUBFUNC XSTATUS PPlay_SetTriggerOffset(
						_in_  PPLAY_HANDLE play_handle,
 						_in_  XDURATION  pos_in_ms,
 						_in_  XPOSITION_OFFSET pos_origin )
{
	XDEBUG_DEFINE_FUNC("Play_SetTriggerOffset")

	XSTATUS 			stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	PPLAY_SESSION 		*this = XNULL;   /* playback session object */
	XCATHANDLE			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE			prog_handle = XPROGHANDLE_ILLEGAL;
	E_PLAY_INT_STATES 	internal_play_state = E_PLAY_INT_ST_NULL; /* internal state */
	XULONG				prog_duration_in_ms;
	XDURATION 			current_position = XDURATION_NULL;

	XDEBUG_LOW_REPORT_3 (0u, "play_handle:%d pos_in_ms:%d pos_origin:%d", play_handle, pos_in_ms, pos_origin );

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated play session object. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}


	if(stat==X_OK) {
        stat = PlayGetFSMState (this, &internal_play_state);
	}

	/* Check the state - offset may be set only if the connection is running. */
	if (stat == X_OK) {
		/* If currently running, call panel to set the offset. */
		if (internal_play_state == E_PLAY_INT_ST_RUNNING) {

			/* Calculate the play position since the begginning of file*/
			switch (pos_origin)
			{
				case XPOSITION_OFFSET_START:
				{
					/* Do nothing */
				}
				break;
				/*
					Commenting the condition check since the value of this property may not be valid
					PDL events


				case XPOSITION_OFFSET_END:
				{
					pos_in_ms = prog_duration_in_ms - pos_in_ms;

				}
				break;
				*/
				default:
					stat = XSTATUS_INVALID_PARAMS;
			}
		} else {

			XDEBUG_LOW_REPORT_1 (0u,  "Internal play state : %d is not running", internal_play_state );
			stat = PPLAY_ERR_NOT_RUNNING;
		}
	}

	/* Store the calculated offset in playback instance (which will be used on timer callback for offset monitoring */
	if(stat==X_OK)
	{
		stat = PANEL_PositionMonitoring(this->xcon, pos_in_ms);

		if(stat==X_OK){
			/* Trigger the timer for time query by calling PlayGetPosition which internall triggers the timer */
			stat = PlayGetPosition(this, &current_position);
		}
	}

	/* unlock the play module data */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}


	XDEBUG_HIGH_REPORT_4(0u,"finished origin:%d, position:%d, play handle:0x%x, stat:%d \n", pos_origin, pos_in_ms, play_handle, stat);
	if (this != XNULL) {
		MIL_LOG_3(stat, SET_PLAY_POSITION_REQUEST__XCON_d_ORIGIN_d_OFFSET_IN_MS_d, this->xcon, pos_origin, pos_in_ms);
	}
	return stat;
}

#ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PPlay_NotifyTimeOffsetGetParam (
                            _in_    XCONNECTION xcon,
                            _in_    XDURATION   offset,
                            _out_   XULONG      *pMsg_param )
/*!<
  \Description: Get the user param which is set at PPlay_SetTriggerOffsetEx()
  \Parameters:
        xcon                - xconnection value
        offset              - playback current position
        pMsg_param          - output user param value
  \Returns:
        XSTATUS             - X_OK on success.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PPlay_NotifyTimeOffsetGetParam")

    XSTATUS             stat                = X_OK;
    XSTATUS             lock_stat           = X_ERROR;
    PPLAY_HANDLE        play_handle;
    PPLAY_SESSION       *this               = XNULL;
    XULONG              offset_in_seconds;
    XULONG              user_offset;
    XULONG              speed;
    XUSHORT             mon_index;
    XBOOL               is_to_notify        = XFALSE;

    /* Prerequest : Lock the play module data. */
    if (stat == X_OK)
    {
        lock_stat = PlayLock ();
        stat = lock_stat;
    }

    offset_in_seconds = offset / MILLI_PER_SEC;

    XDEBUG_LOW_REPORT_2 (0u, "offset_in_seconds:%d offset_in_milliseconds:%d", offset_in_seconds, offset );

    /* Step 1 : Get the play handle from the xconnection */
    if ( stat == X_OK )
    {
        stat = PPlay_FindByXcon(xcon, PPLAY_HANDLE_ILLEGAL, &play_handle);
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
        for (mon_index = 0; mon_index < MAX_NO_OF_POSITION_MONITORING_CLIENTS; ++mon_index )
        {
            is_to_notify = XFALSE;

            XDEBUG_LOW_REPORT_4 (
                0u ,
                "processing monitoring index : %d is_in_use:%d notify_type:%d, Offset:%u",
                mon_index,
                this ->position_monitor[mon_index].IsInUse,
                this ->position_monitor[mon_index].notify_type,
                this ->position_monitor[mon_index].Offset );

            if(this ->position_monitor[mon_index].IsInUse==XTRUE)
            {
                user_offset = this ->position_monitor[mon_index].Offset;

                if(this ->position_monitor[mon_index].notify_type==XPVR_OFFSET_NOTIFYCATION_TYPE_ONCE)
                {
                    if(offset_in_seconds==user_offset)
                    {
                        XDEBUG_LOW_REPORT_0 ( 0u, "current_offset and user_offset is same" );

                        is_to_notify = XTRUE;
                    }

                    XDEBUG_LOW_REPORT_1 (0u, "prev_offset:%d", this ->position_monitor[mon_index].prev_offset );

                    if(this ->position_monitor[mon_index].prev_offset!=0)
                    {
                        stat = PPlay_GetSpeed(play_handle,&speed);

                        XDEBUG_LOW_REPORT_2 ( 0u, "speed:%d, stat:%d", speed, stat );

                        if (X_OK == stat)
                        {
                            if(speed<0)
                            {
                                if ((this ->position_monitor[mon_index].prev_offset > user_offset )&&
                                    (offset_in_seconds < user_offset ))
                                {
                                    XDEBUG_LOW_REPORT_0 ( 0u, "boundary crossed in backward trick mode" );
                                    is_to_notify = XTRUE;
                                }
                            }
                            else if(speed>0)
                            {
                                if ((this ->position_monitor[mon_index].prev_offset < user_offset )&&
                                    (offset_in_seconds > user_offset ))
                                {
                                    XDEBUG_LOW_REPORT_0 ( 0u, "boundary crossed in forward trick mode" );

                                    is_to_notify = XTRUE;
                                }
                            }
                        }
                    }

                    this ->position_monitor[mon_index].prev_offset = offset_in_seconds;
                }
                else
                {
                    XDEBUG_ERROR_2 (
                                0u,
                                "ERROR Yet to handle %u type user_offset:%ld",
                                this ->position_monitor[mon_index].notify_type,
                                user_offset );
                }

                if ( is_to_notify )
                {
                    XDEBUG_LOW_REPORT_2 (
                        0u,
                        "Notifying OFFSET_REACHED with param1:%d param2:%d",
                        this ->position_monitor[mon_index].UserParam,
                        offset );

                    if (NULL != pMsg_param)
                    {
                        *pMsg_param = (((this ->position_monitor[mon_index].UserParam<<16)&(0xFFFF0000))|(offset_in_seconds&0x0000FFFF));
                    }

                    if(this ->position_monitor[mon_index].notify_type==XPVR_OFFSET_NOTIFYCATION_TYPE_ONCE)
                    {
                        XDEBUG_LOW_REPORT_1 (0u, "clearing monitoring index %d", 0);

                        this ->position_monitor[mon_index].IsInUse      = XFALSE;
                        this ->position_monitor[mon_index].Offset       = 0;
                        this ->position_monitor[mon_index].prev_offset  = 0;
                        this ->position_monitor[mon_index].notify_type  = XPVR_OFFSET_NOTIFICATION_TYPE_INVALID;
                        this ->position_monitor[mon_index].UserParam    = 0;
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

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PPlay_SetTriggerOffsetEx(
                        _in_  PPLAY_HANDLE              play_handle,
                        _in_  XDURATION                 position_in_secs,
                        _in_  XPOSITION_OFFSET          pos_origin,
                        _in_  XUSHORT                   user_param,
                        _in_  XPVR_OFFSET_NOTIFY_TYPE   notify_type )
/*!<
  \Description: Set trigger when offset is reached with the user param,
                and based on the notify type
  \Parameters:
        play_handle         - play back handle
        position_in_secs    - position offset in seconds at which trigger to happen
        pos_origin          - position origin type
        user_param          - user param to return when trigger
        notify_type         - notification type whether once or repeat at interval
  \Returns:
        XSTATUS             - X_OK on success.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PPlay_SetTriggerOffsetEx")

    XSTATUS             stat                    = X_OK;
    XSTATUS             lock_stat               = X_ERROR;
    PPLAY_SESSION       *this                   = XNULL;   /* playback session object */
    E_PLAY_INT_STATES   internal_play_state     = E_PLAY_INT_ST_NULL; /* internal state */
    XDURATION           current_position        = XDURATION_NULL;
    XUSHORT             mon_index;

    XDEBUG_LOW_REPORT_5 (
        0u,
        "play_handle:%d position_in_secs:%d pos_origin:%d user_param:%d notify_type:%d",
        play_handle,
        position_in_secs,
        pos_origin,
        user_param,notify_type );

    /* Lock the play module data. */
    if (stat == X_OK) {
        lock_stat = PlayLock ();
        stat = lock_stat;
    }

    /* Fetch the associated play session object. */
    if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
    }

    if(stat==X_OK) {
        stat = PlayGetFSMState (this, &internal_play_state);
    }

    /* Check the state - offset may be set only if the connection is running. */
    if (stat == X_OK) {
        /* If currently running, call panel to set the offset. */
        if (internal_play_state == E_PLAY_INT_ST_RUNNING) {

            /* Calculate the play position since the begginning of file*/
            if (pos_origin != XPOSITION_OFFSET_START) {
                stat = XSTATUS_INVALID_PARAMS;
            }
        } else {

            XDEBUG_LOW_REPORT_1 (0u,  "Internal play state : %d is not running", internal_play_state );
            stat = PPLAY_ERR_NOT_RUNNING;
        }
    }

    if(stat==X_OK)
    {
        for (mon_index = 0; mon_index < MAX_NO_OF_POSITION_MONITORING_CLIENTS; ++mon_index )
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

            this ->position_monitor[mon_index].IsInUse      = XTRUE;
            this ->position_monitor[mon_index].Offset       = position_in_secs;
            this ->position_monitor[mon_index].UserParam    = user_param;
            this ->position_monitor[mon_index].prev_offset  = 0;
            this ->position_monitor[mon_index].notify_type  = notify_type;
        }
    }

    /* Store the calculated offset in playback instance (which will be used on timer callback for offset monitoring */
    if(stat==X_OK)
    {
        XDEBUG_LOW_REPORT_3 (0u,  "Set PANEL_PositionMonitoring pos:%d, user_param:%u, notify_type:%u", position_in_secs, user_param, notify_type);

        stat = PANEL_PositionMonitoring(this->xcon, XTRUE);

        if(stat==X_OK){
            /* Trigger the timer for time query by calling PlayGetPosition which internall triggers the timer */
            stat = PlayGetPosition(this, &current_position);

            XDEBUG_LOW_REPORT_1(0u,  "PlayGetPosition current_position:%d", current_position );
        }
    }

    /* unlock the play module data */
    if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
        if (stat == X_OK) {
            stat = lock_stat;
        }
    }

    XDEBUG_HIGH_REPORT_4(0u,"finished origin:%d, position:%d, play handle:0x%x, stat:%d \n", pos_origin, position_in_secs, play_handle, stat);
    if (this != XNULL) {
        MIL_LOG_3(stat, SET_PLAY_POSITION_REQUEST__XCON_d_ORIGIN_d_OFFSET_IN_MS_d, this->xcon, pos_origin, position_in_secs);
    }

    return stat;
}
#endif  /* XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT */

/* 22032013: Change done for MRDVR CD:Bill On View End */

/*===========================================================================*/
PUBFUNC XSTATUS PPlay_GetHandles(_in_  XULONG max_num,
									 _out_ PPLAY_HANDLE * pplay_handles,
									 _out_ XULONG *pNum_handles)
{
	XDEBUG_DEFINE_FUNC("PPlay_GetHandles")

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
	for (i = 0; (stat == X_OK) && (i < PPLAY_MAX_HANDLES_NUM); i++) {
		if (playSessions[i].session_id != PPLAY_SESSION_ID_ILLEGAL) {
			/* If past the size limit - stop and return error. */
			if (*pNum_handles >=  max_num) {
				stat = XSTATUS_ERROR;
				break;
			}

			/* Place the valid playback handle in the return array */
			stat = PlayGetPlayHandle (&(playSessions[i]), &(pplay_handles[*pNum_handles]));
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


PRVFUNC XSTATUS PlayIsExistAnotherXcon(_in_ PPLAY_SESSION *this,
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

	for (i=0; i < PPLAY_MAX_HANDLES_NUM; i++) {
		if ((playSessions[i].session_id != PPLAY_SESSION_ID_ILLEGAL) &&
			(playSessions[i].session_id != this -> session_id) &&
			(playSessions[i].xcon == this -> xcon) &&
			((is_check_stopped == XFALSE) || (playSessions[i].has_been_stopped == XFALSE))) {
			*pIs_another_xcon = XTRUE;
			break;
		}
	}

	return stat;
}

/*===========================================================================*/
//PUBFUNC XSTATUS Play_GetXcon(_in_  PPLAY_HANDLE play_handle,
	//						   _out_ XCONNECTION *pXcon)
//{
	//XDEBUG_DEFINE_FUNC("PlayGetXcon")

	//XSTATUS stat = X_OK;
  	//XSTATUS	lock_stat = X_ERROR;
	//PLAY_SESSION *this = XNULL;
	/* playback session object */

	//*pXcon = XCONNECTION_INVALID;

	/* lock the play module data */
	//if (stat == X_OK) {
     //   lock_stat = PlayLock ();
	//	stat = lock_stat;
	//}

	/* Fetch the associated play session object. */
	//if (stat == X_OK) {
   //     stat = PlayGetFromPlayHandle (play_handle, &this);
	//}

	/* Retrieve the XConnection. */
	//if (stat == X_OK) {
	//	*pXcon = this -> xcon;
	//}

	/* Unlock the Play module data. */
	//if (lock_stat == X_OK) {
   //     lock_stat = PlayUnlock ();
	//	if (stat == X_OK) {
	//		stat = lock_stat;
		//}
	//}

	//return stat;
//}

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

PUBFUNC XSTATUS PPlay_GetFileName(_in_  PPLAY_HANDLE play_handle,
 									_out_ XUCHAR  *pFile_name)
{
	XDEBUG_DEFINE_FUNC("PPlay_GetFileName")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;   /* playback session object */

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
PUBFUNC XSTATUS PPlay_GetFileFullPath(_in_  PPLAY_HANDLE play_handle,
                                 _out_ XUCHAR  *pFull_path_name)
{
	XDEBUG_DEFINE_FUNC("Play_GetFileFullPath")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;   /* playback session object */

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

PUBFUNC XSTATUS PPlay_UpdateRBProgId(_in_  PPLAY_HANDLE play_handle,
                                 _in_ XPROGRAM_ID        prog_id)
{
	XDEBUG_DEFINE_FUNC("PPlay_UpdateRBProgId")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;   /* playback session object */
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

    if (prog_id == XPROGRAM_ID_ILLEGAL) {
        stat = PPLAY_ERR_PARAM_ERROR;
    }

	/* Lock the play module data. */
	if (stat == X_OK) {
        lock_stat = PlayLock ();
		stat = lock_stat;
	}

	/* Fetch the play session object according to the play handle. */
	if (stat == X_OK) {
        stat = PlayGetFromPlayHandle (play_handle, &this);
	}
	
	/* Fetch handles assocated with the session. */
	handle_stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);
	stat = handle_stat;

	if (stat == X_OK)
	{
		stat=CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING, XFALSE, XTRUE);
	}

	/* Free the program and catalog handle. */
	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}

	/* Update the RB prog id. */
	if (stat == X_OK) {
		this->prog_id = prog_id;
	}

	/* Fetch handles assocated with the session. */
	handle_stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);
	stat = handle_stat;

	if (stat == X_OK)
	{
	       stat=CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING, XTRUE, XTRUE);
	}

        /* Free the program and catalog handle. */
	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
        }

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

	return stat;
}


PUBFUNC XSTATUS PPlay_FindByProgram(_in_  XPROGRAM_ID prog_id,
								   _in_  PPLAY_HANDLE prev_play_handle,
								   _out_ PPLAY_HANDLE * pPlay_handle)
{
	XDEBUG_DEFINE_FUNC("PPlay_FindByProgram")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PPLAY_SESSION *prev_playback = XNULL; /* object of previous handle */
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

	if (prev_play_handle == PPLAY_HANDLE_ILLEGAL) {
		/* set previous found flag to true so that first entry will be retrieved */
		is_prev_found = XTRUE;
	} else {
        stat = PlayGetFromPlayHandle (prev_play_handle, &prev_playback);
	}
	/* Search for the program id. */
	if (stat == X_OK) {
  		for (i=0; i<PPLAY_MAX_HANDLES_NUM; i++) {
			if ((playSessions[i].session_id != PPLAY_SESSION_ID_ILLEGAL) &&
				(playSessions[i].prog_id == prog_id)) {
					if (is_prev_found == XTRUE) {
						/* if past previous item - return current item */
                        stat = PlayGetPlayHandle (&(playSessions[i]), pPlay_handle);
						is_found = XTRUE;
						break;
				} else {  /* no previous match found */
					/* if now found a previous item - mark that a  previous item was found */
						if ((&(playSessions[i])) ==  prev_playback) {
							is_prev_found = XTRUE;
						} /*if ==  prev_playback */
					} /* else */
			} /* if == prog_id && != PLAY_SESSION_ID_ILLEGAL */
		} /*for*/
	} /*if stat == X_OK */

	/* If not found return illegal handle + error. */
	if ((stat == X_OK) && (is_found == XFALSE)) {
		*pPlay_handle = PPLAY_HANDLE_ILLEGAL;
		stat = PPLAY_ERR_NOT_FOUND;
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = PlayUnlock ();
	}

	XDEBUG_HIGH_REPORT_4(0u,"result: prog_id:%d, prev_play_handle:0x%x, play handle:0x%x, stat:%d \n",
						prog_id, prev_play_handle, *pPlay_handle, stat);
	return stat;
}

PUBFUNC XSTATUS PPlay_FindByXcon(_in_  XCONNECTION xcon,
 						_in_  PPLAY_HANDLE prev_play_handle,
						_out_ PPLAY_HANDLE * pPlay_handle)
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
	if ((stat == X_OK) && (prev_play_handle != PPLAY_HANDLE_ILLEGAL)) {
        stat = PlayGetIndexFromHandle (prev_play_handle, &prev_index);
	}

	if (stat == X_OK) {

		*pPlay_handle = PPLAY_HANDLE_ILLEGAL;

		for (i=0; i < PPLAY_MAX_HANDLES_NUM; i++) {

			/* start searching at the pvr_index past the previous program (zero if this is a "first search") */
			current_index = (i + prev_index + 1) % PPLAY_MAX_HANDLES_NUM;

			/* If the xcon matches a valid entry (in a second search, it matches
			   only if it's a different session than the previous one)... */

			if ((playSessions[current_index].xcon == xcon) &&
				(playSessions[current_index].session_id != PPLAY_SESSION_ID_ILLEGAL) &&
				(current_index != prev_index)){

                stat = PlayGetFSMState (&(playSessions[current_index]), &internal_play_state);

				/* if the match is a running play session... */
				if ((stat == X_OK) && (internal_play_state == E_PLAY_INT_ST_RUNNING)) {
					/* NOTE: !!! if more than two programs run on the same connection and
					  code is called in a loop then it will run forever. */

					/* if a first search or a first match: item found, stop search... */
					/* NOTE: This condition could be removed, since it's always TRUE. */
					if ((prev_play_handle == PPLAY_HANDLE_ILLEGAL) || (temp_found_index == -1)) {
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
					if (prev_play_handle != PPLAY_HANDLE_ILLEGAL) {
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
        stat = PlayGetPlayHandle (&(playSessions[temp_found_index]), pPlay_handle);
		} else { /* No match: indicate error */
			stat = PPLAY_ERR_NOT_FOUND;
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


PUBFUNC XSTATUS PPlay_FindByDest(_in_  XLOCATOR  *pDest,
								 _out_ XULONG		*pNum_Play_handles,
								 _out_ PPLAY_HANDLE	*pPlay_handle_buf )
{
	XDEBUG_DEFINE_FUNC("Play_FindByDest")
	XSTATUS			stat;
	XSTATUS			lock_stat;

	PPLAY_HANDLE		*p = pPlay_handle_buf;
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

	for( num = 0, *pNum_Play_handles = 0; (stat == X_OK) && (num < PPLAY_MAX_HANDLES_NUM); num++ ) {
		if( PPLAY_SESSION_ID_ILLEGAL == playSessions[ num ].session_id ) {
			continue;
	}
		TYPE2STR_EAPI_XLOCATOR(pDest, src_str);
		TYPE2STR_EAPI_XLOCATOR(&playSessions[ num ].dest, dest_str);
		XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

		stat = XMW_LOCATOR_IsSame( pDest, &playSessions[ num ].dest, &is_same );

		XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same));

		if( (stat == X_OK) && (is_same == XTRUE) ) {
			stat = PlayGetPlayHandle(&playSessions[ num ], p);
			p++;

	if (stat == X_OK) {
				(*pNum_Play_handles)++;
				if( *pNum_Play_handles > PPLAY_MAX_NUM_OF_HANDLES_PER_DEST )	{
					PPlay_DebugDisplay();
					XDEBUG_ASSERT( PPLAY_MAX_NUM_OF_HANDLES_PER_DEST >= (*pNum_Play_handles) );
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


PUBFUNC XSTATUS PPlay_IsMRDVR(_in_ PPLAY_HANDLE play_handle,
							 _out_ XBOOL *is_mrdvr)
{

	XDEBUG_DEFINE_FUNC("PPlay_IsMRDVR")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;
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
PUBFUNC XSTATUS PPlay_IsAbrVod(_in_ PPLAY_HANDLE play_handle,
							 _out_ XBOOL *is_abrVod)
{

	XDEBUG_DEFINE_FUNC("Play_IsAbrVod")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	PPLAY_SESSION *this = XNULL;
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

/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
  State transition functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC void PPlayWaitRunState(_in_out_ PPLAY_SESSION *this)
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
	XDEBUG_DEFINE_FUNC("PPlayWaitRunState")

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
PRVFUNC void PPlayRunningState(_in_out_ PPLAY_SESSION *this)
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
	XDEBUG_DEFINE_FUNC("PPlayRunningState")

	XSTATUS stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	PPLAY_HANDLE play_handle;

	/* If the playback is not a review buffer, nor a preview, */
	/* update the viewed flag and last played program. 		   */

		/* Fetch handles assocated with the session. */

    if ((this -> is_preview == XFALSE) && (this -> is_mrdvr == XFALSE) &&
		(this ->is_abrVod == XFALSE) && (this->is_rbplayback == XFALSE ) ){

		handle_stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);
		stat = handle_stat;

		XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

		if (stat == X_OK)
		{
			stat=CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_VIEWED, XTRUE, XTRUE);

#ifdef XTVSER_FEATURE_OPERATOR_INITIATED_REMOTE_BOOKING
            {
                /*
                 * If content is booked by an operator,
                 * move the conent to user quoata and change it's expiry date to default on playback.
                 */
                XULONG booking_type = F_XBOOKING_TYPE_UNDEF;
                stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_TYPE,&booking_type);
                if((stat == X_OK) && ((booking_type & F_XBOOKING_TYPE_REMBOOK_OPERATOR_INITIATED) == F_XBOOKING_TYPE_REMBOOK_OPERATOR_INITIATED))
                {
                    stat=CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, (XULONG)XQUOTA_ID_USER, XTRUE);
                    stat=CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_MED, (XULONG)XCATALOG_EXP_DATE_DEFAULT, XTRUE);
                    /*Once the playback is done it is considered like other recorded events: DELETE , PREVENT DELETION ,RESUME / PLAY FROM START should be displayed.
                    Keep flag to be set to false once playback is done.*/
                    stat=CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_KEEP, XFALSE, XTRUE);
                }
            }
#endif
		}
		XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

		/* Free program and catalog handle. */
		if (handle_stat == X_OK)
		{
    	    XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		} /* If catalog update is needed. */
		XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
		/* old use of last view flag, for backward compatibility */
		if (stat==X_OK)
		{
            stat=XSETUP_SetLastPlayedProg(this -> prog_id);
		}
		XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    }
	/* Update led status. */
	if (stat==X_OK)
	{
        stat = PVR_SetLED ();
	}

	XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	/* Notify the PSC that playback started. */
	if (stat==X_OK)
	{
		/* Notify, indicating that this is the only play on the Xconn. */
        stat=PlaySendNotify (this, E_PSC_EVENT_PLAY_STARTED, XFALSE);

	}
	XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	if (stat==X_OK)
	{
		stat = PlayGetPlayHandle(this,(PPLAY_HANDLE*)&play_handle);

		XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

		if(stat == X_OK)
			stat = PLAYER_Notify(play_handle,this->player_unique_id,
						     PLAYER_EVENT_STATE_CHANGED,
						     PLAYER_SESSION_STATE_RUNNING,0);

		XDEBUG_MILESTONE_2( 0u,
			 "E_XPVR_NOTIFY_START_PLAY prog_id:%d, xcon:%d\n",
			 this ->prog_id, this -> xcon);

		/* Mark all other play sessions using the same Xconnection as "start msg sent". */
    }
	XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	/* Notify clients that Play has started on the Xconnection */
	/* (only once per Xconnection).							   */

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void PlayWaitStopState(_in_out_ PPLAY_SESSION *this)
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

	/* perform the actions that need to be done before a program is stopped ,if any */
    stat = PlayPrepareToStop (this);

	EXIT_ON_ERROR;

	/* Mark that we are stopping, not starting. */
	this -> has_been_stopped = XTRUE;



	/* Last playback on the xconnection - call the PANEL for stop. */
	stat = PANEL_Stop (this -> xcon, this -> stop_mode);

			XDEBUG_HIGH_REPORT_2(0u,"after calling panel stop xcon:%d, stat:%d \n", this -> xcon, stat);


	EXIT_ON_ERROR;

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayPrepareToStop(_in_ PPLAY_SESSION *this)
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
		XDURATION	last_position	= 0;	/* last play position - for storage in the catalog */

		/* If the session is not a review buffer, and it's not a preview play... */
		if ((this -> is_preview == XFALSE)&&(this -> is_mrdvr == XFALSE)&&(this->is_abrVod == XFALSE )&&(this->is_rbplayback==XFALSE))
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
			} else if (stat == PPLAY_ERR_NOT_RUNNING) {
				/* Ignore the case when playback was stopped before it actually started. */
				stat = X_OK;
			}

			/* Free the program and catalog handle. */
			if (handle_stat == X_OK) {
				XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
			}
			XDEBUG_HIGH_REPORT_3(0u,"Playback Stopped, play position updated: pid:%d,offset:%d,status:0x%x\n",
							this->prog_id, last_position, stat);
		}

		XDEBUG_HIGH_REPORT_2(0u,"Playback Stopped, RB-no catalog update:pid:%d, status:0x%x\n",
						this->prog_id, stat);
		return stat;
	}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayGetPosition(_in_ PPLAY_SESSION *this, _out_ XDURATION  *pPosition_in_ms)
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
				XDEBUG_ASSERT (stat == X_OK);
				break;
			default:
				stat = PPLAY_ERR_NOT_RUNNING;
				break;
		} /* switch */
	}
	return stat;
}
PUBFUNC XSTATUS PPlay_GetOffsetAndRecordTime(_in_ PPLAY_HANDLE play_handle,
                                            _out_ XLONG *pOffset,
                                            _out_ XTIME *pRecord_time)
{
    XDEBUG_DEFINE_FUNC("Play_GetOffsetAndRecordTime")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    PPLAY_SESSION *this = XNULL;   /* playback session object */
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
            stat = PPLAY_ERR_NOT_RUNNING;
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
/*----------------------------------------------------------------------------*/
PRVFUNC void PlayWaitReleaseState(_in_out_ PPLAY_SESSION *this)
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
		/* Search for another playback on the same xconnection */


		if (this->has_been_stopped == XFALSE) {
			XDEBUG_LOW_REPORT_0(0u,"Playback was stopped by E_PLAY_INP_ERROR\n");
			this -> has_been_stopped = XTRUE;
		}

		/* Set whether this is the last session on the xconnection. */


		if(stat == X_OK){

		/* Fetch handles assocated with the session. */
			handle_stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);
			stat = handle_stat;
		}

		/* Notify CA that playback was stopped. */
		if(stat == X_OK){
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
		if (handle_stat == X_OK) {
			XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		}

		/* If this is the last event on the xconnection then permit the xconnection's release. */
		if (stat==X_OK) {
			stat = PANEL_AllowRelease (this -> xcon);


		}
		XDEBUG_HIGH_REPORT_3(0u,"prog_id:%d, is_another_xconn:%d, stat:%d \n",
						this -> prog_id, is_another_xconn, stat);
		return;
	}

/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
PRVFUNC void PlayHandleEnded(_in_out_ PPLAY_SESSION *this)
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

	PPLAY_HANDLE play_handle;

        /* Fetch handles assocated with the session. */
        handle_stat = PlayGetProgramHandles (this, &cat_handle, &prog_handle);
        stat = handle_stat;

        XDEBUG_HIGH_REPORT_3(0u,"PlayGetProgramHandles cat_handle = %d, prog_handle = %d, stat = %d \n", cat_handle, prog_handle, stat);

	if((this->is_mrdvr == XFALSE) && (this->is_abrVod == XFALSE)){
		/* If required, set the internal status of the program to "not playing". */
		if (stat == X_OK) {
#if defined(XTVSER_FEATURE_SUPPORT_PLAY_IN_LIVE	)||defined(XTVSER_FEATURE_CSTREAMING_SUPPORT)
			stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle,E_XCATALOG_PROP_IS_LOCAL_PLAYBACK, XFALSE, XTRUE);
#else
			stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle,E_XCATALOG_PROP_PLAYING, XFALSE, XTRUE);
#endif
                        XDEBUG_HIGH_REPORT_1(0u,"CATALOG_SetPropBooleanInternal, stat = %d \n", stat);
		}
		if(stat == XSTATUS_ASYNCHRONOUS)
			stat = X_OK;

		/* If this is the last event on the Xconnection... */
   	 	if (stat==X_OK) {
			stat = PVR_SetStopPlayFileName(cat_handle, prog_handle, this -> xcon);
                        XDEBUG_HIGH_REPORT_2(0u,"PVR_SetStopPlayFileName, xconn = %d, stat = %d \n", this -> xcon, stat);

		/* Notify clients that playback has stopped. Also occurs if start fails. */
   		 }
	}

	if((this->is_rbplayback) && (this->pvr_rb_handle != RB_HANDLE_ILLEGAL ))
	{
            stat=RbSetStopPlayXconnId(this->pvr_rb_handle, this->xcon);
            XDEBUG_HIGH_REPORT_2(0u,"RbSetStopPlayXconnId, xconn = %d, stat = %d \n", this -> xcon, stat);
	}
	/* Notify the PSC that playback stopped. */
	if (stat==X_OK) {

			/* Notify, indicating that this is the only play on the Xconn. */
            stat=PlaySendNotify (this, E_PSC_EVENT_PLAY_ENDED, XFALSE);
            XDEBUG_HIGH_REPORT_2(0u,"PlaySendNotify, xconn = %d, stat = %d \n", this -> xcon, stat);
	}

	/* If this is the last session using the Xconnection... */
	if (stat==X_OK) {
		/* Notify clients that the Play session is destroyed. */
		stat = PlayGetPlayHandle(this,(PPLAY_HANDLE*)&play_handle);
                XDEBUG_HIGH_REPORT_2(0u,"PlayGetPlayHandle, xconn = %d, stat = %d \n", this -> xcon, stat);

		if(stat == X_OK) 
                {
			stat = PLAYER_Notify(play_handle,this->player_unique_id,
									PLAYER_EVENT_STATE_CHANGED,
									PLAYER_SESSION_STATE_NONE, this -> last_xcon_reason);
                        XDEBUG_HIGH_REPORT_2(0u,"PLAYER_Notify, xconn = %d, stat = %d \n", this -> xcon, stat);
                }
	}


	XDEBUG_HIGH_REPORT_2(0u,"playback ended prog_id:%d, stat:%d \n",	this -> prog_id, stat);

	/* release the entry - to be reused */
    PlayFree (this);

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

PRVFUNC STATUS PlayConvertXstatusToPstatus(XSTATUS stat)
/*!<
  \Description: Converts XSTATUS to STATUS
  \Parameters:
		 Xstat -XTV status.
  \Returns: STATUS.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PlayConvertXstatusToPstatus")
	STATUS Playerstat = PLAYER_STATUS_OK;

	switch(stat)
	{
		case XSTATUS_OK:
						 Playerstat = PLAYER_STATUS_OK;
						 break;
		case PPLAY_ERR_ALREADY_PLAYING:
						 Playerstat = PLAYER_ERROR_ENTRY_EXISTS_ALREADY;
						 break;
		case XSTATUS_PVR_NOT_ENABLED:
						 Playerstat = PLAYER_ERROR_NOT_INITIALIZED;
						 break;
		case PPLAY_ERR_NOT_FOUND:
						 Playerstat = PLAYER_ERROR_PROG_NOT_FOUND;
						 break;
		case PPLAY_ERR_PARAM_ERROR:
						 Playerstat = PLAYER_ERROR_BADPARAM;
						 break;
		case PPLAY_ERR_IN_TRANSITION:
		case PPLAY_ERR_NOT_RUNNING:
			 	Playerstat = PLAYER_ERROR_INCORRECT_STATE;
						 break;
		case TS_NOT_FOUND_IN_NETWORK:
				Playerstat = PLAYER_ERROR_TS_NOT_FOUND_IN_NETWORK;
						break;
		default:
			             Playerstat = PLAYER_ERROR_UNKNOWN;
	}
	return Playerstat;
}


/*===========================================================================*/
//PUBFUNC XSTATUS Play_FindByXcon(_in_  XCONNECTION xcon,
 //						_in_  PPLAY_HANDLE prev_play_handle,
	//					_out_ PPLAY_HANDLE * pplay_handle)
//{
	//XDEBUG_DEFINE_FUNC("Play_FindByXcon")

	//XSTATUS stat = X_OK;
  	//XSTATUS	lock_stat = X_ERROR;
	//E_PLAY_INT_STATES	internal_play_state = E_PLAY_INT_ST_NULL;
	/* internal state of current program */
	//int					prev_index = -1;
	/* pvr_index of the previous play handle in the array */

	//int					temp_found_index	= -1;
	/* pvr_index of the last object found - used when
													  searching for the first program, since this
													  should be the program which is in body state
													  (if there is such a program) */

	//int current_index = -1;
	/* current pvr_index inspected while searching the array */
	//int					i = 0;

	//if (pplay_handle == XNULL) {
	//	return X_ERROR;
	//}

	/* Lock the play module data. */
	//if (stat == X_OK) {
   //     lock_stat = PlayLock ();
	//	stat = lock_stat;
	//}



   /* There are two types of searches: a "first search", with no previous play handle,
	* and a "second search", where the previous search result is passed in as
	* prev_play_handle. A second search will match on a play session even if not
	* in running state.  A first search prefers a running play session, but if there
	* is no matching running play session, it will match on a non-running play session.
	*/

   /* For a second search, retrieve the pvr_index of the previous handle */
  // if ((stat == X_OK) && (prev_play_handle != PLAY_HANDLE_ILLEGAL)) {
//	   stat = PlayGetIndexFromHandle (prev_play_handle, &prev_index);
  // }

  // if (stat == X_OK) {

	//   *pplay_handle = PLAY_HANDLE_ILLEGAL;

	//   for (i=0; i < PPLAY_MAX_HANDLES_NUM; i++) {

			/* start searching at the pvr_index past the previous program (zero if this is a "first search") */
		//	current_index = (i + prev_index + 1) % PPLAY_MAX_HANDLES_NUM;

			/* If the xcon matches a valid entry (in a second search, it matches
			   only if it's a different session than the previous one)... */

		//	if ((playSessions[current_index].xcon == xcon) &&
		//		(playSessions[current_index].session_id != PLAY_SESSION_ID_ILLEGAL) &&
		//		(current_index != prev_index)){

        //        stat = PlayGetFSMState (&(playSessions[current_index]), &internal_play_state);

				/* if the match is a running play session... */
		//		if ((stat == X_OK) && (internal_play_state == E_PLAY_INT_ST_RUNNING)) {
					/* NOTE: !!! if more than two programs run on the same connection and
					  code is called in a loop then it will run forever. */

					/* if a first search or a first match: item found, stop search... */
					/* NOTE: This condition could be removed, since it's always TRUE. */
		//			if ((prev_play_handle == PLAY_HANDLE_ILLEGAL) || (temp_found_index == -1)) {
			//			temp_found_index = current_index;
			//			break;
			//		}
					/* ...but, if not a first search or first match, ignore this running playback. */
			//						} else {  /* not a running playback */
					/* if this is the first match, select this one. */
			//		if ((stat == X_OK) && (temp_found_index == -1)) {
			//			temp_found_index = current_index;
			//		}

					/* if this is a "second search" - stop searching. */
				//	if (prev_play_handle != PLAY_HANDLE_ILLEGAL) {
				//		break;
				//	}
					/* ...but continue searching for a better match (i.e. one that is running.) */
				//}
			//}
		//}
	//}



	/* If a match was found, set the play handle. */
	//if (stat == X_OK) {
	//if (temp_found_index != -1) {
	//stat = PlayGetPlayHandle (&(playSessions[temp_found_index]), pplay_handle);
	//} else { /* No match: indicate error */
	//	stat = PLAY_ERR_NOT_FOUND;
	//}
  // }

	/* Unlock the play module data. */
	//if (lock_stat == X_OK) {
	//	lock_stat = PlayUnlock ();
	//}

	//XDEBUG_HIGH_REPORT_4(0u,"result: xcon: %d, play handle:0x%x, previous play handle:0x%x, stat:%d \n",
	//				xcon, *pplay_handle, prev_play_handle, stat);
	//return stat;




//}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PlayGetIndexFromHandle(_in_ PPLAY_HANDLE play_handle,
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

	PPLAY_SESSION *play_session;

	stat = PlayGetFromPlayHandle(play_handle, &play_session);
	if (stat == X_OK) {
		*pIndex = play_session - &(playSessions[0]);
	}

	return stat;
}
#ifdef XTVSER_FEATURE_DRM_ABR_VOD
PUBFUNC XSTATUS PPlay_GetABRconfigParams(PPLAY_HANDLE play_handle, XCONN_EXT_INFO *xconn_ext_info) {

XSTATUS stat = X_OK;
PPLAY_SESSION *ppPlay_session;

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

		xconn_ext_info->INFO.abrvod_param.initial_playback_position = ppPlay_session->position_in_ms;
		xconn_ext_info->INFO.abrvod_param.delivery_type = ppPlay_session->delivery_type;
	}

return stat;
}
#endif

PUBFUNC XSTATUS PPlay_GetInitialPosition(_in_  PPLAY_HANDLE play_handle,
                 _out_  XBOOL * isResumed, _out_ XDURATION  *pPosition_in_ms)
{
    XDEBUG_DEFINE_FUNC("PPlay_GetInitialPosition")
    XSTATUS stat = X_OK;
    PPLAY_SESSION *this = XNULL;   /* playback session object */

    /* Fetch the Play session object to which the handle refers. */
    stat = PlayGetFromPlayHandle (play_handle, &this);

    if(stat == X_OK)
    {
        if(this->position_in_ms > 0)
        {
            *isResumed = XTRUE;
        }
        *pPosition_in_ms = this->position_in_ms;
    }
    XDEBUG_HIGH_REPORT_1(0u,"finished. pPosition_in_ms = %ld \n", *pPosition_in_ms);

    return stat;
}


PUBFUNC XSTATUS PPlay_isMANREC(PPLAY_HANDLE play_handle, XBOOL * isManRec){

	XSTATUS stat = X_OK;
	PPLAY_SESSION *ppPlay_session;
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

PUBFUNC XSTATUS PPlay_sessionisRB(PPLAY_HANDLE play_handle,XBOOL *isRB) {

	XSTATUS stat = X_OK;
	PPLAY_SESSION *ppPlay_session;

	*isRB = XFALSE;

	stat = PlayGetFromPlayHandle(play_handle,&ppPlay_session);

	if(stat == X_OK) {
		if(ppPlay_session->is_rbplayback== XTRUE) {
			*isRB = XTRUE;
		}
	}
	return stat;
}

PUBFUNC XSTATUS PPlay_GetStreamDefinitionType(PPLAY_HANDLE play_handle, XSTREAM_DEFINITION_TYPE *streamDefinitionType) {

    XSTATUS stat = X_OK;
    PPLAY_SESSION *this = XNULL;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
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

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PUBFUNC XSTATUS PPlay_GetLicense(
				_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{
	XDEBUG_DEFINE_FUNC("PPlay_GetLicense")

	XSTATUS 			stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	PPLAY_HANDLE			play_handle;
	PPLAY_SESSION 		*this;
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
		stat = PPlay_FindByXcon(xcon, PPLAY_HANDLE_ILLEGAL, &play_handle);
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

PUBFUNC XSTATUS PPlay_SetLicense(_in_  XCONNECTION xcon,
                                _in_ DRM_LICENSE_INFO *drm_info)
{
    XDEBUG_DEFINE_FUNC("PPlay_SetLicense")

    XSTATUS             stat = X_OK;
  	XSTATUS	            lock_stat = X_ERROR;
    PPLAY_HANDLE        play_handle;
    PPLAY_SESSION       *this;
    XBIGDATA              ldata;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;

    stat = PPlay_FindByXcon(xcon, PPLAY_HANDLE_ILLEGAL, &play_handle);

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
        XDEBUG_LOW_REPORT_0 ( 0u, " Updating license info");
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

PRVFUNC XSTATUS PlayHandleDrmLicenseChanged	( _in_ E_PSC_EVENT event,
												  _in_ PSC_EVENT_DATA *pEventData )
{

	XDEBUG_DEFINE_FUNC("PlayHandleDrmLicenseChanged")

	XSTATUS 			stat = X_OK;
	PPLAY_HANDLE			play_handle;
	XCONNECTION			play_xcon;
	XCONN_EXT_INFO 		xconn_ext_info = {0};
	XBOOL 				isRB = XFALSE;


	stat = PPlay_FindByProgram(pEventData->drm_license_data.prog_id,PPLAY_HANDLE_ILLEGAL,&play_handle);

	if (X_OK == stat)
	{
		stat = PPlay_GetXcon(play_handle,&play_xcon);
		XDEBUG_LOW_REPORT_2 ( 0u, "stat:%d play_xcon:%d", stat, play_xcon );
	}
	if(X_OK == stat)
	{
		PPlay_sessionisRB(play_handle,&isRB);
		XDEBUG_LOW_REPORT_2 ( 0u, "is part of RB stat:%d isRB:%d", stat, isRB );
	}

	if(XTRUE != isRB)
	{
        XDEBUG_LOW_REPORT_0 ( 0u, " Update license in catalog for current Playing event" );
        PPlay_SetLicense(play_xcon, &pEventData->drm_license_data.drm_info);

        XDEBUG_LOW_REPORT_0 ( 0u, "sending to core Notifcation:XMW_SetXconnExtendedInfo ");
		XMW_SetXconnExtendedInfo(play_xcon,DRM_LICENSE_EXT_INFO,&xconn_ext_info);
	}
	else
	{
		XDEBUG_LOW_REPORT_0( 0u, "not updating the core about license change");
	}
	return stat;
}

#endif
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
PUBFUNC XSTATUS PPlay_GetFusionVfileLocator(_in_  XCONNECTION xcon,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
{

    XDEBUG_DEFINE_FUNC("PPlay_GetFusionVfileLocator")
    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    PPLAY_HANDLE        play_handle;
    PPLAY_SESSION       *this;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;
    XCDATA              vfile_data;
    XBOOL               is_fusion_rec = XFALSE;
    do
    {
        if(NULL == xconn_ext_info->INFO.program.prog_info.fusion_vfile_locator)
        {
            stat = XSTATUS_PARAM_ERROR;
            break;
        }
        if ( stat == X_OK )
        {
            stat = PPlay_FindByXcon(xcon, PPLAY_HANDLE_ILLEGAL, &play_handle);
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
        if(stat==X_OK)
        {
            stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FUSION_RECORDING, &(is_fusion_rec));
        }
        XDEBUG_LOW_REPORT_3 ( 0u, "catalog handle:%d prog_handle:%d is_fusion_rec:%d", cat_handle, prog_handle,is_fusion_rec);
        if((stat==X_OK) && (is_fusion_rec==XTRUE))
        {
            vfile_data.data = xconn_ext_info->INFO.program.prog_info.fusion_vfile_locator;
            vfile_data.length = FUSION_VFILE_LOCATOR_LEN;
            stat = XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_FUSION_VFILE_LOCATOR,&vfile_data);
            XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
            if(stat == X_OK)
            {
                XDEBUG_LOW_REPORT_1 (0u, "vfile:%s", vfile_data.data );
            }
        }
        if (lock_stat == X_OK)
        {
            lock_stat = PlayUnlock ();
            if (stat == X_OK)
            {
                stat = lock_stat;
            }
        }
    }while(0);
    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
    return stat;
}


PUBFUNC XSTATUS PPlay_GetFusionFileDuration(_in_  XCONNECTION xcon,
                _out_ XDURATION*       duration)
{

    XDEBUG_DEFINE_FUNC("PPlay_GetFusionFileDuration")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    PPLAY_HANDLE        play_handle;
    PPLAY_SESSION       *this;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;

    do
    {
        if ( stat == X_OK )
        {
            stat = PPlay_FindByXcon(xcon, PPLAY_HANDLE_ILLEGAL, &play_handle);
        }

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

        if(stat==X_OK)
        {
            stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_DURATION, (XULONG *) duration);
        }

        XDEBUG_LOW_REPORT_3 ( 0u, "catalog handle:%d prog_handle:%d duration:%lu", cat_handle, prog_handle,*duration);

        if (lock_stat == X_OK)
        {
            lock_stat = PlayUnlock ();
            if (stat == X_OK)
            {
                stat = lock_stat;
            }
        }
    }while(0);

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    return stat;
}
#endif

/*Getting the content encryption type property for the catalog entries while playback*/
PUBFUNC XSTATUS PPlay_GetEncryptionType(_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{

    XDEBUG_DEFINE_FUNC("PPlay_GetEncryptionType")

        XSTATUS             stat = X_OK;
        XSTATUS             lock_stat = X_ERROR;
        PPLAY_HANDLE         play_handle;
        PPLAY_SESSION        *this;
        XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
        XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;

    XCONTENT_ENCRYPTION_TYPE encryption_type = XCONTENT_ENCRYPTION_TYPE_UNDEF;

    if ( stat == X_OK )
	{
		stat = PPlay_FindByXcon(xcon, PPLAY_HANDLE_ILLEGAL, &play_handle);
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

