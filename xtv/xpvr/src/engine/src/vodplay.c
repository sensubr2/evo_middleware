
/******************************************************************************\

  Copyright (C) 2006: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: 			vodplay.c
  Originated by  	:			Moshe Pfeffer On  : 7/17/2006
  ==============================================================================
  \Implementation Details:
   		This module implements management layer of the PSC Pull VOD Play feature and of
		the states the program or trailer goes through during the play. Each VOD Play
		session is instantiated as an object encapsulating data and functionality
		necessary for play management. Central to the implementation is a VOD Play State
		Machine which manages the underlying PVR PANEL layer that controls VOD Play.
		A VOD Play management session is identified by:
		
			a. A Source Locator; and
			b. A Destination (locator).

		Both items are supplied at instantiation time, along with speed and starting
		location and other parameters.  If a program Id is supplied it is used to
		update the catalog.

		The module interfaces via the PVR module with the EPG (XT037) and with the
		PVR PANEL. It receives messages from the PANEL. It sends messages to itself
		(to transfer processing to it's own task, to the PSC Component (of which it is
		part), and to the EPG.

		Note: This module provides the implementation.  The interface to the client
		is provided by the PVR.C module's X037 API.  

\******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
#include "pvr_common.h"

/* project include files */
#include "fsm.h"
#include "xinfo.h"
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
#include "vodplay.h"
#include "appfunc.h"
#include "xstring.h"
#include "pvr_type2str.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/
/* Possible state machine events */
typedef enum E_VOD_PLAY_INP_ {
    E_VOD_PLAY_INP_NULL,			/* Unused */
    E_VOD_PLAY_INP_RUN,             /* Occurs when a request is issued to PANEL to start VOD Play */
    E_VOD_PLAY_INP_ABORT,     		/* Occurs when a request is issued to PANEL to stop VOD Play */
	E_VOD_PLAY_INP_ERROR,     		/* Occurs when an error is received from PANEL or MW */
	E_VOD_PLAY_INP_RUNNING,         /* Occurs when PANEL or MW reports VOD Play is running */
	E_VOD_PLAY_INP_STOPPED,         /* Occurs when PANEL or MW reports that VOD Play stopped normally */
	E_VOD_PLAY_INP_RELEASED	        /* Occurs when VOD Play PANEL & MW resources have been released */
} E_VOD_PLAY_INPUT;

/* State machine states */

/* VOD Play states reflect the state and interaction of the VOD Play module
 * with the underlying (software) machinery used to manage and play the VOD. */

typedef enum E_VOD_PLAY_INT_ST_ {
	E_VOD_PLAY_INT_ST_NULL,			/* Idle. (Resources released) */
    E_VOD_PLAY_INT_ST_WAIT_RUN,		/* VOD Play requested. (Waiting/Check for "Running" response) */
    E_VOD_PLAY_INT_ST_RUNNING,      /* VOD Play is active and Running. */
    E_VOD_PLAY_INT_ST_WAIT_STOP,    /* Stop of VOD Play requested. (Waiting/Check for "Stopped" response) */
    E_VOD_PLAY_INT_ST_WAIT_RELEASE	/* Release of Xconnection requested. (Waiting/Check for Release) */
} E_VOD_PLAY_INT_STATES;

/* maximum length of the string describing a state */
#define MAX_STATE_STRING_LEN 30


typedef XULONG VOD_PLAY_SESSION_ID;

/* structure stored per VOD Play */
typedef struct VOD_PLAY_SESSION_ {
	VOD_PLAY_SESSION_ID	session_id;				/* id of the current playback session */

	/* internal data */
	XPROGRAM_ID 		prog_id; 				/* Catalog ID of the item (optional) */
	XLOCATOR			src;					/* VOD Play source */
	XLOCATOR			dest;					/* VOD Play destination */
	XCONNECTION 		xcon; 					/* Xconnection on which the item is playing */
	XRECORD_REASON		last_xcon_reason;   	/* Status: reason for (last) stop/error/warning. */
	XSTOP_MODE 			stop_mode;				/* Selection: stop mode (freeze/black/default) */

	XBOOL				is_preview;				/* Flag: whether the VOD Play is a preview or not */
	XBOOL				has_been_stopped; 		/* Flag: whether the VODPlay is requested to stop. */

	/* State machine */
	XHANDLE       	fsm;               			/* Handle of the state machine that manages VOD Play */

} VOD_PLAY_SESSION;

/* Illegal session identifier */
#define VOD_PLAY_SESSION_ID_ILLEGAL 0

/* Search Typedefs */

/* Filter function type declaration. A filter function may  */
/* be used to select a subset of  active VOD Play sessions. */
typedef XSTATUS (*VOD_PLAY_FILTER_FUNC) (_in_ VOD_PLAY_SESSION *this,
										 _in_ void			   *filter_data,
										 _out_ XBOOL		   *is_same);

/*
 * Search Filter Data.
 *
 * When more than one datum is needed for a filter, a struct is used to pass
 * the data. When only one item is needed for a search (i.e. Xconnection
 * a pointer to the item is passed directly, without using a typedef.
 *
 */

typedef struct {
	XLOCATOR *pSrc;
	XLOCATOR *pDest;
} VOD_PLAY_SRC_AND_DEST_FILTER_DATA;

typedef struct {
	XPROGRAM_ID prog_id;
	XLOCATOR	*pDest;
} VOD_PLAY_PROG_ID_AND_DEST_FILTER_DATA;

typedef struct {
		VOD_PLAY_SESSION_ID session_id;
		XPROGRAM_ID			prog_id;
} VOD_PLAY_SESSION_ID_AND_PROG_ID_FILTER_DATA;

/* Search Filter Typedef */
typedef struct {
	VOD_PLAY_FILTER_FUNC func;
	void				 *data;
} VOD_PLAY_FILTER;

/*****************************************************************************\
 VOD Play semaphore
\*****************************************************************************/
typedef struct _VOD_PLAY_SYNC_DATA
{
	/* Semaphore variables */
	void	*sem_handle;

	/* Task ID is 0, because currently xporting.h defines that task id cannot be 0. */
	XULONG	current_task_id;

	XBOOL	allow_task_reentrance;  /* whether VOD Play will operate reentrantly. */

	/* Number of times that the VOD Play module was entered
	   (if allow_task_reentrance is XTRUE, a single task can enter more than once.)
	 */
	int		num_entrees;
} VOD_PLAY_SYNC_DATA;


/* Message TYPEs sent to VOD Play Sessions (as of writing, there is only one: FSM Input) */
typedef enum E_VOD_PLAY_MSG_TYPE_ {
	E_VOD_PLAY_MSG_TYPE_FSM = E_PSC_NOTIFY_INTERNAL_VOD_PLAY_MODULE_RANGE_START  /* FSM Input */
} E_VOD_PLAY_MSG_TYPE;

/* Parts of a message sent to the VODPlay Module */
#define VOD_PLAY_MSG_TYPE XTYPE           /* The TYPE of message being sent to the VODPlay session */
#define VOD_PLAY_MSG_SESSION_ID info.l[1] /* The ID of the VODPlay session to receive the message */
#define VOD_PLAY_MSG_FSM_INPUT info.s[1]  /* The input to be sent to the the VODPlay session's FSM */

/***********************************************************/
/* Definitions for Debug printouts */

/* File name */
XDEBUG_DEFINE_FILE("VODPLAY", PVR)

/* Exception Processing Macros */

/* Error return */
#define EXIT_ON_ERROR {XDEBUG_ASSERT (stat == X_OK); if (stat != X_OK) {return;}}

#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

/******************************************************************************\
  \Constants
\******************************************************************************/


#ifdef XTVSER_FEATURE_PULLVOD
/******************************************************************************\
  \Function prototypes
\******************************************************************************/

/*----------------------------------------------------*/
/*            State transition functions              */
/*----------------------------------------------------*/
PRVFUNC void VODPlayWaitRunState		(_in_out_ VOD_PLAY_SESSION *this);
PRVFUNC void VODPlayRunningState		(_in_out_ VOD_PLAY_SESSION *this);
PRVFUNC void VODPlayWaitStopState		(_in_out_ VOD_PLAY_SESSION *this);
PRVFUNC void VODPlayWaitReleaseState	(_in_out_ VOD_PLAY_SESSION *this);
PRVFUNC void VODPlayHandleEnded			(_in_out_ VOD_PLAY_SESSION *this); /* Final state */

/*----------------------------------------------------*/
/*             Session management functions           */
/*----------------------------------------------------*/
PRVFUNC XSTATUS VODPlayAllocateNew			( _in_  XPROGRAM_ID prog_id,
											  _in_  XLOCATOR *pSrc,
											  _in_  XLOCATOR *pDest,
											  _out_ VOD_PLAY_SESSION **ppNew_VODPlay_session,
											  _out_ XBOOL *pIs_new );

PRVFUNC XSTATUS VODPlayFree					( _in_  VOD_PLAY_SESSION * this );

PRVFUNC XSTATUS VODPlayInitializeEntry		( _in_  VOD_PLAY_SESSION *this );

PRVFUNC XSTATUS VODPlayStartNewPlayback		( _in_  VOD_PLAY_SESSION *this,
											  _in_  XPVR_VOD_PLAY_CONFIG *pConfigParams );

PRVFUNC XSTATUS VODPlayAssignXconnid		( _in_  VOD_PLAY_SESSION *this,
											  _out_ XCONNID *pXconnid );

PRVFUNC XSTATUS VODPlayStartPlaying			( _in_  VOD_PLAY_SESSION *this,
											  _in_  XPVR_VOD_PLAY_CONFIG *pConfigParams );

PRVFUNC XSTATUS VODPlayPrepareToStop			( _in_  VOD_PLAY_SESSION *this );

PRVFUNC XSTATUS VODPlayPrepareToRelease		( _in_  VOD_PLAY_SESSION *this );

/*----------------------------------------------------*/
/*	      Search/Comparison Functions				  */
/*----------------------------------------------------*/
PRVFUNC XSTATUS VODPlayGetFilteredEntries	( _in_  XULONG			 max_num,
											  _in_  VOD_PLAY_FILTER	 *filter,
											  _out_ VOD_PLAY_HANDLE	 *pVODPlay_handles,
											  _out_ VOD_PLAY_SESSION **ppVODPlay_sessions,
											  _out_ XULONG			 *pNum_handles );

PRVFUNC XSTATUS VODPlayCompareSrcAndDest	( _in_  VOD_PLAY_SESSION *this,
											  _in_  void			 *filter_data,
											  _out_ XBOOL			 *is_same);

PRVFUNC XSTATUS VODPlayCompareProgIdandDest ( _in_  VOD_PLAY_SESSION *this,
											  _in_  void			 *filter_data,
											  _out_ XBOOL			 *is_same);

PRVFUNC XSTATUS VODPlayCompareXcon			( _in_  VOD_PLAY_SESSION *this,
											  _in_  void			 *filter_data,
											  _out_ XBOOL			 *is_same);

PRVFUNC XSTATUS VODPlayCompareDest			( _in_  VOD_PLAY_SESSION *this,
											  _in_  void			 *filter_data,
											 _out_  XBOOL			 *is_same);

PRVFUNC XSTATUS VODPlayCompareSessionId		(_in_  VOD_PLAY_SESSION  *this,
											 _in_  void				 *filter_data,
											 _out_ XBOOL			 *is_same);

PRVFUNC XSTATUS VODPlayCompareIsAnotherPlaying(_in_ VOD_PLAY_SESSION *this,
											   _in_ void			  *filter_data,
											   _out_ XBOOL			  *is_same);

/*----------------------------------------------------*/
/*    Handles, session, and pvr_index lookup functions    */
/*----------------------------------------------------*/
PRVFUNC XSTATUS VODPlayGetCatalogHandle		( _out_ XCATHANDLE *pCat_handle );

PRVFUNC	XSTATUS VODPlayGetProgramHandles	( _in_  VOD_PLAY_SESSION *this,
											  _out_ XCATHANDLE  *pCat_handle,
											  _out_ XPROGHANDLE *pProg_handle );

PRVFUNC XSTATUS VODPlayGetVODPlayHandle		( _in_  VOD_PLAY_SESSION * this,
											  _out_ VOD_PLAY_HANDLE *pVODPlay_handle );

PRVFUNC XSTATUS VODPlayGetFromVODPlayHandle	( _in_  VOD_PLAY_HANDLE  VODPlay_handle,
											  _out_ VOD_PLAY_SESSION **ppVODPlay_session );

PRVFUNC XSTATUS VODPlayFindThisBySessionId	( _in_   XULONG session_id,
											  _out_  VOD_PLAY_SESSION **ppVODPlay_session );

PRVFUNC XSTATUS VODPlayGetIndexFromHandle	( _in_  VOD_PLAY_HANDLE VODPlay_handle,
											  _out_ int *pIndex );

PRVFUNC XSTATUS VODPlayIsExistAnotherProg	( _in_ VOD_PLAY_SESSION *this,
											  _out_ XBOOL *pIs_another_prog );

/*----------------------------------------------------*/
/*          Session data retrieval functions          */
/*----------------------------------------------------*/
PRVFUNC XSTATUS VODPlayGetVODPlayState		( _in_  VOD_PLAY_SESSION *this,
										 	  _out_ VOD_PLAY_STATE *pVODPlay_state );

PRVFUNC XSTATUS VODPlayGetPosition			( _in_ VOD_PLAY_SESSION *this,
											  _out_ XDURATION  *pPosition_in_ms );

PRVFUNC XSTATUS VODPlayGetFSMState			( _in_ VOD_PLAY_SESSION *this,
											  _out_ E_VOD_PLAY_INT_STATES *pInternal_VODPlay_state );

PRVFUNC XSTATUS VODPlayGetStateStr			( _in_ VOD_PLAY_STATE VODPlay_state,
											  _out_ char *state_str );

/*----------------------------------------------------*/
/*             Message sending functions              */
/*----------------------------------------------------*/
PRVFUNC XSTATUS VODPlaySendNotify			( _in_ VOD_PLAY_SESSION *this,
								 			  _in_ E_PSC_EVENT psc_event );

PRVFUNC XSTATUS VODPlaySendMessage			( _in_  XMSG *pMsg );

PRVFUNC XSTATUS VODPlayHandleFSMInput		( _in_ VOD_PLAY_SESSION * this,
											  _in_ E_VOD_PLAY_INPUT fsm_input,
											  _in_ XBOOL is_async );

/*----------------------------------------------------*/
/*             Message handling functions             */
/*----------------------------------------------------*/

/* Xconnection Message Handler */
PRVFUNC XSTATUS VODPlayHandleXconnChanged	( _in_ E_PSC_EVENT event,
											  _in_ PSC_EVENT_DATA *pEventData );

/* Change of speed on Xconnection */
PRVFUNC XSTATUS VODPlayHandleSpeedChanged	( _in_ XLOCATOR *pDest,
											  _in_ XCONNECTION xcon,
											  _in_ XLONG speed );

/* Change of position on Xconnection */
PRVFUNC XSTATUS VODPlayHandleOffsetChanged	( _in_ XLOCATOR *pDest,
											  _in_ XCONNECTION xcon,
											  _in_ XDURATION offset );

/* Beginning/End of VOD Play on Xconnection */
PRVFUNC XSTATUS VODPlayHandleEdgeReached	( _in_ XLOCATOR *pDest,
											  _in_ XCONNECTION xcon,
											  _in_ XBOOL is_end );

/*----------------------------------------------------*/
/*           Front-panel LED support functions        */
/*----------------------------------------------------*/
/* Front panel LED support */
PRVFUNC XSTATUS VODPlayIsPrimary			( _in_ VOD_PLAY_SESSION *this,
											  _out_ XBOOL *pIs_primary );

/*----------------------------------------------------*/
/*              Module locking functions              */
/*----------------------------------------------------*/
PRVFUNC XSTATUS VODPlayLock					(void);
PRVFUNC XSTATUS VODPlayUnlock				(void);
PRVFUNC void	VODPlayInitSemaphore		(void);

