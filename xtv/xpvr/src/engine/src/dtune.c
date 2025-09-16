/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
 	This module is responsible for management of the PSC actions done for
	a DTune viewing.
	Revision for DualTV and HomeNetwork.

  ===========================================================================
  \File       : dtune.c
  \Created    : Mar 6, 2007 15:48:35
  \Author     : L.Rosin
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  $History: $
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "pvr_common.h"

/* project include files */
#include "pbag.h"
#include "fsm.h"
#include "rcm.h"
#include "pvr.h"
#include "dtune.h"
#include "live.h" /* for psc_rcm.h */
#include "psc_rcm.h"
#include "type2str.h"
#include "pvr_type2str.h"
#include "dtuneinfo_pbag.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("DTUNE", PVR)

/*==== tmp!!! ====*/
/* reason ??? */
#define PANEL_CONFIG_ERROR	-1
#define PARAM_ERROR			-2
#define GENERAL_ERROR		-3

/*=============== end of tmp!!! ==============*/

#define IS_THIS_BIT(value,mask) ( ( ( value & mask ) != 0 ) ? XTRUE : XFALSE )
#define DTUNE_INPUT_PREFIX_LEN (sizeof("E_DTUNE_INPUT_")-1)
#define DTUNE_STATE_PREFIX_LEN (sizeof("E_DTUNE_STATE_")-1)


#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

#ifdef XTVSER_FEATURE_DTUNE
/* Possible DTune FSM inputs */
typedef enum DTUNE_INPUT_ {
    E_DTUNE_INPUT_NONE = 0,
	/* Initial input to start running the FSM */
	E_DTUNE_INPUT_NEW_REQUEST,
	E_DTUNE_INPUT_STARTED,
	E_DTUNE_INPUT_WAIT_RCM_RETRY,
	E_DTUNE_INPUT_RCM_RETRY,
	E_DTUNE_INPUT_RESOURCES_ALLOCATED,
	E_DTUNE_INPUT_WAIT_RUNNING,
	/*E_DTUNE_INPUT_DEGRADED,*/
	E_DTUNE_INPUT_RUNNING,
	E_DTUNE_INPUT_STOP_REQUEST,
  E_DTUNE_INPUT_FORCE_STOP_REQUEST,
	E_DTUNE_INPUT_STOPPED,
	E_DTUNE_INPUT_SNATCH,
	E_DTUNE_INPUT_DESTROY,
	E_DTUNE_INPUT_FREE,
	
	E_DTUNE_INPUT_LAST
/*	E_DTUNE_INPUT_MAX = 0xff ONLY !!! */
} DTUNE_INPUT;

/* Possible DTune FSM states (internal) */
#define DTUNE_STATE_PREFIX_LEN (sizeof("E_DTUNE_STATE_")-1)
typedef enum DTUNE_STATE_
{
	E_DTUNE_STATE_NONE = 0,
	/* PSt. Create FSM, job and go ... */
	E_DTUNE_STATE_START,
	/* PSt. Acquire Resources and go ... */
	E_DTUNE_STATE_ALLOCATE_RESOURCES,
	/* wait RCM retry, tuner defer */
	E_DTUNE_STATE_WAIT_RCM_RETRY,
	/* PSt. Panel_DTineConfigure and go ... */
	E_DTUNE_STATE_CONFIGURE,
    /* Wait Panel running (include pending) */
	E_DTUNE_STATE_WAIT_RUNNING,
    /* Currently DTUNE degraded (after panel warning or error) */
	/*E_DTUNE_STATE_DEGRADED,*/
    /* Currently DTUNE run */
	E_DTUNE_STATE_RUNNING,
    /* wait for DTUNE stopped event */
	E_DTUNE_STATE_WAIT_STOP,
    /* DTUNE stopped state */
	E_DTUNE_STATE_STOPPED,
    /* DTUNE job destroy */
	E_DTUNE_STATE_DESTROY,

	E_DTUNE_STATE_LAST
} DTUNE_STATE;

typedef enum AWAIT_REQUESTS_
{
	F_AWAIT_REQUEST_NONE,
	F_AWAIT_REQUEST_FORCE_STOP = 1,
	F_AWAIT_REQUEST_SNATCH = 2,
	F_AWAIT_REQUEST_LAST = 4
} AWAIT_REQUESTS;

/* structure stored per DTUNE */
typedef struct DTUNE_STORE_
{
	XULONG				request_id;	/* id of the current DTUNE request */

	/* request data */
	XLOCATOR			src;
	
	E_JOB_PRIORITY	priority;

	/* internal data */
	DTUNE_HANDLE		hDTune;

	XCONNID				xconn_id;
	XCONNECTION			xconn;		/* connection on which the DTune store */

	PSC_RCM_JOB_HANDLE	job_handle;

	/* XSTATUS_OK if ok, other if request error or abort, internal */
	XSTATUS				last_status;
	/* return this status from DTUNE_Start ... */
	XSTATUS				return_status;
	
	/* ========= Auxiliary variables ========= */
	AWAIT_REQUESTS		await_requests;
	/* for client notification */
	XULONG				reason;
	XBOOL				xconn_mistake;
	/* ======================================= */

	/* state machine data */
	XHANDLE				fsm;	/* handle of finite state machine */
} DTUNE_STORE;

/* illegal DTune request identifier */
#define DTUNE_REQUEST_ID_ILLEGAL			(0xffffffff)
#define GET_DTUNE_UID_FROM_REQUEST_ID(ID)	((unsigned char)(ID))
#define MAKE_DTUNE_HANDLE(ID,INDEX)			(((GET_DTUNE_UID_FROM_REQUEST_ID(ID))<<8)|((unsigned char)INDEX))
#define GET_UID_FROM_DTUNE_HANDLE(h)		((unsigned char)(h>>8))
#define GET_INDEX_FROM_DTUNE_HANDLE(h)		((unsigned char)(h))

/*---------------------------------------------------------
DTUNE internal XMSG structure
------------+----------------------------------------------
			| c[0] c[1]	c[2] c[3]	c[4] c[5]	c[6] c[7]
			| s[0]		s[1]		s[2]		s[3]
			| l[0]					l[1]
------------+----------------------------------------------
occupied	| ****		**** ****   **** ****	**** ****
			| input		DTuneHandle	[ ==== reason ===== ]
------------+----------------------------------------------
free		|      ****
------------+--------------------------------------------*/
#define DTUNE_MSG_TYPE(pMsg)		((pMsg)->type)
#define DTUNE_MSG_INPUT(pMsg)		((pMsg)->info.c[0])
#define DTUNE_MSG_HANDLE(pMsg)		((pMsg)->info.s[1])
#define DTUNE_MSG_REASON(pMsg)		((pMsg)->info.l[1])

#define ASYNCHRONOUS	XTRUE
#define SYNCHRONOUS		XFALSE
/* DTune internal messages types */
typedef enum DTUNE_INTERNAL_MSG_TYPE_
{
	E_DTUNE_INTERNAL_MSG_TYPE_INPUT = E_PSC_NOTIFY_INTERNAL_DTUNE_MODULE_RANGE_START,
	/* Payload: hDTune, reason */

	/* max 10 !!! see E_PSC_NOTIFY_INTERNAL_DTUNE_MODULE_RANGE_END */
	E_DTUNE_INTERNAL_MSG_TYPE_LAST
} DTUNE_INTERNAL_MSG_TYPE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* local ( static ) */

/*****************************************************************************\
	\State transition functions  prototypes
		for DTuneEntries
\*****************************************************************************/
PRVFUNC void DTune_ActionStartState(_in_out_ DTUNE_STORE *pThis);
PRVFUNC void DTune_ActionAllocateResourcesState(_in_out_ DTUNE_STORE *pThis);
PRVFUNC void DTune_ActionWaitRcmRetryState(_in_out_ DTUNE_STORE *pThis);
PRVFUNC void DTune_ActionConfigureState(_in_out_ DTUNE_STORE *pThis);
PRVFUNC void DTune_ActionWaitRunningState(_in_out_ DTUNE_STORE *pThis);
PRVFUNC void DTune_ActionRunningState(_in_out_ DTUNE_STORE *pThis);
/*PRVFUNC void DTune_ActionDegradedState(_in_out_ DTUNE_STORE *pThis);*/
PRVFUNC void DTune_ActionWaitStopState(_in_out_ DTUNE_STORE *pThis);
PRVFUNC void DTune_ActionStoppedState(_in_out_ DTUNE_STORE *pThis);
PRVFUNC void DTune_ActionDestroyState(_in_out_ DTUNE_STORE *pThis);
PRVFUNC void DTune_ActionNoneState(_in_out_ DTUNE_STORE *pThis);
/* special states */
PRVFUNC void DTune_ActionStopRequestCheck(_in_out_ DTUNE_STORE *pThis);
PRVFUNC void DTune_ActionGeneralTrap(_in_out_ DTUNE_STORE *pThis);
/* FSM Callback */
PRVFUNC void DTune_ActionFsmCallback(void *data, FSM_ENTRY *entry);
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* local ( static ) */

/* Stores the currently playing DTune requestes */
static DTUNE_STORE DTuneStore[DTUNE_MAX_NUM_OF_HANDLES];

static 	XLOCATOR	NullLocator;

static	XULONG		SendedInternalMsg, ReceivedInternalMsg, DeliveredInternalMsg;

