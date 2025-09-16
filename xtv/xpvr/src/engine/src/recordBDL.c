/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: 			recordBDL.c
  Originated by  	:        	On  : 12/31/2002
  $Version      	:           $$From:                $$By:                 $
  ==============================================================================
  \Implementation Details:
   		This module is responsible for treatment of the recording
 	of BDL events.
\******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
#include "xdebug_ng.h"

#include "pvr_common.h"

/* project include files */

#include "fsm.h"
#include "xinfo.h"
#include "ctlg.h"
#include "xsetup.h"
#include "xutil_disk.h"
#include "event.h"
#include "xsched.h"
#include "xsems.h"
#include "xca.h"
#include "xclient.h"
#include "pscca.h"
#include "pvr.h"
#include "rcm.h"
#include "tv_core.h"
#include "record.h"
#include "live.h"
#include "rb.h"
#include "psc_rcm.h"
#include "pvr_type2str.h"
#include "xutils.h"
#include "xquota.h"
#include "xpvr_bdl_types.h"
#include "xpvr_ms_bdl.h"
#include "xpvr_bdlmgr_bdl.h"
#include "recordBDL.h"
#include "type2str.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/

XDEBUG_DEFINE_VAR(RBDL)
XDEBUG_DEFINE_FILE(__FILE__, RBDL)

#define XCON_RUNNING_AND_MS_OPEN(bdl_session) \
( (bdl_session->is_xconn_running == XTRUE && \
	bdl_session->is_ms_session_open == XTRUE) \
? XTRUE : XFALSE)


#define XPVR_NAME "XPVR"
/******************************************************************************\
  \Constants
\******************************************************************************/
const char *RECORD_BDL_VersionString = XTVSER_VERSION_STRING("RBDL", "0.0.0");


//// For unit test purposes
static XCONNECTION test_xcon=XCONNECTION_INVALID;
static XULONG test_cid=0;
static RECORD_HANDLE test_rec_handle;
static XPVR_BDL_HANDLE test_p_handle=XPVR_BDL_HANDLE_INVALID;
void TEST_ContentEventUpdate (XPVR_BDL_HANDLE handle, XULONG cid, XPVR_BDL_UPDATE_CE update_operation, XI64 *file_size, XUCHAR *file_name);
void TEST_SessionNfy (XPVR_BDL_HANDLE    handle,
				   XBOOL              is_opened,
				   void*              p_user_data,
				   XPVR_BDL_STATUS    status);

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

/*  State transition functions */
PRVFUNC void RecordBDLStartTEXconEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this);
PRVFUNC void RecordBDLMSSessionNfyEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this);
PRVFUNC void RecordBDLTERunningEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this);
PRVFUNC void RecordBDLStopCEsEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this);
PRVFUNC void RecordBDLCheckCEsStoppedEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this);
PRVFUNC void RecordBDLStopTEEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this);
PRVFUNC void RecordBDLWaitTEReleaseEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this);
PRVFUNC void RecordBDLReleaseTEEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this);

/*  Private functions */
PRVFUNC XSTATUS RecordBDLNotifyBDLMSessionState(_in_ RECORD_BDL_TE_SESSION *this, 
										   _in_ CE_INDEX ce_index,
										   _in_ XPVR_BDLMGR_SESSION_ACTION session_action);
PRVFUNC XSTATUS RecordBDLNotifyBDLMContentState(_in_ RECORD_BDL_TE_SESSION *this, 
										   _in_ CE_INDEX ce_index,
										   _in_ XPVR_BDL_CE_AV_CONTENT_STATUS content_status);
PRVFUNC XSTATUS RecordBDLStartXcon(RECORD_BDL_TE_SESSION *this, CE_INDEX ce_index);
PRVFUNC XSTATUS RecordBDLStartCE(RECORD_BDL_TE_SESSION *this, CE_INDEX ce_index);
PRVFUNC XSTATUS RecordBDLStopCE(RECORD_BDL_TE_SESSION *this, CE_INDEX ce_index);
PRVFUNC XSTATUS RecordBDL_GetFileName(_in_ XPROGRAM_ID prog_id, _out_ XUCHAR *file_name);
PRVFUNC XSTATUS RecordBDLUpdateFileSize(RECORD_BDL_TE_SESSION *this_session, CE_INDEX ce_index);
PRVFUNC XSTATUS RecordBDLHandleFinished(_in_out_ RECORD_BDL_CE *this_ce);

/*  RecordBDL objects management functions */
PRVFUNC XSTATUS RecordBDLAllocateNew(_in_ XPROGRAM_ID prog_id,
									_out_ XPVR_BDL_HANDLE *pRecBDLHandle, 
									_out_ XPVR_BDL_SESSION_INDEX *session_index,
									_out_ XBOOL *isNewTE);

PRVFUNC void RecordBDLInitEntry(_in_  RECORD_BDL_TE_SESSION *this);

PKGFUNC XSTATUS RecordBDLFindByProgId(_in_ XPROGRAM_ID prog_id, 
									  _out_ XPVR_BDL_HANDLE *pRecBDLHandle,
									  _out_ XPVR_BDL_SESSION_INDEX *session_ind);

PRVFUNC RECORD_BDL_TE_SESSION *RecordBDLFindByRecordHandle( _in_ RECORD_HANDLE rec_handle,
											_out_ XPVR_BDL_HANDLE *pRecBDLHandle);

PRVFUNC XSTATUS RecordBDLAddCEToQueue(_in_ RECORD_BDL_TE_SESSION *this, 
									  _in_ XPROGRAM_ID prog_id,
									  _out_ CE_INDEX *ce_index);

PKGFUNC RECORD_BDL_TE_SESSION *RecordBDLGetSessionByIndex(_in_  XPVR_BDL_SESSION_INDEX ind);
PKGFUNC RECORD_BDL_TE_SESSION *RecordBDLGetSessionByHandle (_in_  XPVR_BDL_HANDLE handle);
PRVFUNC XSTATUS RecordBDLFindNextCEByContentStatus(_in_ RECORD_BDL_TE_SESSION *this, 
									  _in_ XPVR_BDL_CE_AV_CONTENT_STATUS ce_status, 
									  _out_ CE_INDEX *ce_index);
PRVFUNC XSTATUS RecordBDLFindCEByContentID(_in_ RECORD_BDL_TE_SESSION *this, 
									  _in_ XULONG cid, 
									  _out_ CE_INDEX *ce_index);
PRVFUNC XSTATUS RecordBDLFindNextCEByXconnStatus(_in_ RECORD_BDL_TE_SESSION *this, 
									  _in_ CE_XCONN_STATUS_INTERNAL ce_status, 
									  _out_ CE_INDEX *ce_index);
PRVFUNC XSTATUS RecordBDLFindByLocatorEvent( _in_ XLOCATOR_EVENT *event_ref,
											_out_ XPVR_BDL_HANDLE *pRecBDLHandle,
											_out_ XPVR_BDL_SESSION_INDEX *session_ind);
PRVFUNC XSTATUS RecordBDLGetFreeBDLSessionIndex (_out_ XPVR_BDL_SESSION_INDEX *te_index);
PRVFUNC void RecordBDLAllocateNewBDLHandle(_out_  XPVR_BDL_HANDLE *new_handle);
PRVFUNC XSTATUS RecordBDLFindCEByProgID(_in_ RECORD_BDL_TE_SESSION *this, 
									  _in_ XPROGRAM_ID prog_id, 
									  _out_ CE_INDEX *ce_index);
PUBFUNC void RecordBDLTest(_in_ XULONG test_number);

extern PKGFUNC XSTATUS RecordSendMessage(_in_  XMSG *pMsg);
extern PKGFUNC XSTATUS RecordGetFromRecordHandle( _in_ RECORD_HANDLE rec_handle,
											_out_ RECORD_PROG **ppRecord_prog);
extern PKGFUNC XSTATUS RecordLock(void);
extern PKGFUNC XSTATUS RecordUnlock(void);
extern PKGFUNC XSTATUS RecordGetCatalogHandle(_out_ XCATHANDLE *pCat_handle);

const char* RBDL_XConStateName(RECORD_BDL_XCONN_STATE xconn_state);
const char* RBDL_XConStatInternalName(CE_XCONN_STATUS_INTERNAL xconn_stat);
const char* RBDL_CEAVContentStatusName(XPVR_BDL_CE_AV_CONTENT_STATUS ce_stat);
const char* RBDL_UpdateCEActionName(XPVR_BDL_UPDATE_CE ce_action);
const char* RBDL_BDLMSessionActionName(XPVR_BDLMGR_SESSION_ACTION bdlm_session_action);
const char* RBDL_BDLMSessionStatusName(XPVR_BDLMGR_SESSION_STATUS bdlm_session_status);
const char* RBDL_CEStatusName(XPVR_BDLMGR_CE_RECORDING_STATUS ce_stat);

/******************************************************************************\
  \Variables
\******************************************************************************/

static FSM_ENTRY RecordBDLEntries[] = {

    E(  FSM_ALL_STATES,                 		/* state */
        E_RECORD_BDL_INP_STOP_TE_REQ,                 	/* input */
        E_RECORD_BDL_INT_ST_WAIT_STOP_CES,   			/* new state */
        (FSM_ACTION)RecordBDLStopCEsEntryAction ),      /* action */

	E(  E_RECORD_BDL_INT_ST_WAIT_STOP_TE,                 		/* state */
        E_RECORD_BDL_INP_STOP_TE_REQ,                 	/* input */
        E_RECORD_BDL_INT_ST_WAIT_STOP_TE,   			/* new state */
        (FSM_ACTION)RecordBDLCheckCEsStoppedEntryAction ),      /* action */

	E(  FSM_ALL_STATES,                 		/* state */
        E_RECORD_BDL_INP_MS_SESSION_CLOSED,                 	/* input */
        E_RECORD_BDL_INT_ST_WAIT_RUN_TE,  			/* new state */
        (FSM_ACTION)RecordBDLMSSessionNfyEntryAction),   /* action */

    E(  E_RECORD_BDL_INT_ST_NULL,   				/* state */
        E_RECORD_BDL_INP_START_TE_REQ,  			 			/* input */
        E_RECORD_BDL_INT_ST_WAIT_RUN_TE,				/* new state */
        (FSM_ACTION)XNULL),       /* action */

	E(  E_RECORD_BDL_INT_ST_WAIT_RUN_TE,   				/* state */
        E_RECORD_BDL_INP_TE_XCONN_FAILED,  			 		/* input */
        E_RECORD_BDL_INT_ST_WAIT_RUN_TE,					/* new state */
        (FSM_ACTION)RecordBDLStartTEXconEntryAction ),       				/* action */

	E(  E_RECORD_BDL_INT_ST_WAIT_RUN_TE,   				/* state */
        E_RECORD_BDL_INP_MS_SESSION_OPENED,  			 		/* input */
        E_RECORD_BDL_INT_ST_WAIT_RUN_TE,					/* new state */
        (FSM_ACTION)RecordBDLMSSessionNfyEntryAction ),       				/* action */

	E(  E_RECORD_BDL_INT_ST_WAIT_RUN_TE,   				/* state */
        E_RECORD_BDL_INP_TE_RUNNING,  			 		/* input */
        E_RECORD_BDL_INT_ST_RUNNING_TE,					/* new state */
        (FSM_ACTION)RecordBDLTERunningEntryAction ),       				/* action */

	E(  E_RECORD_BDL_INT_ST_RUNNING_TE,   				/* state */
        E_RECORD_BDL_INP_ADD_CE,  			 			/* input */
        E_RECORD_BDL_INT_ST_RUNNING_TE,				/* new state */
        (FSM_ACTION)RecordBDLTERunningEntryAction),       /* action */

	E(  E_RECORD_BDL_INT_ST_RUNNING_TE,   				/* state */
        E_RECORD_BDL_INP_START_NEXT_CE_REQ,  			 			/* input */
        E_RECORD_BDL_INT_ST_WAIT_AQUISITION_START_CE,				/* new state */
        (FSM_ACTION)XNULL),       /* action */

	E(  E_RECORD_BDL_INT_ST_WAIT_AQUISITION_START_CE,   				/* state */
        E_RECORD_BDL_INP_CE_AQUISITION_STARTED,  			 			/* input */
        E_RECORD_BDL_INT_ST_RUNNING_TE,				/* new state */
        (FSM_ACTION)RecordBDLTERunningEntryAction),       /* action */

	E(  E_RECORD_BDL_INT_ST_WAIT_AQUISITION_START_CE,   				/* state */
        E_RECORD_BDL_INP_CE_AQUISITION_START_FAILED,  			 			/* input */
        E_RECORD_BDL_INT_ST_RUNNING_TE,				/* new state */
        (FSM_ACTION)RecordBDLTERunningEntryAction),       /* action */
		
	E(  E_RECORD_BDL_INT_ST_WAIT_RUN_TE,                 		/* state */
        E_RECORD_BDL_INP_BDLM_OR_MS_SESSION_STATUS_CHANGED,             	/* input */
        E_RECORD_BDL_INT_ST_WAIT_RUN_TE,   			/* new state */
        (FSM_ACTION)RecordBDLCheckCEsStoppedEntryAction),      /* action */

	E(  E_RECORD_BDL_INT_ST_RUNNING_TE,                 		/* state */
        E_RECORD_BDL_INP_BDLM_OR_MS_SESSION_STATUS_CHANGED,             	/* input */
        E_RECORD_BDL_INT_ST_RUNNING_TE,   			/* new state */
        (FSM_ACTION)RecordBDLCheckCEsStoppedEntryAction),      /* action */

	E(  E_RECORD_BDL_INT_ST_WAIT_AQUISITION_START_CE,                 		/* state */
        E_RECORD_BDL_INP_BDLM_OR_MS_SESSION_STATUS_CHANGED,             	/* input */
        E_RECORD_BDL_INT_ST_WAIT_AQUISITION_START_CE,   			/* new state */
        (FSM_ACTION)RecordBDLCheckCEsStoppedEntryAction),      /* action */

	E(  E_RECORD_BDL_INT_ST_WAIT_STOP_CES,                 		/* state */
        E_RECORD_BDL_INP_BDLM_OR_MS_SESSION_STATUS_CHANGED,                 	/* input */
        E_RECORD_BDL_INT_ST_WAIT_STOP_CES,   			/* new state */
        (FSM_ACTION)RecordBDLStopCEsEntryAction ),      /* action */

	E(  FSM_ALL_STATES				,   				/* state */
        E_RECORD_BDL_INP_ALL_CES_STOPPED,  			 			/* input */
        E_RECORD_BDL_INT_ST_WAIT_STOP_TE,				/* new state */
        (FSM_ACTION)RecordBDLStopTEEntryAction),       /* action */

	E(  E_RECORD_BDL_INT_ST_WAIT_STOP_TE,   				/* state */
        E_RECORD_BDL_INP_TE_XCONN_STOPPED,  			 			/* input */
        E_RECORD_BDL_INT_ST_WAIT_STOP_TE,				/* new state */
        (FSM_ACTION)XNULL),       /* action */

		E(  E_RECORD_BDL_INT_ST_WAIT_STOP_TE,   				/* state */
        E_RECORD_BDL_INP_TE_XCONN_RELEASED,  			 			/* input */
        E_RECORD_BDL_INT_ST_WAIT_RELEASE_TE,				/* new state */
        (FSM_ACTION)RecordBDLWaitTEReleaseEntryAction),       /* action */
		
		E(  E_RECORD_BDL_INT_ST_WAIT_RELEASE_TE,   				/* state */
        E_RECORD_BDL_INP_RECORD_HANDLE_RELEASED,  			 			/* input */
        E_RECORD_BDL_INT_ST_WAIT_RELEASE_TE,				/* new state */
        (FSM_ACTION)RecordBDLWaitTEReleaseEntryAction),       /* action */

		E(  E_RECORD_BDL_INT_ST_WAIT_RELEASE_TE,   				/* state */
        E_RECORD_BDL_INP_BDLM_OR_MS_SESSION_STATUS_CHANGED, 	/* input */
        E_RECORD_BDL_INT_ST_WAIT_RELEASE_TE,				/* new state */
        (FSM_ACTION)RecordBDLWaitTEReleaseEntryAction),       /* action */

		E(  E_RECORD_BDL_INT_ST_WAIT_RELEASE_TE,   				/* state */
        E_RECORD_BDL_INP_RELEASE_TE_REQ,  			 			/* input */
        E_RECORD_BDL_INT_ST_NULL,				/* new state */
        (FSM_ACTION)RecordBDLReleaseTEEntryAction),       /* action */

		E(  E_RECORD_BDL_INT_ST_WAIT_STOP_CES,                 		/* state */
        E_RECORD_BDL_INP_MS_SESSION_CLOSED,                 	/* input */
        E_RECORD_BDL_INT_ST_WAIT_STOP_CES,  			/* new state */
        (FSM_ACTION)RecordBDLMSSessionNfyEntryAction),   /* action */

		E(  E_RECORD_BDL_INT_ST_WAIT_STOP_TE,                 		/* state */
        E_RECORD_BDL_INP_MS_SESSION_CLOSED,                 	/* input */
        E_RECORD_BDL_INT_ST_WAIT_STOP_TE,  			/* new state */
        (FSM_ACTION)RecordBDLMSSessionNfyEntryAction),   /* action */

		E(  E_RECORD_BDL_INT_ST_WAIT_RELEASE_TE,                 		/* state */
        E_RECORD_BDL_INP_MS_SESSION_CLOSED,                 	/* input */
        E_RECORD_BDL_INT_ST_WAIT_RELEASE_TE,  			/* new state */
        (FSM_ACTION)RecordBDLMSSessionNfyEntryAction),   /* action */

};