/******************************************************************************\
  \Variables
\******************************************************************************/
static FSM_ENTRY VODPlayEntries[] = {

	/* Normal termination (1 entry) */
    E(  FSM_ALL_STATES,                 		/* state */
        E_VOD_PLAY_INP_ABORT,               	/* input */
        E_VOD_PLAY_INT_ST_WAIT_STOP,   			/* new state */
       (FSM_ACTION)VODPlayWaitStopState ),		/* action */

	/* Abnormal termination (1  entry) */
    E(  FSM_ALL_STATES,                 		/* state */
        E_VOD_PLAY_INP_ERROR,               	/* input */
        E_VOD_PLAY_INT_ST_WAIT_RELEASE,			/* new state */
        (FSM_ACTION)VODPlayWaitReleaseState ), 	/* action */

	/* Standard flow (5 entries) */
    E(  E_VOD_PLAY_INT_ST_NULL,					/* state */
        E_VOD_PLAY_INP_RUN,  			 		/* input */
        E_VOD_PLAY_INT_ST_WAIT_RUN,				/* new state */
        (FSM_ACTION)VODPlayWaitRunState ),		/* action */

    E(  E_VOD_PLAY_INT_ST_WAIT_RUN,   			/* state */
        E_VOD_PLAY_INP_RUNNING,   				/* input */
        E_VOD_PLAY_INT_ST_RUNNING,				/* new state */
        (FSM_ACTION)VODPlayRunningState ), 		/* action */

	E(	E_VOD_PLAY_INT_ST_WAIT_RUN,				/* state */
		E_VOD_PLAY_INP_STOPPED,					/* input */
		E_VOD_PLAY_INT_ST_WAIT_RELEASE,			/* new state */
		(FSM_ACTION)VODPlayWaitReleaseState ),	/* action */

    E(  E_VOD_PLAY_INT_ST_WAIT_STOP,        	/* state */
        E_VOD_PLAY_INP_STOPPED,   				/* input */
        E_VOD_PLAY_INT_ST_WAIT_RELEASE,			/* new state */
		(FSM_ACTION)VODPlayWaitReleaseState ), 	/* action */

    E(  E_VOD_PLAY_INT_ST_WAIT_RELEASE,        	/* state */
        E_VOD_PLAY_INP_RELEASED,   				/* input */
        E_VOD_PLAY_INT_ST_NULL,          		/* new state */
		(FSM_ACTION)VODPlayHandleEnded ),		/* action */

	/* Null effects (4 entries) */
	E(  E_VOD_PLAY_INT_ST_NULL,					/* state */
        E_VOD_PLAY_INP_ABORT,  			 		/* input */
		E_VOD_PLAY_INT_ST_NULL,					/* new state */
        (FSM_ACTION)XNULL ),  					/* action */

	E(  E_VOD_PLAY_INT_ST_WAIT_STOP,        	/* state */
        E_VOD_PLAY_INP_ABORT,   				/* input */
        E_VOD_PLAY_INT_ST_WAIT_STOP,        	/* new state */
		(FSM_ACTION) XNULL ),					/* action */

    E(  E_VOD_PLAY_INT_ST_WAIT_RELEASE,        	/* state */
        E_VOD_PLAY_INP_ABORT,   				/* input */
        E_VOD_PLAY_INT_ST_WAIT_RELEASE,			/* new state */
		(FSM_ACTION)XNULL ),					/* action */

    E(  E_VOD_PLAY_INT_ST_WAIT_RELEASE,        	/* state */
        E_VOD_PLAY_INP_ERROR,   				/* input */
        E_VOD_PLAY_INT_ST_WAIT_RELEASE,        	/* new state */
		(FSM_ACTION) XNULL )					/* action */
};

/* VOD Play sessions */
static VOD_PLAY_SESSION VODPlaySessions[VOD_PLAY_MAX_HANDLES_NUM];

/* Number of "living" VOD Play sessions */
static XUSHORT VODPlay_num_sessions_in_use;

/* Running counter for allocating session ids */
static XULONG VODPlay_next_session_id = 0;

/* Cleanup Process: VOD Play disable */
static XBOOL IsVODPlayDisabled = XFALSE;

/* Primary VOD Play destination locator */
static XLOCATOR VODPlay_primary_dest;

/* Message status counters. */
static	XULONG		VODPlay_sent_int_msg;      /* Count of internal messages sent */
static	XULONG		VODPlay_received_int_msg;  /* Count of internal messages received */
static	XULONG		VODPlay_delivered_int_msg; /* Count of internal messages delivered */

/* VOD Play Semaphore */
static VOD_PLAY_SYNC_DATA	VODPlay_sync_data;
static XBOOL				VODPlay_catalog_available = XTRUE; /* Flag: catalog lock available */

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_Init(void)
{
	XDEBUG_DEFINE_FUNC("VODPlay_Init")

  	XSTATUS		stat = X_OK;
  	int			i	 = 0;

	FSM_INIT	init; /* FSM initialization structure */

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

  	/* Initialize the entire VODPlaySessions list to null values. */
  	memset(VODPlaySessions, 0, sizeof(VOD_PLAY_SESSION) * VOD_PLAY_MAX_HANDLES_NUM);

	/* Set the common parts of the FSM Initialization for all VOD Play Sessions. */
	memset( &init, 0, sizeof(FSM_INIT));

	init.num_entries	 = NELEMENTS(VODPlayEntries);
	init.entries		 = VODPlayEntries;
	init.data			 = (void *)(&(VODPlaySessions[i]));

	strcpy((char *)init.name, "");


	/* For each potential VOD Play Session create   */
	/* an associated finite state machine.          */

 	for (i = 0; i < VOD_PLAY_MAX_HANDLES_NUM; i++) {
  		init.data						= (void *)(&VODPlaySessions[i]);
 		VODPlaySessions[i].fsm			= FSM_Init(&init);
		VODPlaySessions[i].session_id	= VOD_PLAY_SESSION_ID_ILLEGAL;   /* Initially unused */
  	}
	VODPlay_num_sessions_in_use = 0;

	/* Set the primary VOD Play destination. */
	XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_MakeDecoder. decoder_id:%u", XPVR_PRIMARY_DECODER_ID);

	XMW_LOCATOR_MakeDecoder (XPVR_PRIMARY_DECODER_ID, &VODPlay_primary_dest);

	TYPE2STR_EAPI_XLOCATOR(&VODPlay_primary_dest, src_str);
	XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_MakeDecoder. xlocator:%s", src_str);
	/* Initialize internal message counters. */
	VODPlay_sent_int_msg	  = 0;
	VODPlay_received_int_msg  = 0;
	VODPlay_delivered_int_msg = 0;


  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_Term(void) {

	/* This Function must not be called by PSC itself */
	XDEBUG_DEFINE_FUNC("VODPlay_Term")

    VOD_PLAY_HANDLE	VODPlayHandles[VOD_PLAY_MAX_HANDLES_NUM];
    unsigned long	ticksPerTenthSec;
    XBOOL			PendingStop = XTRUE;
  	XSTATUS			stat		= X_OK;
	XULONG			num			= 0;
	XUSHORT			i			= 0;

	ticksPerTenthSec = (0.1) * X_NDS_OS_Time_Tick_Per_Sec();

	/* Issue stop orders for all VODPlays, and wait until all have stopped. */
    while (PendingStop == XTRUE) {
        PendingStop = XFALSE;
        stat = VODPlay_GetHandles(VOD_PLAY_MAX_HANDLES_NUM, VODPlayHandles, &num);
        if (stat == X_OK) {
			PendingStop = (num > 0) ? XTRUE : XFALSE;

            for (i = 0 ; i < num ; i++) {
				stat = VODPlay_Stop(VODPlayHandles[i], XSTOP_MODE_DEFAULT);
         		/* Ignore Play_Stop status */
				stat = X_OK;
            }
        }

		X_NDS_OS_Time_Delay(ticksPerTenthSec);
  	}

	/* Clear finite state machines for all VOD Play sessions. */
	for( i = 0; i < VOD_PLAY_MAX_HANDLES_NUM; i++ )
	{
		if( 0 != VODPlaySessions[ i ].fsm ) {
			FSM_Term( VODPlaySessions[ i ].fsm );
			VODPlaySessions[ i ].fsm = 0;
		}
	}

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_DebugDisplay(void)
{
	XDEBUG_DEFINE_FUNC("")

  	XSTATUS	stat = X_OK;

#ifdef PSC_DEBUG_ON

  	XSTATUS			lock_stat		= X_ERROR;
	VOD_PLAY_HANDLE	VODPlay_handle	= VOD_PLAY_HANDLE_ILLEGAL;		  /* current entry's handle */
	VOD_PLAY_STATE	VODPlay_state	= E_VOD_PLAY_STATE_UNDEF;		  /* state of current entry */
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
	static XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";	/* string representing destination */

	int				i				= 0;
	int				count			= 0;							  /* count of active sessions */

	char			state_str [MAX_STATE_STRING_LEN]			= ""; /* string representing session state */

	/* Lock the VODPlay module data. */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
		stat = lock_stat;
	}

	XDEBUG_LOW_REPORT_0(0u,"========== VOD Play sessions =========\n");

	/* Print internal message counters. */
	XDEBUG_LOW_REPORT_3(0u, "--- Internal messages sent/received/delivered = %lu/%lu/%lu ---",
					VODPlay_sent_int_msg, VODPlay_received_int_msg, VODPlay_delivered_int_msg );
	if( (VODPlay_sent_int_msg >= 0x7FFFFFFF)     ||
		(VODPlay_received_int_msg >= 0x7FFFFFFF) ||
		(VODPlay_delivered_int_msg >= 0x7FFFFFFF) )
	{
		XDEBUG_LOW_REPORT_0(0u, "------ Resetting Internal message counters -------" );
		VODPlay_sent_int_msg	  = 0;
		VODPlay_received_int_msg  = 0;
		VODPlay_delivered_int_msg = 0;
	}

	/* Print session count. */
	XDEBUG_LOW_REPORT_2(0u, "Sessions in use (used): %d (%d)\n",
					VODPlay_num_sessions_in_use, VODPlay_next_session_id);

	/* Print information on each valid session. */
  	for (i = 0; i < VOD_PLAY_MAX_HANDLES_NUM; i++) {
		if (VODPlaySessions[i].session_id != VOD_PLAY_SESSION_ID_ILLEGAL) {
			count++;
			stat = VODPlayGetVODPlayHandle (&(VODPlaySessions[i]), &VODPlay_handle);

			/* Obtain the external state and convert it to a string. */
			if (stat == X_OK) {
				stat = VODPlayGetVODPlayState(&(VODPlaySessions[i]), &VODPlay_state);
			}

			if (stat == X_OK) {
                stat = VODPlayGetStateStr (VODPlay_state, state_str);
			}

			/* Convert the item's source to a string. */
			if (stat == X_OK) {
				stat = TYPE2STR_Xlocator (&(VODPlaySessions[i].src), src_str);
			}

			/* Convert the item's destination to a string. */
			if (stat == X_OK) {
				stat = TYPE2STR_Xlocator (&(VODPlaySessions[i].dest), dest_str);
			}

			/* Print the session information. */
			XDEBUG_LOW_REPORT_8(0u,"%d] VODPlay_handle:0x%x, session: %lu, prog_id: %d, "
							 "xcon: %d, state: %s, src: %s, dest: %s\n",
							 i, VODPlay_handle, VODPlaySessions[i].session_id,
							 VODPlaySessions[i].prog_id, VODPlaySessions[i].xcon,
							 state_str, src_str, dest_str);
		}
	}

	if (count != VODPlay_num_sessions_in_use) {
		XDEBUG_LOW_REPORT_2(0u,"Critical error: should be %d sessions in use, but found %d.\n",
						VODPlay_num_sessions_in_use, count);
	}
		
	XDEBUG_LOW_REPORT_0(0u,"======================================\n");

	/* Unlock the VODPlay module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

#endif /* PSC_DEBUG_ON */

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
{
	XDEBUG_DEFINE_FUNC("VODPlay_Notify")

  	XSTATUS	stat		= X_OK;
  	XSTATUS	lock_stat	= X_ERROR;

	/* Lock the VODPlay module data. */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		/* Pass notification to the appropriate function according to type of change. */
		switch (event) {
			case  E_PSC_EVENT_XCON_VOD_PLAY_CREATED:
			case  E_PSC_EVENT_XCON_VOD_PLAY_DESTROYED:
			case  E_PSC_EVENT_XCON_VOD_PLAY_START:
			case  E_PSC_EVENT_XCON_VOD_PLAY_STOPPED:
			case  E_PSC_EVENT_XCON_VOD_PLAY_WARNING:
			case  E_PSC_EVENT_XCON_VOD_PLAY_ERROR:
			case  E_PSC_EVENT_XCON_VOD_PLAY_SPEED_CHANGED:
			case  E_PSC_EVENT_XCON_VOD_PLAY_OFFSET_CHANGED:
			case  E_PSC_EVENT_XCON_VOD_PLAY_BEGIN_REACHED:
			case  E_PSC_EVENT_XCON_VOD_PLAY_END_REACHED:
				stat = VODPlayHandleXconnChanged (event, pEventData);
				break;
			default:
				break;
		} /* switch */
	}

	/* Unlock the VOD Play module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_ReceiveMsg (_in_  XMSG *msg)
{
	XDEBUG_DEFINE_FUNC("VODPlay_ReceiveMsg")

  	XSTATUS	stat			= X_OK;
  	XSTATUS	lock_stat		= X_ERROR;
  	VOD_PLAY_SESSION *this	= XNULL; /* VOD Play session to receive the message */

	/* lock the VODPlay module data */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
        stat = lock_stat;
	}

	if (stat == X_OK) {
		VODPlay_received_int_msg++;  /* Count the internal message as received. */
	}

	/* Locate the message target. */
	if (stat == X_OK) {
		stat = VODPlayFindThisBySessionId (msg->VOD_PLAY_MSG_SESSION_ID, &this);
	}

	/* Dispatch the message to the appropriate handler. */
	if (stat == X_OK) {
  		switch (msg -> VOD_PLAY_MSG_TYPE) {
			case E_VOD_PLAY_MSG_TYPE_FSM:
				stat = VODPlayHandleFSMInput (this, msg->VOD_PLAY_MSG_FSM_INPUT, XFALSE);
				if (stat == X_OK) {
					VODPlay_delivered_int_msg++;  /* Count the internal message as delivered */
				}

				break;
			default:
				XDEBUG_ASSERT_ZERO ("Unknown message type");
				break;
  		}
	}

	/* unlock the VOD Play module data */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_Start(	_in_  XLOCATOR				*pSrc,
								_in_  XLOCATOR				*pDest,
								_in_  XPVR_VOD_PLAY_CONFIG	*pConfigParams,
								_out_ VOD_PLAY_HANDLE		*pVODPlay_handle)
{
	XDEBUG_DEFINE_FUNC("VODPlay_Start")

	XSTATUS			stat				= X_OK;
  	XSTATUS			lock_stat			= X_ERROR;
	VOD_PLAY_SESSION *pVODPlaySession	= XNULL;	/* the VOD Play session object */
	XBOOL			is_new				= XFALSE;	/* whether this is a new VOD Play or not */
	XBOOL			isPVREnabled		= XTRUE;
#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
	static XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";	/* string representing destination */
#endif

	*pVODPlay_handle = VOD_PLAY_HANDLE_ILLEGAL;

	/* Check if VOD Play is disabled. */
    if (VODPlay_GetIsVODPlayDisabled() == XTRUE) {
        stat = X_ERROR;
    }

	/* lock the VOD Play module data */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
		stat 	  = lock_stat;
	}

	/* Check PVR functionality permission (CA-controlled). */
	if (stat == X_OK)
		stat = XPVR_GetEnabled(&isPVREnabled, NULL);

	if (stat == X_OK && isPVREnabled == XFALSE)
		stat = XSTATUS_PVR_NOT_ENABLED;

	/* Allocate a new VOD Play session (or return existing VOD Play session). */
	if (stat == X_OK) {
        stat = VODPlayAllocateNew (pConfigParams->prog_id, pSrc, pDest, &pVODPlaySession, &is_new);
	}

	/* If this is a new VOD Play configure and start it. */
	if ((stat == X_OK) && (is_new == XTRUE)) {
		pVODPlaySession -> is_preview = pConfigParams -> is_preview_mode;

		/* Set properties, setup/start xconnection & state machine function. */
        stat = VODPlayStartPlaying (pVODPlaySession, pConfigParams);

		if (stat == X_OK) {
			/*  Return the VODPlay handle. */
			stat = VODPlayGetVODPlayHandle(pVODPlaySession, pVODPlay_handle);
		} else {	/* Error during Start VODPlay. */

			/* Release the Xconnection if the start failed. */
			if (pVODPlaySession -> xcon != XCONNECTION_INVALID) {
				PANEL_Stop (pVODPlaySession -> xcon, pVODPlaySession -> stop_mode);
				PANEL_AllowRelease (pVODPlaySession -> xcon);
			}

			/* Release the VODPlay session. */
            VODPlayFree (pVODPlaySession);
		}
	} else {
		/* If VOD Play already exists return an error. */
		if (stat == X_OK) {
			stat = PLAY_ERR_ALREADY_PLAYING;
		}
	}

	/* Unlock the VOD Play module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	TYPE2STR_Xlocator( &(pVODPlaySession->src), src_str);
	TYPE2STR_Xlocator( &(pVODPlaySession->dest), dest_str);
	if (stat == X_OK) {
		XDEBUG_MILESTONE_9( 0u, 
			"Started VOD Play src:%s, prog_id: %d, xcon:%d, VOD Play handle:0x%x, speed:%d, "
			"origin:%d, position_in_ms:%d, dest:%s, stat:%d \n",
			src_str, pConfigParams->prog_id, pVODPlaySession->xcon, *pVODPlay_handle, pConfigParams->speed,
			pConfigParams->origin, pConfigParams->position_in_ms, dest_str, stat);
	}
	else {
		XDEBUG_MILESTONE_5( 0u,
			"Start VOD Play FAILED src: %s, prog_id:%d, VOD Play handle:0x%x, dest:%s, stat:%d \n",
			src_str, pConfigParams->prog_id, *pVODPlay_handle, dest_str, stat);
	}
#endif

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_Stop(_in_  VOD_PLAY_HANDLE VODPlay_handle,
							 _in_  XSTOP_MODE stop_mode)
{
	XDEBUG_DEFINE_FUNC("VODPlay_Stop")

	XSTATUS				stat			 = X_OK;
  	XSTATUS				lock_stat		 = X_ERROR;
	VOD_PLAY_SESSION	*this			 = (VOD_PLAY_SESSION *) XNULL;   /* VOD Play session object */
#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
#endif
	/* Lock the VOD Play module data. */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
        stat = lock_stat;
	}

	/* Fetch the associated VOD Play session object. */
	if (stat == X_OK) {
        stat = VODPlayGetFromVODPlayHandle (VODPlay_handle, &this);
	}

	/* Set the reason as "requested". */
	if ((stat==X_OK) && (PVR_IsReasonOK (this -> last_xcon_reason) == XTRUE)) {
		this -> last_xcon_reason = E_REC_ERR_REASON_REQUESTED;
	}

	/* Send an internal message to initiate the stop process. */
	if (stat == X_OK) {
		this -> stop_mode = stop_mode;

		/* Send an internal message to initiate the requested stop process. */
		stat = VODPlaySendNotify (this, E_PSC_EVENT_VOD_PLAY_STOPPING);

		/* Issue the ABORT message asynchronously. */
		stat = VODPlayHandleFSMInput (this, E_VOD_PLAY_INP_ABORT, XTRUE);
	}

	/* Unlock the VOD Play module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	TYPE2STR_Xlocator( &this->src, src_str);
	if (stat == X_OK) {
		XDEBUG_MILESTONE_5( 0u,
			"stopped VOD Play of src: %s, prog_id:%d, xcon:%d, VOD Play handle:0x%x, stat:%d \n",
			src_str, this->prog_id, this->xcon, VODPlay_handle, stat);
	}
	else {
		XDEBUG_MILESTONE_4( 0u,
			"stopped VOD Play of src: %s, prog_id:%d, VOD Play handle:0x%x, stat:%d \n",
			src_str, this -> prog_id, VODPlay_handle, stat);
	}
#endif
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_SetSpeed(_in_ VOD_PLAY_HANDLE VODPlay_handle,
							  	 _in_ XLONG speed)
{
	XDEBUG_DEFINE_FUNC("VODPlay_SetSpeed")

	XSTATUS stat			= X_OK;
  	XSTATUS	lock_stat		= X_ERROR;
	VOD_PLAY_SESSION *this	= XNULL;   /* VOD Play session object */
