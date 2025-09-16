/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: 			transfer.c
  Originated by  	:        	On  : 12/31/2002
  $Version      	:           $$From:                $$By:                 $
  ==============================================================================
  \Implementation Details:
   		This module is responsible for management of the PSC actions done for transfer
 	and of the states the program goes through during the transfer time.
		Per each transfer session, a separate object is created, which stores the
 	relevant data for the transfer and the state - machine of the event. A transfer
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
#include "pvr.h"
#include "tv_core.h"
#include "record.h"
#include "transfer.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"
//#include "ctlg_transcode.h"
#ifdef XTVSER_FEATURE_XADS
#include "dsm_api.h"
#endif

/******************************************************************************\
  \Definitions
\******************************************************************************/
/* Possible state machine inputs */
typedef enum E_TRANSFER_INP_ {
    E_TRANSFER_INP_NULL,            /* Unused */
	E_TRANSFER_INP_RUN,             /* Occurs when a request is issued to PANEL to start program transfer */
    E_TRANSFER_INP_ABORT,     		/* Occurs when a request is issued to PANEL to stop transfer */
	E_TRANSFER_INP_ERROR,     		/* Occurs when an error is received from PANEL or MW */
	E_TRANSFER_INP_RUNNING,         /* Occurs when PANEL or MW reports transfer is running */
	E_TRANSFER_INP_STOPPED,         /* Occurs when PANEL or MW reports that transfer stopped normally */
	E_TRANSFER_INP_RELEASED	        /* Occurs when transfer PANEL & MW resources have been released */
} E_TRANSFER_INPUT;

/* State machine states */

/* transfer states reflect the state and interaction of the transfer module
 * with the underlying (software) machinery used to manage and transfer the program. */

typedef enum E_TRANSFER_INT_ST_ {
	E_TRANSFER_INT_ST_NULL,			/* Idle. (Resources released) */
	E_TRANSFER_INT_ST_WAIT_RUN,		/* transfer requested. (Waiting/Check for "Running" response) */
    E_TRANSFER_INT_ST_RUNNING,      /* transfer is active and Running. */
    E_TRANSFER_INT_ST_WAIT_STOP,    /* Stop of transfer requested. (Waiting/Check for "Stopped" response) */
    E_TRANSFER_INT_ST_WAIT_RELEASE	/* Release of Xconnection requested. (Waiting/Check for Release) */
} E_TRANSFER_INT_STATES;

/* maximum length of the string describing a state */
#define MAX_STATE_STRING_LEN 30

typedef XULONG TRANSFER_SESSION_ID;

/* structure stored per transfer */
typedef struct TRANSFER_SESSION_ {
	TRANSFER_SESSION_ID		session_id;						/* id of the current transfer session */

	/* internal data */
	XPROGRAM_ID 	prog_id; 						/* Catalog ID of the program */
	XLOCATOR		dest;							/* transfer destination */
	XCONNECTION 	xcon; 							/* Xconnection on which the program is transfering */
	XRECORD_REASON	last_xcon_reason;   			/* Status: reason for (last) stop/error/warning. */
	XUCHAR			file_name [PSC_MAX_FILE_NAME]; 	/* transfer file name (needed mostly for the split scenario */
  XUCHAR      full_path_name [XFILE_FULL_PATH_NAME_MAX_LEN]; /* transfer full path name (including drive letter) */
  XPVR_DRIVE_HANDLE drive_handle;					/* handle for PANEL_PowerDeviceON/OFF */
	XBOOL			has_been_stopped; 				/* Flag: whether the transfer is requested to stop. */
	/* State machine */
	XULONG 			byte_position_offset;
	XHANDLE       	fsm;               				/* Handle of the state machine that manages transfer */
	XULONG 	stop_reason;
	XLONG			player_unique_id;
	PLAYER_STOP_MODE stop_mode;
} TRANSFER_SESSION;

/* Illegal session identifier */
#define TRANSFER_SESSION_ID_ILLEGAL 0

/* Message TYPEs sent to transfer Sessions (as of writing, there is only one: FSM Input) */

static PLAYER_PLUGIN_PARAMS function_table = { XNULL };


typedef enum E_TRANSFER_MSG_TYPE_ {
	E_TRANSFER_MSG_TYPE_FSM = E_PSC_NOTIFY_INTERNAL_TRANSFER_MODULE_RANGE_START   /* message containing FSM input */
} E_TRANSFER_MSG_TYPE;

/* Parts of a message sent to the transfer Module */
#define TRANSFER_MSG_TYPE XTYPE           /* The TYPE of message being sent to the Transfer session */
#define TRANSFER_MSG_SESSION_ID info.l[1] /* The ID of the Transfer session to receive the message */
#define TRANSFER_MSG_FSM_INPUT info.s[1]  /* The input to be sent to the the Transfer session's FSM */

#define TRANSCODED_CONTENT_LICENSE_SIZE     (4*1024)

/***********************************************************/
/* Definitions for Debug printouts */

/* File name */
XDEBUG_DEFINE_FILE("TRANSFER", PVR)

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


/*----------------------------------------------------*/
/*  State transition functions */
/*----------------------------------------------------*/

