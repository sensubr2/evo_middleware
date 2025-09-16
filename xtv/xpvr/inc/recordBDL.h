/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Record BDL module API

  ===========================================================================
  VSS file:    $Workfile: record_bdl.h $    $Revision:  $
  VSS last change:    $Author:  $    $Date:  $    $Modtime:  $

\*****************************************************************************/


#ifndef _RECORD_BDL_H_
#define _RECORD_BDL_H_


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xpvr_bdl_types.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/* maximal number of CE's in a TE */
#define RECORD_BDL_MAX_CE_NUMBER XPVR_BDL_MAX_CE_NUMBER
/* maximal number of simultaneous TE recording requests */
#define RECORD_BDL_MAX_TE_NUMBER XPVR_BDL_MAX_TE_NUMBER

/* an index into array of RECORD_BDL_TE_SESSIONs */
typedef int XPVR_BDL_SESSION_INDEX;
#define XPVR_BDL_SESSION_INDEX_ILLEGAL	(-1)

/* an index into array of CE's */
typedef int CE_INDEX;
#define CE_INDEX_ILLEGAL (-1)

/* message type passed by record module with RecordBDLNotifyXconnChanged() to recordBDL module 
notifying on change in state of xconn associated with this TE session */
typedef enum _RECORD_BDL_XCONN_STATE {
	RECORD_BDL_XCONN_STATE_NONE = 0,
		RECORD_BDL_XCONN_RUNNING,
		RECORD_BDL_XCONN_STOPPED,
		RECORD_BDL_XCONN_DESTROYED,
		RECORD_BDL_XCONN_ERROR,
		RECORD_BDL_XCONN_STOP_REQ,
		RECORD_BDL_XCONN_CANCEL_REQ,
		RECORD_BDL_XCONN_STATE_LAST
} RECORD_BDL_XCONN_STATE;

static const char* RbdlXConState2String[RECORD_BDL_XCONN_STATE_LAST-RECORD_BDL_XCONN_STATE_NONE+1]=
{
	"RECORD_BDL_XCONN_STATE_NONE",
		"RECORD_BDL_XCONN_RUNNING",
		"RECORD_BDL_XCONN_STOPPED",
		"RECORD_BDL_XCONN_DESTROYED",
		"RECORD_BDL_XCONN_ERROR",
		"RECORD_BDL_XCONN_STOP_REQ",
		"RECORD_BDL_XCONN_CANCEL_REQ",
		"RECORD_BDL_XCONN_STATE_LAST"
};

/* status of xconnection which was initiated by this CE (if any) */
typedef enum CE_XCONN_STATUS_INTERNAL_ {
	CE_XCONN_STATUS_INTERNAL_IDLE = 0, /* if no xconnection was initiated by this CE */
	CE_XCONN_STATUS_INTERNAL_WAIT_RUN, /* Record_Start was called on this CE */
	CE_XCONN_STATUS_INTERNAL_START_FAILED, /* immediate failure of Record_Start */
	CE_XCONN_STATUS_INTERNAL_RUNNING, /* xconnection run successfully on this CE */
	CE_XCONN_STATUS_INTERNAL_FAILED, /* program_error on the xconnection */
	CE_XCONN_STATUS_INTERNAL_NORMAL_STOP, /* xconnection normal stop */
	CE_XCONN_STATUS_INTERNAL_CANCELLED, /* cancel requested on this xconnection */
	/*CE_XCONN_STATUS_INTERNAL_STOPPED,
	CE_XCONN_STATUS_INTERNAL_FAILED,
	CE_XCONN_STATUS_INTERNAL_RELEASED,*/
	CE_XCONN_STATUS_INTERNAL_LAST
} CE_XCONN_STATUS_INTERNAL;

static const char* RbdlXConStatInternal2String[CE_XCONN_STATUS_INTERNAL_LAST-CE_XCONN_STATUS_INTERNAL_IDLE+1]=
{
	"CE_XCONN_STATUS_INTERNAL_IDLE", 
		"CE_XCONN_STATUS_INTERNAL_WAIT_RUN",
		"CE_XCONN_STATUS_INTERNAL_START_FAILED",
		"CE_XCONN_STATUS_INTERNAL_RUNNING",
		"CE_XCONN_STATUS_INTERNAL_FAILED",
		"CE_XCONN_STATUS_INTERNAL_NORMAL_STOP",
		"CE_XCONN_STATUS_INTERNAL_CANCELLED",
		"CE_XCONN_STATUS_INTERNAL_LAST"
};

/* internal structure representing a single CE */
typedef struct _RECORD_BDL_CE{
	XPROGRAM_ID CE_prog_id;
	XULONG CE_content_id;
	XPVR_BDL_CE_AV_CONTENT_STATUS CE_status; /* A/V content aquisition status of this CE (as defined for MS) */
	XPVR_BDLMGR_SESSION_STATUS bdlm_session_status; /* status of session with BDLM for this CE */
	CE_XCONN_STATUS_INTERNAL CE_xconn_status; /* status of xconn opened on this CA (if opened) */	
}RECORD_BDL_CE;

