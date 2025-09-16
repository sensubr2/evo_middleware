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
   		the recorded contend to remove companion device.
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
#include "cstreaming.h"
#include "pvp_cstreaming.h"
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
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
#include "meta_sublicense_index.h"
#endif


/******************************************************************************\
  \Macros
\******************************************************************************/

#define CSTR_LOCK()	{\
				if (stat == X_OK) \
				{\
					lock_stat = CstreamingeLock ();\
					stat = lock_stat;\
				}\
				}

#define CSTR_UNLOCK() {\
				if (lock_stat == X_OK)\
				{\
					lock_stat = CstreamingUnlock ();\
					if (stat == X_OK) \
					{\
						stat = lock_stat;\
					}\
				}\
			}

/* Parts of a message sent to the transfer Module */
#define CSTREAMING_MSG_TYPE XTYPE           	/* The TYPE of message being sent to the content streaming session */
#define CSTREAMING_INSTANCE_HANDLE info.l[1] 	/* The ID of the Transfer session to content streaming the message */
#define CSTREAMING_MSG_FSM_INPUT info.s[1]  	/* The input to be sent to the the content streaming session's FSM */
#define ASSERT_STAT							(XDEBUG_ASSERT (stat == X_OK));


/******************************************************************************\
  \Definitions
\******************************************************************************/

/* Possible state machine inputs */
typedef enum E_CSTREAMING_INP_ {

	E_CSTREAMING_INP_NEW_REQUEST,				/* Start new content streaming functionality */
	E_CSTREAMING_INP_RCM_ACQUIRE_RESOURCES,		/* Call RCM to allocate resources for content streaming (CODEC)*/
	E_CSTREAMING_INP_RCM_RESOURCES_ACQUIRED,	/* Resources for content streaming (CODEC) acquired */
	E_CSTREAMING_INP_WAIT_FOR_RETRY,			/* Resources are not available so wait for resources to be available again */
	E_CSTREAMING_INP_RETRY_RESOURCE_ALLOCATION,	/* From RCM the resources becomes available and now PVR can retry the resource allocation */
	E_CSTREAMING_INP_PANEL_CONFIGURED,			/* Panel configured successfully and move to run state */
	E_CSTREAMING_INP_RUNNING,					/* Callback for run request received and entered in to RUNNING state*/
	E_CSTREAMING_INP_STOP_REQUEST,				/* Stop the content streaming activity. Request core to stop the xconnection */
	E_CSTREAMING_INP_STOPPED,					/* Callback for stop request received and proceed to free the xconnection */
	E_CSTREAMING_INP_WARNING,					/* Warning raised */
	E_CSTREAMING_INP_OFFSET_REACHED,			/* Either beginning of file or end of file reached */
	E_CSTREAMING_INP_RELEASED,					/* content streaming XCONNECTION released and core callback received */
	E_CSTREAMING_INP_FATAL						/* Last/invalid input */

} E_CSTREAMING_INPUT;

/* Content streaming FSM states */
typedef enum E_CSTREAMING_INT_ST_ {

	E_CSTREAMING_INT_ST_NONE,					/* Default state */
	E_CSTREAMING_INT_ST_STARTING,				/* Create RCM job and move to ALLOCATING RESOURCES  */
    E_CSTREAMING_INT_ST_ALLOCATING_RESOURCES,	/* Call RCM to allocate resources once allocated move to xconnection configuring state */
    E_CSTREAMING_INT_ST_WAIT_FOR_RCM_RETRY,		/* Resource allocation failed and waiting for RCM to retry the use case once resource is available */
    E_CSTREAMING_INT_ST_CONFIGURING,			/* Request panel to configure xconnection and move to wait for core callback */
	E_CSTREAMING_INT_ST_STARTING_RUN,			/* After panel configuration is success proceed to panel run and wait for panel run callback */
	E_CSTREAMING_INT_ST_RUNNING,				/* Received callback for RUN request and entered in to RUN state */
	E_CSTREAMING_INT_ST_FATAL,					/* Received some error from core (irrecoverable) */
	E_CSTREAMING_INT_ST_STOPPING,				/* Stop request received ask core to stop the xconnection */
	E_CSTREAMING_INT_ST_RELEASING,				/* Stop completed ask core to free the xconnection */

} E_CSTREAMING_INT_STATES;

/* Content streaming structure */
typedef struct CSTREAMING_SESSION_ {
	XBOOL				IsInUse;				/* Whether the module is active or not */
	XPROGRAM_ID			src_prog_id;			/* Program ID of recording which is going to be streamed to CD */
	XPROGHANDLE			prog_handle;			/* To avoid fetching every time from cataog, store it permenantly */
	XCATHANDLE			cat_handle;				/* Same as above */
	XCHAR				file_name [PSC_MAX_FILE_NAME];					/* Full path of the file to be streamed to CD */
	XUCHAR      		full_path_name [XFILE_FULL_PATH_NAME_MAX_LEN]; 	/* playback full path name (including drive letter) */
	XPVR_DRIVE_HANDLE 	drive_handle;
	CONTEXT_ID			context_id;				/* To which companion device the content should be streamed to */
	XCONNECTION			xcon;					/* XCONNECTION ID of content streaming chain */
	PSC_RCM_JOB_HANDLE	job_handle;				/* RCM job handle */
	XHANDLE				fsm;					/* Handle to content streaming state machine */
	PLAYER_STOP_MODE	stop_mode;				/* After playback is ended how the presentation should be */
	XLOCATOR			src;					/* Source locator of source program ID */
	XLOCATOR			dest;					/* Destination locator */
	XCONNID				con_id;					/* RCM connection ID for content streaming job */
	LONG				unique_id;				/* Unique ID passed */
	LONG				stop_error;
	PLAYER_ERROR_REASON	player_reason;
} CSTREAMING_SESSION;



/* Message TYPEs sent to Transcode Sessions (as of writing, there is only one: FSM Input) */
typedef enum E_CSTREAMING_MSG_TYPE_ {
	E_CSTREAMING_MSG_TYPE_FSM = E_PSC_NOTIFIY_INTERNAL_CSTREAMING_MODULE_RANGE_START   /* message containing FSM input */
} E_CSTREAMING_MSG_TYPE;


/******************************************************************************\
  \Function prototypes
\******************************************************************************/