/*----------------------------------------------------*/
/*             Session management functions           */
/*----------------------------------------------------*/
PRVFUNC STATUS Transfer_Start(PLUGIN_SESSION_START_PARAM *st_param, PLAYER_SESSION_HANDLE *handlePlugin );
PRVFUNC STATUS Transfer_Stop(_in_  PLAYER_SESSION_HANDLE transfer_handle,_in_ PLAYER_STOP_MODE stop_mode ,_in_ XULONG stop_reason);
PRVFUNC void TransferWaitConfigureState(_in_out_ TRANSFER_SESSION *this);
PRVFUNC void TransferRunningState(_in_out_ TRANSFER_SESSION *this);
PRVFUNC void TransferWaitStopState(_in_out_ TRANSFER_SESSION *this);
PRVFUNC void TransferWaitReleaseState(_in_out_ TRANSFER_SESSION *this);
PRVFUNC void TransferHandleEnded(_in_out_ TRANSFER_SESSION *this);
PRVFUNC XSTATUS TransferHandleXconnChanged(_in_ E_PSC_EVENT event,
									   _in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS TransferHandleOffsetChanged(_in_ TRANSFER_SESSION *xcon_transfer_session, _in_ XULONG offset);
PRVFUNC XSTATUS TransferHandleEndReached(_in_ TRANSFER_SESSION *xcon_transfer_session);
PRVFUNC XSTATUS TransferStartConfigure(_in_ TRANSFER_SESSION *this);
PRVFUNC XSTATUS TransferStartTransfer(_in_ TRANSFER_SESSION *this);
PRVFUNC XSTATUS TransferGetCatalogHandle(_out_ XCATHANDLE *pCat_handle);
PRVFUNC	XSTATUS TransferGetProgramHandles(_in_  TRANSFER_SESSION *this,
									  _out_ XCATHANDLE  *pCat_handle,
									  _out_ XPROGHANDLE *pProg_handle);
PRVFUNC XSTATUS TransferGetHandle( _in_ TRANSFER_SESSION * this,
										_out_ TRANSFER_HANDLE *pTransfer_handle);
PRVFUNC XSTATUS TransferGetFromTransferHandle( _in_ TRANSFER_HANDLE transfer_handle,
									   _out_ TRANSFER_SESSION **pptransfer_session);

PRVFUNC XSTATUS TransferFindThisBySessionId(_in_  TRANSFER_SESSION_ID session_id,
										_out_ TRANSFER_SESSION **ptransfer_session);
PRVFUNC XSTATUS TransferSendMessage(_in_  XMSG *pMsg);
PRVFUNC XSTATUS TransferLock(void);
PRVFUNC XSTATUS TransferUnlock(void);
PRVFUNC XSTATUS TransferHandleFSMInput(_in_ TRANSFER_SESSION * this,
									 _in_ E_TRANSFER_INPUT fsm_input, _in_ XBOOL is_async);

PRVFUNC XSTATUS TransferGetFSMState(_in_ TRANSFER_SESSION * this,
									 _out_ E_TRANSFER_INT_STATES *pInternal_transfer_state);

PRVFUNC XSTATUS TransferAllocateNew(_in_ XPROGRAM_ID prog_id,
										_out_ TRANSFER_SESSION **ppNew_transfer_session,
										_in_ XLOCATOR 	*pDest,
								_out_ XBOOL *pIs_new);
PRVFUNC XSTATUS TransferInitializeEntry( _in_ TRANSFER_SESSION *this);

PRVFUNC XSTATUS TransferFree(_in_ TRANSFER_SESSION * this);

PRVFUNC XSTATUS TransferSendNotify(	_in_ TRANSFER_SESSION *this,
								_in_ E_PSC_EVENT psc_event);
PRVFUNC XSTATUS TransferHandleError(_in_out_ TRANSFER_SESSION *this, PLAYER_ERROR_REASON reason);


PRVFUNC STATUS TransferConvertXstatusToPstatus(XSTATUS Xstat);
PRVFUNC PLAYER_ERROR_REASON RecordToPlayerReason(XRECORD_REASON rReason);


/*----------------------------------------------------*/
/*    Handles, session, and pvr_index lookup functions    */
/*----------------------------------------------------*/

/*----------------------------------------------------*/
/*          Session data retrieval functions          */
/*----------------------------------------------------*/
/*----------------------------------------*/
/* Message Parsing/Construction functions */
/*----------------------------------------*/
PRVFUNC E_TRANSFER_MSG_TYPE getMsgType				(XMSG *pMsg);
PRVFUNC void			setMsgType				(XMSG *pMsg, E_TRANSFER_MSG_TYPE type);

PRVFUNC TRANSFER_SESSION_ID getMsgSessionId			(XMSG *pMsg);
PRVFUNC void			setMsgSessionId			(XMSG *pMsg, TRANSFER_SESSION_ID session_id);

PRVFUNC E_TRANSFER_INPUT	getMsgFsmInput			(XMSG *pMsg);
PRVFUNC void			setMsgFsmInput			(XMSG *pMsg, E_TRANSFER_INPUT fsm_input);

/*----------------------------------------------------*/
/*             Message sending functions              */
/*----------------------------------------------------*/



/*----------------------------------------------------*/
/*             Message handling functions             */
/*----------------------------------------------------*/


/******************************************************************************\
  \Variables
\******************************************************************************/
static FSM_ENTRY TransferEntries[] = {

	/* Normal termination (1 entry) */
    E(  FSM_ALL_STATES,                 	/* state */
        E_TRANSFER_INP_ABORT,               	/* input */
        E_TRANSFER_INT_ST_WAIT_STOP,   			/* new state */
        (FSM_ACTION)TransferWaitStopState ),	/* action */

	/* Abnormal termination (1 entry) */
    E(  FSM_ALL_STATES,                 	/* state */
        E_TRANSFER_INP_ERROR,               	/* input */
        E_TRANSFER_INT_ST_WAIT_RELEASE,			/* new state */
        (FSM_ACTION)TransferWaitReleaseState), 	/* action */

	/* Standard flow (5 entries) */
    E(  E_TRANSFER_INT_ST_NULL,					/* state */
        E_TRANSFER_INP_RUN,  			 		/* input */
        E_TRANSFER_INT_ST_WAIT_RUN,				/* new state */
        (FSM_ACTION)TransferWaitConfigureState ),  	/* action */    

    E(  E_TRANSFER_INT_ST_WAIT_RUN,   			/* state */
        E_TRANSFER_INP_RUNNING,   				/* input */
        E_TRANSFER_INT_ST_RUNNING,				/* new state */
        (FSM_ACTION)TransferRunningState ), 	/* action */
        	

	E(	E_TRANSFER_INT_ST_WAIT_RUN,				/* state */
        E_TRANSFER_INP_STOPPED,   				/* input */
        E_TRANSFER_INT_ST_WAIT_RELEASE,         /* new state */
		(FSM_ACTION)TransferWaitReleaseState), 	/* action */

    E(  E_TRANSFER_INT_ST_WAIT_STOP,        	/* state */
        E_TRANSFER_INP_STOPPED,   				/* input */
        E_TRANSFER_INT_ST_WAIT_RELEASE,         /* new state */
		(FSM_ACTION)TransferWaitReleaseState), 	/* action */

    E(  E_TRANSFER_INT_ST_WAIT_STOP,        	/* state */
        E_TRANSFER_INP_RELEASED,   				/* input */
        E_TRANSFER_INT_ST_NULL,         		/* new state */
		(FSM_ACTION)TransferHandleEnded), 		/* action */

    E(  E_TRANSFER_INT_ST_WAIT_RELEASE,        	/* state */
        E_TRANSFER_INP_RELEASED,   				/* input */
        E_TRANSFER_INT_ST_NULL,          		/* new state */
		(FSM_ACTION)TransferHandleEnded),		/* action */

	/* Null effects (4 entries) */
    E(  E_TRANSFER_INT_ST_NULL,					/* state */
        E_TRANSFER_INP_ABORT,  			 		/* input */
        E_TRANSFER_INT_ST_NULL,					/* new state */
        (FSM_ACTION)XNULL ),  				/* action */

    E(  E_TRANSFER_INT_ST_WAIT_STOP,        	/* state */
        E_TRANSFER_INP_ABORT,   				/* input */
        E_TRANSFER_INT_ST_WAIT_STOP,        	/* new state */
		(FSM_ACTION) XNULL),				/* action */

    E(  E_TRANSFER_INT_ST_WAIT_RELEASE,        	/* state */
        E_TRANSFER_INP_ABORT,   				/* input */
        E_TRANSFER_INT_ST_WAIT_RELEASE,         /* new state */
		(FSM_ACTION)XNULL),					/* action */

    E(  E_TRANSFER_INT_ST_WAIT_RELEASE,        	/* state */
        E_TRANSFER_INP_ERROR,   				/* input */
        E_TRANSFER_INT_ST_WAIT_RELEASE,        	/* new state */
		(FSM_ACTION) XNULL)					/* action */
};

/* transfer sessions */
static TRANSFER_SESSION TransferSessions[TRANSFER_MAX_HANDLES_NUM];

/* Number of "living" transfer sessions */
static XUSHORT transfer_num_sessions_in_use;

/* Running counter for allocating session ids */
static XULONG transfer_next_session_id = 0;

/* Cleanup Process: transfer disable */
static XBOOL IstransferDisabled = XFALSE;


/* Message status counters. */
static	XULONG		transfer_sent_int_msg;      /* Count of internal messages sent */
static  XULONG		transfer_received_int_msg;  /* Count of internal messages received */
static  XULONG		transfer_delivered_int_msg; /* Count of internal messages delivered */


static 	XBOOL	is_Transfer_initialised = XFALSE; /*introduced during MRDVR transfer. */


/* Device user handle assigned to the pvr_record by xdevman */

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS Transfer_Init(void)
{
	XDEBUG_DEFINE_FUNC("Transfer_Init")

  	XSTATUS	stat = X_OK;
  	int		i = 0;
	
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

  	FSM_INIT	init; /* FSM initialization structure */


/*For MRDVR , Dvrlite boxes , transfer module will be initialised in LIVE mode .Now , if the dvrlite box enters
		FULL PVR mode we should not be re-initialising stuffs which are already initialsed.Hence the check*/

	if(is_Transfer_initialised == XFALSE){
		
		XDEBUG_LOW_REPORT_0(0u,"FIRST TRANSFER_INIT IN LIVE MODE ");
		
	  	/* Initialize the entire transferSessions list to null values. */
	  	memset(TransferSessions, 0, sizeof(TRANSFER_SESSION) * TRANSFER_MAX_HANDLES_NUM);

		/* Set the common parts of the FSM Initialization for all transfer Sessions. */
	  		memset( &init, 0, sizeof(FSM_INIT));

	  		init.num_entries  = XELEMENTS(TransferEntries);
	  		init.entries      = TransferEntries;
	  		init.data		  = (void *)(&(TransferSessions[i]));
	  		strcpy((char *)init.name, "");

		/* For each potential transfer Session create   */
		/* an associated finite state machine.     */

	  	for (i = 0; i < TRANSFER_MAX_HANDLES_NUM; i++) {
	  		init.data						= (void *)(&TransferSessions[i]);
	  		TransferSessions[i].fsm = FSM_Init(&init);
			TransferSessions[i].session_id 	= TRANSFER_SESSION_ID_ILLEGAL;   /* Initially unused */
			TransferSessions[i].drive_handle = XPVR_DRIVE_HANDLE_ILLEGAL; /* Initially power off */ 
	  	}
		transfer_num_sessions_in_use = 0;

		/* Set the primary transfer destination. */
		/* Initialize internal message counters. */
		
		

	
	
	if(stat == X_OK){
		
		function_table.fp_player_start = Transfer_Start;
		function_table.fp_player_stop = Transfer_Stop;	
		function_table.fp_player_setspeed = NULL;	
		function_table.fp_player_setposition = NULL;
		function_table.fp_player_setconfig	= NULL;
		function_table.fp_player_getspeed	= NULL;
		function_table.fp_player_getposition = NULL;
		function_table.fp_player_getconfig   =  NULL;
		stat = PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_FILE_TRANSFER,&function_table);
		}
		if(stat == X_OK)
			is_Transfer_initialised = XTRUE;
	}
	
	else
	{
		
		XDEBUG_ERROR_0(0u,"Transfer module is already initialized");
		stat = X_OK;
	}
  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transfer_Term(_in_ XBOOL IsTermFSM, _in_ XRECORD_REASON StopRecReason ) 
{
/* This Function must not be called by PSC itself */
	XDEBUG_DEFINE_FUNC("Transfer_Term")

    TRANSFER_HANDLE   transferHandles[TRANSFER_MAX_HANDLES_NUM];
    unsigned long	ticksPerTenthSec;
    XBOOL           PendingStop = XTRUE;
 	XSTATUS			stat 		= X_OK;
	XULONG          num = 0;
	XUSHORT         i = 0;
	PLAYER_ERROR_REASON	PlayerReason=PLAYER_ERROR_REASON_USER_REQUESTED;
	if(is_Transfer_initialised == XTRUE)
	{
		ticksPerTenthSec = X_NDS_OS_Time_Tick_Per_Sec() / 10;

		/* Issue stop orders for all transfers, and wait until all have stopped. */
	    while (PendingStop == XTRUE) 
		{
	        PendingStop = XFALSE;
	        stat = Transfer_GetHandles(TRANSFER_MAX_HANDLES_NUM, transferHandles, &num);
	        if (stat == X_OK) 
			{
	        	PendingStop = (num > 0) ? XTRUE : XFALSE;

	            for (i = 0 ; i < num ; i++) 
				{
					if(StopRecReason==E_XREC_WARN_REASON_DEVICE_ACTIVITY_STOPPED)
					{
						PlayerReason = PLAYER_ERROR_REASON_DEVICE_ACTIVITY_STOPPED;
					}
					else if(StopRecReason==E_XREC_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE)
					{
						PlayerReason = PLAYER_ERROR_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE;
					}
					else if(StopRecReason==E_XREC_WARN_REASON_THERMAL_SHUTDOWN)
					{
						PlayerReason = E_XREC_WARN_REASON_THERMAL_SHUTDOWN;
					}
					else if(StopRecReason==E_XREC_WARN_REASON_STOPPED_FOR_SCANNING)
					{
						PlayerReason = PLAYER_ERROR_REASON_STOPPED_FOR_SCANNING;
					}
					else if(StopRecReason==E_XREC_WARN_REASON_CARD_REMOVED)
					{
						PlayerReason = PLAYER_ERROR_REASON_CARD_REMOVED;
					}
					else if(StopRecReason==E_XREC_WARN_REASON_FEATURE_DISABLED)
					{
						PlayerReason = PLAYER_ERROR_REASON_FEATURE_DISABLED;
					}
	                stat = Transfer_Stop(\
							(PLAYER_SESSION_HANDLE)transferHandles[i],
							PLAYER_STOP_MODE_DEFAULT, 
							(XULONG)PlayerReason);
					
	                /* Ignore transfer_Stop status */
	                stat = X_OK;
	            }
        	}

			X_NDS_OS_Time_Delay(ticksPerTenthSec);
  		}
  		if(IsTermFSM==XTRUE)
	  	{
		  /* Clear finite state machines for all transfer sessions. */
			for( i = 0; i < TRANSFER_MAX_HANDLES_NUM; i++ )
			{
			  	if( 0 != TransferSessions[ i ].fsm ) 
				{
					FSM_Term( TransferSessions[ i ].fsm );
					TransferSessions[ i ].fsm = 0;
			  	}
			}
	  	
			if(stat == X_OK)
				stat = PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_FILE_TRANSFER);
			if(stat == X_OK)
				is_Transfer_initialised = XFALSE;
		}
	}
	else
	{
		XDEBUG_ERROR_0(0u,"Transfer module is already terminated");
		stat = X_OK;
	}
	
  	return stat;
}