#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
#endif
	/* internal state - (whether VOD Play running) */
	E_VOD_PLAY_INT_STATES internal_VODPlay_state = E_VOD_PLAY_INT_ST_NULL;

	/* Lock the VODPlay module data. */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
        stat = lock_stat;
	}

	/* Fetch the associated VOD Play session object */
	if (stat == X_OK) {
        stat = VODPlayGetFromVODPlayHandle (VODPlay_handle, &this);
	}
	/* Check the state - speed may be set only if the connection is running. */
	if (stat == X_OK) {
        stat = VODPlayGetFSMState (this, &internal_VODPlay_state);
	}

	if (stat == X_OK) {
		/* If currently running, call the PANEL to set the speed. */
		if (internal_VODPlay_state == E_VOD_PLAY_INT_ST_RUNNING) {
			stat = PANEL_VODPlaySetSpeed (this -> xcon, speed);
		} else {
			stat = PLAY_ERR_NOT_RUNNING;
		}
	}

	/* Unlock the VODPlay module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	TYPE2STR_Xlocator( &this->src, src_str);
	XDEBUG_MILESTONE_6( 0u,
					"src: %s, set speed:%d, prog_id:%d, xcon:%d, VODPlay handle:0x%x, stat:%d \n",
					src_str, speed, this->prog_id, this->xcon, VODPlay_handle, stat);
#endif
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_SetPosition(_in_  VOD_PLAY_HANDLE VODPlay_handle,
 									_in_  XPOSITION_OFFSET pos_origin,
 									_in_  XDURATION  pos_in_ms)
{
	XDEBUG_DEFINE_FUNC("VODPlay_SetPosition")

	XSTATUS stat 			= X_OK;
  	XSTATUS	lock_stat 		= X_ERROR;
	VOD_PLAY_SESSION *this 	= XNULL;   /* VOD Play session object */

	E_VOD_PLAY_INT_STATES internal_VODPlay_state = E_VOD_PLAY_INT_ST_NULL; /* internal state */
		
#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
#endif
	
	/* Lock the VOD Play module data. */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
        stat = VODPlayLock ();

	}

	/* Fetch the associated VODPlay session object. */
	if (stat == X_OK) {
        stat = VODPlayGetFromVODPlayHandle (VODPlay_handle, &this);
	}

	if (stat == X_OK) {
        stat = VODPlayGetFSMState (this, &internal_VODPlay_state);
	}
	/* Check the state - offset may be set only if the connection is running. */
	if (stat == X_OK) {
		/* If currently running, call panel to set the offset. */
		if (internal_VODPlay_state == E_VOD_PLAY_INT_ST_RUNNING) {
			stat = PANEL_VODPlaySetOffset (this -> xcon, pos_origin, pos_in_ms);
		} else {
			stat = PLAY_ERR_NOT_RUNNING;
		}
	}
	/* unlock the VODPlay module data */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	TYPE2STR_Xlocator( &this->src, src_str);
	XDEBUG_MILESTONE_7( 0u,
		"set position src: %s, origin:%d, position:%d, prog_id:%d, xcon:%d, VODPlay handle:0x%x, stat:%d \n",
		src_str, pos_origin, pos_in_ms, this->prog_id, this->xcon, VODPlay_handle, stat);
#endif
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_GetState(	_in_  VOD_PLAY_HANDLE VODPlay_handle,
									_out_ VOD_PLAY_STATE *pVODPlay_state  )
{
	XDEBUG_DEFINE_FUNC("VODPlay_GetState")

	XSTATUS stat			= X_OK;
  	XSTATUS	lock_stat		= X_ERROR;
	VOD_PLAY_SESSION *this	= XNULL;   /* VOD Play session object */

	/* internal VODPlay state of the VODPlay object */
	E_VOD_PLAY_INT_STATES internal_VODPlay_state = E_VOD_PLAY_INT_ST_NULL;

	*pVODPlay_state = E_VOD_PLAY_STATE_UNDEF;

	/* Lock the VODPlay module data. */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated VODPlay session object. */
	if (stat == X_OK) {
        stat = VODPlayGetFromVODPlayHandle (VODPlay_handle, &this);
	}

	if (stat == X_OK) {
		stat = VODPlayGetVODPlayState(this, pVODPlay_state);
	}

	/* Unlock the VODPlay module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_GetProgram(_in_  VOD_PLAY_HANDLE VODPlay_handle,
								   _out_ XPROGRAM_ID *pProg_id)
{
	XDEBUG_DEFINE_FUNC("VODPlay_GetProgram")

	XSTATUS			 stat		= X_OK;
  	XSTATUS			 lock_stat  = X_ERROR;
	VOD_PLAY_SESSION *this		= XNULL;   /* VODPlay session object */

	*pProg_id = XPROGRAM_ID_ILLEGAL;

	/* Lock the VODPlay module data. */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
        stat = lock_stat;
	}

	/* Fetch the associated VODPlay session object. */
	if (stat == X_OK) {
        stat = VODPlayGetFromVODPlayHandle (VODPlay_handle, &this);
	}

	/* Return the program id. */
	if (stat == X_OK) {
		*pProg_id = this -> prog_id;
	}

	/* Unlock the VODPlay module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_GetXcon(_in_  VOD_PLAY_HANDLE VODPlay_handle,
								_out_ XCONNECTION *pXcon)
{
	XDEBUG_DEFINE_FUNC("VODPlay_GetXcon")

	XSTATUS stat			= X_OK;
  	XSTATUS	lock_stat		= X_ERROR;
	VOD_PLAY_SESSION *this	= XNULL;   /* VODPlay session object */

	*pXcon = XCONNECTION_INVALID;

	/* lock the VODPlay module data */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated VODPlay session object. */
	if (stat == X_OK) {
        stat = VODPlayGetFromVODPlayHandle (VODPlay_handle, &this);
	}

	/* Retrieve the XConnection. */
	if (stat == X_OK) {
		*pXcon = this -> xcon;
	}

	/* Unlock the VODPlay module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_GetDest(_in_  VOD_PLAY_HANDLE VODPlay_handle,
								_out_ XLOCATOR  *pDest)
{
	XDEBUG_DEFINE_FUNC("VODPlay_GetDest")

	XSTATUS stat			= X_OK;
  	XSTATUS	lock_stat		= X_ERROR;
	VOD_PLAY_SESSION *this	= XNULL;   /* VODPlay session object */

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	/* Lock the VODPlay module data. */
	if (stat == X_OK) {
		lock_stat = VODPlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated VODPlay session object. */
	if (stat == X_OK) {
        stat = VODPlayGetFromVODPlayHandle (VODPlay_handle, &this);
	}

	/* Return the destination. */
	if (stat == X_OK) {

		TYPE2STR_EAPI_XLOCATOR(&(this->dest), src_str);
		XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

		stat = XMW_LOCATOR_Copy (pDest, &(this->dest));

		TYPE2STR_EAPI_XLOCATOR(pDest, dest_str);
		XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_Copy. status:%d, dest:%s", stat, dest_str);
	}

	/* Unlock the VODPlay module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_GetSpeed(_in_  VOD_PLAY_HANDLE VODPlay_handle,
								 _out_ XLONG  *pSpeed)
{
	XDEBUG_DEFINE_FUNC("VODPlay_GetSpeed")

	XSTATUS				  stat					 = X_OK;
  	XSTATUS				  lock_stat				 = X_ERROR;
	VOD_PLAY_SESSION	  *this					 = XNULL;   /* VODPlay session object */
	E_VOD_PLAY_INT_STATES internal_VODPlay_state = E_VOD_PLAY_INT_ST_NULL; /* internal state */
	PANEL_XCON_STATUS	  panel_state			 = PANEL_XCON_STATUS_UNDEFINED;
#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
#endif
	*pSpeed = 0;

	/* Lock the VODPlay module data. */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
		stat = lock_stat;
	}

	/* Fetch the associated VODPlay session object. */
	if (stat == X_OK) {
        stat = VODPlayGetFromVODPlayHandle (VODPlay_handle, &this);
	}

	/* Check the state - Speed may be obtained only if the connection is currently running. */
	if (stat == X_OK) {
        stat = VODPlayGetFSMState (this, &internal_VODPlay_state);
	}

	if (stat == X_OK) {
		/* Call the PANEL to get the speed. Only permitted if running or waiting to stop. */
		switch (internal_VODPlay_state) {
			case E_VOD_PLAY_INT_ST_RUNNING:
				stat = PANEL_VODPlayGetSpeed (this -> xcon, pSpeed);
				break;

			case E_VOD_PLAY_INT_ST_WAIT_STOP:
				stat = PANEL_GetXConStatus (this -> xcon, &panel_state);
				if ((stat == X_OK) && (panel_state == PANEL_XCON_STATUS_STOPPING)) {
					stat = PANEL_VODPlayGetSpeed (this -> xcon, pSpeed);
				}
				break;

			default:
				stat = PLAY_ERR_NOT_RUNNING;
				break;
		}
	}

	/* Unlock the VOD Play module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}
#ifdef XDEBUG_FLD_COMPILE_LEVEL
	TYPE2STR_Xlocator(&this->src, src_str);
	XDEBUG_HIGH_REPORT_4(0u,"Finished. src: %s, speed:%d, VODPlay handle:0x%x, stat:%d \n",
					src_str, *pSpeed, VODPlay_handle, stat);
#endif
	return stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS VODPlay_GetPosition(_in_  VOD_PLAY_HANDLE VODPlay_handle,
				                    _out_ XDURATION  *pPosition_in_ms)
{
	XDEBUG_DEFINE_FUNC("VODPlay_GetPosition")

	XSTATUS stat			= X_OK;
  	XSTATUS	lock_stat		= X_ERROR;
	VOD_PLAY_SESSION *this	= XNULL;   /* VODPlay session object */

	E_VOD_PLAY_INT_STATES internal_VODPlay_state = E_VOD_PLAY_INT_ST_NULL;	/* internal state */
#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
#endif
	*pPosition_in_ms = 0;

	/* Lock the VODPlay module data. */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
		stat = lock_stat;
	}

	/* Fetch the VODPlay session object to which the handle refers. */
	if (stat == X_OK) {
        stat = VODPlayGetFromVODPlayHandle (VODPlay_handle, &this);
	}

 	/* Check the state - offset may be obtained only if connection is currently running. */
	if (stat == X_OK) {
        stat = VODPlayGetFSMState (this, &internal_VODPlay_state);
	}

	if (stat == X_OK) {
		if (internal_VODPlay_state == E_VOD_PLAY_INT_ST_RUNNING) {
			/* Call the PANEL to get the offset. */
			stat = VODPlayGetPosition (this, pPosition_in_ms);
		} else {
			stat = PLAY_ERR_NOT_RUNNING;
		}
	}

	/* Unlock the VODPlay module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	TYPE2STR_Xlocator(&this->src, src_str);
	XDEBUG_HIGH_REPORT_4(0u,"finished. src: %s, position:%d, VODPlay handle:0x%x, stat:%d \n",
					 src_str, *pPosition_in_ms, VODPlay_handle, stat);
#endif
	return stat;
}

/*===========================================================================*/

