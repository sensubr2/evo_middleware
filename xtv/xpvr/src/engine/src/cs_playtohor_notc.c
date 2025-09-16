/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: 			content streaming XTV plug-in
  Originated by  	:        	On  : 15/06/2013
  $Version      	:
  $$From			:
  $$By				:
  ==============================================================================
  \Implementation Details:
   		This module is responsible for management of the PSC actions done for streaming
   		the recorded content passing to companion device via pass through mode(without encryption).
   		The number of sessions supported by content streaming
   		must be equal to the number of companion devices supported
   		by the STB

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
#include "pvr.h"
#include "tv_core.h"
#include "record.h"
#include "cs_playtohor_notc.h"
#include "pvp_cs_playtohor_notc.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"
#include "uplayer.h"
#include "uplugin.h"
#include "content_util.h"
#include "apicontext.h"
#include "xca.h"
#include "live.h"
#include "rb.h"
#include "psc_rcm.h"
#ifdef XTVSER_FEATURE_XADS
#include "dsm_api.h"
#endif

/******************************************************************************\
  \Macros
\******************************************************************************/

#define STREAM_LOCK()	{\
				if (stat == X_OK) \
				{\
					lock_stat = StreamingLock ();\
					stat = lock_stat;\
				}\
				}

#define STREAM_UNLOCK() {\
				if (lock_stat == X_OK)\
				{\
					lock_stat = StreamingUnlock ();\
					if (stat == X_OK) \
					{\
						stat = lock_stat;\
					}\
				}\
			}

/* Parts of a message sent to the transfer Module */
#define CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MSG_TYPE XTYPE           	/* The TYPE of message being sent to the content streaming session */
#define CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INSTANCE_HANDLE info.l[1] 	/* The ID of the Transfer session to content streaming the message */
#define CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MSG_FSM_INPUT info.s[1]  	/* The input to be sent to the the content streaming session's FSM */


/******************************************************************************\
  \Definitions
\******************************************************************************/

/* Possible state machine inputs */
typedef enum E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_ {

	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_NEW_REQUEST,				/* Start new content streaming functionality */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_RCM_ACQUIRE_RESOURCES,		/* Call RCM to allocate resources for content streaming (CODEC)*/
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_RCM_RESOURCES_ACQUIRED,	/* Resources for content streaming (CODEC) acquired */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_WAIT_FOR_RETRY,			/* Resources are not available so wait for resources to be available again */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_RETRY_RESOURCE_ALLOCATION,	/* From RCM the resources becomes available and now PVR can retry the resource allocation */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_PANEL_CONFIGURED,			/* Panel configured successfully and move to run state */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_RUNNING,					/* Callback for run request received and entered in to RUNNING state*/
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_STOP_REQUEST,				/* Stop the content streaming activity. Request core to stop the xconnection */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_STOPPED,					/* Callback for stop request received and proceed to free the xconnection */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_WARNING,					/* Warning raised */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_OFFSET_REACHED,			/* Either beginning of file or end of file reached */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_RELEASED,					/* content streaming XCONNECTION released and core callback received */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_FATAL						/* Last/invalid input */

} E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INPUT;

/* Content streaming FSM states */
typedef enum E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_ {

	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_NONE,					/* Default state */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_STARTING,				/* Create RCM job and move to ALLOCATING RESOURCES  */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_ALLOCATING_RESOURCES,	/* Call RCM to allocate resources once allocated move to xconnection configuring state */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_WAIT_FOR_RCM_RETRY,		/* Resource allocation failed and waiting for RCM to retry the use case once resource is available */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_CONFIGURING,			/* Request panel to configure xconnection and move to wait for core callback */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_STARTING_RUN,			/* After panel configuration is success proceed to panel run and wait for panel run callback */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_RUNNING,				/* Received callback for RUN request and entered in to RUN state */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_FATAL,					/* Received some error from core (irrecoverable) */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_STOPPING,				/* Stop request received ask core to stop the xconnection */
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_RELEASING,				/* Stop completed ask core to free the xconnection */

} E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_STATES;

/* Content streaming structure */
typedef struct CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION_ {
	XBOOL				IsInUse;				/* Whether the module is active or not */
	XPROGRAM_ID		src_prog_id;			/* Program ID of recording which is going to be streamed to CD */
	XPROGHANDLE		prog_handle;			/* To avoid fetching every time from cataog, store it permenantly */
	XCATHANDLE			cat_handle;				/* Same as above */
	XCHAR				file_name [PSC_MAX_FILE_NAME];					/* Full path of the file to be streamed to CD */
	XUCHAR      			full_path_name [XFILE_FULL_PATH_NAME_MAX_LEN]; 	/* playback full path name (including drive letter) */
	XPVR_DRIVE_HANDLE 	drive_handle;
	CONTEXT_ID			context_id;				/* To which companion device the content should be streamed to */
	XCONNECTION		xcon;					/* XCONNECTION ID of content streaming chain */
//	PSC_RCM_JOB_HANDLE	job_handle;				/* RCM job handle */
	XHANDLE				fsm;					/* Handle to content streaming state machine */
	PLAYER_STOP_MODE	stop_mode;				/* After playback is ended how the presentation should be */
	XLOCATOR			src;					/* Source locator of source program ID */
	XLOCATOR			dest;					/* Destination locator */
	XCONNID			con_id;					/* RCM connection ID for content streaming job */
	LONG				unique_id;				/* Unique ID passed */
	LONG				stop_error;
	PLAYER_ERROR_REASON	player_reason;
} CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION;



/* Message TYPEs sent to Transcode Sessions (as of writing, there is only one: FSM Input) */
typedef enum E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MSG_TYPE_ {
	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MSG_TYPE_FSM = E_PSC_NOTIFIY_INTERNAL_PLAYTOHORIZONTAL_MODULE_RANGE_START   /* message containing FSM input */
} E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MSG_TYPE;


/******************************************************************************\
  \Function prototypes
\******************************************************************************/