/*===========================================================================*/


/*===========================================================================*/
PUBFUNC XSTATUS Transfer_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
{
	XDEBUG_DEFINE_FUNC("Transfer_Notify")

  	XSTATUS	stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;

	/* Lock the transfer module data. */
	if (stat == X_OK) {
        lock_stat = TransferLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		/* Pass notification to the appropriate function according to type of change */
		switch (event) {
			case  E_PSC_EVENT_XCON_TRANSFER_CREATED:
			case  E_PSC_EVENT_XCON_TRANSFER_DESTROYED:
			case  E_PSC_EVENT_XCON_TRANSFER_START:
			case  E_PSC_EVENT_XCON_TRANSFER_STOPPED:
			case  E_PSC_EVENT_XCON_TRANSFER_WARNING:
			case  E_PSC_EVENT_XCON_TRANSFER_ERROR:
			case  E_PSC_EVENT_XCON_TRANSFER_OFFSET_CHANGED:
			case  E_PSC_EVENT_XCON_TRANSFER_END_REACHED:
			case  E_PSC_EVENT_XCON_INTERRUPTION_REACHED_1:
			case  E_PSC_EVENT_XCON_INTERRUPTION_REACHED_2:
	        case  E_PSC_EVENT_XCON_CONTENT_INFO_REACHED:
			case  E_PSC_EVENT_NETWORK_TRANSFER_EOB_REACHED:

            	stat = TransferHandleXconnChanged (event, pEventData);
				break;
			default:
				break;
  		} /* switch */
	}

	/* Unlock the transfer module data. */
	if (lock_stat == X_OK) {
        lock_stat = TransferUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	
	}

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transfer_ReceiveMsg (_in_  XMSG *msg)
{
	XDEBUG_DEFINE_FUNC("Transfer_ReceiveMsg")

  	XSTATUS	stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
  	TRANSFER_SESSION *this = XNULL; /* transfer session to receive the message */

	/* lock the transfer module data */
	if (stat == X_OK) {
        lock_stat = TransferLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		transfer_received_int_msg++;  /* Count the internal message as received. */
	}

	/* Locate the message target. */
	if (stat == X_OK) {
        stat = TransferFindThisBySessionId (getMsgSessionId(msg), &this);
	}

	/* Dispatch the message to the appropriate handler. */
	if (stat == X_OK) {
  		switch (getMsgType(msg)) {
			case E_TRANSFER_MSG_TYPE_FSM:
				stat = TransferHandleFSMInput (this, getMsgFsmInput(msg), XFALSE);
				if (stat == X_OK) {
					transfer_delivered_int_msg++;  /* Count the internal message as delivered */
				}
				
				break;
			default:
				XDEBUG_ASSERT_ZERO ("Unknown message type");
				break;
  		}
	}

	/* unlock the transfer module data */
	if (lock_stat == X_OK) {
        lock_stat = TransferUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
		
	}

  	return stat;
}

/*===========================================================================*/
PRVFUNC STATUS Transfer_Start(PLUGIN_SESSION_START_PARAM *st_param, PLAYER_SESSION_HANDLE *handlePlugin )
{
	XDEBUG_DEFINE_FUNC("Tranfer_Start")

	XSTATUS				stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	TRANSFER_SESSION *		pTransferSession = XNULL;	/* the transfer session object */
	XBOOL				isPVREnabled = XTRUE;
	XPVR_ENABLED_INFO	enabledInfo;		/* which PVR activity is enabled/disabled */
	XPROGRAM_ID 	prog_id = XPROGRAM_ID_ILLEGAL;
	XLOCATOR 		pDest;
	XBOOL is_new;

	/* Milestone information */

	/* The following variables are encased in #if to prevent compiler warnings when not used. */
	
	#ifdef XDEBUG_MILESTONES
	XCONNECTION		 xconn;
	#endif

	
	*handlePlugin = (PLAYER_SESSION_HANDLE)TRANSFER_HANDLE_ILLEGAL;

	
    

	/* lock the transfer module data */
	if (stat == X_OK) {
        lock_stat = TransferLock ();
		stat = lock_stat; 
	}

	/* Check PVR functionality permission (CA-controlled). */
	if(is_Transfer_initialised == XFALSE)
		stat = XSTATUS_PVR_NOT_ENABLED;
	
	if (stat == X_OK)
		stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);

	if ((stat == X_OK) && (isPVREnabled == XFALSE) &&
		(enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL ||
		 enabledInfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY))
		stat = XSTATUS_PVR_NOT_ENABLED;
	
	if(stat == X_OK){
		/*interaction with content util to get the Prog ram id form the the Sorce locator and for the destination using cntext locator*/ 
		stat = CU_GetContentReference(st_param->content_id,CU_GET_REF_TYPE_PROGRAM_ID,&prog_id,sizeof(prog_id));
		if(stat!= X_OK)
			stat = TRANSFER_ERR_PARAM_ERROR;
	}

	/* Allocate a new transfer(or return existing transfer session). */
	if(stat == X_OK)
		stat = XMW_LOCATOR_MakeContext(st_param->context_id,&pDest);
	
	if (stat == X_OK) {
        stat = TransferAllocateNew (prog_id, &pTransferSession,&pDest,&is_new);
	}

	/* If this is a new transfer configure and start it. */
	if ((stat == X_OK) && (is_new == XTRUE)) {

		if (stat == X_OK) {
			/* Set properties, setup/start xconnection & state machine function. */
			pTransferSession->player_unique_id = st_param->unique_id;
			pTransferSession->byte_position_offset = st_param->start_param.transfer.byte_offset;
			stat = TransferStartConfigure (pTransferSession);

			if (stat == X_OK) {
				/*  Return the transfer handle .*/
				stat = TransferGetHandle (pTransferSession, (TRANSFER_HANDLE*)handlePlugin);
			} else {	/* Error during Start transfer. */

				/* Release the xconnection if the start failed. */
				if ( (pTransferSession -> xcon != XCONNECTION_INVALID)) {
					pTransferSession->stop_reason = 0;
					PANEL_TransferStop (pTransferSession -> xcon,XSTOP_MODE_DEFAULT,pTransferSession->stop_reason); 
					PANEL_AllowRelease (pTransferSession -> xcon);
				}
			}
		}

		/* If the transfer start failed... */
		if (stat != X_OK) {
			/* Release the transfer session. */
            TransferFree (pTransferSession);
		}

	} else {
		/* If transfer already exists return an error. */
		if (stat == X_OK) {
			stat = TRANSFER_ERR_ALREADY_RUNNING;
		}
	}

	/* Unlock the transfer module data. */
	if (lock_stat == X_OK) {
        lock_stat = TransferUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"started transfering prog_id:%d, transfer handle:0x%x, stat:%d \n",prog_id, *handlePlugin, stat);

	return TransferConvertXstatusToPstatus(stat);
}


/*===========================================================================*/


/*===========================================================================*/
PRVFUNC STATUS Transfer_Stop(_in_  PLAYER_SESSION_HANDLE transfer_handle,_in_ PLAYER_STOP_MODE stop_mode ,_in_ XULONG stop_reason)
{
	XDEBUG_DEFINE_FUNC("Transfer_Stop")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	TRANSFER_SESSION		*this = XNULL;   /* transfer session object */

	/* Lock the transfer module data. */
	if (stat == X_OK) {
        lock_stat = TransferLock();
		stat = lock_stat;
	}

	/* Fetch the associated transfer session object. */
	if (stat == X_OK) {
        stat = TransferGetFromTransferHandle ((TRANSFER_HANDLE)transfer_handle, &this);
	}
		if(stat == X_OK){
		this->stop_reason = stop_reason;
		this->stop_mode = stop_mode;
	}

	/* Set the reason as "requested". */
	if ((stat==X_OK) && (PVR_IsReasonOK (this -> last_xcon_reason) == XTRUE)) {
		this -> last_xcon_reason = E_REC_ERR_REASON_REQUESTED;
	}
	/* Check for another transfer on the same xconnection, even one that has stopped. */
  

	/* Send an internal message to initiate the stop process. */
	if (stat == X_OK) {
	  	/* Send an internal message to initiate the requested stop process. */

		/* If there is another transfer on the same xconnection, then the abort
		   request needs to be executed synchronously to avoid a race condition. */


			/* Issue the ABORT message synchronously. */
			/* Issue the ABORT message asynchronously. */
			stat = TransferHandleFSMInput(this, E_TRANSFER_INP_ABORT, XTRUE);
	}

	/* Unlock the transfer module data. */
	if (lock_stat == X_OK) {
        lock_stat = TransferUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}
 
	if (stat == X_OK) {
		XDEBUG_MILESTONE_4( 0u,
			"stopped transfering prog_id:%d, xcon:%d, transfer handle:0x%x, stat:%d \n",
			this->prog_id, this->xcon, transfer_handle, stat);
	}

	XDEBUG_HIGH_REPORT_2(0u,"stopped , transfer handle:0x%x, stat:%d \n",transfer_handle, stat);

	return  TransferConvertXstatusToPstatus(stat);
}