/* Put comment: the module should be locked by the caller */
/* max_num is ignored if there is no stored output */
PRVFUNC XSTATUS VODPlayGetFilteredEntries( _in_  XULONG				max_num,
										   _in_  VOD_PLAY_FILTER	*filter,
										   _out_ VOD_PLAY_HANDLE	*pVODPlay_handles,
										   _out_ VOD_PLAY_SESSION   **ppVODPlay_sessions,
										   _out_ XULONG				*pNum_handles )
{
	XDEBUG_DEFINE_FUNC("VODPlay_GetFilteredEntries")

	XSTATUS stat		= X_OK;
	XBOOL	is_same		= XTRUE;
	XBOOL	is_storage  = XFALSE;
	int		count		= 0;
	int i				= 0;

	if ((pVODPlay_handles != XNULL) || (ppVODPlay_sessions != XNULL)) {
		is_storage = XTRUE;
	} else {
		is_storage = XFALSE;
	}

	/* Check input params. There must be a place to return some results. */
	if ((is_storage == XFALSE) && (pNum_handles == XNULL)) {
		stat = X_ERROR;
		return stat;
	}

	/* Iterate through sessions data structure to find all valid entries. */
	for (i = 0; (stat == X_OK) && (i < VOD_PLAY_MAX_HANDLES_NUM); i++) {
		if (VODPlaySessions[i].session_id != VOD_PLAY_SESSION_ID_ILLEGAL) {
			/* Apply the filter. */
			if (filter != XNULL) {
			    stat = filter->func(&VODPlaySessions[i], filter->data, &is_same);
			}

			if ((stat == X_OK) && is_same == XTRUE) {
				/* If past the storage size limit - stop and return error. */
				if ((is_storage == XTRUE) && (count >=  max_num)) {
					stat = XSTATUS_ERROR;
					break;
				}

				if ((stat == X_OK) && (pVODPlay_handles != XNULL)) {
					/* Place the valid VOD Play handle in the return array. */
					stat = VODPlayGetVODPlayHandle (&(VODPlaySessions[i]), &(pVODPlay_handles[count]));
				}
				if ((stat == X_OK) && (ppVODPlay_sessions != XNULL)) {
					/* Place the valid session in the return array. */
					ppVODPlay_sessions[count] = &(VODPlaySessions[i]);
				}

				if (stat == X_OK) {
					count++;
				}
			}
		}
	}

	/* Return the number of handles found. */
	if (pNum_handles != XNULL) {
		*pNum_handles = count;
	}

	return stat;
}

/*===========================================================================*/
/* Compare by source and destination */
PRVFUNC XSTATUS VODPlayCompareSrcAndDest (_in_ VOD_PLAY_SESSION	 *this,
										  _in_ void				 *filter_data,
										  _out_ XBOOL			 *is_same)
{
	XSTATUS stat;
	VOD_PLAY_SRC_AND_DEST_FILTER_DATA *actual_data;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	actual_data = filter_data;

	TYPE2STR_EAPI_XLOCATOR(actual_data->pSrc, src_str);
	TYPE2STR_EAPI_XLOCATOR(&this->src, dest_str);
	XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

	stat = XMW_LOCATOR_IsSame( actual_data->pSrc, &this->src, is_same );

	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same));

	if ((stat == X_OK) && (*is_same == XTRUE)) {
		TYPE2STR_EAPI_XLOCATOR(actual_data->pDest, src_str);
		TYPE2STR_EAPI_XLOCATOR(&this->dest, dest_str);
		XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

		stat = XMW_LOCATOR_IsSame( actual_data->pDest, &this->dest, is_same );

		XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same));
	}

	return stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS VODPlay_FindBySrcAndDest(_in_  XLOCATOR			*pSrc,
 										 _in_  XLOCATOR			*pDest,
 										 _out_ VOD_PLAY_HANDLE	*pVODPlay_handle)
{
	XDEBUG_DEFINE_FUNC("VODPlay_FindBySrcAndDest")

	XSTATUS stat			= X_OK;
  	XSTATUS	lock_stat		= X_ERROR;
	XULONG	count;


	VOD_PLAY_FILTER					  filter;
	VOD_PLAY_SRC_AND_DEST_FILTER_DATA filter_data;
#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str_buf [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
	XUCHAR *src_str = src_str_buf;
	VOD_PLAY_SESSION *pVODPlay_session;
#endif	
	/* Lock the VODPlay module data. */
	if (stat == X_OK) {
		lock_stat = VODPlayLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		filter_data.pSrc  = pSrc;
		filter_data.pDest = pDest;

		filter.func = VODPlayCompareSrcAndDest;
		filter.data = &filter_data;

		stat = VODPlayGetFilteredEntries( 1, &filter, pVODPlay_handle, XNULL, &count );

		/* If no matching item was found... */
		if ((stat == X_OK) && (count == 0)) {
			*pVODPlay_handle = VOD_PLAY_HANDLE_ILLEGAL;
			stat = PLAY_ERR_NOT_FOUND;
		}
	}

	/* Unlock the VODPlay module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	if (count > 0) {
		VODPlayGetFromVODPlayHandle(*pVODPlay_handle, &pVODPlay_session);
		TYPE2STR_Xlocator(&(pVODPlay_session->src), src_str);
	}
	else {
		src_str = (unsigned char *) "[n/a]";
	}
		
	XDEBUG_HIGH_REPORT_3(0u,"result: src:%s, VODPlay handle:0x%x, stat:%d \n",
					src_str, *pVODPlay_handle, stat);
#endif
	return stat;
}

/*===========================================================================*/
/* Compare by program id and destination. */

PRVFUNC XSTATUS VODPlayCompareProgIdAndDest (_in_ VOD_PLAY_SESSION *this,
											 _in_ void			   *filter_data,
											 _out_ XBOOL		   *is_same)
{
	XSTATUS stat;
	VOD_PLAY_PROG_ID_AND_DEST_FILTER_DATA *actual_data;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	actual_data = filter_data;

	TYPE2STR_EAPI_XLOCATOR(actual_data->pDest, src_str);
	TYPE2STR_EAPI_XLOCATOR(&this->dest, dest_str);
	XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

	stat = XMW_LOCATOR_IsSame( actual_data->pDest, &this->dest, is_same );

	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same));

	if ((stat == X_OK) && (*is_same == XTRUE)) {
		if (actual_data->prog_id != this->prog_id) {
			*is_same = XFALSE;
		}
	}

	return stat;
}
/*===========================================================================*/