static FSM_ENTRY DTuneEntries[] =
{
	/* FSM_ALL_STATES section start */
	E(  FSM_ALL_STATES,								/* state */
		E_DTUNE_INPUT_STOP_REQUEST,					/* input */
		E_DTUNE_STATE_STOPPED,						/* new state */
		(FSM_ACTION)DTune_ActionGeneralTrap ),		/* action */
    
	E(  FSM_ALL_STATES,								/* state */
		E_DTUNE_INPUT_FORCE_STOP_REQUEST,			/* input */
		E_DTUNE_STATE_STOPPED,						/* new state */
		(FSM_ACTION)DTune_ActionGeneralTrap ),		/* action */
    
	/* stop ( regular and force) section start */
	E(  E_DTUNE_STATE_RUNNING,						/* state */
		E_DTUNE_INPUT_STOP_REQUEST,					/* input */
		E_DTUNE_STATE_WAIT_STOP,					/* new state */
		(FSM_ACTION)DTune_ActionWaitStopState ),	/* action */

	E(  E_DTUNE_STATE_RUNNING,						/* state */
		E_DTUNE_INPUT_FORCE_STOP_REQUEST,			/* input */
		E_DTUNE_STATE_WAIT_STOP,					/* new state */
		(FSM_ACTION)DTune_ActionWaitStopState ),	/* action */

	E(  E_DTUNE_STATE_WAIT_RCM_RETRY,				/* state */
		E_DTUNE_INPUT_STOP_REQUEST,					/* input */
		E_DTUNE_STATE_DESTROY,						/* new state */
		(FSM_ACTION)DTune_ActionDestroyState ),		/* action */

	E(  E_DTUNE_STATE_WAIT_RCM_RETRY,				/* state */
		E_DTUNE_INPUT_FORCE_STOP_REQUEST,			/* input */
		E_DTUNE_STATE_DESTROY,						/* new state */
		(FSM_ACTION)DTune_ActionDestroyState ),		/* action */

	E(  E_DTUNE_STATE_CONFIGURE,					/* state */
		E_DTUNE_INPUT_STOP_REQUEST,            		/* input */
		E_DTUNE_STATE_WAIT_STOP,					/* new state */
		(FSM_ACTION)DTune_ActionWaitStopState ),	/* action */

	E(  E_DTUNE_STATE_CONFIGURE,					/* state */
		E_DTUNE_INPUT_FORCE_STOP_REQUEST,      		/* input */
		E_DTUNE_STATE_WAIT_STOP,					/* new state */
		(FSM_ACTION)DTune_ActionWaitStopState ),	/* action */

/*	E(  E_DTUNE_STATE_DEGRADED,						
		E_DTUNE_INPUT_STOP_REQUEST,            		
		E_DTUNE_STATE_WAIT_STOP,					
		(FSM_ACTION)DTune_ActionWaitStopState ),*/	

	/* General trap */
	E(  E_DTUNE_STATE_START,						/* state */
		E_DTUNE_INPUT_STOP_REQUEST,         		/* input */
		E_DTUNE_STATE_START	,						/* new state */
		(FSM_ACTION)DTune_ActionStopRequestCheck ),	/* action */

	E(  E_DTUNE_STATE_START,						/* state */
		E_DTUNE_INPUT_FORCE_STOP_REQUEST,      		/* input */
		E_DTUNE_STATE_DESTROY,						/* new state */
		(FSM_ACTION)DTune_ActionDestroyState ),		/* action */

	E(  E_DTUNE_STATE_ALLOCATE_RESOURCES,			/* state */
		E_DTUNE_INPUT_STOP_REQUEST,            		/* input */
		E_DTUNE_STATE_ALLOCATE_RESOURCES,			/* new state */
		(FSM_ACTION)DTune_ActionStopRequestCheck ),	/* action */

	E(  E_DTUNE_STATE_ALLOCATE_RESOURCES,			/* state */
		E_DTUNE_INPUT_FORCE_STOP_REQUEST,      		/* input */
		E_DTUNE_STATE_STOPPED,						/* new state */
		(FSM_ACTION)DTune_ActionStoppedState ),		/* action */

	E(  E_DTUNE_STATE_WAIT_RUNNING,					/* state */
		E_DTUNE_INPUT_STOP_REQUEST,					/* input */
		E_DTUNE_STATE_WAIT_RUNNING,					/* new state */
		(FSM_ACTION)DTune_ActionStopRequestCheck ),	/* action */

	E(  E_DTUNE_STATE_WAIT_RUNNING,					/* state */
		E_DTUNE_INPUT_FORCE_STOP_REQUEST,      		/* input */
		E_DTUNE_STATE_WAIT_STOP	,					/* new state */
		(FSM_ACTION)DTune_ActionWaitStopState ),	/* action */

	E(  E_DTUNE_STATE_WAIT_STOP,					/* state */
		E_DTUNE_INPUT_STOP_REQUEST,            		/* input */
		E_DTUNE_STATE_WAIT_STOP	,					/* new state */
		(FSM_ACTION)DTune_ActionStopRequestCheck ),	/* action */

	E(  E_DTUNE_STATE_WAIT_STOP,					/* state */
		E_DTUNE_INPUT_FORCE_STOP_REQUEST,      		/* input */
		E_DTUNE_STATE_STOPPED	,					/* new state */
		(FSM_ACTION)DTune_ActionStoppedState ),		/* action */

	E(  E_DTUNE_STATE_STOPPED,						/* state */
		E_DTUNE_INPUT_STOP_REQUEST,            		/* input */
		E_DTUNE_STATE_STOPPED	,					/* new state */
		(FSM_ACTION)DTune_ActionStopRequestCheck ),	/* action */

	E(  E_DTUNE_STATE_STOPPED,						/* state */
		E_DTUNE_INPUT_FORCE_STOP_REQUEST,      		/* input */
		E_DTUNE_STATE_DESTROY	,					/* new state */
		(FSM_ACTION)DTune_ActionDestroyState ),		/* action */

	E(  E_DTUNE_STATE_DESTROY,						/* state */
		E_DTUNE_INPUT_STOP_REQUEST,            		/* input */
		E_DTUNE_STATE_DESTROY	,					/* new state */
		(FSM_ACTION)DTune_ActionStopRequestCheck ),	/* action */
	/* stop ( regular and force) section end */

	E(  E_DTUNE_STATE_WAIT_RUNNING,							/* state */
		E_DTUNE_INPUT_SNATCH,								/* input */
		E_DTUNE_STATE_WAIT_STOP,							/* new state */
		(FSM_ACTION)DTune_ActionWaitStopState ),			/* action */

	E(  E_DTUNE_STATE_NONE,									/* state */
		E_DTUNE_INPUT_NEW_REQUEST,							/* input */
		E_DTUNE_STATE_START,								/* new state */
		(FSM_ACTION)DTune_ActionStartState ),				/* action */

	E(  E_DTUNE_STATE_START,								/* state */
		E_DTUNE_INPUT_STARTED,               				/* input */
		E_DTUNE_STATE_ALLOCATE_RESOURCES,					/* new state */
		(FSM_ACTION)DTune_ActionAllocateResourcesState ),	/* action */

	E(  E_DTUNE_STATE_ALLOCATE_RESOURCES,    				/* state */
		E_DTUNE_INPUT_WAIT_RCM_RETRY,					 	/* input */
		E_DTUNE_STATE_WAIT_RCM_RETRY,						/* new state */
		(FSM_ACTION)DTune_ActionWaitRcmRetryState ),		/* action */
		
	E(  E_DTUNE_STATE_ALLOCATE_RESOURCES,					/* state */
		E_DTUNE_INPUT_RESOURCES_ALLOCATED,				 	/* input */
		E_DTUNE_STATE_CONFIGURE,							/* new state */
		(FSM_ACTION)DTune_ActionConfigureState ),			/* action */
		
	E(  E_DTUNE_STATE_WAIT_RCM_RETRY,						/* state */
		E_DTUNE_INPUT_RCM_RETRY,			           		/* input */
		E_DTUNE_STATE_ALLOCATE_RESOURCES,					/* new state */
		(FSM_ACTION)DTune_ActionAllocateResourcesState ),	/* action */

	E(  E_DTUNE_STATE_CONFIGURE,							/* state */
		E_DTUNE_INPUT_WAIT_RUNNING,							/* input */
		E_DTUNE_STATE_WAIT_RUNNING,							/* new state */
		(FSM_ACTION)DTune_ActionWaitRunningState ),			/* action */

	E(  E_DTUNE_STATE_WAIT_RUNNING,							/* state */
		E_DTUNE_INPUT_RUNNING,								/* input */
		E_DTUNE_STATE_RUNNING,								/* new state */
		(FSM_ACTION)DTune_ActionRunningState ),				/* action */

/*	E(  E_DTUNE_STATE_DEGRADED,								
		E_DTUNE_INPUT_RUNNING,								
		E_DTUNE_STATE_RUNNING,								
		(FSM_ACTION)DTune_ActionRunningState ),				

	E(  E_DTUNE_STATE_WAIT_RUNNING,						
		E_DTUNE_INPUT_DEGRADED,								
		E_DTUNE_STATE_DEGRADED,								
		(FSM_ACTION)DTune_ActionDegradedState ),				

	E(  E_DTUNE_STATE_RUNNING,								
		E_DTUNE_INPUT_DEGRADED,								
		E_DTUNE_STATE_DEGRADED,								
		(FSM_ACTION)DTune_ActionDegradedState ),				*/

	E(  E_DTUNE_STATE_WAIT_STOP,							/* state */
		E_DTUNE_INPUT_STOPPED,								/* input */
		E_DTUNE_STATE_STOPPED,								/* new state */
		(FSM_ACTION)DTune_ActionStoppedState ),				/* action */

	E(  E_DTUNE_STATE_STOPPED,								/* state */
		E_DTUNE_INPUT_SNATCH,								/* input */
		E_DTUNE_STATE_WAIT_RCM_RETRY,						/* new state */
		(FSM_ACTION)DTune_ActionWaitRcmRetryState ),		/* action */

	E(  E_DTUNE_STATE_STOPPED,								/* state */
		E_DTUNE_INPUT_DESTROY,								/* input */
		E_DTUNE_STATE_DESTROY,								/* new state */
		(FSM_ACTION)DTune_ActionDestroyState ),				/* action */

	E(  E_DTUNE_STATE_DESTROY,								/* state */
		E_DTUNE_INPUT_FREE,									/* input */
		E_DTUNE_STATE_NONE,									/* new state */
		(FSM_ACTION)DTune_ActionNoneState ),				/* action */
};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* local ( static ) */
/* Useful functions. */
PRVFUNC XSTATUS DTuneGetCatalogHandle(_out_ XCATHANDLE *pCat_handle);
PRVFUNC XSTATUS DTuneLock(void);
PRVFUNC XSTATUS DTuneUnlock(void);

PRVFUNC XSTATUS DTuneFreeAllFSM(void);
PRVFUNC XSTATUS DTuneAllocStore( _out_ DTUNE_STORE **ppDTunee_store );
PRVFUNC XSTATUS DTuneCleanStore( _in_ DTUNE_STORE *pDTune_store );
PRVFUNC XSTATUS DTuneFreeStore( _in_ DTUNE_STORE *pDTune_store );
PRVFUNC XSTATUS DTuneVerifyRequest(	_in_ XLOCATOR *pSrc);
PRVFUNC XSTATUS DTuneHandle( _in_ DTUNE_STORE *pDTune_store,
							_out_ DTUNE_HANDLE *pDTune_handle );
PRVFUNC XSTATUS DTuneFindStore(	_in_ DTUNE_HANDLE hDTune,
							_out_ DTUNE_STORE **ppDTunee_store );
PRVFUNC XSTATUS DTuneJob2Store(	_in_ PSC_RCM_JOB_HANDLE job_handle,
							_out_ DTUNE_STORE **ppDTunee_store );
#ifdef PSC_DEBUG_ON
PRVFUNC char *DTuneState2Str(_in_ DTUNE_STATE state);
PRVFUNC char *DTuneInput2Str(_in_ DTUNE_INPUT input);
#endif /* PSC_DEBUG_ON */
PRVFUNC XSTATUS DTuneNotifyClient(_in_ XUSHORT msg_event, _in_ DTUNE_STORE *pDTune_store);
PRVFUNC XSTATUS DTuneGetUniqueID( _out_ XULONG *pID );
PRVFUNC XSTATUS DTuneNumAllocatedStores( _out_ XULONG *pNum );
#if 0
PRVFUNC XSTATUS DTuneLocatorIsSame(	_in_ const XLOCATOR	*pFirst_locator,
									_in_ const XLOCATOR	*pSecond_locator,
									_out_ XBOOL			*pIs_same );
#endif
PRVFUNC XSTATUS DTuneSendFSMInput(	DTUNE_HANDLE	hDTune,
									DTUNE_INPUT		fsm_input,
									XBOOL			is_async );
PRVFUNC XSTATUS DTuneGetFatalError(void);
PRVFUNC XSTATUS DtuneGetXPVRDtuneStatus( _in_ DTUNE_HANDLE dtune_handle,
					_out_ XPVR_DTUNE_STATUS *pDtune_status );
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_Init( void )
{
	XDEBUG_DEFINE_FUNC("DTUNE_Init")
	XSTATUS		stat = X_OK;
  	FSM_INIT	init; /* FSM initialization structure */
  	XUSHORT		num = 0;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEBUG_LOW_REPORT_0(0u,": Start");

	/* don`t lock the DTUNE module data in this function! */

	stat = DTuneGetFatalError();
	if( X_OK != stat )
		return stat;

	/* initialize fields to null values */
	XDEBUG_EXTBEFORE_0(0u, "XMW_LOCATOR_MakeNull");

	XMW_LOCATOR_MakeNull( &NullLocator );

	TYPE2STR_EAPI_XLOCATOR(&NullLocator , src_str);
	XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_MakeNull. xlocator:%s", src_str);

	SendedInternalMsg = ReceivedInternalMsg = DeliveredInternalMsg = 0;

  	memset( DTuneStore, 0, sizeof(DTUNE_STORE) * DTUNE_MAX_NUM_OF_HANDLES );

	for( num = 0; num < DTUNE_MAX_NUM_OF_HANDLES; num++ )
	{
  		/* create an associated finite state machine per item */
  		memset( &init, 0, sizeof(FSM_INIT) );

  		init.num_entries  = XELEMENTS(DTuneEntries);
  		init.entries      = DTuneEntries;
  		init.data		  = (void *)(&(DTuneStore[ num ]));

		/* name for TRACE. max 19 chars! see init.name declaration */
		sprintf( (char *)init.name, "DTune(%3d)0x%08lX", num, (XULONG)init.data);

		/* FSM callback. TRACE (if it is necessary) and check errors */
		init.callback = DTune_ActionFsmCallback;

  		DTuneStore[ num ].fsm = FSM_Init( &init );
		/* set all indicates that entry is not in use and free store */
		DTuneFreeStore( &DTuneStore[ num ] );
		DTuneStore[ num ].last_status = X_OK;
		DTuneStore[ num ].return_status = X_OK;
  	}

	DTUNE_DebugDisplay();

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_Term( void )
{
	XDEBUG_DEFINE_FUNC("DTUNE_Term")
	XSTATUS	stat = X_OK;
	XULONG	num_stores = 0;
	XULONG	ticks = 0;
	XUSHORT	num = 0;

	XDEBUG_LOW_REPORT_0(0u,": Start");
	stat = DTuneGetFatalError();

	/* don`t lock the DTUNE module data in this function! */

	ticks = X_NDS_OS_Time_Tick_Per_Sec();
	ticks = ( ( ticks >> 3 ) > 0 ) ? ( ticks >> 3 ) : 1;  /* ticksPerSec divide on 8 */
	DTuneNumAllocatedStores( &num_stores );
	while( num_stores )
	{
		DTuneFreeAllFSM();

		/* Pause for clearing all resources. */
		X_NDS_OS_Time_Delay( ticks );
		DTuneNumAllocatedStores( &num_stores );
	}

	for( num = 0; num < DTUNE_MAX_NUM_OF_HANDLES; num++ )
	{
		if( 0 == DTuneStore[ num ].fsm )
			continue;
		FSM_Term( DTuneStore[ num ].fsm );
		DTuneStore[ num ].fsm = 0;
	}
	/* don`t lock the DTUNE module data in this function! */
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_DebugDisplay(void)
{
#ifdef PSC_DEBUG_ON
	/* For simplification of search... */
	XDEBUG_DEFINE_FUNC("###")
	XUSHORT	num = 0;
	XUSHORT	num_occupied_entries = 0;
	XUSHORT	fsm_state = 0;
	static XUCHAR	xloc_str[2*PSCTYPE_MAX_LOCATOR_STRING_LEN+4];

    XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG,
					"---------- DTUNE Debug Display ---------");
	for( num = 0; ( num < DTUNE_MAX_NUM_OF_HANDLES ); num++ ) 
	{
		if( DTUNE_REQUEST_ID_ILLEGAL == DTuneStore[ num ].request_id )
			continue;
		FSM_GetState( DTuneStore[ num ].fsm, &fsm_state );
		xloc_str[0] = '\0';
		TYPE2STR_Xlocator( &DTuneStore[ num ].src, xloc_str );
		XDEBUG_LOW_REPORT_7(XDEBUG_LABU_MSG_FLAG,
						"%d). %-s %-s %-s[0x%x] ID=0x%x h=0x%04x",
						num,
						(XULONG)(DTuneState2Str( (DTUNE_STATE)fsm_state )) + DTUNE_STATE_PREFIX_LEN,
						xloc_str,
						(int)(TYPE2STR_XConnID( DTuneStore[ num ].xconn_id )) + 2, /* del "E_" ;) */
						DTuneStore[ num ].xconn,
						DTuneStore[ num ].request_id,
						DTuneStore[ num ].hDTune
						); 
	
		num_occupied_entries++;
	}

	XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG,
					"--- MSG counters sended/received/delivered = %d/%d/%d ---",
					SendedInternalMsg, ReceivedInternalMsg, DeliveredInternalMsg );
	if( ( SendedInternalMsg >= 0x7FFFFFFF ) ||
		( ReceivedInternalMsg >= 0x7FFFFFFF ) ||
		( DeliveredInternalMsg >= 0x7FFFFFFF ) )
	{
		XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG,
						"------ reset MSG counters now ! -------");
		SendedInternalMsg = ReceivedInternalMsg = DeliveredInternalMsg = 0;
	}
	switch( num_occupied_entries )
	{
	case 0:
		XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
						"------ All %d entries are free. -------",
						DTUNE_MAX_NUM_OF_HANDLES );
		break;
	case DTUNE_MAX_NUM_OF_HANDLES:
		XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
						"---- All %d entries are allocated! ----",
						DTUNE_MAX_NUM_OF_HANDLES );
		break;
	default:
		XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
						"------ Other %d entries are free. -----",
						DTUNE_MAX_NUM_OF_HANDLES - num_occupied_entries );
		break;
	}