PRVFUNC STATUS StreamingStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* pHandle);
PRVFUNC STATUS StreamingStartNew (_in_ CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this );
PRVFUNC STATUS StreamingAllocateNew (_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION **ppNew_Streaming_session, _out_ XBOOL *pIs_new );
PRVFUNC XSTATUS StreamingInitializeEntry( _in_ CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this);
PRVFUNC STATUS StreamingStop ( _in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error);
PRVFUNC XSTATUS StreamingFree(_in_ CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION * this);
PRVFUNC XSTATUS StreamingLock(void);
PRVFUNC XSTATUS StreamingUnlock(void);
PRVFUNC XSTATUS StreamingHandleXconnChanged(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS StreamingSendMessage(_in_  XMSG *pMsg);
PRVFUNC XSTATUS StreamingFSMInput(	_in_ CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION * this,	_in_ E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INPUT fsm_input, _in_ XBOOL is_async);
//PRVFUNC	void StreamingCreateRCMJob (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this);
//PRVFUNC	void StreamingAllocateResources (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this);
PRVFUNC	void StreamingConfigureConnection (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this);
//PRVFUNC	void StreamingWaitForRCMToRetry (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this);
PRVFUNC	void StreamingRunConnection (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this);
//PRVFUNC void StreamingHandleErrorOnConfiguring  (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this);
PRVFUNC	void StreamingHandleRunning (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this);
PRVFUNC	void StreamingHandleStopRequest (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this);
PRVFUNC void StreamingHandleFatalErrorInRun (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this);
PRVFUNC	void StreamingReleaseConnection (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this);
PRVFUNC	void StreamingCleanup (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this);
PRVFUNC STATUS StreamingConvertXstatusToPstatus(XSTATUS Xstat);
PRVFUNC XSTATUS StreamingTurnHDDOn(CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION * this);
PRVFUNC XSTATUS StreamingTurnHDDOff (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this );

/* File name */
XDEBUG_DEFINE_FILE("CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING", PVR)

/*----------------------------------------------------*/
/*  Unified player plug-in functions */
/*----------------------------------------------------*/
PRVFUNC STATUS StreamingStart 	(_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ PLAYER_SESSION_HANDLE* pHandle);
PRVFUNC STATUS StreamingStop 	(_in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error);


/******************************************************************************\
  \Static variables
\******************************************************************************/



/* Content streaming state machine */
static FSM_ENTRY Cs_Play2H_NoTc_Entries[] = {

	E( 	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_NONE,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_NEW_REQUEST,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_CONFIGURING,
		(FSM_ACTION) StreamingConfigureConnection ),

	E(	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_CONFIGURING,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_PANEL_CONFIGURED,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_STARTING_RUN,
		(FSM_ACTION) StreamingRunConnection ),

	E(	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_STARTING_RUN,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_FATAL,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_FATAL,
		(FSM_ACTION) StreamingHandleFatalErrorInRun ),

	E(	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_STARTING_RUN,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_RUNNING,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_RUNNING,
		(FSM_ACTION) StreamingHandleRunning ),

	E(	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_RUNNING,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_STOP_REQUEST,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_STOPPING,
		(FSM_ACTION) StreamingHandleStopRequest ),

	E(	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_FATAL,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_STOP_REQUEST,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_RELEASING,
		(FSM_ACTION) StreamingReleaseConnection ),

	E( 	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_RUNNING,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_FATAL,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_FATAL,
		(FSM_ACTION) StreamingHandleFatalErrorInRun ),

	E(	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_STOPPING,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_STOPPED,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_RELEASING,
		(FSM_ACTION) StreamingReleaseConnection ),

	E(	E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_RELEASING,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_RELEASED,
		E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_NONE,
		(FSM_ACTION) StreamingCleanup ),
};


/* content streaming sessions */
static 	CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION 	StreamingSession[CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MAX_SESSIONS];
static	XLONG				NoOfSessionsInUse = 0;

/*	Module initialization variable */
static XBOOL IsModuleInitialized = XFALSE;

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS CS_Play2Hor_NoTranscoding_Init(void)
{
	XDEBUG_DEFINE_FUNC("CS_Play2Hor_NoTranscoding_Init")
	XSTATUS 				stat = X_OK;
  	FSM_INIT				init; /* FSM initialization structure */
	int						i;
	PLAYER_PLUGIN_PARAMS 	player_parm = {NULL};

	XDEBUG_HIGH_REPORT_0(0u,": Start");

	if(IsModuleInitialized==XFALSE)
	{
	  	/* Initialize the entire content streaming instances to null values. */
	  	memset(StreamingSession, 0, sizeof(CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION) * CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MAX_SESSIONS);
		/* Set the common parts of the FSM Initialization for all content streaming Sessions. */
		memset( &init, 0, sizeof(FSM_INIT));

		init.num_entries  = XELEMENTS(Cs_Play2H_NoTc_Entries);
		init.entries      = Cs_Play2H_NoTc_Entries;
		strcpy (init.name, "PLAY2HNOTRANSCODE" );

	  	for (i = 0; i < CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MAX_SESSIONS; i++) {
	  		init.data = (void *)(&(StreamingSession[i]));
	  		StreamingSession[i].fsm = FSM_Init(&init);
	  	}

		NoOfSessionsInUse = 0;
		if(stat == X_OK)
		{
			/*Register the content streaming plugin with unfied player*/
			player_parm.fp_player_start = StreamingStart;
			player_parm.fp_player_stop = StreamingStop;
			stat = (XSTATUS)PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_PLAY_TO_HORIZONTAL_DEVICE, &player_parm );
		}

		if(stat==X_OK/*PLAYER_STATUS_OK*/)
		{
			IsModuleInitialized = XTRUE;
		}

		XDEBUG_LOW_REPORT_2 (0u, "ModuleInitialized:%d stat:%d", IsModuleInitialized, stat );

	}
	else
	{
		XDEBUG_ERROR_0(0u,"content streaming module is already initialized");
		stat=XSTATUS_OK;
	}
	XDEBUG_HIGH_REPORT_1(0u,": End Stat:%d", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CS_Play2Hor_NoTranscoding_Term( _in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason )
{
	XDEBUG_DEFINE_FUNC("CS_Play2Hor_NoTranscoding_Term")

	XULONG	  ticksPerTenthSec = 0;
	XBOOL	  PendingStop = XTRUE;
	XSTATUS   stat		 = X_OK;
	XUSHORT   i = 0;
	ULONG		StopReason=PLAYER_ERROR_REASON_USER_REQUESTED;
	if(IsModuleInitialized == XTRUE)
	{
		ticksPerTenthSec = X_NDS_OS_Time_Tick_Per_Sec() / 10;

		/* Issue stop orders for all content streaming sessions, and wait until all have stopped. */
		while (PendingStop == XTRUE)
		{
			PendingStop = XFALSE;
			for (i = 0 ; i < CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MAX_SESSIONS; i++)
			{
				if(StreamingSession[i].IsInUse)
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
					StreamingStop((PLAYER_SESSION_HANDLE)&StreamingSession[i], PLAYER_STOP_MODE_DEFAULT, StopReason);

					XDEBUG_LOW_REPORT_1(0u,"Stopping content streaming session = %d ", &StreamingSession[i]);
			  	}
			}
			if(PendingStop == XTRUE)
				X_NDS_OS_Time_Delay(ticksPerTenthSec);
		}

		if(IsTerm==XTRUE)
		{
			/*Unregister the content streaming plugin with unfied player*/
			if(stat == X_OK)
			   stat = (XSTATUS)PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_PLAY_TO_HORIZONTAL_DEVICE);


			/* Clear finite state machines for all content streaming sessions. */
			for( i = 0; i < CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MAX_SESSIONS; i++ )
			{
				if( 0 != StreamingSession[ i ].fsm ) {
				   FSM_Term( StreamingSession[ i ].fsm );
				   StreamingSession[ i ].fsm = 0;
				}
			}
			if(stat == X_OK)
			{
				NoOfSessionsInUse = 0;
				IsModuleInitialized = XFALSE;
			}
		}

		XDEBUG_LOW_REPORT_1(0u,"content streaming module is terminated with status =   %d",stat);
	}
	else
	{
		XDEBUG_ERROR_0(0u,"Module is already terminated");
		stat = X_OK;
	}

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS CS_Play2Hor_NoTranscoding_DebugDisplay(void)
{
	XDEBUG_DEFINE_FUNC("CS_Play2Hor_NoTranscoding_DebugDisplay")
	XSTATUS stat 	=	XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_OK;
	int		i;
	XUSHORT	tc_state;

	/* Lock the content streaming module data. */
	STREAM_LOCK();

	XDEBUG_LOW_REPORT_0(0u,"========== content streaming sessions =========\n");

	/* Print session count. */
	XDEBUG_LOW_REPORT_1(0u, "Sessions in use: %d\n", NoOfSessionsInUse );
	XDEBUG_LOW_REPORT_0(0u,"======================================\n");

	/* Print information on each valid session. */
	for (i=0; i<CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MAX_SESSIONS; i++) {
		if (StreamingSession[i].IsInUse) {

			/* get state from the FSM */
			if (stat == X_OK) {
				stat = FSM_GetState (StreamingSession[i].fsm, (XUSHORT*)&tc_state);
			}

			/* Print the session information. */
			XDEBUG_LOW_REPORT_4 (0u, "%d) handle[%d] state [%d] prog_id:%d\n", i, &StreamingSession[i], tc_state, StreamingSession[i].src_prog_id);
		}
	}

	XDEBUG_LOW_REPORT_0(0u,"======================================\n");

	STREAM_UNLOCK();
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CS_Play2Hor_NoTranscoding_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
{
	XDEBUG_DEFINE_FUNC("CS_Play2Hor_NoTranscoding_Notify")

  	XSTATUS	stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;

	/* Lock the content streaming module data. */
	STREAM_LOCK();

	if (stat == X_OK) {
		/* Pass notification to the appropriate function according to type of change */
		switch (event) {
			case  E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_CREATED:
			case  E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_DESTROYED:
			case  E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_START:
			case  E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_STOPPED:
			case  E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_WARNING:
			case  E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_ERROR:
 			case  E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_BOF:
			case  E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_EOF:
            	stat = StreamingHandleXconnChanged (event, pEventData);
				break;
			default:
				break;
  		} /* switch */
	}

	/* Unlock the content streaming module data. */
	STREAM_UNLOCK();

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CS_Play2Hor_NoTranscoding_ReceiveMsg (_in_  XMSG *msg)
{
	XDEBUG_DEFINE_FUNC("CS_Play2Hor_NoTranscoding_ReceiveMsg")

  	XSTATUS	stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
  	CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this = XNULL; /* Transcode session to receive the message */

	/* lock the content streaming module data */
	STREAM_LOCK();

	this = (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *)msg ->CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INSTANCE_HANDLE;

	/* Dispatch the message to the appropriate handler. */
	if (stat == X_OK)
	{
  		switch (msg ->CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MSG_TYPE)
		{
			case E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MSG_TYPE_FSM:
				stat = StreamingFSMInput (this, msg ->CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MSG_FSM_INPUT, XFALSE);
				break;
			default:
				XDEBUG_ASSERT_ZERO ("Unknown message type");
				break;
  		}
	}

	STREAM_UNLOCK();

  	return stat;
}



PUBFUNC XBOOL CS_Play2Hor_NoTranscoding_IsInUse (_in_ XCONNECTION xconn )
{
	XDEBUG_DEFINE_FUNC("CS_Play2Hor_NoTranscoding_IsInUse")

	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	XUCHAR		indx;

	/* lock the transcode module data */
	STREAM_LOCK();

	/* locate object according to program id */
	for (indx = 0; indx < CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MAX_SESSIONS; indx ++)
	{
		if(StreamingSession[indx].IsInUse && (StreamingSession[indx].xcon ==xconn))
		{
			STREAM_UNLOCK();
			return XTRUE;
		}
	}


	STREAM_UNLOCK();
	return XFALSE;
}

PUBFUNC XSTATUS CS_Play2Hor_NoTranscoding_GetInfo(
				_in_  XCONNECTION xconnection,
				_in_  XCONN_EXT_INFO_TYPE xcon_type,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{
	XSTATUS stat = X_OK;
	CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this = XNULL;
	XUCHAR		index;
	XCATHANDLE pvr_cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL is_pdl = XFALSE;
	XBOOL is_mannual_record = XFALSE;
	XBOOL is_sfrb = XFALSE;
	XDATA  asset_id;
	XLOCATOR_EVENT	event_locator;
	XBOOL			valid_event_id = XFALSE;
	MW_EVENT_REF mw_evt_ref;
	XSTATUS		lock_stat = X_ERROR;

	XDEBUG_DEFINE_FUNC("CS_Play2Hor_NoTranscoding_GetInfo")

	/* lock the transcode module data */
	STREAM_LOCK();

		/* locate object according to program id */
	for (index = 0; index < CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MAX_SESSIONS; index ++)
	{
		if(StreamingSession[index].IsInUse && (StreamingSession[index].xcon==xconnection))
		{
			this = &StreamingSession[index];
		}
	}

	if(this==NULL)
	{
		stat = XSTATUS_NO_MATCH;
	}

	if(stat==X_OK)
	{
		stat = PVR_GetCatalogHandle(&pvr_cat_handle);
	}

	if(stat == X_OK)
		stat = XCATALOG_FindById(pvr_cat_handle,&src_prog_handle,this->src_prog_id);

	if(stat == X_OK)
		stat = XCATALOG_GetPropBool(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&is_pdl);


	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_SOURCE_CONTENT_TYPE))
	{
		if(stat == X_OK)
			stat = XCATALOG_GetPropBool(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_MANUAL_RECORD,&is_mannual_record);

		if(stat == X_OK)
			stat = CATALOG_IsSaveRequestFromRB(pvr_cat_handle, src_prog_handle,&is_sfrb);

		if(stat == X_OK)
		{
			if(is_pdl)
			{
				xconn_ext_info->INFO.transcode.content_type = CONTENT_TYPE_PDL;
			}
			else if (is_mannual_record)
			{
				xconn_ext_info->INFO.transcode.content_type = CONTENT_TYPE_TBR;
			}
			else if (is_sfrb)
			{
				xconn_ext_info->INFO.transcode.content_type = CONTENT_TYPE_RB;
			}
			else
			{
				xconn_ext_info->INFO.transcode.content_type = CONTENT_TYPE_EBR;
			}

		}
	}

	if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_SOURCE_CONTENT_INFO))
	{
		if(is_pdl)
		{
			if((xconn_ext_info->INFO.transcode.content_info.asset_id.data)!=NULL)
			{
				asset_id.data = xconn_ext_info->INFO.transcode.content_info.asset_id.data;
				stat = XCATALOG_GetPropData(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_XTV_S_ASSET_ID,&asset_id);
				xconn_ext_info->INFO.transcode.content_info.asset_id.length = asset_id.length;
			}
			else
			{
				stat = XSTATUS_NULL_POINTER;
			}
		}
		else if(stat == X_OK)
		{
			stat = CATALOG_GetEventRef(pvr_cat_handle,src_prog_handle,&event_locator);
			if(stat == X_OK)
			{
				stat = XMW_LOCATOR_EVENT_Read(&event_locator,&valid_event_id,&mw_evt_ref);
				xconn_ext_info->INFO.transcode.content_info.event_ref = mw_evt_ref;
			}
		}
	}

	STREAM_UNLOCK();

	return stat;
}