PUBFUNC XSTATUS TransferStop(_in_  TRANSFER_HANDLE transfer_handle,_in_ XRECORD_REASON stop_reason)
{
	XDEBUG_DEFINE_FUNC("TransferStop")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	TRANSFER_SESSION		*this = XNULL;   /* transfer session object */

	/* Lock the transfer module data. */
	if (stat == X_OK) {
        lock_stat = TransferLock();
		stat = lock_stat;
	}

	/* Fetch the associated transfer session object. */
	if (stat == X_OK) {
        stat = TransferGetFromTransferHandle ((TRANSFER_HANDLE)transfer_handle, &this);
	}

	/* Set the reason as "requested". */
	if ((stat==X_OK) && (PVR_IsReasonOK (this -> last_xcon_reason) == XTRUE)) {
		this -> last_xcon_reason = stop_reason;
	}
	/* Check for another transfer on the same xconnection, even one that has stopped. */
  

	/* Send an internal message to initiate the stop process. */
	if (stat == X_OK) {

			stat = TransferHandleFSMInput(this, E_TRANSFER_INP_ABORT, XTRUE);
	}

	/* Unlock the transfer module data. */
	if (lock_stat == X_OK) {
        lock_stat = TransferUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}
 
	if (stat == X_OK) {
		XDEBUG_MILESTONE_4( 0u,
			"stopped transfering prog_id:%d, xcon:%d, transfer handle:0x%x, stat:%d \n",
			this->prog_id, this->xcon, transfer_handle, stat);
	}

	XDEBUG_HIGH_REPORT_2(0u,"stopped transfering transfer handle:0x%x, stat:%d \n", transfer_handle, stat);

	return stat;
}


/*===========================================================================*/

/*===========================================================================*/


/*===========================================================================*/