PUBFUNC XSTATUS VODPlay_FindByProgramAndDest(_in_  XPROGRAM_ID	   prog_id,
 									  		 _in_  XLOCATOR  	   *pDest,
 									  		 _out_ VOD_PLAY_HANDLE *pVODPlay_handle)
{
	XDEBUG_DEFINE_FUNC("VODPlay_FindByProgramAndDest")

	XSTATUS stat 	  = X_OK;
  	XSTATUS	lock_stat = X_ERROR;

	XULONG count;

	VOD_PLAY_FILTER			  filter;
	VOD_PLAY_PROG_ID_AND_DEST_FILTER_DATA filter_data;

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str_buf [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
	XUCHAR *src_str = src_str_buf;
	VOD_PLAY_SESSION *pVODPlay_session;
#endif
	/* Lock the VODPlay module data. */
	if (stat == X_OK) {
		lock_stat = VODPlayLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		filter_data.prog_id = prog_id;
		filter_data.pDest	= pDest;

		filter.func	= VODPlayCompareProgIdAndDest;
		filter.data = &filter_data;

		stat = VODPlayGetFilteredEntries( 1, &filter, pVODPlay_handle, XNULL, &count );

		/* If no matching item was found... */
		if ((stat == X_OK) && (count == 0)) {
			stat = PLAY_ERR_NOT_FOUND;
		}
	}

	/* Unlock the VODPlay module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}

	}

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	if (count > 0) {
		VODPlayGetFromVODPlayHandle(*pVODPlay_handle, &pVODPlay_session);
		TYPE2STR_Xlocator(&(pVODPlay_session->src), src_str);
	}
	else {
		src_str = (unsigned char *) "[n/a]";
	}

	XDEBUG_HIGH_REPORT_4(0u,"result: src: %s, prog_id:%d, play handle:0x%x, stat:%d \n", 
					src_str, prog_id, *pVODPlay_handle, stat);
#endif

	return stat;
}
/*===========================================================================*/
/* Compare by Xconnection ID only */
PRVFUNC XSTATUS VODPlayCompareXcon (_in_ VOD_PLAY_SESSION *this,
								    _in_ void			  *filter_data,
								    _out_ XBOOL			  *is_same)
{
	XCONNECTION xcon;

	xcon = * (XCONNECTION *) filter_data;

	if (xcon == this->xcon) {
		*is_same = XTRUE;
	} else {
		*is_same = XFALSE;
	}

	return X_OK;
}

/*===========================================================================*/

PUBFUNC XSTATUS VODPlay_FindByXcon(_in_  XCONNECTION xcon,
								   _out_ VOD_PLAY_HANDLE * pVODPlay_handle)
{
	XDEBUG_DEFINE_FUNC("VODPlay_FindByXcon")

	XSTATUS stat 	  = X_OK;
  	XSTATUS	lock_stat = X_ERROR;

	XULONG  count;

	VOD_PLAY_FILTER			  filter;

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str_buf [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
	XUCHAR *src_str = src_str_buf;
	VOD_PLAY_SESSION *pVODPlay_session;
#endif

	if (pVODPlay_handle == XNULL) {
		return X_ERROR;
	}

	/* Lock the VODPlay module data. */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		filter.func	= VODPlayCompareXcon;
		filter.data = &xcon;
	
		stat = VODPlayGetFilteredEntries( 1, &filter, pVODPlay_handle, XNULL, &count );

		/* If no matching item was found... */
		if ((stat == X_OK) && (count == 0)) {
			stat = PLAY_ERR_NOT_FOUND;
		}
	}

	/* Unlock the VODPlay module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	if (count > 0) {
		VODPlayGetFromVODPlayHandle(*pVODPlay_handle, &pVODPlay_session);
		TYPE2STR_Xlocator(&(pVODPlay_session->src), src_str);
	}
	else {
		src_str = (unsigned char *) "[n/a]";
	}
	
	XDEBUG_HIGH_REPORT_4(0u,"result: src: %s, xcon: %d, VODPlay handle:0x%x, stat:%d \n",
					src_str, xcon, *pVODPlay_handle, stat);
#endif
	return stat;
}


/*===========================================================================*/
/* Compare by destination ID only */
PRVFUNC XSTATUS VODPlayCompareDest (_in_ VOD_PLAY_SESSION	*this,
								    _in_ void				*filter_data,
								    _out_ XBOOL				*is_same)
{
	XSTATUS	 stat;
	XLOCATOR *pDest;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	pDest = (XLOCATOR *) filter_data;

	TYPE2STR_EAPI_XLOCATOR(pDest, src_str);
	TYPE2STR_EAPI_XLOCATOR(&this->dest, dest_str);
	XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

	stat = XMW_LOCATOR_IsSame( pDest, &this->dest, is_same );

	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same));

	return stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS VODPlay_FindByDest(	_in_ XLOCATOR			*pDest,
									_out_ XULONG			*pNum_VODPlay_handles,
									_out_ VOD_PLAY_HANDLE	*pVODPlay_handle_buf )
{
	XDEBUG_DEFINE_FUNC("VODPlay_FindByDest")

	XSTATUS					  stat = X_OK;
  	XSTATUS					  lock_stat = X_ERROR;

	VOD_PLAY_FILTER			  filter;

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str_buf [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
	XUCHAR *src_str = src_str_buf;
	VOD_PLAY_SESSION *pVODPlay_session;
#endif

	if( ! XDEBUG_CHECK_ABORT(	( XNULL != pDest ) &&
								( XNULL != pNum_VODPlay_handles ) &&
								( XNULL != pVODPlay_handle_buf ) ) )
	{
		return XSTATUS_PARAM_ERROR;
	}

	/* Lock the VODPlay module data. */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
        stat =  lock_stat;
	}

	if (stat == X_OK) {
		filter.func	= VODPlayCompareDest;
		filter.data = pDest;

		stat = VODPlayGetFilteredEntries( VOD_PLAY_MAX_NUM_OF_HANDLES_PER_DEST,
										  &filter,
										  pVODPlay_handle_buf, XNULL,
										  pNum_VODPlay_handles );
	}

	/* Unlock the VODPlay module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	if (*pNum_VODPlay_handles != 0) {
		VODPlayGetFromVODPlayHandle(*pVODPlay_handle_buf, &pVODPlay_session);
		TYPE2STR_Xlocator(&(pVODPlay_session->src), src_str);
	}
	else {
		src_str = (unsigned char *) "[n/a]";
	}
	
	XDEBUG_HIGH_REPORT_3(0u,"found %d VODPlay handles, 1st src: %s, stat:%d\n",
				*pNum_VODPlay_handles, src_str, stat);
#endif
	return stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS VODPlay_FindByProgram(_in_  XPROGRAM_ID prog_id,
									  _in_  VOD_PLAY_HANDLE prev_VODPlay_handle,
									  _out_ VOD_PLAY_HANDLE * pVODPlay_handle)
{
	XDEBUG_DEFINE_FUNC("VODPlay_FindByProgram")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	VOD_PLAY_SESSION *prev_VODPlay = XNULL; /* object of previous handle */
	XBOOL is_prev_found = XFALSE;  /* whether the search loop reached
								 the previous playback position
								*/
	XBOOL is_found = XFALSE;    /* whether entry was found */
	int				i = 0;

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str_buf [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
	XUCHAR *src_str = src_str_buf;
	VOD_PLAY_SESSION *pVODPlay_session;
#endif

	/* lock the play module data */
	if (stat == X_OK) {
        lock_stat = VODPlayLock ();
		stat = lock_stat;
	}

	if (prev_VODPlay_handle == VOD_PLAY_HANDLE_ILLEGAL) {
		/* set previous found flag to true so that first entry will be retrieved */
		is_prev_found = XTRUE;
	} else {
        stat = VODPlayGetFromVODPlayHandle (prev_VODPlay_handle, &prev_VODPlay);
	}
	/* Search for the program id. */
	if (stat == X_OK) {
  		for (i = 0; i < VOD_PLAY_MAX_HANDLES_NUM; i++) {
			if ((VODPlaySessions[i].session_id != VOD_PLAY_SESSION_ID_ILLEGAL) &&
				(VODPlaySessions[i].prog_id == prog_id)) {
				if (is_prev_found == XTRUE) {
					/* if past previous item - return current item */
                    stat = VODPlayGetVODPlayHandle (&(VODPlaySessions[i]), pVODPlay_handle);
					is_found = XTRUE;
					break;
				} else {  /* no previous match found */
					/* if now found a previous item - mark that a  previous item was found */
					if ((&(VODPlaySessions[i])) ==  prev_VODPlay) {
						is_prev_found = XTRUE;
					} /* if ==  prev_playback */
				} /* else */
			} /* if == prog_id && != VOD_PLAY_SESSION_ID_ILLEGAL */
		} /* for */
	} /* if stat == X_OK */

	/* If not found return illegal handle + error. */
	if ((stat == X_OK) && (is_found == XFALSE)) {
		*pVODPlay_handle = VOD_PLAY_HANDLE_ILLEGAL;
		stat = PLAY_ERR_NOT_FOUND;
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
	}

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	if (is_found) {
		VODPlayGetFromVODPlayHandle(*pVODPlay_handle, &pVODPlay_session);
		TYPE2STR_Xlocator(&(pVODPlay_session->src), src_str);
	}
	else {
		src_str = (unsigned char *) "[n/a]";
	}
	
	XDEBUG_HIGH_REPORT_5(0u,"result: src:%s, prog_id:%d, prev_VODPlay_handle:0x%x, VODPlay handle:0x%x, stat:%d \n",
						src_str, prog_id, prev_VODPlay_handle, *pVODPlay_handle, stat);
#endif
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_GetHandles( _in_  XULONG		  max_num,
									_out_ VOD_PLAY_HANDLE *pVODPlay_handles,
									_out_ XULONG		  *pNum_handles )
{
	XDEBUG_DEFINE_FUNC("VODPlay_GetHandles")

	XSTATUS			stat;
  	XSTATUS			lock_stat = X_ERROR;

	/* Lock the VODPlay module data. */
    lock_stat = VODPlayLock ();
    stat =  lock_stat;

	if (stat == X_OK) {
		stat = VODPlayGetFilteredEntries( max_num, XNULL, pVODPlay_handles, XNULL, pNum_handles );
	}

	/* Unlock the VODPlay module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_IsTriggerForLED(_in_ VOD_PLAY_HANDLE VODPlay_handle, _out_ XBOOL *pIs_trigger)
{
	XDEBUG_DEFINE_FUNC("VODPlay_IsTriggerForLED")

	XSTATUS			 stat = X_OK;
  	XSTATUS			 lock_stat = X_ERROR;
	VOD_PLAY_SESSION *VODPlay_session;

	/* Lock the VODPlay module data. */
    lock_stat = VODPlayLock ();
    stat =  lock_stat;

	if (stat == X_OK) {
		stat = VODPlayGetFromVODPlayHandle(VODPlay_handle, &VODPlay_session);
	}
	
	if (stat == X_OK) {
		stat =  VODPlayIsPrimary(VODPlay_session, pIs_trigger);
	}

	/* Unlock the VODPlay module data. */
	if (lock_stat == X_OK) {
        lock_stat = VODPlayUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XBOOL VODPlay_GetIsVODPlayDisabled(void) {
    XDEBUG_DEFINE_FUNC("VODPlay_GetIsVODPlayDisabled")

    return IsVODPlayDisabled;
}

/*===========================================================================*/
PUBFUNC XSTATUS VODPlay_SetIsVODPlayDisabled(XBOOL new_value)
{
    XDEBUG_DEFINE_FUNC("VODPlay_SetIsVODPlayDisabled")

    IsVODPlayDisabled = new_value;
    return X_OK;
}

/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
  State transition functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC void VODPlayWaitRunState(_in_out_ VOD_PLAY_SESSION *this)
/*!<
  \Description: Handles entering (or re-entering) the Wait Run state:
	- check whether need to move immediately to the running state.
	WaitRun State represents waiting for the PANEL (and underlying
	middleware) to configure and run the requested VOD XConnection. In some
	cases (user ABORT or PANEL STOPPED), this will never happen. In such a case
	this function issues a corresponding event to the state machine which will
	cause a transition to a new state (ABORT leads to WaitStop, STOPPED leads to
	WaitRelease).
  \Parameters:
		this - the VODPlay session which was waiting for its associated Xconnection to run.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayWaitRunState")

	XSTATUS stat = X_OK;
	PANEL_XCON_STATUS con_status = PANEL_XCON_STATUS_UNDEFINED; /* status of the current playing connection */

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
#endif

	/* if the connection is already running - go to the next state synchronously */
	if (stat == X_OK) {
		stat = PANEL_GetXConStatus(this -> xcon, &con_status);
	}

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	TYPE2STR_Xlocator(&(this->src), src_str);
	XDEBUG_HIGH_REPORT_4(0u,"current conn status src:%s, prog_id:%d, con_status:%d, stat:%d \n",
		src_str, this -> prog_id, con_status, stat);
#endif

	EXIT_ON_ERROR;

	switch (con_status) {
		case PANEL_XCON_STATUS_CONFIGURING:
		case PANEL_XCON_STATUS_CONFIGURED:
		case PANEL_XCON_STATUS_ACTIVATING:
			/* Do nothing but wait for connection to start. */
			break;
		case PANEL_XCON_STATUS_ACTIVE:
			/* If connection is already running then move to running state synchronously. */
			stat = VODPlayHandleFSMInput (this, E_VOD_PLAY_INP_RUNNING, XFALSE);
			break;
		case PANEL_XCON_STATUS_STOPPING:
			/* If connection is already stopping then move to wait stopping state synchronously. */
			stat = VODPlayHandleFSMInput (this, E_VOD_PLAY_INP_ABORT, XFALSE);
			break;
		case PANEL_XCON_STATUS_STOPPED:
		case PANEL_XCON_STATUS_RELEASING:
			/* If connection is already stopped then move to stopped state synchronously. */
			stat = VODPlayHandleFSMInput (this, E_VOD_PLAY_INP_STOPPED, XFALSE);
			break;
		default:
			XDEBUG_ASSERT_ZERO ("Unknown conn state");
			break;
	}

	return;
}
 
/*----------------------------------------------------------------------------*/
PRVFUNC void VODPlayRunningState(_in_out_ VOD_PLAY_SESSION *this)
/*!<
  \Description: Handles entering (or re-entering) the running state:
				- update catalog relevant properties.
				- Store last viewed program.
				- set led.
				- notify clients about the VOD Play
  \Parameters:
		this - the VODPlay session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayRunningState")

	XSTATUS stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XEVENT_EXT_STATUS event_ext_status;  /* extended status - used for setting viewed flag */
	int i = 0;

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
#endif

	/* If the VOD item is in the catalog and not just a preview, */
	/* update the viewed flag and last played program.		     */
	if ((this->prog_id != XPROGRAM_ID_ILLEGAL) && (this-> is_preview == XFALSE)) {

		/* Fetch handles assocated with the session. */
		handle_stat = VODPlayGetProgramHandles (this, &cat_handle, &prog_handle);
		stat = handle_stat;

		if (stat == X_OK) {
			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
					E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY,
					(XULONG *)&event_ext_status);
		}

		if (stat == X_OK){
			EXT_STAT_SET_VIEWED (event_ext_status);
			stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
					E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY,
					(XULONG) event_ext_status, XTRUE);
		}

		/* Free program and catalog handle. */
		if (handle_stat == X_OK) {
	        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	  	}
	} /* If catalog update is needed */

	/* Update led status. */
	if (stat == X_OK) {
        stat = PVR_SetLED ();
	}

	/* Notify the PSC that VOD Play started. */
	if (stat == X_OK) {
	    stat = VODPlaySendNotify (this, E_PSC_EVENT_VOD_PLAY_STARTED);
	}

	/* Notify clients that VOD Play has started on the Xconnection. */
	if (stat == X_OK) {
        stat = XPVR_XCLIENT_NotifyEventByDestination( E_XPVR_NOTIFY_START_PLAY, this -> xcon,
													  this -> last_xcon_reason, XCLIENT_ILLEGAL_ID,
													  &(this -> dest));

#ifdef XDEBUG_FLD_COMPILE_LEVEL
		TYPE2STR_Xlocator(&(this->src), src_str);
		XDEBUG_MILESTONE_5( 0u,
			"E_XPVR_NOTIFY_START_PLAY src:%s, prog_id:%d, xcon:%d, reason:%d, stat:%d\n",
			 src_str, this ->prog_id, this -> xcon, this -> last_xcon_reason, stat);
#endif
    }

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void VODPlayWaitStopState(_in_out_ VOD_PLAY_SESSION *this)
/*!<
  \Description: Handles entering (or re-entering) the wait stop state:
				- requests stop of the Xconnection.
  \Parameters:
		this - the VOD Play session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayWaitStopState")

	XSTATUS stat = X_OK;

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
#endif

	/* perform the actions that need to be done before a program is stopped  */
	/* stat = VODPlayPrepareToStop (this); */

	/* EXIT_ON_ERROR; */

	/* Mark that we are stopping, not starting. */
 	this -> has_been_stopped = XTRUE;

	/* Call the PANEL for stop. */
	stat = PANEL_Stop (this -> xcon, this -> stop_mode);

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	TYPE2STR_Xlocator(&(this->src), src_str);
	XDEBUG_HIGH_REPORT_3(0u,"after calling panel stop src:%s, xcon:%d, stat:%d\n",	src_str, this -> xcon, stat);
#endif

	EXIT_ON_ERROR;

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void VODPlayWaitReleaseState(_in_out_ VOD_PLAY_SESSION *this)
/*!<
  \Description: Handles entering the wait released state:
				- requests release of the Xconnection.
  \Parameters:
		this - the VOD Play session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayWaitReleaseState")

	XSTATUS		stat			 = X_OK;
	XSTATUS		offset_stat		 = X_OK;

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
#endif

	/* Perform the actions that need to be done before a program is released.  */
	offset_stat = VODPlayPrepareToRelease(this);

	stat = PANEL_AllowRelease (this -> xcon);

#ifdef XDEBUG_FLD_COMPILE_LEVEL

	TYPE2STR_Xlocator(&(this->src), src_str);
	XDEBUG_HIGH_REPORT_4(0u,"src:%s, prog_id:%d, offset_stat: %d, stat:%d \n",
					src_str, this -> prog_id, offset_stat, stat);
#endif

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void VODPlayHandleEnded(_in_out_ VOD_PLAY_SESSION *this)
/*!<
  \Description: Handles a VOD Play which has ended:
				- send a message to clients.
 				- update catalog if necessary.

  \Parameters:
		this - the VOD_PLAY session which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayHandleEnded")

	XSTATUS stat			= X_OK;
	XSTATUS handle_stat		= X_ERROR;
	XCATHANDLE cat_handle	= XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL is_deleted		= XFALSE; /* used for the delete expired function call */
	XBOOL pIs_another_prog	= XFALSE;
	XDURATION	last_position	= 0;	/* last play position - for storage in the catalog */

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
#endif

	EXIT_ON_ERROR;

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	TYPE2STR_Xlocator(&(this->src), src_str);
#endif

	/* If this VOD Play item is in the catalog... */
	if ( this->prog_id != XPROGRAM_ID_ILLEGAL ) {

		/* Fetch handles assocated with the session. */
		handle_stat = VODPlayGetProgramHandles (this, &cat_handle, &prog_handle);
		stat = handle_stat;

		/* Determine if this is the only session using the Xconnection. */
		stat = VODPlayIsExistAnotherProg(this, &pIs_another_prog);

		/* If required, set the internal status of the program to "not playing". */
		if ((stat == X_OK) && (pIs_another_prog == XFALSE)) {
			/* Set the internal status of the VOD item to "not playing". */
			stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle,
													E_XCATALOG_PROP_PLAYING, XFALSE, XTRUE);
		}
	}

    /* Notify clients that VOD Play has stopped. Also occurs if start fails. */
	if (stat == X_OK) {
		stat = XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_STOP_PLAY,
			this -> xcon, this -> last_xcon_reason, XCLIENT_ILLEGAL_ID, &(this -> dest));

#ifdef XDEBUG_FLD_COMPILE_LEVEL
		XDEBUG_MILESTONE_4( 0u,
			"E_XPVR_NOTIFY_STOP_PLAY src:%s, prog_id:%d, xcon:%d, reason:%d\n",
			src_str, this ->prog_id, this -> xcon, this -> last_xcon_reason);
#endif
	}

	/* Notify PSC that VOD Play has stopped. */
	if (stat == X_OK) {
        stat = VODPlaySendNotify (this, E_PSC_EVENT_VOD_PLAY_ENDED);
	}

	if (stat == X_OK) {
		/* Notify clients that the VOD Play session is destroyed. */
		stat = XPVR_XCLIENT_NotifyEventByDestination(E_XPVR_NOTIFY_DESTROYED_PLAY,
					this -> xcon, 0, XCLIENT_ILLEGAL_ID, &(this -> dest));
    }

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	XDEBUG_HIGH_REPORT_3(0u,"VOD Play ended. src:%s, prog_id:%d, stat:%d \n", src_str, this -> prog_id, stat);
#endif

	/* Release the entry - to be reused. */
    VODPlayFree (this);

	/* Turn off the LED if needed. */
    PVR_SetLED ();

	/* Delete the program if it already expired. */
    if ((stat == X_OK) && (this->prog_id != XPROGRAM_ID_ILLEGAL)) {
        stat = EXPIRY_DeleteExpired(cat_handle, prog_handle, &is_deleted);
	}

	/* Free the program and catalog handles. */
	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}

	return;
}