PRVFUNC STATUS CstreamingStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* pHandle);
PRVFUNC STATUS CstreamingStartNew (_in_ CSTREAMING_SESSION *this );
PRVFUNC STATUS CstreamingAllocateNew (_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ CSTREAMING_SESSION **ppNew_Cstreaming_session, _out_ XBOOL *pIs_new );
PRVFUNC XSTATUS CstreamingInitializeEntry( _in_ CSTREAMING_SESSION *this);
PRVFUNC STATUS CstreamingStop ( _in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error);
PRVFUNC XSTATUS CstreamingFree(_in_ CSTREAMING_SESSION * this);
PRVFUNC XSTATUS CstreamingeLock(void);
PRVFUNC XSTATUS CstreamingUnlock(void);
PRVFUNC XSTATUS CstreamingHandleXconnChanged(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS CstreamingSendMessage(_in_  XMSG *pMsg);
PRVFUNC XSTATUS CstreamingFSMInput(	_in_ CSTREAMING_SESSION * this,	_in_ E_CSTREAMING_INPUT fsm_input, _in_ XBOOL is_async);
PRVFUNC	void CstreamingCreateRCMJob (CSTREAMING_SESSION *this);
PRVFUNC	void CstreamingAllocateResources (CSTREAMING_SESSION *this);
PRVFUNC	void CstreamingConfigureConnection (CSTREAMING_SESSION *this);
PRVFUNC	void CstreamingWaitForRCMToRetry (CSTREAMING_SESSION *this);
PRVFUNC	void CstreamingRunConnection (CSTREAMING_SESSION *this);
PRVFUNC	void CstreamingHandleRunning (CSTREAMING_SESSION *this);
PRVFUNC	void CstreamingHandleStopRequest (CSTREAMING_SESSION *this);
PRVFUNC void CstreamingHandleFatalErrorInRun (CSTREAMING_SESSION *this);
PRVFUNC void CstreamingHandleFatalErrorInConfiguring (CSTREAMING_SESSION *this);
PRVFUNC	void CstreamingReleaseConnection (CSTREAMING_SESSION *this);
PRVFUNC	void CstreamingHandleFatalErrorInStopping (CSTREAMING_SESSION *this);
PRVFUNC	void CstreamingCleanup (CSTREAMING_SESSION *this);
PRVFUNC STATUS CstreamingConvertXstatusToPstatus(XSTATUS Xstat);
PRVFUNC XSTATUS CstreamingTurnHDDOn(CSTREAMING_SESSION * this);
PRVFUNC XSTATUS CstreamingTurnHDDOff (CSTREAMING_SESSION *this );

/* File name */
XDEBUG_DEFINE_FILE("Cstreaming", PVR)

/*----------------------------------------------------*/
/*  Unified player plug-in functions */
/*----------------------------------------------------*/
PRVFUNC STATUS CstreamingStart 	(_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ PLAYER_SESSION_HANDLE* pHandle);
PRVFUNC STATUS CstreamingStop 	(_in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error);


/******************************************************************************\
  \Static variables
\******************************************************************************/



/* Content streaming state machine */
static FSM_ENTRY CsctreamingEntries[] = {

	E( 	E_CSTREAMING_INT_ST_NONE,
		E_CSTREAMING_INP_NEW_REQUEST,
		E_CSTREAMING_INT_ST_STARTING,
		(FSM_ACTION) CstreamingCreateRCMJob ),

	E( 	E_CSTREAMING_INT_ST_STARTING,
		E_CSTREAMING_INP_RCM_ACQUIRE_RESOURCES,
		E_CSTREAMING_INT_ST_ALLOCATING_RESOURCES,
		(FSM_ACTION) CstreamingAllocateResources ),

    E(  E_CSTREAMING_INT_ST_STARTING,
        E_CSTREAMING_INP_STOP_REQUEST,
        E_CSTREAMING_INT_ST_NONE,
        (FSM_ACTION) CstreamingCleanup ),

    E(  E_CSTREAMING_INT_ST_ALLOCATING_RESOURCES,
        E_CSTREAMING_INP_WAIT_FOR_RETRY,
        E_CSTREAMING_INT_ST_WAIT_FOR_RCM_RETRY,
        (FSM_ACTION) CstreamingWaitForRCMToRetry ),

    E(  E_CSTREAMING_INT_ST_ALLOCATING_RESOURCES,
        E_CSTREAMING_INP_FATAL,
        E_CSTREAMING_INT_ST_NONE,
        (FSM_ACTION) CstreamingCleanup ),

    E(  E_CSTREAMING_INT_ST_ALLOCATING_RESOURCES,
        E_CSTREAMING_INP_STOP_REQUEST,
        E_CSTREAMING_INT_ST_NONE,
        (FSM_ACTION) CstreamingCleanup ),

	E( 	E_CSTREAMING_INT_ST_ALLOCATING_RESOURCES,
		E_CSTREAMING_INP_RCM_RESOURCES_ACQUIRED,
		E_CSTREAMING_INT_ST_CONFIGURING,
		(FSM_ACTION) CstreamingConfigureConnection ),

	E( 	E_CSTREAMING_INT_ST_WAIT_FOR_RCM_RETRY,
		E_CSTREAMING_INP_RETRY_RESOURCE_ALLOCATION,
		E_CSTREAMING_INT_ST_ALLOCATING_RESOURCES,
		(FSM_ACTION) CstreamingAllocateResources ),

    E(  E_CSTREAMING_INT_ST_WAIT_FOR_RCM_RETRY,
        E_CSTREAMING_INP_STOP_REQUEST,
        E_CSTREAMING_INT_ST_NONE,
        (FSM_ACTION) CstreamingCleanup ),

    E(  E_CSTREAMING_INT_ST_CONFIGURING,
        E_CSTREAMING_INP_PANEL_CONFIGURED,
        E_CSTREAMING_INT_ST_STARTING_RUN,
        (FSM_ACTION) CstreamingRunConnection ),

	E(	E_CSTREAMING_INT_ST_CONFIGURING,
		E_CSTREAMING_INP_FATAL,
		E_CSTREAMING_INT_ST_NONE,
		(FSM_ACTION) CstreamingHandleFatalErrorInConfiguring ),

    E(  E_CSTREAMING_INT_ST_CONFIGURING,
        E_CSTREAMING_INP_STOP_REQUEST,
        E_CSTREAMING_INT_ST_NONE,
        (FSM_ACTION) CstreamingCleanup ),

    E(  E_CSTREAMING_INT_ST_STARTING_RUN,
        E_CSTREAMING_INP_FATAL,
        E_CSTREAMING_INT_ST_FATAL,
        (FSM_ACTION) CstreamingHandleFatalErrorInRun ),

    E(  E_CSTREAMING_INT_ST_STARTING_RUN,
        E_CSTREAMING_INP_STOP_REQUEST,
        E_CSTREAMING_INT_ST_RELEASING,
        (FSM_ACTION) CstreamingReleaseConnection ),

	E(	E_CSTREAMING_INT_ST_STARTING_RUN,
		E_CSTREAMING_INP_RUNNING,
		E_CSTREAMING_INT_ST_RUNNING,
		(FSM_ACTION) CstreamingHandleRunning ),

	E(	E_CSTREAMING_INT_ST_RUNNING,
		E_CSTREAMING_INP_STOP_REQUEST,
		E_CSTREAMING_INT_ST_STOPPING,
		(FSM_ACTION) CstreamingHandleStopRequest ),

	E(	E_CSTREAMING_INT_ST_FATAL,
		E_CSTREAMING_INP_STOP_REQUEST,
		E_CSTREAMING_INT_ST_RELEASING,
		(FSM_ACTION) CstreamingReleaseConnection ),

	E( 	E_CSTREAMING_INT_ST_RUNNING,
		E_CSTREAMING_INP_FATAL,
		E_CSTREAMING_INT_ST_FATAL,
		(FSM_ACTION) CstreamingHandleFatalErrorInRun ),

	E(	E_CSTREAMING_INT_ST_STOPPING,
		E_CSTREAMING_INP_STOPPED,
		E_CSTREAMING_INT_ST_RELEASING,
		(FSM_ACTION) CstreamingReleaseConnection ),

		E(	E_CSTREAMING_INT_ST_STOPPING,
		 E_CSTREAMING_INP_FATAL,
		 E_CSTREAMING_INT_ST_RELEASING,
		 (FSM_ACTION) CstreamingHandleFatalErrorInStopping ),

    E(	E_CSTREAMING_INT_ST_RELEASING,
        E_CSTREAMING_INP_FATAL,
        E_CSTREAMING_INT_ST_RELEASING,
        (FSM_ACTION) NULL ),

	E(	E_CSTREAMING_INT_ST_RELEASING,
		E_CSTREAMING_INP_RELEASED,
		E_CSTREAMING_INT_ST_NONE,
		(FSM_ACTION) CstreamingCleanup ),
};


/* content streaming sessions */
static 	CSTREAMING_SESSION 	CstreamingSession[CSTREAMING_MAX_SESSIONS];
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
PUBFUNC XSTATUS Cstreaming_Init(void)
{
	XDEBUG_DEFINE_FUNC("Cstreaming_Init")
	XSTATUS 				stat = X_OK;
  	FSM_INIT				init; /* FSM initialization structure */
	int						i;
	PLAYER_PLUGIN_PARAMS 	player_parm = {NULL };

	XDEBUG_HIGH_REPORT_0(0u,": Start");

	if(IsModuleInitialized==XFALSE)
	{
	  	/* Initialize the entire content streaming instances to null values. */
	  	memset(CstreamingSession, 0, sizeof(CSTREAMING_SESSION) * CSTREAMING_MAX_SESSIONS);
		/* Set the common parts of the FSM Initialization for all content streaming Sessions. */
		memset( &init, 0, sizeof(FSM_INIT));

		init.num_entries  = XELEMENTS(CsctreamingEntries);
		init.entries      = CsctreamingEntries;
		strcpy (init.name, "CSTREAMING_FSM" );

	  	for (i = 0; i < CSTREAMING_MAX_SESSIONS; i++) {
	  		init.data = (void *)(&(CstreamingSession[i]));
	  		CstreamingSession[i].fsm = FSM_Init(&init);
	  	}

		NoOfSessionsInUse = 0;
		if(stat == X_OK)
		{
			/*Register the content streaming plugin with unfied player*/
			player_parm.fp_player_start = CstreamingStart;
			player_parm.fp_player_stop = CstreamingStop;
			stat = (XSTATUS)PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_CONTENT_STREAMING, &player_parm );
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
PUBFUNC XSTATUS Cstreaming_Term( _in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason )
{
	XDEBUG_DEFINE_FUNC("Cstreaming_Term")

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
			for (i = 0 ; i < CSTREAMING_MAX_SESSIONS; i++)
			{
				if(CstreamingSession[i].IsInUse)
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
					CstreamingStop((PLAYER_SESSION_HANDLE)&CstreamingSession[i], PLAYER_STOP_MODE_DEFAULT, StopReason);

					XDEBUG_LOW_REPORT_1(0u,"Stopping content streaming session = %d ", &CstreamingSession[i]);
			  	}
			}
			if(PendingStop == XTRUE)
				X_NDS_OS_Time_Delay(ticksPerTenthSec);
		}

		if(IsTerm==XTRUE)
		{
			/*Unregister the content streaming plugin with unfied player*/
			if(stat == X_OK)
			   stat = (XSTATUS)PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_CONTENT_STREAMING);


			/* Clear finite state machines for all content streaming sessions. */
			for( i = 0; i < CSTREAMING_MAX_SESSIONS; i++ )
			{
				if( 0 != CstreamingSession[ i ].fsm ) {
				   FSM_Term( CstreamingSession[ i ].fsm );
				   CstreamingSession[ i ].fsm = 0;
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
PUBFUNC XSTATUS Cstreaming_DebugDisplay(void)
{
	XDEBUG_DEFINE_FUNC("Cstreaming_DebugDisplay")
	XSTATUS stat 	=	XSTATUS_OK;
	XSTATUS lock_stat = XSTATUS_OK;
	int		i;
	XUSHORT	tc_state;

	/* Lock the content streaming module data. */
	CSTR_LOCK();

	XDEBUG_LOW_REPORT_0(0u,"========== content streaming sessions =========\n");

	/* Print session count. */
	XDEBUG_LOW_REPORT_1(0u, "Sessions in use: %d\n", NoOfSessionsInUse );
	XDEBUG_LOW_REPORT_0(0u,"======================================\n");

	/* Print information on each valid session. */
	for (i=0; i<CSTREAMING_MAX_SESSIONS; i++) {
		if (CstreamingSession[i].IsInUse) {

			/* get state from the FSM */
			if (stat == X_OK) {
				stat = FSM_GetState (CstreamingSession[i].fsm, (XUSHORT*)&tc_state);
			}

			/* Print the session information. */
			XDEBUG_LOW_REPORT_4 (0u, "%d) handle[%d] state [%d] prog_id:%d\n", i, &CstreamingSession[i], tc_state, CstreamingSession[i].src_prog_id);
		}
	}

	XDEBUG_LOW_REPORT_0(0u,"======================================\n");

	CSTR_UNLOCK();
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Cstreaming_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
{
	XDEBUG_DEFINE_FUNC("Cstreaming_Notify")

  	XSTATUS	stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;

	/* Lock the content streaming module data. */
	CSTR_LOCK();

	if (stat == X_OK) {
		/* Pass notification to the appropriate function according to type of change */
		switch (event) {
			case  E_PSC_EVENT_XCON_CSTREAMING_CREATED:
			case  E_PSC_EVENT_XCON_CSTREAMING_DESTROYED:
			case  E_PSC_EVENT_XCON_CSTREAMING_START:
			case  E_PSC_EVENT_XCON_CSTREAMING_STOPPED:
			case  E_PSC_EVENT_XCON_CSTREAMING_WARNING:
			case  E_PSC_EVENT_XCON_CSTREAMING_ERROR:
 			case  E_PSC_EVENT_XCON_CSTREAMING_BOF:
			case  E_PSC_EVENT_XCON_CSTREAMING_EOF:
            	stat = CstreamingHandleXconnChanged (event, pEventData);
				break;
			default:
				break;
  		} /* switch */
	}

	/* Unlock the content streaming module data. */
	CSTR_UNLOCK();

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Cstreaming_ReceiveMsg (_in_  XMSG *msg)
{
	XDEBUG_DEFINE_FUNC("Cstreaming_ReceiveMsg")

  	XSTATUS	stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
  	CSTREAMING_SESSION *this = XNULL; /* Transcode session to receive the message */

	/* lock the content streaming module data */
	CSTR_LOCK();

	this = (CSTREAMING_SESSION *)msg ->CSTREAMING_INSTANCE_HANDLE;

	/* Dispatch the message to the appropriate handler. */
	if (stat == X_OK)
	{
  		switch (msg ->CSTREAMING_MSG_TYPE)
		{
			case E_CSTREAMING_MSG_TYPE_FSM:
				stat = CstreamingFSMInput (this, msg ->CSTREAMING_MSG_FSM_INPUT, XFALSE);
				break;
			default:
				XDEBUG_ASSERT_ZERO ("Unknown message type");
				break;
  		}
	}

	CSTR_UNLOCK();

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Cstreaming_ResourceRetry(_in_  PSC_RCM_JOB_HANDLE rcm_job_handle)
{
	XDEBUG_DEFINE_FUNC("Cstreaming_ResourceRetry")

	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	CSTREAMING_SESSION *this = XNULL;
	XUCHAR		index;

	/* lock the transcode module data */
	CSTR_LOCK();

	/* locate object according to program id */
	for (index = 0; index < CSTREAMING_MAX_SESSIONS; index ++)
	{
		if(CstreamingSession[index].IsInUse && (CstreamingSession[index].job_handle==rcm_job_handle))
		{
			this = &CstreamingSession[index];
		}
	}
	if(this!=XNULL)
	{
		PLAYER_Notify(this, this ->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STARTING, 0 );
		CstreamingFSMInput(this, E_CSTREAMING_INP_RETRY_RESOURCE_ALLOCATION,XTRUE);
	}

	CSTR_UNLOCK();

	return stat;
}

PUBFUNC XBOOL Cstreaming_IsInUse (_in_ XCONNECTION xconn )
{
	XDEBUG_DEFINE_FUNC("Cstreaming_IsInUse")

	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	XUCHAR		indx;

	/* lock the transcode module data */
	CSTR_LOCK();

	/* locate object according to program id */
	for (indx = 0; indx < CSTREAMING_MAX_SESSIONS; indx ++)
	{
		if(CstreamingSession[indx].IsInUse && (CstreamingSession[indx].xcon ==xconn))
		{
			CSTR_UNLOCK();
			return XTRUE;
		}
	}


	CSTR_UNLOCK();
	return XFALSE;
}

PUBFUNC XSTATUS Cstreaming_GetInfo(
				_in_  XCONNECTION xconnection,
				_in_  XCONN_EXT_INFO_TYPE xcon_type,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{
	XSTATUS stat = X_OK;
	CSTREAMING_SESSION *this = XNULL;
	XUCHAR		index;
	XCATHANDLE pvr_cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL is_pdl = XFALSE;
	XBOOL is_mannual_record = XFALSE;
	XBOOL is_sfrb = XFALSE;
	XBOOL is_review_buffer = XFALSE;
	XDATA  asset_id;
	XUCHAR *asset_data = NULL;
	XLOCATOR_EVENT	event_locator;
	XBOOL			valid_event_id = XFALSE;
	MW_EVENT_REF mw_evt_ref;
	XSTATUS		lock_stat = X_ERROR;

	XDEBUG_DEFINE_FUNC("Cstreaming_GetInfo")

	/* lock the transcode module data */
	CSTR_LOCK();

		/* locate object according to program id */
	for (index = 0; index < CSTREAMING_MAX_SESSIONS; index ++)
	{
		if(CstreamingSession[index].IsInUse && (CstreamingSession[index].xcon==xconnection))
		{
			this = &CstreamingSession[index];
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

		if(stat==X_OK)
			stat = XCATALOG_GetPropBool (pvr_cat_handle, src_prog_handle, E_XCATALOG_PROP_REVIEW_BUFFER, &is_review_buffer);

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
			else if (is_sfrb && is_review_buffer)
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
	                     asset_data = xcalloc(sizeof(XUCHAR),MAX_ASSET_ID_LEN);
	                     asset_id.data = asset_data;
	                     asset_id.length = 0;
	                     stat = XCATALOG_GetPropData(pvr_cat_handle,src_prog_handle,E_XCATALOG_PROP_XTV_S_ASSET_ID,&asset_id);
	                     memcpy(xconn_ext_info->INFO.transcode.content_info.asset_id.data,asset_id.data,MAX_ASSET_ID_LEN);
	                     xconn_ext_info->INFO.transcode.content_info.asset_id.length = asset_id.length;
	                     xcfree(asset_data);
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

	CSTR_UNLOCK();

	return stat;
}

/*==============================================================================*/
/*								Local functions 								*/
/*==============================================================================*/

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS CstreamingStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* pHandle)
{
	XDEBUG_DEFINE_FUNC("CstreamingStart")

	XSTATUS 			stat = X_OK;
	XSTATUS 			lock_stat = X_ERROR;
	CSTREAMING_SESSION 	*pCstreamingSession = XNULL; /* the content streaming session object */
	XBOOL				is_new = XFALSE; /* whether this is a new content streaming or not */
	XULONG				play_count=0;
    XBOOL isPVREnabled = XTRUE;
    XPVR_ENABLED_INFO enabledInfo;      /* which PVR activity is enabled/disabled */
	*pHandle = (PLAYER_SESSION_HANDLE)CSTREAMING_HANDLE_ILLEGAL;

	/* lock the content streaming module data */
	CSTR_LOCK();

	XDEBUG_LOW_REPORT_1(0u,"<PARTIALSTREAMING> Enter with UP unique id: %d\n",st_param->unique_id);

    if (stat == X_OK)
        stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);
    if (stat == X_OK && isPVREnabled == XFALSE &&
     (enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL ||
     enabledInfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY))
        stat = XSTATUS_PVR_NOT_ENABLED;

	/* Allocate a new content streaming session. */
	if (stat == X_OK) {
		stat = CstreamingAllocateNew (st_param, &pCstreamingSession, &is_new);
		if (stat == X_OK)
		{
			*pHandle = (PLAYER_SESSION_HANDLE)pCstreamingSession;
		}
		XDEBUG_LOW_REPORT_3(0u,"is_new: %d, session_id:%lu, stat: %d\n",is_new,*pHandle,stat);
	}

	/* Start the playback */
	if(stat==X_OK)
	{
		if(is_new==XTRUE)
	{
		stat = CstreamingStartNew(pCstreamingSession);

		if((stat==XSTATUS_OK)||(stat==XSTATUS_ASYNCHRONOUS))
		{
			stat = XCATALOG_GetPropNumber(pCstreamingSession ->cat_handle, pCstreamingSession->prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, &play_count );

			XDEBUG_LOW_REPORT_3 (0u, "Before update prog_handle:%d play_count:%d stat:%d", pCstreamingSession->prog_handle, play_count, stat );

			if(stat==XSTATUS_OK)
			{
				play_count ++;
				stat = XCATALOG_SetPropNumber (pCstreamingSession->cat_handle, pCstreamingSession->prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, play_count );
				XDEBUG_LOW_REPORT_3 (0u, "After update prog_handle:%d play_count:%d stat:%d", pCstreamingSession->prog_handle, play_count, stat );
			}
			CstreamingTurnHDDOn(pCstreamingSession);
			XDEBUG_LOW_REPORT_0 ( 0u, "Content streaming start process started" );
		}
		else
		{
			if(pCstreamingSession ->xcon !=XCONNECTION_INVALID)
			{
				PANEL_StopCstreaming(pCstreamingSession->xcon, pCstreamingSession->stop_mode, 0);
				PANEL_AllowRelease(pCstreamingSession->xcon);
			}

			CstreamingFree(pCstreamingSession);

			XDEBUG_LOW_REPORT_1 (0u, "<PARTIALSTREAMING> Failed to start content streaming %d", stat );
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_0 (0u, "content streaming is already running" );
		stat = CSTREAMING_ERR_ALREADY_RUNNING;
	}
	}

	CSTR_UNLOCK();
	return CstreamingConvertXstatusToPstatus(stat);
}


/*----------------------------------------------------------------------------*/
PRVFUNC STATUS CstreamingStartNew (_in_ CSTREAMING_SESSION *this )
{
	XDEBUG_DEFINE_FUNC("CstreamingStartNew")

	XSTATUS 		stat = X_OK;
	XCATHANDLE 	 	cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE 	prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL			is_entitled = XFALSE;
#ifdef XTVSER_FEATURE_IS_PAIRED_CHECK
	XBOOL			is_paired=XFALSE;
#endif
	XCDATA			xcdata_src;
	XBOOL			is_review_buffer_item = XFALSE;
	XBOOL           is_ongoing_recording = XFALSE;
	XEVENT_STATUS   event_status=E_XEVENT_STAT_ILLEGAL;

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


	if(stat==X_OK)
	{
		stat = CATALOG_IsReviewBufferItem(cat_handle,prog_handle, &is_review_buffer_item);
		XDEBUG_LOW_REPORT_2 (0u, "<PARTIALSTREAMING> stat:%d is_review_buffer_item:%d", stat, is_review_buffer_item );
	}

	if(stat==X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
		if(event_status==E_XEVENT_STAT_RECORDING || event_status == E_XEVENT_STAT_PARTIAL_RECORDING )
    		{
        		is_ongoing_recording = XTRUE;
        	}
	}

	if(stat==X_OK)
	{
		if(is_review_buffer_item==XTRUE || is_ongoing_recording==XTRUE)
		{
			XDEBUG_LOW_REPORT_1 (0u, "<PARTIALSTREAMING> event is %s. Can't play", (is_review_buffer_item?"part of RB":"still recording") );
			stat = CSTREAMING_ERR_EVENT_PART_OF_RB;
		}
	}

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
		stat = CSTREAMING_ERR_XTV_NOT_ENTITLED;
	}
    else if (stat == E_XCA_NO_CARD)
	{
		stat = CSTREAMING_ERR_XTV_NOT_ENTITLED;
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

	if(stat==X_OK)
	{
		CstreamingFSMInput(this, E_CSTREAMING_INP_NEW_REQUEST,XTRUE);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS CstreamingAllocateNew (_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ CSTREAMING_SESSION **ppNew_Cstreaming_session, _out_ XBOOL *pIs_new )
{
	XDEBUG_DEFINE_FUNC("CstreamingAllocateNew")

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
		for (i=0; i < CSTREAMING_MAX_SESSIONS; i++)
		{
			if (CstreamingSession[i].IsInUse==XFALSE)
			{
				if (new_index == -1)
				{
					new_index = i;
				}
			}
			else if((CstreamingSession[i].src_prog_id == src_prog_id)&&\
						(CstreamingSession[i].context_id == st_param->context_id))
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
				stat = CSTREAMING_ERR_NOT_FOUND;
			}
			else
			{
				/* Allocate a new session and initialize its members */
				CstreamingSession[new_index].IsInUse = XTRUE;
				*pIs_new = XTRUE;

				/*Initialize the session to default values*/
				stat = CstreamingInitializeEntry ( &CstreamingSession[new_index] );
				if(stat == X_OK)
				{
					CstreamingSession[new_index].src_prog_id = src_prog_id;
					CstreamingSession[new_index].unique_id = st_param->unique_id;
					CstreamingSession[new_index].context_id = (CONTEXT_ID)st_param->context_id;
				}
				else
				{
					CstreamingSession[new_index].IsInUse = XFALSE;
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
		*ppNew_Cstreaming_session = &(CstreamingSession[new_index]);
	}

	XDEBUG_LOW_REPORT_2(0u,"is_new: %d, stat: %d", *pIs_new,stat);
	return stat;

}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS CstreamingInitializeEntry( _in_ CSTREAMING_SESSION *this)
/*!<
  \Description: Initializes data for a new content streaming object.
  \Parameters:
		this - the object to initialize data for.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("CstreamingInitializeEntry")

	XCHAR name_str[20] = "";

	/* set default connection */
	this->xcon = XCONNECTION_INVALID;

	/* set to default values */
	this ->src_prog_id= XPROGRAM_ID_ILLEGAL;
	this ->context_id = -1;
	this ->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
	this ->drive_handle = XPVR_DRIVE_HANDLE_ILLEGAL;
	sprintf ((char *)name_str, "CStreaming:%lu%lu", this ->src_prog_id,this->context_id);
	FSM_SetName (this ->fsm, name_str);
	FSM_SetState(this ->fsm, E_CSTREAMING_INT_ST_NONE );

	return X_OK;
}


/*===========================================================================*/
PRVFUNC STATUS CstreamingStop ( _in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error)
{
	XDEBUG_DEFINE_FUNC("CstreamingStop")

	XSTATUS 				stat = X_OK;
	XSTATUS 				lock_stat = X_ERROR;
	CSTREAMING_SESSION		*this = XNULL;	 /* content streaming session object */

	CSTR_LOCK();

	XDEBUG_LOW_REPORT_1(0u,"Enter with session handle %d\n",pHandle);

	/* Fetch the associated content streaming session object. */
	this = (CSTREAMING_SESSION *) pHandle;

	if (stat==X_OK)
	{
		/*Set the stop_mode and stop_error*/
		this->stop_mode = stop_mode;
		this->stop_error = stop_error;
	}

	/* Issue the STOP message synchronously. */
	if (stat == X_OK)
		stat = CstreamingFSMInput (this, E_CSTREAMING_INP_STOP_REQUEST, XFALSE);

	CSTR_UNLOCK();

	XDEBUG_LOW_REPORT_2(0u,"stopped transcoding handle:%d, stat:%d \n", pHandle, stat);

	return CstreamingConvertXstatusToPstatus(stat);
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS CstreamingFree(_in_ CSTREAMING_SESSION * this)
/*!<
  \Description: Releases an entry of CSTREAMING_SESSION session.
  \Parameters:
		this - the entry to free.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("CstreamingFree")

	/* Protect against duplicate counting. */
	if (this->IsInUse)
	{
		this->IsInUse = XFALSE;
		--NoOfSessionsInUse;
	}
	CstreamingInitializeEntry(this);

	return X_OK;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS CstreamingeLock(void)
{
	XDEBUG_DEFINE_FUNC("CstreamingeLock")

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
	}
	if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"CstreamingeLock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS CstreamingUnlock(void)
{
	XDEBUG_DEFINE_FUNC("CstreamingUnlock")

	XSTATUS	stat = X_OK;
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
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"CstreamingUnlock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS CstreamingHandleXconnChanged(_in_ E_PSC_EVENT event,
									   _in_ PSC_EVENT_DATA *pEventData)
{
	XDEBUG_DEFINE_FUNC("CstreamingHandleXconnChanged")

  	XSTATUS					stat = X_OK;
	int						i = 0;
	CSTREAMING_SESSION		*xcon_cstreaming_session	= XNULL;

	XDEBUG_LOW_REPORT_1 ( 0u, "Content streaming module received event:%d", event );

	for (i=0; i < CSTREAMING_MAX_SESSIONS; i++) {

		/* If the Xconnection matches ... */
		if (CstreamingSession[i].IsInUse &&
			(CstreamingSession[i].xcon == pEventData ->xcon_data.xcon)) {

			xcon_cstreaming_session = &(CstreamingSession[i]);

			XDEBUG_LOW_REPORT_1 (0u, "content streaming session index %d received the event", i );

			switch (event) {

				case E_PSC_EVENT_XCON_CSTREAMING_CREATED:
				{
					stat = CstreamingFSMInput (xcon_cstreaming_session, E_CSTREAMING_INP_PANEL_CONFIGURED, XTRUE);
				}
				break;

				case E_PSC_EVENT_XCON_CSTREAMING_DESTROYED:
				{
					stat = CstreamingFSMInput (xcon_cstreaming_session, E_CSTREAMING_INP_RELEASED, XTRUE);
				}
				break;

				case E_PSC_EVENT_XCON_CSTREAMING_START:
				{
					stat = CstreamingFSMInput (xcon_cstreaming_session, E_CSTREAMING_INP_RUNNING, XTRUE);
				}
				break;

				case E_PSC_EVENT_XCON_CSTREAMING_STOPPED:
				{
					stat = CstreamingFSMInput (xcon_cstreaming_session, E_CSTREAMING_INP_STOPPED, XTRUE);
				}
				break;

				case E_PSC_EVENT_XCON_CSTREAMING_WARNING:
				{
					stat = CstreamingFSMInput (xcon_cstreaming_session, E_CSTREAMING_INP_WARNING, XTRUE);
				}
				break;


				case E_PSC_EVENT_XCON_CSTREAMING_ERROR:
				{
					xcon_cstreaming_session->player_reason = (PLAYER_ERROR_REASON)pEventData ->xcon_data.extra;
					XDEBUG_LOW_REPORT_1 (0u, "Posting error INP_FATAL to cstreaming fsm reason:%d", xcon_cstreaming_session->player_reason );
					stat = CstreamingFSMInput (xcon_cstreaming_session, E_CSTREAMING_INP_FATAL, XTRUE);
				}
				break;

				case E_PSC_EVENT_XCON_CSTREAMING_BOF:
				case E_PSC_EVENT_XCON_CSTREAMING_EOF:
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
PRVFUNC XSTATUS CstreamingSendMessage(_in_  XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC("CstreamingSendMessage")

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
PRVFUNC XSTATUS CstreamingFSMInput(	_in_ CSTREAMING_SESSION * this,
									_in_ E_CSTREAMING_INPUT fsm_input,
									_in_ XBOOL is_async)

{
	XDEBUG_DEFINE_FUNC("CstreamingFSMInput")

	XSTATUS stat = X_OK;
	XMSG msg;     /* message to be sent in case of asynchronous handling */

	if (is_async == XTRUE) {
		/* send message to handle state transitions */
		msg.CSTREAMING_MSG_TYPE = E_CSTREAMING_MSG_TYPE_FSM;
		msg.CSTREAMING_INSTANCE_HANDLE = this;
		msg.CSTREAMING_MSG_FSM_INPUT = fsm_input;
		stat = CstreamingSendMessage (&msg);
	} else {
		/* Process the input by the FSM immediately. */
		stat = FSM_Input( this->fsm, (XUSHORT)fsm_input );
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC	void CstreamingCreateRCMJob (CSTREAMING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("CstreamingFSMInput")
	XSTATUS	stat = X_OK;

	stat = PSC_RCM_CreateCstreamingJob(this->src_prog_id, &this->job_handle);

	if(stat!=XSTATUS_OK)
	{
		XDEBUG_LOW_REPORT_2 ( 0u, "Failed to create RCM job for prog ID :%d stat:%d", this->src_prog_id, stat );
		CstreamingFSMInput (this, E_CSTREAMING_INP_FATAL, XTRUE);
	}
	else
	{
		XDEBUG_LOW_REPORT_2 ( 0u, "RCM job for prog ID :%d is:%d", this->src_prog_id, this->job_handle );
		CstreamingFSMInput (this, E_CSTREAMING_INP_RCM_ACQUIRE_RESOURCES, XTRUE);
	}
}

/*----------------------------------------------------------------------------*/
PRVFUNC	void CstreamingAllocateResources (CSTREAMING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("CstreamingAllocateResources")
	XSTATUS		stat = X_OK;
	XCONNID		conn_id;

	XDEBUG_LOW_REPORT_1 ( 0u, "Allocating CODEC resource for job:%d", this->job_handle );

	stat = PSC_RCM_AssignCstreamingResources(this->job_handle, &this->con_id);

	XDEBUG_LOW_REPORT_2 (0u, "Resource allocation status of job %d is %d", this->job_handle, stat );

	if(stat==PSC_RCM_ERR_WAIT_CODEC_RETRY)
	{
		CstreamingFSMInput (this, E_CSTREAMING_INP_WAIT_FOR_RETRY, XTRUE);
	}
	else if(stat==XSTATUS_OK)
	{
		CstreamingFSMInput (this, E_CSTREAMING_INP_RCM_RESOURCES_ACQUIRED, XTRUE);
	}
	else
	{
		CstreamingFSMInput (this, E_CSTREAMING_INP_FATAL, XTRUE);
	}
}

/*----------------------------------------------------------------------------*/
PRVFUNC	void CstreamingConfigureConnection (CSTREAMING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("CstreamingConfigureConnection")
	XSTATUS 	stat = X_OK;

	stat = PANEL_CstreamingConfigure(this->con_id, &this->src, &this->dest, &this->xcon, XFALSE, XDURATION_MAX, XDURATION_MAX, XFALSE );

	XDEBUG_LOW_REPORT_2 (0u, "stat:%d xcon:%d", stat, this->xcon );

	if(stat==XSTATUS_OK)
	{
		/* No need to wait for core's callback, proceed to next state */
		CstreamingFSMInput (this, E_CSTREAMING_INP_PANEL_CONFIGURED, XTRUE);
	}
	else if (stat==XSTATUS_ASYNCHRONOUS)
	{
		/* Need to wait until callback comes from core */
	}
	else
	{
		XDEBUG_LOW_REPORT_1 (0u, "Posting FATAL notification to unified player from cstreaming session %d", this );
		PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, 0);
		CstreamingFSMInput (this, E_CSTREAMING_INP_FATAL, XTRUE );
	}
}

/*----------------------------------------------------------------------------*/
PRVFUNC	void CstreamingWaitForRCMToRetry (CSTREAMING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("CstreamingWaitForRCMToRetry")
	XSTATUS 	stat = X_OK;

	PLAYER_Notify(this, this ->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_START_SUSPENDED, 0 );

	XDEBUG_LOW_REPORT_1 (0u, "Wait for RCM's retry instruction for job:%d", this->job_handle);
}

/*----------------------------------------------------------------------------*/
PRVFUNC void CstreamingRunConnection (CSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("CstreamingRunConnection")
    XSTATUS     stat = X_OK;

    if (stat==X_OK)
    {
        stat = PANEL_AllowRun (this->xcon);
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
#if 0
    if (stat==XSTATUS_OK)
    {
        XDEBUG_LOW_REPORT_0 (0u, "CORE returns OK so Move to running state directly");
        CstreamingFSMInput (this, E_CSTREAMING_INP_RUNNING, XTRUE );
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
        CstreamingFSMInput (this, E_CSTREAMING_INP_FATAL, XTRUE );
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC	void CstreamingHandleRunning (CSTREAMING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("CstreamingHandleRunning")

	XSTATUS 	stat = X_OK;

	PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_RUNNING, 0);

}

/*----------------------------------------------------------------------------*/
PRVFUNC	void CstreamingHandleStopRequest (CSTREAMING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("CstreamingHandleStopRequest")
	XSTATUS 	stat = X_OK;

	PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, this->stop_error);

	stat = PANEL_StopCstreaming(this->xcon, this->stop_mode, this->stop_error);
#if 0
	if(stat==XSTATUS_OK)
	{	/* No handling is required. Wait until core's callback */

		/* CstreamingFSMInput (this, E_CSTREAMING_INP_STOPPED, XTRUE ); */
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
PRVFUNC void CstreamingHandleFatalErrorInRun (CSTREAMING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("CstreamingHandleFatalErrorInRun")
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
PRVFUNC void CstreamingHandleFatalErrorInConfiguring (CSTREAMING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("CstreamingHandleFatalErrorInConfiguring")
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
PRVFUNC	void CstreamingReleaseConnection (CSTREAMING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("CstreamingReleaseConnection")
	XSTATUS 	stat = X_OK;

	PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, 0);

	//stat = PANEL_AllowRelease(this ->xcon);
	stat = PANEL_CstreamingAllowRelease(this->xcon, this->stop_error);

	if(stat==XSTATUS_OK)
	{
		/* No handling is required. Wait until core's callback */
		/* CstreamingFSMInput (this, E_CSTREAMING_INP_RELEASED, XTRUE ); */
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
PRVFUNC	void CstreamingHandleFatalErrorInStopping (CSTREAMING_SESSION *this)
{
	XDEBUG_DEFINE_FUNC("CstreamingHandleFatalErrorInStopping")
	XSTATUS 	stat = XSTATUS_ERROR;
	if(this->player_reason == PLAYER_ERROR_REASON_HTTP_NETWORK_DOWN)
	{
		PANEL_CstreamingAllowRelease(this->xcon, this->stop_error);
		stat = X_OK;
	}
	ASSERT_STAT
}

/*----------------------------------------------------------------------------*/
PRVFUNC void CstreamingCleanup (CSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("CstreamingCleanup")
    XSTATUS     stat = X_OK;
    XULONG      play_count;
    LONG        unique_id = this->unique_id;

    stat = XCATALOG_GetPropNumber(this ->cat_handle, this->prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, &play_count );

    if(stat==XSTATUS_OK)
    {
        play_count --;
        stat = XCATALOG_SetPropNumber (this->cat_handle, this->prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT, play_count );
    }

    if(this->job_handle!=PSC_RCM_JOB_HANDLE_ILLEGAL)
    {
        PSC_RCM_ReleaseCstreamingResources(this->job_handle, XTRUE);
        PSC_RCM_ReleaseCstreamingResources(this->job_handle, XFALSE);
        PSC_RCM_DestroyJob(this->job_handle);
    }
    this->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
    CstreamingTurnHDDOff(this);
    CstreamingFree(this);

    /*this entries are no longer valid; pass NULL*/
    PLAYER_Notify((PLAYER_SESSION_HANDLE)NULL, unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_NONE, 0);
}

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS CstreamingConvertXstatusToPstatus(XSTATUS Xstat)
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
		case CSTREAMING_ERR_ALREADY_RUNNING:
						 Pstat = PLAYER_ERROR_ENTRY_EXISTS_ALREADY;
						 break;
		case CSTREAMING_ERR_NOT_FOUND:
				Pstat = PLAYER_ERROR_MAX_LIMIT_REACHED;
				break;
		case XINFO_WARN_NO_MATCH:
				Pstat = PLAYER_ERROR_PROG_NOT_FOUND;
				break;
		case CSTREAMING_ERR_XTV_NOT_ENTITLED:
				Pstat = PLAYER_ERROR_NOT_ENTITLED;
				break;

		case CSTREAMING_ERR_EVENT_PART_OF_RB:
				Pstat = PLAYER_ERROR_PLUGIN_NOT_READY_FOR_SRC;
				break;
		default:
			             Pstat = PLAYER_ERROR_UNKNOWN;
	}
	return Pstat;
}

PRVFUNC XSTATUS CstreamingTurnHDDOn ( CSTREAMING_SESSION *this )
{
	XDEBUG_DEFINE_FUNC ("CstreamingTurnHDDOn")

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

PRVFUNC XSTATUS CstreamingTurnHDDOff (CSTREAMING_SESSION *this )
{
	XDEBUG_DEFINE_FUNC ("CstreamingTurnHDDOff")

	XSTATUS stat = XSTATUS_OK;


	if (stat == X_OK)
		stat = PANEL_PowerDeviceOFF(E_XPVR_DRIVE_USER_PLAY,this->drive_handle);

	XDEBUG_LOW_REPORT_2 (0u, "stat:%d drive_handle:%d", stat, this->drive_handle );

	return stat;
}
#ifdef XTVSER_FEATURE_PVR_WITH_DRM

PUBFUNC XSTATUS Cstreaming_GetLicense(
				_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{
	XDEBUG_DEFINE_FUNC("CStreaming_GetLicense")

	XSTATUS 			stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	XUCHAR				index = 0;
	XCATHANDLE 			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE 		prog_handle = XPROGHANDLE_ILLEGAL;
	CSTREAMING_SESSION 		*this;
	XUCHAR      *license = NULL;
	XBIGDATA		licenseData;
    SUBLICENSE_ASSIGNMENT subLicenseAssignment;
	XDATA      sublicenseData;
	XUCHAR		sub_license[MAX_DRM_SUB_LICENSE_LEN];
    META_TIME play_position;


	/* lock the transcode module data */
	CSTR_LOCK();

	/* locate object according to program id */
	for (index = 0; index < CSTREAMING_MAX_SESSIONS; index ++)
	{
		if(CstreamingSession[index].IsInUse && (CstreamingSession[index].xcon==xcon))
		{
			this = &CstreamingSession[index];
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
            XI64SetLong(&play_position,0x00,0x00);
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
	CSTR_UNLOCK();

	XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	return stat;
}

/*Getting the content encryption type property for the catalog entries while playback*/
PUBFUNC XSTATUS Cstreaming_GetEncryptionType(_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{

    XDEBUG_DEFINE_FUNC("Cstreaming_GetEncryptionType")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    CSTREAMING_SESSION        *this;
	XUCHAR				index = 0;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;

    XCONTENT_ENCRYPTION_TYPE encryption_type = XCONTENT_ENCRYPTION_TYPE_UNDEF;

   /* lock the transcode module data */
	CSTR_LOCK();

		/* locate object according to program id */
	for (index = 0; index < CSTREAMING_MAX_SESSIONS; index ++)
	{
		if(CstreamingSession[index].IsInUse && (CstreamingSession[index].xcon==xcon))
		{
			this = &CstreamingSession[index];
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
	 CSTR_UNLOCK();

	 XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	 return stat;

}
#endif