#endif /* PSC_DEBUG_ON */

	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_Notify( _in_ E_PSC_EVENT event,
							 _in_ PSC_EVENT_DATA *pEventData )
{
	XDEBUG_DEFINE_FUNC("DTUNE_Notify")
	XSTATUS			stat = X_OK;
	XSTATUS			find_stat = X_OK;
	XCONNECTION		x_conn = XCONNECTION_INVALID;	/* xconnection from the message */
	XULONG			reason = 0;						/* reason of the message */
	DTUNE_HANDLE	hDTune = DTUNE_HANDLE_ILLEGAL;
	DTUNE_STORE		*pDTune_store = XNULL;
  XUSHORT	internal_state = E_DTUNE_STATE_NONE;

	XDEBUG_HIGH_REPORT_0(0u,": Start");
	stat = DTuneGetFatalError();
	if( X_OK != stat )
	{
		return X_ERROR;
	}

	/* lock the DTune module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = DTuneLock() ) == X_OK ) )
	{
		return X_ERROR;
	}

	/*
	Do this processing synchronously in the notification because
	the notification values can not be used as message numbers, and
	notification payload is full, and we do not want to define new
	messages for each notification to pass it to ReceiveMessage
	*/
	x_conn = pEventData->xcon_data.xcon;
	reason = pEventData->xcon_data.extra;
	if( X_OK == stat )
	{
		find_stat = DTUNE_FindByXcon( x_conn, &hDTune );
	}

	if( X_OK == find_stat )
	{
		stat = DTuneFindStore( hDTune, &pDTune_store );
	}

	if( ( X_OK == find_stat ) && ( X_OK == stat ) )
	{
		switch( event )
		{
		case E_PSC_EVENT_XCON_DTUNE_ERROR:
			XDEBUG_ERROR_2(0u,	"got E_PSC_EVENT_XCON_DTUNE_ERROR XConn = 0x%08X, Reason = 0x%08X",
							x_conn, reason );
			if( X_OK == stat )
			{
				pDTune_store->reason = reason;
				pDTune_store->xconn_mistake = XTRUE;
				DTuneNotifyClient( E_XPVR_NOTIFY_ERR_DTUNE, pDTune_store );
        if( IS_THIS_BIT( pDTune_store->await_requests, F_AWAIT_REQUEST_SNATCH ) )
				{
					stat = FSM_GetState( pDTune_store->fsm, &internal_state );
					if( ( X_OK == stat ) && ( E_DTUNE_STATE_WAIT_RUNNING == internal_state ) )
					{
						DTuneSendFSMInput( pDTune_store->hDTune, E_DTUNE_INPUT_SNATCH, ASYNCHRONOUS );
					}
				}
				/*DTuneSendFSMInput( hDTune, E_DTUNE_INPUT_DEGRADED, SYNCHRONOUS );*/
			}
			DTUNE_DebugDisplay();
			break;

		case E_PSC_EVENT_XCON_DTUNE_WARNING:
			XDEBUG_CAUTION_2(0u, "got E_PSC_EVENT_XCON_DTUNE_WARNING XConn = 0x%08X, Reason = 0x%08X",
							x_conn, reason );
			if( X_OK == stat )
			{
				pDTune_store->reason = reason;
				pDTune_store->xconn_mistake = XTRUE;
				DTuneNotifyClient( E_XPVR_NOTIFY_WARN_DTUNE, pDTune_store );
				if( IS_THIS_BIT( pDTune_store->await_requests, F_AWAIT_REQUEST_SNATCH ) )
				{
					stat = FSM_GetState( pDTune_store->fsm, &internal_state );
					if( ( X_OK == stat ) && ( E_DTUNE_STATE_WAIT_RUNNING == internal_state ) )
					{
						DTuneSendFSMInput( pDTune_store->hDTune, E_DTUNE_INPUT_SNATCH, ASYNCHRONOUS );
					}
				}
				/*DTuneSendFSMInput( hDTune, E_DTUNE_INPUT_DEGRADED, SYNCHRONOUS );*/
			}
			DTUNE_DebugDisplay();
			break;

		case E_PSC_EVENT_XCON_DTUNE_CREATED:
			if( ( X_OK == stat ) && ( !IS_THIS_BIT( pDTune_store->await_requests, F_AWAIT_REQUEST_FORCE_STOP ) ) )
			{
				DTuneSendFSMInput( hDTune, E_DTUNE_INPUT_RUNNING, ASYNCHRONOUS );
			}
			break;

		case E_PSC_EVENT_XCON_DTUNE_DESTROYED:
			if( ( X_OK == stat ) && ( !IS_THIS_BIT( pDTune_store->await_requests, F_AWAIT_REQUEST_FORCE_STOP ) ) )
			{
				DTuneSendFSMInput( hDTune, E_DTUNE_INPUT_STOPPED, ASYNCHRONOUS );
			}
			break;

		default:
			/* it`s OK !!! Messages for Play, etc. */
			break;
		}
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
        stat = X_ERROR;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_RcmInstruction( _in_ PSC_RCM_JOB_HANDLE job_handle,
									_in_ DTUNE_RCM_INSTRUCTION instruction )
{
	XDEBUG_DEFINE_FUNC("DTUNE_RcmInstruction")
	XSTATUS			stat = X_OK;
	DTUNE_STORE		*pThis = XNULL;
	DTUNE_HANDLE	hDTune = DTUNE_HANDLE_ILLEGAL;
	DTUNE_INPUT		input = E_DTUNE_INPUT_NONE;
	XUSHORT			internal_state = E_DTUNE_STATE_NONE;

	XDEBUG_LOW_REPORT_0(0u,": Start");
	stat = DTuneGetFatalError();
	if( X_OK != stat )
	{
		return X_ERROR;
	}

	/* lock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( ( stat = DTuneLock() ) == X_OK ) )
	{
		return X_ERROR;
	}

	XDEBUG_ASSERT( PSC_RCM_JOB_HANDLE_ILLEGAL != job_handle );

	if( X_OK == stat )
	{
		stat = DTuneJob2Store( job_handle, &pThis );
	}

	if( X_OK == stat )
	{
		stat = DTuneHandle( pThis, &hDTune );
	}

	if( X_OK == stat )
	{
		switch( instruction )
		{
		case E_DTUNE_RCM_RETRY:
			input = E_DTUNE_INPUT_RCM_RETRY;
			XDEBUG_LOW_REPORT_1(0u, "IN: RCM instruction E_DTUNE_INPUT_RCM_RETRY for hDtune = 0x%08X",
							hDTune );
			break;
		case E_DTUNE_RCM_SNATCH:
			pThis->await_requests |= F_AWAIT_REQUEST_SNATCH;

			input = E_DTUNE_INPUT_STOP_REQUEST;
			if( XTRUE == pThis->xconn_mistake )
			{
                stat = FSM_GetState( pThis->fsm, &internal_state );
				if( ( X_OK == stat ) && ( E_DTUNE_STATE_WAIT_RUNNING == internal_state ) )
				{
					input = E_DTUNE_INPUT_SNATCH;
				}
			}
			XDEBUG_LOW_REPORT_1(0u, "IN: RCM instruction E_DTUNE_RCM_SNATCH for hDtune = 0x%08X",
							hDTune );
			break;
		default:
			XDEBUG_ASSERT_ZERO( "IN: Illegal Rcm Instruction" );
			break;
		}
		DTuneSendFSMInput( hDTune, input, ASYNCHRONOUS );
	}
	else
	{
		/* Don`t inform RCM !!! */
		XDEBUG_LOW_REPORT_1(0u, "IN: RCM instruction for hJob = 0x%08X -> hDTune unknown : without reaction!",
						job_handle );
		stat = X_OK;
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
        stat = X_ERROR;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_ReceiveMessage( _in_ XMSG * pMsg )
{
	XDEBUG_DEFINE_FUNC("DTUNE_ReceiveMessage")
	XSTATUS			stat = X_OK;
	DTUNE_STORE		*pDTune_store = XNULL;
	DTUNE_HANDLE	hDTune = DTUNE_HANDLE_ILLEGAL;
	DTUNE_INPUT		input = E_DTUNE_INPUT_NONE;
	int				dtune_internal_msg_type = 0;

	XDEBUG_HIGH_REPORT_0(0u,": Start");
	stat = DTuneGetFatalError();
	if( X_OK != stat )
	{
		return X_ERROR;
	}

	/* lock the DTUNE module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = DTuneLock() ) == X_OK ) )
	{
		return X_ERROR;
	}

	XDEBUG_ASSERT( XNULL != pMsg );
	XDEBUG_LOW_REPORT_0(0u, TYPE2STR_Xmsg( pMsg ) );

	dtune_internal_msg_type = DTUNE_MSG_TYPE(pMsg);
	switch( dtune_internal_msg_type )
	{
	case E_DTUNE_INTERNAL_MSG_TYPE_INPUT:
		hDTune = (DTUNE_INPUT)DTUNE_MSG_HANDLE(pMsg);
		ReceivedInternalMsg++;
		if( X_OK == stat )
		{
			stat = DTuneFindStore( hDTune, &pDTune_store );
		}
		if( X_OK == stat )
		{
			pDTune_store->reason = DTUNE_MSG_REASON(pMsg);
			input = (DTUNE_INPUT)(DTUNE_MSG_INPUT(pMsg));
			XDEBUG_LOW_REPORT_3(0u, "IN: message %s reason %s for hDTune = 0x%08X",
							DTuneInput2Str((DTUNE_INPUT) input ),
							TYPE2STR_XrecordReason( (XRECORD_REASON) pDTune_store->reason ),
							hDTune );
			DeliveredInternalMsg++;
			DTuneSendFSMInput( hDTune, input, SYNCHRONOUS );
		}
		break;
	default:
		XDEBUG_ASSERT_ZERO("Unknown DTUNE internal message");
		break;
	}

	/* unlock the DTUNE module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
        stat = X_ERROR;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_Start( _in_ XLOCATOR		*pSrc,
							_in_ E_JOB_PRIORITY	priority,
							_out_ DTUNE_HANDLE	*pDTune_handle )
{
	XDEBUG_DEFINE_FUNC("DTUNE_Start")
	XSTATUS				stat = X_OK;
	DTUNE_STORE			*pThis = XNULL;
	/* locator string */
	XUCHAR				src_xloc_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];
	XBOOL				isPVREnabled = XTRUE; /* PVR_ENABLED_CODE */
	XPVR_ENABLED_INFO	enabledInfo;		/* which PVR activity is enabled/disabled */
/*	DTUNE_HANDLE		dtune_handle_buf[DTUNE_MAX_NUM_OF_HANDLES]; */
	XULONG				num_stores = 0;

	XDEBUG_LOW_REPORT_0(0u,": Start");
	stat = DTuneGetFatalError();
	if( X_OK != stat )
	{
		return X_ERROR;
	}

	if( stat == X_OK )
	{
		stat = XPVR_GetEnabled( &isPVREnabled, &enabledInfo );
	}
	if( ( stat == X_OK ) &&
		( isPVREnabled == XFALSE ) &&
		( enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL ) ) /* hmm... */
	{
		stat = XSTATUS_PVR_NOT_ENABLED;
	}

	/* printing the request */
	XDEBUG_LOW_REPORT_0(0u, "------------- New DTune request -------------" );
	TYPE2STR_Xlocator( pSrc, src_xloc_str );
	XDEBUG_LOW_REPORT_1(0u, "xloc_Src= %s", src_xloc_str );
	XDEBUG_LOW_REPORT_1(0u, "priority = %d", priority ); 
	XDEBUG_LOW_REPORT_0(0u, "-------------------- end --------------------" );

	if( XSTATUS_PVR_NOT_ENABLED == stat )
	{
		XDEBUG_LOW_REPORT_0(0u, "--- The DTune request is deflected! PVR not enabled! ---" );
		XDEBUG_MILESTONE_3( 0u, "started DTune src=%s, priority=%d, stat=%d \n",
						src_xloc_str, priority, stat);
		return stat;
	}
	DTUNE_DebugDisplay();

	/* Check of DTune request about a correctness. */
	if( X_OK == stat )
	{
		stat = DTuneVerifyRequest( pSrc );
		if( X_OK != stat )
		{
			XDEBUG_MILESTONE_3( 0u,"started DTune src=%s, priority=%d, stat=%d \n",
							src_xloc_str, priority, stat);
			return stat;
		}

		if( X_OK == stat )
		{
			stat = DTuneNumAllocatedStores( &num_stores );
		}

		if( X_OK == stat )
		{
			if( !XDEBUG_CHECK_ABORT( DTUNE_MAX_NUM_OF_HANDLES > num_stores ) )
			{
				stat = X_ERROR;
			}
		}

		if( X_OK != stat )
		{
			XDEBUG_MILESTONE_3( 0u,"started DTune src=%s, priority=%d, stat=%d \n",
							src_xloc_str, priority, stat);
			return stat;
		}
	}

	/* lock the DTune module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = DTuneLock() ) == X_OK ) )
	{
		XDEBUG_MILESTONE_3( 0u,"started DTune src=%s, priority=%d, stat=%d \n",
						src_xloc_str, priority, stat);
		return X_ERROR;
	}

	/* Allocate store for this request */
	if( X_OK == stat )
	{
		stat = DTuneAllocStore( &pThis );
	}

	if( X_OK == stat )
	{
		XDEBUG_ASSERT( XNULL != pThis );
		/* Save request data */
		pThis->src = *pSrc;
		pThis->priority = priority;

		DTuneSendFSMInput( pThis->hDTune, E_DTUNE_INPUT_NEW_REQUEST, SYNCHRONOUS );

		if( X_OK == pThis->last_status )
		{
            *pDTune_handle = pThis->hDTune;
			stat = pThis->return_status;
		}
		else
		{
			stat = pThis->last_status;
			/* destroy and free ??? hmm... UNDO */
		}
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
        stat = X_ERROR;
	}

	DTUNE_DebugDisplay();
	XDEBUG_LOW_REPORT_1(0u, "--- end of new request. %s ---", TYPE2STR_XStatus( stat ) );
	if( stat == X_OK )
	{
		XDEBUG_MILESTONE_5( 0u,"started DTune src=%s, priority=%d, hDTune=0x%04X, xcon=%d, stat=%d \n",
						src_xloc_str, pThis->priority, pThis->hDTune, pThis->xconn, stat);
	}
	else
	{
		XDEBUG_MILESTONE_3( 0u,"started DTune src=%s, priority=%d, stat=%d \n",
						src_xloc_str, priority, stat);
	}
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_Stop( _in_ DTUNE_HANDLE hDTune )
{
	XDEBUG_DEFINE_FUNC("DTUNE_Stop")
	XSTATUS		stat = X_OK;
	DTUNE_STORE	*pDTune_store = XNULL;

	XDEBUG_LOW_REPORT_1(0u, ": Start hDTune 0x%08X", hDTune );
	stat = DTuneGetFatalError();
	if( X_OK != stat )
	{
		return X_ERROR;
	}

	if( DTUNE_HANDLE_ILLEGAL == hDTune )
	{
		return X_ERROR;
	}

	/* lock the DTune module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = DTuneLock() ) == X_OK ) )
	{
		return X_ERROR;
	}

	stat = DTuneFindStore( hDTune, &pDTune_store );

	if( X_OK == stat )
	{
		pDTune_store->await_requests |= F_AWAIT_REQUEST_FORCE_STOP;
		DTuneSendFSMInput( hDTune, E_DTUNE_INPUT_FORCE_STOP_REQUEST, ASYNCHRONOUS );
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
        stat = X_ERROR;
	}

	XDEBUG_MILESTONE_2( 0u,"stopped DTUNE xcon=%d, stat=%d \n", pDTune_store->xconn, stat);

	return stat;
}

/*===========================================================================*\
	Search for a specific DTUNE request
\*===========================================================================*/
PUBFUNC XSTATUS DTUNE_FindByXcon(	_in_ XCONNECTION	xconn,
									_out_ DTUNE_HANDLE	*pDTune_handle )
{
	XDEBUG_DEFINE_FUNC("DTUNE_FindByXcon")
	XSTATUS		stat = X_OK;
	XUSHORT		num = 0;

	XDEBUG_HIGH_REPORT_0(0u,": Start");
	stat = DTuneGetFatalError();
	if( X_OK != stat )
	{
		return X_ERROR;
	}

	/* lock the DTune module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = DTuneLock() ) == X_OK ) )
	{
		return X_ERROR;
	}

	XDEBUG_ASSERT( XNULL != pDTune_handle );

	if( XCONNECTION_INVALID == xconn )
	{
		stat = XSTATUS_ERROR;
		*pDTune_handle = DTUNE_HANDLE_ILLEGAL;
	}

	if( X_OK == stat )
	{
		stat = X_OK;
		*pDTune_handle = DTUNE_HANDLE_ILLEGAL;
		for( num = 0; num < DTUNE_MAX_NUM_OF_HANDLES; num++ )
		{
			if( DTUNE_REQUEST_ID_ILLEGAL == DTuneStore[ num ].request_id )
				continue;
			if( XCONNECTION_INVALID == DTuneStore[ num ].xconn )
				continue;
			if( DTuneStore[ num ].xconn == xconn )
			{
				*pDTune_handle = DTuneStore[ num ].hDTune;
				break;
			}
		}

		if(*pDTune_handle == DTUNE_HANDLE_ILLEGAL)
		{
	        stat = XSTATUS_NO_MATCH;
		}
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
        stat = X_ERROR;
	}

	return stat;
}

/*===========================================================================*\
	Get DTUNE request data
\*===========================================================================*/
PUBFUNC XSTATUS DTUNE_GetInfo(	_in_ DTUNE_HANDLE		hDTune,
								_in_ DTUNE_GET_PARAM	param,
								_in_out_ size_t			*pSize_of_result,
								_out_ void				*pResult )
{
	XDEBUG_DEFINE_FUNC("DTUNE_GetInfo")
	XSTATUS		stat = X_OK;
	DTUNE_STORE	*pDTune_store = XNULL;
/*	XUSHORT		internal_state = E_DTUNE_STATE_NONE; */

	XDEBUG_LOW_REPORT_0(0u,": Start");
	stat = DTuneGetFatalError();
	if( X_OK != stat )
	{
		return X_ERROR;
	}

	/* lock the DTune module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = DTuneLock() ) == X_OK ) )
	{
		return X_ERROR;
	}

	XDEBUG_ASSERT( XNULL != pResult );

	stat = DTuneFindStore( hDTune, &pDTune_store );
	if( X_OK == stat )
	{
		switch( param )
		{
		case E_DTUNE_GET_SOURCE:
			if( XDEBUG_IF_CHECK( *pSize_of_result >= sizeof(XLOCATOR) ) )
			{
				*pSize_of_result = sizeof(XLOCATOR);
                (*((XLOCATOR*)pResult)) = pDTune_store->src;
			}
			else
			{
				*pSize_of_result = 0;
				stat = XSTATUS_PARAM_ERROR;
			}
			break;

		case E_DTUNE_GET_PSOURCE:
			if( XDEBUG_IF_CHECK( *pSize_of_result >= sizeof(XLOCATOR*) ) )
			{
				*pSize_of_result = sizeof(XLOCATOR*);
                (*((XLOCATOR**)pResult)) = &pDTune_store->src;
			}
			else
			{
				*pSize_of_result = 0;
				stat = XSTATUS_PARAM_ERROR;
			}
			break;
/*
		case E_DTUNE_GET_REQUEST_ID:
			if( XDEBUG_IF_CHECK( *pSize_of_result >= sizeof(XULONG) )
			{
				*pSize_of_result = sizeof(XULONG);
                (*((XULONG*)pResult)) = pDTune_store->request_id;
			}
			else
			{
				*pSize_of_result = 0;
				stat = XSTATUS_PARAM_ERROR;
			}
			break;
*/
		case E_DTUNE_GET_PRIORITY:
			if( XDEBUG_IF_CHECK( *pSize_of_result >= sizeof(E_JOB_PRIORITY) ) )
			{
				*pSize_of_result = sizeof(E_JOB_PRIORITY);
                (*((E_JOB_PRIORITY*)pResult)) = pDTune_store->priority;
			}
			else
			{
				*pSize_of_result = 0;
				stat = XSTATUS_PARAM_ERROR;
			}
			break;

		case E_DTUNE_GET_XCONNID:
			if( XDEBUG_IF_CHECK( *pSize_of_result >= sizeof(XCONNID) ) )
			{
				*pSize_of_result = sizeof(XCONNID);
                (*((XCONNID*)pResult)) = pDTune_store->xconn_id;
			}
			else
			{
				*pSize_of_result = E_XCONNID_UNDEF;
				stat = XSTATUS_PARAM_ERROR;
			}
			break;

		case E_DTUNE_GET_XCONN:
			if( XDEBUG_IF_CHECK( *pSize_of_result >= sizeof(XCONNECTION) ) )
			{
				*pSize_of_result = sizeof(XCONNECTION);
                (*((XCONNECTION*)pResult)) = pDTune_store->xconn;
			}
			else
			{
				*pSize_of_result = XCONNECTION_INVALID;
				stat = XSTATUS_PARAM_ERROR;
			}
			break;

		case E_DTUNE_GET_PSC_RCM_JOB_HANDLE:
			if( XDEBUG_IF_CHECK( *pSize_of_result >= sizeof(PSC_RCM_JOB_HANDLE) ) )
			{
				*pSize_of_result = sizeof(PSC_RCM_JOB_HANDLE);
                (*((PSC_RCM_JOB_HANDLE*)pResult)) = pDTune_store->job_handle;
			}
			else
			{
				*pSize_of_result = PSC_RCM_JOB_HANDLE_ILLEGAL;
				stat = XSTATUS_PARAM_ERROR;
			}
			break;
/*
		case E_DTUNE_GET_STATE:
			if( X_OK == stat )
			{
				stat = FSM_GetState( pDTune_store->fsm, &internal_state );
			}
			if( ( X_OK == stat ) && XDEBUG_IF_CHECK( *pSize_of_result >= sizeof(DTUNE_STATE) )
			{
				*pSize_of_result = sizeof(DTUNE_STATE);
                (*((DTUNE_STATE*)pResult)) = internal_state;
			}
			else
			{
				*pSize_of_result = E_DTUNE_INT_STATE_NONE;
				stat = XSTATUS_PARAM_ERROR;
			}
			break;
*/
/*
		case E_DTUNE_GET_FSM_HANDLE:
			if(XDEBUG_IF_CHECK( *pSize_of_result >= sizeof(XHANDLE) )
			{
				*pSize_of_result = sizeof(XHANDLE);
                (*((XHANDLE*)pResult)) = pDTune_store->fsm;
			}
			else
			{
				*pSize_of_result = 0;
				stat = XSTATUS_PARAM_ERROR;
			}
			break;
*/
		default:
			*pSize_of_result = 0;
			stat = XSTATUS_PARAM_ERROR;
			break;
		}
	}
	else
	{
		stat = XSTATUS_PARAM_ERROR;
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
        stat = X_ERROR;
	}

	return stat;
}

/*===========================================================================*\
	Set XSI request data
\*===========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_SetPriority(	_in_ DTUNE_HANDLE	hDTune,
									_in_ E_JOB_PRIORITY	priority )
{
	XDEBUG_DEFINE_FUNC("DTUNE_SetPriority")
	XSTATUS		stat = X_OK;
	DTUNE_STORE	*pDTune_store = XNULL;

	XDEBUG_LOW_REPORT_0(0u,": Start");
	stat = DTuneGetFatalError();
	if( X_OK != stat )
	{
		return X_ERROR;
	}

	/* lock the DTune module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = DTuneLock() ) == X_OK ) )
	{
		return X_ERROR;
	}

	stat = DTuneFindStore( hDTune, &pDTune_store );
	if( X_OK == stat )
	{
		stat = PSC_RCM_SetPriority( pDTune_store->job_handle, priority );
	}

	if( X_OK == stat )
	{
		pDTune_store->priority = priority;
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
        stat = X_ERROR;
	}

	return stat;
}

/*===========================================================================*\
	API for EPG to retrieve data from DTUNE via PBAGS
\*===========================================================================*/
PUBFUNC XSTATUS DTUNE_GetHandles(
								_in_ int max,
								_in_out_ DTUNE_HANDLE *pBuf,
								_out_ int *pCount )
{
	XDEBUG_DEFINE_FUNC("DTUNE_GetHandles")
	XSTATUS			stat;
	XUSHORT			num;
	DTUNE_HANDLE	*p = pBuf;

	XDEBUG_HIGH_REPORT_0(0u,": Start");
	stat = DTuneGetFatalError();

	if( ! XDEBUG_CHECK_ABORT(	( XNULL != pBuf ) &&
								( XNULL != pCount ) &&
								( max > 0 ) ) )
	{
		return XSTATUS_PARAM_ERROR;
	}

	/* lock the dtune module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = DTuneLock() ) == X_OK ) )
	{
		return X_ERROR;
	}

	for( num = 0, *pCount = 0; ( num < DTUNE_MAX_NUM_OF_HANDLES ) && ( num < max ); num++ )
	{
		if( DTUNE_REQUEST_ID_ILLEGAL == DTuneStore[ num ].request_id )
			continue;

		*p = DTuneStore[ num ].hDTune;
		p++;
		(*pCount)++;
		if( !( DTUNE_MAX_NUM_OF_HANDLES >= (*pCount) ) )
		{
			DTUNE_DebugDisplay();
#ifdef SEM_DEBUG
			X_NDS_OS_DisplaySemStat(); /* live "float" assert */
#endif /* SEM_DEBUG */
			XDEBUG_ASSERT( DTUNE_MAX_NUM_OF_HANDLES >= (*pCount) );		
			stat = X_ERROR;
			break;
		}
	}

	for( num = *pCount; num < max; num++ )
	{
		*p = DTUNE_HANDLE_ILLEGAL;
		p++;
	}

	/* unlock the dtune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
        stat = X_ERROR;
	}

	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS DTUNE_CreateInfoBag( _in_ DTUNE_HANDLE dtune_handle,
									_out_ PBAG_HANDLE *pPbag_handle )
{
	XDEBUG_DEFINE_FUNC("DTUNE_CreateInfoBag")
	XSTATUS				stat;
	XPVR_DTUNE_STATUS	dtune_status;
/*	DTUNE_STORE			*pDtuneStore; */

	XDEBUG_HIGH_REPORT_0(0u,": Start");
	stat = DTuneGetFatalError();

	/* lock the dtune module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = DTuneLock() ) == X_OK ) )
	{
		return X_ERROR;
	}

	if( X_OK == stat )
	{
		stat = DtuneGetXPVRDtuneStatus( dtune_handle, &dtune_status );
	}

	if( X_OK == stat )
	{
		stat = DtuneInfo_Pbag_CreateFullPbag( pPbag_handle, dtune_status );
	}
	/* unlock the dtune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
        stat = X_ERROR;
	}

	return stat;
}

/*===========================================================================*\
	Private functions
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*\
	FSM actions
\*---------------------------------------------------------------------------*/
PRVFUNC void DTune_ActionFsmCallback(void *data, FSM_ENTRY *entry)
/*!<
  \Description: DTune FSM callback.
  				Check actions return. Errors and warnings services ?
  \Parameters:
      \- data	: pointer to to DTUNE_STORE structure
      \- entry  : pointer to FSM_ENTRY structure.
  \Returns: none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("LiveFsmCallback")
	DTUNE_HANDLE	hDTune = DTUNE_HANDLE_ILLEGAL;
	DTUNE_STORE		*pThis = (DTUNE_STORE *)data;
	XSTATUS			stat = X_OK;

	/* check if parameters are legal */
	/* XDEBUG_ASSERT( XNULL != pThis ); */
	if( XNULL == pThis )
	{
		XDEBUG_ERROR_0(0u, "pThis == XNULL" );
		return;
	}
  
	if(stat!= X_OK)
		return;

	/* lock the DTune module data */
    if( !XDEBUG_CHECK_ABORT( ( stat = DTuneLock() ) == X_OK ) )
	{
		return;
	}

	DTuneHandle( pThis, &hDTune );

	/*	After first action hDTune it
		should not be equal DTUNE_HANDLE_ILLEGAL !!! */
	if(	( E_DTUNE_STATE_NONE != entry->new_state ) &&
        ( DTUNE_HANDLE_ILLEGAL == hDTune ) )
	{
		XDEBUG_ERROR_0(0u, "After first action hDTune it" );
		XDEBUG_ERROR_0(0u, "should not be equal DTUNE_HANDLE_ILLEGAL !!! " );
		XDEBUG_ERROR_2(0u, "new state = %-20s, input = %-22s",
						DTuneState2Str((DTUNE_STATE) entry->new_state ) +
											DTUNE_STATE_PREFIX_LEN,
						DTuneInput2Str( (DTUNE_INPUT)entry->input ) + DTUNE_INPUT_PREFIX_LEN );
		
	}

	if( entry->state == entry->new_state )
	{
		/* The state has not changed! */
		XDEBUG_LOW_REPORT_3(0u, "State not changed! hDTune = 0x%08X state = %-20s, input = %-22s",
							hDTune,
							DTuneState2Str( (DTUNE_STATE)entry->state ) +
											DTUNE_STATE_PREFIX_LEN,
							DTuneInput2Str( (DTUNE_INPUT)entry->input ) + DTUNE_INPUT_PREFIX_LEN);
	}

	switch( pThis->last_status )
	{
	case XSTATUS_IN_USE:
		pThis->last_status = X_OK;
		break;
	case X_OK:
		break;
	default:
		/* Error */
		XDEBUG_ERROR_2(0u,	"hDTune = 0x%08X, previous state = %-20s,",
						hDTune,
						DTuneState2Str((DTUNE_STATE)entry->state ) +
										DTUNE_STATE_PREFIX_LEN );
		XDEBUG_ERROR_3(0u,	"input = %-22s, state = %-20s, last_status = %x.",
						DTuneInput2Str((DTUNE_INPUT) entry->input ) + DTUNE_INPUT_PREFIX_LEN,
						DTuneState2Str((DTUNE_STATE)entry->new_state ) +
											DTUNE_STATE_PREFIX_LEN,
						pThis->last_status );

		pThis->reason = (XULONG)GENERAL_ERROR;
		DTuneNotifyClient( E_XPVR_NOTIFY_ERR_DTUNE, pThis );

		pThis->return_status = pThis->last_status;
		pThis->last_status = X_OK;

		break;
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
		pThis->last_status = X_ERROR;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DTune_ActionStartState(_in_out_ DTUNE_STORE *pThis)
/*!<
  \Description: DTune FSM action.
  \Parameters:
      \- pThis  : pointer to DTUNE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTune_ActionStartState")

	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pThis );

	/* lock the DTune module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = DTuneLock() ) == X_OK ) )
	{
		return;
	}

	XDEBUG_LOW_REPORT_2(0u, ": Start. pThis = 0x%08X, hDTune = 0x%08X",
					pThis, pThis->hDTune );

	if( X_OK == pThis->last_status )
	{
		pThis->last_status = PSC_RCM_CreateDTuneJob( pThis->hDTune, &pThis->job_handle );
	}

	if( X_OK == pThis->last_status )
	{
		/* go to next state synchronously because */
		DTuneSendFSMInput( pThis->hDTune, E_DTUNE_INPUT_STARTED, SYNCHRONOUS );
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
		pThis->last_status = X_ERROR;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DTune_ActionAllocateResourcesState(_in_out_ DTUNE_STORE *pThis)
/*!<
  \Description: DTune FSM action.
  \Parameters:
      \- pThis  : pointer to DTUNE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTune_ActionAllocateResourcesState")
	DTUNE_INPUT		input = E_DTUNE_INPUT_NONE;
	XBOOL			order_wait = XFALSE;
/*	XSTATUS			stat = X_OK; */

	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pThis );

	XDEBUG_LOW_REPORT_2(0u, ": Start. pThis = 0x%08X, hDTune = 0x%08X",
					pThis, pThis->hDTune );

	/* lock the DTune module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = DTuneLock() ) == X_OK ) )
	{
		return;
	}

	if( X_OK == pThis->last_status )
	{
		pThis->return_status = PSC_RCM_AssignTuner(	pThis->job_handle,
													&pThis->xconn_id,
                                                    &order_wait );
	}

	/* select next input */
	switch( pThis->return_status )
	{
	case X_OK:
		if( XTRUE == order_wait )
		{
			input = E_DTUNE_INPUT_WAIT_RCM_RETRY;
			pThis->return_status = X_OK;
		}
		else
		{
			input = E_DTUNE_INPUT_RESOURCES_ALLOCATED;
		}
		break;
	case XSTATUS_TUNER_CONFLICT: /* check in psc_rcm !!! X_OK only hmm... ? */
		XDEBUG_ASSERT( XTRUE == order_wait );
		pThis->return_status = X_OK;
		input = E_DTUNE_INPUT_WAIT_RCM_RETRY;
		break;
	default:
		/* Error */
		XDEBUG_ASSERT_ZERO("Hmm...");
		pThis->last_status = X_ERROR;
		break;
	}

	if( X_OK == pThis->last_status )
	{
		DTuneSendFSMInput( pThis->hDTune, input, SYNCHRONOUS );
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
		pThis->last_status = X_ERROR;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DTune_ActionWaitRcmRetryState(_in_out_ DTUNE_STORE *pThis)
/*!<
  \Description: DTune FSM action.
  \Parameters:
      \- pThis  : pointer to DTUNE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTune_ActionWaitRcmRetryState")

	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pThis );

	XDEBUG_LOW_REPORT_2(0u, ": Start. pThis = 0x%08X, hDTune = 0x%08X",
					pThis, pThis->hDTune );

	/* lock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = DTuneLock() ) == X_OK ) )
	{
		return;
	}

	if( IS_THIS_BIT( pThis->await_requests, F_AWAIT_REQUEST_FORCE_STOP ) )
	{
		DTuneSendFSMInput( pThis->hDTune, E_DTUNE_INPUT_STOP_REQUEST, ASYNCHRONOUS );
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
		pThis->last_status = X_ERROR;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DTune_ActionConfigureState(_in_out_ DTUNE_STORE *pThis)
/*!<
  \Description: DTune FSM action.
  \Parameters:
      \- pThis  : pointer to DTUNE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTune_ActionConfigureState")
	DTUNE_HANDLE	hDTune = DTUNE_HANDLE_ILLEGAL;
	
	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pThis );

	XDEBUG_LOW_REPORT_2(0u, ": Start. pThis = 0x%08X, hDTune = 0x%08X",
					pThis, pThis->hDTune );

	/* lock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = DTuneLock() ) == X_OK ) )
	{
		return;
	}


	pThis->last_status = PANEL_LiveConfigure(	pThis->xconn_id,
												&pThis->src,
												&NullLocator,
												XPVR_IP_LIVE_SPEED_ILLEGAL,
												XPVR_IP_LIVE_ORIGIN_ILLEGAL,
												XPVR_IP_LIVE_OFFSET_ILLEGAL,
												&pThis->xconn );
	switch( pThis->last_status )
	{
	case XSTATUS_IN_USE: /* pending */
	case X_OK: /* equ. XSTATUS_ASYNCHRONOUS */
		if( X_OK == pThis->last_status )
		{
			pThis->last_status = DTuneHandle( pThis, &hDTune );
		}
		if( X_OK == pThis->last_status )
		{
			DTuneSendFSMInput( hDTune, E_DTUNE_INPUT_WAIT_RUNNING, ASYNCHRONOUS );
		}
		break;
	case X_ERROR:
		pThis->reason = (XULONG)PANEL_CONFIG_ERROR;
		DTuneNotifyClient( E_XPVR_NOTIFY_ERR_DTUNE, pThis );
		break;
	case XSTATUS_PARAM_ERROR:
		XDEBUG_ASSERT_ZERO( "stat == XSTATUS_PARAM_ERROR" );
		pThis->reason = (XULONG)PARAM_ERROR;
		DTuneNotifyClient( E_XPVR_NOTIFY_ERR_DTUNE, pThis );
		break;
	default: /* error */
		XDEBUG_ERROR_2(0u, "stat = %s (%d)", TYPE2STR_XStatus( pThis->last_status ), pThis->last_status );
		XDEBUG_ASSERT( 0 );
		break;
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
		pThis->last_status = X_ERROR;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DTune_ActionWaitRunningState(_in_out_ DTUNE_STORE *pThis)
/*!<
  \Description: DTune FSM action.
  \Parameters:
      \- pThis  : pointer to DTUNE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTune_ActionWaitRunningState")

	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pThis );

	UNUSED_ARG(*pThis)

	XDEBUG_LOW_REPORT_2(0u, ": Empty function. pThis = 0x%08X, hDTune = 0x%08X",
					pThis, pThis->hDTune );

	/* lock the DTune module data */
	/*
	if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = DTuneLock() ) == X_OK ) )
	{
		return;
	}
	*/

	/* unlock the DTune module data */
	/*
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
		pThis->last_status = X_ERROR;
	}
	*/
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DTune_ActionRunningState(_in_out_ DTUNE_STORE *pThis)
/*!<
  \Description: DTune FSM action.
  \Parameters:
      \- pThis  : pointer to DTUNE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTune_ActionRunningState")

	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pThis );

	XDEBUG_LOW_REPORT_2(0u, ": Start. pThis = 0x%08X, hDTune = 0x%08X",
					pThis, pThis->hDTune );

	/* lock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = DTuneLock() ) == X_OK ) )
	{
		return;
	}

    DTuneNotifyClient( E_XPVR_NOTIFY_START_DTUNE, pThis );
	
	if( F_AWAIT_REQUEST_NONE != pThis->await_requests )
	{
		DTuneSendFSMInput( pThis->hDTune, E_DTUNE_INPUT_STOP_REQUEST, ASYNCHRONOUS );
	}
	else
	{
		pThis->xconn_mistake = XFALSE;
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
		pThis->last_status = X_ERROR;
	}
}

/*---------------------------------------------------------------------------*/
/*PRVFUNC void DTune_ActionDegradedState(_in_out_ DTUNE_STORE *pThis)*/
/*!<
  \Description: DTune FSM action.
  \Parameters:
      \- pThis  : pointer to DTUNE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
/*{
	XDEBUG_DEFINE_FUNC("DTune_ActionDegradedState")*/

	/* check if parameters are legal */
	/*XDEBUG_ASSERT( XNULL != pThis );

	XDEBUG_LOW_REPORT_2(0u, ": Empty function. pThis = 0x%08X, hDTune = 0x%08X",
					pThis, pThis->hDTune );*/

	/* lock the DTune module data */
	/*
	if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = DTuneLock() ) == X_OK ) )
	{
		return;
	}
	*/

	/* unlock the DTune module data */
	/*
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
		pThis->last_status = X_ERROR;
	}
	*/
/*}*/
/*---------------------------------------------------------------------------*/
PRVFUNC void DTune_ActionWaitStopState(_in_out_ DTUNE_STORE *pThis)
/*!<
  \Description: DTune FSM action.
  \Parameters:
      \- pThis  : pointer to DTUNE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTune_ActionWaitStopState")
  DTUNE_HANDLE	hDTune = DTUNE_HANDLE_ILLEGAL;
	
	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pThis );

	XDEBUG_LOW_REPORT_2(0u, ": Start. pThis = 0x%08X, hDTune = 0x%08X",
					pThis, pThis->hDTune );
	
	/* lock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = DTuneLock() ) == X_OK ) )
	{
		return;
	}

	if( XCONNECTION_INVALID != pThis->xconn )
	{
        pThis->last_status = PANEL_AllowRelease( pThis->xconn );
	}

	if( X_OK == pThis->last_status )
	{
		pThis->last_status = DTuneHandle( pThis, &hDTune );
	}
	if( ( X_OK == pThis->last_status ) && IS_THIS_BIT( pThis->await_requests, F_AWAIT_REQUEST_FORCE_STOP ) )
	{
		DTuneSendFSMInput( hDTune, E_DTUNE_INPUT_STOPPED, SYNCHRONOUS );
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
		pThis->last_status = X_ERROR;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DTune_ActionStoppedState(_in_out_ DTUNE_STORE *pThis)
/*!<
  \Description: DTune FSM action.
  \Parameters:
      \- pThis  : pointer to DTUNE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTune_ActionStoppedState")
	DTUNE_INPUT		input = E_DTUNE_INPUT_NONE;

	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pThis );

	XDEBUG_LOW_REPORT_2(0u, ": Start. pThis = 0x%08X, hDTune = 0x%08X",
					pThis, pThis->hDTune );

	/* lock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = DTuneLock() ) == X_OK ) )
	{
		return;
	}

	if( XCONNECTION_INVALID != pThis->xconn )
	{
		pThis->xconn = XCONNECTION_INVALID;
	}

	if( X_OK == pThis->last_status )
	{
		pThis->last_status = PSC_RCM_ReleaseTuner( pThis->job_handle );
	}

	if( IS_THIS_BIT( pThis->await_requests, F_AWAIT_REQUEST_FORCE_STOP ) )
	{
		DTuneNotifyClient( E_XPVR_NOTIFY_STOP_DTUNE, pThis );
		input = E_DTUNE_INPUT_DESTROY;
	}
	else if( IS_THIS_BIT( pThis->await_requests, F_AWAIT_REQUEST_SNATCH ) )
	{
		DTuneNotifyClient( E_XPVR_NOTIFY_DTUNE_SNATCHED, pThis );
		input = E_DTUNE_INPUT_SNATCH;
	}
	else
	{
		XDEBUG_ASSERT_ZERO( "DTUNE stopped without request!" );
	}

	pThis->await_requests = F_AWAIT_REQUEST_NONE;

	if( X_OK == pThis->last_status )
	{
		DTuneSendFSMInput( pThis->hDTune, input, SYNCHRONOUS );
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
		pThis->last_status = X_ERROR;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DTune_ActionDestroyState(_in_out_ DTUNE_STORE *pThis)
/*!<
  \Description: DTune FSM action.
  \Parameters:
      \- pThis  : pointer to DTUNE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTune_ActionDestroyState")
	DTUNE_HANDLE	hDTune = DTUNE_HANDLE_ILLEGAL;

	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pThis );

	XDEBUG_LOW_REPORT_2(0u, ": Start. pThis = 0x%08X, hDTune = 0x%08X",
					pThis, pThis->hDTune );

	pThis->last_status = DTuneHandle( pThis, &hDTune );

	if( pThis->job_handle == PSC_RCM_JOB_HANDLE_ILLEGAL )
	{
		/* XDEBUG_ASSERT_ZERO ??? */
		XDEBUG_LOW_REPORT_1(0u, "Duplicate E_DTUNE_INPUT_DESTROY! hDTune 0x%08X",
						hDTune );
		return;
	}

	/* lock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = DTuneLock() ) == X_OK ) )
	{
		return;
	}

	if( X_OK == pThis->last_status )
	{
		pThis->last_status = PSC_RCM_DestroyJob( pThis->job_handle );
	}
	
	if( X_OK == pThis->last_status )
	{
		pThis->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
	}
	DTuneNotifyClient( E_XPVR_NOTIFY_DESTROYED_DTUNE, pThis );
	
	if( X_OK == pThis->last_status )
	{
		DTuneSendFSMInput( hDTune, E_DTUNE_INPUT_FREE, SYNCHRONOUS );
	}

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
		pThis->last_status = X_ERROR;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DTune_ActionNoneState(_in_out_ DTUNE_STORE *pThis)
/*!<
  \Description: DTune FSM action.
  \Parameters:
      \- pThis  : pointer to DTUNE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTune_ActionNoneState")

	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pThis );

	XDEBUG_LOW_REPORT_2(0u, ": Start. pThis = 0x%08X, hDTune = 0x%08X",
					pThis, pThis->hDTune );

	/* lock the DTune module data */
    if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = DTuneLock() ) == X_OK ) )
	{
		return;
	}

	pThis->last_status = DTuneFreeStore( pThis );

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
		pThis->last_status = X_ERROR;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DTune_ActionStopRequestCheck(_in_out_ DTUNE_STORE *pThis)