/* Stores currently recording TE's */
static RECORD_BDL_TE_SESSION RecordBDLEvents[RECORD_BDL_MAX_TE_NUMBER];
/* callback functions to BDLManager */
static XPVR_BDLMGR_ContentStatusNfy xpvr_bdlmgr_clbck_content_stat_nfy_func=NULL;
static XPVR_BDLMGR_SessionNfy xpvr_bdlmgr_clbck_session_nfy_func=NULL;
static XPVR_BDLMGR_IsAVContentCompleted xpvr_bdlmgr_clbck_is_av_completed_func=NULL;
static XPVR_BDLMGR_GetCERecordingStatus xpvr_bdlmgr_clbck_get_ce_rec_status_func=NULL;

static const char* RbdlCEAVContentStat2String[XPVR_BDL_CE_AV_CONTENT_STATUS_LAST-XPVR_BDL_CE_AV_CONTENT_STATUS_INVALID+1]=
{
	"XPVR_BDL_CE_AV_CONTENT_STATUS_INVALID",
		"XPVR_BDL_CE_AV_CONTENT_STATUS_STARTING",
		"XPVR_BDL_CE_AV_CONTENT_STATUS_STARTED", 
		"XPVR_BDL_CE_AV_CONTENT_STATUS_COMPLETED",
		"XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPING", 
		"XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPED",  
		"XPVR_BDL_CE_AV_CONTENT_STATUS_ERROR",    
		"XPVR_BDL_CE_AV_CONTENT_STATUS_LAST"      
};

static const char* RbdlUpdateCEAction2String[XPVR_BDL_UPDATE_CE_LAST-XPVR_BDL_UPDATE_CE_INVALID+1]=
{
   "XPVR_BDL_UPDATE_CE_INVALID",
    "XPVR_BDL_UPDATE_CE_ADD",
    "XPVR_BDL_UPDATE_CE_REMOVE",
    "XPVR_BDL_UPDATE_CE_LAST"
};

static const char* RbdlBDLMSessionAction2String[XPVR_BDLMGR_SESSION_ACTION_LAST-XPVR_BDLMGR_SESSION_ACTION_NONE+1]=
{
	"XPVR_BDLMGR_SESSION_ACTION_NONE",
		"XPVR_BDLMGR_SESSION_ACTION_PREPARE",
		"XPVR_BDLMGR_SESSION_ACTION_FAIL",
		"XPVR_BDLMGR_SESSION_ACTION_OPEN",
		"XPVR_BDLMGR_SESSION_ACTION_CLOSE",
		"XPVR_BDLMGR_SESSION_ACTION_SUSPEND",
		"XPVR_BDLMGR_SESSION_ACTION_RESUME",
		"XPVR_BDLMGR_SESSION_ACTION_LAST"
};

static const char* RbdlBDLMSessionStatus2String[XPVR_BDLMGR_SESSION_STATUS_LAST-XPVR_BDLMGR_SESSION_STATUS_NONE+1]=
{
		"XPVR_BDLMGR_SESSION_STATUS_NONE",
		"XPVR_BDLMGR_SESSION_STATUS_PREPARED",
		"XPVR_BDLMGR_SESSION_STATUS_OPENED",
		"XPVR_BDLMGR_SESSION_STATUS_CLOSING",
		"XPVR_BDLMGR_SESSION_STATUS_CLOSED", 
		"XPVR_BDLMGR_SESSION_STATUS_ENDED", 
		"XPVR_BDLMGR_SESSION_STATUS_SUSPENDED",
		"XPVR_BDLMGR_SESSION_STATUS_RESUMED", 
		"XPVR_BDLMGR_SESSION_STATUS_LAST"
};

static const char* RbdlCEStatus2String[XPVR_BDLMGR_CE_RECORDING_STATUS_LAST-XPVR_BDLMGR_CE_RECORDING_STATUS_NONE+1]=
{
		"XPVR_BDLMGR_CE_RECORDING_STATUS_NONE",
		"XPVR_BDLMGR_CE_RECORDING_STATUS_SUCCESSFUL",
		"XPVR_BDLMGR_CE_RECORDING_STATUS_PARTIAL",
		"XPVR_BDLMGR_CE_RECORDING_STATUS_FAILED",
		"XPVR_BDLMGR_CE_RECORDING_STATUS_SUSPENDED",
		"XPVR_BDLMGR_CE_RECORDING_STATUS_LAST"
};



/******************************************************************************\
  \Functions bodies
\******************************************************************************/

const char* RBDL_XConStateName(RECORD_BDL_XCONN_STATE xconn_state)
{
    if((xconn_state <= RECORD_BDL_XCONN_STATE_NONE)||(xconn_state >= RECORD_BDL_XCONN_STATE_LAST))
		return RbdlXConState2String[RECORD_BDL_XCONN_STATE_NONE];
	
	return RbdlXConState2String[xconn_state];
}

const char* RBDL_XConStatInternalName(CE_XCONN_STATUS_INTERNAL xconn_stat)
{
    if((xconn_stat <= CE_XCONN_STATUS_INTERNAL_IDLE)||(xconn_stat >= CE_XCONN_STATUS_INTERNAL_LAST))
		return RbdlXConStatInternal2String[CE_XCONN_STATUS_INTERNAL_IDLE];
	
	return RbdlXConStatInternal2String[xconn_stat];
}

const char* RBDL_CEAVContentStatusName(XPVR_BDL_CE_AV_CONTENT_STATUS ce_stat)
{
    if((ce_stat <= XPVR_BDL_CE_AV_CONTENT_STATUS_INVALID)||(ce_stat >= XPVR_BDL_CE_AV_CONTENT_STATUS_LAST))
		return RbdlCEAVContentStat2String[XPVR_BDL_CE_AV_CONTENT_STATUS_INVALID];
	
	return RbdlCEAVContentStat2String[ce_stat];
}

const char* RBDL_UpdateCEActionName(XPVR_BDL_UPDATE_CE ce_action)
{
    if((ce_action <= XPVR_BDL_UPDATE_CE_INVALID)||(ce_action >= XPVR_BDL_UPDATE_CE_LAST))
		return RbdlUpdateCEAction2String[XPVR_BDL_UPDATE_CE_INVALID];
	
	return RbdlUpdateCEAction2String[ce_action];
}

const char* RBDL_BDLMSessionActionName(XPVR_BDLMGR_SESSION_ACTION bdlm_session_action)
{
    if((bdlm_session_action <= XPVR_BDLMGR_SESSION_ACTION_NONE)||(bdlm_session_action >= XPVR_BDLMGR_SESSION_ACTION_LAST))
		return RbdlBDLMSessionAction2String[XPVR_BDLMGR_SESSION_ACTION_NONE];
	
	return RbdlBDLMSessionAction2String[bdlm_session_action];
}

const char* RBDL_BDLMSessionStatusName(XPVR_BDLMGR_SESSION_STATUS bdlm_session_status)
{
    if((bdlm_session_status <= XPVR_BDLMGR_SESSION_STATUS_NONE)||(bdlm_session_status >= XPVR_BDLMGR_SESSION_STATUS_LAST))
		return RbdlBDLMSessionStatus2String[XPVR_BDLMGR_SESSION_STATUS_NONE];
	
	return RbdlBDLMSessionStatus2String[bdlm_session_status];
}

const char* RBDL_CEStatusName(XPVR_BDLMGR_CE_RECORDING_STATUS ce_stat)
{
    if((ce_stat <= XPVR_BDLMGR_CE_RECORDING_STATUS_NONE)||(ce_stat >= XPVR_BDLMGR_CE_RECORDING_STATUS_LAST))
		return RbdlCEStatus2String[XPVR_BDLMGR_CE_RECORDING_STATUS_NONE];
	
	return RbdlCEStatus2String[ce_stat];
}


PUBFUNC void RecordBDLTest(_in_ XULONG test_number)
{
	XDEBUG_DEFINE_FUNC(RecordBDLTest)

	XDEBUG_LOW_REPORT_1( 0u,"Start. test_number=%d \n", test_number);

	switch(test_number) {
	case 1:
		//XPVR_BDL_OpenSession(test_xcon, TEST_SessionNfy, TEST_ContentEventUpdate, (void *)NULL);
		break;
	case 2:
		//XPVR_BDL_MS_CloseSession(test_p_handle);
		break;
	case 3:
		XPVR_BDL_MS_NotifyCeStatus(test_p_handle, test_cid, XPVR_BDL_CE_AV_CONTENT_STATUS_STARTED);
		break;
	case 4:
		XPVR_BDL_MS_NotifyCeStatus(test_p_handle, test_cid, XPVR_BDL_CE_AV_CONTENT_STATUS_COMPLETED);
		break;
	case 5:
		XPVR_BDL_MS_NotifyCeStatus(test_p_handle, test_cid, XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPED);
		break;
	case 6:
		XPVR_BDL_MS_CloseSession(test_p_handle);
		break;
	case 7:
		XPVR_BDL_MS_NotifyCeStatus(test_p_handle, test_cid, XPVR_BDL_CE_AV_CONTENT_STATUS_ERROR);
		break;
	default:
		break;
	}

}
void TEST_ContentEventUpdate (XPVR_BDL_HANDLE handle, XULONG cid, XPVR_BDL_UPDATE_CE update_operation, XI64 *file_size, XUCHAR *file_name)
{
	XDEBUG_DEFINE_FUNC(TEST_ContentEventUpdate)
	XDEBUG_LOW_REPORT_0( 0u,"Start.");
}
void TEST_SessionNfy (XPVR_BDL_HANDLE    handle,
				   XBOOL              is_opened,
				   void*              p_user_data,
				   XPVR_BDL_STATUS    status)
{
	XDEBUG_DEFINE_FUNC(TEST_SessionNfy)
	XDEBUG_LOW_REPORT_0( 0u,"Start.");
}

/*----------------------------------------------------------------------------*\
  External APIs
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS RecordBDL_Init(void)
{
	XDEBUG_DEFINE_FUNC(RecordBDL_Init)

  	XSTATUS		stat = X_OK;
  	FSM_INIT	init;              /* FSM initialization structure */
  	int			i = 0;

	XDEBUG_REGISTER(RBDL, XTRUE, NORMAL_DEBUG, RECORD_BDL_VersionString, (XDEBUG_UNIT_TEST)RecordBDLTest);

	XDEBUG_LOW_REPORT_0( 0u,"Start.");

  	/* initialize fields to null values */
  	memset(RecordBDLEvents, 0, sizeof(RECORD_BDL_TE_SESSION) * RECORD_BDL_MAX_TE_NUMBER);

  	for (i = 0; i < RECORD_BDL_MAX_TE_NUMBER; i++) {
  		/* create an associated finite state machine per item */
  		memset( &init, 0, sizeof(FSM_INIT));

  		init.num_entries  = XELEMENTS(RecordBDLEntries);
  		init.entries      = RecordBDLEntries;
  		init.data		  = (void *)(&(RecordBDLEvents[i]));
  		sprintf((char *)init.name, "rbdl:%d", i);

  		RecordBDLEvents[i].fsm_handle = FSM_Init(&init);

		RecordBDLInitEntry(&(RecordBDLEvents[i]));
		
  	}

	XDEBUG_LOW_REPORT_0( 0u,"End.");

  	return stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS RecordBDL_Term(void)
{
	XDEBUG_DEFINE_FUNC(RecordBDL_Term)

  	XSTATUS	stat = X_OK;
    XUSHORT         i = 0;
    
	XDEBUG_LOW_REPORT_0( 0u,"Start.");

	/* Clear the entries and FSMs */
	for( i = 0; i < RECORD_BDL_MAX_TE_NUMBER; i++ )
	{
		RecordBDLInitEntry(&RecordBDLEvents[i]);
		if( 0 == RecordBDLEvents[i].fsm_handle )
			continue;
		FSM_Term( RecordBDLEvents[i].fsm_handle );
		RecordBDLEvents[i].fsm_handle = 0;
	}

  	return stat;
	
}

/*===========================================================================*/
/* Called by XPVR_RecordStart() */
PUBFUNC XSTATUS RecordBDL_Start(_in_  XPROGRAM_ID prog_id,
							 _out_ RECORD_HANDLE * pRec_handle)
{
	XDEBUG_DEFINE_FUNC(RecordBDL_Start)

	XSTATUS stat = XSTATUS_OK;
	XPVR_BDL_HANDLE rBDLHandle = XPVR_BDL_HANDLE_INVALID;
	XPVR_BDL_SESSION_INDEX session_ind = XPVR_BDL_SESSION_INDEX_ILLEGAL;
	XBOOL isNewTE;
	CE_INDEX ce_index;
	RECORD_BDL_TE_SESSION *thisSession = NULL;
	CE_INDEX temp_ce_index = CE_INDEX_ILLEGAL;

	*pRec_handle = RECORD_HANDLE_ILLEGAL;

	XDEBUG_LOW_REPORT_1( 0u,"Start. prog_id=%d",prog_id);

	/* find/allocate entry in RecordBDLEvents */
	stat = RecordBDLAllocateNew(prog_id, &rBDLHandle, &session_ind, &isNewTE);
	XDEBUG_LOW_REPORT_3( 0u,"After calling RecordBDLAllocateNew: rBDLHandle=%d session_ind=%d isNewTE=%d",
		rBDLHandle, session_ind, isNewTE);

	if (rBDLHandle == XPVR_BDL_HANDLE_INVALID) 
	{
		/* error - buffer overflow: too many TE sessions open */
		XDEBUG_ERROR_0(0u,"rBDLHandle=XPVR_BDL_HANDLE_INVALID: buffer overflow - too many TE sessions open!");
		*pRec_handle = RECORD_HANDLE_ILLEGAL;
		XERR_GO(0);
	}

	thisSession = RecordBDLGetSessionByIndex(session_ind);
	XERR_GO(thisSession);
	
	/* create directory for this CE (folder name will be based on its program_id) */
	stat = PVR_CreateTransferDirectory(prog_id);
	if (stat!=XSTATUS_OK) 
	{
		XDEBUG_ERROR_2(0u,"WARNING: PVR_CreateTransferDirectory for prog_id=%d failed. stat=%d.", 
			prog_id, stat);
		stat = XSTATUS_OK;
		//return stat; // TBD - think maybe to return error here and release the entry
	}

	/* if TE session exists */
	if (!isNewTE) 
	{
		/* check if CE with this prog_id doesn't exist already */
		RecordBDLFindCEByProgID(thisSession, prog_id, &temp_ce_index);
		if(temp_ce_index==CE_INDEX_ILLEGAL)
		{
			stat = RecordBDLAddCEToQueue(thisSession, prog_id, &ce_index);
			XDEBUG_LOW_REPORT_3( 0u,"Added CE to existing TE session. \
				record_handle=%d ce_index=%d stat=%d",
				thisSession->record_handle, ce_index, stat);
			
			*pRec_handle = thisSession->record_handle;
			
			RecordBDLHandleFSMInput(thisSession,E_RECORD_BDL_INP_ADD_CE,XTRUE);
		}
		else
		{
			XDEBUG_WARNING_1(0u,"Trying to start already existing event with prog_id=%d !", prog_id);
			stat = XSTATUS_ERROR;
		}
	}
	else
	{
		/* if new, initiate new TE session */
		thisSession->TE_prog_id = prog_id;
		/* push first CE into a queue and mark it as TE xconnection establisher */
		stat = RecordBDLAddCEToQueue(thisSession, prog_id, &thisSession->xconnection_ce);
		XDEBUG_LOW_REPORT_2( 0u,"Added CE to the new TE session. \
			ce_index=%d stat=%d", thisSession->xconnection_ce, stat);
		
		RecordBDLHandleFSMInput(thisSession,E_RECORD_BDL_INP_START_TE_REQ,XTRUE);
		
		/* call Record_Start here, in order to return to xpsched correct return status */
		stat = RecordBDLStartXcon(thisSession, thisSession->xconnection_ce);
		XDEBUG_LOW_REPORT_1( 0u,"After calling RecordBDLStartXcon stat=%d\n", 
			stat);
		*pRec_handle = thisSession->record_handle;
	}
	XDEBUG_EXIT_POINT; 
	
	return stat;

}