/*----------------------------------------------------------------------------*\
  Notification handling functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayHandleXconnChanged(	_in_ E_PSC_EVENT event,
											_in_ PSC_EVENT_DATA *pEventData )
/*!<
  \Description: Handles changes to xconnection status:
  \Parameters:
		event - the type of the change.
		pEventData - data of the change
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayHandleXconnChanged")

  	XSTATUS					stat					= X_OK;
	E_VOD_PLAY_INT_STATES	internal_VODPlay_state	= E_VOD_PLAY_INT_ST_NULL;
	int						i						= 0;
	VOD_PLAY_SESSION		*pXcon_VODPlay_session	= XNULL;
	XLOCATOR				*pDest					= XNULL;

	/* Handling Xconnection changes takes one of two forms: either
	 *
	 * 1. A VODPlay session response (for the VOD session on the Xconnection)
	 * 
	 *	  A response directed to the VOD Play session
	 *	  on the xconnection; or
	 *
	 * 2. A destination-specific response.
	 *
	 *	  A general response to the change in the xconnection also takes
	 *	  place.  This is a notification to the client (EPG),
	 *	  with LED update).
	 */

	/* Find the VOD Play session. */
	for (i = 0; i < VOD_PLAY_MAX_HANDLES_NUM; i++) {

		/* If the Xconnection matches ... */
		if ((VODPlaySessions[i].session_id != VOD_PLAY_SESSION_ID_ILLEGAL) &&
			(VODPlaySessions[i].xcon == pEventData -> xcon_data.xcon)) {

			pXcon_VODPlay_session = &(VODPlaySessions[i]);
			pDest = &(pXcon_VODPlay_session->dest);

			switch (event) {

				/******************************/
				/* VODPlay session responses. */
				/******************************/
				case E_PSC_EVENT_XCON_VOD_PLAY_START:
					/* Asynchronous start */
					stat = VODPlayHandleFSMInput (pXcon_VODPlay_session, E_VOD_PLAY_INP_RUNNING, XTRUE);
					break;

				case E_PSC_EVENT_XCON_VOD_PLAY_STOPPED:
					/* If stop was not requested set reason to "error". */
					if ((PVR_IsReasonOK (VODPlaySessions[i].last_xcon_reason) == XTRUE) &&
						(VODPlaySessions[i].last_xcon_reason != E_REC_ERR_REASON_REQUESTED)) {
						VODPlaySessions[i].last_xcon_reason = E_XREC_ERR_REASON_UNKNOWN;
					}
					/* Assert a precondition: the current state is WAIT_STOP. */
					stat = VODPlayGetFSMState (pXcon_VODPlay_session, &internal_VODPlay_state);
					XDEBUG_ASSERT ((stat == X_OK) && (internal_VODPlay_state == E_VOD_PLAY_INT_ST_WAIT_STOP));

					/* Asynchronous final stop */
					stat = VODPlayHandleFSMInput (pXcon_VODPlay_session, E_VOD_PLAY_INP_STOPPED, XTRUE);
					break;

				case E_PSC_EVENT_XCON_VOD_PLAY_DESTROYED:
					/* Asynchronous release */
					stat = VODPlayHandleFSMInput (pXcon_VODPlay_session, E_VOD_PLAY_INP_RELEASED, XTRUE);
					break;

				case E_PSC_EVENT_XCON_VOD_PLAY_ERROR:
					/* Asynchronous error handling */
					VODPlaySessions[i].last_xcon_reason = pEventData -> xcon_data.extra;
					stat = VODPlayHandleFSMInput (pXcon_VODPlay_session, E_VOD_PLAY_INP_ERROR, XTRUE);
					break;

				case E_PSC_EVENT_XCON_VOD_PLAY_WARNING:
					/* Set warning reason. */
					VODPlaySessions[i].last_xcon_reason = pEventData -> xcon_data.extra;
					break;

				/*************************************/
				/* General XConnection notifications */
				/*************************************/

				case E_PSC_EVENT_XCON_VOD_PLAY_CREATED:
			        stat = XPVR_XCLIENT_NotifyEventByDestination(
								E_XPVR_NOTIFY_CREATED_PLAY,
								pEventData -> xcon_data.xcon,
								0, XCLIENT_ILLEGAL_ID, pDest);
					break;

				case  E_PSC_EVENT_XCON_VOD_PLAY_SPEED_CHANGED:
					stat = VODPlayHandleSpeedChanged (
								pDest, pEventData -> xcon_data.xcon, pEventData -> xcon_data.extra);
					break;

				case  E_PSC_EVENT_XCON_VOD_PLAY_OFFSET_CHANGED:
					stat = VODPlayHandleOffsetChanged (
								pDest, pEventData -> xcon_data.xcon, pEventData -> xcon_data.extra);
					break;

				case  E_PSC_EVENT_XCON_VOD_PLAY_BEGIN_REACHED:
					stat = VODPlayHandleEdgeReached (pDest, pEventData -> xcon_data.xcon, XFALSE);
					break;

				case  E_PSC_EVENT_XCON_VOD_PLAY_END_REACHED:
					stat = VODPlayHandleEdgeReached (pDest, pEventData -> xcon_data.xcon, XTRUE);
					break;

				default:
					break;

			} /* switch */

			/* Once found, stop searching since there is only one VOD Play per Xconnection. */
			break;
		}
	}

	XDEBUG_HIGH_REPORT_4(0u,"xcon: %d, event:%d, extra:%d, stat:%d \n",
			pEventData -> xcon_data.xcon, event, pEventData -> xcon_data.extra, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayHandleSpeedChanged(_in_ XLOCATOR *pDest, _in_ XCONNECTION xcon, _in_ XLONG speed)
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
	XDEBUG_DEFINE_FUNC("VODPlayHandleSpeedChanged")

	XSTATUS stat = X_OK;

	/* Turn on leds if needed. */
	if (stat == X_OK) {
		stat = PVR_SetSpeedLED(xcon, speed);
	}

	/* Send notification to clients. */
    if (stat == X_OK) {
        stat = XPVR_XCLIENT_NotifyEventByDestination( E_XPVR_NOTIFY_SPEED, xcon, speed,
													  XCLIENT_ILLEGAL_ID, pDest );
    }

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayHandleOffsetChanged(_in_ XLOCATOR *pDest, _in_ XCONNECTION xcon, _in_ XDURATION offset)
/*!<
  \Description: Handles reception of offset changed notification.
				   - send message to client
  \Parameters:
 		xcon - the connection whose offset has changed.
		offset - the new offset reported.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayHandleOffsetChanged")

	XSTATUS stat = X_OK;

	if (stat == X_OK) {
        stat = XPVR_XCLIENT_NotifyEventByDestination( E_XPVR_NOTIFY_OFFSET, xcon, offset, 
													  XCLIENT_ILLEGAL_ID, pDest );
    }

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayHandleEdgeReached(_in_ XLOCATOR *pDest, _in_ XCONNECTION xcon, _in_ XBOOL is_end)
/*!<
  \Description: Handles reception of reached edge notification.
				   - send message to client
  \Parameters:
		dest - the destination associated with the VOD Play.
 		xcon - the connection whose edge was reached.
		is_end - whether the end of the file was reached.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayHandleEdgeReached")

	XSTATUS stat = X_OK;
	XNOTIFY_TYPE msg_type;

	if (is_end == XTRUE) {
	   	msg_type = E_XPVR_NOTIFY_REACHED_END;
		XDEBUG_MILESTONE_1( 0u, "E_XPVR_NOTIFY_REACHED_END xcon:%d \n", xcon);
	} else {
		msg_type = E_XPVR_NOTIFY_REACHED_BEGIN;
		XDEBUG_MILESTONE_1( 0u, "E_XPVR_NOTIFY_REACHED_BEGIN xcon:%d \n", xcon);
	}
    if (stat == X_OK) {
        stat = XPVR_XCLIENT_NotifyEventByDestination(msg_type, xcon, 0, XCLIENT_ILLEGAL_ID, pDest);
    }

	return stat;
}

/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*\
  VODPlay management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayStartPlaying(_in_ VOD_PLAY_SESSION *this, XPVR_VOD_PLAY_CONFIG *pConfigParams)
/*!<
  \Description: Initiates play of a VOD.
  \Parameters:
		this - the VOD Play session which needs to start playing.
		pConfigParams - VOD Play parameters (such as speed and starting position).
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayStartPlaying")

	XSTATUS stat 			= X_OK;
	XSTATUS handle_stat 	= X_ERROR;
	XCATHANDLE cat_handle 	= XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
#endif

	/* Initiate new VOD Play. */
	if (stat == X_OK) {
        stat = VODPlayStartNewPlayback (this, pConfigParams);
	}

	if ( (stat == X_OK) && (this->prog_id != XPROGRAM_ID_ILLEGAL) ) {

		/* Fetch the handles assocated with the session. */
		handle_stat = VODPlayGetProgramHandles (this, &cat_handle, &prog_handle);
		stat = handle_stat;

#ifdef XDEBUG_FLD_COMPILE_LEVEL
		TYPE2STR_Xlocator(&(this->src), src_str);
		if (stat != X_OK) {
			XDEBUG_ERROR_3(0u,"VOD_PLAY ERR src:%s, prog_id:%d, stat:%d\n", src_str, this->prog_id, stat);
		}
#endif

		/* Set the catalog status of the VOD item to PLAYING. */
		if (stat == X_OK) {
			stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING,
												   XTRUE, XTRUE);
		}

		/* Free the program and the catalog handle. */
		if (handle_stat == X_OK) {
	        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	  	}
	}

	if (stat == X_OK) {
		/* Generate a synchronous FSM event to begin VOD Play. */
		stat = VODPlayHandleFSMInput (this, E_VOD_PLAY_INP_RUN, XFALSE);
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayStartNewPlayback(_in_ VOD_PLAY_SESSION *this, XPVR_VOD_PLAY_CONFIG *pConfigParams)
/*!<
  \Description: Initiates VOD Play of a program .
  \Parameters:
		this		  - VOD Play Session for which play needs to start.
		pConfigParams - parameters defining the mode and starting conditions of the VOD Play.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayStartNewPlayback")

	XSTATUS		stat		= X_OK;
	XCONNID		connid		= E_XCONNID_UNDEF;

	/* Assign the XCONNID. */
	if (stat == X_OK) {
		stat = VODPlayAssignXconnid (this, &connid);
	}

	/* Configure and run the VOD Play. */
	if (stat == X_OK) {
        stat = PANEL_VODPlayConfigure (connid,
									&(this -> src),
									&(this -> dest),
									pConfigParams -> speed,
									pConfigParams -> origin,
									pConfigParams -> position_in_ms,
									&(this -> xcon));
	}

	if (stat == X_OK) {
		stat = PANEL_AllowRun (this -> xcon);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayAssignXconnid (_in_ VOD_PLAY_SESSION *this, _out_ XCONNID *pXconnid)
/*!<
  \Description: Assigns XCONNID for the VOD Play session
  \Parameters:
		this - the VOD Play session for which needs to assign a XCONNID
		pXconnid - the assigned XCONNID
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayAssignXconnid")

	XSTATUS stat			= X_OK;
	XBOOL	is_primary_dest = XFALSE;

	*pXconnid = E_XCONNID_UNDEF;

	if (stat == X_OK) {
		stat = VODPlayIsPrimary(this, &is_primary_dest);
	}

	if (stat == X_OK) {
		if (is_primary_dest == XTRUE) {
			*pXconnid = E_XCONNID_VOD_PLAY1;
		} else {
			*pXconnid = E_XCONNID_VOD_PLAY2;
		}
	}

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayPrepareToStop(_in_ VOD_PLAY_SESSION *this)
/*!<
  \Description: Handle the actions that need to be done before stopping the VOD Play.
  \Parameters:
 		this - the VOD Play session to be ended.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayPrepareToStop")

	XSTATUS		stat			= X_OK;
	XSTATUS		handle_stat		= X_ERROR;
	XCATHANDLE	cat_handle		= XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle		= XPROGHANDLE_ILLEGAL;
	XDURATION	last_position	= 0;	/* last play position - for storage in the catalog */

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */

	TYPE2STR_Xlocator(&(this->src), src_str);
#endif

	/* If the session is cataloged, and it's not a preview play... */
	if ( (this -> prog_id != XPROGRAM_ID_ILLEGAL) && (this -> is_preview == XFALSE)) {
		/* Fetch handles assocated with the session. */
		handle_stat = VODPlayGetProgramHandles (this, &cat_handle, &prog_handle);
		stat = handle_stat;

		/* Store the last VOD Play position. */
		if (stat == X_OK) {
	        stat = VODPlayGetPosition (this, &last_position);
		}
		if (stat == X_OK) {
            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
						E_XCATALOG_PROP_LAST_POSITION, last_position, XTRUE);
		} else if (stat == PLAY_ERR_NOT_RUNNING) {
			/* Ignore the case when VOD Play was stopped before it actually started. */
			stat = X_OK;
		}

		/* Free the program and catalog handle. */
		if (handle_stat == X_OK) {
	        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		}
#ifdef XDEBUG_FLD_COMPILE_LEVEL
		XDEBUG_HIGH_REPORT_4(0u,"VOD Play Stopped, play position updated: src:%s, pid:%d, offset:%d, status:0x%x\n",
						src_str, this->prog_id, last_position, stat);
	} else {

		XDEBUG_HIGH_REPORT_3(0u,"VOD Play Stopped, no catalog update: src:%s, pid:%d, status:0x%x\n",
						src_str, this->prog_id, stat);
#endif
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayPrepareToRelease(_in_ VOD_PLAY_SESSION *this)
/*!<
  \Description: Handle the actions that need to be done before releasing the VOD Play.
  \Parameters:
 		this - the VOD Play session to be released.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayPrepareToRelease")

	XSTATUS		stat			= X_OK;
	XSTATUS		handle_stat		= X_ERROR;
	XSTATUS		offset_stat		= X_ERROR;

	XCATHANDLE	cat_handle		= XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle		= XPROGHANDLE_ILLEGAL;
	XDURATION	last_position	= 0;	/* last play position - for storage in the catalog */

#ifdef XDEBUG_FLD_COMPILE_LEVEL
	static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */

	TYPE2STR_Xlocator(&(this->src), src_str);
#endif

	/* If the session is cataloged, and it's not a preview play... */
	if ( (this -> prog_id != XPROGRAM_ID_ILLEGAL) && (this -> is_preview == XFALSE)) {
		/* Fetch handles assocated with the session. */
		handle_stat = VODPlayGetProgramHandles (this, &cat_handle, &prog_handle);
		stat = handle_stat;

		/* Store the last VOD Play position. Need to call panel specifically to get */
		/* the position even if there is no Xconnection (e.g. XConn Fatal Error).   */
		if (stat == X_OK) {
			offset_stat = PANEL_VODPlayGetOffset(this->xcon, &last_position);
		}

		if (stat == X_OK && offset_stat == X_OK) {
            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
						E_XCATALOG_PROP_LAST_POSITION, last_position, XTRUE);
		}

		/* Free the program and catalog handle. */
		if (handle_stat == X_OK) {
	        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		}
#ifdef XDEBUG_FLD_COMPILE_LEVEL
		XDEBUG_HIGH_REPORT_5(0u,"VOD Play Releasing, play position updated: src:%s, pid:%d, offset:%d, offset_stat:%d, status:0x%x\n",
						src_str, this->prog_id, last_position, offset_stat, stat);
	} else {

		XDEBUG_HIGH_REPORT_3(0u,"VOD Play Releasing, no catalog update: src:%s, pid:%d, status:0x%x\n",
						src_str, this->prog_id, stat);
#endif
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayGetPosition(_in_ VOD_PLAY_SESSION *this, _out_ XDURATION  *pPosition_in_ms)
/*!<
  \Description: Obtain current VOD Play offset.
  \Parameters:
 		this - the session offset is requested for.
		pPosition_in_ms - the current VOD Play offset.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayGetPosition")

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
				/* Call the panel to obtain the current VOD Play offset. */
				stat = PANEL_VODPlayGetOffset (this -> xcon,  pPosition_in_ms);
				XDEBUG_ASSERT (stat == X_OK);
				break;
			default:
				stat = PLAY_ERR_NOT_RUNNING;
				break;
		} /* switch */
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlaySendNotify(	_in_ VOD_PLAY_SESSION *this,
								 	_in_ E_PSC_EVENT psc_event )
/*!<
  \Description: Sends VOD Play module notifications to the PSC.
  \Parameters:
 		this		- the VOD Play session to which the message relates.
 		psc_event	- the relevant event.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlaySendNotify")

	XSTATUS stat = X_OK;
	PSC_EVENT_DATA event_data; /* data related to the notification */

	if (stat == X_OK) {
		event_data.VODPlay_data.xcon		   = this -> xcon;
		event_data.VODPlay_data.prog_id		   = this -> prog_id;
        stat = XTV_Notify (psc_event, &event_data);
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayIsPrimary(_in_ VOD_PLAY_SESSION *this, _out_ XBOOL *pIs_primary)
/*!<
  \Description: Returns whether the destination of this is the primary one
  \Parameters:
 		this - the session for which the primality check is requested.
		is_primary - whether the destination of this is primary.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayIsPrimary")

	XSTATUS	stat = X_OK;
	
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	TYPE2STR_EAPI_XLOCATOR(&(this -> dest), src_str);
	TYPE2STR_EAPI_XLOCATOR(&VODPlay_primary_dest, dest_str);
	XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

	stat = XMW_LOCATOR_IsSame(&(this -> dest), &VODPlay_primary_dest, pIs_primary);

	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(*pIs_primary));

	return stat;
}


/*----------------------------------------------------------------------------*\
  General functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayGetCatalogHandle(_out_ XCATHANDLE *pCat_handle)
/*!<
  \Description: Allocates a catalog handle to be used by the VODPlay module functions.
  \Parameters:
		\- pCat_handle : the catalog handle.
  \Returns: XSTATUS_OK if ok, other if error
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayGetCatalogHandle")

	XSTATUS	stat = X_OK;

#ifndef PVR_SIM_ODD_EVEN
	/* Handle to catalog of VODPlay events. */
	static	XCATHANDLE	IPVOD_all_items_cat_handle = XCATHANDLE_ILLEGAL;

	filterFUNC	filterIPVOD;
	sortFUNC	timeSort;

	/* If this is the first request for the catalog... */
	if (IPVOD_all_items_cat_handle == XCATHANDLE_ILLEGAL) {
		/* Initialize a catalog handle to IP VOD items. */
		if (stat == X_OK) {
			stat = APPFUNC_GetSortByType(E_XSORT_TIME_EXTENDED, &timeSort);
		}

		if (stat==X_OK) {
			stat = APPFUNC_GetFilterByType(E_XFILTER_IPVOD, &filterIPVOD);
		}

		if (stat==X_OK) {
			stat = CATALOG_OpenPSCCatalog (&IPVOD_all_items_cat_handle,
										   (XDB_FILTER)filterIPVOD,
											timeSort, (XUCHAR *)"IPVOD_Items");
		}
	}

	/* Return the catalog handle. */
	*pCat_handle = IPVOD_all_items_cat_handle;

#else
	stat = CATALOG_GetHandle( pCat_handle );
#endif

	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC	XSTATUS VODPlayGetProgramHandles(_in_  VOD_PLAY_SESSION *this,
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
		/* Get the handle to the DB for VOD Play. */
		stat = VODPlayGetCatalogHandle (pCat_handle);

		if (stat == X_OK)
			/* Get a handle to the program associated with the session */
	        stat = XCATALOG_FindById (*pCat_handle, pProg_handle, this->prog_id);
	}
	else
		stat = X_ERROR;

	return stat;
}
 
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayGetVODPlayHandle( _in_ VOD_PLAY_SESSION * this,
										_out_ VOD_PLAY_HANDLE *pVODPlay_handle)
/*!<
  \Description: Returns the external handle of a VODPlay session.
  \Parameters:
		this - the session to get handle for.
		pVODPlay_handle - the external VODPlay handle.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayGetVODPlayHandle")

	XSTATUS stat = X_OK;

	if (this != XNULL) {
		*pVODPlay_handle = (VOD_PLAY_HANDLE) this;
	} else {
		*pVODPlay_handle = VOD_PLAY_HANDLE_ILLEGAL;
		stat = X_ERROR;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayGetFromVODPlayHandle( _in_  VOD_PLAY_HANDLE  VODPlay_handle,
											 _out_ VOD_PLAY_SESSION **ppVODPlay_session )
/*!<
  \Description: Retrieves a VOD Play session object from external handle.
  \Parameters:
		VODPlay_handle		- the external VOD Play handle
		ppVODPlay_session	- pointer to the VOD Play session
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayGetFromVODPlayHandle")

	XSTATUS stat = X_OK;

	/* Verify input */
	if ((VODPlay_handle == VOD_PLAY_HANDLE_ILLEGAL) || (ppVODPlay_session == XNULL)) {
		stat = X_ERROR;
	}

	if (stat == X_OK) {
		/* Obtain a pointer to the session. */
		*ppVODPlay_session = (VOD_PLAY_SESSION *) VODPlay_handle;

		/* Verify and indicate whether the VOD Play handle & session are valid. */

		/* Do this in two steps:
			1. Check that the input handle was legal.
			2. Check that the resulting session ID is legal.
		*/

		if ((*ppVODPlay_session) -> session_id == VOD_PLAY_SESSION_ID_ILLEGAL) {
			stat = X_ERROR;
		}
	}

	return stat;
}