/*!<
  \Description: DTune FSM action.
  \Parameters:
      \- pThis  : pointer to DTUNE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTune_ActionStopRequestCheck")

	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pThis );

	XDEBUG_LOW_REPORT_2(0u, ": Start. pThis = 0x%08X, hDTune = 0x%08X",
					pThis, pThis->hDTune );

	/* lock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( ( pThis->last_status = DTuneLock() ) == X_OK ) )
	{
		return;
	}

	XDEBUG_ASSERT( F_AWAIT_REQUEST_NONE != pThis->await_requests );

	/* unlock the DTune module data */
	if( !XDEBUG_CHECK_ABORT( DTuneUnlock() == X_OK ) )
	{
		pThis->last_status = X_ERROR;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void DTune_ActionGeneralTrap(_in_out_ DTUNE_STORE *pThis)
/*!<
  \Description: DTune FSM action.
  \Parameters:
      \- pThis  : pointer to DTUNE_STORE structure
  \Returns: none
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTune_ActionGeneralTrap")

	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pThis );

	XDEBUG_ERROR_2(0u, ": !!! pThis = 0x%08X, hDTune = 0x%08X", pThis, pThis->hDTune );
	XDEBUG_ASSERT_ZERO( "STOP_REQUEST without coating!" );

	DTune_ActionStoppedState( pThis );
}

/*---------------------------------------------------------------------------*\
	FSM actions end
\*---------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTuneGetCatalogHandle(_out_ XCATHANDLE *pCat_handle)
/*!<
  \Description: Allocates a catalog handle to be used by the dtune module functions.
  \Parameters:
		pCat_handle - the catalog handle.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneGetCatalogHandle")

	XSTATUS	stat = X_OK;

	if (stat == X_OK) {
		stat = PVR_GetCatalogHandle (pCat_handle);
	}
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTuneLock(void)
/*!<
  \Description: Locks the DTune module internal data, using the catalog lock,
				to avoid dead-locks
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneLock")

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = DTuneGetCatalogHandle(&cat_handle);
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
PRVFUNC XSTATUS DTuneUnlock(void)
/*!<
  \Description: Unlocks the DTune module internal data, using the catalog lock,
				to avoid dead-locks
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneUnlock")

	XSTATUS	stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

	/* Obtain a catalog handle. */
	if (stat == X_OK) {
        stat = DTuneGetCatalogHandle (&cat_handle);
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

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTuneFreeAllFSM(void)
/*!<
  \Description: This function is free all a DTune FSMs
  \Parameters:
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneFreeAllFSM")
	XSTATUS	stat = X_OK;
	XUSHORT	num = 0;
	XUSHORT	i = 0;
	XUSHORT	internal_state = E_DTUNE_STATE_NONE;

	XDEBUG_HIGH_REPORT_0(0u,": Start");
	stat = DTuneGetFatalError();
	if( X_OK != stat )
	{
		return X_ERROR;
	}

  	for( num = 0, i = 0; num < DTUNE_MAX_NUM_OF_HANDLES; num++ )
	{
		stat = DTuneGetFatalError();

		if( DTUNE_REQUEST_ID_ILLEGAL == DTuneStore[ num ].request_id )
			continue;

		/* Check FSM state */
		if( X_OK == stat )
		{
			stat = FSM_GetState( DTuneStore[ num ].fsm, &internal_state );
		}

		if( X_OK == stat )
		{
			switch( internal_state )
			{
			case E_DTUNE_STATE_DESTROY:
			case E_DTUNE_STATE_NONE:
				break;

			default:
				/* send message */
				DTuneStore[ num ].await_requests |= F_AWAIT_REQUEST_FORCE_STOP; /* terminate */
				DTuneSendFSMInput( DTuneStore[ num ].hDTune, E_DTUNE_INPUT_FORCE_STOP_REQUEST, ASYNCHRONOUS );
				XDEBUG_LOW_REPORT_2(0u, "%d). Send E_DTUNE_INPUT_FORCE_STOP_REQUEST to hDTune 0x%08X" ,
								i, DTuneStore[ num ].hDTune );
				i++;
				break;
			}
		}
	}

	if( 0 == i )
	{
		XDEBUG_LOW_REPORT_0(0u, "It has not been found DTune for a stop" );
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTuneAllocStore( _out_ DTUNE_STORE **ppDTunee_store )
/*!<
  \Description: Allocate free DTuneStore
  \Parameters:
      \- ppDTunee_store : pointer to pointer to DTuneStore
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneAllocStore")
	XSTATUS	stat = X_ERROR;
	XUSHORT	num = 0;

	XDEBUG_LOW_REPORT_0(0u,": Start");
	/* find free store */
	for( num = 0; num < DTUNE_MAX_NUM_OF_HANDLES; num++ )
	{
		if( DTUNE_REQUEST_ID_ILLEGAL == DTuneStore[ num ].request_id )
		{
			*ppDTunee_store = &DTuneStore[ num ];
			stat = X_OK;
			break;
		}
	}

	if( X_OK == stat )
	{
		/* clean store */
		DTuneCleanStore( *ppDTunee_store );
		/* set unique ID */
		(*ppDTunee_store)->last_status = DTuneGetUniqueID( &((*ppDTunee_store)->request_id) );
		/* Set hDTune. Change this string if DTUNE_HANDLE changed !!! */
		(*ppDTunee_store)->hDTune = MAKE_DTUNE_HANDLE( ((*ppDTunee_store)->request_id) ,num );
	}
	else
	{
		DTUNE_DebugDisplay();
#ifdef SEM_DEBUG
		X_NDS_OS_DisplaySemStat(); /* DTune "float" assert */
#endif /* SEM_DEBUG */
		XDEBUG_ASSERT_ZERO( "It is necessary to increase DTUNE_MAX_NUM_OF_HANDLES !!!" );
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTuneCleanStore( _in_ DTUNE_STORE *pDTune_store )
/*!<
  \Description: set all indicates that entry is not in use
  \Parameters:
      \- pDTune_store  : pointer to DTuneStore
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneCleanStore")
	XSTATUS stat = X_OK;

	XDEBUG_HIGH_REPORT_0(0u,": Start");

	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pDTune_store );

	pDTune_store->xconn = XCONNECTION_INVALID;
	pDTune_store->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
	pDTune_store->hDTune = DTUNE_HANDLE_ILLEGAL;
	pDTune_store->src = NullLocator;
	pDTune_store->priority = E_JOB_PRIORITY_INVALID;
	pDTune_store->xconn_id = E_XCONNID_UNDEF;
	pDTune_store->await_requests = F_AWAIT_REQUEST_NONE;

	pDTune_store->reason = 0;
	pDTune_store->xconn_mistake = XFALSE;

	FSM_SetState( pDTune_store->fsm, E_DTUNE_STATE_NONE );

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTuneFreeStore( _in_ DTUNE_STORE *pDTune_store )
/*!<
  \Description: set all indicates that entry is not in use and free store
  \Parameters:
      \- pDTune_store  : pointer to DTuneStore
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneFreeStore")
	XSTATUS stat = X_OK;

	XDEBUG_HIGH_REPORT_0(0u,": Start");

	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pDTune_store );

    /* set request id to illegal -  indicates that entry is not in use */
	pDTune_store->request_id = DTUNE_REQUEST_ID_ILLEGAL;

	stat = DTuneCleanStore( pDTune_store );

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTuneVerifyRequest(	_in_ XLOCATOR *pSrc )
/*!<
  \Description: Check of DTune request about a correctness.
  \Parameters:
    \- pSrc		: pointer to source locator
  \Returns: XSTATUS_OK if request is legal, other if no.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneVerifyRequest")
	XSTATUS	stat = X_OK;
	XUCHAR	loc_type = XLOCATOR_TYPE_NULL;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEBUG_LOW_REPORT_0(0u,": Start");
	stat = DTuneGetFatalError();
	if( X_OK != stat )
	{
		return X_ERROR;
	}

	if( X_OK == stat )
	{
		TYPE2STR_EAPI_XLOCATOR(pSrc, src_str);
		XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_GetType. src:%s", src_str);
		
        XMW_LOCATOR_GetType( pSrc, &loc_type );

		XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_GetType. loc_type:%u", loc_type);
	}

	if( X_OK == stat )
	{
		switch( loc_type )
		{
		/* Hmm... */
		case XLOCATOR_TYPE_NULL:
			return X_ERROR;
		}
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTuneHandle(	_in_ DTUNE_STORE *pDTune_store,
							_out_ DTUNE_HANDLE *pDTune_handle )
/*!<
  \Description: get handle of this store
  \Parameters:
      \- pDTune_store : pointer to DTune store
      \- pDTune_handle : pointer to DTune handle
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneHandle")
	XSTATUS	stat = X_OK;

	XDEBUG_HIGH_REPORT_0(0u,": Start");
	if( ( DTUNE_REQUEST_ID_ILLEGAL != pDTune_store->request_id ) &&
        ( GET_UID_FROM_DTUNE_HANDLE(pDTune_store->hDTune) ==
		  GET_DTUNE_UID_FROM_REQUEST_ID(pDTune_store->request_id) )
		)
	{
		*pDTune_handle = pDTune_store->hDTune;
		stat = X_OK;
	}
	else
	{
        *pDTune_handle = DTUNE_HANDLE_ILLEGAL;
		stat = X_ERROR;
	}

	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTuneFindStore(	_in_ DTUNE_HANDLE hDTune,
								_out_ DTUNE_STORE **ppDTunee_store )
/*!<
  \Description: get pointer to store from handle
  \Parameters:
      \- pDTune_handle : pointer to DTune handle
      \- ppDTunee_store : pointer to pointer to DTune store
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneStore")
	XSTATUS	stat = X_OK;
	XUCHAR	num = GET_INDEX_FROM_DTUNE_HANDLE(hDTune);

	XDEBUG_HIGH_REPORT_0(0u,": Start");

	if( ( DTUNE_HANDLE_ILLEGAL != hDTune ) &&
		( DTUNE_MAX_NUM_OF_HANDLES > num ) &&
		( DTUNE_REQUEST_ID_ILLEGAL != DTuneStore[ num ].request_id ) &&
		( GET_UID_FROM_DTUNE_HANDLE(hDTune) ==
		  GET_DTUNE_UID_FROM_REQUEST_ID(DTuneStore[ num ].request_id) )
		)
	{
        *ppDTunee_store = &DTuneStore[ num ];
		stat = X_OK;
	}
	else
	{
        *ppDTunee_store = XNULL;
		stat = X_ERROR;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTuneJob2Store(	_in_ PSC_RCM_JOB_HANDLE job_handle,
								_out_ DTUNE_STORE **ppDTunee_store )
/*!<
  \Description: find DTune store use of this job
  \Parameters:
      \- job_handle : job handle
	  \- ppDTunee_store : pointer to pointer to DTune store
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneJob2Store")
	XSTATUS	stat = X_ERROR;
	XUSHORT	num = 0;

	XDEBUG_HIGH_REPORT_0(0u,": Start");

	for( num = 0; num < DTUNE_MAX_NUM_OF_HANDLES; num++ )
	{
		if( DTUNE_REQUEST_ID_ILLEGAL == DTuneStore[ num ].request_id )
			continue;
		if( DTuneStore[ num ].job_handle == job_handle )
		{
            *ppDTunee_store = &DTuneStore[ num ];
			stat = X_OK;
			break;
		}
	}

	return stat;
}
#ifdef PSC_DEBUG_ON
/*---------------------------------------------------------------------------*/
PRVFUNC char *DTuneState2Str(_in_ DTUNE_STATE state)
/*!<
  \Description: convert DTune FSM state to string
  \Parameters:
      \- state : current state
  \Returns: pointer to string
\*---------------------------------------------------------------------------*/
{
	char	*ret = "E_DTUNE_INT_STATE_NONE";
    int		i, num_entries = XELEMENTS(DTuneEntries);

	if( FSM_ILLEGAL_STATE == state )
	{
	    return "__________________FSM_ILLEGAL_STATE";
	}

    for( i = 0; i < num_entries; i++ )
	{
		if( DTuneEntries[ i ].state == state )
		{
			ret = DTuneEntries[ i ].state_str;
			break;
		}
    }
    return ret;
}

/*---------------------------------------------------------------------------*/
PRVFUNC char *DTuneInput2Str(_in_ DTUNE_INPUT input)
/*!<
  \Description: convert DTune FSM input to string
  \Parameters:
      \- input : current input
  \Returns: pointer to string
\*---------------------------------------------------------------------------*/
{
	char	*ret = "E_DTUNE_INPUT_NONE";
    int		i, num_entries = XELEMENTS(DTuneEntries);

    for( i = 0; i < num_entries; i++ )
	{
		if( DTuneEntries[ i ].input == input )
		{
			ret = DTuneEntries[ i ].input_str;
			break;
		}
    }
    return ret;
}
#endif /* PSC_DEBUG_ON */
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTuneNotifyClient(_in_ XUSHORT msg_event,
                                 _in_ DTUNE_STORE *pDTune_store)
/*!<
  \Description: notify client
  \Parameters:
	\- msg_event
	\- pDTune_store
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneNotifyClient")
	XSTATUS						stat = X_OK;
	char						format[] = "send %s Xconn = 0x%08X reason = 0x%08X";
	XCLIENT_NOTIFY_FILTER_DATA	notify_filter_data;

	stat = DTuneGetFatalError();
	if( X_OK != stat )
	{
		return X_ERROR;
	}
    
	if(format[0] != '\0')
		stat = X_OK;

	switch( msg_event )
	{
	case E_XPVR_NOTIFY_START_DTUNE:
		XDEBUG_LOW_REPORT_3(0u, format, "E_XPVR_NOTIFY_START_DTUNE", pDTune_store->xconn, pDTune_store->reason );
		break;
	case E_XPVR_NOTIFY_STOP_DTUNE:
		XDEBUG_LOW_REPORT_3(0u, format, "E_XPVR_NOTIFY_STOP_DTUNE", pDTune_store->xconn, pDTune_store->reason );
		break;
	case E_XPVR_NOTIFY_DESTROYED_DTUNE:
		XDEBUG_LOW_REPORT_3(0u, format, "E_XPVR_NOTIFY_DESTROYED_DTUNE", pDTune_store->xconn, pDTune_store->reason );
		break;
	case E_XPVR_NOTIFY_DTUNE_SNATCHED:
		XDEBUG_LOW_REPORT_3(0u, format, "E_XPVR_NOTIFY_DTUNE_SNATCHED", pDTune_store->xconn, pDTune_store->reason );
		break;
	case E_XPVR_NOTIFY_ERR_DTUNE:
		XDEBUG_LOW_REPORT_3(0u, format, "E_XPVR_NOTIFY_ERR_DTUNE", pDTune_store->xconn, pDTune_store->reason );
		break;
	case E_XPVR_NOTIFY_WARN_DTUNE:
		XDEBUG_LOW_REPORT_3(0u, format, "E_XPVR_NOTIFY_WARN_DTUNE", pDTune_store->xconn, pDTune_store->reason );
		break;
	default:
		XDEBUG_ASSERT_ZERO( "Illegal Notification!" );
		break;
	}

	if( stat == X_OK )
	{
		notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_UNDEF;
		stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID,
										XCLIENT_ILLEGAL_ID,
										msg_event,
										pDTune_store->xconn,
										pDTune_store->reason,
										&notify_filter_data);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTuneGetUniqueID( _out_ XULONG *pID )
/*!<
  \Description: generate unique ID.
  \Parameters:
      \- pID  : pointer to ID store
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneGetUniqueID")
	/* running counter for unique store ids */
	static XULONG last_request_id = DTUNE_REQUEST_ID_ILLEGAL;
	
	XDEBUG_HIGH_REPORT_0(0u,": Start");
	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pID );

	last_request_id++;
	if( DTUNE_REQUEST_ID_ILLEGAL == last_request_id )
	{
		XDEBUG_LOW_REPORT_0(0u, "Next RequestID loop started!" );
		last_request_id++;
	}
	*pID = last_request_id;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS DTuneNumAllocatedStores( _out_ XULONG *pNum )
/*!<
  \Description: Get number of really allocated DTune stores
  \Parameters:
      \- pNum : pointer to result
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneNumAllocatedStores")
	XUSHORT	num = 0;

	XDEBUG_HIGH_REPORT_0(0u,": Start");
	/* check if parameters are legal */
	XDEBUG_ASSERT( XNULL != pNum );

	*pNum = 0;
	for( num = 0; num < DTUNE_MAX_NUM_OF_HANDLES; num++ )
	{
		if( DTUNE_REQUEST_ID_ILLEGAL == DTuneStore[ num ].request_id )
			continue;
		(*pNum)++;
	}

	return DTuneGetFatalError(); /* X_OK */
}
#if 0
/*===========================================================================*/
PRVFUNC XSTATUS DTuneLocatorIsSame(	_in_ const XLOCATOR	*pFirst_locator,
									_in_ const XLOCATOR	*pSecond_locator,
									_out_ XBOOL			*pIs_same ) /* add to verify reques hmm... */