PUBFUNC XSTATUS XPVR_GetChunksNumber(_in_  XPROGRAM_ID prog_id, 
							 _out_ XULONG *expected_chunks_num,
							 _out_ XULONG *actual_chunks_num)
{
	XDEBUG_DEFINE_FUNC(XPVR_GetChunksNumber)

	XSTATUS stat = XSTATUS_OK;
	CHUNKSTAT_STATUS chunk_stat= CHUNKSTAT_STATUS_OK;
	#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XUCHAR file_name[XFILE_FULL_PATH_NAME_MAX_LEN];
	#else
	XUCHAR file_name [PSC_MAX_FILE_NAME];
	#endif
	CHUNKSTAT_HANDLE chunk_handle;
	CHUNKSTAT_CHUNK_STATE chunk_state;
	int i=0;

	*expected_chunks_num = 0;
	*actual_chunks_num = 0;

	XDEBUG_LOW_REPORT_1( 0u,"Start. prog_id=%d",prog_id);

	stat = RecordBDL_GetFileName(prog_id, file_name);	
	XERR_GO(stat==X_OK);

	chunk_stat = CHUNKSTAT_OpenSession((char *)file_name, &chunk_handle, XFALSE);
	XERR_GO(chunk_stat==CHUNKSTAT_STATUS_OK);

	CHUNKSTAT_GetNumChunks(chunk_handle, expected_chunks_num);
	XERR_GO(chunk_stat==CHUNKSTAT_STATUS_OK);
	XDEBUG_LOW_REPORT_1( 0u,"expected_chunks_num=%ld", *expected_chunks_num);
	
	for(i=0; i<(*expected_chunks_num); i++)
	{
		chunk_stat = CHUNKSTAT_GetChunkStatus(chunk_handle, 
										  i,
										  &chunk_state);
		XERR_GO(chunk_stat==CHUNKSTAT_STATUS_OK);
		if (chunk_state==E_CHUNKSTAT_STATE_RECORDED_COMPLETE)
			(*actual_chunks_num)++;
		
	}
	XDEBUG_LOW_REPORT_1( 0u,"actual_chunks_num=%ld", *actual_chunks_num);

	chunk_stat = CHUNKSTAT_CloseSession(chunk_handle);
	XERR_GO(chunk_stat==CHUNKSTAT_STATUS_OK);

	XDEBUG_EXIT_POINT; 

	if (chunk_stat!=CHUNKSTAT_STATUS_OK) 
		stat=XSTATUS_ERROR;

	XDEBUG_LOW_REPORT_2( 0u,"End. chunk_stat=%d stat=%d", chunk_stat, stat);

	return stat;

}

PUBFUNC XSTATUS RecordBDL_DebugDisplay(void)
{
	XDEBUG_DEFINE_FUNC(RecordBDL_DebugDisplay)
	
	int i=0, j=0;
	RECORD_BDL_TE_SESSION *this=NULL;
	static XUCHAR	xloc_event_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];

	XDEBUG_LOW_REPORT_0( 0u,"============Start: RecordBDL_DISPLAY===================\n");
	for (i = 0; i < RECORD_BDL_MAX_TE_NUMBER; i++) {
		
		this = &(RecordBDLEvents[i]);
		
		if(this->TE_prog_id!=XPROGRAM_ID_ILLEGAL)
		{
		
			xloc_event_str[0] = '\0';
			TYPE2STR_XlocatorEvent(&this->locator_event_te,
										xloc_event_str );
			XDEBUG_LOW_REPORT_7(0u,"RecordBDLEvents[%d]: bdl_hndl=%ld, prog_id=%ld,"
				"rec_hndl=%ld, is_xconn_running=%d,"
				"is_ms_session_open=%d, xconn_ce=%d \n",
				i, 
				this->xpvr_bdl_record_handle,
				this->TE_prog_id,
				this->record_handle,
				this->is_xconn_running,
				this->is_ms_session_open,
				this->xconnection_ce
				);
			XDEBUG_LOW_REPORT_2(0u,"RecordBDLEvents[%d]: locator_event=%s \n",
				i, 
				xloc_event_str);
			
			for(j=0; j<RECORD_BDL_MAX_CE_NUMBER; j++)
			{
				if (this->ce_queue[j].CE_prog_id != XPROGRAM_ID_ILLEGAL) 
				{
				XDEBUG_LOW_REPORT_8(0u,"ce_queue[%d]: CE_prog_id=%ld CE_status=%s(%d) "
					"CE_xconn_status=%s(%d) bdlm_session_status=%s(%d) \n" , 
					j, 
					this->ce_queue[j].CE_prog_id, 
					RBDL_CEAVContentStatusName(this->ce_queue[j].CE_status),
					this->ce_queue[j].CE_status,
					RBDL_XConStatInternalName(this->ce_queue[j].CE_xconn_status),
					this->ce_queue[j].CE_xconn_status,
					RBDL_BDLMSessionStatusName(this->ce_queue[j].bdlm_session_status),
					this->ce_queue[j].bdlm_session_status);
				}
			}
		

		}
		
	}
	XDEBUG_LOW_REPORT_0( 0u,"============End: RecordBDL_DISPLAY===================\n");

	return XSTATUS_OK;
}