/*==============================================================================*/
/*								Local functions 								*/
/*==============================================================================*/

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS StreamingStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* pHandle)
{
	XDEBUG_DEFINE_FUNC("StreamingStart")

	XSTATUS 			stat = X_OK;
	XSTATUS 			lock_stat = X_ERROR;
	CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION 	*pStreamingSession = XNULL; /* the content streaming session object */
	XBOOL				is_new = XFALSE; /* whether this is a new content streaming or not */
	XULONG				play_count=0;
	*pHandle = (PLAYER_SESSION_HANDLE)CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_HANDLE_ILLEGAL;

	/* lock the content streaming module data */
	STREAM_LOCK();

	XDEBUG_LOW_REPORT_1(0u,"Enter with UP unique id: %d\n",st_param->unique_id);

	/* Allocate a new content streaming session. */
	if (stat == X_OK) {
		stat = StreamingAllocateNew (st_param, &pStreamingSession, &is_new);
		if (stat == X_OK)
		{
			*pHandle = (PLAYER_SESSION_HANDLE)pStreamingSession;
		}
		XDEBUG_LOW_REPORT_3(0u,"is_new: %d, session_id:%lu, stat: %d\n",is_new,*pHandle,stat);
	}

	/* Start the playback */
	if(stat==X_OK)
	{
		if(is_new==XTRUE)
	{
		stat = StreamingStartNew(pStreamingSession);

		if((stat==XSTATUS_OK)||(stat==XSTATUS_ASYNCHRONOUS))
		{
			stat = XCATALOG_GetPropNumber(pStreamingSession ->cat_handle, pStreamingSession->prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, &play_count );

			XDEBUG_LOW_REPORT_3 (0u, "Before update prog_handle:%d play_count:%d stat:%d", pStreamingSession->prog_handle, play_count, stat );

			if(stat==XSTATUS_OK)
			{
				play_count ++;
				stat = XCATALOG_SetPropNumber (pStreamingSession->cat_handle, pStreamingSession->prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, play_count );
				XDEBUG_LOW_REPORT_3 (0u, "After update prog_handle:%d play_count:%d stat:%d", pStreamingSession->prog_handle, play_count, stat );
			}
			StreamingTurnHDDOn(pStreamingSession);
			XDEBUG_LOW_REPORT_0 ( 0u, "Content streaming start process started" );
		}
		else
		{
			if(pStreamingSession ->xcon !=XCONNECTION_INVALID)
			{
				PANEL_CS_Play2Hor_NoTranscoding_StopStreaming(pStreamingSession->xcon, pStreamingSession->stop_mode, 0);
				PANEL_AllowRelease(pStreamingSession->xcon);
			}

			StreamingFree(pStreamingSession);

			XDEBUG_LOW_REPORT_1 (0u, "Failed to start content streaming %d", stat );
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_0 (0u, "content streaming is already running" );
		stat = CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_ERR_ALREADY_RUNNING;
	}
	}

	STREAM_UNLOCK();
	return StreamingConvertXstatusToPstatus(stat);
}


/*----------------------------------------------------------------------------*/
PRVFUNC STATUS StreamingStartNew (_in_ CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this )
{
	XDEBUG_DEFINE_FUNC("StreamingStartNew")

	XSTATUS 		stat = X_OK;
	XCATHANDLE 	 	cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE 	prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL			is_entitled = XFALSE;
#ifdef XTVSER_FEATURE_IS_PAIRED_CHECK
	XBOOL			is_paired=XFALSE;
#endif
	XCDATA			xcdata_src;

	/*Get pvr catalog handle*/
	if(stat == X_OK)
	{
		stat = PVR_GetCatalogHandle(&cat_handle);
	}

	/* Get program handle */
	if(stat == X_OK)
	{
		stat = XCATALOG_FindById (cat_handle,&prog_handle,this->src_prog_id);
	}

	this ->prog_handle = prog_handle;
	this ->cat_handle = cat_handle;

	/*check if user is entiteld to use xtv-if not , don't content streaming */
	if (stat == X_OK)
	{
		stat = PSCCA_IsXTVEntitled (&is_entitled);
	}
#ifdef XTVSER_FEATURE_IS_PAIRED_CHECK
	if (stat==X_OK)
	{
		/*Check if card is paired*/
		stat=PSCCA_IsPaired(&is_paired);
	}
	if ((stat==X_OK) && ((is_entitled == XFALSE) || (is_paired == XFALSE)))
#else
	if ((stat == X_OK) && (is_entitled == XFALSE))
#endif
	{
		stat = CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_ERR_XTV_NOT_ENTITLED;
	}
    else if (stat == E_XCA_NO_CARD)
	{
		stat = CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_ERR_XTV_NOT_ENTITLED;
	}

	if(stat==X_OK)
	{
		stat=CATALOG_GetProgramFileName (cat_handle, prog_handle, this->file_name);
		if(stat==XCATALOG_ERR_FILE_DOESNT_EXIST)
		{
			XDEBUG_LOW_REPORT_1 (0u, "File [%s] doesn't exists", this->file_name );
		}
	}
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	if(stat==X_OK)
	{
		stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FULL_FILE_PATH, this->full_path_name);
		if (stat != X_OK)
		{
			XDEBUG_LOW_REPORT_1(0u,"error while getting E_XCATALOG_PROP_FULL_FILE_PATH, stat = %d\n", stat );
		}
	}
#endif

	if(stat==X_OK)
	{
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
		xcdata_src.data   = this ->full_path_name;
		xcdata_src.length = strlen((char *)(this ->full_path_name));
		XDEBUG_LOW_REPORT_1(0u,"Start playback with file name %s", this ->full_path_name);
#else
		xcdata_src.data   = this -> file_name;
		xcdata_src.length = strlen((char *)(this -> file_name));
		XDEBUG_LOW_REPORT_1(0u,"Start playback with file name %s", this ->file_name);
#endif
	}

	/* Create the source locator based on the file name. */
	if (stat==X_OK)
	{
		stat = XMW_LOCATOR_MakeFile (XCDATA_MakeConst(&xcdata_src), XFILE_OPEN_MODE_LINEAR_APPEND, &this->src);
	}


	if(stat==X_OK)
	{
		stat = XMW_LOCATOR_MakeContext(this->context_id,&this->dest);
	}

	this->con_id = E_XCONNID_PLAY_TO_HORIZONTAL;

	if(stat==X_OK)
	{
		StreamingFSMInput(this, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_NEW_REQUEST,XTRUE);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS StreamingAllocateNew (_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION **ppNew_Streaming_session, _out_ XBOOL *pIs_new )
{
	XDEBUG_DEFINE_FUNC("StreamingAllocateNew")

	XSTATUS	stat = X_OK;
	int i = 0;
	int new_index = -1;  /* index of the new object */
	int old_index = -1;  /* index of the old object (if found) */
	XPROGRAM_ID	src_prog_id = XPROGHANDLE_ILLEGAL;

	/*Get source program id from source content id*/
	if (stat == X_OK)
	{

		stat = (XSTATUS)CU_GetContentReference(st_param->content_id,CU_GET_REF_TYPE_PROGRAM_ID,(void*)&src_prog_id, sizeof(XPROGRAM_ID));

		XDEBUG_LOW_REPORT_2(0u,"content streaming source prog ID: %d and stat: %d", src_prog_id,stat);
	}

	/*
	   Find a free entry in content streaming instance list and check if the requested content streaming
	   exists already
	   new_index is free entry
	   old_index is matching content streaming entry
	*/
	if(stat == X_OK)
	{
		for (i=0; i < CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MAX_SESSIONS; i++)
		{
			if (StreamingSession[i].IsInUse==XFALSE)
			{
				if (new_index == -1)
				{
					new_index = i;
				}
			}
			else if((StreamingSession[i].src_prog_id == src_prog_id)&&\
						(StreamingSession[i].context_id == st_param->context_id))
			{
				old_index = i;
				break;
			}

		}
	}

	XDEBUG_LOW_REPORT_3 ( 0u, "NewIndex:%d OldIndex:%d stat:%d", new_index, old_index, stat );
	if (stat == X_OK)
	{
		/* if there was no content streaming entry matching */
		if (old_index == -1)
		{
			/* If there is no free slot for a new session return error. */
			if (new_index == -1)
			{
				stat = CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_ERR_NOT_FOUND;
			}
			else
			{
				/* Allocate a new session and initialize its members */
				StreamingSession[new_index].IsInUse = XTRUE;
				*pIs_new = XTRUE;

				/*Initialize the session to default values*/
				stat = StreamingInitializeEntry ( &StreamingSession[new_index] );
				if(stat == X_OK)
				{
					XDEBUG_LOW_REPORT_3 ( 0u, "[***]src_prog_id:%d unique_id:%d context_id:%d", src_prog_id, st_param->unique_id, (CONTEXT_ID)st_param->context_id );
					StreamingSession[new_index].src_prog_id = src_prog_id;
					StreamingSession[new_index].unique_id = st_param->unique_id;
					StreamingSession[new_index].context_id = (CONTEXT_ID)st_param->context_id;
				}
				else
				{
					StreamingSession[new_index].IsInUse = XFALSE;
					++NoOfSessionsInUse;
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
		*ppNew_Streaming_session = &(StreamingSession[new_index]);
	}

	XDEBUG_LOW_REPORT_2(0u,"is_new: %d, stat: %d", *pIs_new,stat);
	return stat;

}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS StreamingInitializeEntry( _in_ CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this)
/*!<
  \Description: Initializes data for a new content streaming object.
  \Parameters:
		this - the object to initialize data for.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("StreamingInitializeEntry")

	XCHAR name_str[20] = "";

	/* set default connection */
	this->xcon = XCONNECTION_INVALID;

	/* set to default values */
	this ->src_prog_id= XPROGRAM_ID_ILLEGAL;
	this ->context_id = -1;
//	this ->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
	this ->drive_handle = XPVR_DRIVE_HANDLE_ILLEGAL;
	sprintf ((char *)name_str, "Play2HNoTransC:%lu%lu", this ->src_prog_id,this->context_id);
	FSM_SetName (this ->fsm, name_str);
	FSM_SetState(this ->fsm, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_NONE );
	XDEBUG_LOW_REPORT_2(0u,"FSM name: %s, state: %d", name_str,E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INT_ST_NONE);

	return X_OK;
}


/*===========================================================================*/
PRVFUNC STATUS StreamingStop ( _in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error)
{
	XDEBUG_DEFINE_FUNC("StreamingStop")

	XSTATUS 				stat = X_OK;
	XSTATUS 				lock_stat = X_ERROR;
	CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION		*this = XNULL;	 /* content streaming session object */

	STREAM_LOCK();

	XDEBUG_LOW_REPORT_1(0u,"Enter with session handle %d\n",pHandle);

	/* Fetch the associated content streaming session object. */
	this = (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *) pHandle;

	if (stat==X_OK)
	{
		/*Set the stop_mode and stop_error*/
		this->stop_mode = stop_mode;
		this->stop_error = stop_error;
	}

	/* Issue the STOP message synchronously. */
	if (stat == X_OK)
		stat = StreamingFSMInput (this, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_STOP_REQUEST, XFALSE);

	STREAM_UNLOCK();

	XDEBUG_LOW_REPORT_2(0u,"stopped transcoding handle:%d, stat:%d \n", pHandle, stat);

	return StreamingConvertXstatusToPstatus(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS StreamingFree(_in_ CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION * this)
/*!<
  \Description: Releases an entry of CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION session.
  \Parameters:
		this - the entry to free.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("StreamingFree")

	/* Protect against duplicate counting. */
	if (this->IsInUse)
	{
		this->IsInUse = XFALSE;
		--NoOfSessionsInUse;
	}
	StreamingInitializeEntry(this);

	return X_OK;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS StreamingLock(void)
{
	XDEBUG_DEFINE_FUNC("StreamingLock")

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
#if 0
	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
	}
	if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"StreamingLock");
	}
	XDEBUG_ASSERT (stat == X_OK);
#endif
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS StreamingUnlock(void)
{
	XDEBUG_DEFINE_FUNC("StreamingUnlock")

	XSTATUS	stat = X_OK;
#if 0
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
	}
	/* Unlock the module data. */
	if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"StreamingUnlock");
	}
	XDEBUG_ASSERT (stat == X_OK);
#endif
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS StreamingHandleXconnChanged(_in_ E_PSC_EVENT event,
									   _in_ PSC_EVENT_DATA *pEventData)
{
	XDEBUG_DEFINE_FUNC("StreamingHandleXconnChanged")

  	XSTATUS					stat = X_OK;
	int						i = 0;
	CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION		*xcon_cstreaming_session	= XNULL;

	XDEBUG_LOW_REPORT_1 ( 0u, "Content streaming module received event:%d", event );

	for (i=0; i < CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MAX_SESSIONS; i++) {

		/* If the Xconnection matches ... */
		if (StreamingSession[i].IsInUse &&
			(StreamingSession[i].xcon == pEventData ->xcon_data.xcon)) {

			xcon_cstreaming_session = &(StreamingSession[i]);

			XDEBUG_LOW_REPORT_1 (0u, "content streaming session index %d received the event", i );

			switch (event) {

				case E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_CREATED:
				{
					stat = StreamingFSMInput (xcon_cstreaming_session, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_PANEL_CONFIGURED, XTRUE);
				}
				break;

				case E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_DESTROYED:
				{
					stat = StreamingFSMInput (xcon_cstreaming_session, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_RELEASED, XTRUE);
				}
				break;

				case E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_START:
				{
					stat = StreamingFSMInput (xcon_cstreaming_session, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_RUNNING, XTRUE);
				}
				break;

				case E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_STOPPED:
				{
					stat = StreamingFSMInput (xcon_cstreaming_session, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_STOPPED, XTRUE);
				}
				break;

				case E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_WARNING:
				{
					stat = StreamingFSMInput (xcon_cstreaming_session, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_WARNING, XTRUE);
				}
				break;


				case E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_ERROR:
				{
					xcon_cstreaming_session->player_reason = (PLAYER_ERROR_REASON)pEventData ->xcon_data.extra;
					XDEBUG_LOW_REPORT_1 (0u, "Posting error INP_FATAL to Play2HNoTranscode fsm reason:%d", xcon_cstreaming_session->player_reason );
					stat = StreamingFSMInput (xcon_cstreaming_session, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_FATAL, XTRUE);
				}
				break;

				case E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_BOF:
				case E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_EOF:
				{
					/* TBD */
				}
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
PRVFUNC XSTATUS StreamingSendMessage(_in_  XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC("StreamingSendMessage")

	XSTATUS	stat = X_OK;

	/* Add general fields used for all the messages of the transcode module. */
	pMsg -> XCLASS = PSC_MSG_CLASS;

	/* send the message */
	if (stat == X_OK) {
		stat = XTV_SendMessage (pMsg);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS StreamingFSMInput(	_in_ CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION * this,
									_in_ E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INPUT fsm_input,
									_in_ XBOOL is_async)

{
	XDEBUG_DEFINE_FUNC("StreamingFSMInput")

	XSTATUS stat = X_OK;
	XMSG msg;     /* message to be sent in case of asynchronous handling */

	if (is_async == XTRUE) {
		/* send message to handle state transitions */
		msg.CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MSG_TYPE = E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MSG_TYPE_FSM;
		msg.CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INSTANCE_HANDLE = this;
		msg.CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MSG_FSM_INPUT = fsm_input;
		stat = StreamingSendMessage (&msg);
	} else {
		/* Process the input by the FSM immediately. */
		stat = FSM_Input( this->fsm, (XUSHORT)fsm_input );
	}

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC	void StreamingConfigureConnection (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("StreamingConfigureConnection")
	XSTATUS 	stat = X_OK;

	stat = PANEL_CS_Play2Hor_NoTranscoding_Configure(this->con_id, &this->src, &this->dest, &this->xcon);

	XDEBUG_LOW_REPORT_2 (0u, "stat:%d xcon:%d", stat, this->xcon );

	if(stat==XSTATUS_OK)
	{
		/* No need to wait for core's callback, proceed to next state */
		StreamingFSMInput (this, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_PANEL_CONFIGURED, XTRUE);
	}
	else if (stat==XSTATUS_ASYNCHRONOUS)
	{
		/* Need to wait until callback comes from core */
	}
	else
	{
		XDEBUG_LOW_REPORT_1 (0u, "Posting FATAL notification to unified player from Play2HNoTranscode session %d", this );
		PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, 0);
		StreamingFSMInput (this, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_FATAL, XTRUE );
	}
}


/*----------------------------------------------------------------------------*/
PRVFUNC	void StreamingRunConnection (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("StreamingRunConnection")
	XSTATUS 	stat = X_OK;

	if (stat==X_OK)
	{
		stat = PANEL_AllowRun (this->xcon);
	}

	XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
#if 0
	if (stat==XSTATUS_OK)
	{
		XDEBUG_LOW_REPORT_0 (0u, "CORE returns OK so Move to running state directly");
		StreamingFSMInput (this, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_RUNNING, XTRUE );
	}
	else if (stat==XSTATUS_ASYNCHRONOUS)
#else
	if((stat==X_OK)||(stat==XSTATUS_ASYNCHRONOUS))
#endif

	{
		/* No handling is requried. Wait for core's callback for run request and stay in STARTING state */
		XDEBUG_LOW_REPORT_0 (0u, "CORE returns ASYNCHRONOUS so Move to starting state");
	}
	else
	{
		XDEBUG_LOW_REPORT_0 (0u, "CORE returns ERROR. Move to free xcon and termination process");
		PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, 0);
		StreamingFSMInput (this, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_FATAL, XTRUE );
	}
}

/*----------------------------------------------------------------------------*/
PRVFUNC void StreamingHandleErrorOnConfiguring  (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("StreamingHandleErrorOnConfiguring")
	XSTATUS 	stat = X_OK;

	if(stat==X_OK)
	{
		//stat = PSC_RCM_ReleaseCstreamingResources(this ->job_handle,XTRUE);
	}
	/* We don't see any requirement to call begin and end seperately */
	if(stat==X_OK)
	{
		//stat = PSC_RCM_ReleaseCstreamingResources(this ->job_handle,XFALSE);
	}

	//PSC_RCM_DestroyJob(this ->job_handle);
	StreamingTurnHDDOff(this);
	XDEBUG_LOW_REPORT_1 (0u, "Posting FATAL notification to unified player from Play2HNoTranscode session %d", this );
	PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_NONE, 0);
	StreamingFree(this);
}


/*----------------------------------------------------------------------------*/
PRVFUNC	void StreamingHandleRunning (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("StreamingHandleRunning")

	XSTATUS 	stat = X_OK;

	PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_RUNNING, 0);

}

/*----------------------------------------------------------------------------*/
PRVFUNC	void StreamingHandleStopRequest (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("StreamingHandleStopRequest")
	XSTATUS 	stat = X_OK;

	PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, 0);

	stat = PANEL_CS_Play2Hor_NoTranscoding_StopStreaming(this->xcon, this->stop_mode, this->stop_error);
#if 0
	if(stat==XSTATUS_OK)
	{	/* No handling is required. Wait until core's callback */

		/* StreamingFSMInput (this, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_STOPPED, XTRUE ); */
	}
	else if (stat==XSTATUS_ASYNCHRONOUS)
#else
	if((stat==XSTATUS_OK)||(stat==XSTATUS_ASYNCHRONOUS))
#endif
	{
		/* No handling is required. Wait until core's callback */
	}
	else
	{
		/* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
	}
}

/*----------------------------------------------------------------------------*/
PRVFUNC void StreamingHandleFatalErrorInRun (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("StreamingHandleFatalErrorInRun")
	XSTATUS 	stat = X_OK;

	XDEBUG_LOW_REPORT_3 (0u, "content streaming session:%d unique_id:%d posting PLAYER_EVENT_STATE_CHANGED with STATE_FATAL reason : %d to uplayer", this, this->unique_id, this->player_reason );

	PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, this->player_reason);

	if((stat==XSTATUS_OK)||(stat==XSTATUS_ASYNCHRONOUS))
	{
		/* No handling is required. Wait until core's callback */
	}
	else
	{
		/* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
	}
}


/*----------------------------------------------------------------------------*/
PRVFUNC	void StreamingReleaseConnection (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("StreamingReleaseConnection")
	XSTATUS 	stat = X_OK;

	PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, 0);

	//stat = PANEL_AllowRelease(this ->xcon);
	stat = PANEL_CS_Play2Hor_NoTranscoding_AllowRelease(this->xcon, this->stop_error);

	if(stat==XSTATUS_OK)
	{
		/* No handling is required. Wait until core's callback */
		/* StreamingFSMInput (this, E_CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_INP_RELEASED, XTRUE ); */
	}
	else if (stat==XSTATUS_ASYNCHRONOUS)
	{
		/* No handling is required. Wait until core's callback */
	}
	else
	{
		/* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
	}


}

/*----------------------------------------------------------------------------*/
PRVFUNC	void StreamingCleanup (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("StreamingCleanup")
	XSTATUS 	stat = X_OK;
	XULONG		play_count;

	stat = XCATALOG_GetPropNumber(this ->cat_handle, this->prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, &play_count );

	if(stat==XSTATUS_OK)
	{
		play_count --;
		stat = XCATALOG_SetPropNumber (this->cat_handle, this->prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, play_count );
	}
#if 0
	if(this->job_handle!=PSC_RCM_JOB_HANDLE_ILLEGAL)
	{
		//PSC_RCM_ReleaseCstreamingResources(this->job_handle, XTRUE);
		//PSC_RCM_ReleaseCstreamingResources(this->job_handle, XFALSE);
		//PSC_RCM_DestroyJob(this->job_handle);
	}
	this->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
#endif

	StreamingTurnHDDOff(this);
	PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_NONE, 0);
	StreamingFree(this);
}

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS StreamingConvertXstatusToPstatus(XSTATUS Xstat)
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
		case XSTATUS_ASYNCHRONOUS:
						 Pstat = PLAYER_STATUS_ASYNCHRONOUS;
						 break;
		case CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_ERR_ALREADY_RUNNING:
						 Pstat = PLAYER_ERROR_ENTRY_EXISTS_ALREADY;
						 break;
		case CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_ERR_NOT_FOUND:
				Pstat = PLAYER_ERROR_MAX_LIMIT_REACHED;
				break;
		case XINFO_WARN_NO_MATCH:
				Pstat = PLAYER_ERROR_PROG_NOT_FOUND;
				break;
		case CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_ERR_XTV_NOT_ENTITLED:
				Pstat = PLAYER_ERROR_NOT_ENTITLED;
				break;
		default:
			             Pstat = PLAYER_ERROR_UNKNOWN;
	}
	return Pstat;
}

PRVFUNC XSTATUS StreamingTurnHDDOn ( CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this )
{
	XDEBUG_DEFINE_FUNC ("StreamingTurnHDDOn")

	XSTATUS 						stat = XSTATUS_OK;
	XPVR_DRIVE_HANDLE 				drive_handle;
	XDEVMAN_LOGICAL_DEVICE_HANDLE 	hLDevice = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_LOGICAL_DEVICE_INFO 	devInfo;


#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK /* EXT 2 where full path should be given*/

	strncpy(\
		(char*)devInfo.deviceSpec.diskInfo.driveLetter,
		(char*)this ->full_path_name,
		DRIVE_LETTER_PREFIX_LEN-1);

	devInfo.deviceSpec.diskInfo.driveLetter[DRIVE_LETTER_PREFIX_LEN-1] = '\0';

	XDEBUG_LOW_REPORT_2 (0u, "stat:%d full_path_name:%s", stat, this->full_path_name );

#else

	stat = XINIT_GetPVRLogicalDeviceHandle(&hLDevice);
	XDEBUG_LOW_REPORT_1(0u,"Device Handle %d ",hLDevice);

	if(hLDevice == XDEVMAN_ILLEGAL_HANDLE)
	{
		XDEBUG_WARNING_0 (0u,"Got illegal device handle ");
		XDEBUG_ASSERT_ZERO("hLDevice == XDEVMAN_ILLEGAL_HANDLE");
		stat = X_ERROR;
	}
	if(stat == X_OK)
		stat = XDEVMAN_GetDeviceInfo(hLDevice,&devInfo);
#endif

	if(stat == X_OK)
		stat = PANEL_FindDriveHandle((XUCHAR *)devInfo.deviceSpec.diskInfo.driveLetter, &(this->drive_handle));

	if (stat == X_OK)
		stat = PANEL_PowerDeviceON(E_XPVR_DRIVE_USER_PLAY,this->drive_handle);

	XDEBUG_LOW_REPORT_2 (0u, "stat:%d drive_handle:%d", stat, this->drive_handle );

	return stat;
}

PRVFUNC XSTATUS StreamingTurnHDDOff (CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION *this )
{
	XDEBUG_DEFINE_FUNC ("StreamingTurnHDDOff")

	XSTATUS stat = XSTATUS_OK;


	if (stat == X_OK)
		stat = PANEL_PowerDeviceOFF(E_XPVR_DRIVE_USER_PLAY,this->drive_handle);

	XDEBUG_LOW_REPORT_2 (0u, "stat:%d drive_handle:%d", stat, this->drive_handle );

	return stat;
}

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PUBFUNC XSTATUS CS_Play2Hor_NoTranscoding_GetLicense(
				_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{
	XDEBUG_DEFINE_FUNC("CS_Play2Hor_NoTranscoding_GetLicense")

	XSTATUS 			stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	XUCHAR				index = 0;
	XCATHANDLE 			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE 		prog_handle = XPROGHANDLE_ILLEGAL;
	CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION 		*this;
	XUCHAR		*license = NULL;
	XUCHAR		sub_license[MAX_DRM_SUB_LICENSE_LEN];
	XBIGDATA		licenseData;


	/* lock the transcode module data */
	STREAM_LOCK();

		/* locate object according to program id */
	for (index = 0; index < CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MAX_SESSIONS; index ++)
	{
		if(StreamingSession[index].IsInUse && (StreamingSession[index].xcon==xcon))
		{
			this = &StreamingSession[index];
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
		if(((xconn_ext_info->INFO.drm_info.drm_license_blob)!=NULL)
			&& ((xconn_ext_info->INFO.drm_info.drm_sublicense_index)!=NULL)){
            license = xcalloc(sizeof(XUCHAR),MAX_DRM_LICENSE_LEN);
            if(license == NULL)
            {
                return X_ERROR;
            }

            licenseData.data = license;
			licenseData.length = MAX_DRM_LICENSE_LEN;
			stat = XPVR_GetLicenseData(cat_handle, prog_handle, licenseData.data, &licenseData.length);
			XDEBUG_LOW_REPORT_2 ( 0u, "LICENSE_BLOB stat:%d len:%d", stat, licenseData.length );

			if(licenseData.length > MAX_DRM_LICENSE_LEN)
			{
				XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid LICENSE_BLOB length! rounded off to MAX" );
				licenseData.length = MAX_DRM_LICENSE_LEN;
			}

			if(stat == X_OK)
			{
				memcpy(xconn_ext_info->INFO.drm_info.drm_license_blob,licenseData.data,licenseData.length);
				xconn_ext_info->INFO.drm_info.drm_license_blob_length = (XULONG)licenseData.length;

				licenseData.data = sub_license;
				licenseData.length = MAX_DRM_SUB_LICENSE_LEN;
				stat = XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&licenseData);
				XDEBUG_LOW_REPORT_2 ( 0u, "SUB_LICENSE_BLOB stat:%d len:%d", stat, licenseData.length );

				if(licenseData.length > MAX_DRM_SUB_LICENSE_LEN)
				{
					XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid SUB_LICENSE_BLOB length! rounded off to MAX" );
					licenseData.length = MAX_DRM_SUB_LICENSE_LEN;
				}
				if(stat == X_OK)
				{
					memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,licenseData.data,licenseData.length);
					xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)licenseData.length;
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


	/* Unlock the play module data. */
	STREAM_UNLOCK();

	XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	return stat;
}

/*Getting the content encryption type property for the catalog entries while playback*/
PUBFUNC XSTATUS CS_Play2Hor_NoTranscoding_GetEncryptionType(_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{

    XDEBUG_DEFINE_FUNC("CS_Play2Hor_NoTranscoding_GetEncryptionType")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_SESSION        *this;
	XUCHAR				index = 0;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;

    XCONTENT_ENCRYPTION_TYPE encryption_type = XCONTENT_ENCRYPTION_TYPE_UNDEF;

   /* lock the transcode module data */
	STREAM_LOCK();

		/* locate object according to program id */
	for (index = 0; index < CS_PLAY_TO_HORIZONTAL_NO_TRANSCODING_MAX_SESSIONS; index ++)
	{
		if(StreamingSession[index].IsInUse && (StreamingSession[index].xcon==xcon))
		{
			this = &StreamingSession[index];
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
	 STREAM_UNLOCK();

	 XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	 return stat;

}
#endif