/*==========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS Transfer_GetProgram(_in_  TRANSFER_HANDLE transfer_handle,
								  _out_ XPROGRAM_ID *pProg_id)
{
	XDEBUG_DEFINE_FUNC("Transfer_GetProgram")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	TRANSFER_SESSION *this = XNULL;   /* transfersession object */

	*pProg_id = XPROGRAM_ID_ILLEGAL;

	/* Lock the transfer module data. */
	if (stat == X_OK) {
        lock_stat = TransferLock ();
		stat = lock_stat;
	}

	/* Fetch the associated transfer session object. */
	if (stat == X_OK) {
        stat = TransferGetFromTransferHandle (transfer_handle, &this);
	}

	/* Return the program id. */
	if (stat == X_OK) {
		*pProg_id = this -> prog_id;
	}

	/* Unlock the transfer module data. */
	if (lock_stat == X_OK) {
        lock_stat = TransferUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transfer_GetXcon(_in_  TRANSFER_HANDLE transfer_handle,
							   _out_ XCONNECTION *pXcon)
{
	XDEBUG_DEFINE_FUNC("Transfer_GetXcon")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	TRANSFER_SESSION *this = XNULL;   /* transfer session object */

	*pXcon = XCONNECTION_INVALID;

	/* lock the transfer module data */
	if (stat == X_OK) {
        lock_stat = TransferLock ();
		stat = lock_stat;
	}

	/* Fetch the associated transfer session object. */
	if (stat == X_OK) {
        stat = TransferGetFromTransferHandle (transfer_handle, &this);
	}

	/* Retrieve the XConnection. */
	if (stat == X_OK) {
		*pXcon = this -> xcon;
	}

	/* Unlock the transfer module data. */
	if (lock_stat == X_OK) {
        lock_stat = TransferUnlock ();
		if (stat == X_OK) {
			stat = lock_stat;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Transfer_GetHandles(_in_  XULONG max_num,
									 _out_ TRANSFER_HANDLE * ptransfer_handles,
									 _out_ XULONG *pNum_handles)
{
	XDEBUG_DEFINE_FUNC("Transfer_GetHandles")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	int i = 0;
	*pNum_handles = 0;

	/* Lock the transfer module data. */
	if (stat == X_OK) {
        lock_stat = TransferLock ();
		stat = lock_stat;
	}

	/* Iterate through sessions data structure to find all valid entries. */
	for (i = 0; (stat == X_OK) && (i < TRANSFER_MAX_HANDLES_NUM); i++) {
		if (TransferSessions[i].session_id != TRANSFER_SESSION_ID_ILLEGAL) {
			/* If past the size limit - stop and return error. */
			if (*pNum_handles >=  max_num) {
				stat = XSTATUS_ERROR;
				break;
			}

			/* Place the valid transfer handle in the return array */
			stat = TransferGetHandle (&(TransferSessions[i]), &(ptransfer_handles[*pNum_handles]));
			if (stat == X_OK) {
				(*pNum_handles)++;
			}
		}
	}

	/* Unlock the transfer module data. */
	if (lock_stat == X_OK) {
        lock_stat = TransferUnlock ();
	}

	return stat;
}

/*===========================================================================*/


/*===========================================================================*/

/*===========================================================================*/


/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
  State transition functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/

PRVFUNC void TransferWaitConfigureState(_in_out_ TRANSFER_SESSION *this)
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
		this - the transfer session which was waiting for its associated Xconnection to run.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferWaitConfigureState")

	XSTATUS stat = X_OK;
	PANEL_XCON_STATUS con_status = PANEL_XCON_STATUS_UNDEFINED; /* status of the current transfering connection */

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
			stat = TransferHandleFSMInput (this, E_TRANSFER_INP_RUNNING, XFALSE);
			break;
		case PANEL_XCON_STATUS_STOPPING:
			/* If connection is already stopping then move to wait stopping state synchronously. */
			stat = TransferHandleFSMInput (this, E_TRANSFER_INP_ABORT, XFALSE);
			break;
		case PANEL_XCON_STATUS_STOPPED:
		case PANEL_XCON_STATUS_RELEASING:
			/* If connection is already stopped then move to stopped state synchronously. */
			stat = TransferHandleFSMInput (this, E_TRANSFER_INP_STOPPED, XFALSE);
			break;
		default:
			XDEBUG_ASSERT_ZERO ("Unknown conn state");
			break;
	}

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void TransferRunningState(_in_out_ TRANSFER_SESSION *this)
/*!<
  \Description: Handles entering (or re-entering) the running state:
				- update catalog relevant properties.
				- Store last viewed program.
				- set led.
				- notify clients about the transfer
  \Parameters:
		this - the transfersession which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferRunningState")

	XSTATUS stat = X_OK;
	PLAYER_SESSION_HANDLE pTransfer_handle;

	

	/* If the transfer is not a review buffer, nor a preview, */
	/* update the viewed flag and last transfered program. 		   */
	


	/* Notify clients that transfer has started on the Xconnection */
	/* (only once per Xconnection).							   */
		
		
		/* call unified player notification */
	if (stat==X_OK) {
		stat = TransferGetHandle(this,(TRANSFER_HANDLE*)&pTransfer_handle);
		if(stat == X_OK)
		stat = PLAYER_Notify(pTransfer_handle,this->player_unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_RUNNING,0);
      
		XDEBUG_HIGH_REPORT_3( 0u,
			 "TRANSFER_SESSION_STATE_RUNNING prog_id:%d, xcon:%d, reason:%d\n",
			 this ->prog_id, this -> xcon, this -> last_xcon_reason);

		/* Mark all other transfer sessions using the same Xconnection as "start msg sent". */
    }

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void TransferWaitStopState(_in_out_ TRANSFER_SESSION *this)
/*!<
  \Description: Handles entering (or re-entering) the wait stop state:
				- stop the xconnection or move to the stop state immediately.
  \Parameters:
		this - the transfersession which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferWaitStopState")

	XSTATUS stat = X_OK;
	PANEL_XCON_STATUS xcon_status=PANEL_XCON_STATUS_UNDEFINED;
	/* perform the actions that need to be done before a program is stopped  */
   


	/* Mark that we are stopping, not starting. */
	this -> has_been_stopped = XTRUE;

	/* Search for another transfer that has not yet been stopped on the same xconnection. */

	stat = PANEL_GetXConStatus( this->xcon, &xcon_status);
	if(xcon_status>PANEL_XCON_STATUS_ACTIVE)
	{
		//stat = PANEL_AllowRelease(this->xcon);
		stat = PANEL_TransferAllowRelease(this->xcon, this->stop_reason );
	}
	else
	{
		stat = PANEL_TransferStop (this -> xcon,this->stop_mode,this->stop_reason);

	}

		XDEBUG_HIGH_REPORT_2(0u,"after calling panel stop xcon:%d, stat:%d \n",	this -> xcon, stat);
	

	EXIT_ON_ERROR;

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void TransferWaitReleaseState(_in_out_ TRANSFER_SESSION *this)
/*!<
  \Description: Handles entering the wait released state:
				- if this is the last transfer on the xconnection - request release.
  \Parameters:
		this - the transfersession which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferWaitReleaseState")

	XSTATUS stat = X_OK;
	


	if (this->has_been_stopped == XFALSE) {
		XDEBUG_LOW_REPORT_0(0u,"transfer was stopped by E_transfer_INP_ERROR\n");
		this -> has_been_stopped = XTRUE;
	}
	
	
    if (stat==X_OK) {
		stat = PANEL_AllowRelease (this -> xcon);

	
	} 
	XDEBUG_HIGH_REPORT_2(0u,"prog_id:%d, stat:%d \n",
					this -> prog_id, stat);
	return;
}
/*----------------------------------------------------------------------------*/
PRVFUNC void TransferHandleEnded(_in_out_ TRANSFER_SESSION *this)
/*!<
  \Description: Handles a transferwhich has ended:
				- send message to client.
 				- update catalog

  \Parameters:
		this - the transfersession which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferHandleEnded")

	XSTATUS stat = X_OK;
	
	XCATHANDLE trans_cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	PLAYER_SESSION_HANDLE pTransfer_handle;
	XULONG transfer_count =0;
	XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* If this is the last event on the Xconnection... */
	if(stat == X_OK)
		stat = TransferGetProgramHandles (this, &trans_cat_handle, &prog_handle);
		
		if (stat == X_OK) {
			
			if (stat == X_OK) {
			transfer_count = 0;

			stat = XCATALOG_GetPropNumber(trans_cat_handle,prog_handle,E_XCATALOG_PROP_CURRENT_TRANSFER_COUNT,&transfer_count);
			transfer_count = transfer_count-1;
			if(stat == X_OK){
				stat = XCATALOG_SetPropNumber(trans_cat_handle,prog_handle,E_XCATALOG_PROP_CURRENT_TRANSFER_COUNT,transfer_count);
			}
			}
		
			if(stat == XSTATUS_ASYNCHRONOUS)
				stat = X_OK;
		}
	
    if (stat==X_OK)  {

		stat = XCATALOG_GetPropShort(trans_cat_handle,prog_handle,E_XCATALOG_PROP_SOURCE_PROG_HANDLE,&src_prog_handle);
		if((stat == X_OK)&&(src_prog_handle!= XPROGHANDLE_ILLEGAL)){
			stat = CATALOG_GetHandle(&cat_handle);
			transfer_count = 0; 
			if (stat==X_OK) {
				stat = XCATALOG_GetPropNumber(cat_handle,src_prog_handle,E_XCATALOG_PROP_ACTIVE_TRANSFER_SESSION_COUNT,&transfer_count);
				transfer_count = transfer_count-1;
			if (stat==X_OK) {
				stat = XCATALOG_SetPropNumber(cat_handle,src_prog_handle,E_XCATALOG_PROP_ACTIVE_TRANSFER_SESSION_COUNT,transfer_count);
				}
				if(stat == XSTATUS_ASYNCHRONOUS)
					stat = X_OK;
				}
    }
	}


    if (stat==X_OK)  {

			if (stat==X_OK) {
				stat = TransferGetHandle(this,(TRANSFER_HANDLE*)&pTransfer_handle);
			if(stat == X_OK)
				stat = PLAYER_Notify(pTransfer_handle,this->player_unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_NONE,0);
				}
			XDEBUG_HIGH_REPORT_3( 0u,
				"Transfer ended notification prog_id:%d, xcon:%d, reason:%d\n",
				this ->prog_id, this -> xcon, this -> last_xcon_reason);
    }
	
	/* If this is the last session using the Xconnection... */
	
	XDEBUG_HIGH_REPORT_2(0u,"transfer ended prog_id:%d, stat:%d \n",	this -> prog_id, stat);

	/* release the entry - to be reused */
    TransferFree (this);

	/* turn off the LED if needed */
   
	    /* disk can be turned off since transfer has finished. */
		PANEL_PowerDeviceOFF(E_XPVR_DRIVE_USER_PLAY,this -> drive_handle);
		this -> drive_handle = XPVR_DRIVE_HANDLE_ILLEGAL;
		/* free program and catalog handle */
	
	

	return;
}

/*----------------------------------------------------------------------------*\
  Notification handling functions
\*----------------------------------------------------------------------------*/


PRVFUNC XSTATUS TransferSendNotify(	_in_ TRANSFER_SESSION *this,
								_in_ E_PSC_EVENT psc_event)
{

	XDEBUG_DEFINE_FUNC("TransferSendNotify")

	XSTATUS stat = X_OK;
	PSC_EVENT_DATA event_data; /* data related to the notification */

	

	if (stat == X_OK ) {/*dont send notification for mrdvr paly back*/
		event_data.Transfer_data.xcon = this -> xcon;
		event_data.Transfer_data.prog_id = this -> prog_id;
        stat = XTV_Notify (psc_event, &event_data);
	}
	
	return stat;



}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferHandleXconnChanged(_in_ E_PSC_EVENT event,
									   _in_ PSC_EVENT_DATA *pEventData)
/*!<
  \Description: Handles changes to xconnection status:
  \Parameters:
		event - the type of the change.
		pEventData - data of the change
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferHandleXconnChanged")

  	XSTATUS	stat = X_OK;
	E_TRANSFER_INT_STATES internal_transfer_state = E_TRANSFER_INT_ST_NULL;
	int					i = 0;
	TRANSFER_SESSION		*xcon_transfer_session	= XNULL;
	PLAYER_SESSION_HANDLE pTransfer_handle;

	/* Handling xconnection changes takes two forms:
	 * 1. A transfer session response (for each transfer session on the Xconnection)
	 * 2. A destination-specific response
	 *
	 * Per-transfer session response issues the same behavior
	 * for each transfer session on the xconnection.
	 *
	 * A general response to the change in the xconnection also takes
	 * place.  This is a notification to the client (EPG),
	 * with LED update).
	 */

	/* Per-transfer session responses: All objects on the xconnection */

	/* Find all the transfer sessions on the Xconnection. */
	for (i=0; i < TRANSFER_MAX_HANDLES_NUM; i++) {

		/* If the Xconnection matches ... */
		if ((TransferSessions[i].session_id != TRANSFER_SESSION_ID_ILLEGAL) &&
			(TransferSessions[i].xcon == pEventData -> xcon_data.xcon)) {

			xcon_transfer_session = &(TransferSessions[i]);
			stat = TransferGetHandle(&(TransferSessions[i]),(TRANSFER_HANDLE*)&pTransfer_handle);

			switch (event) {

				case E_PSC_EVENT_XCON_TRANSFER_START:
					/* Asynchronous start */
					stat = TransferHandleFSMInput (xcon_transfer_session, E_TRANSFER_INP_RUNNING, XTRUE);
					
					break;

				case E_PSC_EVENT_XCON_TRANSFER_STOPPED:
					/* If stop was not requested set reason to "error" */
					if ((PVR_IsReasonOK (TransferSessions[i].last_xcon_reason) == XTRUE)) {
						TransferSessions[i].last_xcon_reason = E_XREC_ERR_REASON_UNKNOWN;
					}
					/* Assert a precondition: the current state is WAIT_STOP. */
					stat = TransferGetFSMState (&(TransferSessions[i]), &internal_transfer_state);
					XDEBUG_ASSERT ((stat == X_OK) && (internal_transfer_state == E_TRANSFER_INT_ST_WAIT_STOP));
					
					/* Asynchronous final stop */
					stat = PLAYER_Notify(pTransfer_handle,TransferSessions[i].player_unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_STOPPING,RecordToPlayerReason(TransferSessions[i].last_xcon_reason));
					stat = TransferHandleFSMInput (xcon_transfer_session, E_TRANSFER_INP_STOPPED, XTRUE);
					
					break;

				case E_PSC_EVENT_XCON_TRANSFER_DESTROYED:
					/* Asynchronous release */
					stat = TransferHandleFSMInput (xcon_transfer_session, E_TRANSFER_INP_RELEASED, XTRUE);
				
					break;

				case E_PSC_EVENT_XCON_TRANSFER_ERROR:
					/* Asynchronous error handling */
					
					if(stat == X_OK){
					//stat = PLAYER_Notify(pTransfer_handle,TransferSessions[i].player_unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_FATAL,pEventData -> xcon_data.extra);
					//stat = TransferHandleFSMInput (xcon_transfer_session, E_TRANSFER_INP_ERROR, XTRUE);
                	stat = TransferHandleError (xcon_transfer_session, (PLAYER_ERROR_REASON) pEventData -> xcon_data.extra);
					}
					break;

				case E_PSC_EVENT_XCON_TRANSFER_WARNING:
					/* Set warning reason. */
					stat = PLAYER_Notify(pTransfer_handle,TransferSessions[i].player_unique_id,PLAYER_EVENT_NOTIFY_WARNING,pEventData -> xcon_data.extra,0);
					break;			
				case E_PSC_EVENT_XCON_TRANSFER_CREATED:
					//stat = TransferHandleFSMInput (xcon_transfer_session,E_TRANSFER_INP_WAIT_RUN, XTRUE);
               		
					stat = PLAYER_Notify(pTransfer_handle,TransferSessions[i].player_unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_STARTING,0);
				/*send the message to CASM to get the license id, notify the same to  core ... if there is error in license then send the state to stopping*/
				break;
				
				case  E_PSC_EVENT_XCON_TRANSFER_OFFSET_CHANGED:
                stat = TransferHandleOffsetChanged (
					xcon_transfer_session, pEventData -> xcon_data.extra);
				break;

				case  E_PSC_EVENT_XCON_TRANSFER_END_REACHED:
                stat = TransferHandleEndReached (xcon_transfer_session);
				break;
				
				default:
					break;

			} /* switch */
			/* Even if found, continue searching for more transfer session on the Xconnection. */
		}
	}

	/* General XConnection responses: notifications */


	XDEBUG_HIGH_REPORT_4(0u,"xcon: %d, event:%d, extra:%d, stat:%d \n",
			pEventData -> xcon_data.xcon, event, pEventData -> xcon_data.extra, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferHandleError(_in_out_ TRANSFER_SESSION *this, PLAYER_ERROR_REASON reason)
/*!<
  \Description: Handles error on xconnection.
  \Parameters:
  			this - the transfer session.
  			reason - failure reason
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferHandleError")
	XSTATUS stat = X_OK;
	PLAYER_SESSION_HANDLE pTransfer_handle;
	XCATHANDLE cat_handle;
	XPROGHANDLE	prog_handle;
	XULONG transfer_count;
	
	stat = TransferGetHandle(this,(TRANSFER_HANDLE*)&pTransfer_handle);
	if(stat == X_OK)
		stat = TransferGetProgramHandles(this,&cat_handle,&prog_handle);
	
	if (stat == X_OK) {
		transfer_count = 0;
	
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT,&transfer_count);
		transfer_count = transfer_count-1;
		if(stat == X_OK){
		stat = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT,transfer_count);
		}
	}
	if(stat == X_OK){
		stat = PLAYER_Notify(pTransfer_handle,this->player_unique_id,PLAYER_EVENT_STATE_CHANGED,PLAYER_SESSION_STATE_FATAL,(PLAYER_ERROR_REASON)reason);
	}
	
	XDEBUG_HIGH_REPORT_2(0u,"error session: %lu, stat:%d \n",this->session_id, stat);
	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferHandleOffsetChanged(_in_ TRANSFER_SESSION *xcon_transfer_session, _in_ XULONG offset)
/*!<
  \Description: Handles reception of offset changed notification.
				   - send message to client
  \Parameters:
 		xcon - the connection whose offset has changed.
		offset - the new offset reported.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferHandleOffsetChanged")

	XSTATUS stat = X_OK;
	PLAYER_SESSION_HANDLE pTransfer_handle;


	stat = TransferGetHandle(xcon_transfer_session,(TRANSFER_HANDLE*)&pTransfer_handle);
		
	if (stat==X_OK) {
       stat = PLAYER_Notify(pTransfer_handle,xcon_transfer_session->player_unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,offset,0);
    }

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferHandleEndReached(_in_ TRANSFER_SESSION *xcon_transfer_session)
/*!<
  \Description: Handles reception of reached edge notification.
				   - send message to client
  \Parameters:
		dest - the destination associated with the program transfer.
 		xcon - the connection whose edge was reached.
		is_end - whether the end of the file was reached.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferHandleEndReached")

	XSTATUS stat = X_OK;
	PLAYER_SESSION_HANDLE pTransfer_handle;


	stat = TransferGetHandle(xcon_transfer_session,(TRANSFER_HANDLE*)&pTransfer_handle);


	if (stat == X_OK) {

		stat = PLAYER_Notify(pTransfer_handle,xcon_transfer_session->player_unique_id,PLAYER_EVENT_NOTIFY_PROGRESS,PLAYER_POSITION_EOF,0);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
  transfer management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferStartConfigure(_in_ TRANSFER_SESSION *this)
/*!<
  \Description: Initiates transfer of a program .
  \Parameters:
		this - the transfer session which needs to start transfering.
		pbag_handle - transfer parameters (such as speed and starting position).
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferStartConfigure")

	XSTATUS stat = X_OK;
	XCATHANDLE trans_cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XPROGHANDLE src_prog_handle = XPROGHANDLE_ILLEGAL;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XULONG transfer_count =0;

	/* Fetch the handles associated with the session. */
	stat = TransferGetProgramHandles(this, &trans_cat_handle, &prog_handle);

	/* Determine if there is already an Xconnection transfering this program. */


	if (stat==X_OK) {
		/* If transfer requires a new XConnection... */
		
			/* Initiate the program transfer on a new Xconnection. */
			
				/* Obtain the file name containing the program. */
				stat=CATALOG_GetProgramFileName (trans_cat_handle, prog_handle, this -> file_name);
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
				if(stat == X_OK)
      			stat = XCATALOG_GetPropString(trans_cat_handle, prog_handle, E_XCATALOG_PROP_FULL_FILE_PATH, this->full_path_name);
#endif				

				
				
			/* Create the new XConn and start the transfer. */
			if (stat == X_OK) {
				stat = TransferStartTransfer (this);
				
			}

		
	}
	

		/* Free the program and the catalog handle. */
		


		if(stat == X_OK){
			stat = XCATALOG_GetPropNumber(trans_cat_handle,prog_handle,E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT,&transfer_count);
			transfer_count = transfer_count+1;
		
		if(stat == X_OK){
			stat = XCATALOG_SetPropNumber(trans_cat_handle,prog_handle,E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT,transfer_count);
			}
		}
		if(stat == X_OK){
			transfer_count = 0;
			
			stat = XCATALOG_GetPropNumber(trans_cat_handle,prog_handle,E_XCATALOG_PROP_CURRENT_TRANSFER_COUNT,&transfer_count);
			transfer_count = transfer_count+1;
			if(stat == X_OK){
				stat = XCATALOG_SetPropNumber(trans_cat_handle,prog_handle,E_XCATALOG_PROP_CURRENT_TRANSFER_COUNT,transfer_count);
			}
		}

		if (stat==X_OK) {

			stat = XCATALOG_GetPropShort(trans_cat_handle,prog_handle,E_XCATALOG_PROP_SOURCE_PROG_HANDLE,&src_prog_handle);
			if((stat == X_OK)&&(src_prog_handle!= XPROGHANDLE_ILLEGAL)){
				stat = CATALOG_GetHandle(&cat_handle);
				transfer_count = 0;	
				if(stat == X_OK){
					stat = XCATALOG_GetPropNumber(cat_handle,src_prog_handle,E_XCATALOG_PROP_ACTIVE_TRANSFER_SESSION_COUNT,&transfer_count);
					transfer_count = transfer_count+1;
					if(stat == X_OK){
					stat = XCATALOG_SetPropNumber(cat_handle,src_prog_handle,E_XCATALOG_PROP_ACTIVE_TRANSFER_SESSION_COUNT,transfer_count);
					}
				}
			}

		}
	

	if (stat == X_OK) {
		/* Generate a synchronous FSM event to begin the transfer . */
		stat = TransferHandleFSMInput (this, E_TRANSFER_INP_RUN, XFALSE);
		
	}
	return stat;
}



/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferStartTransfer(_in_ TRANSFER_SESSION *this)
/*!<
  \Description: Initiates transfer of a program .
  \Parameters:
		this		- transfer Session for which transfer needs to start.
		pbag_handle - parameters defining the starting conditions.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferStartTransfer")

	XSTATUS stat			= X_OK;
	XCONNID 	connid		= E_XCONNID_UNDEF;

	XLOCATOR 	src;     		/* source locator for the transfer */
	XCDATA		xcdata_src;		/* data for creating the source locator */

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR xloc_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEVMAN_LOGICAL_DEVICE_HANDLE	hLDevice = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;


		/* Prepare the source locator from the file name. */
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
		xcdata_src.data   = this -> full_path_name;
		xcdata_src.length = strlen((char *)(this -> full_path_name));
  		XDEBUG_LOW_REPORT_1(0u,"Start transfer with file name %s", this -> full_path_name);
#else
		xcdata_src.data   = this -> file_name;
		xcdata_src.length = strlen((char *)(this -> file_name));
  		XDEBUG_LOW_REPORT_1(0u,"Start transfer with file name %s", this -> file_name);
#endif
		/* Create the source locator based on the file name. */
		if (stat == X_OK) {
		
			XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_MakeFile. file_name_length:%u, file_name:%s, file_open_type:%u", 
				xcdata_src.length, xcdata_src.data, XFILE_OPEN_MODE_LINEAR_APPEND);

			stat = XMW_LOCATOR_MakeFile (XCDATA_MakeConst(&xcdata_src), XFILE_OPEN_MODE_LINEAR_APPEND, &src);
		
			TYPE2STR_EAPI_XLOCATOR(&src, xloc_str);
			XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeFile. status:%d, xlocator:%s", stat, xloc_str);
		}
	
	
	/* Assign the XCONNID. */
	if (stat == X_OK) {
		 connid = E_XCONNID_TRANSFER;
	}

		if (stat == X_OK) {
			/* TBD - to change to appropriate one while supporting more than one drives */
		
#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK /*This change is required in DVRLite too*/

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
				strncpy((char*)devInfo.deviceSpec.diskInfo.driveLetter,(char*)this -> full_path_name, DRIVE_LETTER_PREFIX_LEN-1);
				devInfo.deviceSpec.diskInfo.driveLetter[DRIVE_LETTER_PREFIX_LEN-1] = '\0';
#endif

					
				if(stat == X_OK)
					stat = PANEL_FindDriveHandle((XUCHAR *)devInfo.deviceSpec.diskInfo.driveLetter, &(this->drive_handle));
				
				 
				if (stat == X_OK)
					stat = PANEL_PowerDeviceON(E_XPVR_DRIVE_USER_PLAY,this->drive_handle);
					
		}
	

	/* Configure and run the transfer. */
	
	if (stat == X_OK) {
	

		if (stat == X_OK)
			stat = PANEL_TransferConfigure (
						connid, &src, &(this -> dest),
						this->byte_position_offset,
						&(this -> xcon));
		
	}

	if (stat == X_OK) {
		stat = PANEL_AllowRun (this -> xcon);
	
	}

	/* Notify CA about the starting transfer. */
	
	return stat;
}