/* Called by MS to open XPVR<->MS session. Session is per TE. */
PUBFUNC XPVR_BDL_STATUS XPVR_BDL_MS_OpenSession(
    _in_  XCONNECTION                xcon,
    _in_  XPVRNFY_MS_SessionNfy         session_nfy_func,
    _in_  XPVRNFY_MS_ContentEventUpdate ce_update_func,
    _in_  void*                      p_user_data)
{
	XDEBUG_DEFINE_FUNC(XPVR_BDL_MS_OpenSession)

	XSTATUS status = XSTATUS_OK;
	XPVR_BDL_STATUS bdl_stat= XPVR_BDL_STATUS_OK;
	RECORD_HANDLE pRec_handle;
	RECORD_BDL_TE_SESSION* this_session = NULL;
	int i=0;
	XPVR_BDL_HANDLE p_handle=XPVR_BDL_HANDLE_INVALID;
	XMSG msg1;
	
	XDEBUG_LOW_REPORT_1( 0u,"Start. xcon=%d", xcon);

	status = Record_FindByXcon(xcon, RECORD_HANDLE_ILLEGAL, &pRec_handle);
	XERR_GO(status==XSTATUS_OK);

	if (pRec_handle == RECORD_HANDLE_ILLEGAL) 
	{
		XDEBUG_ERROR_0(0u,"Record_FindByXcon() failed. Returns XPVR_BDL_STATUS_ERROR.");
		status = XSTATUS_ERROR;
	}
	XERR_GO(status==XSTATUS_OK);
	
	this_session = RecordBDLFindByRecordHandle(pRec_handle, &p_handle);
	if (this_session == NULL) 
	{
		XDEBUG_ERROR_1(0u,"RecordBDLFindByRecordHandle() on pRec_handle=%d failed. Returns XPVR_BDL_STATUS_ERROR.", pRec_handle);
		status = XSTATUS_ERROR;
	}
	XERR_GO(status==XSTATUS_OK);
	
	this_session->session_nfy_func = session_nfy_func;
	this_session->ce_update_func = ce_update_func;
	this_session->p_user_data = p_user_data;
	this_session->is_ms_session_open = XTRUE;

	for(i=0; i<RECORD_BDL_MAX_CE_NUMBER; i++)
	{
		/* Change status of stopped CE's to try to restart them */
		if (this_session->ce_queue[i].CE_prog_id!=XPROGRAM_ID_ILLEGAL \
			&& this_session->ce_queue[i].CE_status==XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPED) 
		{
			XDEBUG_LOW_REPORT_2( 0u,"Found stopped CE, reinit it to restart it later. ce_index=%d prog_id=%d \n", 
				i, this_session->ce_queue[i].CE_prog_id);
			this_session->ce_queue[i].CE_status = XPVR_BDL_CE_AV_CONTENT_STATUS_INVALID;
		}
		/* Resume suspended sessions with BDLM */
		if(this_session->ce_queue[i].bdlm_session_status==XPVR_BDLMGR_SESSION_STATUS_SUSPENDED)
		{
			this_session->ce_queue[i].bdlm_session_status = XPVR_BDLMGR_SESSION_STATUS_RESUMED;		
			msg1.RECORD_MSG_TYPE = E_RECORD_MSG_TYPE_BDL_NOTIFY_BDLM_SESSION_STATE;
			msg1.RECORD_MSG_PROGRAM_ID = this_session->TE_prog_id;
			msg1.RECORD_BDL_MSG_CE_ID = i;
			status = RecordSendMessage (&msg1);
			XDEBUG_ASSERT(status == XSTATUS_OK);
		}
	}
	
	/* session opened */
	status = RecordBDLHandleFSMInput(this_session,
		E_RECORD_BDL_INP_MS_SESSION_OPENED,XTRUE);
	XDEBUG_ASSERT(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;

	if (this_session!=NULL) 
	{
		XDEBUG_LOW_REPORT_2( 0u,"is_ms_session_open=%d is_xconn_running=%d \n", 
			this_session->is_ms_session_open, this_session->is_xconn_running);
	}
	else
	{
		XDEBUG_LOW_REPORT_1( 0u,"BDL session not found! xcon=%(ld)\n", xcon);
	}
	
	bdl_stat = (status==XSTATUS_OK) ? XPVR_BDL_STATUS_OK : XPVR_BDL_STATUS_ERROR;	
	return bdl_stat;

}

/* Called by MS to close a XPVR<->MS session. Session is per TE. */
PUBFUNC XPVR_BDL_STATUS XPVR_BDL_MS_CloseSession(_in_ XPVR_BDL_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC(XPVR_BDL_MS_CloseSession)

	XSTATUS stat = XSTATUS_OK;
	XPVR_BDL_STATUS bdl_stat= XPVR_BDL_STATUS_OK;
	int i;
	RECORD_BDL_TE_SESSION *this_session = RecordBDLGetSessionByHandle(handle);
	XMSG msg, msg1;
	
	XDEBUG_LOW_REPORT_1( 0u,"Start. handle=%d", handle);

	if (this_session == NULL) 
	{
		XDEBUG_ERROR_0(0u,"RecordBDLGetSessionByHandle() failed. Returns XPVR_BDL_STATUS_ERROR.");
		bdl_stat = XPVR_BDL_STATUS_ERROR;
	}
	XERR_GO(bdl_stat==XPVR_BDL_STATUS_OK);

	this_session->is_ms_session_open = XFALSE;

	for(i=0; i<RECORD_BDL_MAX_CE_NUMBER; i++)
	{
		if (this_session->ce_queue[i].CE_prog_id!=XPROGRAM_ID_ILLEGAL) 
		{
			switch(this_session->ce_queue[i].CE_status) 
			{
			case XPVR_BDL_CE_AV_CONTENT_STATUS_STARTING:
			case XPVR_BDL_CE_AV_CONTENT_STATUS_STARTED:
			case XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPING:
			case XPVR_BDL_CE_AV_CONTENT_STATUS_ERROR:
			/* Stop each uncompleted CE
				For each uncompleted CE change status to stopped (can be restarted later) */
				XDEBUG_LOW_REPORT_3( 0u,"Stopping ce_index=%d CE_status=%s(%d)", 
					i, 
					RBDL_CEAVContentStatusName(this_session->ce_queue[i].CE_status), 
					this_session->ce_queue[i].CE_status);
				
				/* Update file size in the catalog */
				stat = RecordBDLUpdateFileSize(this_session, i);
				if(stat!=XSTATUS_OK)
					XDEBUG_WARNING_1(0u,"Update file size for prog_id=%d failed!",this_session->ce_queue[i].CE_prog_id);
				
				/* Notify BDLM about A/V content status */
				this_session->ce_queue[i].CE_status = XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPED;
				msg.RECORD_MSG_TYPE = E_RECORD_MSG_TYPE_BDL_NOTIFY_BDLM_CONTENT_STATE;
				msg.RECORD_MSG_PROGRAM_ID = this_session->TE_prog_id;
				msg.RECORD_BDL_MSG_CE_ID = i;
				stat = RecordSendMessage (&msg);
				XDEBUG_ASSERT(stat == XSTATUS_OK);
						
				break;
			default:
				break;
			}
			if(this_session->ce_queue[i].bdlm_session_status==XPVR_BDLMGR_SESSION_STATUS_OPENED
				|| this_session->ce_queue[i].bdlm_session_status==XPVR_BDLMGR_SESSION_STATUS_RESUMED)
			{
				/* Suspend CE session with BDLM util MS session re-opens (or xconnection is closed) */
				this_session->ce_queue[i].bdlm_session_status = XPVR_BDLMGR_SESSION_STATUS_SUSPENDED;		
				msg1.RECORD_MSG_TYPE = E_RECORD_MSG_TYPE_BDL_NOTIFY_BDLM_SESSION_STATE;
				msg1.RECORD_MSG_PROGRAM_ID = this_session->TE_prog_id;
				msg1.RECORD_BDL_MSG_CE_ID = i;
				stat = RecordSendMessage (&msg1);
				XDEBUG_ASSERT(stat == XSTATUS_OK);
			}
		}
		
	}

	/* go to wait_run_te state */
	stat = RecordBDLHandleFSMInput(this_session,
		E_RECORD_BDL_INP_MS_SESSION_CLOSED,XTRUE);
	XDEBUG_ASSERT(stat == XSTATUS_OK);

	XDEBUG_EXIT_POINT;

	if (stat!=XSTATUS_OK)
		bdl_stat = XPVR_BDL_STATUS_ERROR;

	return bdl_stat;

}

/* Called by MS to notify about change in CE's A/V content status */
PUBFUNC XPVR_BDL_STATUS XPVR_BDL_MS_NotifyCeStatus(
    _in_ XPVR_BDL_HANDLE    handle, 
    _in_ XULONG             cid,
    _in_ XPVR_BDL_CE_AV_CONTENT_STATUS ce_status)
{
	XDEBUG_DEFINE_FUNC(XPVR_BDL_MS_NotifyCeStatus)

	XSTATUS stat = XSTATUS_OK;
	XPVR_BDL_STATUS bdl_stat = XPVR_BDL_STATUS_OK;
	RECORD_BDL_TE_SESSION *this_session = NULL;
	CE_INDEX ce_index;
	XPVR_BDL_CE_AV_CONTENT_STATUS old_CE_status;
	XMSG msg;
	
	XDEBUG_LOW_REPORT_4( 0u,"Start. handle=%d cid=%d ce_status=%s(%d) \n", 
		handle, 
		cid, 
		RBDL_CEAVContentStatusName(ce_status), 
		ce_status);
	
	/* find entry and CE */
	this_session = RecordBDLGetSessionByHandle(handle);
	if (this_session == NULL) 
	{
		XDEBUG_ERROR_0(0u,"RecordBDLGetSessionByHandle() failed. Returns XPVR_BDL_STATUS_ERROR.");
		bdl_stat = XPVR_BDL_STATUS_ERROR;
	}
	XERR_GO(bdl_stat==XPVR_BDL_STATUS_OK);
	
	RecordBDLFindCEByContentID(this_session, cid, &ce_index);
	if(ce_index == CE_INDEX_ILLEGAL)
	{
		XDEBUG_ERROR_0(0u,"RecordBDLFindCEByContentID() failed. Returns XPVR_BDL_STATUS_ERROR.");
		bdl_stat = XPVR_BDL_STATUS_ERROR;
	}
	XERR_GO(bdl_stat==XPVR_BDL_STATUS_OK);

	old_CE_status = this_session->ce_queue[ce_index].CE_status;
	/* update CE_content_status and notify BDLM */
	this_session->ce_queue[ce_index].CE_status = ce_status;
	msg.RECORD_MSG_TYPE = E_RECORD_MSG_TYPE_BDL_NOTIFY_BDLM_CONTENT_STATE;
	msg.RECORD_MSG_PROGRAM_ID = this_session->TE_prog_id;
	msg.RECORD_BDL_MSG_CE_ID = ce_index;
	stat = RecordSendMessage(&msg);
	XDEBUG_ASSERT(stat==XSTATUS_OK);

	switch(ce_status) {
	case XPVR_BDL_CE_AV_CONTENT_STATUS_STARTED:
		stat = RecordBDLHandleFSMInput(this_session,E_RECORD_BDL_INP_CE_AQUISITION_STARTED,XTRUE);	
		XDEBUG_ASSERT(stat==XSTATUS_OK);
		break;
	case XPVR_BDL_CE_AV_CONTENT_STATUS_COMPLETED:
		break;
	case XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPED:
		break;
	case XPVR_BDL_CE_AV_CONTENT_STATUS_ERROR:
		/* if we got error when requested to allocate CE */
		if (old_CE_status==XPVR_BDL_CE_AV_CONTENT_STATUS_STARTING) 
		{
			stat = RecordBDLHandleFSMInput(this_session,E_RECORD_BDL_INP_CE_AQUISITION_START_FAILED,XTRUE);
			XDEBUG_ASSERT(stat==XSTATUS_OK);
		}
		break;
	default:
		break;
	}

	if (ce_status==XPVR_BDL_CE_AV_CONTENT_STATUS_COMPLETED || ce_status==XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPED || ce_status==XPVR_BDL_CE_AV_CONTENT_STATUS_ERROR)
	{
		/* Update file_size in the catalog */
		stat = RecordBDLUpdateFileSize(this_session, ce_index);
		if(stat!=XSTATUS_OK)
			XDEBUG_WARNING_1(0u,"Update file size for prog_id=%d failed!",this_session->ce_queue[ce_index].CE_prog_id);
		/* To trigger RecordBDLStopCEsEntryAction() */
		stat = RecordBDLHandleFSMInput(this_session,
			E_RECORD_BDL_INP_BDLM_OR_MS_SESSION_STATUS_CHANGED, XTRUE);
		XDEBUG_ASSERT(stat==XSTATUS_OK);

	}

	XDEBUG_EXIT_POINT;

	if (stat!=XSTATUS_OK)
		bdl_stat = XPVR_BDL_STATUS_ERROR;
	return bdl_stat;

}

/*  Notifications handling functions */

/* Called by record module when status of xconn is changed */
PUBFUNC XSTATUS RecordBDLNotifyXconnChanged(_in_ XPROGRAM_ID prog_id, RECORD_BDL_XCONN_STATE xconn_msg)
{
	XDEBUG_DEFINE_FUNC(RecordBDLNotifyXconnChanged)

	XSTATUS stat = XSTATUS_OK;
	XPVR_BDL_HANDLE pRecBDLHandle;
	CE_INDEX xconn_ce;
	RECORD_BDL_TE_SESSION *thisSession;
	XPVR_BDL_SESSION_INDEX session_ind = XPVR_BDL_SESSION_INDEX_ILLEGAL;
	
	XDEBUG_LOW_REPORT_3( 0u,"prog_id=%d RECORD_BDL_XCONN_STATE=%s(%d)", 
		prog_id, RBDL_XConStateName(xconn_msg), xconn_msg);

	stat = RecordBDLFindByProgId(prog_id, &pRecBDLHandle, &session_ind);
	if (pRecBDLHandle == XPVR_BDL_HANDLE_INVALID) 
	{
		XDEBUG_ERROR_0(0u,"RecordBDLFindByProgId() failed!");
		stat = XSTATUS_ERROR;
	}
	XERR_GO(stat==XSTATUS_OK);

	XDEBUG_LOW_REPORT_3( 0u,"prog_id=%d pRecBDLHandle=%d session_ind=%d", 
		prog_id, pRecBDLHandle, session_ind);
	
	XERR_GO(session_ind>=0 && session_ind<RECORD_BDL_MAX_TE_NUMBER);
	thisSession = &(RecordBDLEvents[session_ind]);
	
	xconn_ce = thisSession->xconnection_ce;
	XDEBUG_LOW_REPORT_1( 0u,"thisSession->xconnection_ce=%d", 
		thisSession->xconnection_ce);

	switch(xconn_msg) {
	case RECORD_BDL_XCONN_RUNNING:
		thisSession->is_xconn_running = XTRUE;
		thisSession->ce_queue[xconn_ce].CE_xconn_status = CE_XCONN_STATUS_INTERNAL_RUNNING;
		if(XCON_RUNNING_AND_MS_OPEN(thisSession))
			stat = RecordBDLHandleFSMInput(thisSession,
			E_RECORD_BDL_INP_TE_RUNNING,XTRUE);
		XDEBUG_ASSERT(stat==XSTATUS_OK);
		break;
	case RECORD_BDL_XCONN_STOPPED:
		thisSession->is_xconn_running = XFALSE;
		stat = RecordBDLHandleFSMInput(thisSession, E_RECORD_BDL_INP_TE_XCONN_STOPPED,XTRUE);
		XDEBUG_ASSERT(stat==XSTATUS_OK);
		break;
	case RECORD_BDL_XCONN_DESTROYED:
		thisSession->is_xconn_running = XFALSE;
		stat = RecordBDLHandleFSMInput(thisSession,E_RECORD_BDL_INP_TE_XCONN_RELEASED,XTRUE);
		XDEBUG_ASSERT(stat==XSTATUS_OK);
		break;
	case RECORD_BDL_XCONN_ERROR:
		thisSession->is_xconn_running = XFALSE;
		thisSession->ce_queue[xconn_ce].CE_xconn_status = CE_XCONN_STATUS_INTERNAL_FAILED;
		stat = RecordBDLHandleFSMInput(thisSession,E_RECORD_BDL_INP_TE_XCONN_FAILED,XTRUE);
		XDEBUG_ASSERT(stat==XSTATUS_OK);
		break;
	case RECORD_BDL_XCONN_STOP_REQ:
		thisSession->ce_queue[xconn_ce].CE_xconn_status = CE_XCONN_STATUS_INTERNAL_NORMAL_STOP;
		stat = RecordBDLHandleFSMInput(&(RecordBDLEvents[session_ind]),E_RECORD_BDL_INP_STOP_TE_REQ,XTRUE);
		XDEBUG_ASSERT(stat==XSTATUS_OK);
		break;
	case RECORD_BDL_XCONN_CANCEL_REQ:
		thisSession->ce_queue[xconn_ce].CE_xconn_status = CE_XCONN_STATUS_INTERNAL_CANCELLED;
		stat = RecordBDLHandleFSMInput(&(RecordBDLEvents[session_ind]),E_RECORD_BDL_INP_STOP_TE_REQ,XTRUE);
		XDEBUG_ASSERT(stat==XSTATUS_OK);
		break;
	default:
		break;
	}

	XDEBUG_EXIT_POINT;
	
	return stat;

}

/* Gets this notification from Record module when the recording of this prog_id is released 
in Record module, so that we can update final values of the TE in RBDL and they will not
be overwritten by Record module later */
PKGFUNC XSTATUS RecordBDLNotifyTEEnded(_in_ XPROGRAM_ID prog_id)
{
	XDEBUG_DEFINE_FUNC(RecordBDLNotifyTEEnded)
		
	XSTATUS stat = X_OK;
	RECORD_BDL_TE_SESSION *this_bdl = XNULL;
	XPVR_BDL_HANDLE pRecBDLHandle;
	XPVR_BDL_SESSION_INDEX session_ind;
	RECORD_PROG *record_prog = NULL;

	XDEBUG_LOW_REPORT_1( 0u,"Start. prog_id=%d",prog_id);

	stat = RecordBDLFindByProgId(prog_id, 
		&pRecBDLHandle,
		&session_ind);
	XERR_GO(stat==XSTATUS_OK);
	this_bdl = RecordBDLGetSessionByHandle(pRecBDLHandle);
	if(!this_bdl)
	{
		XDEBUG_ERROR_1(0u,"No RecordBDL event with prog_id=%ld found!", prog_id);
		stat = XSTATUS_ERROR;
	}
	XERR_GO(stat==XSTATUS_OK);

	/* Get the Record Reason from the record handle before releasing the same and
		persist in RECORD_BDL_TE_SESSION */
	stat = RecordGetFromRecordHandle(this_bdl->record_handle, &record_prog);
	XERR_GO(stat==XSTATUS_OK);

	this_bdl->rec_reason = record_prog->last_xcon_reason;
	
	/* unset record_handle for this session. RECORD_HANDLE_ILLEGAL is pre-condition
	for RBDL to update final values of the TE and release the RBDL TE session */
	this_bdl->record_handle = RECORD_HANDLE_ILLEGAL;	
	
	/* send E_RECORD_BDL_INP_RECORD_HANDLE_RELEASED */
	stat = RecordBDLHandleFSMInput (this_bdl, E_RECORD_BDL_INP_RECORD_HANDLE_RELEASED, XFALSE);
	XDEBUG_ASSERT(stat==XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	
	return stat;
	
}

/* Sends FSM input to RecordBDL FSM, syncronously or asyncronously */
PKGFUNC XSTATUS RecordBDLHandleFSMInput(_in_ RECORD_BDL_TE_SESSION * this, _in_ E_RECORD_BDL_INPUT fsm_input, _in_ XBOOL is_async)
{
	XDEBUG_DEFINE_FUNC(RecordBDLHandleFSMInput)
		
	XSTATUS			stat = X_OK;
	XMSG			msg;     /* message to be sent in case of asynchronous handling */
	
	if (this==NULL) 
	{
		XDEBUG_ERROR_1(0u,"Send message %d for NULL RecordBDL event!", fsm_input);
		XERR_GO(0);
	}

	if (is_async == XTRUE) {
		/* send message to handle state transitions */
		msg.RECORD_MSG_TYPE = E_RECORD_MSG_TYPE_BDL_FSM;
		msg.RECORD_MSG_PROGRAM_ID = this->TE_prog_id;
		msg.RECORD_MSG_FSM_INPUT = fsm_input;
		stat = RecordSendMessage (&msg);
		XDEBUG_ASSERT(stat==XSTATUS_OK);
	} else {
		/* process the input by the FSM immediately */
		if (this->TE_prog_id != XPROGRAM_ID_ILLEGAL) {
			stat = FSM_Input (this->fsm_handle, fsm_input);
			XDEBUG_ASSERT(stat==XSTATUS_OK);
		}
		else
		{
			XDEBUG_ERROR_1(0u,"Send message %d for RecordBDL event which is already destroyed!", fsm_input);
		}
	}

	XDEBUG_EXIT_POINT;
	
	return stat;
	
}

/* Called by BDLM to register to callback functions */
PUBFUNC XSTATUS XPVR_BDLMGR_RegisterNfy(_in_  XPVR_BDLMGR_ContentStatusNfy content_stat_nfy_func, _in_ XPVR_BDLMGR_SessionNfy session_nfy_func)
{
	XDEBUG_DEFINE_FUNC(XPVR_BDLMGR_RegisterNfy)

	XDEBUG_LOW_REPORT_0( 0u,"Start.");

	xpvr_bdlmgr_clbck_content_stat_nfy_func = content_stat_nfy_func;
	xpvr_bdlmgr_clbck_session_nfy_func = session_nfy_func;

	return X_OK;
	
}
/* Called by BDLM to register to callback functions */
PUBFUNC XSTATUS XPVR_BDLMGR_RegisterStatusClbk(_in_ XPVR_BDLMGR_IsAVContentCompleted is_av_content_completed_func,
									 _in_ XPVR_BDLMGR_GetCERecordingStatus get_ce_rec_func)
{
	XDEBUG_DEFINE_FUNC(XPVR_BDLMGR_RegisterStatusClbk)

	XDEBUG_LOW_REPORT_0( 0u,"Start.");

	xpvr_bdlmgr_clbck_is_av_completed_func = is_av_content_completed_func;
	xpvr_bdlmgr_clbck_get_ce_rec_status_func = get_ce_rec_func;

	return X_OK;

}

/* Called by BDLM to update CE's XPVR<->BDLM session status */
PUBFUNC XSTATUS XPVR_BDLMGR_ChangeSessionStatus(_in_ XPVR_BDL_HANDLE xpvr_bdl_te_handle, 
												_in_ XPROGRAM_ID program_id, 
												_in_ XPVR_BDLMGR_SESSION_STATUS session_status)
{
	XDEBUG_DEFINE_FUNC(XPVR_BDLMGR_ChangeSessionStatus)

	XSTATUS stat = XSTATUS_OK;
	RECORD_BDL_TE_SESSION *this_session = NULL;
	CE_INDEX ce_index;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XSTATUS handle_stat = X_ERROR;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XSTATUS lock_stat = X_ERROR;

	XDEBUG_LOW_REPORT_4( 0u,"Start. xpvr_bdl_te_handle=%d programID=%d session_status=%s(%d) \n", 
	xpvr_bdl_te_handle, program_id, RBDL_BDLMSessionStatusName(session_status), session_status);
	
	this_session = RecordBDLGetSessionByHandle(xpvr_bdl_te_handle);
	
	if (this_session == NULL) 
	{
		XDEBUG_ERROR_0(0u,"RecordBDLGetSessionByHandle() failed. Returns XPVR_BDL_STATUS_ERROR.");
		stat = XPVR_BDL_STATUS_ERROR;
	}
	XERR_GO(stat==XSTATUS_OK);

	stat = RecordBDLFindCEByProgID(this_session, program_id, &ce_index);
	XERR_GO(stat==XSTATUS_OK);
	XERR_GO(this_session);
	if (ce_index == CE_INDEX_ILLEGAL) 
	{
		XDEBUG_ERROR_0(0u,"Didnt find CE with this prog_id. Returns XPVR_BDL_STATUS_ERROR.");
		stat = XPVR_BDL_STATUS_ERROR;
	}
	XERR_GO(stat==XSTATUS_OK);

	/* lock the record module data */
	if (stat == X_OK) 
	{
		lock_stat = RecordLock ();
		stat = lock_stat;
	}
	/* fetch handle to the DB for the program */
	if (stat == X_OK) 
	{
		stat = RecordGetCatalogHandle (&cat_handle);
	}
	if (stat == X_OK) 
	{
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, program_id);
		stat = handle_stat;
	}		

	this_session->ce_queue[ce_index].bdlm_session_status = session_status;
	stat = RecordBDLHandleFSMInput(this_session,
		E_RECORD_BDL_INP_BDLM_OR_MS_SESSION_STATUS_CHANGED, XTRUE);
	XDEBUG_ASSERT(stat==XSTATUS_OK);
	
	/* free program handle */
	if (handle_stat == X_OK) 
	{
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}
	/* unlock the record module data */
	if (lock_stat == X_OK) {
		lock_stat = RecordUnlock ();
	}

	XDEBUG_EXIT_POINT;

	return stat;

}
PKGFUNC void RecordBDLUpdateCEsInternalRecStatus(_in_ XPROGRAM_ID prog_id, _in_ int value)
{
	XDEBUG_DEFINE_FUNC(RecordBDLUpdateCEsInternalRecStatus)
	
	RECORD_BDL_TE_SESSION *this_session;
	XPVR_BDL_HANDLE pRecBDLHandle;
	XPVR_BDL_SESSION_INDEX session_ind;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XSTATUS handle_stat = X_ERROR;
	XSTATUS lock_stat = X_ERROR;
	XSTATUS stat = X_OK;
	int i=0;

	stat = RecordBDLFindByProgId(prog_id, &pRecBDLHandle, &session_ind);
	if (pRecBDLHandle == XPVR_BDL_HANDLE_INVALID) 
	{
		XDEBUG_ERROR_1(0u,"RecordBDLFindByProgId(prog_id=%d) failed!", prog_id);
		XERR_GO(0);
	}
	XERR_GO(stat==XSTATUS_OK);
	XERR_GO(session_ind>=0 && session_ind<RECORD_BDL_MAX_TE_NUMBER);
	this_session = &(RecordBDLEvents[session_ind]);
	
	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}
	/* fetch handle to the DB for the program */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
	}
	
	for(i=0; i<RECORD_BDL_MAX_CE_NUMBER; i++)
	{
		if(this_session->ce_queue[i].CE_prog_id!=XPROGRAM_ID_ILLEGAL && this_session->ce_queue[i].CE_prog_id!=prog_id)
		{		
			/* update E_XCATALOG_PROP_INTERNAL_RECORD_STATUS for CE of this TE */
			XDEBUG_LOW_REPORT_2( 0u,"Updating prog_id=%d with E_INTERNAL_REC=%d",
				this_session->ce_queue[i].CE_prog_id, value);
			if (stat == X_OK) {
				handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this_session->ce_queue[i].CE_prog_id);
				stat = handle_stat;
			}
			if(stat==X_OK)
				stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,(E_INTERNAL_REC)value,XTRUE);
			/* free program handle */
			if (handle_stat == X_OK) {
				XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
			}
			
		}
	}
	
	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	XDEBUG_EXIT_POINT;

	return;

}