/* internal structure representing a TE session */
typedef struct _RECORD_BDL_TE_SESSION{
	XPVR_BDL_HANDLE xpvr_bdl_record_handle; /* unique number identifying this TE session */
	XPROGRAM_ID TE_prog_id; /* program id of CE that opened this TE session (first)/started xconn? */
	RECORD_HANDLE record_handle; /* record handle (from Record module) for this TE recording */
	XLOCATOR_EVENT locator_event_te; /* special locator event for this TE */
	RECORD_BDL_CE ce_queue[RECORD_BDL_MAX_CE_NUMBER]; /* list of CE's belonging to this TE */
	CE_INDEX xconnection_ce; /* CE that the TE xconnection is established on its prog_id */
	XHANDLE fsm_handle; /* handle for this fsm instance */
	XBOOL is_xconn_running; /* is TE's xconn running */
	XBOOL is_ms_session_open; /* is session with MS open */
	XRECORD_REASON rec_reason; /* Record reason (from Record Module) for this TE recording */
	XPVRNFY_MS_SessionNfy   session_nfy_func; /* session_notify callback function for MS */
    XPVRNFY_MS_ContentEventUpdate ce_update_func; /* event_update callback function for MS */
	void*                      p_user_data; /* private data for callbacks for MS */
}RECORD_BDL_TE_SESSION;

/* Possible state machine inputs */
typedef enum E_RECORD_BDL_INP_ {
    E_RECORD_BDL_INP_NULL,
    E_RECORD_BDL_INP_START_TE_REQ,      /* Initial input to start running the FSM */
	E_RECORD_BDL_INP_STOP_TE_REQ,
	E_RECORD_BDL_INP_ADD_CE,
	E_RECORD_BDL_INP_TE_XCONN_FAILED, /* configuring xcon failed */
	E_RECORD_BDL_INP_TE_RUNNING, /* xcon running and ms session open */
	E_RECORD_BDL_INP_TE_XCONN_STOPPED, /* xcon stopped */
	E_RECORD_BDL_INP_TE_XCONN_RELEASED, /* xcon released */
	E_RECORD_BDL_INP_CE_AQUISITION_STARTED,
	E_RECORD_BDL_INP_CE_AQUISITION_START_FAILED,
	E_RECORD_BDL_INP_START_NEXT_CE_REQ,
	E_RECORD_BDL_INP_ALL_CES_STOPPED, /* all CE's stopped against MS and BDLM */
	E_RECORD_BDL_INP_MS_SESSION_OPENED,
	E_RECORD_BDL_INP_MS_SESSION_CLOSED,
	E_RECORD_BDL_INP_BDLM_OR_MS_SESSION_STATUS_CHANGED, /* got notif. from BDLM that session of a CE stopped/ended */
	E_RECORD_BDL_INP_RECORD_HANDLE_RELEASED, /* record module has released FSM for this TE */
	E_RECORD_BDL_INP_RELEASE_TE_REQ, /* all CE's ended session with BDLM, xcon not running */
	E_RECORD_BDL_INP_LAST
} E_RECORD_BDL_INPUT;

/* Possible state machine states */
typedef enum E_RECORD_BDL_INT_ST_ {
	E_RECORD_BDL_INT_ST_NULL,
	E_RECORD_BDL_INT_ST_WAIT_RUN_TE, /* waiting for two things to complete: 1. xconn running 2. ms session open */
	E_RECORD_BDL_INT_ST_RUNNING_TE, /* 1. xconn running 2. MS session open */
	E_RECORD_BDL_INT_ST_WAIT_AQUISITION_START_CE, /* waiting for callback from MS after request to start CE A/V aquisition */
	E_RECORD_BDL_INT_ST_WAIT_STOP_CES, /* Wait for all CE's to complete: 1.stopped against MS 2.session stopped against BDLM */
	E_RECORD_BDL_INT_ST_WAIT_STOP_TE, /* calls to Record_Stop/send release xcon to record module, waits for xconn stopped & destroy notifications */
	E_RECORD_BDL_INT_ST_WAIT_RELEASE_TE, /* Wait for all CE's to get session ended notif.from BDLM and Record module to release recording */
	E_RECORD_BDL_INT_ST_LAST
} E_RECORD_BDL_INT_STATES;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RecordBDL_Init(void);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RecordBDL_Term(void);
/*!<
  \Description: Terminate module MUST NOT BE CALLED UNDER PSC CONTEXT !!!!!!
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RecordBDL_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS RecordBDL_Start(_in_  XPROGRAM_ID prog_id,
							 _out_ RECORD_HANDLE * pRec_handle);
/*!<
  \Description: Start a recording of a catalog program
  \Parameters:
      \- prog_id : program id of the catalog event to be recorded
      \- pRec_handle : pointer to the returned recording handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

PUBFUNC XSTATUS RecordBDLNotifyXconnChanged(_in_ XPROGRAM_ID prog_id, RECORD_BDL_XCONN_STATE xconn_msg);

/*!<
  \Description: Handles input to the FSM of the recording program.
  \Parameters:
		this - the program to forward input for.
		fsm_input - the input for the program.
		is_async - whether to forward the message in a synchronous way or via a message call.
  \Returns:
\*----------------------------------------------------------------------------*/
/* WARNING: if is_asynch is set to XFALSE this function will change the state of the FSM, so no actions which
 			are state dependant may be done by the calling function after this function has been called. */

PKGFUNC XSTATUS RecordBDLHandleFSMInput(_in_ RECORD_BDL_TE_SESSION * this,
									 _in_ E_RECORD_BDL_INPUT fsm_input, _in_ XBOOL is_async);

PUBFUNC XSTATUS RecordBDL_ReceiveMsg (_in_ XMSG *msg);


/* Updates E_XCATALOG_PROP_INTERNAL_RECORD_STATUS for all CE's of this TE */
PKGFUNC void RecordBDLUpdateCEsInternalRecStatus(_in_ XPROGRAM_ID prog_id, _in_ int value);

/* Notifies RBDL module that record module FSM finished for this TE */
PKGFUNC XSTATUS RecordBDLNotifyTEEnded(_in_ XPROGRAM_ID prog_id);

#endif /* _RECORD_BDL_H_ */