/*----------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------*\
  General functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferGetCatalogHandle(_out_ XCATHANDLE *pCat_handle)
/*!<
  \Description: Allocates a catalog handle to be used by the transfer module functions.
  \Parameters:
		pCat_handle - the catalog handle.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferGetCatalogHandle")

	XSTATUS	stat = X_OK;

	if (stat == X_OK) {
		stat = CATALOG_GetTranscodeHandle(pCat_handle);
	}
	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC	XSTATUS TransferGetProgramHandles(_in_  TRANSFER_SESSION *this,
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
		/* Get the handle to the DB for transfer. */
		stat = TransferGetCatalogHandle (pCat_handle);

		if (stat == X_OK)
			/* Get a handle to the program associated with the session */
	        stat = XCATALOG_FindById (*pCat_handle, pProg_handle, this->prog_id);
	
	}
	else
		stat = TRANSFER_ERR_PARAM_ERROR;

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferGetHandle( _in_ TRANSFER_SESSION * this,
										_out_ TRANSFER_HANDLE *pTransfer_handle)
/*!<
  \Description: Returns the external handle of a transfer session.
  \Parameters:
		this - the session to get handle for.
		ptransfer_handle - the external transfer handle.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferGetHandle")

	XSTATUS	stat = X_OK;

	if (this != XNULL) {
		*pTransfer_handle = (TRANSFER_HANDLE) this;
	} else {
		*pTransfer_handle = TRANSFER_HANDLE_ILLEGAL;
		stat = TRANSFER_ERR_PARAM_ERROR;
	}

	return stat;
		}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferGetFromTransferHandle( _in_ TRANSFER_HANDLE transfer_handle,
									   _out_ TRANSFER_SESSION **pptransfer_session)
/*!<
  \Description: Retrieves a transfer sessiop object from external handle.
  \Parameters:
		transfer_handle 	- the external transfer handle
		pptransfer_session 	- the transfer session
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferGetFromTransferHandle")

  	XSTATUS	stat = X_OK;

	/* Verify input. */
	if ((transfer_handle == TRANSFER_HANDLE_ILLEGAL) || (pptransfer_session == XNULL)) {
		stat = TRANSFER_ERR_NOT_FOUND;
			}

	if (stat == X_OK) {
		/* Obtain a pointer to the session. */
		*pptransfer_session = (TRANSFER_SESSION *) transfer_handle;

		/* Verify and indicate whether the transfer handle & session are valid. */

		/* Do this in two steps:
			1. Check that the input handle was legal.
			2. Check that the resulting session ID is legal.
		*/

		if ((*pptransfer_session) -> session_id == TRANSFER_SESSION_ID_ILLEGAL) {
			stat = TRANSFER_ERR_NOT_FOUND;
		}
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferFindThisBySessionId(_in_  TRANSFER_SESSION_ID session_id,
										_out_ TRANSFER_SESSION **pptransfer_session)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferFindThisBySessionId")

		XSTATUS			stat = X_OK;
	XBOOL is_found = XFALSE;  /* whether object was found */
	int				i = 0;

	/* Search for the transfer object. */
	if (stat == X_OK) {
  		for (i = 0; i < TRANSFER_MAX_HANDLES_NUM; i++) {
			if (TransferSessions[i].session_id == session_id) {
				*pptransfer_session = &(TransferSessions[i]);
				is_found = XTRUE;
				break;
			}
		}
	}

	/* If not found - set return object to null and return error. */
	if ((stat == X_OK) && (is_found == XFALSE)) {
		*pptransfer_session = XNULL;
		stat = TRANSFER_ERR_PARAM_ERROR;
	}

		return stat;
}