PUBFUNC XSTATUS RecordBDL_ReceiveMsg (_in_ XMSG *msg)
{
	XDEBUG_DEFINE_FUNC("RecordBDL_ReceiveMsg")

  	XSTATUS		stat = X_OK;
	RECORD_BDL_TE_SESSION *this_bdl = XNULL;
	XPVR_BDL_HANDLE pRecBDLHandle;
	XPVR_BDL_SESSION_INDEX session_ind;
	CE_INDEX ce_index = msg->RECORD_BDL_MSG_CE_ID;
	
	/* locate object according to program id */
	stat = RecordBDLFindByProgId(msg -> RECORD_MSG_PROGRAM_ID, 
		&pRecBDLHandle,
		&session_ind);
	this_bdl = RecordBDLGetSessionByHandle(pRecBDLHandle);
	if(!this_bdl)
	{
		XDEBUG_ERROR_2(0u,"No RecordBDL event with prog_id=%ld found! FSM_INPUT=%d", msg->RECORD_MSG_PROGRAM_ID, msg->RECORD_MSG_FSM_INPUT);
		stat = X_ERROR;
	}
	XERR_GO(stat==X_OK);
	
	/* dispatch message to the appropriate message according to the msg type */
	
	switch (msg -> RECORD_MSG_TYPE) {
	case E_RECORD_MSG_TYPE_BDL_FSM:
		stat = RecordBDLHandleFSMInput (this_bdl, (E_RECORD_BDL_INPUT)(msg -> RECORD_MSG_FSM_INPUT), XFALSE);
		break;
	case E_RECORD_MSG_TYPE_BDL_NOTIFY_BDLM_CONTENT_STATE:
		stat = RecordBDLNotifyBDLMContentState(this_bdl, ce_index, this_bdl->ce_queue[ce_index].CE_status);
		break;
	case E_RECORD_MSG_TYPE_BDL_NOTIFY_BDLM_SESSION_STATE:
		if (this_bdl->ce_queue[ce_index].bdlm_session_status==XPVR_BDLMGR_SESSION_STATUS_CLOSING) 
			RecordBDLNotifyBDLMSessionState(this_bdl, ce_index, XPVR_BDLMGR_SESSION_ACTION_CLOSE);
		if (this_bdl->ce_queue[ce_index].bdlm_session_status==XPVR_BDLMGR_SESSION_STATUS_SUSPENDED) 
			RecordBDLNotifyBDLMSessionState(this_bdl, ce_index, XPVR_BDLMGR_SESSION_ACTION_SUSPEND);
		if (this_bdl->ce_queue[ce_index].bdlm_session_status==XPVR_BDLMGR_SESSION_STATUS_RESUMED) 
		{
			RecordBDLNotifyBDLMSessionState(this_bdl, ce_index, XPVR_BDLMGR_SESSION_ACTION_RESUME);
			/* For XPVR from now on it is normal opened session */
			this_bdl->ce_queue[ce_index].bdlm_session_status = XPVR_BDLMGR_SESSION_STATUS_OPENED;
		}
		break;
	default:
		XDEBUG_ASSERT_ZERO ("Unknown message type");
		break;
	}
	

	XDEBUG_EXIT_POINT;
	
	return stat;

}

/*----------------------------------------------------------------------------*\
  State transition functions
\*----------------------------------------------------------------------------*/

/* Try to start xconn on next available CE of this TE */
PRVFUNC void RecordBDLStartTEXconEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this)
{
	XDEBUG_DEFINE_FUNC(RecordBDLStartTEXconEntryAction)

	XSTATUS stat;
	CE_INDEX ce_index = CE_INDEX_ILLEGAL;

	XDEBUG_LOW_REPORT_0( 0u,"Start.");
	
	/* get next CE from the queue to try to establish xconnection on it */
	RecordBDLFindNextCEByXconnStatus(this, CE_XCONN_STATUS_INTERNAL_IDLE, &ce_index);
	
	if(ce_index == CE_INDEX_ILLEGAL)
	{
		/* if no more CE's left, stop this TE */
		XDEBUG_LOW_REPORT_0( 0u,"No more CEs left. Releasing this TE. \n");
		RecordBDLHandleFSMInput(this,
			E_RECORD_BDL_INP_STOP_TE_REQ, XFALSE);
	}
	else
	{
		stat = RecordBDLStartXcon(this, ce_index);
		XDEBUG_LOW_REPORT_1( 0u,"After calling RecordBDLStartXcon stat=%d\n", 
			stat);
	}

}

/* start content aquisition on next available CE */
PRVFUNC void RecordBDLTERunningEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this)
{
	XDEBUG_DEFINE_FUNC(RecordBDLTERunningEntryAction)

	XSTATUS stat;
	CE_INDEX ce_index = CE_INDEX_ILLEGAL;
	XBOOL is_av_completed=XFALSE;
	RECORD_BDL_CE* this_CE;

	XDEBUG_LOW_REPORT_0( 0u,"Start.");
	
	/* find next CE to start content aquisition, if any */
	stat = RecordBDLFindNextCEByContentStatus(this, XPVR_BDL_CE_AV_CONTENT_STATUS_INVALID, &ce_index);
	
	if(ce_index == CE_INDEX_ILLEGAL)
	{
		XDEBUG_LOW_REPORT_0( 0u,"No more unstarted CEs left. \n");
		return;
	}
	
	this_CE = &(this->ce_queue[ce_index]);
	
	/* open session with BDLM */
	if (this->ce_queue[ce_index].bdlm_session_status!=XPVR_BDLMGR_SESSION_STATUS_OPENED && 
		this->ce_queue[ce_index].bdlm_session_status!=XPVR_BDLMGR_SESSION_STATUS_RESUMED) 
	{
		RecordBDLNotifyBDLMSessionState(this, ce_index, XPVR_BDLMGR_SESSION_ACTION_OPEN);
		this->ce_queue[ce_index].bdlm_session_status = XPVR_BDLMGR_SESSION_STATUS_OPENED;
	}
	
	
	/* get A/V content status from BDLM */
	if(xpvr_bdlmgr_clbck_is_av_completed_func!=NULL)
	{
		xpvr_bdlmgr_clbck_is_av_completed_func(this->ce_queue[ce_index].CE_prog_id, &is_av_completed);
	}
	else
	{
		XDEBUG_ERROR_0(0u,"xpvr_bdlmgr_clbck_is_av_completed_func is undefined!");
	}
	/* if status is completed, continue to the next (TBD - OR DATA XPUSH) */
	if (is_av_completed || RecordIsDataXPush(this->ce_queue[ce_index].CE_prog_id)==XTRUE) 
	{
		XDEBUG_LOW_REPORT_2( 0u,"CE prog_id=%d, ce_index=%d is completed. No need to start.", this->ce_queue[ce_index].CE_prog_id, ce_index);
		this_CE->CE_status = XPVR_BDL_CE_AV_CONTENT_STATUS_COMPLETED;
		RecordBDLHandleFSMInput(this,E_RECORD_BDL_INP_ADD_CE,XTRUE);
		return;
	}
	
	/* start CE A/V */
	XDEBUG_LOW_REPORT_2( 0u,"Start CE with prog_id=%d ce_index=%d.", this->ce_queue[ce_index].CE_prog_id, ce_index);
	
	stat = RecordBDLStartCE(this, ce_index);
	if(stat!=XSTATUS_OK)
	{
		this_CE->CE_status = XPVR_BDL_CE_AV_CONTENT_STATUS_ERROR;
		/* in order to trigger RecordBDLTERunningEntryAction again */
		RecordBDLHandleFSMInput(this,E_RECORD_BDL_INP_ADD_CE,XTRUE);
	}
	else
	{
		RecordBDLHandleFSMInput(this, E_RECORD_BDL_INP_START_NEXT_CE_REQ,XFALSE);
	}
	
}

PRVFUNC void RecordBDLReleaseTEEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this)
{
	XDEBUG_DEFINE_FUNC(RecordBDLReleaseTEEntryAction)

	int i=0;
	// TBD - remove after testing
	/* XSTATUS stat; 
	XULONG expected_chunks_num;
	XULONG actual_chunks_num; */
		
	XDEBUG_LOW_REPORT_0( 0u,"Start.");

	/* For each CE, update its values in catalog and transfer RCM job ownership */
	for(i=0; i<RECORD_BDL_MAX_CE_NUMBER; i++)
	{
		/* Get final content status from BDLM and
		update event_status, internal_rec_status, file_duration, CIMP_strategy 
		1. get final content status
		2. set correct event_status
		3. call PVR_ContentTransferStopped (file_duration, program_size)
		4. call PVR_TransferJobOwnership (internal_status, cimp, rcm_job_ownership) */
		if(this->ce_queue[i].CE_prog_id!=XPROGRAM_ID_ILLEGAL)
		{			
			XDEBUG_LOW_REPORT_3( 0u,"Updating final values in catalog for ended session prog_id=%d bdm_sess_stat=%s(%d)",
				this->ce_queue[i].CE_prog_id, RBDL_BDLMSessionStatusName(this->ce_queue[i].bdlm_session_status), this->ce_queue[i].bdlm_session_status);

			XDEBUG_ASSERT((this->ce_queue[i].bdlm_session_status==XPVR_BDLMGR_SESSION_STATUS_ENDED) ||
				(this->ce_queue[i].bdlm_session_status==XPVR_BDLMGR_SESSION_STATUS_NONE));

			switch(this->ce_queue[i].CE_xconn_status) 
			{
			case CE_XCONN_STATUS_INTERNAL_IDLE: /* xcon didn't start */
			case CE_XCONN_STATUS_INTERNAL_START_FAILED: /* immediate failure of Record_Start() */
				XDEBUG_LOW_REPORT_3( 0u,"prog_id=%d xcon_status=%s(%d).Not started event.No need to update.",
					this->ce_queue[i].CE_prog_id, RBDL_XConStatInternalName(this->ce_queue[i].CE_xconn_status), this->ce_queue[i].CE_xconn_status);
				break;
			case CE_XCONN_STATUS_INTERNAL_WAIT_RUN:
			case CE_XCONN_STATUS_INTERNAL_RUNNING:
			case CE_XCONN_STATUS_INTERNAL_FAILED:
			case CE_XCONN_STATUS_INTERNAL_NORMAL_STOP:
				XDEBUG_LOW_REPORT_3( 0u,"prog_id=%d xcon_status=%s(%d).Normally stopped event.",
					this->ce_queue[i].CE_prog_id, RBDL_XConStatInternalName(this->ce_queue[i].CE_xconn_status), this->ce_queue[i].CE_xconn_status);
				RecordBDLHandleFinished(&(this->ce_queue[i]));
				break;
			case CE_XCONN_STATUS_INTERNAL_CANCELLED: 
				XDEBUG_LOW_REPORT_3( 0u,"prog_id=%d xcon_status=%s(%d).Canceled event.Handling done in record module.",
					this->ce_queue[i].CE_prog_id, RBDL_XConStatInternalName(this->ce_queue[i].CE_xconn_status), this->ce_queue[i].CE_xconn_status);
				break;
			default:
				break;
			}

			// TBD - remove after testing
			/* 
			stat = XPVR_GetChunksNumber(this->ce_queue[i].CE_prog_id, 
			&expected_chunks_num,
			&actual_chunks_num);
			XDEBUG_LOW_REPORT_4( 0u,"After XPVR_GetChunksNumber:prog_id=%d stat=%d expected_chunks_num=%lu actual_chunks_num=%lu",
			this->ce_queue[i].CE_prog_id, stat, expected_chunks_num, actual_chunks_num);
			*/
				
		}
	}		

	/* free entry */
	RecordBDLInitEntry(this);
}

/* 
Handles normal finishing of a CE (not canceled or non-started)
Get final content status from BDLM and
update event_status, internal_rec_status, file_duration, CIMP_strategy. 
1. get final content status
2. set correct event_status
3. call PVR_ContentTransferStopped (file_duration, program_size)
4. call PVR_TransferJobOwnership (internal_status, cimp, rcm_job_ownership) 
5. Notify client */
PRVFUNC XSTATUS RecordBDLHandleFinished(_in_out_ RECORD_BDL_CE *this_ce)
{			
	XDEBUG_DEFINE_FUNC(RecordBDLHandleFinished)

	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XSTATUS handle_stat = X_ERROR;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XSTATUS stat = XSTATUS_OK;
	XSTATUS lock_stat = X_ERROR;
	XPVR_BDLMGR_CE_RECORDING_STATUS ce_rec_status = XPVR_BDLMGR_CE_RECORDING_STATUS_NONE;
	XCLIENT_ID client_id = XCLIENT_ILLEGAL_ID;
	XRECORD_REASON rec_reason = E_XREC_ERR_REASON_UNKNOWN;
	XPVR_BDL_HANDLE pRecBDLHandle;
	XPVR_BDL_SESSION_INDEX session_ind;
	RECORD_BDL_TE_SESSION *this_session = NULL;
	
	XDEBUG_LOW_REPORT_1( 0u,"Start. prog_id=%d",this_ce->CE_prog_id);
	
	/* request final status for CE from BDLM */
	if(xpvr_bdlmgr_clbck_get_ce_rec_status_func!=NULL)
	{
		xpvr_bdlmgr_clbck_get_ce_rec_status_func(this_ce->CE_prog_id, &ce_rec_status);
	}
	else
	{
		XDEBUG_ERROR_0(0u,"Callback function for CE final status to BDLM is undefined!");
		stat = XSTATUS_ERROR;
	}
	
	XDEBUG_LOW_REPORT_3( 0u,"XPVR_BDLMGR_CE_RECORDING_STATUS=%s(%d) for prog_id=%d",
		RBDL_CEStatusName(ce_rec_status), ce_rec_status, this_ce->CE_prog_id);
	
	/* update event_status and is_failed*/
	/* lock the record module data */
	
	lock_stat = RecordLock ();
	stat = lock_stat;
	
	/* fetch handle to the DB for the program */
	if (stat == X_OK) 
	{
		stat = RecordGetCatalogHandle (&cat_handle);
	}
	if (stat == X_OK) 
	{
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this_ce->CE_prog_id);
		stat = handle_stat;
	}		

	switch(ce_rec_status) 
	{
	case XPVR_BDLMGR_CE_RECORDING_STATUS_SUCCESSFUL:
		stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS,E_XEVENT_STAT_RECORDED);

		XDEBUG_LOW_REPORT_1( 0u,"Set E_XEVENT_STAT_RECORDED. stat=%d",stat);
		break;
	case XPVR_BDLMGR_CE_RECORDING_STATUS_PARTIAL:
		stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS,E_XEVENT_STAT_PARTIAL_RECORDED);
		XDEBUG_LOW_REPORT_1( 0u,"Set E_XEVENT_STAT_PARTIAL_RECORDED. stat=%d",stat);
		break;
	case XPVR_BDLMGR_CE_RECORDING_STATUS_FAILED:
		stat = CATALOG_SetFailedEvent(cat_handle,prog_handle,E_REC_ERR_REASON_OKAY, E_XREC_REASON_POLICY_DEFAULT);
		XDEBUG_LOW_REPORT_1( 0u,"Called CATALOG_SetFailedEvent(E_XREC_REASON_POLICY_DEFAULT). stat=%d",stat);
		stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FAILED, XTRUE);
		stat |= XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS,E_XEVENT_STAT_FAILED_RECORDING);
		XDEBUG_LOW_REPORT_1( 0u,"Set E_XEVENT_STAT_FAILED_RECORDING, E_XCATALOG_PROP_IS_FAILED. stat=%d",stat);
		break;
	case  XPVR_BDLMGR_CE_RECORDING_STATUS_SUSPENDED:
		stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS,E_XEVENT_STAT_SUSPENDED_RECORDING);
		XDEBUG_LOW_REPORT_1( 0u,"Set E_XEVENT_STAT_SUSPENDED_RECORDING. stat=%d",stat);
		break;
	default:
		break;
	}

	/* Get the Record Reason from RECORD_BDL_TE_SESSION */
	RecordBDLFindByProgId(this_ce->CE_prog_id, &pRecBDLHandle, &session_ind);
	if (XPVR_BDL_SESSION_INDEX_ILLEGAL != session_ind)
	{
		this_session = RecordBDLGetSessionByIndex(session_ind);
		if (NULL != this_session)
		{				
			rec_reason = this_session->rec_reason;				
		}
	}

	XDEBUG_LOW_REPORT_1( 0u,"Set Record Reason as = %d",rec_reason);
	stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, rec_reason, E_XREC_REASON_POLICY_DEFAULT, XTRUE);

	/* update file_duration, program_size */
	PVR_ContentTransferStopped(this_ce->CE_prog_id);
	
	if((stat==X_OK) && (ce_rec_status != XPVR_BDLMGR_CE_RECORDING_STATUS_SUSPENDED))
    stat = XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, XFALSE) ;
	
	if (stat == X_OK) 
	stat = XCATALOG_SetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG )E_INTERNAL_REC_RECORDED);
	
	/* call refresh program for processing the required updates */
	if (stat == X_OK) {
		stat=CATALOG_RefreshProgram(cat_handle,prog_handle);
	}
	
	/* free program handle */
	if (handle_stat == X_OK) 
	{
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}
	/* unlock the record module data */
	if (lock_stat == X_OK) {
		lock_stat = RecordUnlock ();
	}
		
	/* get program client */
	if (stat == X_OK) {
		stat = CATALOG_GetItemBookingClient(this_ce->CE_prog_id, &client_id);
	}
	if (stat == X_OK) {
		/* send notification to client */
		if(ce_rec_status!=XPVR_BDLMGR_CE_RECORDING_STATUS_FAILED)/* otherwise it was called with E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL */
			stat = XCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP, this_ce->CE_prog_id, 0, client_id);
	}
	
	return stat;
	
}		
	