/* Compare by session ID only */
PRVFUNC XSTATUS VODPlayCompareSessionId(_in_ VOD_PLAY_SESSION *this,
									    _in_ void			  *filter_data,
									    _out_ XBOOL			  *is_same)
{
	VOD_PLAY_SESSION_ID session_id = *(VOD_PLAY_SESSION_ID *) filter_data;

	if (session_id == this->session_id)
		*is_same = XTRUE;
	else
		*is_same = XFALSE;

	return X_OK;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayFindThisBySessionId(_in_  XULONG session_id,
										   _out_ VOD_PLAY_SESSION **ppVODPlay_session)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayFindThisBySessionId")
	XSTATUS stat;
	XULONG	count;

	VOD_PLAY_FILTER					filter;

	filter.func	= VODPlayCompareSessionId;
	filter.data = &session_id;


	stat = VODPlayGetFilteredEntries( 1, &filter, XNULL, ppVODPlay_session, &count );
	if ((stat == X_OK) && (count == 0)) {
		stat = PLAY_ERR_NOT_FOUND;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayGetIndexFromHandle	( _in_ VOD_PLAY_HANDLE VODPlay_handle,
											  _out_ int *pIndex )
/*!<
  \Description: Returns the pvr_index in the VODPlay sessions array matching the given handle.
  \Parameters:
 		play_handle - the handle querying for.
		pIndex - the pvr_index which was found.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayGetIndexFromHandle")

	XSTATUS stat = X_OK;

	VOD_PLAY_SESSION *VODPlay_session;

	stat = VODPlayGetFromVODPlayHandle(VODPlay_handle, &VODPlay_session);
	if (stat == X_OK) {
		*pIndex = VODPlay_session - &(VODPlaySessions[0]);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS VODPlayGetVODPlayState(VOD_PLAY_SESSION *this, _out_ VOD_PLAY_STATE *pVODPlay_state)
{
	XDEBUG_DEFINE_FUNC("VODPlayGetVODPlayState")

	XSTATUS	stat	= X_OK;
	E_VOD_PLAY_INT_STATES internal_VODPlay_state;

	*pVODPlay_state = E_VOD_PLAY_STATE_UNDEF;

	/* Get external state according to internal state. */
	VODPlayGetFSMState (this, &internal_VODPlay_state);

   if (stat == X_OK) {
		switch (internal_VODPlay_state) {

			case  E_VOD_PLAY_INT_ST_WAIT_RUN:
				*pVODPlay_state = E_VOD_PLAY_STATE_STARTING;
				break;

			case  E_VOD_PLAY_INT_ST_RUNNING:
				*pVODPlay_state = E_VOD_PLAY_STATE_RUNNING;
				break;

			case  E_VOD_PLAY_INT_ST_WAIT_STOP:
			case  E_VOD_PLAY_INT_ST_WAIT_RELEASE:
				*pVODPlay_state = E_VOD_PLAY_STATE_STOPPING;
				break;

			case  E_VOD_PLAY_INT_ST_NULL:
				/* If event is just about to start, mark as starting; if just stopped mark as stopped. */
				*pVODPlay_state = (this -> has_been_stopped == XTRUE) ?
						E_VOD_PLAY_STATE_STOPPED : E_VOD_PLAY_STATE_STARTING;
				break;

			default:
				XDEBUG_ASSERT_ZERO ("unknown internal VODPlay state\n");
				break;
		} /* switch */
   }

   return stat;
}

/*----------------------------------------------------------------------------*/

/* Compare by program Id, but should NOT be the same session. */
/* Also verify that the session is not "has_been_stopped".    */
PRVFUNC XSTATUS VODPlayCompareIsAnotherPlaying(_in_ VOD_PLAY_SESSION *this,
											   _in_ void			  *filter_data,
											   _out_ XBOOL			  *is_same)
{
	XSTATUS stat = X_OK;
	VOD_PLAY_SESSION_ID_AND_PROG_ID_FILTER_DATA *actual_data;

	actual_data = filter_data;

	/* If the session is NOT the same, but the prog Id is and it's not stopped... */
	if (	(actual_data->session_id != this -> session_id)
		&&	(actual_data->prog_id == this -> prog_id)
		&&	(this->has_been_stopped == XFALSE)	) {
			*is_same = XTRUE;
	} else {
			*is_same = XFALSE;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayIsExistAnotherProg(_in_ VOD_PLAY_SESSION *this, _out_ XBOOL *pIs_another_prog)
/*!<
  \Description: Returns whether there is another VOD play of the same program (non-stopped)
  \Parameters:
 		this - the program querying for.
		pIs_another_prog - whether there is another play with the same program
  \Returns:
\*----------------------------------------------------------------------------*/
{
	/* NOTE: lock has not been done here - it will be done by the calling function */
	XDEBUG_DEFINE_FUNC("VODPlayIsExistAnotherProg")

	XSTATUS stat = X_OK;
	XULONG count;

	VOD_PLAY_FILTER								filter;
	VOD_PLAY_SESSION_ID_AND_PROG_ID_FILTER_DATA filter_data;

	filter_data.session_id = this->session_id;
	filter_data.prog_id = this->prog_id;
	filter.func	= VODPlayCompareIsAnotherPlaying;
	filter.data = &filter_data;

	*pIs_another_prog = XFALSE;

	stat = VODPlayGetFilteredEntries( 1, &filter, XNULL, XNULL, &count );
	if (stat == X_OK)  {
		if (count > 1) {
			*pIs_another_prog = XTRUE;
		} else {
			*pIs_another_prog = XFALSE;
		}
		
	}

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlaySendMessage(_in_  XMSG *pMsg)
/*!<
  \Description: Sends an internal message to the VOD Play module.
  \Parameters:
		pMsg - the message to be sent.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlaySendMessage")

	XSTATUS	stat = X_OK;

	/* Add general fields used for all the messages of the VOD Play module. */
	pMsg -> XCLASS = PSC_MSG_CLASS;

	/* send the message */
	if (stat == X_OK) {
		stat = XTV_SendMessage (pMsg);
		if (stat == X_OK) {
			VODPlay_sent_int_msg++;  /* Count the internal message as sent. */
		}
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayLock(void)
/*!<
  \Description: Locks the VODPlay module internal data, using the catalog lock.
				If the catalog lock is unavailable, uses the VOD Play semaphore instead.
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayLock")

	XSTATUS		stat = X_OK;
	XCATHANDLE	cat_handle = XCATHANDLE_ILLEGAL;

	XDEBUG_HIGH_REPORT_0(0u,": Start");

	if ( VODPlay_catalog_available == XTRUE )
	{
		/* If the PSC is in fatal error do not attempt to lock. */
		stat = PSC_GetFatalError();
		if ( stat == X_OK )
		{
			/* Obtain a catalog handle. */
			stat = VODPlayGetCatalogHandle( &cat_handle );
		}

		/* Lock the VODPlay module via the catalog. */
		if ( stat == X_OK )
		{
			stat = XCATALOG_Lock( cat_handle );
		}

		if (stat != X_OK )  /* If the catalog-based lock fails... */
		{
			/* Switch to semaphore locking. */
			VODPlay_catalog_available = XFALSE;

			/* Create the semaphore ONLY if no catalog available (i.e. no disk) */
			VODPlayInitSemaphore();
			VODPlay_sync_data.allow_task_reentrance = XTRUE;
			stat = X_OK;
			XDEBUG_LOW_REPORT_0(0u,"Set semaphore-lock mode.");
		}
	}

	/* Recheck catalog availability. It may have changed due to failure, above. */
	if ( VODPlay_catalog_available == XFALSE )
	{
		/* If this task has already locked the data, don't relock */
		if( VODPlay_sync_data.current_task_id == X_NDS_OS_Get_Task_Handle() )
		{
			/* Verify that reentrance is allowed */
			XDEBUG_ASSERT( VODPlay_sync_data.allow_task_reentrance );
			XDEBUG_ASSERT( VODPlay_sync_data.num_entrees > 0 );
		}
		else
		{
			/* Lock the module via VOD Play semaphore. */
			stat = X_NDS_OS_RequestSemaphore( VODPlay_sync_data.sem_handle );
			XERR_AB( stat == X_NDS_OS_STATUS_OK );

			VODPlay_sync_data.current_task_id = X_NDS_OS_Get_Task_Handle();
		}
		/* Count the entry. */
		VODPlay_sync_data.num_entrees++;
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"VODPlayLock");
	}

	XDEBUG_ASSERT (stat == X_OK);

	XDEBUG_EXIT_POINT;

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayUnlock(void)
/*!<
  \Description: Unlocks the VOD Play module internal data.
  \				If the catalog was used to lock, then it is used for the unlock.
  \				If the VOD Play semaphore was used to lock, then it is incremented
  \				in order to unlock.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayUnlock")

	XSTATUS		stat = X_OK;
	XCATHANDLE	cat_handle = XCATHANDLE_ILLEGAL;

	XDEBUG_HIGH_REPORT_0(0u,": Start");

	if( VODPlay_catalog_available == XTRUE ) {
		/* If PSC is in fatal error, don't attempt unlock. */
		stat = PSC_GetFatalError();
		if( stat == X_OK ) {
			/* Obtain a VOD Play catalog handle. */
			stat = VODPlayGetCatalogHandle( &cat_handle );
		}

		/* Unlock the module data via the catalog. */
		if( stat == X_OK ) {
			stat = XCATALOG_Unlock( cat_handle );
		}
	}

	else /* Semaphore-based lock */
	{	
		XDEBUG_ASSERT( VODPlay_sync_data.num_entrees > 0 );

		/* Un-count the entry. */
		VODPlay_sync_data.num_entrees--;
		if(VODPlay_sync_data.num_entrees == 0)
		{
			/* Set Illegal task Id (from xporting.h) */
			VODPlay_sync_data.current_task_id = 0;
			stat = X_NDS_OS_ReleaseSemaphore(VODPlay_sync_data.sem_handle);
		}
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"VODPlayUnlock");
	}	XDEBUG_ASSERT (stat == X_OK);

	return stat;
}

/*----------------------------------------------------------------------------*\
  FSM Management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayHandleFSMInput(_in_ VOD_PLAY_SESSION * this,
									  _in_ E_VOD_PLAY_INPUT fsm_input, _in_ XBOOL is_async)
/*!<
  \Description: Handles input to the FSM of the VOD Play session.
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
	XDEBUG_DEFINE_FUNC("VODPlayHandleFSMInput")

	XSTATUS stat = X_OK;
	XMSG msg;     /* message to be sent in case of asynchronous handling */

	if (is_async == XTRUE) {
		/* send message to handle state transitions */
		msg.VOD_PLAY_MSG_TYPE		= E_VOD_PLAY_MSG_TYPE_FSM;
		msg.VOD_PLAY_MSG_SESSION_ID	= this -> session_id;
		msg.VOD_PLAY_MSG_FSM_INPUT	= fsm_input;
		stat = VODPlaySendMessage (&msg);
	} else {
		/* Process the input by the FSM immediately. */
		stat = FSM_Input (this -> fsm, fsm_input);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayGetFSMState(	_in_ VOD_PLAY_SESSION *this,
									_out_ E_VOD_PLAY_INT_STATES *pInternal_VODPlay_state)
/*!<
  \Description: Returns internal state of VOD Play session.
  \Parameters:
		this - the session to query its state.
		pInternal_VODPlay_state - the current internal state of the session.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayGetFSMState")

	XSTATUS stat		= X_OK;
	XUSHORT short_state = 0; /* the internal state of the session as stored by the FSM module */

	/* get state from the FSM */
	if (stat == X_OK) {
		stat = FSM_GetState (this -> fsm, &short_state);
	}
	/* convert to enum variable size */
	if (stat == X_OK) {
		*pInternal_VODPlay_state = short_state;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayGetStateStr(_in_ VOD_PLAY_STATE  VODPlay_state, _out_ char *state_str)
/*!<
  \Description: Converts a VOD Play state to a string (for debug purposes).
  \Parameters:
 		VODPlay_state - VOD Play state.
		state_str 	  - string describing that state
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayGetStateStr")

	XSTATUS stat = X_OK;

	switch (VODPlay_state) {

		case E_VOD_PLAY_STATE_UNDEF:
			strncpy (state_str, "E_VOD_PLAY_STATE_UNDEF", MAX_STATE_STRING_LEN);
			break;

		case E_VOD_PLAY_STATE_STARTING:
			strncpy (state_str, "E_VOD_PLAY_STATE_STARTING", MAX_STATE_STRING_LEN);
			break;

		case E_VOD_PLAY_STATE_RUNNING:
			strncpy (state_str, "E_VOD_PLAY_STATE_RUNNING", MAX_STATE_STRING_LEN);
			break;

		case E_VOD_PLAY_STATE_STOPPING:
			strncpy (state_str, "E_VOD_PLAY_STATE_STOPPING", MAX_STATE_STRING_LEN);
			break;

		case E_VOD_PLAY_STATE_STOPPED:
			strncpy (state_str, "E_VOD_PLAY_STATE_STOPPED", MAX_STATE_STRING_LEN);
			break;

		case E_VOD_PLAY_STATE_LAST:
			strncpy (state_str, "E_VOD_PLAY_STATE_LAST", MAX_STATE_STRING_LEN);
			break;

		default:
			strncpy (state_str, "", MAX_STATE_STRING_LEN);
			break;
	}

	return stat;
}

/*----------------------------------------------------------------------------*\
  VOD Play object Management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayAllocateNew(	_in_ XPROGRAM_ID prog_id,
									_in_ XLOCATOR *pSrc,
									_in_ XLOCATOR *pDest,
									_out_ VOD_PLAY_SESSION **ppNew_VODPlay_session,
									_out_ XBOOL *pIs_new )
/*!<
  \Description: Allocates new entry for a VOD Play session and sets initial values.
   If there is already a session with the same source and destination -
   returns the existing VOD Play object.

  \Parameters:
		prog_id					- the program to start VOD Play.
		pDest					- the destination on which to start VOD Play.
		ppNew_VODPlay_session	- the new VOD Play object.
		pIs_new					- whether this is a newly allocated object or an existing one.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayAllocateNew")

	XSTATUS			stat		  = X_OK;
	XBOOL			is_same_src	  = XFALSE; /* matching source */
	XBOOL			is_same_dest  = XFALSE; /* matching destination */
	int i			= 0;
	int new_index	= -1;  /* pvr_index of the new object */
	int old_index	= -1;  /* pvr_index of the old object (if found) */

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	/* Search for an open slot in the VODPlay session list and for an */
	/* existing VODPlay session (if any) which matches the new one.   */

	for (i = 0; i < VOD_PLAY_MAX_HANDLES_NUM; i++) {
		if (VODPlaySessions[i].session_id == VOD_PLAY_SESSION_ID_ILLEGAL) {
			if (new_index == -1) {
				new_index = i;  /* Save the open slot; continue search for a match. */
			}
		} else { /* Check if the existing VOD Play session's source and
				  * destination are the same as the new request.
				  */

			/* Check if the source is the same. */
			TYPE2STR_EAPI_XLOCATOR(&VODPlaySessions[i].src, src_str);
			TYPE2STR_EAPI_XLOCATOR(pSrc, dest_str);
			XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

			stat = XMW_LOCATOR_IsSame (&VODPlaySessions[i].src, pSrc, &is_same_src);
			
			XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same_src));
			
			if (stat != X_OK)
				break;

			/* If the source is the same... */
			if (is_same_src == XTRUE) {

				/* Check if the destination is the same. */
				TYPE2STR_EAPI_XLOCATOR(&VODPlaySessions[i].dest, src_str);
				TYPE2STR_EAPI_XLOCATOR(pDest, dest_str);
				XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

				stat = XMW_LOCATOR_IsSame (&VODPlaySessions[i].dest, pDest, &is_same_dest);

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
				VODPlay_next_session_id++;
				if (VODPlay_next_session_id == VOD_PLAY_SESSION_ID_ILLEGAL) {
					VODPlay_next_session_id++;
				}

				VODPlaySessions[new_index].session_id = VODPlay_next_session_id;
				VODPlay_num_sessions_in_use++;

				*pIs_new = XTRUE;

				/* Set the program ID (if any), source and the destination. */
				VODPlaySessions[new_index].prog_id = prog_id;

				if (stat == X_OK) {

					TYPE2STR_EAPI_XLOCATOR(pSrc, src_str);
					XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

					stat = XMW_LOCATOR_Copy (&(VODPlaySessions[new_index].src), pSrc);

					TYPE2STR_EAPI_XLOCATOR(&(VODPlaySessions[new_index].src), dest_str);
					XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_Copy. status:%d, dest:%s", stat, dest_str);
				}

				if (stat == X_OK) {

					TYPE2STR_EAPI_XLOCATOR(pDest, src_str);
					XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

					stat = XMW_LOCATOR_Copy (&(VODPlaySessions[new_index].dest), pDest);

					TYPE2STR_EAPI_XLOCATOR(&(VODPlaySessions[new_index].dest), dest_str);
					XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_Copy. status:%d, dest:%s", stat, dest_str);
				}

				if (stat == X_OK) {
					stat = VODPlayInitializeEntry ( &VODPlaySessions[new_index] );
				}

				/* If an error occurred during creation of the new session... */
				if (stat != X_OK) {
					/* Free the session, and reduce the session count */
					VODPlayFree( &VODPlaySessions[new_index] );
				}
			}
		} else { /* There was a match - return its pvr_index. */
			*pIs_new  = XFALSE;
			new_index = old_index;
		}

		/* Return the session object address. */
		if (stat == X_OK) {
			*ppNew_VODPlay_session = &(VODPlaySessions[new_index]);
		}
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayInitializeEntry( _in_ VOD_PLAY_SESSION *this)
/*!<
  \Description: Initializes data for a new VOD Play object.
  \Parameters:
		this - the object to initialize data for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayInitializeEntry")

	XSTATUS stat		 = X_OK;
	XCHAR	name_str[20] = "";

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	/* Source URI. */
    MW_IP_PROGRAM_REF	src_ref;
	int	src_uri_length;

	XUCHAR 	*display_str;
	int		display_length;

	/* set default connection */
	this -> xcon = XCONNECTION_INVALID;

	/* set to default values */
	this -> is_preview			= XFALSE;
	this -> has_been_stopped	= XFALSE;

	this -> last_xcon_reason	= E_REC_ERR_REASON_OKAY;

	this -> stop_mode			= XSTOP_MODE_DEFAULT;

	/* Convert source to string and point to the last 8 characters. */
	TYPE2STR_EAPI_XLOCATOR(&this->src, dest_str);
	XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_ReadIpProgram. xloc:%s", dest_str);

	stat = XMW_LOCATOR_ReadIpProgram(&this->src, &src_ref);

	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_ReadIpProgram. status:%d, mw_ref:0x%p",
		stat, &src_ref);

	XDEBUG_ASSERT((src_ref.tag == XLOCATOR_TYPE_IP_PROGRAM_URI));

	/* Calculate the desired starting position, relative to the end of the URI.  */
	/* If the URI is 10 or more characters, use the last 10 characters. If the URI */
	/* If the URI is shorter, store the entire URI in the name.                  */
	src_uri_length = strlen((char *)src_ref.data.uri);
	display_length = (src_uri_length < 10) ? src_uri_length : 10;

	/* Take the end of the URI */
	display_str = (src_ref.data.uri + src_uri_length - display_length);
	sprintf ((char *)name_str, "VODPlay:%s", display_str);

	FSM_SetName (this -> fsm, name_str);

	return stat;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS VODPlayFree(_in_ VOD_PLAY_SESSION * this)