/*----------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------*/



/*----------------------------------------------------------------------------*/
PRVFUNC E_TRANSFER_MSG_TYPE getMsgType(XMSG *pMsg) {
/*!<
  \Description: Extracts the message type from a transfer message.
  \Parameters:
		pMsg - the message.
  \Returns:
		the transfer message type from the message.
\*----------------------------------------------------------------------------*/
	return (E_TRANSFER_MSG_TYPE) pMsg->TRANSFER_MSG_TYPE;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgType(XMSG *pMsg, E_TRANSFER_MSG_TYPE type) {
/*!<
  \Description: Sets the message type of a message.
  \Parameters:
		pMsg - the message to be sent.
		type - the message type
  \Returns:
		none.
\*----------------------------------------------------------------------------*/
	pMsg->TRANSFER_MSG_TYPE = type;
}

/*----------------------------------------------------------------------------*/
PRVFUNC TRANSFER_SESSION_ID getMsgSessionId(XMSG *pMsg) {
/*!<
  \Description: Extracts the session Id from a message.
  \Parameters:
		pMsg - the message.
  \Returns:
		the session id.
\*----------------------------------------------------------------------------*/
	return (TRANSFER_SESSION_ID) pMsg->TRANSFER_MSG_SESSION_ID;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgSessionId(XMSG *pMsg, TRANSFER_SESSION_ID session_id) {
/*!<
  \Description: Sets the session Id of a message.
  \Parameters:
		pMsg - the message to be sent.
		session_id - the session id.
  \Returns:
		none.
\*----------------------------------------------------------------------------*/
	pMsg->TRANSFER_MSG_SESSION_ID = session_id;
}

/*----------------------------------------------------------------------------*/
PRVFUNC E_TRANSFER_INPUT getMsgFsmInput(XMSG *pMsg) {
/*!<
  \Description: Extracts the fsm input from a transfer message.
  \Parameters:
		pMsg - the message.
  \Returns:
		the fsm input from the message.
\*----------------------------------------------------------------------------*/
	return (E_TRANSFER_INPUT) pMsg->TRANSFER_MSG_FSM_INPUT;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void setMsgFsmInput(XMSG *pMsg, E_TRANSFER_INPUT fsm_input) {
/*!<
  \Description: Sets the fsm input of a message.
  \Parameters:
		pMsg - the message to be sent
		fsm_input - the transfer fsm input
  \Returns:
\*----------------------------------------------------------------------------*/
	pMsg->TRANSFER_MSG_FSM_INPUT = fsm_input;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferSendMessage(_in_  XMSG *pMsg)
/*!<
  \Description: Sends an internal message to the transfer module.
  \Parameters:
		pMsg - the message to be sent.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferSendMessage")

	XSTATUS	stat = X_OK;

	/* Add general fields used for all the messages of the transfer module. */
	pMsg -> XCLASS = PSC_MSG_CLASS;

	/* send the message */
	if (stat == X_OK) {
		stat = XTV_SendMessage (pMsg);
		if (stat == X_OK) {
			transfer_sent_int_msg++;  /* Count the internal message as sent. */
		}
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferLock(void)
/*!<
  \Description: Locks the transfer module internal data, using the catalog lock.
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferLock")

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = TransferGetCatalogHandle (&cat_handle);
	}
	/* Lock the transfer module. */
	if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"transferLock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferUnlock(void)
/*!<
  \Description: Unlocks the transfer module internal data, using the catalog lock, to avoid dead-locks
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferUnlock")

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = TransferGetCatalogHandle (&cat_handle);
	}
	/* Unlock the module data. */
	if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"transferUnlock");
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}

/*----------------------------------------------------------------------------*\
  FSM Management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferHandleFSMInput(_in_ TRANSFER_SESSION * this,
									 _in_ E_TRANSFER_INPUT fsm_input, _in_ XBOOL is_async)
/*!<
  \Description: Handles input to the FSM of the transfer session.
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
	XDEBUG_DEFINE_FUNC("TransferHandleFSMInput")

	XSTATUS stat = X_OK;
	XMSG msg;     /* message to be sent in case of asynchronous handling */

	if (is_async == XTRUE) {
		/* send message to handle state transitions */
  		setMsgType(&msg, E_TRANSFER_MSG_TYPE_FSM);
		setMsgSessionId(&msg, this -> session_id);
		setMsgFsmInput(&msg, fsm_input);
		stat = TransferSendMessage (&msg);
	} else {
		/* Process the input by the FSM immediately. */
		stat = FSM_Input( this->fsm, (XUSHORT)fsm_input );
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferGetFSMState(_in_ TRANSFER_SESSION * this,
									 _out_ E_TRANSFER_INT_STATES *pInternal_transfer_state)
/*!<
  \Description: Returns internal state of transfer session.
  \Parameters:
		this - the session to query its state.
		pInternal_transfer_state - the current internal state of the session.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferGetFSMState")

	XSTATUS stat = X_OK;
	XUSHORT short_state = 0; /* the internal state of the session as stored by the FSM module */

	/* get state from the FSM */
	if (stat == X_OK) {
		stat = FSM_GetState (this -> fsm, &short_state);
	}
	/* convert to enum variable size */
	if (stat == X_OK) {
		*pInternal_transfer_state = (E_TRANSFER_INT_STATES) short_state;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/


/*----------------------------------------------------------------------------*\
  transferback object Management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferAllocateNew(_in_ XPROGRAM_ID prog_id,
										_out_ TRANSFER_SESSION **ppNew_transfer_session,
										_in_ XLOCATOR 	*pDest,
								_out_ XBOOL *pIs_new)
/*!<
  \Description: Allocates new entry for transfer session and sets initial values.
   If there is already a session with the same program and destination -
   returns the existing transfer object.

  \Parameters:
		prog_id - the program to start transfer.
		pDest - the destination to start transfer on.
		ppNew_transfer_session - the new transfer object.
		pIs_new - whether this is a newly allocated object or an existing one.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferAllocateNew")

	XSTATUS	stat = X_OK;
	XBOOL is_same_dest 	= XFALSE; /* matching destination */
	int i = 0;
	int new_index = -1;  /* pvr_index of the new object */
	int old_index = -1;  /* pvr_index of the old object (if found) */

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	/* Search for an open slot in the transfer session list and for an */
	/* existing transfer session (if any) which matches the new one.   */

	for (i=0; i < TRANSFER_MAX_HANDLES_NUM; i++) {
		if (TransferSessions[i].session_id == TRANSFER_SESSION_ID_ILLEGAL) {
			if (new_index == -1) {
				new_index = i;  /* Save the open slot; continue search for a match. */
			}
		} else { /* Check if the existing transfer session's program Id and
			  	  * destination are the same as the new request.
			  	  */

				if(TransferSessions[i].prog_id == prog_id) {				/* Check if the program ID is the same. */
					is_same_dest = XFALSE;

					/* Check if the destination is the same. */
					TYPE2STR_EAPI_XLOCATOR(&(TransferSessions[i].dest), src_str);
					TYPE2STR_EAPI_XLOCATOR(pDest, dest_str);
					XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

					stat = XMW_LOCATOR_IsSame (&(TransferSessions[i].dest), pDest, &is_same_dest);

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
			stat = TRANSFER_ERR_NOT_FOUND;
		} else {
				/* Allocate a new session source id. */
				transfer_next_session_id++;
				if (transfer_next_session_id == TRANSFER_SESSION_ID_ILLEGAL) {
					transfer_next_session_id++;
			}

				TransferSessions[new_index].session_id = transfer_next_session_id;
				transfer_num_sessions_in_use++;

			*pIs_new = XTRUE;

				/* Set the program ID and the destination. */
			TransferSessions[new_index].prog_id = prog_id;

			TYPE2STR_EAPI_XLOCATOR(pDest, src_str);
			XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

			stat = XMW_LOCATOR_Copy (&(TransferSessions[new_index].dest), pDest);

				

				if (stat == X_OK) {
					stat = TransferInitializeEntry ( &TransferSessions[new_index] );
	}

		if (stat != X_OK) {
					TransferFree( &TransferSessions[new_index] );
				}
		}
		} else { /* There was a match - return its pvr_index. */
			*pIs_new  = XFALSE;
			new_index = old_index;
	}

		/* Return the session object address. */
	if (stat == X_OK) {
		*ppNew_transfer_session = &(TransferSessions[new_index]);
	}
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferInitializeEntry( _in_ TRANSFER_SESSION *this)
/*!<
  \Description: Initializes data for a new transfer object.
  \Parameters:
		this - the object to initialize data for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferInitializeEntry")

	XCHAR name_str[20] = "";

	/* set default connection */
		this -> xcon = XCONNECTION_INVALID;

	/* set to default values */
	
	

		this -> has_been_stopped				= XFALSE;

		this -> last_xcon_reason = E_XREC_ERR_REASON_OK;
		this->stop_mode = PLAYER_STOP_MODE_DEFAULT;
		this->stop_reason = 0; 

		strncpy ((char *)this -> file_name, "", PSC_MAX_FILE_NAME);
    strncpy ((char *)this -> full_path_name, "", XFILE_FULL_PATH_NAME_MAX_LEN);
		sprintf ((char *)name_str, "transfer:%lu", this -> prog_id);
		

		FSM_SetName (this -> fsm, name_str);

	return X_OK;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS TransferFree(_in_ TRANSFER_SESSION * this)
/*!<
  \Description: Releases an  entry of transfer session.
  \Parameters:
		this - the entry to free.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("TransferFree")

	/* Protect against duplicate counting. */
	if (this->session_id != TRANSFER_SESSION_ID_ILLEGAL) {
		transfer_num_sessions_in_use--;
	}

		this -> session_id = TRANSFER_SESSION_ID_ILLEGAL;
		this -> prog_id = XPROGRAM_ID_ILLEGAL;

	return X_OK;
}


PRVFUNC STATUS TransferConvertXstatusToPstatus(XSTATUS Xstat)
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
		case TRANSFER_ERR_ALREADY_RUNNING:
						 Pstat = PLAYER_ERROR_ENTRY_EXISTS_ALREADY;
						 break;	
		case XSTATUS_PVR_NOT_ENABLED:
						 Pstat = PLAYER_ERROR_NOT_INITIALIZED;
						 break;	
		case XINFO_WARN_NO_MATCH:
		case TRANSFER_ERR_NOT_FOUND:
						 Pstat = PLAYER_ERROR_PROG_NOT_FOUND;
						 break;	
		case TRANSFER_ERR_PARAM_ERROR:
		case TRANSFER_ERR_INCORRECT_STATE:
						 Pstat = PLAYER_ERROR_BADPARAM;
						break;
		/*				 
		case TRANSCODE_ERR_XTV_NOT_ENTITLED:
						 Pstat = PLAYER_ERROR_XTV_NOT_ENTITLED;
						 break;
		case TRANSCODE_ERR_SRC_NOT_RECORDED:
						 Pstat = PLUGIN_TRANSCD_ERROR_SRC_NOT_RECORDED;
						 break;
		*/
		default:
			             Pstat = PLAYER_ERROR_UNKNOWN;
	}
	return Pstat;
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
		case E_XREC_ERR_REASON_NO_DISK:
									pReason = PLAYER_ERROR_REASON_NO_DISK_SPACE;
									break;	
		case E_XREC_ERR_REASON_FILE_ERROR:
									pReason = PLAYER_ERROR_REASON_FILE_FAILED;
									break;
		case E_XREC_ERR_REALIZE_FAIL:
									pReason = PLAYER_ERROR_REASON_DEVICES_UNAVAILABLE;
									break;
		case E_XREC_ERR_REASON_UNKNOWN:
									pReason = PLAYER_ERROR_REASON_UNKNOWN;
									break;	
		case E_XREC_ERR_REASON_OK:
									pReason = PLAYER_ERROR_REASON_OK;
									break;
		default:
								    pReason = PLAYER_ERROR_REASON_UNKNOWN;
	}
	return pReason;
		
}

PUBFUNC XSTATUS Transfer_FindByXconn(_in_  XCONNECTION xconn,								 
								   _out_ TRANSFER_HANDLE * transfer_handle)
{
	XDEBUG_DEFINE_FUNC("Transfer_FindByXconn")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XBOOL is_found = XFALSE;    /* whether entry was found */
	int	i = 0;


	/* lock the play module data */
	if (stat == X_OK) {
        lock_stat = TransferLock();
		stat = lock_stat;
	}

		/* Search for the program id. */
	if (stat == X_OK) {
  		for (i=0; i<TRANSFER_MAX_HANDLES_NUM; i++) {
			if (TransferSessions[i].xcon == xconn) 
			 {
					stat = TransferGetHandle (&(TransferSessions[i]), transfer_handle);
					is_found = XTRUE;
					break;
			} 
		} /*for*/
	} /*if stat == X_OK */

	/* If not found return illegal handle + error. */
	if ((stat == X_OK) && (is_found == XFALSE)) {
		*transfer_handle = TRANSFER_HANDLE_ILLEGAL;
		stat = TRANSFER_ERR_NOT_FOUND;
	}

	/* Unlock the play module data. */
	if (lock_stat == X_OK) {
        lock_stat = TransferUnlock ();
	}
	XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);
	return stat;
}

PUBFUNC XSTATUS TRANSFER_GetLicense(_in_  XCONNECTION xcon,
									_out_ XCONN_EXT_INFO *xconn_ext_info)
{
	XDEBUG_DEFINE_FUNC("TRANSFER_GetLicense")
	XSTATUS stat = X_OK;
	TRANSFER_HANDLE   transfer_handle;
	XDATA		ldata;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	TRANSFER_SESSION *this = XNULL;
	XUCHAR		license[TRANSCODED_CONTENT_LICENSE_SIZE];
	XUCHAR		sub_license[MAX_DRM_SUB_LICENSE_LEN];
	XULONG		expiration_time;
	
	stat = Transfer_FindByXconn(xcon,&transfer_handle);
	
	if(stat == X_OK)
    {       
	    stat = TransferGetFromTransferHandle(transfer_handle,&this);
		if(stat == X_OK)
        {
		    stat = TransferGetProgramHandles(this,&cat_handle,&prog_handle);
			if(stat == X_OK)
            {
    			if((xconn_ext_info->INFO.drm_info.drm_license_blob)!=NULL)
                {
    				ldata.data = license;
    				ldata.length = TRANSCODED_CONTENT_LICENSE_SIZE;
    				stat = XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_LICENSE_BLOB,&ldata);
    				if(stat == X_OK)
                    {
    				    memcpy(xconn_ext_info->INFO.drm_info.drm_license_blob,ldata.data,ldata.length);
    				    xconn_ext_info->INFO.drm_info.drm_license_blob_length =(XULONG)ldata.length;
    				}
    			}
    			else
    				stat = XSTATUS_NULL_POINTER;
			}
			if(stat == X_OK)
            {   
				if((xconn_ext_info->INFO.drm_info.drm_sublicense_index)!=NULL)
                {
					ldata.data = sub_license;
					ldata.length = MAX_DRM_SUB_LICENSE_LEN;
					stat = XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&ldata);
					if(stat == X_OK)
                    {           
						memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,ldata.data,ldata.length);
						xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)ldata.length;
					}
				}
				else 
						stat = XSTATUS_NULL_POINTER;
            }
			if(stat == X_OK)
            {
			    stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_EXPIRATION_TIME,&expiration_time);
                xconn_ext_info->INFO.drm_info.expiration_time = expiration_time;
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