/* stop and free xcon */
PRVFUNC void RecordBDLStopTEEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this)
{
	XDEBUG_DEFINE_FUNC(RecordBDLStopTEEntryAction)

	XSTATUS stat;
	
	XDEBUG_LOW_REPORT_0( 0u,"Start.");

	if(this->is_xconn_running==XTRUE)
	{
		XDEBUG_LOW_REPORT_1( 0u,"Calling Record_Stop() record_handle=%d \n",this->record_handle);
		/* this is in case when we stop TE on last CE, and not on stop requested by other module */
		stat = Record_Stop(this->record_handle, XFALSE);
		XDEBUG_LOW_REPORT_1( 0u,"After calling Record_Stop() stat=%d \n",stat);
	}
	else{
		XDEBUG_LOW_REPORT_0( 0u,"Xconn is already not running. Waiting for released notification. \n");
		RecordBDLHandleFSMInput(this, E_RECORD_BDL_INP_TE_XCONN_RELEASED, XTRUE);
	}
	
}

/* if all the sessions stopped against MS and against BDLM, send E_RECORD_BDL_INP_ALL_CES_STOPPED */
/* if find unstopped CE, send request to stop */
/* stop session against BDLM only after session with MS is closed (to avoid sending content notifications
to BDLM after session XPVR<->BDLM is closed */
PRVFUNC void RecordBDLStopCEsEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this)
{
	
	XDEBUG_DEFINE_FUNC(RecordBDLStopCEsEntryAction)

	XBOOL found_unstopped_ms = XFALSE;
	XBOOL found_unstopped_bdlm = XFALSE;
	XBOOL found_any_unstopped_ce = XFALSE;
	int i;
	
	XDEBUG_LOW_REPORT_0( 0u,"Start.");

	for(i=0; i<RECORD_BDL_MAX_CE_NUMBER; i++)
	{
		found_unstopped_ms = XFALSE;
		found_unstopped_bdlm = XFALSE;
		if(this->ce_queue[i].CE_prog_id!=XPROGRAM_ID_ILLEGAL)
		{	
			XDEBUG_LOW_REPORT_6( 0u,"i=%d CE_prog_id=%d CE_status=%s(%d) bdlm_session_status=%s(%d) \n",
				i, this->ce_queue[i].CE_prog_id, 
				RBDL_CEAVContentStatusName(this->ce_queue[i].CE_status), 
				this->ce_queue[i].CE_status,
				RBDL_BDLMSessionStatusName(this->ce_queue[i].bdlm_session_status),
				this->ce_queue[i].bdlm_session_status
				);
			/* check MS status */
			switch (this->ce_queue[i].CE_status) 
			{
			case XPVR_BDL_CE_AV_CONTENT_STATUS_STARTED:
			case XPVR_BDL_CE_AV_CONTENT_STATUS_STARTING:
				found_unstopped_ms = XTRUE;
				XDEBUG_LOW_REPORT_1( 0u,"Stopping unstopped ce_index=%d to MS\n",i);
				RecordBDLStopCE(this, i);
				break;
			case XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPING:
				found_unstopped_ms = XTRUE;
				break;
			case XPVR_BDL_CE_AV_CONTENT_STATUS_COMPLETED:
			case XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPED:
			case XPVR_BDL_CE_AV_CONTENT_STATUS_ERROR:
			case XPVR_BDL_CE_AV_CONTENT_STATUS_INVALID:
				break;
			default:
				break;
			}
			
			if(found_unstopped_ms==XFALSE)
			{
				/* enter here only after all are stopped against MS */
				/* check if CE's are stopped against BDLM */
				switch (this->ce_queue[i].bdlm_session_status) 
				{
				case XPVR_BDLMGR_SESSION_STATUS_OPENED: 
				case XPVR_BDLMGR_SESSION_STATUS_RESUMED:
				case XPVR_BDLMGR_SESSION_STATUS_SUSPENDED:
					found_unstopped_bdlm = XTRUE;
					/* send request to BDLM to stop the session */
					XDEBUG_LOW_REPORT_1( 0u,"Stopping unstopped ce_index=%d to BDLM.\n",i);
					this->ce_queue[i].bdlm_session_status = XPVR_BDLMGR_SESSION_STATUS_CLOSING;
					RecordBDLNotifyBDLMSessionState(this, i, XPVR_BDLMGR_SESSION_ACTION_CLOSE);
					break;
				case XPVR_BDLMGR_SESSION_STATUS_CLOSING: 
					found_unstopped_bdlm = XTRUE;
					break;
				case XPVR_BDLMGR_SESSION_STATUS_PREPARED: 
					this->ce_queue[i].bdlm_session_status = XPVR_BDLMGR_SESSION_STATUS_NONE;
					RecordBDLNotifyBDLMSessionState(this, i, XPVR_BDLMGR_SESSION_ACTION_FAIL);
					break;
				case XPVR_BDLMGR_SESSION_STATUS_CLOSED:
				case XPVR_BDLMGR_SESSION_STATUS_ENDED:
					break;
				default:
					break;
				}
			} /*found_unstopped_ms==XFALSE*/
		} /* this->ce_queue[i].CE_prog_id!=XPROGRAM_ID_ILLEGAL */
		found_any_unstopped_ce = (found_any_unstopped_ce || found_unstopped_ms || found_unstopped_bdlm);
		XDEBUG_LOW_REPORT_3( 0u,"found_unstopped_ms=%d  found_unstopped_bdlm=%d found_any_unstopped_ce=%d\n",
			found_unstopped_ms,found_unstopped_bdlm,found_any_unstopped_ce);
	} /* for */

	XDEBUG_LOW_REPORT_2( 0u,"End. found_any_unstopped_ce=%d this->record_handle=%ld \n",
		found_any_unstopped_ce, this->record_handle);

	if (found_any_unstopped_ce==XFALSE) 
	{
		RecordBDLHandleFSMInput(this, E_RECORD_BDL_INP_ALL_CES_STOPPED,XTRUE);
		/* notify record module */
		if(this->record_handle!=RECORD_HANDLE_ILLEGAL)
			RecordNotifyCEsStopped(this->record_handle);
		else
			XDEBUG_WARNING_1( 0u,"Illegal record_handle for TE_prog_id=%d! Dont send RecordNotifyCEsStopped to RECORD module...\n",
			this->TE_prog_id);
	}

}

/* check if all the sessions stopped against MS and against BDLM. 
if yes, send E_RECORD_BDL_INP_ALL_CES_STOPPED, if not - don't stop (only check, not forced stop) */
PRVFUNC void RecordBDLCheckCEsStoppedEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this)
{
	
	XDEBUG_DEFINE_FUNC(RecordBDLCheckCEsStoppedEntryAction)

	XBOOL found_unstopped = XFALSE;
	int i;
	
	XDEBUG_LOW_REPORT_0( 0u,"Start.");

	for(i=0; i<RECORD_BDL_MAX_CE_NUMBER; i++)
	{
		if(this->ce_queue[i].CE_prog_id!=XPROGRAM_ID_ILLEGAL)
		{		
			/* check MS status */
			switch (this->ce_queue[i].CE_status) 
			{
			case XPVR_BDL_CE_AV_CONTENT_STATUS_STARTED:
			case XPVR_BDL_CE_AV_CONTENT_STATUS_STARTING:
			case XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPING:
				found_unstopped = XTRUE;
				XDEBUG_LOW_REPORT_2( 0u,"Found active ce_index=%d (to MS) CE_status=%d.\n",
					i,this->ce_queue[i].CE_status);
				break;
			case XPVR_BDL_CE_AV_CONTENT_STATUS_COMPLETED:
			case XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPED:
			case XPVR_BDL_CE_AV_CONTENT_STATUS_ERROR:
			case XPVR_BDL_CE_AV_CONTENT_STATUS_INVALID:
				break;
			default:
				break;
			}
			
			/* check if CE's are stopped against BDLM */
			switch (this->ce_queue[i].bdlm_session_status) 
			{
			case XPVR_BDLMGR_SESSION_STATUS_OPENED:
			case XPVR_BDLMGR_SESSION_STATUS_CLOSING: 
			case XPVR_BDLMGR_SESSION_STATUS_SUSPENDED:
			case XPVR_BDLMGR_SESSION_STATUS_RESUMED:
				XDEBUG_LOW_REPORT_3( 0u,"Found active ce_index=%d (to BDLM) bdlm_session_status=%s(%d)\n",
					i, 
					RBDL_BDLMSessionStatusName(this->ce_queue[i].bdlm_session_status),
					this->ce_queue[i].bdlm_session_status);
				found_unstopped = XTRUE;
				break;
			case XPVR_BDLMGR_SESSION_STATUS_CLOSED:
			case XPVR_BDLMGR_SESSION_STATUS_PREPARED: 
			case XPVR_BDLMGR_SESSION_STATUS_ENDED:
				break;
			default:
				break;
			}
			
		}
	}
	
	if (found_unstopped==XFALSE) 
	{
		RecordBDLHandleFSMInput(this, E_RECORD_BDL_INP_ALL_CES_STOPPED,XTRUE);
		/* notify record module */
		if(this->record_handle!=RECORD_HANDLE_ILLEGAL)
			RecordNotifyCEsStopped(this->record_handle);
		else
			XDEBUG_WARNING_1( 0u,"Illegal record_handle for TE_prog_id=%d! Dont send RecordNotifyCEsStopped to RECORD module...\n",
			this->TE_prog_id);
	}

}

PRVFUNC void RecordBDLWaitTEReleaseEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this)
{
	/* wait for all CE sessions to be ended and then release the TE entry */
	XDEBUG_DEFINE_FUNC(RecordBDLWaitTEReleaseEntryAction)
		
	XBOOL found_not_ended = XFALSE;
	int i;
	
	XDEBUG_LOW_REPORT_0( 0u,"Start.");
	
	for(i=0; i<RECORD_BDL_MAX_CE_NUMBER; i++)
	{
		/* check BDLM CE session status */
		if(this->ce_queue[i].CE_prog_id!=XPROGRAM_ID_ILLEGAL)
		{		
			switch (this->ce_queue[i].bdlm_session_status) 
			{
			case XPVR_BDLMGR_SESSION_STATUS_OPENED: 
			case XPVR_BDLMGR_SESSION_STATUS_CLOSING: 
			case XPVR_BDLMGR_SESSION_STATUS_CLOSED:
			case XPVR_BDLMGR_SESSION_STATUS_SUSPENDED:
			case XPVR_BDLMGR_SESSION_STATUS_RESUMED:
				XDEBUG_LOW_REPORT_3( 0u,"Found not ended CE session, prog_id=%d bdlm_session_status=%s(%d)", 
					this->ce_queue[i].CE_prog_id, 
					RBDL_BDLMSessionStatusName(this->ce_queue[i].bdlm_session_status),
					this->ce_queue[i].bdlm_session_status
					);
				found_not_ended = XTRUE;
				break;
			case XPVR_BDLMGR_SESSION_STATUS_PREPARED: 
			case XPVR_BDLMGR_SESSION_STATUS_ENDED:
				break;
			default:
				break;
			}
		}
	}
	
	XDEBUG_LOW_REPORT_2( 0u,"found_not_ended=%d record_handle=%d",
		found_not_ended, 
		this->record_handle);
	/* if all CE's are ended against BDLM and no active record in record module, release TE */
	if (found_not_ended==XFALSE && this->record_handle==RECORD_HANDLE_ILLEGAL) 
	{
		XDEBUG_LOW_REPORT_1( 0u,"Releasing entry with prog_id=%d", this->TE_prog_id);
		RecordBDLHandleFSMInput(this, E_RECORD_BDL_INP_RELEASE_TE_REQ,XFALSE);
	}
	
}


PRVFUNC void RecordBDLMSSessionNfyEntryAction(_in_out_ RECORD_BDL_TE_SESSION *this)
{
	XDEBUG_DEFINE_FUNC(RecordBDLMSSessionNfyEntryAction)

	XDEBUG_LOW_REPORT_0( 0u,"Start.");

	if (this->session_nfy_func!=NULL) 
	{
		
		this->session_nfy_func(this->xpvr_bdl_record_handle,
			this->is_ms_session_open,
			this->p_user_data,
			XPVR_BDL_STATUS_OK);
	}
	else
	{
		XDEBUG_ERROR_0(0u,"session_nfy_func is NULL!");
	}

	if(XCON_RUNNING_AND_MS_OPEN(this))
		RecordBDLHandleFSMInput(this,
		E_RECORD_BDL_INP_TE_RUNNING,XFALSE);
	
}


/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS RecordBDLStartXcon(RECORD_BDL_TE_SESSION *this, CE_INDEX ce_index)
{
	XDEBUG_DEFINE_FUNC(RecordBDLStartXcon)

	XSTATUS stat = XSTATUS_OK;

	this->TE_prog_id = this->ce_queue[ce_index].CE_prog_id;
	this->xconnection_ce = ce_index;
	this->ce_queue[ce_index].CE_xconn_status = CE_XCONN_STATUS_INTERNAL_WAIT_RUN;
	
	/* prepare session with BDLM */
	RecordBDLNotifyBDLMSessionState(this, ce_index, XPVR_BDLMGR_SESSION_ACTION_PREPARE);
	this->ce_queue[ce_index].bdlm_session_status = XPVR_BDLMGR_SESSION_STATUS_PREPARED;
	
	XDEBUG_LOW_REPORT_2( 0u,"ce_index=%d. Calls Record_Start(CE_prog_id=%d). \n", 
		ce_index, this->ce_queue[ce_index].CE_prog_id);
	stat = Record_Start(this->ce_queue[ce_index].CE_prog_id, &this->record_handle);
	XDEBUG_LOW_REPORT_2( 0u,"After calling Record_Start stat=%d New record_handle=%d \n", 
		stat, this->record_handle);
	if (stat!=XSTATUS_OK) 
	{
		this->ce_queue[ce_index].bdlm_session_status = XPVR_BDLMGR_SESSION_STATUS_NONE;
		RecordBDLNotifyBDLMSessionState(this, ce_index, XPVR_BDLMGR_SESSION_ACTION_FAIL);
		this->ce_queue[ce_index].CE_xconn_status = CE_XCONN_STATUS_INTERNAL_START_FAILED;
		RecordBDLHandleFSMInput(this, E_RECORD_BDL_INP_TE_XCONN_FAILED, XTRUE);
	}
	/*else
	{
		RecordBDLNotifyBDLMSessionState(this, ce_index, XPVR_BDLMGR_SESSION_ACTION_PREPARE);
		this->ce_queue[ce_index].bdlm_session_status = XPVR_BDLMGR_SESSION_STATUS_PREPARED;
	}*/

	return stat;

}