/*!<
  \Description: Analogue of function XMW_LOCATOR_IsSame(...) -- check if both
	locators are the same. Corrects a mistake if the pFirst_locator is equal
	to XNULL.
  \Parameters:
      \- pFirst_locator : first locator
      \- pSecond_locator : second locator
      \- pIs_same : XTRUE if both locators are the same, XFALSE if not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC("DTuneLocatorIsSame")

	XSTATUS stat = XSTATUS_OK;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */
	
	XDEBUG_HIGH_REPORT_0(0u,": Start");

	if( XNULL == pFirst_locator )
	{
		*pIs_same = ( XNULL == pSecond_locator ) ? XTRUE : XFALSE;
		return X_OK;
	}
	
	TYPE2STR_EAPI_XLOCATOR(pFirst_locator, src_str);
	TYPE2STR_EAPI_XLOCATOR(pSecond_locator, dest_str);
	XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

	stat = XMW_LOCATOR_IsSame( pFirst_locator, pSecond_locator, pIs_same );

	XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(*pIs_same));

	return stat;
}
#endif
/*===========================================================================*/
PRVFUNC XSTATUS DTuneSendFSMInput(	DTUNE_HANDLE	hDTune,
									DTUNE_INPUT		fsm_input,
									XBOOL			is_async )