/*!<
  \Description: Releases an  entry of the VOD Play session.
  \Parameters:
		this - the entry to free.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("VODPlayFree")

	/* Protect against duplicate counting. */
	if (this->session_id != VOD_PLAY_SESSION_ID_ILLEGAL) {
		VODPlay_num_sessions_in_use--;
	}

	this -> session_id = VOD_PLAY_SESSION_ID_ILLEGAL;

	return X_OK;
}

/*===========================================================================*/
PRVFUNC void VODPlayInitSemaphore(void)
/*!<
\Description: Creates the VOD Play semaphore
\Parameters:
\- void :
\Returns:
\*===========================================================================*/
{

	XDEBUG_DEFINE_FUNC ("VODPlayInitSemaphore")

	int stat;
#ifndef XTVSER_FEATURE_SAFE_REMOVAL
	VODPlay_sync_data.sem_handle			= XNULL; 
#endif
	VODPlay_sync_data.allow_task_reentrance = XTRUE;
	VODPlay_sync_data.current_task_id		= 0;
	VODPlay_sync_data.num_entrees			= 0;

	/* Create a binary semaphore. [The '1' indicates a binary semaphore.] */
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
if (VODPlay_sync_data.sem_handle			== XNULL)
{
#endif
#ifndef SEM_DEBUG
	stat = X_NDS_OS_CreateSemaphore( &VODPlay_sync_data.sem_handle, 1 );
#else
	stat = X_NDS_OS_CreateSemaphore( &VODPlay_sync_data.sem_handle, 1, "PVR::VODP_Sem" );
#endif

	XERR_AB( stat == X_NDS_OS_STATUS_OK );
	XDEBUG_HIGH_REPORT_1(0u, " succeeded. Created semaphore 0x%x", VODPlay_sync_data.sem_handle );
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
}
#endif
	XDEBUG_EXIT_POINT;

	return;
}

#else /* XTVSER_FEATURE_PULLVOD not defined */

/*
 * Functions which require module data as input return X_ERROR or ASSERT.
 * Functions which do not, returns the most-minimal "successful" data possible
 */

#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u)	/* if some debug code needs to be generated */
static char * NOT_IMPLEMENTED = "request not implemented";
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	*/

PUBFUNC XSTATUS VODPlay_Init(void) {
	XDEBUG_DEFINE_FUNC ("VODPlay_Init")
	return X_OK;
}

PUBFUNC XSTATUS VODPlay_Term(void) {
	XDEBUG_DEFINE_FUNC ("VODPlay_Term")
	return X_OK;
}

PUBFUNC XSTATUS VODPlay_DebugDisplay(void) {
	XDEBUG_DEFINE_FUNC ("VODPlay_DebugDisplay")
	return X_OK;
}

PUBFUNC XUSHORT VODPlay_NumSessionsInUse(void) {
	XDEBUG_DEFINE_FUNC ("VODPlay_NumSessionsInUse")
	return 0;
}

PUBFUNC XSTATUS VODPlay_Notify(	_in_  E_PSC_EVENT event,
							    _in_  PSC_EVENT_DATA * pEventData) {
	XDEBUG_DEFINE_FUNC ("VODPlay_Notify")
	UNUSED_ARG(event)
	UNUSED_ARG(*pEventData)
	return X_OK;
}

PUBFUNC XSTATUS VODPlay_ReceiveMsg (_in_  XMSG *msg) {
	XDEBUG_DEFINE_FUNC ("VODPlay_ReceiveMsg")
	UNUSED_ARG(*msg);
	return X_OK;
}

PUBFUNC XSTATUS VODPlay_Start(
			_in_  XLOCATOR  *pSrc,
 			_in_  XLOCATOR  *pDest,
			_in_  XPVR_VOD_PLAY_CONFIG *pConfigParams, 			  
			_out_ VOD_PLAY_HANDLE *pVODPlay_handle) {
	XDEBUG_DEFINE_FUNC ("VODPlay_Start")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(*pSrc)
	UNUSED_ARG(*pDest)
	UNUSED_ARG(*pConfigParams)
	UNUSED_ARG(*pVODPlay_handle)
	return X_ERROR;
}

PUBFUNC XSTATUS VODPlay_Stop(_in_  VOD_PLAY_HANDLE VODPlay_handle,
							 _in_  XSTOP_MODE stop_mode) {
	XDEBUG_DEFINE_FUNC ("VODPlay_Stop")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_handle)
	UNUSED_ARG(stop_mode)
	return X_ERROR;
}

PUBFUNC XSTATUS VODPlay_SetSpeed(_in_  VOD_PLAY_HANDLE VODPlay_handle,
								 _in_  XLONG  speed) {
	XDEBUG_DEFINE_FUNC ("VODPlay_SetSpeed")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_handle)
	UNUSED_ARG(speed)
	return X_ERROR;
}

PUBFUNC XSTATUS VODPlay_SetPosition(
                        _in_  VOD_PLAY_HANDLE VODPlay_handle,
 						_in_  XPOSITION_OFFSET pos_origin,
						_in_  XDURATION pos_in_ms) {
	XDEBUG_DEFINE_FUNC ("VODPlay_SetPosition")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_handle)
	UNUSED_ARG(pos_origin)
	UNUSED_ARG(pos_in_ms)
	return X_ERROR;
}

PUBFUNC XSTATUS VODPlay_GetState(_in_  VOD_PLAY_HANDLE VODPlay_handle,
								 _out_ VOD_PLAY_STATE *pVODPlay_state) {
	XDEBUG_DEFINE_FUNC ("VODPlay_GetState")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_handle)
	UNUSED_ARG(*pVODPlay_state)
	return X_ERROR;
}

PUBFUNC XSTATUS VODPlay_GetProgram(	_in_  VOD_PLAY_HANDLE VODPlay_handle,
								   _out_ XPROGRAM_ID *pProg_id) {
	XDEBUG_DEFINE_FUNC ("VODPlay_GetProgram")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_handle)
	UNUSED_ARG(*pProg_id)
	return X_ERROR;
}

PUBFUNC XSTATUS VODPlay_GetXcon(_in_  VOD_PLAY_HANDLE VODPlay_handle,
								_out_ XCONNECTION *pXcon) {
	XDEBUG_DEFINE_FUNC ("VODPlay_GetXcon")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_handle)
	UNUSED_ARG(*pXcon)
	return X_ERROR;
}

PUBFUNC XSTATUS VODPlay_GetDest(_in_  VOD_PLAY_HANDLE VODPlay_handle,
								_out_ XLOCATOR  *pDest) {
	XDEBUG_DEFINE_FUNC ("VODPlay_GetDest")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_handle)
	UNUSED_ARG(*pDest)
	return X_ERROR;
}

PUBFUNC XSTATUS VODPlay_GetSpeed(_in_  VOD_PLAY_HANDLE VODPlay_handle,
								 _out_ XLONG  *pSpeed) {
	XDEBUG_DEFINE_FUNC ("VODPlay_GetSpeed")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_handle)
	UNUSED_ARG(*pSpeed)
	return X_ERROR;
}

PUBFUNC XSTATUS VODPlay_GetPosition(_in_  VOD_PLAY_HANDLE VODPlay_handle,
									_out_ XDURATION  *pPosition_in_ms) {
	XDEBUG_DEFINE_FUNC ("VODPlay_GetPosition")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_handle)
	UNUSED_ARG(*pPosition_in_ms)
	return X_ERROR;
}

PUBFUNC XSTATUS VODPlay_FindBySrcAndDest(_in_  XLOCATOR *pSrc,
                                         _in_  XLOCATOR  *pDest,
                                         _out_ VOD_PLAY_HANDLE *pVODPlay_handle) {
	XDEBUG_DEFINE_FUNC ("VODPlay_FindBySrcAndDest")
	UNUSED_ARG(*pSrc)
	UNUSED_ARG(*pDest)
	UNUSED_ARG(*pVODPlay_handle)
	return PLAY_ERR_NOT_FOUND;
}

PUBFUNC XSTATUS VODPlay_FindByProgramAndDest(_in_  XPROGRAM_ID	   prog_id,
 									  		 _in_  XLOCATOR  	   *pDest,
											 _out_ VOD_PLAY_HANDLE *pVODPlay_handle) {
	XDEBUG_DEFINE_FUNC ("VODPlay_FindByProgramAndDest")
	UNUSED_ARG(prog_id)
	UNUSED_ARG(*pDest)
	UNUSED_ARG(*pVODPlay_handle)
	return PLAY_ERR_NOT_FOUND;
}

PUBFUNC XSTATUS VODPlay_FindByXcon(
                        _in_  XCONNECTION xcon,
						_out_ VOD_PLAY_HANDLE * pVODPlay_handle) {

	XDEBUG_DEFINE_FUNC ("VODPlay_FindByXcon")
	UNUSED_ARG(xcon)
	UNUSED_ARG(*pVODPlay_handle)
	return PLAY_ERR_NOT_FOUND;
}

PUBFUNC XSTATUS VODPlay_FindByDest(	_in_ XLOCATOR			*pDest,
									_out_ XULONG			*pNum_VODPlay_handles,
									_out_ VOD_PLAY_HANDLE	*pVODPlay_handle_buf ) {

	XDEBUG_DEFINE_FUNC ("VODPlay_FindByDest")
	UNUSED_ARG(*pDest)
	UNUSED_ARG(*pVODPlay_handle_buf)
	if (pNum_VODPlay_handles != XNULL) {
		*pNum_VODPlay_handles = 0;
	}
	return X_OK;
}

PUBFUNC XSTATUS VODPlay_FindByProgram(_in_  XPROGRAM_ID prog_id,
									  _in_  VOD_PLAY_HANDLE prev_VODPlay_handle,
									  _out_ VOD_PLAY_HANDLE *pVODPlay_handle) {
	XDEBUG_DEFINE_FUNC ("VODPlay_FindByProgram")
	XSTATUS stat;

	UNUSED_ARG(prog_id)
	UNUSED_ARG(*pVODPlay_handle)
	if (prev_VODPlay_handle == VOD_PLAY_HANDLE_ILLEGAL) {
		stat = PLAY_ERR_NOT_FOUND;
	}
	else {
		XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
		stat = X_ERROR;
	}
	return stat;
}

PUBFUNC XSTATUS VODPlay_GetHandles(_in_  XULONG max_num,
								   _out_ VOD_PLAY_HANDLE * pVODPlay_handles,
								   _out_ XULONG *pNum_handles) {
	XDEBUG_DEFINE_FUNC ("VODPlay_GetHandles")
	UNUSED_ARG(max_num)
	UNUSED_ARG(*pVODPlay_handles)
	if (pNum_handles != XNULL) {
		*pNum_handles = 0;
	}
	return X_OK;
}

PUBFUNC XSTATUS VODPlay_IsTriggerForLED(_in_ VOD_PLAY_HANDLE VODPlay_handle, _out_ XBOOL *pIs_trigger) {
	XDEBUG_DEFINE_FUNC ("VODPlay_IsTriggerForLED")
	XDEBUG_ASSERT_ZERO(NOT_IMPLEMENTED);
	UNUSED_ARG(VODPlay_handle)
	UNUSED_ARG(*pIs_trigger)
	return X_ERROR; // ASSERT?
}

PUBFUNC XBOOL VODPlay_GetIsVODPlayDisabled(void) {
	XDEBUG_DEFINE_FUNC ("VODPlay_GetIsVODPlayDisabled")
	return XTRUE;
}

PUBFUNC XSTATUS VODPlay_SetIsVODPlayDisabled(_in_ XBOOL new_value) {
	XDEBUG_DEFINE_FUNC ("VODPlay_SetIsVODPlayDisabled")
	UNUSED_ARG(new_value)
	return X_OK;
}

#endif /* XTVSER_FEATURE_PULLVOD */