PRVFUNC XSTATUS RecordBDLStartCE(RECORD_BDL_TE_SESSION *this, CE_INDEX ce_index)
{
	XDEBUG_DEFINE_FUNC(RecordBDLStartCE)

	XSTATUS stat = XSTATUS_OK;
	XSTATUS		lock_stat = X_ERROR;
	XSTATUS		handle_stat = X_ERROR;
	XI64        file_size;
	XULONG expected_size_kb=0;
	XI64        expected_size_kb_xi64;
	XULONG expected_size_low_byte=0;
	XI64        expected_size_low_byte_xi64;
	#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XUCHAR file_name[XFILE_FULL_PATH_NAME_MAX_LEN];
	XUCHAR full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN+32];
	#else
	XUCHAR file_name [PSC_MAX_FILE_NAME];
	XUCHAR full_file_name[PSC_MAX_FILE_NAME+32];
	#endif
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	PSC_RCM_JOB_HANDLE job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
	XQUOTA_PART_HANDLE part_handle = XQUOTA_PART_ILLEGAL; 
	XDEVMAN_LOGICAL_DEVICE_HANDLE      logical_device_handle;
	XDEVMAN_LOGICAL_DEVICE_INFO        logical_device_info;
	XBOOL is_disk_space = XFALSE;

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
   XDATA	device_data;
   XUCHAR    DiskLabel[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN]="";
#endif
	
	XDEBUG_LOW_REPORT_1( 0u,"Start. ce_index=%d \n", ce_index);
	XDEBUG_LOW_REPORT_1( 0u,"CE_prog_id=%d \n", this->ce_queue[ce_index].CE_prog_id);

	/* try to allocate disk for this CE */
	/* Need to allocate disk from RCM in case this is not the CE, for which
	we allocated it in Record_Start() */
	if (this->xconnection_ce!=ce_index) 
	{
		stat = PSC_RCM_FindRecordJobByProgId(this->ce_queue[ce_index].CE_prog_id, &job_handle);
		if(stat==XSTATUS_OK)
			stat = PSC_RCM_AssignDisk(job_handle, &is_disk_space, &part_handle);
		if (stat!=X_OK || is_disk_space==XFALSE) 
		{
			XDEBUG_ERROR_2(0u,"Failed to assign disk for this CE. stat=%d is_disk_space=%d", 
				stat, 
				is_disk_space);
			stat = XSTATUS_ERROR;
		}
		XERR_GO(stat==XSTATUS_OK);
		/* save disk label in catalog*/
		if (part_handle != XQUOTA_PART_ILLEGAL) {
			stat = XQUOTA_GetPartDeviceHandle (part_handle, &logical_device_handle);
			XERR_GO(stat==XSTATUS_OK);
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
			device_data.data = DiskLabel;
			device_data.length = XDEVMAN_MAX_UNIQUE_DISK_ID_LEN;
			stat = XDEVMAN_GetLogicalDeviceProp(logical_device_handle,XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,&device_data);
			if (stat == X_OK)
				stat = CATALOG_SetPropStringInternal (cat_handle,prog_handle, E_XCATALOG_PROP_UNIQUE_DISK_ID,
                                            DiskLabel, XTRUE);
			 XDEBUG_LOW_REPORT_2(0u,"After AssignDisk: label = %s, part_handle = %ld",DiskLabel, part_handle);
#elif defined (XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK)
	        stat = XDEVMAN_GetDeviceInfo(logical_device_handle,  &logical_device_info);
			if (stat == X_OK)
	        stat = CATALOG_SetPropStringInternal (cat_handle,prog_handle, E_XCATALOG_PROP_DISK_LABEL,
	                                              logical_device_info.deviceSpec.diskInfo.diskLabel, XTRUE);
	      	XDEBUG_LOW_REPORT_2(0u,"After AssignDisk: label = %s, part_handle = %ld",logical_device_info.deviceSpec.diskInfo.diskLabel, part_handle);
#endif
		}
	}

	/* obtain from catalog file_name, file_size and content_id*/

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}
	/* fetch handle to the DB for the program */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this->ce_queue[ce_index].CE_prog_id);
		stat = handle_stat;
  	}
	
	if (stat == X_OK) 
		stat = RecordBDL_GetFileName(this->ce_queue[ce_index].CE_prog_id, file_name);
	
	if (stat == X_OK)
		stat = XMW_GetFullStreamName((XCHAR *)file_name, (XCHAR *)full_file_name);

#ifndef XTVSER_CONFIG_MW_OPENTV
	/* obtain the expected file size */
	if (stat == X_OK ) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, &expected_size_kb);
		XDEBUG_LOW_REPORT_1( 0u,"E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB=%d \n", expected_size_kb);
	}
	
	if (stat == X_OK ) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE, &expected_size_low_byte);
		XDEBUG_LOW_REPORT_1( 0u,"E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE=%d \n", expected_size_low_byte);
	}
#endif

	expected_size_kb = expected_size_kb*1024;
	XI64SetLong(&expected_size_kb_xi64, 0, expected_size_kb);
	XI64SetLong(&expected_size_low_byte_xi64, 0, expected_size_low_byte);
	XI64Add(&file_size, &expected_size_kb_xi64, &expected_size_low_byte_xi64);
	XDEBUG_LOW_REPORT_1( 0u,"Total file_size=%s \n", XI64ToChar(&file_size));

	/* obtain the content id */
	if (stat == X_OK ) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_UCRID, &this->ce_queue[ce_index].CE_content_id);
		XDEBUG_LOW_REPORT_1( 0u,"E_XCATALOG_PROP_UCRID=%d \n", this->ce_queue[ce_index].CE_content_id);
		test_cid = this->ce_queue[ce_index].CE_content_id;
	}

	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}
	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	this->ce_queue[ce_index].CE_status = XPVR_BDL_CE_AV_CONTENT_STATUS_STARTING;
	stat = RecordBDLNotifyBDLMContentState(this, ce_index, XPVR_BDL_CE_AV_CONTENT_STATUS_STARTING);
	XERR_GO(stat==XSTATUS_OK);
	
	if (this->ce_update_func != NULL) 
	{
		XDEBUG_LOW_REPORT_4( 0u,"Calling MS: xpvr_bdl_record_handle=%d CE_content_id=%d \
			XPVR_BDL_UPDATE_CE_ADD file_size=%s full_file_name=%s \n", 
			this->xpvr_bdl_record_handle,
			this->ce_queue[ce_index].CE_content_id,
			XI64ToChar(&file_size),
			full_file_name);

		this->ce_update_func(this->xpvr_bdl_record_handle, 
			this->ce_queue[ce_index].CE_content_id, 
			this->p_user_data,
			XPVR_BDL_UPDATE_CE_ADD,
			&file_size,
			full_file_name);
	}
	else
	{
		XDEBUG_ERROR_0(0u,"Callback function to MS is undefined!");
		stat = XSTATUS_ERROR;
	}
	
	XDEBUG_EXIT_POINT;
	
	return stat;

}

PRVFUNC XSTATUS RecordBDLUpdateFileSize(RECORD_BDL_TE_SESSION *this_session, CE_INDEX ce_index)
{
	XDEBUG_DEFINE_FUNC(RecordBDLUpdateFileSize)
		
	XSTATUS stat = XSTATUS_OK;
	XSTATUS		lock_stat = X_ERROR;
	XSTATUS		handle_stat = X_ERROR;
	#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XUCHAR file_name[XFILE_FULL_PATH_NAME_MAX_LEN];
	#else
	XUCHAR file_name [PSC_MAX_FILE_NAME];
	#endif

	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XULONG        file_size;
	
	stat = RecordBDL_GetFileName(this_session->ce_queue[ce_index].CE_prog_id, file_name);
	if (stat==X_OK) 
		stat = PANEL_GetFileSize (file_name, &file_size);
	XDEBUG_LOW_REPORT_1( 0u,"Setting file size = %ld \n", file_size);
	
	/* lock the record module data */
	if (stat == X_OK) 
	{
		lock_stat = RecordLock ();
		stat = lock_stat;
	}
	/* fetch handle to the DB for the program */
	if (stat == X_OK) 
	{
		stat = RecordGetCatalogHandle (&cat_handle);
	}
	if (stat == X_OK) 
	{
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this_session->ce_queue[ce_index].CE_prog_id);
		stat = handle_stat;
	}		
	if (stat == X_OK ) 
	{
		/* Set new real file size */
		stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, file_size, XTRUE);
	}
	/* free program handle */
	if (handle_stat == X_OK) 
	{
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}
	/* unlock the record module data */
	if (lock_stat == X_OK) {
		lock_stat = RecordUnlock ();
	}
				
	return stat;
				
}

PRVFUNC XSTATUS RecordBDLStopCE(RECORD_BDL_TE_SESSION *this, CE_INDEX ce_index)
{
	XDEBUG_DEFINE_FUNC(RecordBDLStopCE)

	XSTATUS stat = XSTATUS_OK;
	
	XDEBUG_LOW_REPORT_1( 0u,"Start. ce_index=%d \n", ce_index);

	this->ce_queue[ce_index].CE_status = XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPING;
	
	if (this->ce_update_func != NULL) 
	{
		XDEBUG_LOW_REPORT_2( 0u,"Calling MS: xpvr_bdl_record_handle=%d CE_content_id=%d \
			XPVR_BDL_UPDATE_CE_REMOVE NULL NULL \n", 
			this->xpvr_bdl_record_handle,
			this->ce_queue[ce_index].CE_content_id);
		
		this->ce_update_func(this->xpvr_bdl_record_handle, 
			this->ce_queue[ce_index].CE_content_id, 
			this->p_user_data,
			XPVR_BDL_UPDATE_CE_REMOVE,
			NULL,
			NULL);
	}
	else
	{
		XDEBUG_ERROR_0(0u,"Callback function to MS is undefined!");
		stat = XSTATUS_ERROR;
	}
	
	return stat;

}

/* Notifies BDLM about a change in CE's XPVR<->BDLM session status */
PRVFUNC XSTATUS RecordBDLNotifyBDLMSessionState(_in_ RECORD_BDL_TE_SESSION *this, 
										   _in_ CE_INDEX ce_index,
										   _in_ XPVR_BDLMGR_SESSION_ACTION session_action)
{
	XDEBUG_DEFINE_FUNC(RecordBDLNotifyBDLMSessionState)

	XSTATUS stat = X_OK;
	XPVR_BDLMGR_SESSION_PARAMS params;
	RECORD_PROG* pRec = XNULL;
	
	XDEBUG_LOW_REPORT_3( 0u,"Start. ce_index=%d session_action=%s(%d)", 
		ce_index, RBDL_BDLMSessionActionName(session_action), session_action);
	
	if(this!=NULL)
	{
		params.program_id = this->ce_queue[ce_index].CE_prog_id;
		if(session_action!=XPVR_BDLMGR_SESSION_STATUS_PREPARED)
		{
			stat = RecordGetFromRecordHandle(this->record_handle, &pRec);
			if (stat!=X_OK) 
			{
				XDEBUG_ERROR_1(0u,"RecordGetFromRecordHandle() failed! record_handle=%d",
					this->record_handle);
				params.xconn = XCONNECTION_INVALID;
			}
			else
				params.xconn = pRec->xcon;
		}
		params.xpvr_bdl_te_handle = this->xpvr_bdl_record_handle;
		params.session_action = session_action;
		XDEBUG_LOW_REPORT_5( 0u,"params.program_id=%d params.xpvr_bdl_te_handle=%d params.xconn=%d params.session_action=%s(%d)\n", 
		params.program_id, 
		params.xpvr_bdl_te_handle, 
		params.xconn, 
		RBDL_BDLMSessionActionName(session_action),
		params.session_action);
		if(xpvr_bdlmgr_clbck_session_nfy_func!=NULL) 
		{
			xpvr_bdlmgr_clbck_session_nfy_func(&params);
		}
		else
		{
			XDEBUG_ERROR_0(0u,"Session callback function to BDLManager undefined!");
		}
	}
	else
	{
		XDEBUG_ERROR_0(0u,"session=NULL!");
	}
	return stat;

}

/* Notifies BDLM about a change in CE's A/V content status */
PRVFUNC XSTATUS RecordBDLNotifyBDLMContentState(_in_ RECORD_BDL_TE_SESSION *this, 
										   _in_ CE_INDEX ce_index,
										   _in_ XPVR_BDL_CE_AV_CONTENT_STATUS content_status)
{
	XDEBUG_DEFINE_FUNC(RecordBDLNotifyBDLMContentState)

	XSTATUS stat = X_OK;
	CHUNKSTAT_STATUS chunk_stat=CHUNKSTAT_STATUS_OK;
	XPVR_BDLMGR_CE_CONTENT_PARAMS params;
	RECORD_PROG* pRec = XNULL;
	CHUNKSTAT_HANDLE chunk_handle;
	#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XUCHAR file_name[XFILE_FULL_PATH_NAME_MAX_LEN];
	#else
	XUCHAR file_name [PSC_MAX_FILE_NAME];
	#endif

	
	XDEBUG_LOW_REPORT_3( 0u,"Start. ce_index=%d content_status=%s(%d)", 
		ce_index, 
		RBDL_CEAVContentStatusName(content_status), 
		content_status);
	
	if(this!=NULL)
	{
		params.programID = this->ce_queue[ce_index].CE_prog_id;
		params.contentID = this->ce_queue[ce_index].CE_content_id;
		stat = RecordGetFromRecordHandle(this->record_handle, &pRec);
		if (stat!=X_OK) 
		{
			XDEBUG_ERROR_1(0u,"RecordGetFromRecordHandle() failed! record_handle=%d",
				this->record_handle);
			params.xconn = XCONNECTION_INVALID;
		}
		else
		{
			params.xconn = pRec->xcon;
		}
		params.type = content_status;
		if(content_status==XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPED || content_status==XPVR_BDL_CE_AV_CONTENT_STATUS_COMPLETED)
		{
			stat = RecordBDL_GetFileName(this->ce_queue[ce_index].CE_prog_id, file_name);
			params.chunk_state = E_CHUNKSTAT_STATE_UNDEFINED;
			if(stat==X_OK)
			{
				chunk_stat = CHUNKSTAT_OpenSession((char *)file_name, &chunk_handle, XFALSE);
				XERR_GO(chunk_stat==CHUNKSTAT_STATUS_OK);
				chunk_stat = CHUNKSTAT_GetEventStatus(chunk_handle, &params.chunk_state);
				XERR_GO(chunk_stat==CHUNKSTAT_STATUS_OK);
				CHUNKSTAT_CloseSession(chunk_handle);
			}
			
		}
		XDEBUG_LOW_REPORT_5( 0u,"params.programID=%d params.contentID=%d params.xconn=%d params.type=%d params.chunk_state=%d\n", 
		params.programID, params.contentID, params.xconn, params.type, params.chunk_state);
		if(xpvr_bdlmgr_clbck_content_stat_nfy_func!=NULL) 
		{
			xpvr_bdlmgr_clbck_content_stat_nfy_func(&params);
		}
		else
		{
			XDEBUG_ERROR_0(0u,"Callback function to BDLManager undefined!");
		}
	}
	else
	{
		XDEBUG_ERROR_0(0u,"session=NULL!");
	}

	XDEBUG_EXIT_POINT;
	
	if(chunk_stat!=CHUNKSTAT_STATUS_OK)
		stat=XSTATUS_ERROR;

	return stat;

}