PUBFUNC XSTATUS TRANSFER_SetLicense(_in_  XCONNECTION xcon,
									_out_ XCONN_EXT_INFO *xconn_ext_info)
{
	XDEBUG_DEFINE_FUNC("TRANSFER_SetLicense")
	XSTATUS stat = X_OK;
	TRANSFER_HANDLE   transfer_handle;
	XCDATA		ldata;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	TRANSFER_SESSION *this = XNULL;
	XULONG		expiration_time;
	
	stat = Transfer_FindByXconn(xcon,&transfer_handle);
	
	if(stat == X_OK){		
			stat = TransferGetFromTransferHandle(transfer_handle,&this);
				if(stat == X_OK){
					stat = TransferGetProgramHandles(this,&cat_handle,&prog_handle);
					if(stat == X_OK){
						if((xconn_ext_info->INFO.drm_info.drm_license_blob)!=NULL){
							ldata.length = (XUSHORT) xconn_ext_info->INFO.drm_info.drm_license_blob_length;
							ldata.data = xconn_ext_info->INFO.drm_info.drm_license_blob;						
							stat = XCATALOG_SetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_LICENSE_BLOB,&ldata);
						}
						else 
							stat = XSTATUS_NULL_POINTER;
					}
					if(stat == X_OK){	
						if((xconn_ext_info->INFO.drm_info.drm_sublicense_index)!=NULL){
							ldata.data = xconn_ext_info->INFO.drm_info.drm_sublicense_index;
							ldata.length = (XUSHORT)xconn_ext_info->INFO.drm_info.drm_sublicense_index_length;
							stat = XCATALOG_SetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&ldata);
						}
						else 
							stat = XSTATUS_NULL_POINTER;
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
	XDEBUG_HIGH_REPORT_1(0u,"return stat. stat:%d",stat);	
	return stat;
}