/*!<
  \Description: Handles input to the FSM of the DTUNE session.
  \Parameters:
    \- hDTune : DTUNE handle
    \- fsm_input : the input for the program
    \- is_async : whether to forward the message in a synchronous way or via a message call.
  \Returns: X_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("DTuneSendFSMInput")
	XSTATUS			stat = X_OK;
	XMSG			msg; /* message to be sent in case of asynchronous handling */
	DTUNE_STORE*	pDTuneStore = NULL;

	XDEBUG_HIGH_REPORT_0(0u, "Start" );

	stat = DTuneFindStore( hDTune, &pDTuneStore );
	if( stat == X_OK )
	{
		if( XTRUE == is_async )
		{
			/* send message to handle state transitions */
			DTUNE_MSG_TYPE((&msg)) = (XUSHORT)(E_DTUNE_INTERNAL_MSG_TYPE_INPUT);
			DTUNE_MSG_INPUT((&msg)) = (XCHAR)(fsm_input);
			DTUNE_MSG_HANDLE((&msg)) = (XSHORT)(hDTune);

			/* send the message */
			if( stat == X_OK )
			{
				msg.XCLASS = PSC_MSG_CLASS;
                stat = XTV_SendMessage( &msg );
                SendedInternalMsg++;
				XDEBUG_LOW_REPORT_4(0u, "DTUNE Input %s ( UniqueID = %d ) for hDTune 0x%08X asynchronous sended. %s",
								DTuneInput2Str( fsm_input ),
								(XUCHAR)SendedInternalMsg,
								hDTune,
								TYPE2STR_XStatus( stat ) );
			}
		}
		else
		{
			if( stat == X_OK )
			{
				XDEBUG_LOW_REPORT_2(0u, "DTUNE Input %s for hDTune 0x%08X synchronous call.",
								DTuneInput2Str( fsm_input ),
								hDTune );
				stat = FSM_Input( pDTuneStore->fsm, (XUSHORT)fsm_input );
				/* TODO: remove when corrected in fsm.c */
				stat = ( X_OK != stat ) ? X_ERROR : pDTuneStore->return_status;
				XDEBUG_LOW_REPORT_2(0u, "TUNE Input %s the synchronous call has returned %s",
								DTuneInput2Str( fsm_input ),
								TYPE2STR_XStatus( stat ) );
			}
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_3(0u, "Error find store for hDTune 0x%08X ( input %s not sended ) %s",
						hDTune,
						DTuneInput2Str( fsm_input ),
						TYPE2STR_XStatus( stat ) );
	}
	return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DTuneGetFatalError(void)
/*!<
\Description: Wrapper to PSC_GetFatalError(...).
\Parameters:
\Returns: XSTATUS_OK on successful completion
other XSTATUS value if error occured
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC("DTuneGetFatalError")
    XSTATUS stat = X_OK;

	stat = PSC_GetFatalError();
	if( X_OK != stat )
	{
		XDEBUG_WARNING_1(0u,"PSC Fatal Error = %d", stat );
	}
    return stat;
}

/*===========================================================================*/
PRVFUNC XSTATUS DtuneGetXPVRDtuneStatus( _in_ DTUNE_HANDLE dtune_handle, _out_ XPVR_DTUNE_STATUS *pDtune_status )
{
	XDEBUG_DEFINE_FUNC("DtuneGetXPVRDtuneStatus")
	XSTATUS		stat;
	/* not DTUNE_INTERNAL_STATE !!! state FSM -- XUSHORT */
	XUSHORT		internal_state = E_DTUNE_STATE_NONE;
	DTUNE_STORE	*pDtune_store;
	
	XDEBUG_HIGH_REPORT_0(0u,": Start");
	stat = DTuneGetFatalError();

	XDEBUG_ASSERT( XNULL != pDtune_status );
	stat = DTuneFindStore( dtune_handle, &pDtune_store );
	if( X_OK == stat )
	{
		stat = FSM_GetState( pDtune_store->fsm, &internal_state );
	}
	else
	{
		stat = XSTATUS_PARAM_ERROR;
	}

	switch( internal_state )
	{
	case E_DTUNE_STATE_NONE:
		*pDtune_status = XPVR_DTUNE_STATUS_UNDEF;
		break;
	case E_DTUNE_STATE_START:
	case E_DTUNE_STATE_ALLOCATE_RESOURCES:
		*pDtune_status = XPVR_DTUNE_STATUS_STARTING;
		break;
	case E_DTUNE_STATE_WAIT_RCM_RETRY:
		*pDtune_status = XPVR_DTUNE_STATUS_WAIT_RCM_RETRY;
		break;

	case E_DTUNE_STATE_CONFIGURE:
	case E_DTUNE_STATE_WAIT_RUNNING:
	case E_DTUNE_STATE_RUNNING:
	/*case E_DTUNE_STATE_DEGRADED:*/
		*pDtune_status = XPVR_DTUNE_STATUS_RUNNING;
		break;

	case E_DTUNE_STATE_WAIT_STOP:
	case E_DTUNE_STATE_STOPPED:
		*pDtune_status = XPVR_DTUNE_STATUS_STOPPED;
		break;

	case E_DTUNE_STATE_DESTROY:
		*pDtune_status = XPVR_DTUNE_STATUS_DESTROY;
		break;

	case E_DTUNE_STATE_LAST:
	default:
		XDEBUG_ASSERT_ZERO( "Illegal DTUNE_INTERNAL_STATE" );
		stat = XSTATUS_ERROR;
		break;
	}
	
	return stat;
}
#else /* XTVSER_FEATURE_DTUNE */
PUBFUNC XSTATUS DTUNE_Init( void )
{
	return X_OK;
}

PUBFUNC XSTATUS DTUNE_Term( void )
{
	return X_OK;
}

PUBFUNC XSTATUS DTUNE_Notify( _in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData )
{
    UNUSED_ARG(event)
    UNUSED_ARG(*pEventData)
	return X_OK;
}

PUBFUNC XSTATUS DTUNE_DebugDisplay(void)
{
	return X_OK;
}

PUBFUNC XSTATUS DTUNE_FindByXcon(	_in_ XCONNECTION	xconn,
									_out_ DTUNE_HANDLE	*pDTune_handle )
{
	*pDTune_handle = DTUNE_HANDLE_ILLEGAL;
    UNUSED_ARG(xconn)
	return X_OK;
}

PUBFUNC XSTATUS DTUNE_GetInfo(	_in_ DTUNE_HANDLE		hDTune,
								_in_ DTUNE_GET_PARAM	param,
								_in_out_ size_t			*pSize_of_result,
								_out_ void				*pResult )
{
	XDEBUG_DEFINE_FUNC("DTUNE_GetInfo")

    UNUSED_ARG(hDTune)
    UNUSED_ARG(param)
    UNUSED_ARG(*pSize_of_result)
    (*((XULONG*)pResult)) = (XULONG)GENERAL_ERROR;
	XDEBUG_ASSERT_ZERO( "Not implemented!" );
	return X_ERROR;
}

PUBFUNC XSTATUS DTUNE_RcmInstruction( _in_ PSC_RCM_JOB_HANDLE job_handle,
									 _in_ DTUNE_RCM_INSTRUCTION instr )
{
	XDEBUG_DEFINE_FUNC("DTUNE_RcmInstruction")

    UNUSED_ARG(job_handle)
    UNUSED_ARG(instr)
	XDEBUG_ASSERT_ZERO( "Not implemented!" );
	return X_ERROR;
}

PUBFUNC XSTATUS DTUNE_ReceiveMessage( _in_ XMSG *pMsg )
{
	XDEBUG_DEFINE_FUNC("DTUNE_ReceiveMessage")

    UNUSED_ARG(*pMsg)
	XDEBUG_ASSERT_ZERO( "Not implemented!" );
	return X_ERROR;
}

PUBFUNC XSTATUS DTUNE_Start( _in_ XLOCATOR		*pSrc,
							_in_ E_JOB_PRIORITY	priority,
							_out_ DTUNE_HANDLE	*pDTune_handle )
{
	XDEBUG_DEFINE_FUNC("DTUNE_Start")

    UNUSED_ARG(*pSrc)
    UNUSED_ARG(priority)
    UNUSED_ARG(*pDTune_handle)
	XDEBUG_ASSERT_ZERO( "Not implemented!" );
	return X_ERROR;
}

PUBFUNC XSTATUS DTUNE_Stop( _in_ DTUNE_HANDLE hDTune )
{
	XDEBUG_DEFINE_FUNC("DTUNE_Stop")

    UNUSED_ARG(hDTune)
	XDEBUG_ASSERT_ZERO( "Not implemented!" );
	return X_ERROR;
}

PUBFUNC XSTATUS DTUNE_SetPriority(	_in_ DTUNE_HANDLE	hDTune,
									_in_ E_JOB_PRIORITY	priority )
{
	XDEBUG_DEFINE_FUNC("DTUNE_SetPriority")

    UNUSED_ARG(hDTune)
    UNUSED_ARG(priority)
	XDEBUG_ASSERT_ZERO( "Not implemented!" );
	return X_ERROR;
}


PUBFUNC XSTATUS DTUNE_GetHandles(_in_ int max,
								_in_out_ DTUNE_HANDLE *pBuf,
								_out_ int *pCount )
{
	XDEBUG_DEFINE_FUNC("DTUNE_GetHandles")

    UNUSED_ARG(max)
    UNUSED_ARG(*pBuf)
    UNUSED_ARG(*pCount)
	XDEBUG_ASSERT_ZERO( "Not implemented!" );
	return X_ERROR;
}

PUBFUNC XSTATUS DTUNE_CreateInfoBag( _in_ DTUNE_HANDLE dtune_handle,
									_out_ PBAG_HANDLE *pPbag_handle )
{
	XDEBUG_DEFINE_FUNC("DTUNE_CreateInfoBag")

    UNUSED_ARG(dtune_handle)
    UNUSED_ARG(*pPbag_handle)
	XDEBUG_ASSERT_ZERO( "Not implemented!" );
	return X_ERROR;
}

#endif /* XTVSER_FEATURE_DTUNE */
/* EOF */