PRVFUNC void RecordBDLInitEntry(_in_  RECORD_BDL_TE_SESSION *this)
{
	XDEBUG_DEFINE_FUNC(RecordBDLInitEntry)

	int i;

	XDEBUG_LOW_REPORT_1( 0u,"Start. TE_prog_id=%d",this->TE_prog_id);
	/* set xpvr_bdl_record_handle to illegal -  indicates that entry is not in use */
	this->xpvr_bdl_record_handle = XPVR_BDL_HANDLE_INVALID;
	this->TE_prog_id = XPROGRAM_ID_ILLEGAL;
	this->record_handle = RECORD_HANDLE_ILLEGAL;
	memset(&(this->locator_event_te),0,sizeof(this->locator_event_te));
	memset(&(this->ce_queue[0]),0,sizeof(this->ce_queue));
	this->xconnection_ce = CE_INDEX_ILLEGAL;
	for(i=0; i<RECORD_BDL_MAX_CE_NUMBER; i++)
	{
		this->ce_queue[i].CE_prog_id = XPROGRAM_ID_ILLEGAL;
		this->ce_queue[i].CE_status = XPVR_BDL_CE_AV_CONTENT_STATUS_INVALID;
		this->ce_queue[i].CE_xconn_status = CE_XCONN_STATUS_INTERNAL_IDLE;
		this->ce_queue[i].bdlm_session_status = XPVR_BDLMGR_SESSION_STATUS_NONE;
	}
	this->is_xconn_running = XFALSE;
	this->is_ms_session_open = XFALSE;
	this->session_nfy_func = NULL;
	this->ce_update_func = NULL;
	this->p_user_data = NULL;
	this->rec_reason = E_XREC_ERR_REASON_UNKNOWN;
}

/*
  1. Tries to find existent entry in RecordBDLEvents with same locator event
  2. if finds, return it (new CE is added for this TE)
  3. if not, allocate new entry in RecordBDLEvents and generate new unique XPVR_BDL_HANDLE

 */
PRVFUNC XSTATUS RecordBDLAllocateNew(_in_ XPROGRAM_ID prog_id,
									_out_ XPVR_BDL_HANDLE *pRecBDLHandle, 
									_out_ XPVR_BDL_SESSION_INDEX *session_index,
									_out_ XBOOL *isNewTE)
{
	XDEBUG_DEFINE_FUNC(RecordBDLAllocateNew)

	XSTATUS stat = XSTATUS_OK;
	XLOCATOR_EVENT new_event_ref;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XSTATUS handle_stat = X_ERROR;
	XSTATUS catalog_lock_stat = X_ERROR;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	*isNewTE = XTRUE;
	*pRecBDLHandle = XPVR_BDL_HANDLE_INVALID;
	*session_index = XPVR_BDL_SESSION_INDEX_ILLEGAL;

	/*  get new locator event by prog_id */
    stat = RecordGetCatalogHandle (&cat_handle);
	
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}

	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
  	}
	/* get program locator */
	if (stat == X_OK) {
        stat = CATALOG_GetEventRef (cat_handle, prog_handle, &new_event_ref);
	}

	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}
	
	/* try to find existing TE with this event_id */
	RecordBDLFindByLocatorEvent(&new_event_ref, pRecBDLHandle, session_index);
	if ((*pRecBDLHandle) != XPVR_BDL_HANDLE_INVALID) 
	{
		*isNewTE = XFALSE;
		return stat;
	}
	/* allocate an entry for the new TE */
	
	RecordBDLGetFreeBDLSessionIndex(session_index);
	if ((*session_index) != XPVR_BDL_SESSION_INDEX_ILLEGAL) 
	{
		RecordBDLAllocateNewBDLHandle(pRecBDLHandle);
		*isNewTE = XTRUE;
		RecordBDLEvents[*session_index].xpvr_bdl_record_handle = *pRecBDLHandle;
		RecordBDLEvents[*session_index].TE_prog_id = prog_id;
		memcpy(&(RecordBDLEvents[*session_index].locator_event_te), &new_event_ref, sizeof(new_event_ref));
		return stat;
	}

	/*  error - buffer overflow */
	return XSTATUS_ERROR;

}


PRVFUNC XSTATUS RecordBDLAddCEToQueue(_in_ RECORD_BDL_TE_SESSION *this, 
									  _in_ XPROGRAM_ID prog_id, 
									  _out_ CE_INDEX *ce_index)
{
	XDEBUG_DEFINE_FUNC(RecordBDLAddCEToQueue)

	XSTATUS stat = XSTATUS_OK;
	int i=0;

	*ce_index = CE_INDEX_ILLEGAL;
	/*  loop over CE queue and put new CE on a free slot */
	for(i=0; i<RECORD_BDL_MAX_CE_NUMBER; i++)
	{
		if (this->ce_queue[i].CE_prog_id == XPROGRAM_ID_ILLEGAL) 
		{
			this->ce_queue[i].CE_prog_id = prog_id;
			this->ce_queue[i].CE_status = XPVR_BDL_CE_AV_CONTENT_STATUS_INVALID;
			*ce_index = i;
			return stat;
		}

	}
	/*  error - buffer overflow */
	return XSTATUS_ERROR;
}

PRVFUNC XSTATUS RecordBDLFindCEByProgID(_in_ RECORD_BDL_TE_SESSION *this, 
									  _in_ XPROGRAM_ID prog_id, 
									  _out_ CE_INDEX *ce_index)
{
	XDEBUG_DEFINE_FUNC(RecordBDLFindCEByProgID)

	XSTATUS stat = XSTATUS_OK;
	int i=0;

	*ce_index = CE_INDEX_ILLEGAL;
	/*  loop over CE queue */
	for(i=0; i<RECORD_BDL_MAX_CE_NUMBER; i++)
	{
		if (this->ce_queue[i].CE_prog_id == prog_id && this->ce_queue[i].CE_prog_id!=XPROGRAM_ID_ILLEGAL) 
		{
			*ce_index = i;
			return stat;
		}

	}
	return stat;
}


PRVFUNC XSTATUS RecordBDLFindCEByContentID(_in_ RECORD_BDL_TE_SESSION *this, 
									  _in_ XULONG cid, 
									  _out_ CE_INDEX *ce_index)
{
	XDEBUG_DEFINE_FUNC(RecordBDLFindCEByContentID)

	XSTATUS stat = XSTATUS_OK;
	int i=0;

	*ce_index = CE_INDEX_ILLEGAL;
	/* loop over CE queue */
	for(i=0; i<RECORD_BDL_MAX_CE_NUMBER; i++)
	{
		if (this->ce_queue[i].CE_content_id == cid && this->ce_queue[i].CE_prog_id!=XPROGRAM_ID_ILLEGAL) 
		{
			*ce_index = i;
			return stat;
		}

	}
	return stat;
}

/* returns first found CE with CE_xconn_status=ce_status */
PRVFUNC XSTATUS RecordBDLFindNextCEByXconnStatus(_in_ RECORD_BDL_TE_SESSION *this, 
									  _in_ CE_XCONN_STATUS_INTERNAL ce_status, 
									  _out_ CE_INDEX *ce_index)
{
	XDEBUG_DEFINE_FUNC(RecordBDLFindNextCEByXconnStatus)

	XSTATUS stat = XSTATUS_OK;
	int i=0;

	*ce_index = CE_INDEX_ILLEGAL;
	/* loop over CE queue */
	for(i=0; i<RECORD_BDL_MAX_CE_NUMBER; i++)
	{
		if (this->ce_queue[i].CE_xconn_status == ce_status && this->ce_queue[i].CE_prog_id!=XPROGRAM_ID_ILLEGAL) 
		{
			*ce_index = i;
			return stat;
		}

	}
	return stat;
}

/* returns first found CE with content status CE_status=ce_status */
PRVFUNC XSTATUS RecordBDLFindNextCEByContentStatus(_in_ RECORD_BDL_TE_SESSION *this, 
									  _in_ XPVR_BDL_CE_AV_CONTENT_STATUS ce_status, 
									  _out_ CE_INDEX *ce_index)
{
	XDEBUG_DEFINE_FUNC(RecordBDLFindNextCEByContentStatus)

	XSTATUS stat = XSTATUS_OK;
	int i=0;

	*ce_index = CE_INDEX_ILLEGAL;
	/* loop over CE queue */
	for(i=0; i<RECORD_BDL_MAX_CE_NUMBER; i++)
	{
		if (this->ce_queue[i].CE_status == ce_status && this->ce_queue[i].CE_prog_id!=XPROGRAM_ID_ILLEGAL) 
		{
			*ce_index = i;
			return stat;
		}

	}
	return stat;
}


PKGFUNC XSTATUS RecordBDLFindByProgId(_in_ XPROGRAM_ID prog_id, 
									  _out_ XPVR_BDL_HANDLE *pRecBDLHandle,
									  _out_ XPVR_BDL_SESSION_INDEX *session_ind)
{
	XDEBUG_DEFINE_FUNC(RecordBDLFindByProgId)

	XPVR_BDL_SESSION_INDEX i=0;
	XSTATUS stat = XSTATUS_OK;
	
	*pRecBDLHandle = XPVR_BDL_HANDLE_INVALID;
	*session_ind = XPVR_BDL_SESSION_INDEX_ILLEGAL;
	
	for (i = 0; i < RECORD_BDL_MAX_TE_NUMBER; i++) 
	{
		if (RecordBDLEvents[i].TE_prog_id == prog_id) 
		{
			*pRecBDLHandle = RecordBDLEvents[i].xpvr_bdl_record_handle;
			*session_ind = i;
			return stat;
		}
	}
	return stat;
}

PRVFUNC RECORD_BDL_TE_SESSION *RecordBDLFindByRecordHandle( _in_ RECORD_HANDLE rec_handle,
											_out_ XPVR_BDL_HANDLE *pRecBDLHandle)
{
	XDEBUG_DEFINE_FUNC(RecordBDLFindByRecordHandle)

	XPVR_BDL_SESSION_INDEX i=0;
	
	*pRecBDLHandle = XPVR_BDL_HANDLE_INVALID;
	
	for (i = 0; i < RECORD_BDL_MAX_TE_NUMBER; i++) 
	{
		if (RecordBDLEvents[i].record_handle == rec_handle) 
		{
			*pRecBDLHandle = RecordBDLEvents[i].xpvr_bdl_record_handle;
			return &(RecordBDLEvents[i]);
		}
	}
	return NULL;
	
}

PRVFUNC XSTATUS RecordBDLFindByLocatorEvent( _in_ XLOCATOR_EVENT *event_ref,
											_out_ XPVR_BDL_HANDLE *pRecBDLHandle,
											_out_ XPVR_BDL_SESSION_INDEX *session_ind)
{
	XDEBUG_DEFINE_FUNC(RecordBDLFindByLocatorEvent)

	XPVR_BDL_SESSION_INDEX i=0;
	XSTATUS stat = XSTATUS_OK;
	XBOOL is_same_locator = XFALSE;
	
	*pRecBDLHandle = XPVR_BDL_HANDLE_INVALID;
	*session_ind = XPVR_BDL_SESSION_INDEX_ILLEGAL;
	
	for (i = 0; i < RECORD_BDL_MAX_TE_NUMBER; i++) 
	{
		stat = XMW_LOCATOR_EVENT_IsSame (&(RecordBDLEvents[i].locator_event_te), 
			event_ref, &is_same_locator);
		if (is_same_locator) 
		{
			*pRecBDLHandle = RecordBDLEvents[i].xpvr_bdl_record_handle;
			*session_ind = i;
			return stat;
		}
	}
	return stat;
	
}

/*---------------------------------------------------------------------------*/
PRVFUNC void RecordBDLAllocateNewBDLHandle(_out_  XPVR_BDL_HANDLE *new_handle)
/*!<
\Description: Allocate a new XPVR_BDL_HANDLE handle.
\Parameters:
\- new_xconn : The new XPVR_BDL_HANDLE handle.
\Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RecordBDLAllocateNewBDLHandle)

	static XPVR_BDL_HANDLE  xpvr_bdl_handle_number = 1; /* The XPVR_BDL_HANDLE Counter */
	
	*new_handle = xpvr_bdl_handle_number;
	
	xpvr_bdl_handle_number++;             /* increment the XFC_HANDLE counter */
	if (xpvr_bdl_handle_number >= XPVR_BDL_MAX_HANDLE_NUMBER)
		xpvr_bdl_handle_number = 1;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordBDLGetFreeBDLSessionIndex (_out_ XPVR_BDL_SESSION_INDEX *te_index)
/*!<
\Description: Find the first free cell in the RecordBDLEvents buffer
\Parameters:
\- i : The index of the first free in the RecordBDLEvents buffer (out paramater).
\Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RecordBDLGetFreeBDLSessionIndex)

	int i;

	*te_index = XPVR_BDL_SESSION_INDEX_ILLEGAL;
	for (i = 0; i<RECORD_BDL_MAX_TE_NUMBER; i++)
	{
		if(RecordBDLEvents[i].xpvr_bdl_record_handle == XPVR_BDL_HANDLE_INVALID)
		{
			*te_index = i;
			return XSTATUS_OK;
		}
	}
	
	return XSTATUS_ERROR;
	
}

#if 0 /* function not in use */
PRVFUNC XSTATUS RecordBDLGetSessionIndex (_in_  XPVR_BDL_HANDLE handle,
                                        _out_ XPVR_BDL_SESSION_INDEX *ind)
/*!<
\Description: Get the XFC session from the XSessionsBuffer by handle
\Parameters:
\- handle : The XFC_HANDLE (in paramater).
\- index  : The index of the XFC session in the XSessionsBuffer buffer (out paramater).
\Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RecordBDLGetSessionIndex)

	int i;
    
	if (handle==XPVR_BDL_HANDLE_INVALID){
		XDEBUG_ERROR_1(0u,"handle=%d is INVALID", handle);
		return XSTATUS_PARAM_ERROR;
	}
	
	*ind = XPVR_BDL_SESSION_INDEX_ILLEGAL;
	for (i=0; i<RECORD_BDL_MAX_TE_NUMBER; i++)
	{
		if (RecordBDLEvents[i].xpvr_bdl_record_handle == handle)
		{
			*ind = i;
			return XSTATUS_OK;
		}
	}
	
	XDEBUG_ERROR_1(0u,"xfc_handle=%d not found", handle);
	return XSTATUS_PARAM_ERROR;
	
}
#endif

PKGFUNC RECORD_BDL_TE_SESSION *RecordBDLGetSessionByHandle (_in_  XPVR_BDL_HANDLE handle)
/*!<
\Description: Get the RECORD_BDL_TE_SESSION from the RecordBDLEvents by handle
\Parameters:
\- handle : The XPVR_BDL_HANDLE (in paramater).
\Returns:  RECORD_BDL_TE_SESSION* if ok, NULL if session not found
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RecordBDLGetSessionByHandle)

	XPVR_BDL_SESSION_INDEX i=0;
	
	if (handle==XPVR_BDL_HANDLE_INVALID){
		XDEBUG_ERROR_0(0u,"handle is INVALID");
		return NULL;
	}
	
	for (i=0; i<RECORD_BDL_MAX_TE_NUMBER; i++)
	{
		if (RecordBDLEvents[i].xpvr_bdl_record_handle == handle)
		{
			return &(RecordBDLEvents[i]);
		}
	}
	
	XDEBUG_ERROR_1(0u,"xpvr_bdl_record_handle=%d not found", handle);
	
	return NULL;
	
}

PKGFUNC RECORD_BDL_TE_SESSION *RecordBDLGetSessionByIndex(_in_  XPVR_BDL_SESSION_INDEX ind)
{
	XDEBUG_DEFINE_FUNC(RecordBDLGetSessionByIndex)
	
	if (ind==XPVR_BDL_SESSION_INDEX_ILLEGAL || ind >= RECORD_BDL_MAX_TE_NUMBER){
		XDEBUG_ERROR_0(0u,"index is INVALID");
		return NULL;
	}
	
	return &(RecordBDLEvents[ind]);

}



PRVFUNC XSTATUS RecordBDL_GetFileName(_in_ XPROGRAM_ID prog_id, _out_ XUCHAR *file_name)
{
	XDEBUG_DEFINE_FUNC(RecordBDL_GetFileName)
	
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XSTATUS handle_stat = X_ERROR;
	XSTATUS lock_stat = X_ERROR;
	XSTATUS stat = X_OK;
	
	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}
	/* fetch handle to the DB for the program */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
	}
	
	if (stat == X_OK) {
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}
	
	/* obtain the file name */	
	if (stat == X_OK ) 
	{	
		#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
		stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);
		#else
		stat = XPVR_GetFileNameProperty(cat_handle, prog_handle, file_name);
		#endif
		XDEBUG_LOW_REPORT_1( 0u,"E_XCATALOG_PROP_FILE_NAME=%s \n", file_name);	
	}
	
	/* free program handle */
	if (handle_stat == X_OK) 
	{				
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}
		
	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	if(stat!=XSTATUS_OK)
		XDEBUG_ERROR_1(0u,"Failed to get E_XCATALOG_PROP_FILE_NAME from catalog for prog_id=%d!",prog_id);

	return stat;
}


