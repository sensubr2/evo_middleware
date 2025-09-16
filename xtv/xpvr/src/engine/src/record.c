/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name   	: 			record.c
  Originated by  	:        	On  : 12/31/2002
  $Version      	:           $$From:                $$By:                 $
  ==============================================================================
  \Implementation Details:
   		This module is responsible for management of the PSC actions done for a recording
 	and of the states the program goes through during the recording time.
		Per each recording program, a separate object is created, which stores the
 	relevant data for the recording and the state - machine of the event.
		There can be only one recording object per program. However, there might be
 	multiple recordings per xconnection - e.g. review buffer and a program which is
 	in G.T.
		locks - catalog lock is used for serializing access to this module, in order to avoid
		   dead-locks.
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
#include "xinit_int.h"
#include "x37_xdevman.h"

#ifdef XTVSER_FEATURE_BDL
#include "xpvr_bdl_types.h"
#include "recordBDL.h"
#endif /* XTVSER_FEATURE_BDL */
#ifdef XTVSER_FEATURE_XADS
#include "dsm_api.h"
#endif
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
#include "meta_sublicense_index.h"
#endif

/******************************************************************************\
  \Definitions
\******************************************************************************/
/* definitions for debug printouts */
/* file name */
XDEBUG_DEFINE_FILE("RECORD", PVR)
/* error return */
#define EXIT_ON_ERROR {XDEBUG_ASSERT (stat == X_OK); if (stat != X_OK) {return;}}
/* maximum length of the string describing a state */
#define MAX_STATE_STRING_LEN 30

#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

#define XRECORD_END_OF_BODY_THRESHOLD	(30000)
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#define XRECORD_NEXUS_REC_DURATION_TIMER_INTERVAL_IN_MS	(10000)
XSTATUS RecordNexusDurationUpdateTimer(ALARM_REL *pTimer);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
/******************************************************************************\
  \Constants
\******************************************************************************/


/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

/*  State transition functions */
PRVFUNC void RecordPreTuneState(_in_out_ RECORD_PROG *this);
PRVFUNC void RecordSGTState(_in_out_ RECORD_PROG *this);
#ifdef RECORD_EXTENSIONS
PRVFUNC void RecordSREXState(_in_out_ RECORD_PROG *this);
#endif
PRVFUNC void RecordBodyState(_in_out_ RECORD_PROG *this);
#ifdef RECORD_EXTENSIONS
PRVFUNC void RecordEREXState(_in_out_ RECORD_PROG *this);
#endif
PRVFUNC void RecordEGTState(_in_out_ RECORD_PROG *this);
PRVFUNC void RecordWaitStopState(_in_out_ RECORD_PROG *this);

#ifdef XTVSER_FEATURE_BDL
PRVFUNC void RecordWaitStopBDLCEsState(_in_out_ RECORD_PROG *this);
#endif
PRVFUNC void RecordWaitReleaseState(_in_out_ RECORD_PROG *this);
PRVFUNC void RecordHandleEnded(_in_out_ RECORD_PROG *this);
PRVFUNC void RecordHandleRunning(_in_out_ RECORD_PROG *this);
PRVFUNC void RecordHandleStartWarn(_in_out_ RECORD_PROG *this);
PRVFUNC void RecordHandlePlayWarn(_in_out_ RECORD_PROG *this);
PRVFUNC void RecordNextEitError(_in_out_ RECORD_PROG *this);

/*  Notifications handling functions */
PRVFUNC XSTATUS RecordHandlePropertyChanged(_in_ PSC_EVENT_DATA * pEventData);
PRVFUNC XSTATUS RecordHandleGuardTimeChanged(_in_ E_PSC_EVENT event);
PRVFUNC XSTATUS RecordHandleXconChanged(_in_ E_PSC_EVENT event,
											_in_ PSC_EVENT_DATA * pEventData);
PRVFUNC XSTATUS RecordHandleRBPropChanged(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS RecordHandleSFRBPropsChanged(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);

/*  Starting a recording */
PRVFUNC XSTATUS RecordStartRecording(_in_ RECORD_PROG * this);
PRVFUNC XSTATUS RecordStartNewRecording(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS RecordStartAnotherRecording(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ RECORD_PROG *pSecond_record);
PRVFUNC XSTATUS RecordSetStartingReason(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS RecordSetRecordingStatus (_in_ RECORD_PROG *this,
										 _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);

/*  Handling a stopped recording */
PRVFUNC XSTATUS RecordHandleCancelled(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS RecordHandleFinished(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS RecordHandleXconLastStopped(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS RecordSetStopStatus (_in_ RECORD_PROG *this,
										 _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS RecordSetRealDuration(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle );
PRVFUNC XSTATUS RecordCalcEndStatus(_in_ RECORD_PROG *this, _out_ XBOOL *pIs_part_end );

#ifdef XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH
PRVFUNC XSTATUS RecordCalcEndStatusIncInterrupt(_in_ RECORD_PROG *this, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _out_ XBOOL *pIs_part_end );
#endif

/*  Storage of schedule related offsets management */
PRVFUNC XSTATUS RecordStoreTimeOffsets(_in_ RECORD_PROG *this);
PRVFUNC XSTATUS RecordSetStoreOffsetsTimer(_in_ RECORD_PROG *this);
PRVFUNC XSTATUS RecordHandleStoreOffsetsTimer (_in_out_ ALARM_ABS *pAlarm);
PRVFUNC XSTATUS RecordSetStoreGTREXOffsets(_in_out_ RECORD_PROG *this, _in_ E_XCATALOG_PROP prop);

/*  EIT management */
PRVFUNC XSTATUS RecordProcessCurrentEIT(_in_ RECORD_PROG *this,
										_out_ XBOOL *pIs_eit_exist, _out_ E_RECORD_INPUT *pEit_input);
PRVFUNC XSTATUS RecordIsUseEIT (_in_ RECORD_PROG *this, _in_ XBOOL is_start, _out_ XBOOL *pIs_eit_input_used);
PRVFUNC XSTATUS RecordHandleEITInfo(_in_ RECORD_PROG *this);
PRVFUNC XSTATUS RecordStoreEITInfo (_in_ RECORD_PROG *this, _in_ PANEL_EVENT_INFO *eit_info);
PRVFUNC XSTATUS RecordStoreNextEITInfo (_in_ RECORD_PROG *this);
PRVFUNC XSTATUS RecordGetEITState(_in_ RECORD_PROG *this, _out_  XBOOL *pIs_eit_exist);
PRVFUNC XSTATUS RecordAddLinkedEit (_in_ RECORD_PROG *this);
PRVFUNC XSTATUS RecordSendProcessEITMsg(_in_ RECORD_PROG *this);

/* Recording related functions */
PRVFUNC XSTATUS RecordCheckSetRBState(_in_ RECORD_PROG *this);
PRVFUNC XSTATUS RecordSetLED(void);
PRVFUNC XBOOL   RecordIsReasonNonRecordingError (XRECORD_REASON  rec_reason);
PRVFUNC XSTATUS RecordCheckEndRBEvent(_in_ RECORD_PROG *this, _out_ XBOOL *is_stop_on_time);
PRVFUNC XSTATUS RecordGetNextTimerInput(_in_ RECORD_PROG *this, _out_ XTIME *timer_time, _out_ E_RECORD_INPUT *timer_input);
PRVFUNC XSTATUS RecordAllocateTuner(_in_ RECORD_PROG *this);
PRVFUNC XSTATUS RecordReleaseTuner(_in_ RECORD_PROG *this);
PRVFUNC XSTATUS RecordSendNotify(_in_ RECORD_PROG *this, _in_ E_PSC_EVENT psc_event);
PRVFUNC XSTATUS RecordRBToggleOff(_in_ RECORD_PROG *this);
PRVFUNC XSTATUS RecordCheckIfOnRBConnID (_in_ RECORD_PROG *this, _out_ RB_HANDLE *rbHandle, _out_ XBOOL *isOnRbConnId);
#ifdef XTVSER_FEATURE_TBR_KEEP_MAX_RATING
PRVFUNC XSTATUS RecordStoreRatingForTBRFromEIT (_in_ RECORD_PROG *this, _in_ PANEL_EVENT_INFO *eit_info);
#endif


/*  General functions */
PKGFUNC XSTATUS RecordSendMessage(_in_  XMSG *pMsg);
PKGFUNC XSTATUS RecordGetCatalogHandle(_out_ XCATHANDLE *pCat_handle);
PKGFUNC XSTATUS RecordLock(void);
PKGFUNC XSTATUS RecordUnlock(void);

/*  FSM management functions */
PRVFUNC XSTATUS RecordHandleFSMInput(_in_ RECORD_PROG * this, _in_ E_RECORD_INPUT fsm_input, _in_ XBOOL is_async);
PRVFUNC XSTATUS RecordGetFSMState(_in_ RECORD_PROG * this,
									 _out_ E_RECORD_INT_STATES *pInternal_rec_state);
PRVFUNC XSTATUS RecordSetFSMTimer(_in_ RECORD_PROG *this,
									_in_ XTIME alarm_time, _in_ E_RECORD_INPUT alarm_input);
PRVFUNC XSTATUS RecordClearFSMTimer(_in_ RECORD_PROG *this);
PRVFUNC XSTATUS RecordHandleFSMTimer (_in_out_ ALARM_ABS *pAlarm);
#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u)	/* if some debug code needs to be generated */
PRVFUNC XSTATUS RecordGetStateStr(_in_ RECORD_STATE  rec_state, _out_ char *state_str);
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	*/
PRVFUNC XSTATUS RecordGetExternalState(_in_ RECORD_PROG * this, _out_ RECORD_STATE  *pRecord_state);

/*  Record objects management functions */
PRVFUNC XSTATUS RecordAllocateNew(_in_ XPROGRAM_ID prog_id,
									_out_ RECORD_PROG **ppNew_record_prog, _out_ XBOOL *pIs_new);
PRVFUNC XSTATUS RecordInitializeEntry(_in_  RECORD_PROG *this);
PRVFUNC XSTATUS RecordFree(_in_ RECORD_PROG * this);
PRVFUNC XSTATUS RecordDelSameContent(_in_ XPROGRAM_ID prog_id);
PRVFUNC XSTATUS RecordGetRecordHandle( _in_ RECORD_PROG * this,
										_out_ RECORD_HANDLE *pRec_handle);
PKGFUNC XSTATUS RecordGetFromRecordHandle( _in_ RECORD_HANDLE rec_handle,
											_out_ RECORD_PROG **ppRecord_prog);
PRVFUNC XSTATUS RecordFindThisByProgram(_in_ XPROGRAM_ID prog_id, _out_ RECORD_PROG **this);
PRVFUNC XSTATUS RecordIsExistAnotherXcon(_in_ RECORD_PROG *this,
										   _in_ XBOOL is_check_stopped,	_out_ XBOOL *pIs_another_xcon );
PRVFUNC XSTATUS RecordGetSameConnIdRecording(_in_ RECORD_PROG *this, _out_ RECORD_PROG **ppSecond_record);

PRVFUNC XSTATUS RecordIsPlatformHDcapable (XBOOL *isHDcapable);
#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
PRVFUNC XSTATUS RecordHandleEvent(_in_ RECORD_PROG *this);
#endif

PRVFUNC	XSTATUS RecordGetProgramHandles(_in_ RECORD_PROG *this,_out_ XCATHANDLE  *pCat_handle,_out_ XPROGHANDLE *pProg_handle);

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
PRVFUNC void RecordHandleTunerAllocFailure (_in_ RECORD_PROG *this);
#endif

/******************************************************************************\
  \Variables
\******************************************************************************/

/* L.R. This makro now defined in fsm.h
#define E(w,x,y,z) {w,x,y,z,#w,#x}
*/

static FSM_ENTRY RecordEntries[] = {

#ifdef XTVSER_FEATURE_BDL
    E(  FSM_ALL_STATES,                 		/* state */
        E_RECORD_INP_ABORT,                 	/* input */
        E_RECORD_INT_ST_WAIT_STOP_BDL_CES,   	/* new state */
        (FSM_ACTION)RecordWaitStopBDLCEsState ), /* action */

	E(  E_RECORD_INT_ST_WAIT_STOP_BDL_CES,      /* state */
        E_RECORD_INP_BDL_CES_STOPPED,           /* input */
        E_RECORD_INT_ST_WAIT_STOP,   			/* new state */
        (FSM_ACTION)RecordWaitStopState ),      /* action */
#else
	E(  FSM_ALL_STATES,                 		/* state */
        E_RECORD_INP_ABORT,                 	/* input */
        E_RECORD_INT_ST_WAIT_STOP,   			/* new state */
        (FSM_ACTION)RecordWaitStopState ),      /* action */
#endif

    E(  FSM_ALL_STATES,                 		/* state */
        E_RECORD_INP_ERROR,                 	/* input */
        E_RECORD_INT_ST_WAIT_RELEASE,  			/* new state */
        (FSM_ACTION)RecordWaitReleaseState ),   /* action */

    E(  E_RECORD_INT_ST_NULL,   				/* state */
        E_RECORD_INP_RUN,  			 			/* input */
        E_RECORD_INT_ST_PRE_TUNE,				/* new state */
        (FSM_ACTION)RecordPreTuneState ),       /* action */

    E(  E_RECORD_INT_ST_NULL,   				/* state */
        E_RECORD_INP_ABORT,  			 		/* input */
        E_RECORD_INT_ST_NULL,					/* new state */
        (FSM_ACTION)XNULL ),       				/* action */

    E(  E_RECORD_INT_ST_PRE_TUNE,   			/* state */
        E_RECORD_INP_EIT,   					/* input */
        E_RECORD_INT_ST_SGT,					/* new state */
        (FSM_ACTION)RecordSGTState ),  			/* action */

    E(  E_RECORD_INT_ST_PRE_TUNE,     			/* state */
        E_RECORD_INP_NEXT_EIT,   				/* input */
        E_RECORD_INT_ST_PRE_TUNE,      			/* new state */
		(FSM_ACTION)RecordNextEitError ),		/* action */

    E(  E_RECORD_INT_ST_PRE_TUNE,     			/* state */
        E_RECORD_INP_SGT_ARRIVED, 				/* input */
        E_RECORD_INT_ST_SGT,             		/* new state */
        (FSM_ACTION)RecordSGTState ),           /* action */

    E(  E_RECORD_INT_ST_PRE_TUNE,     			/* state */
        E_RECORD_INP_SGT_CHANGED, 				/* input */
        E_RECORD_INT_ST_PRE_TUNE,				/* new state */
        (FSM_ACTION)RecordPreTuneState ),       /* action */

    E(  E_RECORD_INT_ST_PRE_TUNE,     			/* state */
        E_RECORD_INP_EGT_CHANGED, 				/* input */
        E_RECORD_INT_ST_PRE_TUNE,				/* new state */
        (FSM_ACTION)RecordPreTuneState ),       /* action */

    E(  E_RECORD_INT_ST_PRE_TUNE,               /* state */
        E_RECORD_INP_EIT_CHANGED,   			/* input */
        E_RECORD_INT_ST_PRE_TUNE,             	/* new state */
		(FSM_ACTION)RecordPreTuneState ),		/* action */

#ifdef RECORD_EXTENSIONS
    E(  E_RECORD_INT_ST_PRE_TUNE,     			/* state */
        E_RECORD_INP_SREX_CHANGED, 				/* input */
        E_RECORD_INT_ST_PRE_TUNE,				/* new state */
        (FSM_ACTION)RecordPreTuneState ),       /* action */
#endif

    E(  E_RECORD_INT_ST_PRE_TUNE,     			/* state */
        E_RECORD_INP_START_TIME_CHANGED, 		/* input */
        E_RECORD_INT_ST_PRE_TUNE,				/* new state */
        (FSM_ACTION)RecordPreTuneState ),       /* action */

    E(  E_RECORD_INT_ST_PRE_TUNE,     			/* state */
        E_RECORD_INP_RB_STATE_CHANGED,			/* input */
        E_RECORD_INT_ST_PRE_TUNE,				/* new state */
        (FSM_ACTION)RecordPreTuneState),  		/* action */


#ifdef RECORD_EXTENSIONS
    E(  E_RECORD_INT_ST_SGT,   					/* state */
        E_RECORD_INP_EIT,   					/* input */
        E_RECORD_INT_ST_SREX,					/* new state */
		(FSM_ACTION)RecordSREXState ),			/* action */
#else
    E(  E_RECORD_INT_ST_SGT,   					/* state */
        E_RECORD_INP_EIT,   					/* input */
        E_RECORD_INT_ST_BODY,					/* new state */
		(FSM_ACTION)RecordBodyState ),			/* action */
#endif
    E(  E_RECORD_INT_ST_SGT,                    /* state */
        E_RECORD_INP_NEXT_EIT,   				/* input */
        E_RECORD_INT_ST_SGT,              		/* new state */
		(FSM_ACTION)RecordNextEitError ),		/* action */

#ifdef RECORD_EXTENSIONS
    E(  E_RECORD_INT_ST_SGT,                    /* state */
        E_RECORD_INP_SREX_ARRIVED,  			/* input */
        E_RECORD_INT_ST_SREX,                	/* new state */
		(FSM_ACTION)RecordSREXState ),			/* action */

#else
    E(  E_RECORD_INT_ST_SGT,                    /* state */
        E_RECORD_INP_START_TIME_ARRIVED,  		/* input */
        E_RECORD_INT_ST_BODY,                	/* new state */
		(FSM_ACTION)RecordBodyState ),			/* action */
#endif

    E(  E_RECORD_INT_ST_SGT,                    /* state */
        E_RECORD_INP_RUNNING,   				/* input */
        E_RECORD_INT_ST_SGT,                	/* new state */
		(FSM_ACTION)RecordHandleRunning ),		/* action */

    E(  E_RECORD_INT_ST_SGT,                    /* state */
        E_RECORD_INP_SGT_CHANGED,   			/* input */
        E_RECORD_INT_ST_SGT,                	/* new state */
		(FSM_ACTION)RecordSGTState ),			/* action */

    E(  E_RECORD_INT_ST_SGT,                    /* state */
        E_RECORD_INP_EGT_CHANGED,   			/* input */
        E_RECORD_INT_ST_SGT,                	/* new state */
		(FSM_ACTION)RecordSGTState ),			/* action */

#ifdef RECORD_EXTENSIONS
    E(  E_RECORD_INT_ST_SGT,                    /* state */
        E_RECORD_INP_SREX_CHANGED,   			/* input */
        E_RECORD_INT_ST_SGT,                	/* new state */
		(FSM_ACTION)RecordSGTState ),			/* action */
#endif

    E(  E_RECORD_INT_ST_SGT,                    /* state */
        E_RECORD_INP_EIT_CHANGED,   			/* input */
        E_RECORD_INT_ST_SGT,                	/* new state */
		(FSM_ACTION)RecordSGTState ),			/* action */

    E(  E_RECORD_INT_ST_SGT,                    /* state */
        E_RECORD_INP_START_TIME_CHANGED,   		/* input */
        E_RECORD_INT_ST_SGT,                	/* new state */
		(FSM_ACTION)RecordSGTState ),			/* action */

    E(  E_RECORD_INT_ST_SGT,                    /* state */
        E_RECORD_INP_RB_STATE_CHANGED,   		/* input */
        E_RECORD_INT_ST_SGT,                	/* new state */
		(FSM_ACTION)RecordSGTState ),			/* action */

    E(  E_RECORD_INT_ST_SGT,                   /* state */
        E_RECORD_INP_WARN,   					/* input */
        E_RECORD_INT_ST_SGT,             		/* new state */
		(FSM_ACTION)RecordHandleStartWarn ),	/* action */

#ifdef RECORD_EXTENSIONS
    E(  E_RECORD_INT_ST_SREX,   				/* state */
        E_RECORD_INP_EIT,   					/* input */
        E_RECORD_INT_ST_BODY,					/* new state */
		(FSM_ACTION)RecordBodyState ),			/* action */

    E(  E_RECORD_INT_ST_SREX,                   /* state */
        E_RECORD_INP_NEXT_EIT,   				/* input */
        E_RECORD_INT_ST_SREX,              		/* new state */
		(FSM_ACTION)RecordNextEitError ),		/* action */

    E(  E_RECORD_INT_ST_SREX,                   /* state */
        E_RECORD_INP_START_TIME_ARRIVED,  		/* input */
        E_RECORD_INT_ST_BODY,                	/* new state */
		(FSM_ACTION)RecordBodyState ),			/* action */

    E(  E_RECORD_INT_ST_SREX,                   /* state */
        E_RECORD_INP_RUNNING,   				/* input */
        E_RECORD_INT_ST_SREX,                	/* new state */
		(FSM_ACTION)RecordHandleRunning ),		/* action */

    E(  E_RECORD_INT_ST_SREX,                   /* state */
        E_RECORD_INP_SGT_CHANGED,   			/* input */
        E_RECORD_INT_ST_SREX,                	/* new state */
		(FSM_ACTION)RecordSREXState ),			/* action */

    E(  E_RECORD_INT_ST_SREX,                   /* state */
        E_RECORD_INP_EGT_CHANGED,   			/* input */
        E_RECORD_INT_ST_SREX,                	/* new state */
		(FSM_ACTION)RecordSREXState ),			/* action */

    E(  E_RECORD_INT_ST_SREX,                   /* state */
        E_RECORD_INP_SREX_CHANGED,   			/* input */
        E_RECORD_INT_ST_SREX,                	/* new state */
		(FSM_ACTION)RecordSREXState ),			/* action */

    E(  E_RECORD_INT_ST_SREX,                   /* state */
        E_RECORD_INP_EIT_CHANGED,   			/* input */
        E_RECORD_INT_ST_SREX,                	/* new state */
		(FSM_ACTION)RecordSREXState ),			/* action */

    E(  E_RECORD_INT_ST_SREX,                   /* state */
        E_RECORD_INP_START_TIME_CHANGED,   		/* input */
        E_RECORD_INT_ST_SREX,                	/* new state */
		(FSM_ACTION)RecordSREXState ),			/* action */

    E(  E_RECORD_INT_ST_SREX,                   /* state */
        E_RECORD_INP_RB_STATE_CHANGED,   		/* input */
        E_RECORD_INT_ST_SREX,                	/* new state */
		(FSM_ACTION)RecordSREXState ),			/* action */
#endif

    E(  E_RECORD_INT_ST_BODY,                   /* state */
        E_RECORD_INP_WARN,   					/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordHandlePlayWarn ),			/* action */

   E(  E_RECORD_INT_ST_BODY,                   /* state */
        E_RECORD_INP_NEXT_EIT,   				/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordBodyState ),			/* action */

    E(  E_RECORD_INT_ST_BODY,                   /* state */
        E_RECORD_INP_EIT,   					/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordBodyState), 			/* action */

#ifdef RECORD_EXTENSIONS
    E(  E_RECORD_INT_ST_BODY,                   /* state */
        E_RECORD_INP_END_TIME_ARRIVED,   		/* input */
        E_RECORD_INT_ST_EREX,             		/* new state */
		(FSM_ACTION)RecordEREXState ),			/* action */
#else
   E(  E_RECORD_INT_ST_BODY,                   /* state */
        E_RECORD_INP_END_TIME_ARRIVED,   		/* input */
        E_RECORD_INT_ST_EGT,             		/* new state */
		(FSM_ACTION)RecordEGTState ),			/* action */
#endif

    E(  E_RECORD_INT_ST_BODY,                   /* state */
        E_RECORD_INP_RUNNING,   				/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordHandleRunning),		/* action */

    E(  E_RECORD_INT_ST_BODY,                   /* state */
        E_RECORD_INP_SGT_CHANGED,   			/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordBodyState),			/* action */

    E(  E_RECORD_INT_ST_BODY,                   /* state */
        E_RECORD_INP_EGT_CHANGED,   			/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordBodyState),			/* action */

#ifdef RECORD_EXTENSIONS
    E(  E_RECORD_INT_ST_BODY,                   /* state */
        E_RECORD_INP_EREX_CHANGED,   			/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordBodyState),			/* action */
#endif

    E(  E_RECORD_INT_ST_BODY,                   /* state */
        E_RECORD_INP_EIT_CHANGED,   			/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordBodyState),			/* action */

    E(  E_RECORD_INT_ST_BODY,                   /* state */
        E_RECORD_INP_START_TIME_CHANGED,   		/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordBodyState),			/* action */

    E(  E_RECORD_INT_ST_BODY,                  	/* state */
        E_RECORD_INP_DURATION_CHANGED,   		/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordBodyState),			/* action */

    E(  E_RECORD_INT_ST_BODY,                  	/* state */
        E_RECORD_INP_RB_STATE_CHANGED,   		/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordBodyState),			/* action */

#ifdef RECORD_EXTENSIONS
    E(  E_RECORD_INT_ST_EREX,                   /* state */
        E_RECORD_INP_EIT,   					/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordBodyState),			/* action */

    E(  E_RECORD_INT_ST_EREX,                   /* state */
        E_RECORD_INP_EREX_ARRIVED,   			/* input */
        E_RECORD_INT_ST_EGT,             		/* new state */
		(FSM_ACTION)RecordEGTState),			/* action */

    E(  E_RECORD_INT_ST_EREX,                    /* state */
        E_RECORD_INP_RUNNING,   				/* input */
        E_RECORD_INT_ST_EREX,             		/* new state */
		(FSM_ACTION)RecordHandleRunning),		/* action */

    E(  E_RECORD_INT_ST_EREX,                   /* state */
        E_RECORD_INP_SGT_CHANGED,   			/* input */
        E_RECORD_INT_ST_EREX,             		/* new state */
		(FSM_ACTION)RecordEREXState),			/* action */

    E(  E_RECORD_INT_ST_EREX,                   /* state */
        E_RECORD_INP_EGT_CHANGED,   			/* input */
        E_RECORD_INT_ST_EREX,             		/* new state */
		(FSM_ACTION)RecordEREXState),			/* action */

    E(  E_RECORD_INT_ST_EREX,                   /* state */
        E_RECORD_INP_EREX_CHANGED,   			/* input */
        E_RECORD_INT_ST_EREX,             		/* new state */
		(FSM_ACTION)RecordEREXState),			/* action */

    E(  E_RECORD_INT_ST_EREX,                   /* state */
        E_RECORD_INP_EIT_CHANGED,   			/* input */
        E_RECORD_INT_ST_EREX,             		/* new state */
		(FSM_ACTION)RecordEREXState),			/* action */

    E(  E_RECORD_INT_ST_EREX,                   /* state */
        E_RECORD_INP_START_TIME_CHANGED,   		/* input */
        E_RECORD_INT_ST_EREX,             		/* new state */
		(FSM_ACTION)RecordEREXState),			/* action */

    E(  E_RECORD_INT_ST_EREX,                   /* state */
        E_RECORD_INP_DURATION_CHANGED,   		/* input */
        E_RECORD_INT_ST_EREX,             		/* new state */
		(FSM_ACTION)RecordEREXState),			/* action */

    E(  E_RECORD_INT_ST_EREX,                   /* state */
        E_RECORD_INP_RB_STATE_CHANGED,   		/* input */
        E_RECORD_INT_ST_EREX,             		/* new state */
		(FSM_ACTION)RecordEREXState),			/* action */
#endif

    E(  E_RECORD_INT_ST_EGT,                    /* state */
        E_RECORD_INP_EIT,   					/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordBodyState),			/* action */

    E(  E_RECORD_INT_ST_EGT,                    /* state */
        E_RECORD_INP_PREV_EIT,   				/* input */
        E_RECORD_INT_ST_BODY,             		/* new state */
		(FSM_ACTION)RecordBodyState),			/* action */

#ifdef XTVSER_FEATURE_BDL
    E(  E_RECORD_INT_ST_EGT,                    /* state */
        E_RECORD_INP_EGT_ARRIVED,   			/* input */
        E_RECORD_INT_ST_WAIT_STOP_BDL_CES,             	/* new state */
		(FSM_ACTION)RecordWaitStopBDLCEsState),		/* action */
#else
	E(  E_RECORD_INT_ST_EGT,                    /* state */
        E_RECORD_INP_EGT_ARRIVED,   			/* input */
        E_RECORD_INT_ST_WAIT_STOP,             	/* new state */
		(FSM_ACTION)RecordWaitStopState),
#endif
    E(  E_RECORD_INT_ST_EGT,                    /* state */
        E_RECORD_INP_RUNNING,   				/* input */
        E_RECORD_INT_ST_EGT,             		/* new state */
		(FSM_ACTION)RecordHandleRunning),		/* action */

    E(  E_RECORD_INT_ST_EGT,                    /* state */
        E_RECORD_INP_SGT_CHANGED,   			/* input */
        E_RECORD_INT_ST_EGT,             		/* new state */
		(FSM_ACTION)RecordEGTState),			/* action */

    E(  E_RECORD_INT_ST_EGT,                    /* state */
        E_RECORD_INP_EGT_CHANGED,   			/* input */
        E_RECORD_INT_ST_EGT,             		/* new state */
		(FSM_ACTION)RecordEGTState),			/* action */

    E(  E_RECORD_INT_ST_EGT,                    /* state */
        E_RECORD_INP_EIT_CHANGED,   			/* input */
        E_RECORD_INT_ST_EGT,             		/* new state */
		(FSM_ACTION)RecordEGTState),			/* action */

    E(  E_RECORD_INT_ST_EGT,                    /* state */
        E_RECORD_INP_START_TIME_CHANGED,   		/* input */
        E_RECORD_INT_ST_EGT,             		/* new state */
		(FSM_ACTION)RecordEGTState),			/* action */

    E(  E_RECORD_INT_ST_EGT,                    /* state */
        E_RECORD_INP_DURATION_CHANGED,   		/* input */
        E_RECORD_INT_ST_EGT,             		/* new state */
		(FSM_ACTION)RecordEGTState),			/* action */

    E(  E_RECORD_INT_ST_EGT,                    /* state */
        E_RECORD_INP_RB_STATE_CHANGED,   		/* input */
        E_RECORD_INT_ST_EGT,             		/* new state */
		(FSM_ACTION)RecordEGTState),			/* action */

    E(  E_RECORD_INT_ST_WAIT_STOP,              /* state */
        E_RECORD_INP_STOPPED,   				/* input */
        E_RECORD_INT_ST_WAIT_RELEASE,        	/* new state */
		(FSM_ACTION)RecordWaitReleaseState),   	/* action */

    E(  E_RECORD_INT_ST_WAIT_STOP,              /* state */
        E_RECORD_INP_ABORT,   					/* input */
        E_RECORD_INT_ST_WAIT_STOP,             	/* new state */
		(FSM_ACTION) XNULL),					/* action */

    E(  E_RECORD_INT_ST_WAIT_RELEASE,           /* state */
        E_RECORD_INP_ABORT,   					/* input */
        E_RECORD_INT_ST_WAIT_RELEASE,         	/* new state */
		(FSM_ACTION) XNULL),					/* action */

    E(  E_RECORD_INT_ST_WAIT_RELEASE,           /* state */
        E_RECORD_INP_ERROR,   					/* input */
        E_RECORD_INT_ST_WAIT_RELEASE,          	/* new state */
		(FSM_ACTION) XNULL),					/* action */

    E(  E_RECORD_INT_ST_WAIT_RELEASE,    		/* state */
        E_RECORD_INP_RELEASED,   				/* input */
        E_RECORD_INT_ST_NULL,					/* new state */
        (FSM_ACTION)RecordHandleEnded )			/* action */

};

/* Stores the currently recording programs */
#ifndef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
static RECORD_PROG RecordPrograms[RECORD_MAX_HANDLES_NUM];
#else
static RECORD_PROG *RecordPrograms=NULL;
#endif
/* For the CleanUp Process to disable Records */
static XBOOL IsRecordDisabled = XFALSE;

/* Device user handle assigned to the pvr_record by xdevman */
XDEVMAN_USER_HANDLE rec_phDeviceUser;

/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS Record_Init(void)
{
	XDEBUG_DEFINE_FUNC("Record_Init")

  	XSTATUS		stat = X_OK;
  	FSM_INIT	init;              /* FSM initialization structure */
  	int			i = 0;

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	if ( RecordPrograms  == NULL)
	{
		RecordPrograms = (RECORD_PROG *) xcalloc(sizeof(RECORD_PROG),RECORD_MAX_HANDLES_NUM);
	}
#endif

  	/* initialize fields to null values */
  	memset(RecordPrograms, 0, sizeof(RECORD_PROG) * RECORD_MAX_HANDLES_NUM);

  	for (i = 0; i < RECORD_MAX_HANDLES_NUM; i++) {
  		/* create an associated finite state machine per item */
		if(RecordPrograms[i].fsm !=0)
			{
			FSM_Term(RecordPrograms[i].fsm );
			RecordPrograms[i].fsm  =0;
			}
  		memset( &init, 0, sizeof(FSM_INIT));

  		init.num_entries  = XELEMENTS(RecordEntries);
  		init.entries      = RecordEntries;
  		init.data		  = (void *)(&(RecordPrograms[i]));
  		strcpy((char *)init.name, "");

  		RecordPrograms[i].fsm = FSM_Init(&init);

		/* Initialize fsm timer */
		RecordPrograms[i].fsm_timer.timer_proc = RecordHandleFSMTimer;
		RecordPrograms[i].fsm_timer.userdata   = (void *)(&(RecordPrograms[i]));


		/* Initialize store offsets timer */
		RecordPrograms[i].store_offsets_timer.timer_proc = RecordHandleStoreOffsetsTimer;
		RecordPrograms[i].store_offsets_timer.userdata   = (void *)(&(RecordPrograms[i]));

		/* set program id to illegal -  indicates that entry is not in use */
		RecordPrograms[i].prog_id = XPROGRAM_ID_ILLEGAL;

  	}

  	XDEVMAN_AddDevicesUser((XCHAR *)"PVR_RECORD", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, &rec_phDeviceUser);
	XDEBUG_LOW_REPORT_1(0u,"Added user PVR_RECORD to XDEVMAN, rec_phDeviceUser=%d",rec_phDeviceUser);


  	return stat;
}

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
PUBFUNC XSTATUS Record_ReleaseFsm(void)
{
    int i =0;
    /* Clear the FSMs for the record modules. */
    for( i = 0; i < RECORD_MAX_HANDLES_NUM; i++ )
    {
        if( 0 == RecordPrograms[i].fsm )
            continue;
        FSM_Term( RecordPrograms[i].fsm );
        RecordPrograms[i].fsm = 0;
    }
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	if(RecordPrograms != NULL)
	{
		xfree(RecordPrograms);
		RecordPrograms =NULL;
	}
#endif


    return X_OK;

}
#endif

/*===========================================================================*/
/*!!!*/
/* This Function must not be called by PSC itself */
PUBFUNC XSTATUS Record_Term(void)
{
	XDEBUG_DEFINE_FUNC("Record_Term")

  	XSTATUS	stat = X_OK;
    RECORD_HANDLE   recHandles[RECORD_MAX_HANDLES_NUM];
    XULONG          ticksPerSec = 0;
    XULONG          num = 0;
    XUSHORT         i = 0;
    XBOOL           PendingStop = XTRUE;
	RECORD_PROG		*record_prog = XNULL;
	E_RECORD_INT_STATES internal_rec_state = E_RECORD_INT_ST_NULL;  /* internal FSM state */
	XBOOL			is_cancel; /* indicate whether to cancel (or finish) the recording */
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	PSC_RCM_JOB_HANDLE rcmJobHandle = PSC_RCM_JOB_HANDLE_ILLEGAL;
#endif
	/* Loop until all recordings are completely stopped */
    while (PendingStop == XTRUE) {
        PendingStop = XFALSE;
        stat = Record_GetHandles(RECORD_MAX_HANDLES_NUM, recHandles, &num);
        if (stat == X_OK) {

			/* Loop through all existing recordings, initiating shut down if needed */
            for (i=0 ; i<num && i<RECORD_MAX_HANDLES_NUM ; i++) {

				PendingStop = XTRUE;

				/* Obtain the internal state of the recording */
				stat = RecordGetFromRecordHandle(recHandles[i], &record_prog);
				if (stat == X_OK) {
					stat = RecordGetFSMState( record_prog, &internal_rec_state);
				}

				if (stat == X_OK) {
	 				/* Determine whether to initiate shutdown, and      */
					/* whether to cancel" the recording or "finish" it. */
					switch (internal_rec_state) {

					/* A recording in PRE_TUNE state should be cancelled (i.e. re-queued). */
					case E_RECORD_INT_ST_PRE_TUNE:
						is_cancel = XTRUE;
						break;
					/* A recording on its way "out" should be left alone for the PSC to handle */
					case E_RECORD_INT_ST_WAIT_STOP:
					case E_RECORD_INT_ST_WAIT_RELEASE:
						continue;

					/* Active recordings should be cancelled */
					default:
						is_cancel = XFALSE;
						break;
					}

					/* Stop the recording */
					stat = Record_Stop(recHandles[i], is_cancel);
					/* Ignore Record_Stop status: All recordings MUST be stopped. */
					stat = X_OK;
				}
            }
        }

		/* Wait a short time before checking the recording list again */
	    ticksPerSec = X_NDS_OS_Time_Tick_Per_Sec();
		X_NDS_OS_Time_Delay((unsigned long)(0.1 * ticksPerSec));
  	}

	/* Clear the FSMs for the record modules. */
	for( i = 0; i < RECORD_MAX_HANDLES_NUM; i++ )
	{
		if( 0 == RecordPrograms[i].fsm )
			continue;
		FSM_Term( RecordPrograms[i].fsm );
		RecordPrograms[i].fsm = 0;
	}

	XDEVMAN_RemoveDevicesUser(rec_phDeviceUser, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);

#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT  /*Prasanna */
	if(RecordPrograms != NULL)
	{
		xfree(RecordPrograms);
		RecordPrograms =NULL;
	}
#endif
  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_DebugDisplay(void)
{
	XDEBUG_DEFINE_FUNC("")

  	XSTATUS			stat = X_OK;

#ifdef PSC_DEBUG_ON

  	XSTATUS			lock_stat = X_ERROR;
	RECORD_HANDLE	rec_handle = RECORD_HANDLE_ILLEGAL;     /* handle associated with the current entry */
	RECORD_STATE	rec_state = E_RECORD_STATE_UNDEF;       /* state of current entry */
	XUCHAR			file_name[PSC_MAX_FILE_NAME];			/* rec file name */
	char			state_str[MAX_STATE_STRING_LEN] = "";  /* string representing entry */
	int				i = 0;

	UNUSED_ARG(state_str)
	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		XDEBUG_LOW_REPORT_0(0u,"========== recording program =========\n");
		/* print info per each valid entry in the array */
  		for (i = 0; i < RECORD_MAX_HANDLES_NUM; i++) {
			if (RecordPrograms[i].prog_id != XPROGRAM_ID_ILLEGAL) {
				/* obtaing external handle */
				if (stat  ==  X_OK) {
                    stat = RecordGetRecordHandle (&(RecordPrograms[i]), &rec_handle);
				}
				/* obtain the external state and convert it to string */
				if (stat  ==  X_OK) {
                    stat = Record_GetState (rec_handle, &rec_state);
				}
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	/* if some debug code needs to be generated */
				if (stat  ==  X_OK) {
                    stat = RecordGetStateStr (rec_state, state_str);
				}
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	*/
				if (stat  ==  X_OK) {
                    stat = Record_GetFileName (rec_handle, file_name);
				}
				/* print information regarging the entry */
				XDEBUG_LOW_REPORT_6(0u,"%d] rec_handle:0x%x, prog_id: %d, xcon: %d, file name: %s, state: %s\n", i, rec_handle, RecordPrograms[i].prog_id,
									RecordPrograms[i].xcon, file_name, state_str);
			}
		}
		XDEBUG_LOW_REPORT_0(0u,"======================================\n");
	}
	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

#endif /* PSC_DEBUG_ON */

#ifdef XTVSER_FEATURE_BDL
	RecordBDL_DebugDisplay();
#endif /* XTVSER_FEATURE_BDL */
	return stat;
}

/*===========================================================================*/
/* NOTE: handling of the notifications may result in other actions which are
	done synchronously, this is done in order to be	consistent with the old
	code. */
PUBFUNC XSTATUS Record_Notify(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData)
{
	XDEBUG_DEFINE_FUNC("Record_Notify")

  	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		/* pass notification to the appropriate function according to type of change */
		switch (event) {
			case E_PSC_EVENT_CATALOG_PROP_CHANGED:
				switch (pEventData -> catalog_data.prop_num) {
	   				/* handle only the relevant property changes */
					case E_XCATALOG_PROP_START_TIME:
					case E_XCATALOG_PROP_DURATION:
#ifdef RECORD_EXTENSIONS
					case E_XCATALOG_PROP_START_TIME_EXTENSION:
					case E_XCATALOG_PROP_END_TIME_EXTENSION:
#endif
					case E_XCATALOG_PROP_STRATEGY_LINK:
					case E_XCATALOG_PROP_IS_RECORD_LED_ON:
					case E_XCATALOG_PROP_IS_ENABLE_GT_USE:
					case E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE:
					case E_XCATALOG_PROP_REVIEW_BUFFER:
					case E_XCATALOG_PROP_SAVE_FROM_RB:
					case E_XCATALOG_PROP_TEMP_SRB:
					case E_XCATALOG_PROP_TEMP:
#ifdef XTVSER_FEATURE_EGT_EXTENSION
					case E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION:
#endif
		                stat = RecordHandlePropertyChanged (pEventData);
						break;
					default:
						break;
				} /* switch pEventData -> catalog_data.prop_num */
				break;
			case E_PSC_EVENT_SETUP_SGT_CHANGED:
			case E_PSC_EVENT_SETUP_EGT_CHANGED:
                stat = RecordHandleGuardTimeChanged (event);
				break;
			case E_PSC_EVENT_XCON_RECORD_CREATED:
			case E_PSC_EVENT_XCON_RECORD_DESTROYED:
			case E_PSC_EVENT_XCON_RECORD_START:
			case E_PSC_EVENT_XCON_RECORD_STOPPED:
			case E_PSC_EVENT_XCON_EIT_CHANGED:
			case E_PSC_EVENT_XCON_EIT_NEW_EVENT:
			case E_PSC_EVENT_XCON_EIT_STATE_CHANGED:
			case E_PSC_EVENT_XCON_RECORD_ERROR:
			case E_PSC_EVENT_XCON_RECORD_WARNING:
#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
			case E_PSC_EVENT_XCON_RECORD_EVENT:
#endif
                stat = RecordHandleXconChanged (event, pEventData);
				break;
			default:
				break;
  		} /* switch event*/
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_ReceiveMsg (_in_ XMSG *msg)
{
	XDEBUG_DEFINE_FUNC("Record_ReceiveMsg")

  	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
  	RECORD_PROG *this = XNULL; /* relevant recording object for the message */

#ifdef XTVSER_FEATURE_BDL
	if(msg -> RECORD_MSG_TYPE==E_RECORD_MSG_TYPE_BDL_FSM
		|| msg -> RECORD_MSG_TYPE==E_RECORD_MSG_TYPE_BDL_NOTIFY_BDLM_CONTENT_STATE
		|| msg-> RECORD_MSG_TYPE==E_RECORD_MSG_TYPE_BDL_NOTIFY_BDLM_SESSION_STATE)
	{
		stat = RecordBDL_ReceiveMsg(msg);
		return stat;
	}
#endif /* XTVSER_FEATURE_BDL */
	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}
	/* locate object according to program id */
	if (stat == X_OK) {
        stat = RecordFindThisByProgram (msg -> RECORD_MSG_PROGRAM_ID, &this);
	}
	/* dispatch message to the appropriate message according to the msg type */
	if (stat == X_OK) {
  		switch (msg -> RECORD_MSG_TYPE) {
			case E_RECORD_MSG_TYPE_FSM:
				stat = RecordHandleFSMInput (this, (E_RECORD_INPUT)(msg -> RECORD_MSG_FSM_INPUT), XFALSE);
				break;
			case E_RECORD_MSG_TYPE_PROCESS_EIT_INFO:
				XDEBUG_LOW_REPORT_0(0u,"E_RECORD_MSG_TYPE_PROCESS_EIT_INFO received");
                stat = RecordHandleEITInfo (this);
				break;
			case E_RECORD_MSG_TYPE_MARK_SCHEDULE_OFFSET:
				XDEBUG_LOW_REPORT_0(0u,"E_RECORD_MSG_TYPE_MARK_SCHEDULE_OFFSET received");
                stat = RecordStoreTimeOffsets (this);
				break;
			default:
				XDEBUG_ASSERT_ZERO ("Unknown message type");
				break;
  		}
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

  	return stat;
}




/*===========================================================================*/
PUBFUNC XSTATUS Record_Start(_in_ XPROGRAM_ID prog_id,
							 _out_ RECORD_HANDLE * pRec_handle)
{
	XDEBUG_DEFINE_FUNC("Record_Start")
	XSTATUS				stat				= X_OK;
  	XSTATUS				lock_stat			= X_ERROR;
	XSTATUS                           handle_stat = X_ERROR;
	RECORD_PROG			*pRecordProg		= XNULL; /* the object of the new recording */
	E_RECORD_INT_STATES rec_state			= E_RECORD_INT_ST_NULL;
	XBOOL				is_new				= XFALSE; /* whether this is a new recording or not */
	XBOOL				is_record_available = XTRUE;
	XBOOL isPVREnabled = XTRUE;
	XPVR_ENABLED_INFO enabledInfo;		/* which PVR activity is enabled/disabled */
	XLOCATOR_EVENT             event_locator;
    XDATA                      data;
    XCATHANDLE                 cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE                prog_handle = XPROGHANDLE_ILLEGAL;
    XFRONTEND_TYPE             frontend_type;
#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
    XBOOL                      is_fusion_rec = XFALSE;
#endif

    XULONG xulong_data = F_XBOOKING_TYPE_UNDEF;



	XDEBUG_LOW_REPORT_1(0u,"Start for prog_id, %d", prog_id);


    if (Record_GetIsRecordDisabled() == XTRUE) {
        return X_ERROR;
    }

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	if (stat == X_OK)
		stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);
	if (stat == X_OK && isPVREnabled == XFALSE &&
		(enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL ||
		 enabledInfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY))
		stat = XSTATUS_PVR_NOT_ENABLED;

	/* check whether MW allows to start recording before starting */
	if (stat == X_OK) {
		stat = XUTIL_IsRecordingAvailable (&is_record_available);
		if ((stat == X_OK) && (is_record_available == XFALSE)) {
			stat = X_ERROR;
		}
	}

	if (stat == X_OK) {

		stat=RecordGetCatalogHandle (&cat_handle);
		XDEBUG_ASSERT (stat == X_OK);

		stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		XDEBUG_ASSERT (stat == X_OK);

		stat=XMW_LOCATOR_MakeNull(&event_locator);
		XDEBUG_ASSERT (stat == X_OK);

#ifdef ENABLE_MIGRATION_OF_FUSION_TO_IVP
		/*
		 * For future bookings in fusion stack, XSI to DVBSI conversion will happen
		 * during PCAT DB TO JOPA DB migration when service list is available.
		 * If it is getting missed, ensuring the conversion happens before record starts
		 */
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FUSION_RECORDING, &is_fusion_rec);
		XDEBUG_ASSERT (stat == X_OK);

		if(is_fusion_rec == XTRUE)
		{
			stat = XUTIL_ConvertXSIToDVBSIByProgHandle(cat_handle,prog_handle);
		}

		XDEBUG_LOW_REPORT_2 (0u, "is_fusion_rec:%d stat:%d", is_fusion_rec, stat);
#endif

		data.data=(XUCHAR*)&event_locator;
		data.length=sizeof(event_locator);
		stat = XCATALOG_GetPropData (
										cat_handle,
										prog_handle,
										E_XCATALOG_PROP_LOCATOR_EVENT,
										&data);
		XDEBUG_ASSERT (stat == X_OK);

		stat=XMW_LOCATOR_GetFrontEndType(
											 &event_locator,
											 &frontend_type );
		if(stat!=X_OK) {

			XDEBUG_LOW_REPORT_0 (0u, "Failed to get front end type" );

			stat = CATALOG_SetFailedEvent(
											cat_handle,
											prog_handle,
											E_XREC_ERROR_UNKNOWN_SERVICE,
											E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK );
			XDEBUG_ASSERT (stat == X_OK);
			stat = XPVR_ERR_UNKOWN_SERVICE;
		}

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
        /*For DRM2Disk feature, recordings to happen in DRM by default; For Xpush events, recording has to happen in
        CA since DRM record is not possible without CA termination and most XPUSH events are PPV*/
        stat = XCATALOG_GetPropNumber (
                            cat_handle,
                            prog_handle,
                            E_XCATALOG_PROP_BOOKING_TYPE,
                            &xulong_data);
        if(stat == X_OK)
        {
            /*For XPUSH events, CA encryption is required*/
            if(xulong_data & F_XBOOKING_TYPE_PUSH)
            {
                stat = XCATALOG_SetPropChar(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE,XCONTENT_ENCRYPTION_TYPE_CA);
            }
            else
            {
                stat = XCATALOG_SetPropChar(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE,XCONTENT_ENCRYPTION_TYPE_DRM);
            }

            if (stat != X_OK)
            {
                XDEBUG_LOW_REPORT_0 (0u, "Failed to update the E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE property" );
            }
        }

#endif
		handle_stat = XCATALOG_FreeProgramHandle(cat_handle,prog_handle );
		XDEBUG_ASSERT(handle_stat==X_OK);
	}
	/* allocate new entry - if program already recording -  will return its record handle */
	if (stat == X_OK) {
        stat = RecordAllocateNew (prog_id, &pRecordProg, &is_new);
	}

	XDEBUG_LOW_REPORT_2(0u,"After call to RecordAllocateNew, %d, isnew : %d", stat, is_new);

	/* if the program is not already recording - initiate a new recording */
	if ((stat == X_OK) && (is_new == XTRUE)) {
		/* initiate recording */
		if (stat == X_OK) {
            stat = RecordStartRecording (pRecordProg);
		}

		XDEBUG_LOW_REPORT_1(0u,"After call to RecordStartRecording, %d", stat);

		if (stat != X_OK) {
            /* if recording failed to initiate - releasing the entry */
            if ((stat != XSTATUS_TUNER_CONFLICT) && (stat != RECORD_ERR_OUT_OF_DISK)) {
                RecordReleaseTuner(pRecordProg);
            }
            if ((pRecordProg -> is_first == XTRUE) && (pRecordProg -> xcon != XCONNECTION_INVALID)) {
				XDEBUG_LOW_REPORT_1(0u,"Panel Stop called for prog_id, %d", prog_id);
				PANEL_Stop (pRecordProg -> xcon, XSTOP_MODE_DEFAULT);
                PANEL_AllowRelease (pRecordProg -> xcon);
            }
            RecordFree (pRecordProg);
            /* return illegal handle to the calling function */
            *pRec_handle = RECORD_HANDLE_ILLEGAL;

        }
	} else {
		/* if found an old recording in wait for stop state - return error on the start request */
		if (stat == X_OK) {
            stat = RecordGetFSMState (pRecordProg, &rec_state);
		}
		if ((stat == X_OK) && ((rec_state == E_RECORD_INT_ST_WAIT_RELEASE) || (rec_state == E_RECORD_INT_ST_WAIT_STOP))) {
			stat = RECORD_ERR_ALREADY_RECORDING;
		}
	}
	/* find the external handle of that object */
	if (stat == X_OK) {
        stat = RecordGetRecordHandle (pRecordProg, pRec_handle);
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	//XDEBUG_LOW_REPORT_3(0u,"started recording prog_id:%d, record handle:0x%x, stat:%d \n",prog_id, *pRec_handle, stat);
	if (stat == X_OK) {
		XDEBUG_MILESTONE_4( 0u, "started recording prog_id:%d, xcon:%d, record handle:0x%x, stat:%d \n",prog_id, pRecordProg -> xcon, *pRec_handle, stat);
	}
	else {
		XDEBUG_MILESTONE_3( 0u, "started recording prog_id:%d, record handle:0x%x, stat:%d \n",prog_id, *pRec_handle, stat);
	}

	if (pRecordProg != XNULL) {
		MIL_LOG_2(stat, START_RECORDING_REQUEST__PROG_ID_d_XCON_d, prog_id, pRecordProg -> xcon);
	}
	else {
		MIL_LOG_2(stat, START_RECORDING_REQUEST__PROG_ID_d_XCON_d, prog_id, XCONNECTION_INVALID);
	}
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_Stop(_in_  RECORD_HANDLE rec_handle,
							_in_  XBOOL is_cancel)
{
	XDEBUG_DEFINE_FUNC("Record_Stop")

	XSTATUS				stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	XSTATUS				handle_stat = X_ERROR;
	RECORD_PROG			*this = XNULL;   /* recording program object */
	XCATHANDLE			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE			prog_handle = XPROGHANDLE_ILLEGAL;
    RB_HANDLE			rb_handles[RB_MAX_HANDLE]; /* handles of review buffer */
    XPROGRAM_ID			rb_prog_id = XPROGRAM_ID_ILLEGAL; /* id of current RB */
	XULONG				rb_handles_num = 0; /* number of rb handles */
	int i = 0;

	XDEBUG_LOW_REPORT_2(0u,"Start for rec_handle %d, is_cancel: %d", rec_handle, is_cancel);

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* fetch the recording program object according to the record handle */
	if (stat == X_OK) {
        stat = RecordGetFromRecordHandle (rec_handle, &this);
	}
	/* fetch handle to the DB for the program */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}

	/*set internal status to stop record requested if stop wasn't already requested */
	if ((stat == X_OK) && (this -> has_been_stopped == XFALSE)) {
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,E_INTERNAL_REC_STOP_REQ,XTRUE);
	}

	XDEBUG_LOW_REPORT_1(0u,"Stopping prog_id: %d", this -> prog_id);

  	/* cancelling a current RB program is not allowed */
	if ((stat == X_OK) && (is_cancel == XTRUE)) {
        stat = RB_GetHandles(RB_MAX_HANDLE, rb_handles, &rb_handles_num);
        if (stat == X_OK) {
            for (i = 0 ; ((i < (int)(rb_handles_num)) && (i < RB_MAX_HANDLE)) ; i++) {
                stat = RB_GetProgram (rb_handles[i], &rb_prog_id);
                if (stat == X_OK) {
                    if (rb_prog_id == this -> prog_id) {
                        stat = XSTATUS_IN_USE;
                    }
                }
            }
        }
	}

	/* notify other PSC modules that recording begins stopping process */
	if (stat == X_OK) {
		stat=RecordSendNotify (this, E_PSC_EVENT_RECORD_STOPPING);
	}
	/* send internal message to initiate the stop process */
	if (stat == X_OK) {
		this -> is_cancel = is_cancel;
		stat = RecordHandleFSMInput (this, E_RECORD_INP_ABORT, XFALSE);
	}

	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"stopped recording requested record handle:0x%x, is_cancel = %d, stat:%d \n", rec_handle, is_cancel, stat);

	if (stat == X_OK) {
		XDEBUG_MILESTONE_5( 0u,"stopped recording prog_id:%d, xcon:%d, record handle:0x%x, is_cancel=%d, stat:%d \n",
			this -> prog_id, this -> xcon, rec_handle, is_cancel, stat);
	}
	else {
		XDEBUG_MILESTONE_3( 0u,"stopped recording record handle:0x%x, is_cancel = %d, stat:%d \n", rec_handle, is_cancel, stat);
	}

	if (this != XNULL) {
		MIL_LOG_3(
			stat,
			STOP_RECORDING_REQUEST__PROG_ID_d_XCON_d_IS_CANCEL_d,
			this->prog_id,
			this->xcon,
			is_cancel);
	} else {
		MIL_LOG_3(
			stat,
			STOP_RECORDING_REQUEST__PROG_ID_d_XCON_d_IS_CANCEL_d,
			XPROGRAM_ID_ILLEGAL,
			XCONNECTION_INVALID,
			is_cancel);
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_RetryResourceAllocation(_in_  RECORD_HANDLE rec_handle)
{
	XDEBUG_DEFINE_FUNC("Record_RetryResourceAllocation")

	XSTATUS				stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	RECORD_PROG			*this = XNULL;   /* recording program object */

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* fetch the recording program object according to the record handle */
	if (stat == X_OK) {
        stat = RecordGetFromRecordHandle (rec_handle, &this);
	}
	/* retry to allocate the tuner if recording has not already been stopped */
	if ((stat == X_OK) && (this -> has_been_stopped == XFALSE)) {
		stat = RecordAllocateTuner (this);
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	XDEBUG_HIGH_REPORT_2(0u,"finished. record handle:0x%x, stat:%d \n", rec_handle, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetState(_in_  RECORD_HANDLE rec_handle,
								_out_ RECORD_STATE *pRecord_state)
{
	XDEBUG_DEFINE_FUNC("Record_GetState")

	XSTATUS			stat = X_OK;
  	XSTATUS			lock_stat = X_ERROR;
	RECORD_PROG		*this = XNULL;   /* recording program object */

	*pRecord_state = E_RECORD_STATE_UNDEF;

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* fetch the recording program object according to the record handle */
	if (stat == X_OK) {
        stat = RecordGetFromRecordHandle (rec_handle, &this);
	}

	/* obtain the external state */
	if (stat == X_OK) {
		stat = RecordGetExternalState (this, pRecord_state);
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

   return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetSetState(_in_  RECORD_HANDLE rec_handle,
							       _out_ RECORD_STATE *pRecord_state)

{
	XDEBUG_DEFINE_FUNC("Record_GetSetState")

	XSTATUS				stat = X_OK;
	XSTATUS			    lock_stat = X_ERROR;
	E_RECORD_INT_STATES internal_rec_state = E_RECORD_INT_ST_NULL;  /* internal FSM state */
	E_RECORD_INPUT		timer_input = E_RECORD_INP_NULL;
	XTIME				current_time = XTIME_NULL;
	XTIME				temp_time = XTIME_NULL;
	RECORD_PROG	    	*this = XNULL;   /* recording program object */
	XBOOL				is_eit_input_used = XFALSE;
	XBOOL				is_eit_exist = XFALSE;
	E_RECORD_INPUT		eit_input = E_RECORD_INP_NULL;
	XBOOL				case1 = XFALSE;
	XBOOL				case2 = XFALSE;
	XBOOL				case3 = XFALSE;

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* fetch the recording program object according to the record handle */
	if (stat == X_OK) {
        stat = RecordGetFromRecordHandle (rec_handle, &this);
	}


	/* obtain internal FSM state */
	if (stat == X_OK) {
        stat = RecordGetFSMState (this, &internal_rec_state);
	}

	/* this code is for overriding edge cases when the query comes before timer notification arrives */
   	if (stat == X_OK) {
		stat = TDATE_GetCurrent (&current_time);
	}
	/* case for querying pre-tune when it should already be in SGT or body */
	if ((stat == X_OK) && (internal_rec_state == E_RECORD_INT_ST_PRE_TUNE)) {
		stat = RecordGetNextTimerInput (this, &temp_time, &timer_input);
		XDEBUG_LOW_REPORT_2(0u,"After call to RecordGetNextTimerInput actual_start_time: %d, timer_input: %d", temp_time.time, timer_input);
		if ((stat == X_OK) && (TDATE_Compare (temp_time, current_time) <= 0)) {
			XDEBUG_HIGH_REPORT_3(0u,"changing state from %d, temp_time = 0x%x, current_time = 0x%x",
								internal_rec_state, temp_time.time, current_time.time);
			stat = RecordHandleFSMInput (this, timer_input, XFALSE);
			/* re-check state because it changed */
			if (stat == X_OK) {
        		stat = RecordGetFSMState (this, &internal_rec_state);
			}
		}
	}

	/* case for querying pre-tune when it should already be in SGT or body */
	if ((stat == X_OK) && (internal_rec_state == E_RECORD_STATE_SGT)) {
		stat = RecordGetNextTimerInput (this, &temp_time, &timer_input);
		XDEBUG_LOW_REPORT_2(0u,"After call to RecordGetNextTimerInput actual_start_time: %d, timer_input: %d", temp_time.time, timer_input);
		if ((stat == X_OK) && (TDATE_Compare (temp_time, current_time) <= 0)) {
			XDEBUG_HIGH_REPORT_3(0u,"changing state from %d, temp_time = 0x%x, current_time = 0x%x",
								internal_rec_state, temp_time.time, current_time.time);
			stat = RecordHandleFSMInput (this, timer_input, XFALSE);
			/* re-check state because it changed */
			if (stat == X_OK) {
        		stat = RecordGetFSMState (this, &internal_rec_state);
			}
		}
	}

#ifdef RECORD_EXTENSIONS
	if ((stat == X_OK) && (internal_rec_state == E_RECORD_INT_ST_SREX)) {
		stat = RecordGetNextTimerInput (this, &temp_time, &timer_input);
		XDEBUG_LOW_REPORT_2(0u,"After call to RecordGetNextTimerInput actual_start_time: %d, timer_input: %d", temp_time.time, timer_input);
		if ((stat == X_OK) && (TDATE_Compare (temp_time, current_time) <= 0)) {
			XDEBUG_HIGH_REPORT_3(0u,"changing state from %d, temp_time = 0x%x, current_time = 0x%x",
								internal_rec_state, temp_time.time, current_time.time);
			stat = RecordHandleFSMInput (this, timer_input, XFALSE);
			/* re-check state because it changed */
			if (stat == X_OK) {
        		stat = RecordGetFSMState (this, &internal_rec_state);
			}
		}
	}
#endif

	/* case for querying body when it should already be in EGT (or EREX ?) */
	if ((stat == X_OK) && (internal_rec_state == E_RECORD_INT_ST_BODY)) {
		if (stat == X_OK) {
			stat = RecordProcessCurrentEIT (this, &is_eit_exist, &eit_input) ;
		}
		if (stat == X_OK) {
			stat = RecordIsUseEIT (this, XFALSE, &is_eit_input_used);
		}
		/* move to next state if: */
		/*   case 1: not using EIT or */
		/*   case 2: using EIT and next EIT arrived */
		/*   case 3: using EIT and EIT doesn't exist */
		case1 = (is_eit_input_used == XFALSE) ? XTRUE : XFALSE;
		case2 = ( (is_eit_input_used == XTRUE) &&
				  (is_eit_exist == XTRUE) &&
				  (eit_input == E_RECORD_INP_NEXT_EIT) ) ? XTRUE : XFALSE;

		case3 = ( (is_eit_input_used == XTRUE) && (is_eit_exist == XFALSE) ) ? XTRUE : XFALSE;

		if ((stat == X_OK) && ((case1 == XTRUE) || (case2 == XTRUE) || (case3 == XTRUE) )) {
		stat = RecordGetNextTimerInput (this, &temp_time, &timer_input);
		XDEBUG_LOW_REPORT_2(0u,"After call to RecordGetNextTimerInput actual_start_time: %d, timer_input: %d", temp_time.time, timer_input);
		if ((stat == X_OK) && (TDATE_Compare (temp_time, current_time) <= 0)) {
					XDEBUG_HIGH_REPORT_6(0u,"changing state from %d, temp_time = 0x%x, current_time = 0x%x case1=%d case2=%d case3=%d",
										internal_rec_state, temp_time.time, current_time.time,case1,case2,case3);
			stat = RecordHandleFSMInput (this, timer_input, XFALSE);
			/* re-check state because it changed */
			if (stat == X_OK) {
        		stat = RecordGetFSMState (this, &internal_rec_state);
			}
		}
	}
	}

   /* set external state according to internal state */
   if (stat == X_OK) {
	    stat = RecordGetExternalState (this, pRecord_state);
   }

   	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

   return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetProgram(_in_  RECORD_HANDLE rec_handle,
								  _out_ XPROGRAM_ID *pProg_id)
{
	XDEBUG_DEFINE_FUNC("Record_GetProgram")

	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	RECORD_PROG *this = XNULL;   /* recording program object */

	*pProg_id = XPROGRAM_ID_ILLEGAL;

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* fetch the recording program object according to the record handle */
	if (stat == X_OK) {
        stat = RecordGetFromRecordHandle (rec_handle, &this);
	}

	/* return program id */
	if (stat == X_OK) {
		*pProg_id = this -> prog_id;
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetXcon(_in_  RECORD_HANDLE rec_handle,
							   _out_ XCONNECTION *pXcon)
{
	XDEBUG_DEFINE_FUNC("Record_GetXcon")

	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	RECORD_PROG *this = XNULL;		 /* recording program object */

	*pXcon = XCONNECTION_INVALID;

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* fetch the recording program object according to the record handle */
	if (stat == X_OK) {
        stat = RecordGetFromRecordHandle (rec_handle, &this);
	}

	/* return xconnection */
	if (stat == X_OK) {
		*pXcon = this -> xcon;
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetFileName(_in_  RECORD_HANDLE rec_handle,
							   _out_ XUCHAR *file_name)
{
	XDEBUG_DEFINE_FUNC("Record_GetFileName")

	XSTATUS			stat = X_OK;
  	XSTATUS			lock_stat = X_ERROR;
	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	RECORD_PROG		*this = XNULL;			/* recording program object */

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* fetch the recording program object according to the record handle */
	if (stat == X_OK) {
        stat = RecordGetFromRecordHandle (rec_handle, &this);
	}

	/* fetch handle to the DB for the program */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}
	/* obtain the file name */
	if (stat == X_OK ) {
        stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);
	}

	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetFullFilePath(_in_  RECORD_HANDLE rec_handle,
							   _out_ XUCHAR *full_file_path)
{
	XDEBUG_DEFINE_FUNC("Record_GetFileName")

	XSTATUS			stat = X_OK;
  	XSTATUS			lock_stat = X_ERROR;
	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	RECORD_PROG		*this = XNULL;			/* recording program object */

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* fetch the recording program object according to the record handle */
	if (stat == X_OK) {
        stat = RecordGetFromRecordHandle (rec_handle, &this);
	}

	/* fetch handle to the DB for the program */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}
	/* obtain the file name */
	if (stat == X_OK ) {
        stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FULL_FILE_PATH, full_file_path);
	}

	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetStrategyCimp(_in_  RECORD_HANDLE rec_handle,
							   _out_ XBOOL *strategy_cimp)
{
	XDEBUG_DEFINE_FUNC("Record_GetStrategyCimp")

	XSTATUS			stat = X_OK;
  	XSTATUS			lock_stat = X_ERROR;
	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	RECORD_PROG		*this = XNULL;			/* recording program object */

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* fetch the recording program object according to the record handle */
	if (stat == X_OK) {
        stat = RecordGetFromRecordHandle (rec_handle, &this);
	}

	/* fetch handle to the DB for the program */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}
	/* obtain the file name */
	if (stat == X_OK ) {
		stat=XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, strategy_cimp);
	}

	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS Record_FindByProgram(_in_  XPROGRAM_ID prog_id,
									 _out_ RECORD_HANDLE * pRec_handle)
{
	XDEBUG_DEFINE_FUNC("Record_FindByProgram")

	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	RECORD_PROG *this = XNULL;   /* recording program object */

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* locate object according to program id */
	if (stat == X_OK) {
        stat = RecordFindThisByProgram (prog_id, &this);
	}

	/* find the external handle of that object */
	if (stat == X_OK) {
        stat = RecordGetRecordHandle (this, pRec_handle);
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	XDEBUG_HIGH_REPORT_3(0u,"found prog_id:%d, record handle:0x%x, stat:%d \n",	prog_id, *pRec_handle, stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_FindByXcon(_in_  XCONNECTION xcon,
 						_in_  RECORD_HANDLE prev_rec_handle,
						_out_ RECORD_HANDLE * pRec_handle)
{
	XDEBUG_DEFINE_FUNC("Record_FindByXcon")

	XSTATUS				stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	RECORD_PROG			*pPrev_recording = XNULL;   /* recording object for the previous handle */
	E_RECORD_INT_STATES internal_rec_state = E_RECORD_INT_ST_NULL; /* internal state of current program */
	int					i = 0;
	int					temp_found_index = -1;  /* pvr_index of the last object found - used when searching for the first program, since this should be the program which is in body state if there is such a program */
	int					current_index = -1;  /* current pvr_index being viewed while searching the array */
	int					prev_index = -1;   /* pvr_index of the previous record handle in the array */

	*pRec_handle = RECORD_HANDLE_ILLEGAL;

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* Search for pvr_index of previous handle */
	if ((stat == X_OK) && (prev_rec_handle != RECORD_HANDLE_ILLEGAL)) {
        stat = RecordGetFromRecordHandle (prev_rec_handle, &pPrev_recording);
		if (stat == X_OK) {
			for (i = 0; i < RECORD_MAX_HANDLES_NUM; i++) {
				if (pPrev_recording == &(RecordPrograms[i])) {
					prev_index = i;
					break;
				}
			}
		}
		if ((stat == X_OK) && (prev_index == -1)) {
			stat = RECORD_ERR_PARAM_ERROR;
		}
	}

	if (stat == X_OK) {
		for (i = 0; i < RECORD_MAX_HANDLES_NUM; i++) {
			/* cycle through whole array, starting from the pvr_index of the previous program or 0 (-1 + 1) if searching for the first */
			current_index = (i + prev_index + 1) % RECORD_MAX_HANDLES_NUM;
			if ((RecordPrograms[current_index].xcon == xcon) && (RecordPrograms[current_index].prog_id != XPROGRAM_ID_ILLEGAL) &&
				(current_index != prev_index)) {
                stat = RecordGetFSMState (&(RecordPrograms[current_index]), &internal_rec_state);
				if ((stat == X_OK) && (internal_rec_state == E_RECORD_INT_ST_BODY)) {
		   			/* if searching for the first program - return the program which is in body state if there is such */
					/*!!! if more than two programs run on the same connection and code is called in a loop then it will run forever.*/
					if ((prev_rec_handle == RECORD_HANDLE_ILLEGAL) || (temp_found_index == -1)) {
						temp_found_index = current_index;
						break;
					}
				} else {
					if ((stat == X_OK) && (temp_found_index == -1)) {
						temp_found_index = current_index;
					}
					/* if not searching for the first program - stop when found the first program */
					if (prev_rec_handle != RECORD_HANDLE_ILLEGAL) {
						break;
					}
				}
			}
		}
	}

	/* set handle and status */
	if ((stat == X_OK) && (temp_found_index != -1)) {
        stat = RecordGetRecordHandle (&(RecordPrograms[temp_found_index]), pRec_handle);
	} else {
		if (stat == X_OK) {
			stat = RECORD_ERR_NOT_FOUND;
		}
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	XDEBUG_HIGH_REPORT_4(0u,"found xcon: %d, record handle:0x%x, previous record handle:0x%x, stat:%d \n",
						xcon, *pRec_handle, prev_rec_handle, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_FindByService(_in_  XLOCATOR_EVENT service_ref,
 						_in_  RECORD_HANDLE prev_rec_handle,
						_out_ RECORD_HANDLE * pRec_handle)
{
	XDEBUG_DEFINE_FUNC("Record_FindByService")

	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	RECORD_PROG		*pPrev_record = XNULL;		/* object of previous handle */
	XBOOL		is_prev_found = XFALSE;		/* whether the search loop reached the previous record object */
	XBOOL		is_found = XFALSE;			/* whether entry was found */
	XBOOL		is_same_service = XFALSE;	/* whether entry was found */
	int			i = 0;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	if (prev_rec_handle == RECORD_HANDLE_ILLEGAL) {
		/* set previous found flag to true so that first entry will be retrieved */
		is_prev_found = XTRUE;
	} else {
        stat = RecordGetFromRecordHandle (prev_rec_handle, &pPrev_record);
	}

	/* search for the event with same service */
	if (stat == X_OK) {
  		for (i = 0; i<RECORD_MAX_HANDLES_NUM; i++) {
			if (RecordPrograms[i].prog_id != XPROGRAM_ID_ILLEGAL) {

				TYPE2STR_EAPI_XLOCATOR_EVENT(&service_ref, src_str);
				TYPE2STR_EAPI_XLOCATOR_EVENT(&(RecordPrograms[i].event_locator), dest_str);
				XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSameService. first:%s, second:%s", src_str, dest_str);

				stat = XMW_LOCATOR_IsSameService (&service_ref, &(RecordPrograms[i].event_locator), &is_same_service);

				XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSameService. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same_service));

				if (stat != X_OK) {
					break;
				}
				if (is_same_service == XTRUE) {
					if (is_prev_found == XTRUE) {
					/* if past previous item - return current item */
				        stat = RecordGetRecordHandle (&(RecordPrograms[i]), pRec_handle);
						is_found = XTRUE;
						break;
					} else {
						/* if found previous item - mark that previous item was found */
						if ((&(RecordPrograms[i])) == pPrev_record) {
							is_prev_found = XTRUE;
						}
					}
				}
			}
		}
	}

	/* if not found return illegal handle + error */
	if ((stat == X_OK) && (is_found == XFALSE)) {
		*pRec_handle = RECORD_HANDLE_ILLEGAL;
		stat = RECORD_ERR_NOT_FOUND;
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	XDEBUG_HIGH_REPORT_3(0u,"found prev_rec_handle:0x%x, record handle:0x%x, stat:%d \n",
						 prev_rec_handle, *pRec_handle, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_GetHandles(_in_  XULONG max_num,
									 _out_ RECORD_HANDLE * pRec_handles,
									 _out_ XULONG *pNum_handles)
{
	XDEBUG_DEFINE_FUNC("Record_GetHandles")

	XSTATUS		stat = X_OK;
  	XSTATUS		lock_stat = X_ERROR;
	int			array_index = 0;  /* current pvr_index inside the return record handles array */
	int			i = 0;

	*pNum_handles = 0;

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* look for all valid entries */
	if (stat == X_OK) {
		for (i = 0; i < RECORD_MAX_HANDLES_NUM; i++) {
			if (RecordPrograms[i].prog_id != XPROGRAM_ID_ILLEGAL) {
				/* if past the return array size - stop and return error */
				if (*pNum_handles >=  max_num) {
					stat = XSTATUS_ERROR;
					break;
				}
				/* place the record handle in the return array */
                stat = RecordGetRecordHandle (&(RecordPrograms[i]), &(pRec_handles[array_index]));
				if (stat == X_OK) {
					(*pNum_handles)++;
				 	array_index++;
				} else {
					break;
				}
			}
		}
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS Record_UpdateAllCurrentlyRecordingsReason ( _in_ XRECORD_REASON rec_reason) {

	XDEBUG_DEFINE_FUNC("Record_UpdateAllCurrentlyRecordingsReason")

  	XSTATUS			stat = X_OK;
	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	RECORD_HANDLE   recHandles[RECORD_MAX_HANDLES_NUM];
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	RECORD_PROG		*this = XNULL;
	XULONG          num = 0;
	XUSHORT         i = 0;
	XRECORD_REASON old_reason = E_XREC_ERR_REASON_OK;


	XDEBUG_LOW_REPORT_1(0u,"start rec_reason : %d", rec_reason);

	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
	}

	if (stat == X_OK) {
		stat = Record_GetHandles(RECORD_MAX_HANDLES_NUM, recHandles, &num);

			for (i=0 ; i<num && i<RECORD_MAX_HANDLES_NUM ; i++) {
			if (recHandles[i] !=  RECORD_HANDLE_ILLEGAL){

				if (stat == X_OK) {
					stat = RecordGetFromRecordHandle (recHandles[i], &this);
				}
				if (stat == X_OK) {
					handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this->prog_id);
					stat = handle_stat;
				}

				/*Get the previous reason */
			    if (stat == X_OK){
					stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
										E_XCATALOG_PROP_RECORD_REASON, (XULONG *)&old_reason);
				}

				if ((stat == X_OK) && (old_reason != E_XREC_ERR_REASON_REQUESTED)){
					stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, rec_reason,
															E_XREC_REASON_POLICY_DEFAULT, XTRUE);
				}

				if (handle_stat == X_OK) {
					XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
				}

			}
		}
	}
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_IsSFRBIsGoingON ( _in_ XULONG	 rbHandle, _in_ XBOOL *is_Active_SFRB_exists )
{
	XDEBUG_DEFINE_FUNC("Record_IsSFRBIsGoingON")

	RECORD_HANDLE	recHandles[RECORD_MAX_HANDLES_NUM];
	XULONG			NoOfRecordings=0;
	XULONG			Index;
	RECORD_PROG 	*record_prog = XNULL;
	XPVR_RB_HANDLE 	RecrbHandle = RB_HANDLE_ILLEGAL;
	RB_HANDLE		RbHandle= RB_HANDLE_ILLEGAL;
	XSTATUS 		stat = X_OK;



	XDEBUG_LOW_REPORT_1(0u,"Inside Record_IsSFRBIsGoingON %d", rbHandle );

	/* Get recording handles (current active recordings)*/
	stat=Record_GetHandles(\
		RECORD_MAX_HANDLES_NUM \
		,recHandles \
		,&NoOfRecordings );


	XDEBUG_LOW_REPORT_1(0u,"No of recordings %d\n", NoOfRecordings );

	if (stat==X_OK)
	{
		/* For each recording */
		for (Index=0;Index<NoOfRecordings;++Index)
		{
			RbHandle= RB_HANDLE_ILLEGAL;
			/* Get record prog info from record handle */
			stat = RecordGetFromRecordHandle(recHandles[Index], &record_prog);

			if(stat==X_OK)
			{
				stat = RB_GetPvrRbHandleByRbId(record_prog->rb_id, &RecrbHandle);
			}

			if(stat==X_OK)
			{
				stat = RB_GetHandleByPvrRbHandle(RecrbHandle,&RbHandle);

				if(RB_ERR_NOT_FOUND==stat)
				{
					/* If the record is not associated with any other RB skip it*/
					stat = X_OK;
				}
			}
			XDEBUG_LOW_REPORT_1(0u,"Processing event %d", record_prog->prog_id );

			/*
				If the current event is RB event and having the same RB handle
				as current recording handle
			*/
			XDEBUG_LOW_REPORT_2(0u,"Comparing %d %d", RbHandle, rbHandle );
			if(stat==X_OK && RbHandle==rbHandle)
			{
				if (record_prog->is_rb==XTRUE)
				{
					XDEBUG_LOW_REPORT_1(0u,"Event %d is RB event", record_prog->prog_id  );
					/* If the current event is SFRB event */
					if(record_prog->is_to_be_stored==XTRUE)
					{
						XDEBUG_LOW_REPORT_1(0u,"Event %d is SFRB event", record_prog->prog_id  );

						/* Set the flag and break the loop */
						*is_Active_SFRB_exists = XTRUE;
						break;
					}
					else
					{
						XDEBUG_LOW_REPORT_1(0u,"Event %d is NON SFRB event", record_prog->prog_id  );
					}
				}
				else
				{
					XDEBUG_LOW_REPORT_1(0u,"RB handle is matching but %d is not RB event", record_prog->prog_id  );
				}
			}

		}
	}
	return stat;
}

/*===========================================================================*/
PUBFUNC XBOOL Record_GetIsRecordDisabled(void) {
    XDEBUG_DEFINE_FUNC("Record_GetIsRecordDisabled")

	XDEBUG_LOW_REPORT_1(0u,"IsRecordDisabled : %d", IsRecordDisabled);

    return IsRecordDisabled;
}

/*===========================================================================*/
PUBFUNC XSTATUS Record_SetIsRecordDisabled(XBOOL new_value) {
    XDEBUG_DEFINE_FUNC("Record_SetIsRecordDisabled")

    XSTATUS stat = X_OK;

	XDEBUG_LOW_REPORT_1(0u,"new_value : %d", new_value);

	IsRecordDisabled = new_value;
    return stat;
}

#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
PRVFUNC XSTATUS RecordHandleEvent(_in_ RECORD_PROG *this)
{
	XDEBUG_DEFINE_FUNC("RecordHandleEvent")
	XSTATUS			stat = X_OK;
	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	RECORD_HANDLE 	pRec_handle;
	XULONG service_type = E_XSERVICE_ALL_TYPES;
	E_RECORD_INT_STATES internal_state;

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);


	if (stat == X_OK) {
		stat = RecordGetFSMState (this, &internal_state);
	}
	if((stat == X_OK)&&(internal_state == E_RECORD_INT_ST_BODY)){
  		if (stat == X_OK) {
    	    stat = RecordGetCatalogHandle (&cat_handle);
  		}
  		if (stat == X_OK) {
      	  	handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
			stat = handle_stat;
  		}

		if(stat == X_OK){
			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_SERVICE_TYPE,(XULONG*)&service_type);
			XDEBUG_LOW_REPORT_2(0u,"Service type %d for prog handle %d",service_type,prog_handle);
		}
/* free program handle */
		if (handle_stat == X_OK) {
			XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		}

		if((stat == X_OK)&&(service_type == E_XSERVICE_RECORDABLE_INTERACTIVE)){
			stat = RecordGetRecordHandle(this,&pRec_handle);

			if(stat == X_OK){
				this->set_karaoke_faild = XTRUE;
				XDEBUG_LOW_REPORT_2(0u,"record stop is called for karaoke evnt %d handle %d",prog_handle,pRec_handle);
				stat = Record_Stop( pRec_handle,XFALSE);
			}
		}
	}
	return stat;
}
#endif
/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
  State transition functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC void RecordPreTuneState(_in_out_ RECORD_PROG *this)
/*!<
  \Description: Handles entering (or re-entering) the pre tune state:
				- process the timers / eit input for transition to the SGT state
  \Parameters:
		this - the recording event which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordPreTuneState")

	XSTATUS				stat = X_OK;
	XPVR_STREAM_STATUS	stream_status = E_XPVR_STREAM_STATUS_IDLE;  /* status of the current recording connection */
	E_RECORD_INT_STATES internal_rec_state = E_RECORD_INT_ST_NULL;  /* internal FSM state */
	E_RECORD_INPUT		eit_input = E_RECORD_INP_NULL;  /* the input describing to the EIT current state */
	E_RECORD_INPUT		timer_input = E_RECORD_INP_NULL;  /* the input to be used in the timer for moving to next state */
	XTIME 				actual_start_time = XTIME_NULL;  /* time when event is to start record (inc. G.T.) */
	XBOOL				is_eit_exist = XFALSE;  /* whether the EIT exists for the event */
	XBOOL				is_eit_input_used = XFALSE;  /* whether the EIT input should be used for state transitions */

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* This function handles transitions to other states after the recording connection was
	 already configured by the start recording function. */


	this->prev_internal_rec_state = E_RECORD_INT_ST_PRE_TUNE;

	/*notify of the new state*/
	stat = RecordSendNotify(this, E_PSC_EVENT_RECORD_STATE_CHANGED);
	EXIT_ON_ERROR;

	/* clear timers if already set */
    RecordClearFSMTimer (this);


	/* call panel allow run if this is a RB program - starts running the connection */
	if (this -> is_rb == XTRUE) {
		stat = PANEL_AllowRun (this -> xcon);
		XDEBUG_HIGH_REPORT_2(0u,"after calling panel allow run prog_id:%d, stat:%d \n",	this -> prog_id, stat);
		EXIT_ON_ERROR;
		/* if the connection is already running - handle it as if a running message has been received */
    	stat = XPVR_GetCurrentStream (this -> xcon, &stream_status);
		XDEBUG_HIGH_REPORT_3(0u,"current stream status prog_id:%d, stream_status:%d, stat:%d \n",	this -> prog_id, stream_status, stat);
		EXIT_ON_ERROR;

		if (stream_status == E_XPVR_STREAM_STATUS_RECORD_ACTIVE) {
			RecordHandleRunning (this);
		}
	}

	/* exit if FSM state is different then the current state of the function - to avoid actions side effects */
    stat = RecordGetFSMState (this, &internal_rec_state);
	EXIT_ON_ERROR;
	if (internal_rec_state != E_RECORD_INT_ST_PRE_TUNE) {
		return;
	}

	/* in case EIT has already arrived - process EIT input and set timer
	 because transition to body state consists of the previous between EIT and SKEVT*/
    stat = RecordProcessCurrentEIT (this, &is_eit_exist, &eit_input) ;
	EXIT_ON_ERROR;

	stat = RecordIsUseEIT (this, XTRUE, &is_eit_input_used);
	EXIT_ON_ERROR;

	if ((is_eit_exist == XTRUE) && (is_eit_input_used == XTRUE)) {
		stat = RecordHandleFSMInput (this, eit_input, XFALSE);
	}
	EXIT_ON_ERROR;

	/* exit if FSM state is different then the current state of the function - to avoid actions side effects */
    stat = RecordGetFSMState (this, &internal_rec_state);
	EXIT_ON_ERROR;
	if (internal_rec_state != E_RECORD_INT_ST_PRE_TUNE) {
		XDEBUG_LOW_REPORT_0(0u," return since internal_rec_state != E_RECORD_INT_ST_PRE_TUNE");
		return;
	}

	stat = RecordGetNextTimerInput (this, &actual_start_time, &timer_input);
	XDEBUG_LOW_REPORT_2(0u,"After call to RecordGetNextTimerInput actual_start_time: %d, timer_input: %d", actual_start_time.time, timer_input);
	EXIT_ON_ERROR;

	/* set timer to the actual start time */
    RecordSetFSMTimer (this, actual_start_time, timer_input);

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordStopSFRBIfRequired(_in_out_ RECORD_PROG *this,
										 _out_ XBOOL* pIsStopped)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordStopSFRBIfRequired")

	XSTATUS stat = X_OK;
	XSTATUS prog_handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL is_SFRB = XFALSE;
	XQUOTA_ID quota_id = XQUOTA_ID_ILLEGAL;
	XBOOL is_allowed = XFALSE;

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	*pIsStopped = XFALSE;

	stat = RecordGetCatalogHandle(&cat_handle);

	if(stat == X_OK)
	{
		prog_handle_stat = XCATALOG_FindById(cat_handle,&prog_handle, this->prog_id);
		stat = prog_handle_stat;
	}

	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_SAVE_FROM_RB,
			&is_SFRB);
	}

	if(stat == X_OK)
	{
		/* currently, the whole content of the SFRB is considered as User quota content
		so we just set hardcoded the value, in the future quota_id should be get through
		the get property  function:

		  stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			  E_XCATALOG_PROP_DISK_QUOTA_ID, &quota_id)
		*/
		quota_id = XQUOTA_ID_USER;
	}

	if((stat == X_OK) && (is_SFRB))
	{
		stat = XQUOTA_IsRecordingAllowed(quota_id, &is_allowed);
	}

	if((stat == X_OK) && (is_SFRB) && (is_allowed == XFALSE))
	{
		*pIsStopped = XTRUE;
		stat = XPVR_StopCurrentRecording(this->prog_id);
	}

	if(prog_handle_stat == X_OK)
	{
		prog_handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}

	if(stat == X_OK)
	{
		stat = prog_handle_stat;
	}

	return stat;
}



/*----------------------------------------------------------------------------*/
PRVFUNC void RecordSGTState(_in_out_ RECORD_PROG *this)
/*!<
  \Description: Handles entering (or re-entering) the SGT state:
				- Process the event recording state if the connection is already recording
				- call the panel to start actual recording if the connection is not already recording
				- process the timers / eit input for transition to the SREX state
  \Parameters:
		this - the recording event which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordSGTState")

	XSTATUS				stat = X_OK;
	XSTATUS				handle_stat = X_OK;
	XPVR_STREAM_STATUS	stream_status = E_XPVR_STREAM_STATUS_IDLE;  /* status of the current recording connection */
	E_RECORD_INPUT		eit_input = E_RECORD_INP_NULL;  /* the input describing to the EIT current state */
	E_RECORD_INPUT		timer_input = E_RECORD_INP_NULL;  /* the input to be used in the timer for moving to next state */
	E_RECORD_INT_STATES	internal_rec_state = E_RECORD_INT_ST_NULL;  /* internal FSM state */
	XCATHANDLE			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE			prog_handle = XPROGHANDLE_ILLEGAL;
	XTIME 				timer_start_time = XTIME_NULL;  /* time for when to set the timer to move to next state */
	XBOOL				is_eit_input_used = XFALSE;  /* whether the EIT input should be used for state transitions */
	XBOOL				is_eit_exist = XFALSE;  /* whether the EIT exists for the event */
	XBOOL               is_stopped = XFALSE;

	XBOOL		is_entitled = XFALSE;/*is user entitled for xtv services*/
#ifdef XTVSER_FEATURE_IS_PAIRED_CHECK
	XBOOL		is_paired=XFALSE;/*is user entitled for xtv services*/
#endif

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);


	/* clear timer - it will be reset by this function if needed  */
    RecordClearFSMTimer(this);


	/* fetch handle to the DB for the program */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}

  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
	}

	if(this->prev_internal_rec_state == E_RECORD_INT_ST_PRE_TUNE)
	{
		XDEBUG_LOW_REPORT_0(0u,"Going from PTT to SGT");

		/*We need to check for card presence only when we enter to SGT from pretune */
		this->prev_internal_rec_state = E_RECORD_INT_ST_SGT;/*update prev_internal_rec_state to point to SGT*/

			/*check if user is entiteld to use xtv-if not , don't record*/
			if (stat == X_OK) {
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
		        stat = PSCCA_IsXTVEntitled (&is_entitled);
#else
		        is_entitled = XTRUE;
		        stat = X_OK;
#endif
			}
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
			/* In DTV allow RB even if XTV subscriber is off */
			if ((stat == X_OK) && (is_entitled == XFALSE) && (this -> is_rb == XFALSE))
#elif  defined(XTVSER_FEATURE_IS_PAIRED_CHECK)
			if (stat==X_OK){
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
				stat=PSCCA_IsPaired(&is_paired);
#else
				is_paired = XTRUE;
				stat = X_OK;
#endif
			}
			if ((stat==X_OK) && ((is_entitled == XFALSE) || (is_paired == XFALSE)))
#else
			if ((stat == X_OK) && (is_entitled == XFALSE))
#endif
			{

				XDEBUG_HIGH_REPORT_2(0u,"CARD ERROR for prog_id:%d, stat:%d Set No entitlment \n",	this -> prog_id, stat);

				stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, E_REC_WARN_REASON_CA_NO_ALLOW, E_XREC_REASON_POLICY_DEFAULT, XTRUE);
				stat = RECORD_ERR_XTV_NOT_ENTITLED;
			} else if (stat == E_XCA_NO_CARD) {

					XDEBUG_HIGH_REPORT_2(0u,"CARD ERROR for prog_id:%d, stat:%d Set Failed event \n",	this -> prog_id, stat);

					stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, E_REC_WARN_REASON_CA_NEED_CARD, E_XREC_REASON_POLICY_DEFAULT, XTRUE);
					stat = RECORD_ERR_XTV_NOT_ENTITLED;
			}

			if(stat != X_OK)
			{
			  XDEBUG_HIGH_REPORT_2(0u,"CARD ERROR for prog_id:%d, stat:%d Send ABORT \n",	this -> prog_id, stat);
		      stat = RecordHandleFSMInput (this, E_RECORD_INP_ABORT, XFALSE);
			  return;

			}
	}


	/*notify of the new state*/
	stat = RecordSendNotify(this, E_PSC_EVENT_RECORD_STATE_CHANGED);
	EXIT_ON_ERROR;


	/* updating E_XCATALOG_PROP_RECORD_START_GT_OFFSET */
	stat = RecordSetStoreGTREXOffsets(this, E_XCATALOG_PROP_RECORD_START_GT_OFFSET);
	EXIT_ON_ERROR;

	stat = RecordCheckSetRBState (this);
	EXIT_ON_ERROR;


	/* update the scheduler because changes to the G.T. state of events
	might have some impact on the current recordings */
    stat = SCHEDULER_Update ();
	EXIT_ON_ERROR;

  /*Disk Assignment was moved to RecordStartRecording Due to External Disk requirments*/
#ifdef XTVSER_FEATURE_BDL
	if (!RecordIsDataXPush(this -> prog_id))
	{
#endif
		/* call panel allow run - starts running the connection */
		stat = PANEL_AllowRun (this -> xcon);
		XDEBUG_HIGH_REPORT_2(0u,"after calling panel allow run prog_id:%d, stat:%d \n",	this -> prog_id, stat);
		EXIT_ON_ERROR;

#ifdef XTVSER_FEATURE_BDL
	}
	else
	{
		XDEBUG_HIGH_REPORT_1(0u,"Data Xpush Xconnection prog_id:%d. Send RECORD_BDL_XCONN_RUNNING to RecordBDL\n",this->prog_id);
		RecordBDLNotifyXconnChanged(this->prog_id, RECORD_BDL_XCONN_RUNNING);
	}
#endif /* XTVSER_FEATURE_BDL */

	/* if the connection is already running - handle it as if a running
	message has been received */
    stat = XPVR_GetCurrentStream (this -> xcon, &stream_status);
	XDEBUG_HIGH_REPORT_3(0u,"current stream status prog_id:%d, stream_status:%d, stat:%d \n",	this -> prog_id, stream_status, stat);
	EXIT_ON_ERROR;

	if (stream_status == E_XPVR_STREAM_STATUS_RECORD_ACTIVE) {
		RecordHandleRunning (this);
	}

	/* If it is SFRB, then check if there is enough space
		in the quota to continue recording SFRB */
	if(stat == X_OK)
	{
		stat = RecordStopSFRBIfRequired(this, &is_stopped);
	}

	if((stat == X_OK) && (is_stopped))
	{
		return;
	}

	/* exit if FSM state is different then the current state of the function - to avoid actions side effects */
    stat = RecordGetFSMState (this, &internal_rec_state);
	EXIT_ON_ERROR;
	if (internal_rec_state != E_RECORD_INT_ST_SGT) {
		XDEBUG_LOW_REPORT_0(0u," return since internal_rec_state != E_RECORD_INT_ST_SGT");
		return;
	}

	/* process changes according to EIT if EIT should be used for state transitions */
    stat = RecordProcessCurrentEIT (this, &is_eit_exist, &eit_input) ;
	EXIT_ON_ERROR;

	stat = RecordIsUseEIT (this, XTRUE, &is_eit_input_used);
	EXIT_ON_ERROR;

	if ((is_eit_exist == XTRUE) && (is_eit_input_used == XTRUE)) {
		stat = RecordHandleFSMInput (this, eit_input, XFALSE);
	}
	EXIT_ON_ERROR;

	/* process EIT inputs and set the timer because transition to body state consists of the previous between EIT and SKEVT */
	stat = RecordGetNextTimerInput (this, &timer_start_time, &timer_input);
	XDEBUG_LOW_REPORT_2(0u,"After call to RecordGetNextTimerInput actual_start_time: %d, timer_input: %d", timer_start_time.time, timer_input);
	EXIT_ON_ERROR;

	/* exit if FSM state is different then the current state of the function - to avoid actions side effects */
    stat = RecordGetFSMState (this, &internal_rec_state);
	EXIT_ON_ERROR;
	if (internal_rec_state != E_RECORD_INT_ST_SGT) {
		XDEBUG_LOW_REPORT_0(0u," return since internal_rec_state != E_RECORD_INT_ST_SGT");
		return;
	}

	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}

	/* set timer to next state */
	RecordSetFSMTimer (this, timer_start_time, timer_input);

	return;
}

#ifdef RECORD_EXTENSIONS
/*----------------------------------------------------------------------------*/
PRVFUNC void RecordSREXState(_in_out_ RECORD_PROG *this)
/*!<
  \Description: Handles entering (or re-entering) the SREX state:
				- process the timers / eit input for transition to the body state
  \Parameters:
		this - the recording event which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordSREXState")

	XSTATUS				stat = X_OK;
	E_RECORD_INT_STATES  internal_rec_state = E_RECORD_INT_ST_NULL;  /* internal FSM state */
	E_RECORD_INPUT		eit_input = E_RECORD_INP_NULL;  /* the input describing to the EIT current state */
	E_RECORD_INPUT		timer_input = E_RECORD_INP_NULL;  /* the input to be used in the timer for moving to next state */
	XTIME 				timer_start_time = XTIME_NULL;  /* time for when to set the timer to move to next state */
	XBOOL				is_eit_input_used = XFALSE;  /* whether the EIT input should be used for state transitions */
	XBOOL				is_eit_exist = XFALSE;  /* whether the EIT exists for the event */

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/*notify of the new state*/
	stat = RecordSendNotify(this, E_PSC_EVENT_RECORD_STATE_CHANGED);
	EXIT_ON_ERROR;

	/* clear timer - it will be reset by this function if needed  */
	RecordClearFSMTimer (this);

	/* updating E_XCATALOG_PROP_RECORD_START_REX_OFFSET */
	stat = RecordSetStoreGTREXOffsets(this, E_XCATALOG_PROP_RECORD_START_REX_OFFSET);
	EXIT_ON_ERROR;

	/* update the scheduler because changes to the REX state of events might have some impact on the current recordings */
	stat = SCHEDULER_Update ();
	EXIT_ON_ERROR;

	/* exit if FSM state is different then the current state of the function - to avoid actions side effects */
	stat = RecordGetFSMState (this, &internal_rec_state);
	EXIT_ON_ERROR;
	if (internal_rec_state != E_RECORD_INT_ST_SREX) {
		XDEBUG_LOW_REPORT_0(0u," return since internal_rec_state != E_RECORD_INT_ST_SREX");
		return;
	}

	/* process changes according to EIT if EIT should be used for state transitions and set timer*/
	stat = RecordProcessCurrentEIT (this, &is_eit_exist, &eit_input) ;
	EXIT_ON_ERROR;

	stat = RecordIsUseEIT (this, XTRUE, &is_eit_input_used);
	EXIT_ON_ERROR;

	if ((is_eit_exist == XTRUE) && (is_eit_input_used == XTRUE)) {
		stat = RecordHandleFSMInput (this, eit_input, XFALSE);
	}

	/* exit if FSM state is different then the current state of the function - to avoid actions side effects */
	stat = RecordGetFSMState (this, &internal_rec_state);
	EXIT_ON_ERROR;
	if (internal_rec_state != E_RECORD_INT_ST_SREX) {
		XDEBUG_LOW_REPORT_0(0u," return since internal_rec_state != E_RECORD_INT_ST_SREX");
		return;
	}

	/* set timer to event start time */
	stat = RecordGetNextTimerInput (this, &timer_start_time, &timer_input);
	XDEBUG_LOW_REPORT_2(0u,"After call to RecordGetNextTimerInput actual_start_time: %d, timer_input: %d", timer_start_time.time, timer_input);
	EXIT_ON_ERROR;
	/* set timer to next state */
	RecordSetFSMTimer (this, timer_start_time, timer_input);

	return;
}
#endif

/*----------------------------------------------------------------------------*/
PRVFUNC void RecordBodyState(_in_out_ RECORD_PROG *this)
/*!<
  \Description: Handles entering (or re-entering) the body state:
				- Process EIT data if it is available
				- process the timers / eit input for transition to the EREX state
  \Parameters:
		this - the recording event which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RecordBodyState")

    XSTATUS stat = X_OK;
    E_RECORD_INPUT eit_input = E_RECORD_INP_NULL;       /* the input describing to the EIT current state */
    E_RECORD_INPUT timer_input = E_RECORD_INP_NULL;  /* the input to be used in the timer for moving to next state */
    E_RECORD_INT_STATES  internal_rec_state = E_RECORD_INT_ST_NULL;  /* internal FSM state */
    XTIME end_time = XTIME_NULL;  /* program nominal end time */
    XBOOL is_eit_input_used = XFALSE;  /* whether the EIT input should be used for state transitions */
    XBOOL is_eit_exist = XFALSE;  /* whether the EIT exists for the event */
    XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
    XSTATUS     handle_stat = X_ERROR;
    XTIME       cur_time=XTIME_NULL;

    RB_HANDLE       rb_handle = RB_HANDLE_ILLEGAL;
    XPROGRAM_ID     cur_rb_program = XPROGRAM_ID_ILLEGAL;
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    RECORD_PROG*     old_program = NULL;
#endif

    XDEBUG_LOW_REPORT_3(
                    0u,
                    "Entering for prog_id : %d is_rb:%d prev_internal_rec_state:%d",
                    this ->prog_id,
                    this->is_rb,
                    this->prev_internal_rec_state );

    if(this->prev_internal_rec_state == E_RECORD_INT_ST_SGT)
    {
        XDEBUG_LOW_REPORT_0(0u,"Going from SGT to BODY");

        this->prev_internal_rec_state = E_RECORD_INT_ST_BODY;

        /* check whether the xconnection is a RB one */
        if (stat == X_OK)
        {
            stat = RB_FindByRecordXcon (this -> xcon, &rb_handle);

            if (stat == RB_ERR_NOT_FOUND)
            {
                stat = X_OK;
                rb_handle = RB_HANDLE_ILLEGAL;
            }
        }

        XDEBUG_LOW_REPORT_2(0u," rb_hdl %d is_rb %d ",rb_handle,this -> is_rb);

        if((rb_handle != RB_HANDLE_ILLEGAL ) && (this -> is_rb == XTRUE))
        {
            stat = RB_GetProgram(rb_handle, &cur_rb_program);

            RB_SetProgram(rb_handle,this -> prog_id);

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
            RB_SetSplit(rb_handle);/* allow split only start of body */
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
            if(cur_rb_program != this -> prog_id)
            {
                /* locate object for previous recording program id */
                stat = RecordFindThisByProgram (cur_rb_program, &old_program);

                if(stat == XSTATUS_OK)
                {
                    /*post the notificaiton that RB state for this event has been changed; take necessary action*/
                    stat = RecordHandleFSMInput (old_program, E_RECORD_INP_RB_STATE_CHANGED, XTRUE);
                }
            }
            RB_SetRecordReason(rb_handle,E_XREC_ERR_REASON_OK);
#endif
        }
    }
    else
    {
        stat = RB_FindByRecordXcon (this ->xcon, &rb_handle);

        if(stat==XSTATUS_OK)
        {
            stat = RB_GetProgram(rb_handle, &cur_rb_program);
        }

        if((stat==XSTATUS_OK)&&(cur_rb_program!=this ->prog_id))
        {
            RB_SetProgram(rb_handle,this ->prog_id);

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
            RB_SetRecordReason(rb_handle,E_XREC_ERR_REASON_OK);
#endif
    }

        XDEBUG_LOW_REPORT_5 (
                    0u,
                    "stat:%d rb_handle:%d xcon:%d cur_rb_program_id:%d prog_id:%d",
                    stat,
                    rb_handle,
                    this->xcon,
                    cur_rb_program,
                    this->prog_id );
    }

    /*notify of the new state*/
    stat = RecordSendNotify(this, E_PSC_EVENT_RECORD_STATE_CHANGED);
    EXIT_ON_ERROR;

    /* clear timer - it will be reset by this function if needed  */
    RecordClearFSMTimer (this);

    /* handle information stored in the EIT */
    stat = RecordHandleEITInfo (this);
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
    if(stat != X_OK)
        return;
#endif
    EXIT_ON_ERROR;


    if (stat == X_OK)
        stat = RecordGetCatalogHandle (&cat_handle);


	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
        stat = handle_stat;
    }

    if(stat==X_OK)
    {
        /* Get the already existing property */
        stat=XCATALOG_GetPropNumber(
                    cat_handle,
                    prog_handle,
                    E_XCATALIOG_PROP_ACTUAL_BODY_START_TIME,
                    &cur_time.time );


        /* Update the current time if no valid value exists already */
        if ( (stat==X_OK)&&(cur_time.time==0))
        {
            stat = TDATE_GetCurrent( &cur_time );

            if(stat==X_OK)
            {
                stat=XCATALOG_SetPropNumber(
                            cat_handle,
                            prog_handle,
                            E_XCATALIOG_PROP_ACTUAL_BODY_START_TIME,
                            cur_time.time );

                XDEBUG_LOW_REPORT_1(0u,"Body of the event updated as %d", cur_time.time );
            }
        }
    }

    /* free program handle */
    if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
    }

    /* update the scheduler because changes to the G.T. state of events might have some impact on the current recordings */
    stat = SCHEDULER_Update ();
    EXIT_ON_ERROR;

    /* exit if FSM state is different then the current state of the function - to avoid actions side effects */
    stat = RecordGetFSMState (this, &internal_rec_state);
    EXIT_ON_ERROR;
    if (internal_rec_state != E_RECORD_INT_ST_BODY) {
        XDEBUG_LOW_REPORT_0(0u," return since internal_rec_state != E_RECORD_INT_ST_BODY");
        return;
    }

    /* process changes according to EIT if EIT should be used for state transitions */
    stat = RecordProcessCurrentEIT (this, &is_eit_exist, &eit_input) ;
    EXIT_ON_ERROR;

    stat = RecordIsUseEIT (this, XFALSE, &is_eit_input_used);
    EXIT_ON_ERROR;

    /* if next EIT not arrived yet - exit immediately */
    if ((is_eit_exist == XTRUE) && (is_eit_input_used == XTRUE) && (eit_input != E_RECORD_INP_NEXT_EIT)) {
        return;
    }
    EXIT_ON_ERROR;

    /* set timer to event end time */
    stat = RecordGetNextTimerInput (this, &end_time, &timer_input);

    XDEBUG_LOW_REPORT_2(0u,"After call to RecordGetNextTimerInput actual_start_time: %d, timer_input: %d", end_time.time, timer_input);
    EXIT_ON_ERROR;

    /* set timer to next state */
    RecordSetFSMTimer (this, end_time, timer_input);
    return;
}

#ifdef RECORD_EXTENSIONS
/*----------------------------------------------------------------------------*/
PRVFUNC void RecordEREXState(_in_out_ RECORD_PROG *this)
/*!<
  \Description: Handles entering (or re-entering) the EREX state:
				- trigger the scheduler.
				- process the timers for transition to the EGT state
  \Parameters:
		this - the recording event which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordEREXState")

	XSTATUS				stat = X_OK;
	E_RECORD_INPUT		eit_input = E_RECORD_INP_NULL;       /* the input describing to the EIT current state */
	E_RECORD_INPUT		timer_input = E_RECORD_INP_NULL;  /* the input to be used in the timer for moving to next state */
	E_RECORD_INT_STATES	internal_rec_state = E_RECORD_INT_ST_NULL;  /* internal FSM state */
	XTIME				rex_end_time = XTIME_NULL;    /* time when the event rex should end */
	XBOOL				is_eit_input_used = XFALSE;  /* whether the EIT input should be used for state transitions */
	XBOOL				is_eit_exist = XFALSE;  /* whether the EIT exists for the event */

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/*notify of the new state*/
	stat = RecordSendNotify(this, E_PSC_EVENT_RECORD_STATE_CHANGED);
	EXIT_ON_ERROR;

	/* clear timer - it will be reset by this function if needed  */
    RecordClearFSMTimer (this);
	EXIT_ON_ERROR;

	/* update the scheduler because changes to the G.T. state of events might have some impact on the current recordings */
    stat = SCHEDULER_Update ();

	/* handle information stored in the EIT (or next EIT) */
    stat = RecordHandleEITInfo (this);
	EXIT_ON_ERROR;

	/* exit if FSM state is different then the current state of the function - to avoid actions side effects */
    stat = RecordGetFSMState (this, &internal_rec_state);
	EXIT_ON_ERROR;
	if (internal_rec_state != E_RECORD_INT_ST_EREX) {
		XDEBUG_LOW_REPORT_0(0u," return since internal_rec_state != E_RECORD_INT_ST_EREX");
		return;
	}

	/* process changes according to EIT if EIT should be used for state transitions */
    stat = RecordProcessCurrentEIT (this, &is_eit_exist, &eit_input) ;
	EXIT_ON_ERROR;

	stat = RecordIsUseEIT (this, XFALSE, &is_eit_input_used);
	EXIT_ON_ERROR;

	/* if EIT needs to be used then process EIT input, unless it's already in the next event */
	if ((is_eit_exist == XTRUE) && (is_eit_input_used == XTRUE) && (eit_input != E_RECORD_INP_NEXT_EIT)) {
		stat = RecordHandleFSMInput (this, eit_input, XTRUE);
		return;
	}
	EXIT_ON_ERROR;

	/* other events wait for end of end REX */
	stat = RecordGetNextTimerInput (this, &rex_end_time, &timer_input);
	XDEBUG_LOW_REPORT_2(0u,"After call to RecordGetNextTimerInput actual_start_time: %d, timer_input: %d", actual_start_time.time, timer_input);
	EXIT_ON_ERROR;
	/* set timer to next state */
    RecordSetFSMTimer (this, rex_end_time, timer_input);

	return;
}
#endif

/*----------------------------------------------------------------------------*/
PRVFUNC void RecordEGTState(_in_out_ RECORD_PROG *this)
/*!<
  \Description: Handles entering (or re-entering) the EGT state:
				- trigger the scheduler.
				- process the timers for transition to the wait_stop state
  \Parameters:
		this - the recording event which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordEGTState")

	XSTATUS				stat = X_OK;
	E_RECORD_INT_STATES internal_rec_state = E_RECORD_INT_ST_NULL;  /* internal FSM state */
	E_RECORD_INPUT		eit_input = E_RECORD_INP_NULL;       /* the input describing to the EIT current state */
	E_RECORD_INPUT		timer_input = E_RECORD_INP_NULL;  /* the input to be used in the timer for moving to next state */
	XTIME				current_time = XTIME_NULL;
	XCATHANDLE			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE			prog_handle = XPROGHANDLE_ILLEGAL;
	XTIME				scheduled_end_time = XTIME_NULL;    /* time when the event should end recording (nominal end time + end G.T.) */
	XBOOL				is_rb_stop_on_time = XFALSE; /* whetehr RB event should stop on scheudled time */
	XBOOL				is_eit_input_used = XFALSE;  /* whether the EIT input should be used for state transitions */
	XBOOL				is_eit_exist = XFALSE;  /* whether the EIT exists for the event */
	XBOOL				is_temp_SRB = XFALSE;
	XBOOL				is_temp = XFALSE;
	PSC_EVENT_DATA		event_data;


	XDEBUG_LOW_REPORT_2(0u,"Entering for prog_id : %d prev_internal_rec_state:%d", this -> prog_id,this -> prev_internal_rec_state);


	if(this->prev_internal_rec_state == E_RECORD_INT_ST_BODY)
	{
		XDEBUG_LOW_REPORT_0(0u,"Going from BODY to EGT");

		/*We need to check for card presence only when we enter to EGT from BODY */
		this->prev_internal_rec_state = E_RECORD_INT_ST_EGT;/*update prev_internal_rec_state to point to EGT*/
		event_data.record_state_data.record_state=E_RECORD_STATE_UNDEF;
		event_data.record_state_data.prog_id= this ->prog_id;
		stat = PVR_Notify(E_PSC_EVENT_EVENT_END_TIME_ARRIVED,&event_data);
	}

	/*notify of the new state*/
	stat = RecordSendNotify(this, E_PSC_EVENT_RECORD_STATE_CHANGED);
	EXIT_ON_ERROR;

	/* clear timer - it will be reset by this function if needed  */
    RecordClearFSMTimer (this);

#ifdef RECORD_EXTENSIONS
	/* update E_XCATALOG_PROP_RECORD_END_REX_OFFSET */
	stat = RecordSetStoreGTREXOffsets(this, E_XCATALOG_PROP_RECORD_END_REX_OFFSET);
	EXIT_ON_ERROR;
#endif


	/* handle information stored in the EIT (or next EIT) */
    stat = RecordHandleEITInfo (this);
#ifdef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
	if(stat != X_OK)
		return;
#endif
	EXIT_ON_ERROR;

	stat = RecordGetCatalogHandle (&cat_handle);
	EXIT_ON_ERROR;

	stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
	EXIT_ON_ERROR;

	/*delete this specific program from SEMS ,since we no longer require to monitor for event in EGT */
    stat = XSEMS_Delete (cat_handle,prog_handle);
	EXIT_ON_ERROR;

	/* update the scheduler because changes to the G.T. state of events might have some impact on the current recordings */
    stat = SCHEDULER_Update ();
	EXIT_ON_ERROR;

	/* process changes according to EIT if EIT should be used for state transitions */
    stat = RecordProcessCurrentEIT (this, &is_eit_exist, &eit_input) ;
	EXIT_ON_ERROR;

	stat = RecordIsUseEIT (this, XFALSE, &is_eit_input_used);
	EXIT_ON_ERROR;

	/* if EIT needs to be used then process EIT input, unless it's already in the next event */
	if ((is_eit_exist == XTRUE) && (is_eit_input_used == XTRUE) && (eit_input != E_RECORD_INP_NEXT_EIT)) {
		stat = RecordHandleFSMInput (this, eit_input, XTRUE);
		return;
	}
	EXIT_ON_ERROR;

	/* update nominal times values in case STM got here before it was updated */
	stat = RecordStoreTimeOffsets(this);
	EXIT_ON_ERROR;

	/* exit if FSM state is different then the current state of the function - to avoid actions side effects */
    stat = RecordGetFSMState (this, &internal_rec_state);
	EXIT_ON_ERROR;
	if (internal_rec_state != E_RECORD_INT_ST_EGT) {
		XDEBUG_LOW_REPORT_0(0u," return since internal_rec_state != E_RECORD_INT_ST_EGT");
		return;
	}

	stat = RecordCheckEndRBEvent (this, &is_rb_stop_on_time);
	EXIT_ON_ERROR;

	stat = RecordGetNextTimerInput (this, &scheduled_end_time, &timer_input);
	XDEBUG_LOW_REPORT_2(0u,"After call to RecordGetNextTimerInput actual_start_time: %d, timer_input: %d", scheduled_end_time.time, timer_input);
	EXIT_ON_ERROR;

    XDEBUG_LOW_REPORT_3(0u,"is rb: %d,is_to_be_stored: %d is_rb_stop_on_time: %d", this -> is_rb, this -> is_to_be_stored, is_rb_stop_on_time);

	/* if RB should go on due to EIT but event should end according to regular rules - turn off SFRB */
	if ((this -> is_rb == XTRUE) && (is_rb_stop_on_time == XFALSE) && (this -> is_to_be_stored == XTRUE)) {
		stat = TDATE_GetCurrent (&current_time);

        XDEBUG_LOW_REPORT_1(0u,"current_time: %d", current_time);
		EXIT_ON_ERROR;
		/* if past EGT - set to un SFRB */
		if (TDATE_Compare (scheduled_end_time, current_time) <= 0) {
        	stat = RecordGetCatalogHandle (&cat_handle);
			EXIT_ON_ERROR;
	      	stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
			EXIT_ON_ERROR;

			/* if TempSRB / TEMP is on, it means that there is an open StartProcess that hasen't been closed
			with FinishProcess- wait for next time entering RecordEGTState*/
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP, &is_temp);
			EXIT_ON_ERROR;
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP_SRB, &is_temp_SRB);
			EXIT_ON_ERROR;
			if (is_temp_SRB == XFALSE && is_temp == XFALSE) {
                stat = XCATALOG_StartProcess(cat_handle, prog_handle);
                EXIT_ON_ERROR;
			    stat = RB_SetSaveItemFromRBInternal (cat_handle, prog_handle, XFALSE) ;
				XDEBUG_LOW_REPORT_1(0u,"RB_SetSaveItemFromRBInternal XFALSE Called stat: %d", stat);
			    EXIT_ON_ERROR;
	            stat = XCATALOG_FinishProcess (cat_handle,prog_handle,XTRUE);
			    EXIT_ON_ERROR;
			}

	      	XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		} else {
				/* set timer to EGT end */
				RecordSetFSMTimer (this, scheduled_end_time, E_RECORD_INP_RB_STATE_CHANGED);
				return;
			}
	}

	/* handle non-rb events or rb events which should exit based on EGT timer */
	if ((this -> is_rb == XFALSE) || (is_rb_stop_on_time == XTRUE)) {
		/* set timer to next state for end of end G.T.*/
	  	RecordSetFSMTimer (this, scheduled_end_time, timer_input);
		return;
	}

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void RecordWaitStopState(_in_out_ RECORD_PROG *this)
/*!<
  \Description: Handles entering (or re-entering) the wait for stop state:
				- stop the recording or treat it as stopped
  \Parameters:
		this - the recording event which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordWaitStopState")

	XSTATUS		stat = X_OK;
	XBOOL		is_another_xconn = XFALSE;   /* whether there is another program running on the same connection */
	PANEL_XCON_STATUS panel_status = PANEL_XCON_STATUS_UNDEFINED;
	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/*notify of the new state*/
	stat = RecordSendNotify(this, E_PSC_EVENT_RECORD_STATE_CHANGED);
	EXIT_ON_ERROR;

	/* clear timer as it is no longer needed */
    RecordClearFSMTimer (this);


#ifdef XTVSER_FEATURE_BDL
	if (!Record_IsBDLEvent(this -> prog_id))
	{
#endif /* XTVSER_FEATURE_BDL */
	/* update E_XCATALOG_PROP_RECORD_END_GT_OFFSET */
	stat = RecordSetStoreGTREXOffsets(this, E_XCATALOG_PROP_RECORD_END_GT_OFFSET);
	EXIT_ON_ERROR;
#ifdef XTVSER_FEATURE_BDL
	}
#endif /* XTVSER_FEATURE_BDL */

   	/* Search for another recording which has not yet been stopped on the same xconnection */
    stat = RecordIsExistAnotherXcon (this, XTRUE, &is_another_xconn);
	EXIT_ON_ERROR;

	this -> has_been_stopped = XTRUE;

	/* if such a recording exists - go immediately to the stopped state  */
	if (is_another_xconn == XTRUE) {
		stat = RecordHandleFSMInput (this, E_RECORD_INP_STOPPED, XFALSE);
		EXIT_ON_ERROR;
		return;
	}
	if(this->last_xcon_reason==E_REC_ERR_REASON_OKAY)
	{
		if ( PANEL_GetXConStatus( this->xcon, &panel_status )==X_OK)
		{
			if ( panel_status == PANEL_XCON_STATUS_ACTIVATING )
			{
				this->last_xcon_reason = E_XREC_ERR_REASON_XCONN_RUN_TIMEDOUT;
				this->kept_last_xcon_reason	= XFALSE;
			}
			if ( panel_status == PANEL_XCON_STATUS_CONFIGURING )
			{
				this->last_xcon_reason = E_XREC_ERR_REASON_XCONN_CONFIG_TIMEDOUT;
				this->kept_last_xcon_reason	= XFALSE;
			}
		}
	}

	/* if last recording on the xconnection - call for stop */
	stat = PANEL_Stop (this -> xcon, XSTOP_MODE_DEFAULT);
	XDEBUG_HIGH_REPORT_2(0u,"after calling panel stop prog_id:%d, stat:%d \n",	this -> prog_id, stat);

	return;
}
#ifdef XTVSER_FEATURE_BDL
/*!<
  \Description: Handles entering the wait for stop CE's state:
				- stop the CE's or treat it as stopped
  \Parameters:
		this - the recording event which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
PRVFUNC void RecordWaitStopBDLCEsState(_in_out_ RECORD_PROG *this)
{
	XDEBUG_DEFINE_FUNC("RecordWaitStopBDLCEsState")

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

#ifdef XTVSER_FEATURE_BDL
	if (!Record_IsBDLEvent(this -> prog_id))
	{
#endif /* XTVSER_FEATURE_BDL */
		RecordHandleFSMInput (this, E_RECORD_INP_BDL_CES_STOPPED, XFALSE);
#ifdef XTVSER_FEATURE_BDL
	}
	else
	{
		if (this->is_cancel==XTRUE)
			RecordBDLNotifyXconnChanged(this->prog_id, RECORD_BDL_XCONN_CANCEL_REQ);
		else
			RecordBDLNotifyXconnChanged(this->prog_id, RECORD_BDL_XCONN_STOP_REQ);
	}
#endif /* XTVSER_FEATURE_BDL */

}
#endif
/*----------------------------------------------------------------------------*/
PRVFUNC void RecordWaitReleaseState(_in_out_ RECORD_PROG *this)
/*!<
  \Description: Handles entering (or re-entering) the wait for release state:
				- store whatever data is required from the xconnection before it is released.
				- release the xconnection if it is the last recording on the xconnection
  \Parameters:
		this - the recording event which is changing states.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordWaitReleaseState")

	XSTATUS		stat = X_OK;
	XBOOL		is_another_xconn = XFALSE;   /* whether there is another program running on the same connection */
#ifdef XTVSER_FEATURE_XADS
	DSM_PlayList_Id playlist_id;
	MW_EVENT_REF	mw_event_ref;
	XBOOL			valid_event_id = XFALSE;
	DSM_Channel_Id	dsm_channel_id;
	DSM_FileName dsm_filename;
	XUCHAR  file_name[PSC_MAX_FILE_NAME];
	XSTATUS				handle_stat = X_ERROR;
	XSTATUS				catalog_lock_stat = X_ERROR;
	XCATHANDLE			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE			prog_handle = XPROGHANDLE_ILLEGAL;

#endif

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	this->is_timer_initialized = XFALSE;
	ALARM_ClearREL(&this->nexus_rec_timer);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */


	/*notify of the new state*/
	stat = RecordSendNotify(this, E_PSC_EVENT_RECORD_STATE_CHANGED);
	EXIT_ON_ERROR;

	/* clear timer as it is no longer needed */
    RecordClearFSMTimer (this);

	/* Search for another recording which has not yet been stopped on the same xconnection */
    stat = RecordIsExistAnotherXcon (this, XFALSE, &is_another_xconn);
	EXIT_ON_ERROR;

    	if (this->has_been_stopped == XFALSE) {
		XDEBUG_LOW_REPORT_0(0u,"Record was stopped by E_RECORD_INP_ERROR \n");
		this -> has_been_stopped = XTRUE;
	}
	/* End fix*/

	if (is_another_xconn == XFALSE) {
		this -> is_last = XTRUE;
	} else {
		this -> is_last = XFALSE;
	}

	/* store recording end time */
    stat = PANEL_RecordGetRealEndTime(this -> xcon, &(this -> actual_end_time));
	/* if connection recording panel may return error */
	if (stat == XSTATUS_NOT_AVAILABLE) {
		stat = X_OK;
		if (this -> is_last == XTRUE) {
			this -> actual_end_time.time = 0;
			this -> actual_end_time.milli = 0;
		} else {
			stat = TDATE_GetCurrent (&(this -> actual_end_time));
		}
	}
	EXIT_ON_ERROR;

	/*if record wasn't cancelled update data from the EIT info */
	if (this -> is_cancel == XFALSE) {
        stat = RecordHandleEITInfo (this);
		      if(stat != X_OK){
	            XDEBUG_HIGH_REPORT_2(0u,"after calling RecordHandleEITInfo() prog_id:%d, stat:%d \n",  this -> prog_id, stat);
		     stat = X_OK;
		     }
	}

	/* if such a recording exists - go immediately to the ended state  */
	if (is_another_xconn == XTRUE) {
		stat = RecordHandleFSMInput (this, E_RECORD_INP_RELEASED, XFALSE);
		return;
	}

	/* if last recording on the xconnection - call for release */
	stat = PANEL_AllowRelease (this -> xcon);
	XDEBUG_HIGH_REPORT_2(0u,"PANEL_AllowRelease(%d) return stat = %d",this -> xcon,stat);
	EXIT_ON_ERROR;

#ifdef XTVSER_FEATURE_XADS

  if (stat == X_OK) {
      stat = RecordGetCatalogHandle (&cat_handle);
  }
  if (stat == X_OK) {
      catalog_lock_stat = XCATALOG_Lock (cat_handle);
	stat = catalog_lock_stat;
  }
  if (stat == X_OK) {
      handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
	stat = handle_stat;
  }

	if( X_OK == stat ) {
		stat = XMW_LOCATOR_EVENT_Read( &(this -> event_locator), &valid_event_id , &mw_event_ref);
	}

	if ( X_OK == stat ) {
		dsm_channel_id.channel_id = mw_event_ref.service_id;
		dsm_channel_id.transponder_id = mw_event_ref.transport_stream_id;
		dsm_channel_id.network_id = mw_event_ref.original_network_id;
	}

	if (stat == X_OK ) {
		stat = XPVR_GetFileNameProperty(cat_handle, prog_handle, file_name);
	}

	if( X_OK == stat ) {
			strncpy ((char *)dsm_filename.file_name, (char *)file_name, PSC_MAX_FILE_NAME);
			stat = DSM_NotifyEvent (DSM_SRC_TYPE_XPVR,
									DSM_EVENT_TYPE_RECORDING_STOP,
									&dsm_channel_id,
									&dsm_filename,
									(DSM_Connection_Id)(this->xcon),
									&playlist_id);
		}

		XDEBUG_HIGH_REPORT_2(0u,"DSM_NotifyEvent called for RECORDING DSM_EVENT_TYPE_RECORDING_STOP xconn:%d, playlist_handle:%d ", this->xcon, playlist_id);


	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  }
  if (catalog_lock_stat == X_OK) {
      XCATALOG_Unlock (cat_handle);
  }

#endif
	XDEBUG_HIGH_REPORT_2(0u,"after calling panel stop prog_id:%d, stat:%d \n",	this -> prog_id, stat);

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void RecordHandleEnded(_in_out_ RECORD_PROG *this)
/*!<
  \Description: Handles a recording which had ended.
  \Parameters:
		this - the recording event which had ended.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordHandleEnded")

	XSTATUS			stat = X_OK;
	XSTATUS			catalog_lock_stat = X_ERROR;
	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XULONG			file_size = 0;  /* size of the recorded program file - for updating the DB field */
	XPROGRAM_ID		prog_id = XPROGRAM_ID_ILLEGAL;
    XRECORD_REASON		reason = E_REC_ERR_REASON_OKAY;  /* record_reason for updating a failed event */
#ifdef XTVSER_FEATURE_BDL
	XPROGRAM_ID		bdl_prog_id = XPROGRAM_ID_ILLEGAL;
#endif

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

#ifdef XTVSER_FEATURE_BDL
	bdl_prog_id = this -> prog_id;
#endif

	/* fetch handle to the DB for the program */
  	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
  	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}

#ifdef XTVSER_FEATURE_BDL
	if (!Record_IsBDLEvent(this -> prog_id))
	{
#endif /* XTVSER_FEATURE_BDL */
	/*obtaing file duration */
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	this->file_duration = this->nexus_file_duration;
#else
	if (stat == X_OK){
           stat = PVR_GetFileDuration (cat_handle,prog_handle, &(this->file_duration));
	}
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */

#ifdef XTVSER_FEATURE_BDL
	}
#endif /* XTVSER_FEATURE_BDL */

	/* reset scheduler retry flag */
	if (stat == X_OK) {
        stat = CATALOG_SetPropBooleanInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED,XFALSE,XTRUE);
	}

	/* handle DB and other changes which are different whether the recording was finished or cancelled */
	if (stat == X_OK) {
		if (this -> is_cancel) {
            stat = RecordHandleCancelled (this, cat_handle, prog_handle);
		} else {
#ifdef XTVSER_FEATURE_BDL
			/* for BDL events this handling is done in recordBDL module */
			if (!Record_IsBDLEvent(this -> prog_id))
			{
#endif /* XTVSER_FEATURE_BDL */
            stat = RecordHandleFinished (this, cat_handle, prog_handle);
#ifdef XTVSER_FEATURE_BDL
			}
#endif /* XTVSER_FEATURE_BDL */
		}
	}

	/* release tuner */
	if (stat == X_OK) {
        stat = RecordReleaseTuner (this);
	}

	if ((stat == X_OK) && (this -> is_last == XTRUE)) {
        stat = RecordHandleXconLastStopped(this, cat_handle, prog_handle);
	}

	/* store program size in the DB */
    if (stat == X_OK)
	{
        if (CATALOG_IsReviewBuffer(cat_handle,prog_handle)) {
			file_size = 0;
		} else {
            stat = CATALOG_GetProgramSizeInKB (cat_handle,prog_handle,&file_size);
		}
	}
    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, file_size,XTRUE);
	}

	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}
  	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}


#ifdef XTVSER_FEATURE_BDL
	if(Record_IsBDLEvent(bdl_prog_id))
	{
		/* Notify RBDL that TE ended (record FSM finished) */
		RecordBDLNotifyTEEnded(bdl_prog_id);
	}
#endif /* XTVSER_FEATURE_BDL */



	/* notify other PSC modules that recording stopped */
	if (stat == X_OK) {
		XDEBUG_LOW_REPORT_0(0u,"Notifying E_PSC_EVENT_RECORD_ENDED");
        stat = RecordSendNotify (this, E_PSC_EVENT_RECORD_ENDED);
	}

	/* update the scheduler because changes to the G.T. state of events might have some impact on the current recordings */
	if (stat == X_OK) {
        stat = SCHEDULER_Update ();
	}

	if(stat==X_OK){
    	stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_REASON, (XULONG *)&reason);
	}
	XDEBUG_HIGH_REPORT_3(0u,"recording ended prog_id:%d, record reason: %d, stat:%d \n",	this -> prog_id, reason, stat);

	/* Remove other recordings with same content but only if recording really ended */
	/* must call the Content Resolution only after the freeing of the current record */
	/* Then if the event to delete is this one, the delete will be effective */
	if ((this -> is_cancel == XFALSE) && (this -> is_rb == XFALSE)) {
		prog_id = this -> prog_id;
	}

		/* release the entry - to be reused */
    RecordFree (this);
	if (prog_id != XPROGRAM_ID_ILLEGAL) {
		RecordDelSameContent (prog_id);
	}

	/* turn off the LED if needed */
    RecordSetLED ();

	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void RecordHandleRunning(_in_out_ RECORD_PROG *this)
/*!<
  \Description: Handles receiving the running notification.
  \Parameters:
		this - the recording event which has received the recording notification.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordHandleRunning")

	XSTATUS				stat = X_OK;
	XSTATUS				handle_stat = X_ERROR;
	XSTATUS				catalog_lock_stat = X_ERROR;
	XEVENT_STATUS		event_old_status = E_XEVENT_STAT_ILLEGAL;	/*program status as stored in the DB*/
	XCATHANDLE			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE			prog_handle = XPROGHANDLE_ILLEGAL;
	XRECORD_REASON		reason = E_REC_ERR_REASON_OKAY;  /* record_reason for notifying clients */
	XDURATION			record_start_position = XDURATION_NULL; /* the file position where the program was set as recoridng */
	XTIME				real_time = XTIME_NULL;        /* actual recording start time as stored in the DB */
	XTIME				actual_start_time = XTIME_NULL;  /* actual recording start time as reported by the panel */
  XBOOL 				is_split_prog = XFALSE;
  XBOOL 				resumestatus = XFALSE;
  RECORD_PROG		*pSecond_record = XNULL;  /* object of a second recording on the same service */
  E_RECORD_INT_STATES internal_rec_state = E_RECORD_INT_ST_NULL;
#ifdef XTVSER_FEATURE_XADS
	DSM_PlayList_Id playlist_id;
	MW_EVENT_REF	mw_event_ref;
	XBOOL			valid_event_id = XFALSE;
	DSM_Channel_Id	dsm_channel_id;
  DSM_FileName dsm_filename;
  XUCHAR  file_name[PSC_MAX_FILE_NAME];
#endif

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* fetch handle to the DB for the program */
  	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
  	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}

	/* calculate and set new event status in the DB */
	if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_old_status);
	}
	if (stat == X_OK) {
        stat = RecordSetRecordingStatus (this,cat_handle,prog_handle);
	}
	/* handle EIT information for that event */
	if (stat == X_OK) {
        stat = RecordHandleEITInfo (this);
	}

	if(stat == X_OK)
		{
			stat = RecordGetSameConnIdRecording (this, &pSecond_record);
		}
	if((stat == X_OK)&&(pSecond_record != NULL))
		{
			stat = RecordGetFSMState (pSecond_record, &internal_rec_state);
			if((stat == X_OK)&&(internal_rec_state == E_RECORD_INT_ST_PRE_TUNE))
				{
					XDEBUG_LOW_REPORT_1(0u,"event is in pretune for progid %d",pSecond_record->prog_id);
					if(pSecond_record->is_first == XTRUE)
						{
							pSecond_record->is_first = XFALSE;
							this->is_first = XTRUE;
							XDEBUG_LOW_REPORT_1(0u,"is first set to true for progid %d",this->prog_id);
						}

				}
		}

	/* If this is the first time this event is recorded - store the actual start time in the catalog */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_TIME,(XULONG *)&(real_time.time));
	}
    if (stat == X_OK) {
		if (this -> is_first == XTRUE) {
        	stat = PANEL_RecordGetRealStartTime(this -> xcon, &actual_start_time);
		} else {
			stat = TDATE_GetCurrent (&actual_start_time);
		}
    }
    if ((stat == X_OK) && (real_time.time == 0)) {
        real_time = actual_start_time;
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_TIME,(XULONG)(real_time.time),XTRUE);
	}
	/* Store the start position within the file in the catalog */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_RB_RECORD_START_POSITION,
				(XULONG *)&(record_start_position));
		/* store only if this is the first time the event is stored */
    	if ((stat == X_OK) && (record_start_position == XDURATION_MAX)) {
			/* for the first event - it starts recording on the 0 position, otherwise get current file offset */
			if (this -> is_first == XFALSE) {
            	stat = PVR_GetFileDuration (cat_handle,prog_handle, &record_start_position);
			} else {
				record_start_position = 0;
			}
    		if (stat == X_OK) {
                stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RB_RECORD_START_POSITION,
						(XULONG)(record_start_position),XTRUE);
			}
		}
	}

	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropBool( cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_RESUME, &resumestatus );
		XDEBUG_HIGH_REPORT_1(0u,"RESUME strategy before record start = %d \n", resumestatus);

		if(resumestatus)
			stat = XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_RESUME, XFALSE);
	}

  if (stat == X_OK) {
	stat = RB_isProgramSplit(cat_handle, prog_handle, &is_split_prog);

	/*this was in RB_Start. Was moved here due to CQ455431*/
	if(stat == X_OK && is_split_prog)
		stat=CATALOG_SetTempPlayedRbItem (cat_handle,prog_handle,XFALSE);
  }
	/*send message to clients for the first event on the xconnection */
	if ((stat == X_OK) && (this -> is_first == XTRUE)) {
		stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_REASON, (XULONG *)&reason);
		if ( stat == X_OK ) {
			MIL_LOG_3(
				stat,
				STARTED_RECORDING__PROG_ID_d_XCON_d_REC_REASON_d,
				this->prog_id, this->xcon, this->last_xcon_reason);

			stat = XCLIENT_NotifyEvent (E_XPVR_NOTIFY_START_RECORD, this -> xcon, this -> last_xcon_reason, XCLIENT_ILLEGAL_ID);
			XDEBUG_MILESTONE_3( 0u, "E_XPVR_NOTIFY_START_RECORD prog_id:%d, xcon:%d, reason:%d\n", this ->prog_id, this -> xcon, this -> last_xcon_reason);
		}

#ifdef XTVSER_FEATURE_XADS

		if( X_OK == stat ) {
			stat = XMW_LOCATOR_EVENT_Read( &(this -> event_locator), &valid_event_id , &mw_event_ref);
		}

		if ( X_OK == stat ) {
			dsm_channel_id.channel_id = mw_event_ref.service_id;
			dsm_channel_id.transponder_id = mw_event_ref.transport_stream_id;
			dsm_channel_id.network_id = mw_event_ref.original_network_id;
		}

	  if (stat == X_OK ) {
      stat = XPVR_GetFileNameProperty(cat_handle, prog_handle, file_name);
	  }

		if( X_OK == stat ) {
      strncpy ((char *)dsm_filename.file_name, (char *)file_name, PSC_MAX_FILE_NAME);
			stat = DSM_NotifyEvent (DSM_SRC_TYPE_XPVR,
									DSM_EVENT_TYPE_RECORDING_RUN,
									&dsm_channel_id,
									&dsm_filename,
									(DSM_Connection_Id)(this->xcon),
									&playlist_id);
		}

		XDEBUG_HIGH_REPORT_2(0u,"DSM_NotifyEvent called for RECORDING DSM_EVENT_TYPE_RECORDING_RUN xconn:%d, playlist_handle:%d ", this->xcon, playlist_id);


#endif

	}

	/* turn off the is first flag because it is no longer relevant */
	this -> is_first = XFALSE;

	/* notify other PSC modules that recording started */
	if (stat == X_OK) {
		XDEBUG_HIGH_REPORT_0 (0u,"Set Palyability Code in catalog when Recording has started\n");
	#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
		stat = PVR_SetPlayability (cat_handle,this -> prog_id);
		if(stat == X_OK){
	#endif
        stat = RecordSendNotify (this, E_PSC_EVENT_RECORD_STARTED);
#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
		}
#endif
	}
	/* turn LED on - if needed */
	if (stat == X_OK) {
        stat = RecordSetLED ();
	}
	/* Set whether the recording may not be stopped for a SW download */
	if ((stat == X_OK) && (this -> is_to_be_stored == XTRUE)) {
		stat = PANEL_AllowMWStop (this -> xcon, XFALSE);
		/* SARA_: Workaround for CorePorting returning status != OK */
		stat = X_OK;
	}
	/* add linked event for a manual record program */
	if ((stat == X_OK) && (event_old_status == E_XEVENT_STAT_RECORD) && (this -> is_man_record))
	{
        stat = CATALOG_AddManualLinkedEvent(cat_handle,prog_handle);
	}

	/* Check disk in order to notify the EPG about potential disk conflict at the beginning of the recording in order to avoid
 	the disk reaching its end. Don't check for RB in order to avoid EPG bug in cases where user presses "pause" close to channel
 	change. */
	if (stat == X_OK && (this -> is_rb == XFALSE)) {
		stat = XQUOTA_Check();
	}

	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}
  	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM

	if(this->nexus_file_duration == 0){

		ALARM_ClearREL(&this->nexus_rec_timer);
		this->nexus_rec_timer.repeat=XTRUE;
		this->nexus_rec_timer.milli = XRECORD_NEXUS_REC_DURATION_TIMER_INTERVAL_IN_MS;
		this->nexus_rec_timer.userdata = this;
		this->nexus_rec_timer.timer_proc = RecordNexusDurationUpdateTimer;
		stat = ALARM_SetREL(&this->nexus_rec_timer);

	}
#endif


#ifndef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
	XDEBUG_ASSERT (stat == X_OK);
	/*  changes for unsafe removal */
#endif
	XDEBUG_HIGH_REPORT_3(0u,"event started recording prog_id:%d, reason:%d, stat:%d \n",
					 this -> prog_id, reason, stat);
	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void RecordHandleStartWarn(_in_out_ RECORD_PROG *this)
{
    XSTATUS         stat = X_OK;
    XSTATUS         handle_stat = X_ERROR;
    XCATHANDLE      cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle = XPROGHANDLE_ILLEGAL;
    PSC_EVENT_DATA  eventData;

	XDEBUG_DEFINE_FUNC("RecordHandleStartWarn")
    XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this->prog_id);

    stat = RecordGetCatalogHandle (&cat_handle);
    if (stat == X_OK)
    {
        stat = XCATALOG_FindById(cat_handle, &prog_handle, this->prog_id);
    }

    if (stat == X_OK)
    {
        if (this->kept_last_xcon_reason == XFALSE)
        {
            /* update record_reason received from Panel */
            XDEBUG_LOW_REPORT_1(0u,"Update reason :%d", this->last_xcon_reason);
            stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, this->last_xcon_reason,
                E_XREC_REASON_POLICY_DEFAULT, XTRUE);
            this->kept_last_xcon_reason = XTRUE;
        }
    }

    eventData.record_failure_data.xcon = this->xcon;
    eventData.record_failure_data.reason = this->last_xcon_reason;
    PVR_Notify(E_PSC_EVENT_RECORD_START_WARNING, &eventData);
}

/*----------------------------------------------------------------------------*/
PRVFUNC void RecordHandlePlayWarn(_in_out_ RECORD_PROG *this)
/*!<
  \Description: Handles receiving a warning notification from the panel:
				- sets the event recording status and reason.
  \Parameters:
		this - the recording event which has received the warning notification.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XSTATUS			stat = X_OK;
	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
    PSC_EVENT_DATA eventData;

    RB_HANDLE       rb_handle = RB_HANDLE_ILLEGAL;

#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
	RECORD_HANDLE 	pRec_handle;
	XULONG service_type = E_XSERVICE_ALL_TYPES;
#endif

	XDEBUG_DEFINE_FUNC("RecordHandlePlayWarn")
	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* fetch handle to the DB for the program */
  	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}

	if (stat == X_OK) {
		if ( this -> kept_last_xcon_reason == XFALSE) {
			/* update record_reason received from Panel */
			XDEBUG_LOW_REPORT_1(0u,"Update reason :%d",	this -> last_xcon_reason);
			stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, this -> last_xcon_reason, E_XREC_REASON_POLICY_DEFAULT, XTRUE);
			/* signal that last_xcon_reason has been inserted in the data base */
			this -> kept_last_xcon_reason = XTRUE;
		}
	}

	/* calculate and set new event status in the DB */
    if ((stat == X_OK) && (EVENT_IsRecording (cat_handle, prog_handle) == XTRUE)) {
        stat = RecordSetRecordingStatus (this,cat_handle,prog_handle);
	}
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT

    if (stat == X_OK) {
        stat = RB_FindByRecordXcon (this->xcon, &rb_handle);
        if (stat == RB_ERR_NOT_FOUND) {
            stat = X_OK;
            rb_handle = RB_HANDLE_ILLEGAL;
        }
    }

    if (stat == X_OK) {
        stat = RB_SetRecordReason(rb_handle,this->last_xcon_reason);
    }
#endif

#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
	if(stat == X_OK){
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_SERVICE_TYPE,(XULONG*)&service_type);
		XDEBUG_LOW_REPORT_2(0u,"Service type %d for prog handle %d",service_type,prog_handle);
	}
#endif
	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}

    eventData.record_failure_data.xcon = this->xcon;
    eventData.record_failure_data.reason = this->last_xcon_reason;
        PVR_Notify(E_PSC_EVENT_RECORD_PLAY_WARNING, &eventData);

#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
	if((stat == X_OK)&&(service_type == E_XSERVICE_RECORDABLE_INTERACTIVE)){

		stat = RecordGetRecordHandle(this,&pRec_handle);
		if(stat == X_OK){
			this->set_karaoke_faild = XTRUE;
			XDEBUG_LOW_REPORT_2(0u,"record stop is called for karaoke evnt %d handle %d",prog_handle,pRec_handle);
			stat = Record_Stop( pRec_handle,XFALSE);
		}
	}
#endif
	return;
}


/*----------------------------------------------------------------------------*/
PRVFUNC void RecordNextEitError(_in_out_ RECORD_PROG *this)
/*!<
  \Description: Handles receiving next event EIT before the event body started.
  \Parameters:
		this - the recording event which has received the next event EIT.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordNextEitError")

	XSTATUS			stat = X_OK;
	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XTIME			current_time = XTIME_NULL;


	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	stat = TDATE_GetCurrent (&current_time);
	EXIT_ON_ERROR;

	/* if event not yet ended or event is RB then ignore the fact that the next EIT already arrived because body is also
	 within SKEVT boundaries. */
	if ((this -> is_rb == XFALSE) && (TDATE_Compare (current_time, TDATE_Add (this -> start_time, this -> duration)) > 0)) {
		/* fetch handle to the DB for the program */
  		if (stat == X_OK) {
			stat = RecordGetCatalogHandle (&cat_handle);
	  	}
  		if (stat == X_OK) {
			handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
			stat = handle_stat;
  		}

	/* update the recored reason in data base */
		if ( stat == X_OK) {
			stat = CATALOG_UpdateRecReason(cat_handle, prog_handle,
			E_XREC_ERR_CURRENT_EVENT_IS_LATER, E_XREC_REASON_POLICY_DEFAULT, XTRUE);
		}

		stat = RecordHandleFSMInput (this, E_RECORD_INP_ABORT, XTRUE);
		EXIT_ON_ERROR;
	}

	return;
}

/*----------------------------------------------------------------------------*\
  Notifications handling functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordHandlePropertyChanged(_in_ PSC_EVENT_DATA *pEventData)
/*!<
  \Description: Handles changes to catalog properties:
				- updates the matching fields in the recording object.
				- send internal message to the FSM
  \Parameters:
		pEventData - the data of the change.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordHandlePropertyChanged")

  	XSTATUS				stat = X_OK;
	XSTATUS				catalog_lock_stat = X_ERROR;
  	XSTATUS				handle_stat = X_ERROR;
	XCATHANDLE			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE			prog_handle = XPROGHANDLE_ILLEGAL;
	RECORD_PROG			*this = XNULL;    /* recording object of the program */
	XDURATION			new_duration = XDURATION_NULL; /* updated duration type value of the event */
	XTIME				current_time = XTIME_NULL;
	XTIME				new_time = XTIME_NULL; /* updated time of the event */

	/* locate object according to program id */
	if (stat == X_OK) {
        stat = RecordFindThisByProgram (pEventData -> catalog_data.prog_id, &this);
  	}
	/* fetch handle to the DB for the program */
  	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
  	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}
	/* handle the properties changes */
  	if (stat == X_OK) {
		XDEBUG_LOW_REPORT_3(0u,"prog_id:%d, changed property:%d, stat:%d \n",
					 	this -> prog_id, pEventData -> catalog_data.prop_num, stat);
		switch (pEventData -> catalog_data.prop_num) {
			case E_XCATALOG_PROP_START_TIME :
				new_time.milli = 0;
                stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME, &(new_time.time));

				/* do the changes only on actual changes - otherwise it might cause endless loops when in body state */
				if ((stat == X_OK) && (TDATE_Compare (new_time, this -> start_time) != 0)) {
					this -> start_time = new_time;
					if (stat == X_OK) {
						stat = TDATE_GetCurrent (&current_time);
					}
					if (stat == X_OK) {
						stat = RecordHandleFSMInput (this, E_RECORD_INP_START_TIME_CHANGED, XTRUE);
					}
				}
				break;
			case E_XCATALOG_PROP_DURATION:
                stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION, (XULONG *) &new_duration);
				if ((stat == X_OK) && ((this -> duration) != new_duration)) {
    				this -> duration = new_duration;
					stat = RecordHandleFSMInput (this, E_RECORD_INP_DURATION_CHANGED, XTRUE);
				}
				break;
#ifdef RECORD_EXTENSIONS
			case E_XCATALOG_PROP_START_TIME_EXTENSION:
                stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENSION, (XULONG *) &new_duration);
				if ((stat == X_OK) && ((this -> start_rex) != new_duration)) {
    				this -> start_rex = new_duration;
					stat = RecordHandleFSMInput (this, E_RECORD_INP_SREX_CHANGED, XTRUE);
				}
				break;
			case E_XCATALOG_PROP_END_TIME_EXTENSION:
                stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_END_TIME_EXTENSION, (XULONG *) &new_duration);
				if ((stat == X_OK) && ((this -> end_rex) != new_duration)) {
    				this -> end_rex = new_duration;
					stat = RecordHandleFSMInput (this, E_RECORD_INP_EREX_CHANGED, XTRUE);
				}
				break;
#endif

			case E_XCATALOG_PROP_STRATEGY_LINK:
				stat = RecordSendProcessEITMsg (this);
				break;
			case E_XCATALOG_PROP_REVIEW_BUFFER:
                stat = RecordHandleRBPropChanged(this, cat_handle, prog_handle);
				break;
			case E_XCATALOG_PROP_SAVE_FROM_RB:
			case E_XCATALOG_PROP_TEMP_SRB:
			case E_XCATALOG_PROP_TEMP:
                stat = RecordHandleSFRBPropsChanged(this, cat_handle, prog_handle);
				break;
			case E_XCATALOG_PROP_IS_RECORD_LED_ON:
				stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_RECORD_LED_ON, (XBOOL *) &(this -> is_led_on));
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
				RecordSetLED ();
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
				break;

			case E_XCATALOG_PROP_IS_ENABLE_GT_USE:
			case E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE:
#ifdef XTVSER_FEATURE_EGT_EXTENSION
			case E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION:
#endif /* XTVSER_FEATURE_EGT_EXTENSION */
				stat = RecordHandleGuardTimeChanged (E_PSC_EVENT_SETUP_SGT_CHANGED);
				if (stat == X_OK) {
					stat = RecordHandleGuardTimeChanged (E_PSC_EVENT_SETUP_EGT_CHANGED);
				}
				break;

                    default:
				break;
		} /* switch */
  	}

	/* free program handle */
  	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}
  	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	/* ignore a case when the program is not found since this function is called for all program changes, not specifically
	   for recording programs.  */
	if (stat == RECORD_ERR_NOT_FOUND) {
		stat = X_OK;
  	}

  	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordHandleGuardTimeChanged(_in_ E_PSC_EVENT event)
/*!<
  \Description: Handles changes to guard time settings:
				for all recording objects - update guard time fields and send notifications.
  \Parameters:
		event - the type of the change.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordHandleGuardTimeChanged")

  	XSTATUS		stat = X_OK;
  	XSTATUS		handle_stat = X_ERROR;
	XCATHANDLE	cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	int i = 0;

	/* Get catalog handle */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}

	/* send notification to all valid entries */
	for (i = 0; i < RECORD_MAX_HANDLES_NUM; i++) {
		if (RecordPrograms[i].prog_id != XPROGRAM_ID_ILLEGAL) {
			/* get program handle in the catalog */
            handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, RecordPrograms[i].prog_id);
			stat = handle_stat;
			/* handle the updates */
			switch (event) {
				case E_PSC_EVENT_SETUP_SGT_CHANGED:

					stat = CATALOG_GetProgStartAutoGuardTime (cat_handle, prog_handle, &(RecordPrograms[i].is_auto_sgt));

					if (stat == X_OK) {
                        stat = CATALOG_GetProgStartGuardTime (cat_handle, prog_handle,
																&(RecordPrograms[i].start_guard_time));
					}
					if (stat == X_OK) {
						stat = RecordHandleFSMInput (&(RecordPrograms[i]), E_RECORD_INP_SGT_CHANGED, XTRUE);
					}
					break;
				case E_PSC_EVENT_SETUP_EGT_CHANGED:

					stat = CATALOG_GetProgEndAutoGuardTime (cat_handle, prog_handle, &(RecordPrograms[i].is_auto_egt));

					if (stat == X_OK) {
                        stat = CATALOG_GetProgStopGuardTime (cat_handle, prog_handle,
																&(RecordPrograms[i].end_guard_time));
					}
					if (stat == X_OK) {
						stat = RecordHandleFSMInput (&(RecordPrograms[i]), E_RECORD_INP_EGT_CHANGED, XTRUE);
					}
					break;
				default:
					break;
			} /* switch */

			/* free program handle */
  			if (handle_stat == X_OK) {
                XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
				handle_stat = X_ERROR;
  			}
			if (stat != X_OK) {
				break;
			}
		}
	}

	XDEBUG_HIGH_REPORT_2(0u,"event:%d, stat:%d \n",	event, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordHandleXconChanged(_in_ E_PSC_EVENT event,
												_in_ PSC_EVENT_DATA *pEventData)
/*!<
  \Description: Handles changes to xconnection status:
				Stores the reason received from the panel and sends the appropriate
				fsm input for all recordings on the changed xconnection.
  \Parameters:
		event - the type of the change.
		pEventData - data of the change
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordHandleXconChanged")

  	XSTATUS				stat = X_OK;
	E_RECORD_INT_STATES internal_rec_state = E_RECORD_INT_ST_NULL;
	E_RECORD_INPUT		eit_input = E_RECORD_INP_NULL;   /* the input describing to the EIT current state */
	XBOOL				is_eit_exist = XFALSE;  /* whether the EIT exists for the connection */
#ifdef XTVSER_PR6_CGMS_A
	XBOOL				is_cgms_stored = XFALSE;
#endif
	int i = 0;

	/* handle all objects on the message xconnection */
	for (i = 0; i < RECORD_MAX_HANDLES_NUM; i++) {
		if ((RecordPrograms[i].xcon == pEventData -> xcon_data.xcon) && (RecordPrograms[i].prog_id != XPROGRAM_ID_ILLEGAL)) {
			switch (event) {
			case E_PSC_EVENT_XCON_RECORD_START:
				stat = RecordGetFSMState (&(RecordPrograms[i]), &internal_rec_state);
				/* See ULive00056970 - do not send RUNNING while in pretune time. This will cause a change in the record status
				to REOCORDING while in pretune state. It will change to the right status in SGT time.
				*/
				if ((stat == X_OK) && (internal_rec_state != E_RECORD_INT_ST_PRE_TUNE)) {
				stat = RecordHandleFSMInput (&(RecordPrograms[i]), E_RECORD_INP_RUNNING, XTRUE);
				}
#ifdef XTVSER_FEATURE_BDL
				if (Record_IsBDLEvent(RecordPrograms[i].prog_id))
				{
					RecordBDLNotifyXconnChanged(RecordPrograms[i].prog_id, RECORD_BDL_XCONN_RUNNING);
				}
#endif /* XTVSER_FEATURE_BDL */
					break;
				case E_PSC_EVENT_XCON_RECORD_STOPPED:
					/* assert that state is WAIT_STOP */
					stat = RecordGetFSMState (&(RecordPrograms[i]), &internal_rec_state);
					XDEBUG_ASSERT ((stat == X_OK) && (internal_rec_state == E_RECORD_INT_ST_WAIT_STOP));
					stat = RecordHandleFSMInput (&(RecordPrograms[i]), E_RECORD_INP_STOPPED, XTRUE);
#ifdef XTVSER_FEATURE_BDL
					if (Record_IsBDLEvent(RecordPrograms[i].prog_id))
					{
						RecordBDLNotifyXconnChanged(RecordPrograms[i].prog_id, RECORD_BDL_XCONN_STOPPED);
					}
#endif /* XTVSER_FEATURE_BDL */
					break;
				case E_PSC_EVENT_XCON_RECORD_DESTROYED:
					stat = RecordHandleFSMInput (&(RecordPrograms[i]), E_RECORD_INP_RELEASED, XTRUE);
#ifdef XTVSER_FEATURE_BDL
					if (Record_IsBDLEvent(RecordPrograms[i].prog_id))
					{
						RecordBDLNotifyXconnChanged(RecordPrograms[i].prog_id, RECORD_BDL_XCONN_DESTROYED);
					}
#endif /* XTVSER_FEATURE_BDL */
					break;
				case E_PSC_EVENT_XCON_RECORD_ERROR:
					/*-----------------6/17/2004 1:16PM-----------------
					 *  store record_reason in last_xcon_reason, the reason will be inserted
					 * 	permanently into the database in the function RecordHandleFinished()
					 *
					 * This function may be called a few times in a row, before RecordHandleFinished()
					 * has had a chance to deal with the last_xcon_reason variable. In such an erroneous
					 * situation only the last reason will be kept.
					 * --------------------------------------------------*/
					RecordPrograms[i].last_xcon_reason = (XRECORD_REASON)(pEventData -> xcon_data.extra);
					/* signal that reason should be inserted into the data base */
					RecordPrograms[i].kept_last_xcon_reason = XFALSE;

					RecordPrograms[i].signal_status = XFALSE;
					XDEBUG_LOW_REPORT_1(0u, "prog id for error %d", RecordPrograms[i].prog_id);
					if (stat == X_OK) {
						stat = RecordHandleFSMInput (&(RecordPrograms[i]), E_RECORD_INP_ERROR, XTRUE);
					}
#ifdef XTVSER_FEATURE_BDL
					if (Record_IsBDLEvent(RecordPrograms[i].prog_id))
					{
						RecordBDLNotifyXconnChanged(RecordPrograms[i].prog_id, RECORD_BDL_XCONN_ERROR);
					}
#endif /* XTVSER_FEATURE_BDL */
					break;
				case E_PSC_EVENT_XCON_RECORD_WARNING:
					/* ignore system signal loss errors and do not treat them as warnings */
					if (pEventData -> xcon_data.extra != E_XREC_ERR_REASON_SYSTEM_SIGNAL_LOSS) {
						/*-----------------6/17/2004 1:58PM-----------------
						 *  store record_reason in last_xcon_reason temporarily, the reason will be inserted
					 	 *	permanently into the database in the function RecordHandleWarn()
						 *
						 *  Please see comment above (E_PSC_EVENT_XCON_RECORD_ERROR)
						 * --------------------------------------------------*/
						RecordPrograms[i].last_xcon_reason = (XRECORD_REASON)(pEventData -> xcon_data.extra);
						/* signal that reason should be inserted into the data base */
						RecordPrograms[i].kept_last_xcon_reason = XFALSE;

						RecordPrograms[i].signal_status = XFALSE;
						XDEBUG_LOW_REPORT_1(0u, "prog id for warning %d", RecordPrograms[i].prog_id);
    					stat = PANEL_RecordGetRealEndTime(RecordPrograms[i].xcon, &(RecordPrograms[i].actual_end_time));
						/* real end time may not be available if the connection had not started recording yet */
						if (stat == XSTATUS_NOT_AVAILABLE) {
							stat = X_OK;
						}
						if (stat == X_OK) {
							stat = RecordHandleFSMInput (&(RecordPrograms[i]), E_RECORD_INP_WARN, XTRUE);
						}
					}

/* Below code is redunant. that why commented.
                    if ((pEventData->xcon_data.extra >= E_XREC_WARN_DRM_LICENSE_LOCALISATION_NOT_ALLOWED)
                       && (pEventData->xcon_data.extra < E_XREC_ERR_LAST))
                       {
                          RecordPrograms[i].last_xcon_reason = (XRECORD_REASON)(pEventData ->xcon_data.extra);
                          RecordPrograms[i].kept_last_xcon_reason = XFALSE;
                          stat = RecordHandleFSMInput (&(RecordPrograms[i]), E_RECORD_INP_WARN, XTRUE);
                       }
*/

					break;
#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
				case E_PSC_EVENT_XCON_RECORD_EVENT:
					/* stop the event its karoake*/
					stat = RecordHandleEvent(&(RecordPrograms[i]));
					break;
#endif
				case E_PSC_EVENT_XCON_EIT_NEW_EVENT:
				case E_PSC_EVENT_XCON_EIT_CHANGED:
#ifdef XTVSER_PR6_CGMS_A
					/* store once per xconnection */
					if (is_cgms_stored == XFALSE) {
						RecordPrograms[i].is_cgms_stored = XFALSE;
						is_cgms_stored = XTRUE;
					}
#endif
					XDEBUG_LOW_REPORT_0 (0u, "<TAG1> Record module received new event notification" );

                    stat = RecordProcessCurrentEIT (&(RecordPrograms[i]), &is_eit_exist, &eit_input);
					if (stat == X_OK) {
						if (is_eit_exist == XTRUE) {
							/* start offset will need to be stored again when event becomes current */
							if (eit_input == E_RECORD_INP_PREV_EIT) {
								RecordPrograms[i].is_start_offset_stored = XFALSE;
							}
						}
						stat = RecordHandleFSMInput (&(RecordPrograms[i]), E_RECORD_INP_EIT_CHANGED, XTRUE);
					}
					break;
				case E_PSC_EVENT_XCON_EIT_STATE_CHANGED:
					stat = RecordHandleFSMInput (&(RecordPrograms[i]), E_RECORD_INP_EIT_CHANGED, XTRUE);
					break;
                                case E_PSC_EVENT_XCON_RECORD_CREATED:

										 RecordPrograms[i].signal_status = XTRUE;
XDEBUG_LOW_REPORT_1(0u, "prog id for connected %d", RecordPrograms[i].prog_id);
				         break;
				default:
					break;
			} /* switch */
		}
	}
	/* handle connection specific notifications which are to be handled globally and not per object  */
	if (stat == X_OK) {
		switch (event) {
			case E_PSC_EVENT_XCON_RECORD_CREATED:
                stat = XCLIENT_NotifyEvent(E_XPVR_NOTIFY_CREATED_RECORD, pEventData -> xcon_data.xcon, 0, XCLIENT_ILLEGAL_ID);
				break;
			default:
				break;
		}
	}
	XDEBUG_LOW_REPORT_4(0u,"xcon: %d, event:%d, extra:%d, stat:%d \n",
			pEventData -> xcon_data.xcon, event, pEventData -> xcon_data.extra, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordHandleRBPropChanged(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Handles changes to RB flag
  \Parameters:
 		this - the program whose RB status has changed .
		cat_handle - catalog handle for the program whose RB status has changed
		prog_handle - handle of the program whose RB status has changed
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordHandleRBPropChanged")

  	XSTATUS			stat = X_OK;
	XSTATUS			catalog_lock_stat = X_ERROR;
	XBOOL			rb_prop_val = XFALSE;

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
	if (stat == X_OK) {
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_REVIEW_BUFFER, &rb_prop_val);
	}
	/* changes to rb flag */
	if (stat == X_OK) {
		/* changed from rb to non-rb */
		if ((this -> is_rb == XTRUE) && (rb_prop_val == XFALSE)) {
			XDEBUG_LOW_REPORT_1(0u,"Changed from RB to NON RB for prog_id : %d", this -> prog_id);
            stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RB_RECORD_START_POSITION,0,XTRUE);
			if (stat == X_OK) {
				this -> is_rb = XFALSE;
				this -> rb_id = RB_ID_ILLEGAL;
				stat = RecordHandleFSMInput (this, E_RECORD_INP_RB_STATE_CHANGED, XTRUE);
			}
		} else {
			/* changed from non-rb to rb */
			if ((this -> is_rb == XFALSE) && (rb_prop_val == XTRUE)) {
				XDEBUG_LOW_REPORT_1(0u,"Changed from NON RB to RB for prog_id : %d", this -> prog_id);
				this -> is_rb = XTRUE;
				stat = RB_GetPropHandleID (cat_handle,prog_handle,&(this -> rb_id));
				if (stat == X_OK)
					stat = RecordHandleFSMInput (this, E_RECORD_INP_RB_STATE_CHANGED, XTRUE);
			}
		}
	}

	if (stat == X_OK) {
        stat = SCHEDULER_Update ();
	}
	if (stat == X_OK) {
        stat = RecordSetLED ();
	}
  	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordHandleSFRBPropsChanged(_in_ RECORD_PROG *this,
                                        _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Handles changes to SFRB related flags
  \Parameters:
 		this - the program whose SFRB status has changed .
		cat_handle - catalog handle for the program whose RB status has changed
		prog_handle - handle of the program whose RB status has changed
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RecordHandleSFRBPropsChanged")

    XSTATUS         stat = X_OK;
    XSTATUS         catalog_lock_stat = X_ERROR;
    XBOOL           sfrb_prop_val = XFALSE;         /* whether event is SFRB event */
    XBOOL           temp_prop_val = XFALSE;         /* whether event is temporary */
    XBOOL           temp_sfrb_prop_val = XFALSE;    /* whether event is temporary saved from RB */
    XDURATION       file_duration = XDURATION_MAX;  /* current duration of the file, to be stored in cases when SFRB is toggled off */
    XEVENT_STATUS   event_status = E_XEVENT_STAT_ILLEGAL;/*program original status*/

    XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

    if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
        stat = catalog_lock_stat;
        }
    if (stat == X_OK) {
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_SAVE_FROM_RB, &sfrb_prop_val);
    }
    if (stat == X_OK) {
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_TEMP_SRB, &temp_sfrb_prop_val);
    }
    if (stat == X_OK) {
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_TEMP, &temp_prop_val);
    }
    /* event is considered SFRB only if SFRB flag is on and temp SRB flag is off */
    if (stat == X_OK) {
        /* program changed from save to not save */
        if  ((this -> is_rb == XTRUE) && (this -> is_to_be_stored == XTRUE) &&
                    ((sfrb_prop_val == XFALSE) || (temp_sfrb_prop_val == XTRUE) || (temp_prop_val == XTRUE))) {
            XDEBUG_LOW_REPORT_1(0u,"Changed from SFRB to NONSFRB for prog_id : %d", this -> prog_id);
            /* store the last save point in the DB for an SFRB that was toggled off */
            if  (EVENT_IsCurrent(cat_handle,prog_handle) == XTRUE) {
                if (stat == X_OK ) {
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
					file_duration = this->nexus_file_duration;
#else
                    stat = PVR_GetFileDuration(cat_handle,prog_handle, &file_duration);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
                }
                if (stat == X_OK) {
                    stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,(XULONG) file_duration,XTRUE);    //RB_SAVE - Duration from start RB to last stop Rec
                }

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                /* notify other PSC modules that SFRB stopped */
                if (stat == X_OK) {
                    stat = RecordSendNotify (this, E_PSC_EVENT_SAVED_FROM_RB);
                }
#endif
            }
            /* release the tuner taken by the event, because the event itself no longer needs it */
            if (stat == X_OK) {
                stat = RecordReleaseTuner (this);
            }
            if (stat == X_OK) {
                this -> is_to_be_stored = XFALSE;
                stat = RecordHandleFSMInput (this, E_RECORD_INP_RB_STATE_CHANGED, XTRUE);
            }
        }

        else {
            /* program changed from not save to save, could also happen when temp sfrb flag is removed and event already stopped
             being a RB event */
            XDEBUG_LOW_REPORT_1(0u,"Changed from NONSFRB to SFRB for prog_id : %d", this -> prog_id);
            if  ((this -> is_to_be_stored == XFALSE) &&
                (sfrb_prop_val == XTRUE) && (temp_sfrb_prop_val == XFALSE) && (temp_prop_val == XFALSE)) {
                /* assgin a tuner for the SFRB event, because until now only the RB job has a tuner */
                if (stat == X_OK) {
                    this -> is_to_be_stored = XTRUE;
                    stat = RecordAllocateTuner (this);
                    /* at this point, there shouldn't be any conflicts, but if there are, then they should be ignored */
                    if ((stat == XSTATUS_TUNER_CONFLICT) || (stat == RECORD_ERR_OUT_OF_DISK)) {
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
                        RecordHandleTunerAllocFailure(this);
#endif
                        stat = X_OK;
                    }
                }
                /* set MW not to stop recording in case of SW download, flag will stay on until recording is stopped to ensure c&s is done */
                if (stat == X_OK) {
                    stat = PANEL_AllowMWStop (this -> xcon, XFALSE);
                    /* SARA_: Workaround for CorePorting returning status != OK */
                    stat = X_OK;
                }
                if (stat == X_OK) {
                    stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,0,XTRUE);    //Reset the last save point
                }
                if (stat == X_OK) {
                    stat = RecordHandleFSMInput (this, E_RECORD_INP_RB_STATE_CHANGED, XTRUE);
                }
                /* Adding requirements of CQ 883671: if recording was failed, RB has started and recording is restarted */
                if (stat == X_OK) {
                    stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
                }
                if ((stat == X_OK) && (event_status == E_XEVENT_STAT_FAILED_RECORDING)) {
                    stat = RecordSetRecordingStatus (this,cat_handle,prog_handle);
                }
            }
        }
    }

    if (stat == X_OK) {
        stat = SCHEDULER_Update ();
    }
    if (stat == X_OK) {
        stat = RecordSetLED ();
    }
    if (catalog_lock_stat == X_OK) {
    XCATALOG_Unlock (cat_handle);
    }

    return stat;
}


/*----------------------------------------------------------------------------*\
  Starting a recording
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordStartRecording(_in_ RECORD_PROG * this)
/*!<
  \Description: Initiates recording of a program.
  \Parameters:
		this - the program to initiate recording for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordStartRecording")

	XSTATUS			stat = X_OK;
	XSTATUS			catalog_lock_stat = X_ERROR;
  	XSTATUS			handle_stat = X_ERROR;
	XSTATUS			tuner_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	RECORD_PROG		*pSecond_record = XNULL;  /* object of a second recording on the same service */
	XCHAR			name_str[20] = "";
	XUCHAR  file_name[XFILE_NAME_MAX_LEN] = ""; /* name of the program file */
	XBOOL	is_file_exist = XTRUE;
	XBOOL	is_record_status_saved = XFALSE;
	E_INTERNAL_REC  temp_record_status = E_INTERNAL_REC_NONE;
  RB_HANDLE		rb_handle = RB_HANDLE_ILLEGAL;
  PSC_RCM_JOB_HANDLE	job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
  XBOOL				is_disk_space = XFALSE; /* is there enough disk space to initiate a recording */
  XDEVMAN_LOGICAL_DEVICE_HANDLE      logical_device_handle;

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
  XDEVMAN_LOGICAL_DEVICE_INFO        logical_device_info;
#endif

  XQUOTA_PART_HANDLE part_handle = XQUOTA_PART_ILLEGAL;
  XBOOL isOnRbConnId = XFALSE;

  XBOOL 	  is_entitled = XFALSE;/*is user entitled for xtv services*/
  XEVENT_STATUS event_status = E_XEVENT_STAT_ILLEGAL;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
  XDATA	device_data;
   XUCHAR    DiskLabel[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN]="";
#else
   XUCHAR    DiskLabel[XTV_DISK_LABEL_LENGTH]="";
#endif

#ifdef XTVSER_FEATURE_IS_PAIRED_CHECK
	XBOOL		is_paired=XFALSE;/*is user entitled for xtv services*/
#endif


	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* get program handle to the catalog */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
  	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}

	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
	}

	if (stat == X_OK) {
		if(event_status == E_XEVENT_STAT_RECORDED || event_status == E_XEVENT_STAT_PARTIAL_RECORDED) {
			this->is_appended = XTRUE;
		} else {
			this->is_appended = XFALSE;
		}
	}

	if (stat == X_OK) {
        stat=XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,file_name);
	}

	/* if there is no file name or there is file name in the catalog but the file does not exist then
	the offsets properties should be initilize */
	if (stat == X_OK){
		if (strcmp((char*)file_name,"") == 0){
			/* if the is no file name in the catalog*/
			is_file_exist = XFALSE;
		}
		else {
			/* if the is a file name in the catalog but the file does not exist*/
			stat = PVR_IsFileExist(cat_handle, prog_handle, XDURATION_MAX, &is_file_exist);
		}
	}


    if(this->is_appended == XTRUE )
    {
        if(is_file_exist==XFALSE)
        {
            XDEBUG_LOW_REPORT_1 (0u, "append set to true. but file %s never exits so resetting append flag", file_name );
			this->initial_play_position = 0;
            this->is_appended = XFALSE;
        }
		else
		{
			stat=PVR_GetFileDuration(cat_handle,prog_handle,&this->initial_play_position);
		}
    }


	if ((stat == X_OK) && (is_file_exist == XFALSE)){

		stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_START_OFFSET,
			(XULONG) XDURATION_MAX, XTRUE);
		if (stat == X_OK) {
			stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_END_OFFSET,
				(XULONG) XDURATION_MAX, XTRUE);
		}
		if (stat == X_OK) {
			stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET,
				(XULONG) XDURATION_MAX, XTRUE);
		}
		if (stat == X_OK) {
			stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_END_OFFSET,
				(XULONG) XDURATION_MAX, XTRUE);
		}
		if (stat == X_OK) {
			stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,
				(XULONG) 0, XTRUE);
		}
		XDEBUG_HIGH_REPORT_2(0u,"initialized offsets for prog_handle  = %d,stat = %d",prog_handle,stat);
  	}

	if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *)&temp_record_status);
	}
	if (stat == X_OK) {
		is_record_status_saved = XTRUE;
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,E_INTERNAL_REC_START_REQ,XTRUE);
	}
	/*allocate tuner*/
	if (stat == X_OK) {
        tuner_stat = RecordAllocateTuner (this);
		stat = tuner_stat;
	}
	/* If the allocation request failed because there is no disk - set the event as failed, reason should already be set
	 	by psc_rcm module, so no need to repeat. */
/*Commented for CQ276370 fix*/
#if 0

	if (stat == RECORD_ERR_OUT_OF_DISK) {
    	stat = CATALOG_SetFailedEvent (cat_handle,prog_handle,
				E_XREC_ERR_REASON_OK, E_XREC_REASON_POLICY_DEFAULT);
		this -> is_set_failed = XTRUE;
		stat = RECORD_ERR_OUT_OF_DISK;
	}
#endif

  /* Check if this program belongs to RB */
  if (stat == X_OK)
    stat = RecordCheckIfOnRBConnID (this, &rb_handle, &isOnRbConnId);
  if ((stat == X_OK) && (rb_handle != RB_HANDLE_ILLEGAL) && (isOnRbConnId == XTRUE)) {

    /* save disk label in catalog for RB events*/
	stat = RB_GetRbDiskLabel(rb_handle, DiskLabel);
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
	if (stat == X_OK)
      stat = CATALOG_SetPropStringInternal (cat_handle,prog_handle, E_XCATALOG_PROP_UNIQUE_DISK_ID,
                                            DiskLabel, XTRUE);
	XDEBUG_LOW_REPORT_1(0u,"Setting disk ID from RB = %s \n", DiskLabel);
#elif defined (XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK)
    if (stat == X_OK)
      stat = CATALOG_SetPropStringInternal (cat_handle,prog_handle, E_XCATALOG_PROP_DISK_LABEL,
                                            DiskLabel, XTRUE);
	XDEBUG_LOW_REPORT_1(0u,"Setting disk label from RB = %s \n", DiskLabel);
#endif

  }

#ifdef XTVSER_FEATURE_BDL
/* Do not assign disk for data xpush */
  if (!RecordIsDataXPush(this->prog_id))
  {
#endif

	/* Check if there is enough free space before initiating a recording
	(workaround for the disk full bug). not checking for RB only programs because this
	might cause troubles for the EPG as the RB will containg a very small
		file */
	  /*Disk assignment was moved from RecordSGTState*/
		if ((stat == X_OK) && (this -> is_to_be_stored == XTRUE)) {
	    if (isOnRbConnId == XTRUE)
	        stat = XPVR_GetPartHandleFromDiskLabel(DiskLabel, XQUOTA_FOR_REVIEW_BUFFER, &part_handle);
	    if (stat == X_OK)
			  stat = PSC_RCM_FindRecordJobByProgId(this -> prog_id, &job_handle);
			if (stat == X_OK) {
				stat = PSC_RCM_AssignDisk(job_handle, &is_disk_space, &part_handle);
			}
			/* if no disk is available - stop the recording using stop record internal for cases when we only need to un-save SFRB */
			if ((stat == X_OK) && (is_disk_space == XFALSE)) {
		          stat = CATALOG_UpdateRecReason(cat_handle, prog_handle,	E_REC_ERR_REASON_NO_DISK,
											E_XREC_REASON_POLICY_DEFAULT, XTRUE);
				if (stat == X_OK) {
					stat = XPVR_StopCurrentRecording_internal (this -> prog_id);
	        /* record was stoppped. Set error status to exit function */
	        stat = X_ERROR;
		 		}
			}
	    /* save disk label in catalog*/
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
#elif defined (XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK)
	        stat = XDEVMAN_GetDeviceInfo(logical_device_handle,  &logical_device_info);
	        stat = CATALOG_SetPropStringInternal (cat_handle,prog_handle, E_XCATALOG_PROP_DISK_LABEL,
	                                              logical_device_info.deviceSpec.diskInfo.diskLabel, XTRUE);
	      	XDEBUG_LOW_REPORT_2(0u,"After AssignDisk: label = %s, part_handle = %ld",logical_device_info.deviceSpec.diskInfo.diskLabel, part_handle);
#endif
	      }

	    }
	}
#ifdef XTVSER_FEATURE_BDL
  } /*not data xpush*/
#endif
                                      //        (XUCHAR*)logical_device_info.deviceSpec.diskInfo.diskLabel, XTRUE);


	/* look for another recording with the same conn_id */
	if (stat == X_OK) {
        stat = RecordGetSameConnIdRecording (this, &pSecond_record);
	}

	if(pSecond_record != NULL )
	{
		/* MSCQ1720700: Assert at "record.c" during 2SR + Xpush in background - DBS HD PVR ( FD on )
		   Second recording is not NULL. It means the second recording and current are sharing same xconnection
		   This is possible only in RB
		   Still if RCM assigns same connection ID for non RB events, it is problem with connection ID assignment logic
		   To overcome this case, in PVR following code is added */

		/* When both recordings using same connection ID are not of RB type */
		if(this->is_rb==XFALSE && pSecond_record ->is_rb == XFALSE )
		{
			XDEBUG_LOW_REPORT_3 (0u, "CurrentProgId[%d] MatchingProgId [%d] ConnectionId[%d] Assigning SecondRecord to NULL", this->prog_id, pSecond_record->prog_id, this ->conn_id );
			pSecond_record = XNULL;
		}
	}



	/*We need to do entitlement checking here itself,  only for RB entries to avoid scenarios like CQ995489. For regular non RB entries it is done in SGT state.
	Since for Directv projects ,to start RB no entitlement check is required , the below implementation is only  for non DIRECTV projects*/


#ifndef XTVSER_CONFIG_PROJECT_DIRECTV
		/*check if user is entiteld to use xtv-if not , don't record*/
		if(stat == X_OK){
			stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
		}

		if (stat == X_OK) {
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
			stat = PSCCA_IsXTVEntitled (&is_entitled);
#else
			is_entitled = XTRUE;
			stat = X_OK;
#endif
		}

		XDEBUG_LOW_REPORT_2(0u," is_RB %d event status %d ",this->is_rb,event_status);


#ifdef XTVSER_FEATURE_IS_PAIRED_CHECK
		if (stat==X_OK){
			stat=PSCCA_IsPaired(&is_paired);
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
			stat = X_OK;
#endif
		}
		if ((stat==X_OK) && ((is_entitled == XFALSE) || (is_paired == XFALSE)) && (this->is_rb == XTRUE)) {
#else
		if ((stat == X_OK) && (is_entitled == XFALSE) && (this->is_rb == XTRUE)) {
#endif
			if((event_status == E_XEVENT_STAT_RECORDED) || (event_status == E_XEVENT_STAT_PARTIAL_RECORDED))
				{
					XDEBUG_HIGH_REPORT_1(0u,"Marked the event as partial %d",prog_handle);
					 stat=CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,(XULONG) E_INTERNAL_REC_RECORDED,XTRUE);
					stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, E_REC_WARN_REASON_CA_NO_ALLOW, E_XREC_REASON_POLICY_DEFAULT, XTRUE);
					 stat = CATALOG_SetDefaultBGStrategy (cat_handle, prog_handle);
				}
			else
				{

			XDEBUG_HIGH_REPORT_2(0u,"CARD ERROR for RB prog_id:%d, stat:%d Set No entitlment \n",	this -> prog_id, stat);
			stat = CATALOG_SetFailedEvent (cat_handle,prog_handle,
							E_REC_WARN_REASON_CA_NO_ALLOW, E_XREC_REASON_POLICY_DEFAULT);
			this -> is_set_failed = XTRUE;
				}
			stat = RECORD_ERR_XTV_NOT_ENTITLED;
			is_record_status_saved = XFALSE;
		} else if (stat == E_XCA_NO_CARD) {
				if((event_status == E_XEVENT_STAT_RECORDED) || (event_status == E_XEVENT_STAT_PARTIAL_RECORDED))
				{
					XDEBUG_HIGH_REPORT_1(0u," No Card Marked the event as partial %d ",prog_handle);
					 stat=CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,(XULONG) E_INTERNAL_REC_RECORDED,XTRUE);
					stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, E_REC_WARN_REASON_CA_NEED_CARD, E_XREC_REASON_POLICY_DEFAULT, XTRUE);
					 stat = CATALOG_SetDefaultBGStrategy (cat_handle, prog_handle);
				}

				else{
				XDEBUG_HIGH_REPORT_2(0u,"CARD ERROR for RB prog_id:%d, stat:%d Set Failed event", this -> prog_id, stat);
				stat = CATALOG_SetFailedEvent (cat_handle,prog_handle,
								E_REC_WARN_REASON_CA_NEED_CARD, E_XREC_REASON_POLICY_DEFAULT);
				this -> is_set_failed = XTRUE;
					}
				stat = RECORD_ERR_XTV_NOT_ENTITLED;
				is_record_status_saved = XFALSE;
		}


#endif





	/* if this is the first recording with that con_id
		initiate a new recording and mark this as first*/
	if ((stat == X_OK) && (pSecond_record == XNULL)) {
		this -> is_first = XTRUE;
		stat = RecordStartNewRecording (this, cat_handle, prog_handle);
	} else if (stat == X_OK) {
        /* start another recording, sharing the xconnection with an existing RB recording */
	    this -> is_first = XFALSE;
		XDEBUG_ASSERT ((pSecond_record -> is_rb == XTRUE) || (this -> is_rb == XTRUE));

		if (stat == X_OK) {
        	stat = RecordStartAnotherRecording (this, cat_handle, prog_handle, pSecond_record);
		}
	}

	/* set reason and status in catalog */
    if (stat == X_OK) {
        stat = RecordSetStartingReason (this, cat_handle, prog_handle);
	}

	/* we roll back the change of the record status if there is a problem with the start of the recording and event was not set as "failed"
	 by the record module. */
	if ((stat != X_OK) && (is_record_status_saved == XTRUE) && (this -> is_set_failed == XFALSE)) {
		XDEBUG_LOW_REPORT_3(0u,"Error status after recording request, stat = %d, prog = %d, previos record status = %d",
			stat, prog_handle, temp_record_status);
        CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,temp_record_status,XTRUE);
	}
	/* set end recording value to 0 */
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_EIT_END_OFFSET, XDURATION_MAX,XTRUE);
	}
	/* set GT REX offsets */
	if (stat == X_OK) {
		/* MSCQ993201 : Dont set MAX for E_XCATALOG_PROP_RECORD_START_GT_OFFSET here ,because by default it will be set to  MAX value when you book an event.
		Later , if split happens or recover happens , resetting this value is taken care by RB.c & pvr_recover.c files */
		/*stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_START_GT_OFFSET,XDURATION_MAX,XTRUE);*/
		stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_END_GT_OFFSET,XDURATION_MAX,XTRUE);
#ifdef RECORD_EXTENSIONS
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_START_REX_OFFSET,XDURATION_MAX,XTRUE);
		stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_END_REX_OFFSET,XDURATION_MAX,XTRUE);
#endif
	}
	/* store schedule related offsets */
	if (stat == X_OK) {
        stat = RecordStoreTimeOffsets (this);
	}

	/* free program handle */
  	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}
  	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	if (stat == X_OK) {
		sprintf ((char *)name_str, "rec:%lu", this -> prog_id);
		FSM_SetName (this -> fsm, name_str);
	}
	if (stat == X_OK) {
		stat = RecordHandleFSMInput (this, E_RECORD_INP_RUN, XFALSE);
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. prog_id:%d prog_handle:%d stat:%d\n", this -> prog_id, prog_handle, stat);

	return stat;
}
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM

unsigned int ser_chge_time_ticks;
unsigned int ser_chge_time_milli_secs;
unsigned int g_xconn;
#endif
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordStartNewRecording(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Initiate a recording on a new xconnection.
  \Parameters:
 		this - the program which is to start recording .
		cat_handle - catalog handle for the program to start recording
		prog_handle - handle of the program which is to start recording
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordStartNewRecording")

	XSTATUS		stat = X_OK;
	XSTATUS		catalog_lock_stat = X_ERROR;
    XULONG      max_bitrate = 0; /* maximum bitrate expected for that program for disk limit calculations */
	XULONG		ave_bitrate = 0; /* average expected bitrate for that program for disk limit calculations */
	XLOCATOR	src; 	/* source locator for the recording */
	XLOCATOR 	dest;      /* destination locator for the recording */
	XCDATA		xcdata_dest; /* data type used for creating the destination locator */
	XUCHAR      file_name[XFILE_FULL_PATH_NAME_MAX_LEN]; /* file name on which to start record */
	XUCHAR		stream_def_type = XSTREAM_DEFINITION_TYPE_UNDEF;
#ifdef XTVSER_CONFIG_PROJECT_SKYIT
	XCLIENT_ID client_id = 0;
	XCHAR client_name[XCLIENT_MAX_NAME_LEN] = "";
#endif

	PSC_RCM_JOB_HANDLE	job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
	XULONG Tuner_num;

	XBOOL		isHDcapable = XFALSE;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	hLDevice = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;


#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR xloc_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

#ifdef XTVSER_FEATURE_XADS
	DSM_PlayList_Id playlist_id;
	MW_EVENT_REF	mw_event_ref;
	XBOOL			valid_event_id = XFALSE;
	DSM_Channel_Id	dsm_channel_id;
  DSM_FileName dsm_filename;
#endif

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* lock the catalog before doing any changes */
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}


	/* Check if evend is in HD format while STB is not supporting*/
    if (stat == X_OK) {
            stat = RecordIsPlatformHDcapable (&isHDcapable);
        if (stat == X_OK) {
            stat = XCATALOG_GetPropU8 (cat_handle, prog_handle, E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, &stream_def_type);
        }
           if ((stat == X_OK) && (isHDcapable == XFALSE) && (stream_def_type == XSTREAM_DEFINITION_TYPE_VIDEO_HD)) {
            stat = CATALOG_SetFailedEvent (cat_handle, prog_handle,
                E_XREC_ERR_REASON_UNSUPPORTED_STREAM_TYPE, E_XREC_REASON_POLICY_DEFAULT);
			this -> is_set_failed = XTRUE;
            stat=RECORD_ERR_UNSUPPORTED_STREAM_TYPE;
        }
    }

#ifdef XTVSER_FEATURE_BDL
	if (!Record_IsBDLEvent(this -> prog_id))
	{
#endif /* XTVSER_FEATURE_BDL */
	/* generate destination locator for recording */
	if (stat == X_OK ) {
        stat = PVR_SetStartRecordFileName(cat_handle,prog_handle);
	}
#ifdef XTVSER_FEATURE_BDL
	}
#endif /* XTVSER_FEATURE_BDL */

	if (stat == X_OK ) {
        stat = XPVR_GetFileNameProperty(cat_handle, prog_handle, file_name);
	}

	/* unlock after catalog updates have finished */
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
	{
			int index;
			for(index=0;index<strlen(file_name);index++){
				if(file_name[index]=='\\'){
					file_name[index]='/';
				}
			}
		}
#endif
	xcdata_dest.data   = (XUCHAR*)file_name;
	xcdata_dest.length = strlen((char *)file_name);

  XDEBUG_LOW_REPORT_1(0u,"Start recording with file name %s", file_name);

	/* SARA_: for RB perhaps we need truncate? */
	if (stat == X_OK) {

		XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_MakeFile. file_name_length:%u, file_name:%s, file_open_type:%u",
			xcdata_dest.length, xcdata_dest.data, XFILE_OPEN_MODE_LINEAR_APPEND);
#if (defined XTVSER_FEATURE_BDL) && !(defined XTVSER_CONFIG_MW_OPENTV)
		if (Record_IsBDLEvent(this->prog_id))
		{
#ifndef XTVSER_CONFIG_MW_OPENTV
			/* TBD - pass the filename to Core
			xcdata_dest.data   = "";
			xcdata_dest.length = 0; */
			stat = XMW_LOCATOR_MakeFile (XCDATA_MakeConst(&xcdata_dest), XFILE_OPEN_MODE_BDL, &dest);
#endif
		}
		else
		{
#endif /* XTVSER_FEATURE_BDL */

		stat = XMW_LOCATOR_MakeFile (XCDATA_MakeConst(&xcdata_dest),XFILE_OPEN_MODE_LINEAR_APPEND,&dest);
#if (defined XTVSER_FEATURE_BDL) && !(defined XTVSER_CONFIG_MW_OPENTV)

		}
#endif /* XTVSER_FEATURE_BDL */

		TYPE2STR_EAPI_XLOCATOR(&dest, xloc_str);
		XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeFile. status:%d, xlocator:%s", stat, xloc_str);
	}

	/* disk power should be turned on already - but request that it should not turn off */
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
		strncpy((char*)devInfo.deviceSpec.diskInfo.driveLetter,(char*)file_name, DRIVE_LETTER_PREFIX_LEN - 1);
		devInfo.deviceSpec.diskInfo.driveLetter[DRIVE_LETTER_PREFIX_LEN - 1] = '\0';
#endif

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
#else
		if(stat == X_OK)
			stat = PANEL_FindDriveHandle((XUCHAR*)devInfo.deviceSpec.diskInfo.driveLetter, &(this->drive_handle));


		if (stat == X_OK)
			stat = PANEL_PowerDeviceON(E_XPVR_DRIVE_USER_RECORD_CAS_PVPDISK,this->drive_handle);
#endif
	}

	#ifdef XTVSER_CONFIG_PROJECT_SKYIT
		this -> event_locator.is_xpush_event = XFALSE;

		if(stat == X_OK)
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
					E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);

		if(stat == X_OK)
		stat = XCLIENT_GetPropString(client_id,E_XCLIENT_PROP_NAME,
				(XUCHAR*)client_name);

		if(strcmp ((XUCHAR*)client_name,"XPUSH") == 0)
			this -> event_locator.is_xpush_event = XTRUE;
	#endif

	/* call the panel to start record */
	TYPE2STR_EAPI_XLOCATOR_EVENT(&(this -> event_locator), src_str);
	XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_MakeFromLocatorEvent. event_loc:%s", src_str);

	XMW_LOCATOR_MakeFromLocatorEvent (&(this -> event_locator), &src);
#ifdef XTVSER_FEATURE_XADS

		if( X_OK == stat ) {
			stat = XMW_LOCATOR_EVENT_Read( &(this -> event_locator), &valid_event_id , &mw_event_ref);
		}

		if ( X_OK == stat ) {
			dsm_channel_id.channel_id = mw_event_ref.service_id;
			dsm_channel_id.transponder_id = mw_event_ref.transport_stream_id;
			dsm_channel_id.network_id = mw_event_ref.original_network_id;
		}

		if( X_OK == stat ) {
      strncpy ((char *)dsm_filename.file_name, (char *)file_name, PSC_MAX_FILE_NAME);
			stat = DSM_NotifyEvent (DSM_SRC_TYPE_XPVR,
									DSM_EVENT_TYPE_RECORDING_CONFIG,
									&dsm_channel_id,
									&dsm_filename,
									DSM_INVALID_CONNECTION,
									&playlist_id);
		}

		XDEBUG_HIGH_REPORT_2(0u,"DSM_NotifyEvent called for RECORDING DSM_EVENT_TYPE_RECORDING_CONFIG xconn:%d, playlist_handle:%d ", DSM_INVALID_CONNECTION, playlist_id);


#endif


	TYPE2STR_EAPI_XLOCATOR(&src, dest_str);
	XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_MakeFromLocatorEvent. xlocator:%s", dest_str);

	if (stat == X_OK) {
		stat = PANEL_RecordConfigure (this -> conn_id, &src, &dest, file_name,this ->tuner ,&(this -> xcon));
	}

	/*add to disk limit size - done here so that if configure returns an error, the limit will not be raised */
	/*compute expected bitrates*/
	if (stat == X_OK) {
        stat = CATALOG_ComputeBitrates (cat_handle,prog_handle,&max_bitrate,&ave_bitrate);
	}
/*	if (stat == X_OK) {
        stat = RecordChangeDiskLimit (this,XTRUE,max_bitrate,ave_bitrate);
	}
	*/
	XDEBUG_HIGH_REPORT_3(0u,"finished. prog_id:%d xconnection:%d stat:%d\n",
					this -> prog_id, this -> xcon, stat);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordStartAnotherRecording(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ RECORD_PROG *pExisting_record)
/*!<
  \Description: Start a recording of event which already has xconnection running for the same service.
  \Parameters:
 		this - the program that should be started.
		cat_handle - catalog handle for the program to start recording
		prog_handle - handle of the program which is to start recording
 		pExisting_record - object of the program which is already recording
 \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordStartAnotherRecording")

	XSTATUS			stat = X_OK;
	XSTATUS			catalog_lock_stat = X_ERROR;
  	XSTATUS			existing_handle_stat = X_ERROR;   /* status for handle of already recording program */

	XPROGHANDLE		existing_prog_handle = XPROGHANDLE_ILLEGAL; /* handle of already recording program  */
	XUCHAR 			existing_file_name[PSC_MAX_FILE_NAME];   /* recording file name */
	XUCHAR 			file_name[PSC_MAX_FILE_NAME];   /* original file name of program*/

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* copy xconnection related data from the existing recording */
	this -> xcon = pExisting_record -> xcon;
	this -> last_xcon_reason = pExisting_record -> last_xcon_reason;

	/* lock the catalog before doing any changes */
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}

if((pExisting_record -> signal_status) == XFALSE)
	{
		XDEBUG_LOW_REPORT_2(0u,"Keeping  Reason %d for prog_id  %d ", pExisting_record -> last_xcon_reason,this->prog_id);
       stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, pExisting_record -> last_xcon_reason,
					E_XREC_REASON_POLICY_DEFAULT, XTRUE);

	   this -> kept_last_xcon_reason =  XFALSE;

     }
else{

	XDEBUG_LOW_REPORT_0(0u," make kept_last_xcon_reason to TRUE ");
	this -> kept_last_xcon_reason =  XTRUE;
	this -> signal_status = XTRUE;
}

	/* copy file name from existing recording */
	if (stat == X_OK) {
        existing_handle_stat = XCATALOG_FindById (cat_handle, &existing_prog_handle, pExisting_record -> prog_id);
		stat = existing_handle_stat;
	}
	if (stat == X_OK) {
        stat = XCATALOG_GetPropString (cat_handle,existing_prog_handle, E_XCATALOG_PROP_FILE_NAME, existing_file_name);
	}
	if (stat == X_OK) {
        stat = XCATALOG_GetPropString (cat_handle,prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);
	}
	if (stat == X_OK) {
		/* verify that there is no file already connected to the program before connecting it to the new file */
		if ((strcmp((char *)file_name, "") != 0) && (strncmp((char *)file_name, (char *)existing_file_name, PSC_MAX_FILE_NAME) != 0)) {
            stat = CATALOG_deleteRecordFile(cat_handle,prog_handle, XTRUE);
			XDEBUG_HIGH_REPORT_3(0u,"Delete record file prog_handle:%d, file_name:%s stat:%d\n",prog_handle, file_name, stat);
		}
        stat = CATALOG_SetPropStringInternal (cat_handle,prog_handle, E_XCATALOG_PROP_FILE_NAME, existing_file_name, XTRUE);
	}
	if (existing_handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle,existing_prog_handle);
	}
	/* unlock after catalog updates have finished */
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	XDEBUG_HIGH_REPORT_3(0u,"finished. prog_id:%d existing recording id:%d stat:%d\n",
					this -> prog_id, pExisting_record -> prog_id, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordSetStartingReason(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Sets the start recording reason for cases when the recording
	had started late.
  \Parameters:
 		this - the program that is about to start.
		cat_handle - catalog handle for the program to start recording
		prog_handle - handle of the program which is to start recording
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordSetStartingReason")

	XSTATUS 			stat = X_OK;
	XSTATUS 			catalog_lock_stat = X_ERROR;
    XTIME               current_time = XTIME_NULL;
    XDURATION           latency = XDURATION_NULL;   /* the permitted latency at the beginning of the recording */
	XDURATION			time_diff = XDURATION_NULL; /* difference between current time and program start time  */
    XRECORD_REASON      reason = E_REC_ERR_REASON_OKAY;
	XREC_REASON_POLICY	policy = E_XREC_REASON_POLICY_DEFAULT;

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* lock the catalog */
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
	/* get current time */
	if (stat == X_OK) {
        stat = TDATE_GetCurrent(&current_time);
    }
    if (stat == X_OK) {
		/* compare current time with start time */
        time_diff = TDATE_Diff(current_time, this -> start_time);
		/* obtain the permitted latency */
 		stat = XSETUP_GetAllowedLatency (&latency);
	}

        if (stat == X_OK) {
		if (time_diff <= latency) {
			/* if within the permitted latency - the reason field should be reset to OK  */
			reason = E_REC_ERR_REASON_OKAY;
			/* override reason with OK*/
		   	policy = E_XREC_REASON_POLICY_OVERRIDE;
			}
		else {
			reason = E_REC_WARN_REASON_WRONG_TIMING;
			/* set reason only if there is no other error */
			policy = E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK;
		}

		XDEBUG_LOW_REPORT_2(0u,"Update reason to : %d, and policy to : %d",reason, policy);
        stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, reason, policy, XTRUE);
    }

	/* unlock the catalog */
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordSetRecordingStatus (_in_ RECORD_PROG *this,
										 _in_ XCATHANDLE cat_handle,
										 _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Sets status and reason for the program which has started recording,
				or when received a warning from the Panel.
  \Parameters:
 		this - the program that has started recording.
		cat_handle - catalog handle for the program that has started recording
		prog_handle - handle of the program that has started recording
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordSetRecordingStatus")

	XSTATUS				stat = X_OK;
	XSTATUS				catalog_lock_stat = X_ERROR;
	XEVENT_STATUS		event_status = E_XEVENT_STAT_ILLEGAL;/*program status*/
	XEVENT_STATUS		old_event_status = E_XEVENT_STAT_ILLEGAL;/*program original status*/
	XRECORD_REASON		reason = E_REC_ERR_REASON_OKAY; /*reason of start record failure/success*/
	XREC_REASON_POLICY	policy = E_XREC_REASON_POLICY_DEFAULT;
    XDURATION			latency = XDURATION_NULL;  /* the permitted latency at the beginning of the recording */
    XCLIENT_ID			client_id = XCLIENT_ILLEGAL_ID; /* if of program client */
	XTIME				current_time = XTIME_NULL;
	XTIME				record_time = XTIME_NULL;
	XBOOL				is_split_prog = XFALSE; /* whether the program is a program that was restarted because of split */
	XBOOL				is_part_end = XFALSE;    /* whether the event is a partially ended recording (used for edge cases) */
	XBOOL 				rb_prop_val = XFALSE;
	XBOOL 				sfrb_prop_val = XFALSE;


#ifdef XTVSER_CONFIG_DIRECTV_PART_REC_STATUS_POLICY_PATCH
    XTIME extendedStartTime = XTIME_NULL;
#endif

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* lock the catalog */
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
	/*get original status */
	if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&old_event_status);
	}

	if (stat == X_OK) {
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_SAVE_FROM_RB, &sfrb_prop_val);
	}
	if (stat == X_OK) {
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_REVIEW_BUFFER, &rb_prop_val);
	}

	/* if a program is already recorded that means it's a restarted program unless it's a split program - use external status
	 because internal is set to be recorded */
    if ((stat == X_OK) &&
		((EVENT_IsRecorded(cat_handle,prog_handle) == XTRUE) || (EVENT_IsFailed (cat_handle, prog_handle) == XTRUE))) {
		stat = RB_isProgramSplit (cat_handle, prog_handle, &is_split_prog);
		if (is_split_prog == XFALSE) {
        	reason = E_REC_ERR_REASON_RESTARTED;
		} else {
			reason = E_REC_WARN_REASON_WRONG_TIMING;
		}
    }

     /* calculate whether the event is a partially ended recording - if the event is already recording -
	 is_part_end will be set to true, this probably covers some edge case. */
	if (stat == X_OK) {
        stat =  RecordCalcEndStatus(this,&is_part_end);
    }
	/* Obtain current time and permitted latency */
    if (stat == X_OK) {
        stat = TDATE_GetCurrent(&current_time);
    }
    if (stat == X_OK) {
        stat = XSETUP_GetAllowedLatency (&latency);
    }


	if (stat == X_OK) {
#ifdef XTVSER_CONFIG_DIRECTV_PART_REC_STATUS_POLICY_PATCH
/* if this is the first time this event start recording update the event status */
    if ((old_event_status != E_XEVENT_STAT_RECORDING) && (old_event_status != E_XEVENT_STAT_PARTIAL_RECORDING)) {

        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME_EXTENDED,(XULONG*) &extendedStartTime.time);

        if (stat == X_OK) {
            if ((TDATE_Diff (current_time, extendedStartTime) > XTVSER_CONFIG_DIRECTV_PART_REC_ALLOWED_MISS_TOTAL)) {
                event_status=E_XEVENT_STAT_PARTIAL_RECORDING;
                if (reason == E_REC_ERR_REASON_OKAY) {
                    reason = E_REC_WARN_REASON_WRONG_TIMING;
                    policy = E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK;
                }
            }
            else
                event_status = E_XEVENT_STAT_RECORDING;
        }
    }
    else {
        //if this is NOT the first time this event start recording dont update the event status
        event_status = old_event_status;
    }
#elif defined(XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH)
	/* Adding requirements of CQ 883671 */
	if((old_event_status == E_XEVENT_STAT_FAILED_RECORDING) && rb_prop_val == XTRUE && sfrb_prop_val ==  XFALSE)	{
		event_status = old_event_status;
		reason = E_REC_ERR_REASON_REQUESTED;
		XDEBUG_LOW_REPORT_0(0u, "Don't update status if failed and restarted due to RB");
	}
	/* if this is the first time this event start recording update the event status */
    else if ((old_event_status != E_XEVENT_STAT_RECORDING) && (old_event_status != E_XEVENT_STAT_PARTIAL_RECORDING)) {
        /* Do check on first part of recording as per Sky+ spec */

		if(this->is_PFR == XTRUE)
			{
			stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_TIME,(XULONG *)&(record_time.time));

				if(TDATE_Compare(this->start_time,current_time)>=0)
					{
						event_status = E_XEVENT_STAT_RECORDING;
						XDEBUG_LOW_REPORT_0(0u," event is PFR and status is recording current time less than start time");
					}
				else if(TDATE_Compare(record_time,this->start_time)>=0)
					{

						if (TDATE_Diff(record_time,this -> start_time)>latency)
							{
							event_status = E_XEVENT_STAT_PARTIAL_RECORDING;
							XDEBUG_LOW_REPORT_0(0u,"event is PFR and start time is in body and reboot in body partial ");
							}
						else
							{
							event_status = E_XEVENT_STAT_RECORDING;
							XDEBUG_LOW_REPORT_0(0u,"event is PFR and start time is in body and reboot in body full ");
							}
					}
				else
					{
						if((TDATE_Compare(record_time,this->start_time)<0) && (this->PFR_Start_Offset == XFALSE))
						{

								event_status = E_XEVENT_STAT_RECORDING;
								XDEBUG_LOW_REPORT_0(0u," PFR event start time in SGT reboot in body itself");

						}

						else if(TDATE_Diff(current_time,this->start_time)>latency)
							{
							event_status = E_XEVENT_STAT_PARTIAL_RECORDING;
							XDEBUG_LOW_REPORT_0(0u," event is PFR and start time is in SGT and reboot in body partial ");
							}
						else
							{
							event_status = E_XEVENT_STAT_RECORDING;
							XDEBUG_LOW_REPORT_0(0u,"Amith event is PFR and start time is in SGT and reboot in body full ");
							}

					}

			}
        else if ((TDATE_Diff (current_time, this -> start_time) > latency) && (is_part_end)) {
			/* if real time is much after actual time, set the event as partially recording */
            event_status=E_XEVENT_STAT_PARTIAL_RECORDING;
				/*According to Sara we need to deal with an edge case,
				 * so we supply an explanation if there isn't one*/
			if ( reason == E_REC_ERR_REASON_OKAY) {
                reason = E_REC_WARN_REASON_WRONG_TIMING;
				policy = E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK;
            }
        } else {
			/* otherwise, set the event as a fully recording event */
            event_status= E_XEVENT_STAT_RECORDING;
        }
    }
    else {
        //if this is NOT the first time this event start recording dont update the event status
        event_status = old_event_status;
    }
#else /* <--- not XTVSER_CONFIG_DIRECTV_PART_REC_STATUS_POLICY_PATCH */
		/* check if event is partially recording */
		if (old_event_status == E_XEVENT_STAT_PARTIAL_RECORDING) {
			event_status = E_XEVENT_STAT_PARTIAL_RECORDING;
	    } else {
			/* we have to check whether the event has already a recorded content on the disk
			and if yes, then subtract the file duration from the received latency*/
		    if (((XDURATION)(TDATE_Diff (current_time, this -> start_time)) > latency) && (is_part_end)) {
				/* if real time is much after actual time, set the event as partially recording */
				event_status = E_XEVENT_STAT_PARTIAL_RECORDING;
					/*According to Sara we need to deal with an edge case,
					* so we supply an explanation if there isn't one*/
				if ( reason == E_REC_ERR_REASON_OKAY) {
	                reason = E_REC_WARN_REASON_WRONG_TIMING;
					policy = E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK;
			    }
			} else {
				/* otherwise, set the event as a fully recording event */
		        event_status = E_XEVENT_STAT_RECORDING;
			}
		}
#endif /* <--- XTVSER_CONFIG_DIRECTV_PART_REC_STATUS_POLICY_PATCH */
	}

    if (stat == X_OK) {
		/* if we have changed the reason variable, update the record_reason */
        if (reason != E_XREC_ERR_REASON_OK) {
			XDEBUG_LOW_REPORT_2(0u,"Update reason to : %d, and policy to : %d",reason, policy);
			stat = CATALOG_UpdateRecReason (cat_handle, prog_handle, reason, policy, XTRUE);
		}
    }

	/* set event status  */
	if (stat == X_OK) {

        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,event_status,XTRUE);
	}
    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,(XULONG )E_INTERNAL_REC_RECORDING,XTRUE);
	}

	/* get program client */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
    }
	/* send notification of record starting */
    if ((stat == X_OK) && (old_event_status != E_XEVENT_STAT_RECORDING) && (old_event_status != E_XEVENT_STAT_PARTIAL_RECORDING)) {
        stat = XCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_RECORD_START, this -> prog_id, 0, client_id);
    }
	/* unlock the catalog */
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	XDEBUG_HIGH_REPORT_4(0u,"finished. prog_id:%d event status:%d reason:%d stat:%d\n",
					this -> prog_id, event_status, reason, stat);
	return stat;
}


/*----------------------------------------------------------------------------*\
  Handling a stopped recording
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordHandleCancelled(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Handles a stopped recording which has been cancelled:
 				 Clears all the recording related catalog fields.
  \Parameters:
 		this - the program that stopped .
		cat_handle - catalog handle for the program that has stopped recording
		prog_handle - handle of the program that has stopped recording
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordHandleCancelled")

	XSTATUS				stat = X_OK;
	XSTATUS				catalog_lock_stat = X_ERROR;
    XRECORD_REASON		reason = E_REC_ERR_REASON_OKAY; /* current reason field - for checking whether it should be cleared */
	XUCHAR				updates = UPDATE_DEFAULT;  /* updates bitmask - for clearing up the cancel flag */
	PSC_RCM_JOB_HANDLE	job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;

	XBOOL				strategy_record;
	XULONG				xulong_data=F_XBOOKING_TYPE_UNDEF;

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* lock the catalog */
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}

	if(stat==X_OK)
	{
        stat = XCATALOG_GetPropNumber (
							cat_handle,
							prog_handle,
							E_XCATALOG_PROP_BOOKING_TYPE,
							&xulong_data);

	}
	XDEBUG_LOW_REPORT_2(0u," cancelled booking type %d for prog handle %d",xulong_data,prog_handle);
	/* reset event cancel flag */
	if (stat == X_OK) {
        stat = XCATALOG_GetPropU8 (cat_handle,prog_handle,E_XCATALOG_PROP_UPDATES_TEMPORARY,&updates);
		if (stat == X_OK) {
			UPDATE_CLR_CANCEL (updates);
            stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_UPDATES_TEMPORARY,(XULONG)updates,XFALSE);
		}
	}
	/* reset real time and duration */
    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_TIME,0,XFALSE);
    }
    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,0,XFALSE);
    }
	/* clear the file position place since the program was cancelled */
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RB_RECORD_START_POSITION,XDURATION_MAX,XTRUE);
	}
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_EIT_START_OFFSET,XDURATION_MAX,XTRUE);
	}
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_EIT_END_OFFSET,XDURATION_MAX,XTRUE);
	}
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_SCHEDULED_START_OFFSET,XDURATION_MAX,XTRUE);
	}
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_SCHEDULED_END_OFFSET,XDURATION_MAX,XTRUE);
	}
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RB_END_TIME_EVENT,0,XTRUE);
	}
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_START_GT_OFFSET,XDURATION_MAX,XTRUE);
	}
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_END_GT_OFFSET,XDURATION_MAX,XTRUE);
	}
#ifdef RECORD_EXTENSIONS
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_START_REX_OFFSET,XDURATION_MAX,XTRUE);
	}
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_END_REX_OFFSET,XDURATION_MAX,XTRUE);
	}
#endif

	/* get booking strategy */
	if (stat == X_OK)
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, &strategy_record);

	/* reset internal status */
    if (stat == X_OK) {
		if (strategy_record == XTRUE) {
            stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,(XULONG) E_INTERNAL_REC_TO_RECORD,XTRUE);
		} else {
			/* if event was cancelled and then set as reminder */
            stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,(XULONG) E_INTERNAL_REC_NONE,XTRUE);
		}
    }

	/* reset reason field if it was set with a reason caused by the recording */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_REASON, (XULONG *)&reason);
        if ((stat == X_OK) && (!RecordIsReasonNonRecordingError(reason))) {
			stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, E_REC_ERR_REASON_OKAY,
				E_XREC_REASON_POLICY_OVERRIDE, XTRUE);
        }
	}

	/* reset event status */
    if ((stat == X_OK) && !(EVENT_IsRecorded(cat_handle,prog_handle)) && (strategy_record == XTRUE)) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG) E_XEVENT_STAT_RECORD,XTRUE);
    }

	/* reset event file name if still recording on the xcon, if event is last then the file will get deleted later */
	if ((stat == X_OK) && (this -> is_last == XFALSE)) {
    	stat = CATALOG_SetPropStringInternal (cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,(XUCHAR *) "",XTRUE);

		/* Release the disk if the recording was SFRB to allow RCM to release the job_handle */
		if (stat == X_OK) {
			stat = PSC_RCM_FindRecordJobByProgId (this -> prog_id, &job_handle);
		}
		if (stat == X_OK) {
			stat = PSC_RCM_ReleaseDisk(job_handle);
        } else if (stat == PSC_RCM_ERR_NOT_FOUND) {
            stat = X_OK;
 		}
	}
	/* since the recording has been cancelled, the program is no longer a SFRB program */
    if (stat == X_OK && CATALOG_IsReviewBuffer(cat_handle,prog_handle)) {
		stat = CATALOG_SetSaveRequestFromRB (cat_handle, prog_handle,XFALSE);
		if (stat == X_OK) {
        	stat = CATALOG_SetTempSRBInternal (cat_handle, prog_handle, XFALSE);
		}
		if (stat == X_OK) {
			stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,(XULONG) 0,XTRUE);
		}
	}

	/*  need to clear the RB flag which might have been set when the recording has started,	but is no longer relevant */
       if ((stat == X_OK)&&(xulong_data!=F_XBOOKING_TYPE_UNDEF))
	{
        stat = CATALOG_SetIsReviewBuffer (cat_handle, prog_handle, XPVR_RB_HANDLE_ILLEGAL, XFALSE);
	}


	/* call refresh program for processing the required updates */
	if (stat == X_OK) {
        stat=CATALOG_RefreshProgram(cat_handle,prog_handle);
	}

	/* unlock the catalog */
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	XDEBUG_HIGH_REPORT_2(0u,"finished. prog_id:%d stat:%d\n", this -> prog_id, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordHandleFinished(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Handles a stopped recording which has not been cancelled.
  \Parameters:
 		this - the program that stopped .
		cat_handle - catalog handle for the program that has stopped recording
		prog_handle - handle of the program that has stopped recording
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordHandleFinished")

	XSTATUS			stat = X_OK;
	XSTATUS			catalog_lock_stat = X_ERROR;
	XRECORD_REASON		reason = E_REC_ERR_REASON_OKAY;  /* record_reason for updating a failed event */

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* lock the catalog */
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}

	if (stat == X_OK) {
		/* if have not inserted last_xcon_reason into the data base, i.e. we received error/warning from Panel or it was set
		 * in the function Record_Stop(), update the record reason */
		if ( this -> kept_last_xcon_reason == XFALSE) {
			stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, this -> last_xcon_reason,
					E_XREC_REASON_POLICY_DEFAULT, XTRUE);
			/* after using the last_xcon_reason variable, reset it */
			this -> kept_last_xcon_reason = XTRUE;
		}
	}

	/*if program didn't receive start record message and it wasn't already recorded/partrec there
	 * are no other events on the connection, put unknown_reason, if there are other events on the
	 * connection it will be set as failed by the chop & save functions if needed */
	if ( stat == X_OK ) {

		stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_REASON, (XULONG *)&reason);

		XDEBUG_LOW_REPORT_2(0u,"Record Reason %d for prog_id : %d",reason,this -> prog_id);

		if(reason == E_REC_WARN_REASON_CA_NO_ALLOW || reason == E_REC_WARN_REASON_CA_NEED_CARD){
			stat = CATALOG_SetFailedEvent(cat_handle,prog_handle,
						reason, E_XREC_REASON_POLICY_DEFAULT);
				this -> is_set_failed = XTRUE;
		}
		else{
			if ((EVENT_InActualRecordingState(cat_handle,prog_handle) == XFALSE) && (EVENT_IsRecorded(cat_handle,prog_handle) == XFALSE) && (this -> is_last == XTRUE)) {
			/* set an UNKNOWN reason only if there is no better one, hence we use this policy */
				stat = CATALOG_SetFailedEvent(cat_handle,prog_handle,
						E_XREC_ERR_REASON_UNKNOWN, E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK);
				this -> is_set_failed = XTRUE;
			}
  		 }
   }

   /* set the real time values */
   	if (stat == X_OK) {
		RecordSetRealDuration(this,cat_handle,prog_handle);
	}

   	/*check what is the new status and the reason*/
	if (stat == X_OK) {
        stat = RecordSetStopStatus (this,cat_handle,prog_handle);
    }

	if (stat == X_OK) {
        /* RecordSetStopStatus may have marked the event as failed */
        if (EVENT_IsFailed(cat_handle,prog_handle)) {
            /* event failed - clear out real duration */
            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_REAL, 0L, XTRUE);
		} else {
			/* event is not failed - update the RB_END_TIME_EVENT */
            stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_RB_END_TIME_EVENT,this -> file_duration,XTRUE);
		XDEBUG_LOW_REPORT_1(0u,"Set E_XCATALOG_PROP_RB_END_TIME_EVENT %d", this -> file_duration);

		}
	}

	if ((stat == X_OK) && (this -> is_rb == XFALSE)) {
        stat = CATALOG_SetDefaultBGStrategy (cat_handle, prog_handle);
	}

	/*delete this specific program from SEMS */
	if (stat == X_OK) {
        stat = XSEMS_Delete (cat_handle,prog_handle);
	}

	/* call refresh program for processing the required updates */
	if (stat == X_OK) {
        stat=CATALOG_RefreshProgram(cat_handle,prog_handle);
	}

	/* unlock the catalog */
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	XDEBUG_HIGH_REPORT_2(0u,"finished. prog_id:%d stat:%d\n", this -> prog_id, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordHandleXconLastStopped(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Handles a stopped recording which is the last one on its xconnection.
  \Parameters:
 		this - the program that stopped .
		cat_handle - catalog handle for the program that has stopped recording
		prog_handle - handle of the program that has stopped recording
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordHandleXconLastStopped")

	XSTATUS			stat = X_OK;
	XSTATUS			catalog_lock_stat = X_ERROR;
	XRECORD_REASON	reason = E_REC_ERR_REASON_OKAY;  /* record_reason for notifying clients */
	XCLIENT_ID			client_id = XCLIENT_ILLEGAL_ID; /* if of program client */
#ifdef XTVSER_FEATURE_XADS
	DSM_PlayList_Id playlist_id;
	MW_EVENT_REF	mw_event_ref;
	XBOOL			valid_event_id = XFALSE;
	DSM_Channel_Id	dsm_channel_id;
  DSM_FileName dsm_filename;
  XUCHAR  file_name[PSC_MAX_FILE_NAME];
#endif

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/*get the record_reason from DB */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_REASON, (XULONG *)&reason);
	}
	if (stat == X_OK) {

				stat = XCATALOG_GetPropNumber (cat_handle,
					prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
    		}

	/*send message to clients */
	if (stat == X_OK) {
		MIL_LOG_3(
			stat,
			STOPPED_RECORDING__PROG_ID_d_XCON_d_REC_REASON_d,
			this->prog_id, this->xcon, this->last_xcon_reason);

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
		stat = XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_STOP_MANUAL_RECORDING_PT, XFALSE);
#endif /* FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE */
        stat = XCLIENT_NotifyEvent (E_XPVR_NOTIFY_STOP_RECORD, this -> xcon, this -> last_xcon_reason, XCLIENT_ILLEGAL_ID);
		stat = XCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP, this -> prog_id, 0, client_id);
		XDEBUG_MILESTONE_3( 0u, "E_XPVR_NOTIFY_STOP_RECORD prog_id:%d, xcon:%d, reason:%d\n", this ->prog_id, this -> xcon, this -> last_xcon_reason);
	}

#ifdef XTVSER_FEATURE_XADS

		if( X_OK == stat ) {
			stat = XMW_LOCATOR_EVENT_Read( &(this -> event_locator), &valid_event_id , &mw_event_ref);
		}

		if ( X_OK == stat ) {
			dsm_channel_id.channel_id = mw_event_ref.service_id;
			dsm_channel_id.transponder_id = mw_event_ref.transport_stream_id;
			dsm_channel_id.network_id = mw_event_ref.original_network_id;
		}

	  if (stat == X_OK ) {
      stat = XPVR_GetFileNameProperty(cat_handle, prog_handle, file_name);
	  }

		if( X_OK == stat ) {
      strncpy ((char *)dsm_filename.file_name, (char *)file_name, PSC_MAX_FILE_NAME);
			stat = DSM_NotifyEvent (DSM_SRC_TYPE_XPVR,
									DSM_EVENT_TYPE_RECORDING_DESTROY,
									&dsm_channel_id,
									&dsm_filename,
									(DSM_Connection_Id)(this->xcon),
									&playlist_id);
		}

		XDEBUG_HIGH_REPORT_2(0u,"DSM_NotifyEvent called for RECORDING DSM_EVENT_TYPE_RECORDING_DESTROY xconn:%d, playlist_handle:%d ", this->xcon, playlist_id);


#endif

	/* lock the catalog before doing catalog updates*/
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}

	if ((stat == X_OK) && (this -> is_rb == XFALSE)) {
        if ((stat == X_OK) && !(EVENT_IsRecorded(cat_handle,prog_handle)) && (this -> is_cancel == XTRUE)) {
			/* if the event was cancelled - need to clean up the recording file if there is such */
            stat = CATALOG_deleteRecordFile(cat_handle,prog_handle, XFALSE);
		} else {
#ifdef XTVSER_FEATURE_BDL
			if (!Record_IsBDLEvent(this -> prog_id))
			{
#endif /* XTVSER_FEATURE_BDL */
			/* fix the file name according to file name rules */
			if (stat == X_OK) {
                stat = PVR_SetStopRecordFileName(cat_handle, prog_handle, this -> xcon);
			}
#ifdef XTVSER_FEATURE_BDL
			}
#endif /* XTVSER_FEATURE_BDL */
		}
	}

	/*send message to clients */
    if (stat == X_OK) {
        stat = XCLIENT_NotifyEvent(E_XPVR_NOTIFY_DESTROYED_RECORD, this -> xcon, 0, XCLIENT_ILLEGAL_ID);
    }

	/* unlock the catalog after catalog updates are finished */
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	XDEBUG_HIGH_REPORT_2(0u,"finished. prog_id:%d stat:%d\n", this -> prog_id, stat);

	return stat;
}

#ifdef XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordCalcEndStatusIncInterrupt(_in_ RECORD_PROG *this, _in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _out_ XBOOL *pIs_part_end )
/*!<
  \Description: Calculates whether program has partially or completely ended taking into account
                interruptions in the middle of the recording
  \Parameters:
   		this - the program that stopped .
		actualStartTime - Actual start time of recording
		pIs_part_end - whether program has partially or completely ended.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RecordCalcEndStatusIncInterrupt)

    XSTATUS stat = X_OK;          /*function status*/
    XDURATION latency = XDURATION_NULL; /* permitted latency at end of recording */
    XTIME end_time = XTIME_NULL;     /* nominal end time */
	XTIME actualStartTime = XTIME_NULL;
	XDURATION actDurationAdjusted;
	XDURATION end_skevt_offset = XDURATION_MAX;
	XDURATION start_skevt_offset = XDURATION_MAX;
    XLONG timeDiff;
#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
	XULONG service_type = E_XSERVICE_ALL_TYPES;
#endif
    if (stat==X_OK) {
        stat=XSETUP_GetAllowedLatency (&latency);
    }
    if (stat==X_OK) {
        end_time=TDATE_Add(this -> start_time, this -> duration);
    }
    if ((stat!=X_OK) || (TDATE_Diff (end_time,this -> actual_end_time)>latency)) {
        *pIs_part_end=XTRUE;
    } else {
    /* check if the event should be PARTREC according to DBS: */
	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, (XULONG * )&end_skevt_offset);
	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG * )&start_skevt_offset);

				 	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_RECORD_TIME,(XULONG*)&actualStartTime);
#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
	stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,E_XCATALOG_PROP_SERVICE_TYPE,(XULONG*)&service_type);
#endif
					actDurationAdjusted = this ->file_duration;  /* duration in ms. */
#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE

	if(service_type == E_XSERVICE_RECORDABLE_INTERACTIVE){
			if (((this -> duration) - actDurationAdjusted) > XTVSER_CONFIG_NCU_PART_REC_ALLOWED_MISS_TOTAL_NONRB) {
			*pIs_part_end=XTRUE;
		}
		else{
				*pIs_part_end=XFALSE;
			}
	}
	else{
#endif
				if(start_skevt_offset != XDURATION_MAX)
					{
					actDurationAdjusted = actDurationAdjusted - start_skevt_offset;
					XDEBUG_LOW_REPORT_1(0u," Valid skevt start offset %d",start_skevt_offset);
					}
				else
					{
    timeDiff = TDATE_Diff (this -> start_time, actualStartTime);

    actDurationAdjusted -= timeDiff;  /* adjust actual duration to what would have been if started on time */
					}
				if(end_skevt_offset != XDURATION_MAX)
					{
						actDurationAdjusted = actDurationAdjusted - ((this->file_duration)-end_skevt_offset);
						XDEBUG_LOW_REPORT_1(0u,"Valid skevt end offset %d",end_skevt_offset);
					}
				else
					{
    timeDiff = TDATE_Diff (this -> actual_end_time, end_time);

    actDurationAdjusted -= timeDiff;   /* adjust actual duration to what would have been if ended on time */
					}



	XDEBUG_LOW_REPORT_1(0u,"Actual duration adjusted %d",actDurationAdjusted);
    if (((this -> duration) - actDurationAdjusted) > XTVSER_CONFIG_NCU_PART_REC_ALLOWED_MISS_TOTAL_NONRB) {
           *pIs_part_end=XTRUE;
        }
	    else {
           *pIs_part_end=XFALSE;
		}
#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
	}
#endif
   }
	XDEBUG_LOW_REPORT_8(0u,"finished xcon=%d,duration=%d,actual duration=%d, adjusted duration=%d,actual end time=%d,is_part_end=%d, actualStartTime %d ,stat=0x%x\n",
			this -> xcon,this -> duration,this ->file_duration, actDurationAdjusted, this -> actual_end_time.time,actualStartTime,*pIs_part_end,stat);

    return stat;
}

#endif  /* XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH */


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordSetStopStatus (_in_ RECORD_PROG *this,
										 _in_ XCATHANDLE cat_handle,
										 _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Sets the status and reason for a stopped recording which has not been cancelled.
  \Parameters:
 		this - the program that stopped .
		cat_handle - catalog handle for the program that has stopped recording
		prog_handle - handle of the program that has stopped recording
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordSetStopStatus")

	XSTATUS				stat = X_OK;				/*function status*/
	XSTATUS				catalog_lock_stat = X_ERROR;
	XEVENT_STATUS		event_status = E_XEVENT_STAT_ILLEGAL;		/*event status of program*/
	XEVENT_STATUS		old_event_status = E_XEVENT_STAT_ILLEGAL;		/*original event status of program*/
	XRECORD_REASON		reason = E_REC_ERR_REASON_OKAY;  /* record_reason for updating a failed event */
    XBOOL				is_file_exist = XFALSE;   /* whether a file exists for this program or not */
    XBOOL				is_part_end = XFALSE;    /* whether the program has ended before its time or not */
    XCLIENT_ID			client_id = XCLIENT_ILLEGAL_ID; /* if of program client */
	XBOOL				strategy_record;
	XUCHAR 				record_file_name[XFILE_FULL_PATH_NAME_MAX_LEN];   /* recording file name */
	XULONG				record_file_size = 0;
#ifdef XTVSER_FEATURE_PPV_XSI_FLAGS_SUPPORT
	XUCHAR				ca_flags = 0;
	XBOOL				is_valid = XFALSE;
#endif /* XTVSER_FEATURE_PPV_XSI_FLAGS_SUPPORT */


#ifdef XTVSER_CONFIG_DIRECTV_PART_REC_STATUS_POLICY_PATCH
    XDURATION scheduledExtendedDuration = XDURATION_NULL;
#endif

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* lock the catalog */
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}

	/* get original status */
	if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&old_event_status);

	XDEBUG_HIGH_REPORT_2(0u,"this -> last_xcon_reason: %d event status %d\n",this -> last_xcon_reason,old_event_status);

	/* if event has already failed, or program never started recording - set status as failed */
	if (stat == X_OK) {
        if ((old_event_status == E_XEVENT_STAT_FAILED_RECORDING) || (old_event_status == E_XEVENT_STAT_RECORD)) {
			event_status = E_XEVENT_STAT_FAILED_RECORDING;
		}
    }
	/* check whether a file exists for the program */
    if ( (stat == X_OK) && (event_status != E_XEVENT_STAT_FAILED_RECORDING)) {
        stat = PVR_IsFileExist(cat_handle, prog_handle,this -> file_duration, &is_file_exist) ;
    }
	/* if there is no file for the program - set it as failed */
	if ((stat == X_OK) && (is_file_exist == XFALSE)) {
    	event_status = E_XEVENT_STAT_FAILED_RECORDING;
	}

#ifdef XTVSER_FEATURE_PPV_XSI_FLAGS_SUPPORT
	/* If the event is a IPPV event not purchased and FECM did not come, set it as failed */
	/* 1- Check that IPPV flag is on in E_XCATALOG_PROP_CA_FLAGS */
    if (stat == X_OK)
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,	E_XCATALOG_PROP_CA_FLAGS, (XULONG*) &ca_flags);

	if ((stat == X_OK) && ((ca_flags & IPPV_FLAG) != 0)) {
		XDEBUG_LOW_REPORT_0(0u,"1- IPPV flag on");
		/* 2- Check if FECM for this event has been received */
		if (stat == X_OK) {
			stat = XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_PURCHASE_PACKET_VALID,&is_valid);
			if (is_valid == XFALSE) {
				XDEBUG_LOW_REPORT_1(0u,"2- FECM not received, event prog_id %d set as failed", this->prog_id );
  				event_status = E_XEVENT_STAT_FAILED_RECORDING;
			} else {
				XDEBUG_LOW_REPORT_1(0u,"2- FECM received, event prog_id %d", this->prog_id );
			}
		}
	} else {
		XDEBUG_LOW_REPORT_0(0u,"1- IPPV flag off");
	}
#endif /* XTVSER_FEATURE_PPV_XSI_FLAGS_SUPPORT */

	/*cq 478095: To mark events as Failed in case of problematic 1-min recordings:*/
	if ( (stat == X_OK) && (event_status != E_XEVENT_STAT_FAILED_RECORDING)) {
    stat = XPVR_GetFileNameProperty(cat_handle, prog_handle, record_file_name);
		if(stat==X_OK)
			stat = PANEL_GetFileSize ((XUCHAR *)record_file_name, &record_file_size);

		XDEBUG_LOW_REPORT_2(0u,"FILE SIZE %u, MIN_SIZE %u\n", record_file_size, PVR_MIN_RECORDING_SIZE_IN_KB);

		/*file size should be above the threshold value*/
		if(stat == X_OK && (record_file_size <=  PVR_MIN_RECORDING_SIZE_IN_KB))
		{
			event_status = E_XEVENT_STAT_FAILED_RECORDING;
		}
	}
    if ( (stat == X_OK) && (event_status != E_XEVENT_STAT_FAILED_RECORDING)) {

#ifdef XTVSER_CONFIG_DIRECTV_PART_REC_STATUS_POLICY_PATCH
		/*if the event is RB then we could not calculate the file duration until after the cut and save*/
        if ((stat==X_OK) && (this -> is_last == XTRUE) && CATALOG_IsReviewBuffer(cat_handle,prog_handle) == XFALSE) {
            if  (old_event_status==E_XEVENT_STAT_PARTIAL_RECORDING) {
                event_status=E_XEVENT_STAT_PARTIAL_RECORDED;
            }
            else {
                /* check if the event should be PARTREC according to DirecTV: */
                if (stat==X_OK) {
                    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
                        E_XCATALOG_PROP_DURATION_EXTENDED,(XDURATION*)&scheduledExtendedDuration);
                }

                if (stat==X_OK) {
                    if ((scheduledExtendedDuration - (this ->file_duration))>XTVSER_CONFIG_DIRECTV_PART_REC_ALLOWED_MISS_TOTAL) {
                        event_status = E_XEVENT_STAT_PARTIAL_RECORDED;
                    }
                    else {
                        event_status = E_XEVENT_STAT_RECORDED;
                    }
                }
            }
        }
        else if (stat == X_OK){/*if the event is a RB item*/
			if (old_event_status == E_XEVENT_STAT_PARTIAL_RECORDING)
				event_status = E_XEVENT_STAT_PARTIAL_RECORDED;
			else if (old_event_status == E_XEVENT_STAT_RECORDING)
				event_status = E_XEVENT_STAT_RECORDED;
        }
#elif defined(XTVSER_CONFIG_NCU_PART_REC_STATUS_POLICY_PATCH)
    if ((stat==X_OK) && (this -> is_last == XTRUE) && CATALOG_IsReviewBuffer(cat_handle,prog_handle) == XFALSE) {
        if  (old_event_status==E_XEVENT_STAT_PARTIAL_RECORDING) {
            event_status=E_XEVENT_STAT_PARTIAL_RECORDED;
        } else {
			/* check whether event has partially ended or not */
            stat = RecordCalcEndStatusIncInterrupt(this,cat_handle,prog_handle, &is_part_end);
            if (is_part_end)  {
                event_status = E_XEVENT_STAT_PARTIAL_RECORDED;
            } else {
                event_status = E_XEVENT_STAT_RECORDED;
			}
        }
	}
	else if (stat == X_OK){/*if the event is a RB item - do it old way for now */
	    if  (old_event_status==E_XEVENT_STAT_PARTIAL_RECORDING) {
            event_status=E_XEVENT_STAT_PARTIAL_RECORDED;
        } else {
			/* check whether event has partially ended or not */
            stat=RecordCalcEndStatus(this,&is_part_end);
            if (is_part_end)  {
                event_status=E_XEVENT_STAT_PARTIAL_RECORDED;
            } else {
                event_status=E_XEVENT_STAT_RECORDED;
            }
		}
    }
#else /* <--- not XTVSER_CONFIG_DIRECTV_PART_REC_STATUS_POLICY_PATCH */
/* at the end of the following code block:
      event_status = E_XEVENT_STAT_RECORDED OR E_XEVENT_STAT_PARTIAL_RECORDED
      for direcTV we dont need this code, instead, we use the code above to determined PART-REC status. */
        if  (old_event_status == E_XEVENT_STAT_PARTIAL_RECORDING) {
            event_status = E_XEVENT_STAT_PARTIAL_RECORDED;
        } else {
			/* check whether event has partially ended or not */
            stat =  RecordCalcEndStatus(this,&is_part_end);
            if (is_part_end) {
                event_status = E_XEVENT_STAT_PARTIAL_RECORDED;
            } else {
                event_status = E_XEVENT_STAT_RECORDED;
            }
		}
#endif /* <--- XTVSER_CONFIG_DIRECTV_PART_REC_STATUS_POLICY_PATCH */
	}

	/* get booking strategy */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, &strategy_record);
	}
	/* if the event is not the last on the xconnection then it will be set as partial recorded and the chop & save function
	 	will set the correct status later. */
    if (( event_status == E_XEVENT_STAT_FAILED_RECORDING ) && (this -> is_last == XFALSE)) {
		event_status = E_XEVENT_STAT_PARTIAL_RECORDED;
	}

	/* if event is set for recording - set the ending status and reason */
	if ((stat == X_OK) && (strategy_record == XTRUE)) {
#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
	if ( (event_status == E_XEVENT_STAT_FAILED_RECORDING)||(this->set_karaoke_faild == XTRUE) ) {
#else
        if ( event_status == E_XEVENT_STAT_FAILED_RECORDING ) {
#endif
			stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_REASON, (XULONG *)&reason);

			/* if FAILED, the handling is done in SetFailedEvent function */
            stat = CATALOG_SetFailedEvent(cat_handle,prog_handle,reason, E_XREC_REASON_POLICY_DEFAULT);
			this -> is_set_failed = XTRUE;

        } else {
			stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_REASON, (XULONG *)&reason);

            /*set new statuses */
            if (stat == X_OK) {
                stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,event_status,XFALSE);
			}

			if ((stat == X_OK)&& ((reason != E_XREC_WARN_REASON_THERMAL_SHUTDOWN ) && (reason != E_XREC_WARN_REASON_DEVICE_ACTIVITY_STOPPED))) {
                stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,(XULONG )E_INTERNAL_REC_RECORDED,XTRUE);
			}
			/* get program client */
			if (stat == X_OK) {

				stat = XCATALOG_GetPropNumber (cat_handle,
					prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
    		}
			/* send notification to client */
    		if ((stat == X_OK) && (old_event_status != E_XEVENT_STAT_RECORDED) &&
				(old_event_status != E_XEVENT_STAT_PARTIAL_RECORDED)) {
                stat = XCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP, this -> prog_id, 0, client_id);
    		}
		}/* else */
	}/*if (STRATEGY_IS_XTV) */

	/*  if strategy changed to remind after recording initiated and stop record done */
	if (strategy_record == XFALSE )
	{
		if (stat == X_OK) {
            stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,(XULONG) E_INTERNAL_REC_NONE,XTRUE);
		}

		if (stat == X_OK) {
			/* override the previous record reason with OK */
			stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, E_REC_ERR_REASON_OKAY,
				E_XREC_REASON_POLICY_OVERRIDE, XTRUE);
		}

        if (stat == X_OK) {
            stat = CATALOG_deleteRecordFile (cat_handle,prog_handle, XFALSE);
        }

        if (stat == X_OK) {
            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_REAL, 0L,XTRUE);
        }

    }

	/* unlock the catalog */
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	XDEBUG_HIGH_REPORT_6(0u,"finished. prog_id:%d event_status:%d is_file_exist:%d is_part_end:%d strategy_record:0x%x stat:%d\n",
					this -> prog_id, event_status, is_file_exist, is_part_end, strategy_record, stat);
    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordSetRealDuration(_in_ RECORD_PROG *this,
										_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle )
/*!<
  \Description: sets real duration for program after it has stopped recording.
  \Parameters:
 		this - the program that stopped .
		cat_handle - catalog handle for the program that has stopped recording
		prog_handle - handle of the program that has stopped recording
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordSetRealDuration")

	XSTATUS 			stat = X_OK;
	XSTATUS				catalog_lock_stat = X_ERROR;
	XDURATION 			real_duration = XDURATION_NULL; /* the real duration of the program */
	XDURATION 			last_cut_position = 0;  /* last cut position for handling recording which is part of a RB */
	XDURATION			start_record_position = 0;         /* the file position where the program started recording */
	RB_HANDLE			rbHandle = RB_HANDLE_ILLEGAL;	//

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* lock the catalog */
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}

    real_duration = this -> file_duration;

	/* for review buffer event need to calculate real duration according to file offsets. the RB module is responsible for
	 	updating this data after doing chop and save */
	if (stat == X_OK && (this -> is_rb == XTRUE)) {
		/* obtain the last cut position from the rb module */
		if (stat == X_OK) {
            stat = RB_FindByXconn(this -> xcon,&rbHandle); //??? cases which rb is null - exit RB in EGT of save event
			if (stat == X_OK) {
                stat = RB_GetLastCutPositionByXcon(this -> xcon,&last_cut_position);
			} else if (stat == RB_ERR_NOT_FOUND) {
				last_cut_position = 0;
				stat = X_OK;
			}
		}


		/* get the file position where the stopped program started on the file */
		if (stat == X_OK) {
            stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_RB_RECORD_START_POSITION,
												(XULONG *)&start_record_position);
		}
		if (stat == X_OK &&  ((start_record_position < last_cut_position) || (start_record_position == XDURATION_MAX))) {
			/* if program beginning has already been cut - calculate the actual duration of the file */
			real_duration -= last_cut_position;
		} else {
			/* reduce the record start position from the real duration calculations */
			real_duration -= start_record_position;
		}
	}

	/* Assert to ensure file duration is not negetive */
#ifndef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT

	XDEBUG_ASSERT (real_duration >= 0);
#endif
   /* set the real duration in the catalog */
    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,(XULONG) real_duration,XTRUE);
    }

	XDEBUG_LOW_REPORT_1(0u,"REAL DURATION set to : %d", real_duration);

	/* unlock the catalog */
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordCalcEndStatus(_in_ RECORD_PROG *this, _out_ XBOOL *pIs_part_end )
/*!<
  \Description: Calculates whether program has partially or completely ended.
  \Parameters:
 		this - the program that stopped .
		pIs_part_end - whether program has partially or completely ended.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordCalcEndStatus")

    XSTATUS			stat = X_OK;          /*function status*/
    XDURATION		latency = XDURATION_NULL; /* permitted latency at end of recording */
    XTIME			end_time = XTIME_NULL;     /* nominal end time */


    if (stat == X_OK) {
        stat = XSETUP_GetAllowedLatency (&latency);
    }
    if (stat == X_OK) {
        end_time = TDATE_Add(this -> start_time, this -> duration);
    }
    if ((stat != X_OK) || (TDATE_Diff (end_time,this -> actual_end_time)>latency)) {
        *pIs_part_end = XTRUE;
    } else {
        *pIs_part_end = XFALSE;
    }
	XDEBUG_HIGH_REPORT_5(0u,"finished xcon=%d,end_time=0x%x,actual_end_time=0x%x,is_part_end=%d, stat = 0x%x\n",
			this -> xcon,end_time.time,this -> actual_end_time.time,*pIs_part_end,stat);

    return stat;
}


/*----------------------------------------------------------------------------*\
  Storage of schedule related offsets management
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordStoreTimeOffsets(_in_ RECORD_PROG *this)
/*!<
  \Description: Store scheduled time related offsets.
  \Parameters:
 		this - the recording program object to store time offsets for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordStoreTimeOffsets")

	XSTATUS			stat = X_OK;
	XSTATUS			catalog_lock_stat = X_ERROR;
	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XDURATION		current_file_offset = 0; /* current offset  within the file */
	XDURATION		temp_file_offset = 0; /* temp variable for getting offset  within the file */
    XDURATION		schedule_start_offset = 0;
	XTIME			current_time = XTIME_NULL;

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* ignore return status as the timer may not be turned on */
	ALARM_ClearABS (&(this -> store_offsets_timer));

	/* get program handle to the catalog */
  	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}

	if (stat == X_OK) {
		stat = TDATE_GetCurrent (&current_time);
	}
	if (stat == X_OK) {
		stat = PVR_GetFileDuration (cat_handle, prog_handle, &current_file_offset);
	}
	/*if past SKEVT start time,initialize the E_XCATALOG_PROP_SCHEDULED_START_OFFSET property to the SKEVT offset: */
	if ((stat == X_OK) && (TDATE_Compare (this -> start_time, current_time) <= 0))
	{
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, (XULONG *)(&temp_file_offset));
		if ((stat == X_OK) && (temp_file_offset == XDURATION_MAX))
		{
			if(this->is_PFR == XTRUE)
				{
				/* If the switch off was in SGT and reboot in body start offset would not be set and needs to checked and set here*/
					schedule_start_offset = current_file_offset;
					this->PFR_Start_Offset = XTRUE;
					XDEBUG_LOW_REPORT_2(0u,"scheduld start offset is %d and prgid %d",schedule_start_offset,prog_handle);
				}
			else
        	schedule_start_offset = current_file_offset - TDATE_Diff(current_time, this -> start_time);
			if (schedule_start_offset < 0)
			{
                schedule_start_offset = 0;
			}
			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_START_GT_OFFSET, (XULONG *)(&temp_file_offset));
			if ((stat == X_OK) &&
				(temp_file_offset != XDURATION_MAX) &&
				(schedule_start_offset < temp_file_offset))
			{
				XDEBUG_LOW_REPORT_2(0u,"START_OFFSET (%d) < START_GT_OFFSET (%d) , setting to START_GT_OFFSET",
					schedule_start_offset, temp_file_offset);
				schedule_start_offset = temp_file_offset;
			}

		    stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
                E_XCATALOG_PROP_SCHEDULED_START_OFFSET, schedule_start_offset, XTRUE);
			XDEBUG_LOW_REPORT_4(0u,"Setting E_XCATALOG_PROP_SCHEDULED_START_OFFSET prog_handle: %d offset: %d (0x%08x) stat: %d\n",
				prog_handle, schedule_start_offset, schedule_start_offset, stat);

			XDEBUG_LOW_REPORT_2(0u,"start offset stored. offset = %d prog_id = %d\n", schedule_start_offset, this -> prog_id);
		}
	}
	/* if past scheduled end time store current file offset if not already set */
	if ((stat == X_OK) && (TDATE_Compare (TDATE_Add (this -> start_time, this -> duration), current_time) <= 0)) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_END_OFFSET, (XULONG *)&temp_file_offset);
		if ((stat == X_OK) && (temp_file_offset == XDURATION_MAX)) {
        	stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_END_OFFSET,
						current_file_offset, XTRUE);
			XDEBUG_LOW_REPORT_2(0u,"end offset stored. offset = %d prog_id = %d\n", current_file_offset, this -> prog_id);
		}
	}

	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	if (stat == X_OK) {
		stat = RecordSetStoreOffsetsTimer (this);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordSetStoreOffsetsTimer(_in_ RECORD_PROG *this)
/*!<
  \Description: Trigger the store scheduled time related offsets timer.
  \Parameters:
 		this - the recording program object to store time offsets for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordSetStoreOffsetsTimer")

	XSTATUS		stat = X_OK;
	XTIME		current_time = XTIME_NULL;
	XTIME		end_time = XTIME_NULL; /* event end time */

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	if (stat == X_OK) {
		stat = TDATE_GetCurrent (&current_time);
	}
	end_time = TDATE_Add (this -> start_time, this -> duration);

	/* if before scheduled start time set timer to scheduled start time */
	if ((stat == X_OK) && (TDATE_Compare (current_time, this -> start_time) < 0)) {
		this -> store_offsets_timer.time = this -> start_time;
		stat = ALARM_SetABS (&(this -> store_offsets_timer));
	} else  if ((stat == X_OK) && (TDATE_Compare (current_time, end_time) < 0)) {
		this -> store_offsets_timer.time = end_time;
		stat = ALARM_SetABS (&(this -> store_offsets_timer));
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordHandleStoreOffsetsTimer (_in_out_ ALARM_ABS *pAlarm)
/*!<
  \Description: Store offsets timer callback function, to be called when timer expires.
  \Parameters:
		pAlarm - the timer.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	/* lock is not done in this function because it is called within the timer context */
	XDEBUG_DEFINE_FUNC("RecordHandleStoreOffsetsTimer")

	XSTATUS			stat = X_OK;
	RECORD_PROG		*this = XNULL; /* the recording object of that timer */
	XMSG			msg;

	/* get the recording object */
	this = (RECORD_PROG *) (pAlarm -> userdata);

	/* create the message */
	msg.RECORD_MSG_TYPE = E_RECORD_MSG_TYPE_MARK_SCHEDULE_OFFSET;
	msg.RECORD_MSG_PROGRAM_ID = this -> prog_id;
	stat = RecordSendMessage (&msg);

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordSetStoreGTREXOffsets(_in_out_ RECORD_PROG *this, _in_ E_XCATALOG_PROP prop)
/*!<
  \Description: store current offset in the right property,
  \Parameters:
		prop - the property which have to be updated
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordSetStoreGTREXOffsets")

	XSTATUS			stat = X_OK;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XSTATUS			catalog_lock_stat = X_ERROR;
	XSTATUS			handle_stat = X_ERROR;
	XDURATION		file_offset = 0;
	XDURATION		current_file_offset = 0;
	XDURATION		old_offset = 0;
	XTIME			current_time = XTIME_NULL;
	XTIME			temp_time = XTIME_NULL; /* difference between start time and real start GT/REXT */
	XULONG			scheduled_start_offset = XDURATION_NULL;


	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* get program handle to the catalog */
  	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}

	/*updating catalog with current offset*/

	if (stat == X_OK) {
		stat = TDATE_GetCurrent (&current_time);
	}
	if (stat == X_OK) {
		stat = PVR_GetFileDuration (cat_handle,prog_handle, &current_file_offset);
	}

	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, prop, (XULONG*)(&old_offset));
	}
	/* if offset has not been set yet */
	if ((stat == X_OK) && ((old_offset == XDURATION_MAX) || (old_offset == 0))) {
		switch(prop) {

			/* in case of SGT and SREX, should calculate the real offset,
				so that if record was booked after SGT/SREXT has started,
				then the offset still will be the right one and not the current when booked*/

			case E_XCATALOG_PROP_RECORD_START_GT_OFFSET:
#ifdef RECORD_EXTENSIONS
				temp_time = TDATE_Add (this -> start_time, (-1) * ((this -> start_guard_time) + (this -> start_rex)));
#else
				temp_time = TDATE_Add (this -> start_time, (-1) * (this -> start_guard_time));
#endif
				file_offset = current_file_offset - TDATE_Diff(current_time, temp_time);

				if (file_offset < 0) {
					file_offset = 0;
				}
				if (file_offset > current_file_offset) {
					file_offset = current_file_offset;
				}

				stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET, &scheduled_start_offset);
				if ((stat == X_OK) &&
					(scheduled_start_offset != XDURATION_MAX) &&
					(file_offset > (XDURATION)(scheduled_start_offset)))
				{
					file_offset = scheduled_start_offset;
					XDEBUG_LOW_REPORT_2(0u,"SGT (%d) > START_OFFSET (%d), setting file_offset to START_OFFSET",
						file_offset, scheduled_start_offset);
				}
				break;

#ifdef RECORD_EXTENSIONS
			case E_XCATALOG_PROP_RECORD_START_REX_OFFSET:

				temp_time = TDATE_Add (this -> start_time, (-1) * (this -> start_rex));
				file_offset = current_file_offset - TDATE_Diff(current_time, temp_time);

				if (file_offset < 0) {
					file_offset = 0;
				}
				if (file_offset > current_file_offset) {
					file_offset = current_file_offset;
				}

				break;
#endif
				/* cases where the right offset is the current */
			case E_XCATALOG_PROP_RECORD_END_GT_OFFSET:
#ifdef RECORD_EXTENSIONS
				temp_time = TDATE_Add (this -> start_time, (this -> end_guard_time + this -> end_rex));
				temp_time = TDATE_Add (temp_time, this -> duration);
#else
				temp_time = TDATE_Add (this -> start_time, this -> end_guard_time);
				temp_time = TDATE_Add (temp_time, this -> duration);
#endif
				file_offset = current_file_offset - TDATE_Diff(current_time, temp_time);

				if (file_offset < 0) {
					file_offset = 0;
				}
				if (file_offset > current_file_offset) {
					file_offset = current_file_offset;
				}
				break;
#ifdef RECORD_EXTENSIONS
			case E_XCATALOG_PROP_RECORD_END_REX_OFFSET:
				/* checking that the offset is not after EGT */
				temp_time = TDATE_Add (this -> start_time, this -> end_rex);
				temp_time = TDATE_Add (temp_time, this -> duration);

				file_offset = current_file_offset - TDATE_Diff(current_time, temp_time);

				if (file_offset < 0) {
					file_offset = 0;
				}
				if (file_offset > current_file_offset) {
					file_offset = current_file_offset;
				}
				break;
#endif
			default:
				break;

		}/* switch */

		if (file_offset < 0 ) {
			file_offset = 0;
		}

		stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, prop, (XULONG)file_offset , XTRUE);
	}


	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}
	/* unlock catalog  */
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	return stat;
}


/*----------------------------------------------------------------------------*\
  EIT management
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordProcessCurrentEIT(_in_ RECORD_PROG *this,
										_out_ XBOOL *pIs_eit_exist, _out_ E_RECORD_INPUT *pEit_input)
/*!<
  \Description: Analyses which EIT message should be sent to the FSM.
  \Parameters:
		this - the program to which the EIT message refers.
		pIs_eit_exist - whether EIT exists for the current connection
		pEit_input - the message to be passed to the FSM.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordProcessCurrentEIT")

  	XSTATUS				stat = X_OK;
	PANEL_EVENT_INFO	eit_info; /* information for the current EIT event */
	XBOOL				is_same_locator = XFALSE;  /* whether the locators of the EIT and the program are the same */
	XTIME				end_time = XTIME_NULL; /* end time of recording program */
	XTIME				eit_end_time = XTIME_NULL; /* end time of EIT program */
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL			isFuture = XFALSE;
	XSTATUS			handle_stat = X_ERROR;
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
	XLOCATOR_EVENT	event_locator;
	XDATA			data;
	XBOOL			IsSameService;

	E_RECORD_INT_STATES internal_rec_state = E_RECORD_INT_ST_NULL;
#endif
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	*pIs_eit_exist = XFALSE;
	*pEit_input = E_RECORD_INP_NULL;

	/* check whether EIT exists in the system - if not, then EIT input should not be used */
	if (stat == X_OK) {
        stat = RecordGetEITState (this, pIs_eit_exist);
	}

	XDEBUG_LOW_REPORT_1(0u," EIT exist : %d", *pIs_eit_exist);

	/* obtaing information regarding the current EIT event */
	if ((stat == X_OK) && ((*pIs_eit_exist) == XTRUE)) {
		stat = PANEL_RecordGetEventInfo (this -> xcon, &eit_info);
	}
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
	}
	if (stat == X_OK) {
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
	}
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT


	XDEBUG_LOW_REPORT_3 (0u, "<TAG1> Current recording program %d has event ID : event_id[0]:%d event_id[1]:%d", prog_handle, this->event_locator.event_id[0],this->event_locator.event_id[1] );


	if((stat==X_OK)&&(this->event_locator.event_id[0]==0xFF)&&(this->event_locator.event_id[1]==0xFF)&&(*pIs_eit_exist==XTRUE))
	{
		XDEBUG_LOW_REPORT_1 (0u, "<TAG1> Current recording program %d has invalid event ID", prog_handle );

		if(stat == X_OK)
		{
			stat = XMW_LOCATOR_IsSameService(
								&this->event_locator,
								&eit_info.event,
								&IsSameService);
		}

		if((stat==X_OK)&&(IsSameService==XTRUE))
		{
			stat=XMW_LOCATOR_MakeNull(&event_locator);

			data.data=(XUCHAR*)&event_locator;
			data.length=sizeof(event_locator);

			stat = XCATALOG_GetPropData (
									cat_handle,
									prog_handle,
									E_XCATALOG_PROP_LOCATOR_EVENT,
									&data);

			XDEBUG_LOW_REPORT_2 ( 0u, "<TAG1> After retriving the locator property (%x%x)", event_locator.event_id[0], event_locator.event_id[1]);

			this->event_locator.event_id[0] = event_locator .event_id[0] = eit_info.event.event_id[0];
			this->event_locator.event_id[1] = event_locator .event_id[1] = eit_info.event.event_id[1];

 			XMW_LOCATOR_EVENT_Copy ( &event_locator, &eit_info.event);

			stat = XCATALOG_SetPropData (
									cat_handle,
									prog_handle,
									E_XCATALOG_PROP_LOCATOR_EVENT,
									&data);

			XDEBUG_LOW_REPORT_3 (0u, "<TAG1> After updating with valid event id (%x%x) stat:%d", event_locator.event_id[0], event_locator.event_id[1], stat );
		}
	}
	else
	{
		XDEBUG_LOW_REPORT_0 (0u, "<TAG1> Recording has valid event information" );
	}
#endif

#ifdef ENABLE_EST_SUPPORT_FOR_XPUSH
    /* EST will be indicated in eit_info.cached.user_content, 1st bit */
    if ((stat==X_OK) && (eit_info.cached.content_flags & 0x2))
    {
        stat = XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_EST_OFFER, XTRUE);
    }
#endif

	if ((stat == X_OK) && ((*pIs_eit_exist) == XTRUE)) {

		TYPE2STR_EAPI_XLOCATOR_EVENT(&(eit_info.event), src_str);
		TYPE2STR_EAPI_XLOCATOR_EVENT(&(this -> event_locator), dest_str);
		XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_EVENT_IsSame. src:%s, dest:%s", src_str, dest_str);

		stat = XMW_LOCATOR_EVENT_IsSame (&(eit_info.event), &(this -> event_locator), &is_same_locator);

		XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_EVENT_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same_locator));
	}

	if ((stat == X_OK) && ((*pIs_eit_exist) == XTRUE)) {
		end_time = TDATE_Add (this -> start_time, this -> duration);
		eit_end_time = TDATE_Add (eit_info.start_time, eit_info.duration);
		XDEBUG_LOW_REPORT_2(0u,"end time : %d eit_end_time : %d ", end_time, eit_end_time);
	}
	/* decide which type of EIT input is relevant */
	if ((stat == X_OK) && ((*pIs_eit_exist) == XTRUE)) {
		if ((is_same_locator == XTRUE)) {
			*pEit_input = E_RECORD_INP_EIT;
			XDEBUG_LOW_REPORT_1(0u,"*pEit_input : %d", *pEit_input);
		} else {
			if (TDATE_Compare (eit_end_time, end_time) <= 0) {
				*pEit_input = E_RECORD_INP_PREV_EIT;
				XDEBUG_LOW_REPORT_1(0u,"*pEit_input : %d", *pEit_input);
			} else {
				*pEit_input = E_RECORD_INP_NEXT_EIT;
				XDEBUG_LOW_REPORT_1(0u,"*pEit_input : %d", *pEit_input);
			}
		}
	}


	/* check if future event. If it is not a future event (early EIT case) and *pIs_eit_exist is XFALSE we
  	   want to ignore EIT, i.e., leave *pIs_eit_exist as XFALSE */
	isFuture = EVENT_IsFuture(cat_handle, prog_handle);

	/* if EIT arrived in the past, but did not arrived yet for "this"*/
	if ((stat == X_OK) && (*pIs_eit_exist == XFALSE) && (this -> is_eit_arrived == XTRUE) && (isFuture == XTRUE)) {
		*pIs_eit_exist = XTRUE;
		*pEit_input = E_RECORD_INP_EIT;
		XDEBUG_LOW_REPORT_1(0u,"EIT arrived in the past, but did not arrived yet for this, *pEit_input : %d", *pEit_input);
	}

	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  }

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordIsUseEIT (_in_ RECORD_PROG *this, _in_ XBOOL is_start, _out_ XBOOL *pIs_eit_input_used)
/*!<
  \Description: Decides whether EIT should be used for deciding body state.
  \Parameters:
		this - the program to change body state.
		is_start - whether referring to start or end of the body state
		pIs_eit_input_used - Should the EIT input be used.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordIsUseEIT")

  	XSTATUS		stat = X_OK;
	XBOOL		is_auto_guard_time = XFALSE; /* whether guard time is automatic or manual */

	*pIs_eit_input_used = XFALSE;

	/* check whether guard time is set to automatic */
	if (stat == X_OK) {
		if (is_start) {
			is_auto_guard_time = this -> is_auto_sgt;
		} else {
			is_auto_guard_time = this -> is_auto_egt;
		}
	}
	/* if the recording is a manual record or g.t. mode is manual then EIT should not be used */
	if ((stat == X_OK) && (this -> is_man_record == XFALSE) && (is_auto_guard_time == XTRUE)) {
		*pIs_eit_input_used = XTRUE;
	}

	XDEBUG_LOW_REPORT_1(0u,"*pIs_eit_input_used : %d", *pIs_eit_input_used);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordHandleEITInfo(_in_ RECORD_PROG *this)
/*!<
  \Description: Handles the information received from the EIT for the event.
  \Parameters:
		this - the program to handle information for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordHandleEITInfo")

	XSTATUS				stat = X_OK;
	PANEL_XCON_STATUS	xcon_state = PANEL_XCON_STATUS_UNDEFINED; /* state of the xconnection for setting the metadata position */
	XBOOL				is_same_event = XFALSE;    /* whether the locators of the EIT and the program are the same */
	XBOOL				is_eit_exist = XFALSE;    /* whether EIT exists for the current connection */
	/* for reducing stack size */
	static PANEL_EVENT_INFO		eit_info; /* information for the current EIT event */

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* check whether EIT exists in the system */
	if (stat == X_OK) {
        stat = RecordGetEITState (this, &is_eit_exist);
	}

	/* obtaing information regarding the current EIT event */
	if ((stat == X_OK) && (is_eit_exist == XTRUE)) {
		stat = PANEL_RecordGetEventInfo (this -> xcon, &eit_info);
	}
	if (stat == X_OK) {
		stat = PANEL_GetXConStatus (this -> xcon, &xcon_state);
	}
	/* store PR6 - CGMS-A bits */
#ifdef XTVSER_PR6_CGMS_A
	if (stat == X_OK) {
		if ((this -> is_cgms_stored == XFALSE) &&
			(is_eit_exist == XTRUE) &&
			(xcon_state == PANEL_XCON_STATUS_ACTIVE) &&
			(eit_info.is_cached_valid == XTRUE))  {
			/*XDEBUG_LOW_REPORT_2(0u,"going to call PANEL_StoreMetaData prog_id=%d; xcon=%d", this->prog_id, this->xcon);*/
			stat = PANEL_StoreMetaData(this -> xcon, E_PSC_BOOKMARK_REACHED_CONTENT_INFO, (XULONG) eit_info.cached.cgmsa_data);
			this -> is_cgms_stored = XTRUE;
		}
	}
#endif
	/* for non-manual recordings - check whether this is the same event */
	if ((stat == X_OK) && (is_eit_exist == XTRUE) && (this -> is_man_record == XFALSE)) {

		TYPE2STR_EAPI_XLOCATOR_EVENT(&(eit_info.event), src_str);
		TYPE2STR_EAPI_XLOCATOR_EVENT(&(this -> event_locator), dest_str);
		XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_EVENT_IsSame. src:%s, dest:%s", src_str, dest_str);

		stat = XMW_LOCATOR_EVENT_IsSame (&(eit_info.event), &(this -> event_locator), &is_same_event);

		XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_EVENT_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same_event));
	}

/* if this feature is enabled, For manual recording events, we store the parental rating from EIT
 * Also, the highest parental rating value is retained on succssive EIT updates, as per the requirement
 * CQ: 479619.
 */
#ifdef XTVSER_FEATURE_TBR_KEEP_MAX_RATING
	if ((stat == X_OK) && (is_eit_exist == XTRUE) && (this -> is_man_record == XTRUE))
	{
		RecordStoreRatingForTBRFromEIT(this, &eit_info);
	}
#endif

	if ((stat == X_OK) && (is_eit_exist == XTRUE) && (is_same_event == XTRUE)) {
		/* store the general information */
        stat = RecordStoreEITInfo (this, &eit_info);

		/* store metadata offset if not stored yet and connection is active*/
		if ((stat == X_OK) &&
			(this -> is_start_offset_stored == XFALSE) &&
			(xcon_state == PANEL_XCON_STATUS_ACTIVE))
		{
				stat = PANEL_StoreMetaData(this -> xcon, E_PSC_BOOKMARK_REACHED_NEW_EVENT, this -> prog_id);
				if (stat == X_OK) {
					this -> is_start_offset_stored = XTRUE;
				}
		} /* connection is active */

		/* store linked information if exists in the record structure because the panel only stores the data for the
		  current event */
		if (stat == X_OK) {
			/* the panel will return an error if there is no linked information for that event */
			/* currently the error is not checked */
			PANEL_RecordGetLinkedInfo (this -> xcon, &(this -> eit_linked_info));
		}
	}
 	if ((stat == X_OK) && (is_eit_exist == XTRUE) && (is_same_event == XFALSE) && (this -> is_man_record == XFALSE) &&
			(TDATE_Compare (TDATE_Add (this -> start_time, this -> duration), eit_info.start_time) <= 0) ) {
		stat = RecordStoreNextEITInfo(this);
	}
	/* if there is content in the linked info structure - add linked event */
	if ((stat == X_OK) && (this -> eit_linked_info.start_time.time != 0)) {
        stat = RecordAddLinkedEit (this);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordStoreEITInfo (_in_ RECORD_PROG *this, _in_ PANEL_EVENT_INFO *eit_info)
/*!<
  \Description: Stores EIT information received for event.
  \Parameters:
 		this - the program to store information for.
		eit_info - the event information from the panel.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordStoreEITInfo")

	XSTATUS			stat = X_OK;
	XSTATUS			catalog_lock_stat = X_ERROR;
	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
 	XDURATION		eit_start_offset = 0; /* start offset of program within the file */

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* get program handle to the catalog */
  	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}

	/* update that EIT arrived */
	if(stat == X_OK) {
		stat = XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_EIT_ARRIVED, XTRUE);
		this -> is_eit_arrived = XTRUE;
		XDEBUG_LOW_REPORT_1(0u,"is_eit_arrived : %d", this -> is_eit_arrived);
	}

	/* update the time and the duration if there was a change */
	if ((stat == X_OK) && (TDATE_Compare (eit_info -> start_time, this -> start_time) != 0)) {
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
			E_XCATALOG_PROP_START_TIME, eit_info -> start_time.time, XTRUE);
	}
	if ((stat == X_OK) && (eit_info -> duration != this -> duration)) {
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION,
			eit_info -> duration, XTRUE);
	}
	/* update event information */
	if ((stat == X_OK) && (eit_info -> is_cached_valid == XTRUE)) {
        stat = XCATALOG_SetCachedData (cat_handle,prog_handle,&(eit_info -> cached));

		/* update info available flag */
    	if (stat == X_OK) {
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, XTRUE, XFALSE);
		}
	}
	if ((stat == X_OK) && (eit_info -> is_extended_valid == XTRUE)) {
        stat = XCATALOG_SetExtendedData (cat_handle,prog_handle,&(eit_info -> extended));
	}
	/* store EIT start offset to current file offset if not already set */
	if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_START_OFFSET, (XULONG *)&eit_start_offset);
	}
	if ((stat == X_OK) && (eit_start_offset == XDURATION_MAX)) {
		stat = PVR_GetFileDuration (cat_handle,prog_handle, &eit_start_offset);
		if (stat == X_OK) {
        	stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_START_OFFSET, eit_start_offset, XTRUE);
		}
	}
	/* reset end offsets because program not yet ended */
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_END_OFFSET, XDURATION_MAX, XTRUE);
	}
	if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RB_END_TIME_EVENT , 0, XTRUE);
	}
	if(stat == X_OK)
	{
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_SCHEDULE_INFO_IS_INVALID, XFALSE, XTRUE);
	}
	if (stat == X_OK)
	{
		/* Set the record replay descriptor from 'record restrictions' field of PANEL_EVENT_INFO to be used by EPGE*/
		stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_REPLAY_DESC, eit_info->record_restrictions, XFALSE);
	}
	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordStoreNextEITInfo (_in_ RECORD_PROG *this)
/*!<
  \Description: Stores information regarding the transition to next EIT for event.
  \Parameters:
 		this - the program to store information for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordStoreNextEITInfo")

	XSTATUS			stat = X_OK;
	XSTATUS			catalog_lock_stat = X_ERROR;
	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XDURATION		eit_end_offset = 0; /* end offset of program within the file */

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* get program handle to the catalog */
  	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}

	/* store EIT end offset to current file offset if not already set */
	if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG *)&eit_end_offset);
	}
	if ((stat == X_OK) && (eit_end_offset == XDURATION_MAX)) {
		stat = PVR_GetFileDuration (cat_handle, prog_handle, &eit_end_offset);
		if (stat == X_OK) {
        	stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_END_OFFSET, eit_end_offset, XTRUE);
		}
	}

	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordGetEITState(_in_ RECORD_PROG *this,
											 _out_  XBOOL *pIs_eit_exist)
/*!<
  \Description: Checks whether eit exists for the connection on which the program is recording.
  \Parameters:
 		this - the program that requires checking for EIT state.
		pIs_eit_exist - whether eit is available or not.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordGetEITState")

	XSTATUS				stat = X_OK;
	PANEL_EVENT_STATUS	panel_eit_status = PANEL_EVENT_UNDEF;

	stat = PANEL_RecordGetEventCurrentStatus (this -> xcon, &panel_eit_status);
	if ((stat == X_OK) && (panel_eit_status == PANEL_EVENT_AVAILABLE)) {
		*pIs_eit_exist = XTRUE;
	} else {
		*pIs_eit_exist = XFALSE;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordAddLinkedEit (_in_ RECORD_PROG *this)
/*!<
  \Description: Books the next linked event, if needed.
  \Parameters:
 		this - the program that has EIT linked event data.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordAddLinkedEit")

	XSTATUS				stat = X_OK;
	XSTATUS				catalog_lock_stat = X_ERROR;
	XSTATUS				handle_stat = X_ERROR;
	XCATHANDLE			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE			prog_handle = XPROGHANDLE_ILLEGAL;
	XPROGRAM_ID			linked_id = XPROGRAM_ID_ILLEGAL; /* ID of linked event that was booked for that event */
	XBOOL				is_to_del = XFALSE; /* whether event is set to be deleted */
	XBOOL				strategy_link;
	static CATALOG_LINKED_INFO catalog_linked_info; /* struct for passing data to the catalog */

	/* for reducing stack size,
	Chananel: in future maybe pass to CATALOG_AddLinkedEvent the static
	this->eit_linked_info */

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* get program handle to the catalog */
  	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}

	/* book linked event only if link startegy is set for the event and event is not deleted */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_LINK, &strategy_link);
	}
	if (stat == X_OK) {
        stat = CATALOG_IsToBeDeletedItem (cat_handle, prog_handle, &is_to_del);
	}
	if ((stat == X_OK) && (strategy_link == XTRUE) && (is_to_del == XFALSE)) {
		/* book linked event only if no linked event has been booked yet */
        stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_LINK_ID, &linked_id);
    	if ((stat == X_OK) && (linked_id == XPROGRAM_ID_ILLEGAL)) {
			catalog_linked_info.event_locator = this -> eit_linked_info.event ;
			catalog_linked_info.start_time = this -> eit_linked_info.start_time ;
			catalog_linked_info.duration = this -> eit_linked_info.duration ;
			catalog_linked_info.is_cached_valid = this -> eit_linked_info.is_cached_valid ;
			catalog_linked_info.cached_data = this -> eit_linked_info.cached;
			catalog_linked_info.is_extended_valid = this -> eit_linked_info.is_extended_valid;
			catalog_linked_info.extended_data = this -> eit_linked_info.extended;
            stat = CATALOG_AddLinkedEvent (cat_handle,prog_handle,&catalog_linked_info);
		}
	}

	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordSendProcessEITMsg(_in_ RECORD_PROG *this)
/*!<
  \Description: Send the record module msg in order to re-process the current EIT if needed.
  \Parameters:
 		this - the program to process EIT data for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordSendProcessEITMsg")

	XSTATUS		stat = X_OK;
	XMSG		msg;

  	msg.RECORD_MSG_TYPE = E_RECORD_MSG_TYPE_PROCESS_EIT_INFO;
	msg.RECORD_MSG_PROGRAM_ID = this -> prog_id;
	stat = RecordSendMessage (&msg);

	return stat;
}

/*----------------------------------------------------------------------------*\
  Recording related functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordCheckSetRBState(_in_ RECORD_PROG *this)
/*!<
  \Description: Set program as RB if needed.
  \Parameters:
 		this - the recording program object to set as RB.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordCheckSetRBState")

	XSTATUS			stat = X_OK;
	XSTATUS			handle_stat = X_ERROR;
	RB_HANDLE		rb_handle = RB_HANDLE_ILLEGAL;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL			temp_is_to_be_stored = XFALSE; /* temp variable for storing the is_to_be_stored flag, before setting the RB flag on. */
	XPVR_RB_HANDLE	pvrRbHandle = XPVR_RB_HANDLE_ILLEGAL;

	/* check whether the xconnection is a RB one */
	if (stat == X_OK) {
        stat = RB_FindByRecordXcon (this -> xcon, &rb_handle);
		if (stat == RB_ERR_NOT_FOUND) {
			stat = X_OK;
			rb_handle = RB_HANDLE_ILLEGAL;
		}
	}

	/* fetch handle to the DB for the program */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}

	/* if the connection is used for RB - then this recording should also be set as a RB */
	if ((stat == X_OK) && (rb_handle != RB_HANDLE_ILLEGAL) && (this -> is_rb == XFALSE)) {
		/* store temporarily the is_to_be_stored fald, because setting the RB flag on may turn off the to_be_stored flag -
		 will not be needed after moving to use boolean properties directly by the PSC */
		temp_is_to_be_stored = this -> is_to_be_stored;
		stat = RB_GetPvrRbHandle(rb_handle, &pvrRbHandle);
		if (stat == X_OK)
			stat = CATALOG_SetIsReviewBuffer (cat_handle,prog_handle,pvrRbHandle,XTRUE);
		if ((stat == X_OK) && (temp_is_to_be_stored == XTRUE)) {
            stat = XCATALOG_StartProcess(cat_handle, prog_handle);
            if (stat == X_OK)
                stat = RB_SetBookedToSaveFromRB (cat_handle, prog_handle) ;
    		if (stat == X_OK)
                stat=XCATALOG_FinishProcess (cat_handle,prog_handle,XTRUE);
		}
		XDEBUG_HIGH_REPORT_2(0u,"after setting program as RB prog_id:%d, stat:%d \n",	this -> prog_id, stat);
	}

	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordSetLED(void)
/*!<
  \Description: Handles setting the correct record led state.
  \Parameters:
 		none.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordSetLED")

	XSTATUS				stat = X_OK;
	XULONG				num_real_record = 0;  /* number of recordings for which led should be shown */
	E_RECORD_INT_STATES internal_rec_state = E_RECORD_INT_ST_NULL;  /* internal FSM state */
	PANEL_XCON_STATUS	panel_xcon_state = PANEL_XCON_STATUS_UNDEFINED; /* the connection state in the panel */
	XLED_REQUEST		led_request;
	int i = 0;

	memset(&led_request, 0, sizeof(led_request));

	if (stat == X_OK) {
		for (i = 0; i < RECORD_MAX_HANDLES_NUM; i++) {
			/* led should be shown only for programs which are to be stored */
			if ((RecordPrograms[i].prog_id != XPROGRAM_ID_ILLEGAL)
					&& (RecordPrograms[i].is_to_be_stored == XTRUE)
					&& (RecordPrograms[i].is_led_on == XTRUE)) {
				/* led should be shown only for events whose state is from SGT to WAIT_STOP */
				if (stat == X_OK) {
					stat = RecordGetFSMState (&(RecordPrograms[i]), &internal_rec_state);
				}
				if (stat == X_OK) {
					switch (internal_rec_state) {
						case E_RECORD_INT_ST_SGT:
#ifdef RECORD_EXTENSIONS
						case E_RECORD_INT_ST_SREX:
#endif
						case E_RECORD_INT_ST_BODY:
#ifdef RECORD_EXTENSIONS
						case E_RECORD_INT_ST_EREX:
#endif
						case E_RECORD_INT_ST_EGT:
						case E_RECORD_INT_ST_WAIT_STOP:
							/* led should be shown only for programs which are currently recording */
							stat = PANEL_GetXConStatus (RecordPrograms[i].xcon, &panel_xcon_state);
							if (stat == X_OK) {
								switch (panel_xcon_state) {
									case PANEL_XCON_STATUS_ACTIVE:
									case PANEL_XCON_STATUS_STOPPING:
										num_real_record++ ;
										break;
									default:
										break;
								} /* switch */
							}
							break;
						default:
							break;
					} /* switch */
				}
			}
		}
	}

	/* if found at least one recording for which led should be shown - set the led on, otherwise, set the led off */
	if (stat == X_OK) {
		if (num_real_record > 0) {
			led_request.mode = E_XLED_OP_MODE_ON;
		} else {
			led_request.mode = E_XLED_OP_MODE_OFF;
		}
		led_request.led_id = XLED_ID_RECORD;

		XDEBUG_EXTBEFORE_3(0u, "XMW_LED_Request. id:%d, mode:%d, speed:%d",
            led_request.led_id, led_request.mode, led_request.request_data.speed);

 		stat = XMW_LED_Request(led_request);

		XDEBUG_EXTAFTER_1(0u, "XMW_LED_Request. status:%d", stat);
	}

	XDEBUG_HIGH_REPORT_2(0u,"finished num_real_record=%d, stat = 0x%x\n", num_real_record, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL RecordIsReasonNonRecordingError (XRECORD_REASON  rec_reason)
/*!<
  \Description: Returns whether a given error reason code is an error which is
 				not a recording failure.
  \Parameters:
 		rec_reason - the error code to check.
  \Returns:
		XTRUE - if this error code is for an error which is not a recording failure.
		XFALSE - otherwise
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordIsReasonNonRecordingError")

    XBOOL	is_non_rec_err = XTRUE;  /* whether the reason is a non-recording error */


	switch (rec_reason) {
        case E_REC_ERR_REASON_RESTARTED :
        case E_REC_ERR_REASON_TIME_PASSED :
        case E_REC_WARN_REASON_CA_NEED_CARD :
        case E_REC_WARN_REASON_CA_NO_ALLOW :
        case E_REC_WARN_REASON_CA_UNKNOWN :
        case E_REC_WARN_REASON_CONFLICT :
        case E_REC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE :
		    case E_XREC_WARN_REASON_CA_NORUN :
        case E_XREC_WARN_REASON_CA_STOPPED :
		case E_XREC_ERR_REASON_DISAPPEARED :


            is_non_rec_err = XTRUE;
			break;

		default:/*for an unknown reason*/
            is_non_rec_err = XFALSE;
			break;
	}
    return is_non_rec_err;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordCheckEndRBEvent(_in_ RECORD_PROG *this, _out_ XBOOL *is_stop_on_time)
/*!<
  \Description: Check whether RB event needs to end now, on scheduled time or continue.
  \Parameters:
 		this - the RB program to check whether it needs to end.
		is_stop_on_time - whether the program needs to end on its scheduled time.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordCheckEndRBEvent")

	XSTATUS			stat = X_OK;
	XBOOL			is_rb_program = XFALSE;  /* whether this program is the RB program */
	RB_HANDLE		rb_handle = RB_HANDLE_ILLEGAL;   /* handle for current RB */
	E_RECORD_INPUT	eit_input = E_RECORD_INP_NULL;       /* the input describing to the EIT current state */
	XBOOL			is_eit_exist = XFALSE;  /* whether the EIT exists for the event */
	XBOOL			is_this_not_curr_eit = XFALSE; /* whether this is not the current EIT */

	*is_stop_on_time = XFALSE;

	/* check whether this program is the RB program */
	if (stat == X_OK) {
		stat = RB_FindByProgram (this -> prog_id, &rb_handle);
	}

	if (stat == X_OK) {
		is_rb_program = XTRUE;
	} else {
		/* TODO Check */
		stat = X_OK;
	}

	if (stat == X_OK) {
        stat = RecordProcessCurrentEIT (this, &is_eit_exist, &eit_input) ;
    }

    is_this_not_curr_eit = ((is_eit_exist == XFALSE) || (eit_input != E_RECORD_INP_EIT)) ? XTRUE : XFALSE;

    if ((stat == X_OK) && (is_rb_program == XFALSE) && (is_this_not_curr_eit == XTRUE)) {
	/* rb events which are not the current EIT programs or rb programs ids should exit based on scheduled times */
		*is_stop_on_time = XTRUE;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordGetNextTimerInput(_in_ RECORD_PROG *this, _out_ XTIME *timer_time, _out_ E_RECORD_INPUT *timer_input)
/*!<
  \Description: Calculate the time and the input for the timer to the next state.
  \Parameters:
 		this - the program to calculate time and input for.
		timer_time - the time when the timer should be turned on.
		timer_input - the input to give to the timer.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordGetNextTimerInput")

	XSTATUS				stat = X_OK;
	XTIME				temp_time = XTIME_NULL;
	E_RECORD_INT_STATES internal_rec_state = E_RECORD_INT_ST_NULL;  /* internal FSM state */

	/* obtain internal FSM state */
	if (stat == X_OK) {
        stat = RecordGetFSMState (this, &internal_rec_state);
	}

   if (stat == X_OK) {
		switch (internal_rec_state) {
			case  E_RECORD_INT_ST_PRE_TUNE:
   				temp_time = TDATE_Add ((this -> start_time), (-1) * (this -> start_guard_time));
#ifdef RECORD_EXTENSIONS
				temp_time = TDATE_Add (temp_time, (-1) * (this -> start_rex));
#endif
				*timer_input = E_RECORD_INP_SGT_ARRIVED;
				break;
			case  E_RECORD_INT_ST_SGT:
#ifdef RECORD_EXTENSIONS
				/* calculate REX start time */
				temp_time = TDATE_Add ((this -> start_time), (-1) * (this -> start_rex));
				*timer_input = E_RECORD_INP_SREX_ARRIVED;
#else
				/* set timer to event start time */
				temp_time = this -> start_time;
				*timer_input = E_RECORD_INP_START_TIME_ARRIVED;
#endif
				break;
#ifdef RECORD_EXTENSIONS
			case  E_RECORD_INT_ST_SREX:
				/* set timer to event start time */
				temp_time = this -> start_time;
				*timer_input = E_RECORD_INP_START_TIME_ARRIVED;
				break;
#endif
			case  E_RECORD_INT_ST_BODY:
				/* set timer to end of program scheudled time */
				temp_time = TDATE_Add (this -> start_time, this -> duration);
				*timer_input = E_RECORD_INP_END_TIME_ARRIVED;
				break;
#ifdef RECORD_EXTENSIONS
			case  E_RECORD_INT_ST_EREX:
				/* set timer to event scheduled end time */
				temp_time = TDATE_Add (this -> start_time, this -> duration);
				temp_time = TDATE_Add (temp_time, this -> end_rex);
				*timer_input = E_RECORD_INP_EREX_ARRIVED;
				break;
#endif
			case  E_RECORD_INT_ST_EGT:
				/* set timer for end of end G.T. */
				temp_time = TDATE_Add (this -> start_time, this -> duration);
#ifdef RECORD_EXTENSIONS
				temp_time = TDATE_Add (temp_time, this -> end_rex);
#endif
				temp_time = TDATE_Add (temp_time, this -> end_guard_time);
				*timer_input = E_RECORD_INP_EGT_ARRIVED;
				break;
			case  E_RECORD_INT_ST_WAIT_STOP:
			case  E_RECORD_INT_ST_WAIT_RELEASE:
			case  E_RECORD_INT_ST_NULL:
				/* return null time */
				break;
			default:
				XDEBUG_ASSERT_ZERO ("unknown internal state\n");
				break;
		} /* switch */

		*timer_time = temp_time;
   }

	return stat;
}
#if 0
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordChangeDiskLimit(_in_ RECORD_PROG *this, _in_  XBOOL is_add,
									 		_in_  XULONG max_bitrate, _in_   XULONG ave_bitrate)
/*!<
  \Description: Updates disk size limit according to program.
  \Parameters:
 		this - the program to update disk size limit for.
		is_add - whether to add to the disk limit or to subtract from it.

		max_bitrate - maximum bitrate estimated for the program (relevant only if "is_add" is XTRUE).
		ave_bitrate - average bitrate estimated for the program (relevant only if "is_add" is XTRUE).
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordChangeDiskLimit")

	XSTATUS		stat = X_OK;
	XDURATION	disk_limit_duration = 0; /* the disk limit per program in milli seconds */
	XULONG		disk_limit_size = 0; /* the disk limit for the specified program in KB */

	if (stat == X_OK) {
		if (is_add == XTRUE) {
			/* calculate the disk limit in KB */
            stat = XSETUP_GetDiskSizeLimit (&disk_limit_duration);
			if (stat == X_OK) {
                stat = XUTIL_DISK_ComputeApproxSizeByBitrate (disk_limit_duration,max_bitrate,
														ave_bitrate, &disk_limit_size);
			}
			/* store limit size*/
			if (stat == X_OK) {
				this -> disk_limit = disk_limit_size;
			}
		} else {
			/* get the limit that was added */
			disk_limit_size = -(this -> disk_limit);
		}
	}

	/* change the disk limit used for monitoring */
	if (stat == X_OK)
        stat = DISKMON_AddToSizeLimit (disk_limit_size);

    XDEBUG_LOW_REPORT_2(0u,"added to disk limit - %d, stat = %d\n", disk_limit_size, stat);

	return stat;
}
#endif
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordAllocateTuner(_in_ RECORD_PROG *this)
/*!<
  \Description: Allocates a tuner for a recording.
  \Parameters:
 		this - the program to allocate a tuner for.
  \Returns:
		XSTATUS_OK - upon success
		XSTATUS_TUNER_CONFLICT - if a no tuner can be allocated for the program
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordAllocateTuner")

	XSTATUS				stat = X_OK;
	XCONNID				rb_stop_rec_con = E_XCONNID_UNDEF; /* the connection id which the RB is currently in stop process on */
	XCONNID				rb_conn_id = E_XCONNID_UNDEF; /* the connection id of the review buffer */
	XCONNID				prev_conn_id = E_XCONNID_UNDEF; /* the previous connection id */
	PSC_RCM_JOB_HANDLE	job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
	RB_HANDLE			rbHandle = RB_HANDLE_ILLEGAL;
	XPVR_RB_HANDLE		pvrRbHandle = XPVR_RB_HANDLE_ILLEGAL;
	XBOOL				is_wait = XFALSE;
	XBOOL				isInStopRB_Process = XFALSE;
	XULONG				prev_tuner = TUNER_ID_INVALID;
		XULONG				rb_tuner = TUNER_ID_INVALID;
		RB_HANDLE		internal_rb_handle;
		PSC_RCM_JOB_HANDLE psc_rcm_job_handle;
    XBOOL               is_rb_stopped = XFALSE;


	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	prev_conn_id = this -> conn_id;
	prev_tuner = this -> tuner;


    XDEBUG_LOW_REPORT_3(0u, "prog_id:%d is_rb:%d is_to_be_stored:%d", this->prog_id, this->is_rb, this ->is_to_be_stored );

    /*
     * User watching service 's1'and it has valid review buffer info. Now user is doing
     * channel change for 's1' and thus RB_Stop is called.
     *
     * Before RB stop called, New EIT came for the service 's1' and those information has been added into catalog
     * and E_INTERNAL_REC_TO_RECORD flag set as true and also review buffer flag set as TRUE.
     *
     * During this case, RB stop called and which released tuner from RCM resource.
     * Meanwhile, scheduler checked the newly added event and started recording(for new EIT event). When RecordStart called,
     * it is checking whether this event is RB or not. in this case, it is RB.
     * Because of is_rb flag set as XTRUE, it is assuming that, all resources are available and trying to access
     * resource tuner from RCM and it is crashed because tuner resource is already release during RB stop call.
     *
     * In this scenario, We are checking, is RB stoped or not. if RB stoped, then resetting is_rb flag as FALSE
     * as this is already stoped by user
     */
#ifdef ALIGN_WITH_OVP
    if((this -> is_rb == XTRUE) && (this ->is_to_be_stored == XFALSE))
    {
        stat = RB_GetPvrRbHandleByRbId (this -> rb_id, &pvrRbHandle);
        if (stat == X_OK)
            stat = RB_GetHandleByPvrRbHandle (pvrRbHandle, &rbHandle);

        if (stat == X_OK)
            is_rb_stopped = RB_IsStopped(rbHandle);

        if(is_rb_stopped == XTRUE){
            this ->is_rb = XFALSE;
            stat = X_ERROR;
        }
    }
#endif
	if (this -> is_rb == XTRUE)
    {
		if (stat == X_OK)
			stat = RB_GetPvrRbHandleByRbId (this -> rb_id, &pvrRbHandle);

		if (stat == X_OK)
			stat = PSC_RCM_FindRbXconnId (pvrRbHandle, &rb_conn_id);

		if (stat == X_OK) {
					stat = RB_GetHandleByPvrRbHandle (pvrRbHandle, &internal_rb_handle);
				}
				if (stat == X_OK) {
					stat = RB_GetPscRcmJob (internal_rb_handle, &psc_rcm_job_handle);
				}
				if (stat == X_OK){
					stat = PSC_RCM_GetTunerId(psc_rcm_job_handle,&rb_tuner);
				}
	}
	if (this -> is_to_be_stored == XTRUE) {
		if (stat == X_OK) {
			stat = PSC_RCM_FindRecordJobByProgId (this -> prog_id, &job_handle);
		}
		if ((stat == X_OK) && (job_handle != PSC_RCM_JOB_HANDLE_ILLEGAL)) {
			stat = PSC_RCM_AssignTuner(job_handle, &this -> conn_id, &is_wait);

			if(stat == X_OK)
							stat = PSC_RCM_GetTunerId(job_handle,&this -> tuner);

			if (stat == PSC_RCM_ERR_RELEASING) {
				if (prev_conn_id == 0)  { /* treat as a tuner conflict */
					stat = XSTATUS_TUNER_CONFLICT;
				}
				else {  /* restore state to pre-request state */
					this-> conn_id = prev_conn_id;
					this->tuner = prev_tuner;

					stat = X_OK;
				}
			}
		}

		if (stat == PSC_RCM_ERR_NO_DISK) {
			stat = RECORD_ERR_OUT_OF_DISK;
		}
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
		if ((stat == RECORD_ERR_OUT_OF_DISK) && (this -> is_rb == XTRUE))
#else
		if (((stat == XSTATUS_TUNER_CONFLICT) || (stat == RECORD_ERR_OUT_OF_DISK)) && (this -> is_rb == XTRUE))
#endif
		{
			/* tuner conflict on rb events should happen only on disk full situation*/
			if (stat == XSTATUS_TUNER_CONFLICT)
			{
				XDEBUG_ERROR_0(0u,"this -> is_rb == XTRUE) && (stat == XSTATUS_TUNER_CONFLICT)\n");
			}
			/* for RB programs allow to continue on same conn id even is assign failed, assume tuner will be assigned later */
			stat = X_OK;
			this -> conn_id = rb_conn_id;
			this -> tuner = rb_tuner;
			/*in case of disk full, toggle off event*/

			if(stat == RECORD_ERR_OUT_OF_DISK)
			{
				RecordRBToggleOff(this);
			}
		}
	}
	else
	{
		/* for RB programs */
		this -> conn_id = rb_conn_id;
		this -> tuner = rb_tuner;
	}

	/* assert to ensure system doesn't get out of synch */
	//XDEBUG_ASSERT ((this -> is_rb == XFALSE) || (rb_conn_id == this -> conn_id));
	//XDEBUG_ASSERT ((prev_conn_id == 0) || (prev_conn_id == this -> conn_id));

	if (stat == X_OK)
	{
		stat = RB_GetHandleByPvrRbHandle (pvrRbHandle, &rbHandle);
		if (stat == X_OK)
		    isInStopRB_Process = RB_IsStopping(rbHandle,&rb_stop_rec_con);
		stat=X_OK;
	}

	if (stat == X_OK && (isInStopRB_Process == XTRUE) && (this -> conn_id == rb_stop_rec_con)) {	//Msky3659
		if (this -> is_to_be_stored == XTRUE) {
			stat = PSC_RCM_ReleaseTuner(job_handle);
			stat = XSTATUS_IN_USE;
		} else {
			XDEBUG_LOW_REPORT_0(0u,"WARNING: TRYING TO RELEASE AN UNASSIGNED TUNER !!!!");
		}
	}

	XDEBUG_HIGH_REPORT_2(0u,"Allocated conn_id %d For Recording prog:%d \n",this -> conn_id, this -> prog_id);

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordReleaseTuner(_in_ RECORD_PROG *this)
/*!<
  \Description: Releases a tuner allocated for the program.
  \Parameters:
 		this - the program to release the tuner for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordReleaseTuner")

	XSTATUS				stat = X_OK;
	PSC_RCM_JOB_HANDLE	job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;

	XDEBUG_LOW_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	//gmorgens- what to do about this code? i need to find prog id of the prog share the same tuner
	/* release tuner if this program had occupied tuner */
	if (stat == X_OK) {
        stat = PSC_RCM_FindRecordJobByProgId(this -> prog_id, &job_handle);
		if (stat == X_OK) {
			stat = PSC_RCM_ReleaseTuner(job_handle);
		}
	}

	XDEBUG_HIGH_REPORT_2(0u,"Release Conn_id prog_id=%d, prog_conn_id=%d", this -> prog_id, this -> conn_id);

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordSendNotify(_in_ RECORD_PROG *this, _in_ E_PSC_EVENT psc_event)
/*!<
  \Description: send record module notifications to the PSC.
  \Parameters:
 		this - the recording program to which the message relates.
 		psc_event - the relevant event.
  \Returns:
\*----------------------------------------------------------------------------*/
    {
    XDEBUG_DEFINE_FUNC("RecordSendNotify")

    XSTATUS         stat = X_OK;
    PSC_EVENT_DATA  event_data; /* data related to the notification */
    RECORD_STATE    record_ext_state = E_RECORD_STATE_UNDEF; /* recording external state */
    XBOOL           is_another_on_xcon = XFALSE; /* whether there is another recording on the same xconnection */


    switch(psc_event) {

        case E_PSC_EVENT_RECORD_STARTED:
        case E_PSC_EVENT_RECORD_STOPPING:
        case E_PSC_EVENT_RECORD_ENDED:
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
        case E_PSC_EVENT_SAVED_FROM_RB:
#endif
            if (stat == X_OK) {
            stat = RecordIsExistAnotherXcon (this, XFALSE, &is_another_on_xcon);
            }
            if (stat == X_OK) {
                event_data.play_record_data.xcon = this -> xcon;
                event_data.play_record_data.prog_id = this -> prog_id;
                event_data.play_record_data.is_another_on_xcon = is_another_on_xcon;
                event_data.play_record_data.reason = this -> last_xcon_reason;
                XDEBUG_LOW_REPORT_3(0u, "xcon:%d prog:%d is_another_xcon:%d", this->xcon, this->prog_id, is_another_on_xcon );
            }
            break;

        case E_PSC_EVENT_RECORD_STATE_CHANGED:
            if (stat == X_OK) {
                stat = RecordGetExternalState (this, &record_ext_state);
            }
            if (stat == X_OK) {
                event_data.record_state_data.record_state = record_ext_state;
                event_data.record_state_data.prog_id = this -> prog_id;
            }
            break;

        default:
            break;
    } /* switch */

    XDEBUG_LOW_REPORT_2(0u,"prog_id:%d status:%d", this->prog_id, stat);
    stat = XTV_Notify (psc_event, &event_data);

    return stat;
    }

/*----------------------------------------------------------------------------*\
  General functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RecordSendMessage(_in_  XMSG *pMsg)
/*!<
  \Description: Sends an internal message to the record module.
  \Parameters:
		pMsg - the message to be sent.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordSendMessage")

	XSTATUS		stat = X_OK;

	/* add general fields used for all the messages of the record module */
	pMsg -> XCLASS = PSC_MSG_CLASS;

	/* send the message */
	if (stat == X_OK) {
		stat = XTV_SendMessage (pMsg);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RecordGetCatalogHandle(_out_ XCATHANDLE *pCat_handle)
/*!<
  \Description: Allocates a catalog handle to be used by the record module functions.
  \Parameters:
		pCat_handle - the catalog handle.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordGetCatalogHandle")

	XSTATUS		stat = X_OK;

	if (stat == X_OK) {
        stat = PVR_GetCatalogHandle (pCat_handle);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RecordLock(void)
/*!<
  \Description: Locks the record module internal data, using the catalog lock, to avoid dead-locks
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordLock")

	XSTATUS			stat = X_OK;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;

	/* obtain a catalog handle */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
	}
	/* do the actual lock */
	if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
	}
	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"RecordLock");
	}
	XDEBUG_ASSERT (stat == X_OK);

	return stat;
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RecordUnlock(void)
/*!<
  \Description: Unlocks the record module internal data, using the catalog lock, to avoid dead-locks
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordUnlock")

	XSTATUS			stat = X_OK;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;

	/* obtain a catalog handle */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
	}
	/* do the actual unlock */
	if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
	}

	if (stat != X_OK) {
		PSC_SetFatalErrorInfo (stat, (XUCHAR *)"RecordUnlock");
	}
	XDEBUG_ASSERT (stat == X_OK);

	return stat;
}

/*----------------------------------------------------------------------------*\
  FSM management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordHandleFSMInput(_in_ RECORD_PROG * this,
									 _in_ E_RECORD_INPUT fsm_input, _in_ XBOOL is_async)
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
{
	XDEBUG_DEFINE_FUNC("RecordHandleFSMInput")

	XSTATUS			stat = X_OK;
	XMSG			msg;     /* message to be sent in case of asynchronous handling */

	if (is_async == XTRUE) {
		/* send message to handle state transitions */
  		msg.RECORD_MSG_TYPE = E_RECORD_MSG_TYPE_FSM;
		msg.RECORD_MSG_PROGRAM_ID = this -> prog_id;
		msg.RECORD_MSG_FSM_INPUT = fsm_input;
		stat = RecordSendMessage (&msg);
	} else {
		/* process the input by the FSM immediately */
		if (this -> prog_id != XPROGRAM_ID_ILLEGAL) {
			stat = FSM_Input (this -> fsm, (XUSHORT)fsm_input);
		}
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordGetFSMState(_in_ RECORD_PROG * this,
									 _out_ E_RECORD_INT_STATES *pInternal_rec_state)
/*!<
  \Description: Returns internal state of recording program.
  \Parameters:
		this - the program to query its state.
		pInternal_rec_state - the current internal state of the program.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordGetFSMState")

	XSTATUS			stat = X_OK;
	XUSHORT			short_state = 0; /* the internal state of the program as stored by the FSM module */

	/* get state from the FSM */
	if (stat == X_OK) {
		stat = FSM_GetState (this -> fsm, &short_state);
	}
	/* convert to enum variable size */
	if (stat == X_OK) {
		*pInternal_rec_state = (E_RECORD_INT_STATES) short_state;
	}

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordSetFSMTimer(_in_ RECORD_PROG *this,
									_in_ XTIME alarm_time, _in_ E_RECORD_INPUT alarm_input)
/*!<
  \Description: Turns on the FSM timer for the given input.
  \Parameters:
		this - the program to set the timer for.
		alarm_time - the time to set the alarm for.
		alarm_input - the input to send to the FSM when the alarm expires.
  \Returns:
\*----------------------------------------------------------------------------*/
/* WARNING: if the time is past the alarm_time this function will change the state of the FSM, so no actions which
 			are state dependant may be done by the calling function after this function has been called. */
{
	XDEBUG_DEFINE_FUNC("RecordSetFSMTimer")

  	XSTATUS		stat = X_OK;
	XTIME		current_time = XTIME_NULL;

	if (stat == X_OK) {
        stat = RecordClearFSMTimer(this);
	}
	if (stat == X_OK) {
		stat = TDATE_GetCurrent(&current_time);
	}
	if (stat == X_OK) {
		/* if past alarm time - process input synchronously */
		if (TDATE_Compare (alarm_time, current_time) <= 0) {
			stat = RecordHandleFSMInput (this, alarm_input, XFALSE);
		} else {
			if (stat == X_OK) {
				/* set timer to the given time and set timer data to the given input */
				this -> timer_next_input = alarm_input;
				this -> fsm_timer.time = alarm_time;
				stat = ALARM_SetABS (&(this -> fsm_timer));
			}
		}
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordClearFSMTimer(_in_ RECORD_PROG *this)
/*!<
  \Description: Turns off the FSM timer.
  \Parameters:
		this - the program to clear the timer for.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordClearFSMTimer")

  	XSTATUS		stat = X_OK;

	if (stat == X_OK) {
		ALARM_ClearABS (&(this -> fsm_timer));
		this -> timer_next_input = E_RECORD_INP_NULL;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordHandleFSMTimer (_in_out_ ALARM_ABS *pAlarm)
/*!<
  \Description: Callback function executed when the timer expires.
  \Parameters:
		alarm - the timer that expired.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	/* lock is not done in this function because it is called within the timer context */
	XDEBUG_DEFINE_FUNC("RecordHandleFSMTimer")

	XSTATUS			stat = X_OK;
	RECORD_PROG		*this = XNULL; /* the recording object of that timer */

	/* get the recording object */
	this = (RECORD_PROG *) (pAlarm -> userdata);

	/* process the input associated with the timer */
	if (stat == X_OK) {
		stat = RecordHandleFSMInput (this, this -> timer_next_input, XTRUE);
	}

	return stat;
}

#ifdef XTVSER_FEATURE_TBR_KEEP_MAX_RATING
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordStoreRatingForTBRFromEIT (_in_ RECORD_PROG *this, _in_ PANEL_EVENT_INFO *eit_info)
/*!<
  \Description: Stores EIT information received for a TBR event. The rating value received is compared with
  				the already stored value for that TBR in the catalog. The higher of the two values is stored
  				back in the catalog.
  \Parameters: this - the program to store information for.
			eit_info - the event information from the panel.

  \Returns: 	X_OK upon success, other XSTATUS values on error
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordStoreRatingForTBRFromEIT")
	XSTATUS			stat = X_OK;
	XSTATUS			catalog_lock_stat = X_ERROR;
	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL is_rating_initialized = XFALSE;
	XUSHORT stored_rating ;
	XBOOL rating_update_required = XTRUE; /* by default this is true */
	XUSHORT temp_short = 0;


	XDEBUG_HIGH_REPORT_1(0u,"Entering for prog_id : %d", this -> prog_id);

	/* get program handle to the catalog */
  	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
	if (stat == X_OK) {
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
  	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}

	if ((stat == X_OK) && (eit_info -> is_cached_valid == XTRUE))
	{
		/* check if any value of rating is already stored */
		if(stat == X_OK)
			stat= XCATALOG_IsPropInitialized(cat_handle, prog_handle, E_XCATALOG_PROP_RATING,  &is_rating_initialized);

		if(( stat == X_OK) && (is_rating_initialized == XTRUE))
		{
			/* we have already stored rating value for this TBR - compare it with the new value */
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RATING, (XULONG *) &stored_rating);

			if ((stat == X_OK) && (stored_rating >= eit_info->cached.rating))
				rating_update_required = XFALSE;
				/* the stored rating is greater than or equal to the value we have already stored, so no need to update  */
		}

		if ((stat == X_OK) && (rating_update_required == XTRUE))
		{
			temp_short = eit_info->cached.rating;
			stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RATING, temp_short, XTRUE);
		}
		XDEBUG_HIGH_REPORT_5(0u,"at the end of rating logic: stat =%d is_rating_initialized=%d stored_rating = %d rating_update_required=%d latest rating from EIT=%d", stat, is_rating_initialized, stored_rating, rating_update_required, eit_info->cached.rating);
	}


	/* free program handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	return stat;

}
#endif


#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u)	/* if some debug code needs to be generated */
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordGetStateStr(_in_ RECORD_STATE  rec_state, _out_ char *state_str)
/*!<
  \Description: Converts a recording state to a string (for debug purposes).
  \Parameters:
 		rec_state - recording state.
		state_str - string describing that state
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordGetStateStr")

	XSTATUS stat = X_OK;

	switch (rec_state) {
		case E_RECORD_STATE_UNDEF:
			strncpy (state_str, "E_RECORD_STATE_UNDEF", MAX_STATE_STRING_LEN);
			break;
		case E_RECORD_STATE_PRE_TUNE:
			strncpy (state_str, "E_RECORD_STATE_PRE_TUNE", MAX_STATE_STRING_LEN);
			break;
		case E_RECORD_STATE_SGT:
			strncpy (state_str, "E_RECORD_STATE_SGT", MAX_STATE_STRING_LEN);
			break;
#ifdef RECORD_EXTENSIONS
		case E_RECORD_STATE_SREX:
			strncpy (state_str, "E_RECORD_STATE_SREX", MAX_STATE_STRING_LEN);
			break;
#endif
		case E_RECORD_STATE_BODY:
			strncpy (state_str, "E_RECORD_STATE_BODY", MAX_STATE_STRING_LEN);
			break;
#ifdef RECORD_EXTENSIONS
		case E_RECORD_STATE_EREX:
			strncpy (state_str, "E_RECORD_STATE_EREX", MAX_STATE_STRING_LEN);
			break;
#endif
		case E_RECORD_STATE_EGT:
			strncpy (state_str, "E_RECORD_STATE_EGT", MAX_STATE_STRING_LEN);
			break;
		case E_RECORD_STATE_STOPPING:
			strncpy (state_str, "E_RECORD_STATE_STOPPING", MAX_STATE_STRING_LEN);
			break;
		case E_RECORD_STATE_STOPPED:
			strncpy (state_str, "E_RECORD_STATE_STOPPED", MAX_STATE_STRING_LEN);
			break;
		case E_RECORD_STATE_LAST:
			strncpy (state_str, "E_RECORD_STATE_LAST", MAX_STATE_STRING_LEN);
			break;
		default:
			strncpy (state_str, "", MAX_STATE_STRING_LEN);
			break;
	}

	return stat;
}

#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordGetExternalState(_in_ RECORD_PROG * this, _out_ RECORD_STATE  *pRecord_state)
/*!<
  \Description: Returns external state of recording program.

  \Parameters:
		this - the program to query its state.
		pRecord_state - the current external state of the program.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordGetExternalState")

	XSTATUS				stat = X_OK;
	E_RECORD_INT_STATES internal_state;  /* the internal state of the program as stored by the FSM module */



	/* get state from the FSM */
	if (stat == X_OK) {
		stat = RecordGetFSMState (this, &internal_state);
	}

	if (stat == X_OK) {

		switch (internal_state) {

			case E_RECORD_INT_ST_NULL:
				/* event can be in null state either because it's
				just about to start or because it has just ended */
				if (this -> has_been_stopped == XTRUE) {
					*pRecord_state = E_RECORD_STATE_STOPPED;
				} else {
					*pRecord_state = E_RECORD_STATE_PRE_TUNE;
				}
				break;

			case E_RECORD_INT_ST_PRE_TUNE:
				*pRecord_state = E_RECORD_STATE_PRE_TUNE;
				break;

			case E_RECORD_INT_ST_SGT:
				*pRecord_state = E_RECORD_STATE_SGT;
				break;
	#ifdef RECORD_EXTENSIONS

			case E_RECORD_INT_ST_SREX:
				*pRecord_state = E_RECORD_STATE_SREX;
				break;
	#endif

			case E_RECORD_INT_ST_BODY:
				*pRecord_state = E_RECORD_STATE_BODY;
				break;
	#ifdef RECORD_EXTENSIONS

			case E_RECORD_INT_ST_EREX:
				*pRecord_state = E_RECORD_STATE_EREX;
				break;
	#endif

			case E_RECORD_INT_ST_EGT:
				*pRecord_state = E_RECORD_STATE_EGT;
				break;
#ifdef XTVSER_FEATURE_BDL
			case E_RECORD_INT_ST_WAIT_STOP_BDL_CES:
#endif
			case E_RECORD_INT_ST_WAIT_STOP:
			case E_RECORD_INT_ST_WAIT_RELEASE:
				*pRecord_state = E_RECORD_STATE_STOPPING;
				break;

			default:
				XDEBUG_ASSERT_ZERO ("unknown internal state\n");
				break;
		} /* switch */
	}

	return stat;
}

/*----------------------------------------------------------------------------*\
  Record objects management functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordAllocateNew(_in_ XPROGRAM_ID prog_id,
									_out_ RECORD_PROG **ppNew_record_prog, _out_ XBOOL *pIs_new)
/*!<
  \Description: Allocates new entry for program and sets initial values. If the program is already recording - returns
				the old program.
  \Parameters:
		prog_id - the program to allocate entry for.
		ppNew_record_prog - the new recording object.
		pIs_new - whether this is a new object or the program is already recording
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordAllocateNew")

  	XSTATUS		stat = X_OK;
	int			new_index = -1;  /* pvr_index of the new object */
	int			old_index = -1;  /* pvr_index of the old object if found */
	int			i = 0;

	/* search for a new place in the objects array or for the existing object */
	for (i = 0; i < RECORD_MAX_HANDLES_NUM; i++) {
		if (RecordPrograms[i].prog_id == XPROGRAM_ID_ILLEGAL) {
			new_index = i;
		} else if (RecordPrograms[i].prog_id == prog_id) {
					old_index = i;
					break;
		}
	}

	if (old_index == -1) {
		if (new_index == -1) {
			/* if not free entry was found - return error */
			stat = X_ERROR;
		} else {
			/* allocate new entry */
			RecordPrograms[new_index].prog_id = prog_id;
			*pIs_new = XTRUE;
		}
	} else {
		/* if old entry was found - return it */
		*pIs_new = XFALSE;
		new_index = old_index;
	}

	if ((stat == X_OK) && ((*pIs_new) == XTRUE))
	{
        stat = RecordInitializeEntry (&(RecordPrograms[new_index]));

		if (stat != X_OK)
		{
            RecordFree (&(RecordPrograms[new_index]));
		}
	}

	/* set return value */
	if (stat == X_OK) {
		*ppNew_record_prog = &(RecordPrograms[new_index]);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordInitializeEntry(_in_  RECORD_PROG *this)
/*!<
  \Description: Sets initial values for a new entry.
  \Parameters:
		this - the new entry to initialize.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordInitializeEntry")

  	XSTATUS			stat = X_OK;
	XSTATUS			catalog_lock_stat = X_ERROR;
  	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL			is_split_prog = XFALSE; /* whether the program is a program that was restarted because of split */
	XBOOL			is_temp_srb = XFALSE; /* whether the program is a temp SFRB program, in this case, don't set it as "to be stored" */
	XBOOL			is_temp = XFALSE;	/* whether event is temporary, in this case, don't set it as "to be stored" */
	XRECORD_REASON		reason = E_REC_ERR_REASON_OKAY; /*reason of start record failure/success*/

	this->drive_handle=XPVR_DRIVE_HANDLE_ILLEGAL;

	/* obtain catalog and program handles for the recording program */
  	if (stat == X_OK)
	{
        stat = RecordGetCatalogHandle (&cat_handle);
  	}
	if (stat == X_OK)
	{
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}
  	if (stat == X_OK)
	{
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
  	}

	/* get program locator */
	if (stat == X_OK)
	{
        stat = CATALOG_GetEventRef (cat_handle, prog_handle, &(this ->event_locator));

		XDEBUG_LOW_REPORT_3 (\
						0u, \
						"<TAG1> prog_handle:%d event_id[0]:%d event_id[1]:%d", \
						prog_handle,\
						this->event_locator.event_id[0],\
						this->event_locator.event_id[1] );
	}

	if (stat == X_OK) {
		/* set default connection */
		this -> xcon = XCONNECTION_INVALID;
		/* get start time from the catalog */
		this -> start_time.milli = 0;
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,  E_XCATALOG_PROP_START_TIME, &(this -> start_time.time));
	}
	/* get duration from the catalog */
	if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION, (XULONG *) &(this -> duration));
	}
	/* get RB and save values */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP_SRB, &is_temp_srb);
	}
	if (stat == X_OK) {
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_TEMP, &is_temp);
	}
    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
	if (stat == X_OK)
    {
        this -> is_rb = CATALOG_IsReviewBuffer (cat_handle, prog_handle);

        XDEBUG_LOW_REPORT_1 (0u, "is_rb:%d", this->is_rb );

        this -> is_man_record = CATALOG_IsManualRecordItem (cat_handle, prog_handle);
		if (this -> is_rb == XTRUE) {
			/* event is to be stored only if it is SFRB and temp SRB is false and temp is false */
			if (is_temp_srb == XFALSE && is_temp == XFALSE) {
            	stat = CATALOG_IsSaveRequestFromRB (cat_handle,prog_handle,
													&(this -> is_to_be_stored));
			} else {
				this -> is_to_be_stored = XFALSE;
			}
			if (stat == X_OK)
				stat = RB_GetPropHandleID (cat_handle,prog_handle,
										   	&(this -> rb_id));
		} else {
			this -> is_to_be_stored = XTRUE;
		}
	}

	/* get guard time values for the program */
	if (stat == X_OK) {
        stat = CATALOG_GetProgStartGuardTime(cat_handle,prog_handle,
												&(this -> start_guard_time));
	}
	if (stat == X_OK) {
        stat = CATALOG_GetProgStopGuardTime(cat_handle,prog_handle,
												&(this -> end_guard_time));
	}

#ifdef RECORD_EXTENSIONS
	/* get REX values for the program */
	if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENSION, (XULONG *) &(this -> start_rex));
	}
	if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_END_TIME_EXTENSION, (XULONG *) &(this -> end_rex));
	}
#endif

    if (stat == X_OK) {
		stat = RB_isProgramSplit (cat_handle, prog_handle, &is_split_prog);
	}
    /* is this the first time the event is being recorded. if event is resumed - don't store metadata offset again */
    if ((stat == X_OK) && (EVENT_IsRecorded (cat_handle, prog_handle)) && (is_split_prog == XFALSE)) {
    	this -> is_start_offset_stored = XTRUE;
    } else {
    	this -> is_start_offset_stored = XFALSE;
	}

	if(stat == X_OK) {
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_EIT_ARRIVED,
																					&(this -> is_eit_arrived));
	}

	/* get whether auto GT mode on for event*/
	if(stat == X_OK) {
		stat = CATALOG_GetProgStartAutoGuardTime (cat_handle, prog_handle, &(this -> is_auto_sgt));
	}

	if(stat == X_OK) {
		stat = CATALOG_GetProgEndAutoGuardTime (cat_handle, prog_handle, &(this -> is_auto_egt));
	}

	/* get whether record effect the led */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_RECORD_LED_ON,
																				(XBOOL *) &(this -> is_led_on));
	}

	if(stat == X_OK){
		stat = 	XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_REASON, (XULONG *)&reason);
	}
	if(reason == E_XREC_ERR_REASON_PFR_SUCCESS)
		{
			this->is_PFR = XTRUE;
		}
	else
		this->is_PFR = XFALSE;

	/* initialize recording related values */
	if (stat == X_OK) {
		this -> conn_id = E_XCONNID_UNDEF;
		this -> tuner = TUNER_ID_INVALID;
		this -> is_cancel = XFALSE;
		this -> last_xcon_reason = E_REC_ERR_REASON_OKAY;
		this -> kept_last_xcon_reason = XTRUE;	/*don't try to insert last_xcon unless need arrises */
		this-> signal_status = XFALSE;
		this -> actual_end_time.time = 0;
		this -> actual_end_time.milli = 0;
		memset (&(this -> eit_linked_info), 0, sizeof(PANEL_EVENT_INFO));
		this -> timer_next_input = E_RECORD_INP_NULL;
		this -> has_been_stopped = XFALSE;
		this -> is_first = XFALSE;
		this -> is_last = XFALSE;
		this -> file_duration = XDURATION_MAX;
		this -> is_set_failed = XFALSE;
		this -> is_cgms_stored = XTRUE;
		this->prev_internal_rec_state = E_RECORD_INT_ST_NULL;
		this->PFR_Start_Offset = XFALSE;
		this->is_appended = XFALSE;
#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
		this->set_karaoke_faild = XFALSE;
#endif
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
		//this -> nexus_rec_timer = NULL;
		this -> nexus_file_duration = 0;
#endif
	}

	/* release program handle */
  	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}
	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
  	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordFree(_in_ RECORD_PROG * this)
/*!<
  \Description: Releases an  entry of program.
  \Parameters:
		this - the entry to free.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordFree")

  	XSTATUS		stat = X_OK;

  	/* disk can be turned off since recording has finished. */
	PANEL_PowerDeviceOFF(E_XPVR_DRIVE_USER_RECORD_CAS_PVPDISK,this->drive_handle);
	this->drive_handle=XPVR_DRIVE_HANDLE_ILLEGAL;


	/* clear entry */
	if (stat == X_OK) {
		ALARM_ClearABS (&(this -> fsm_timer));
		ALARM_ClearABS (&(this -> store_offsets_timer));
		this -> prog_id = XPROGRAM_ID_ILLEGAL;
	}

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordDelSameContent (_in_ XPROGRAM_ID prog_id)
/*!<
  \Description: Deletes redundant recordings with the same content.
  \Parameters:prog_id  id of program with contant that should be kept at most once

  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordDelSameContent")

	XSTATUS			stat = X_OK;
	XSTATUS			lock_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XPROGRAM_ID		ProgramList[XPVR_MAX_PROGRAM_RECORDINGS];
	int				elements_num = 0;
	int				i = 0;


	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* fetch handle to the DB for the program */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);

		stat = XPVR_ResolveSameContent (prog_id , &elements_num, ProgramList);

		XDEBUG_ASSERT (elements_num <= XPVR_MAX_PROGRAM_RECORDINGS);

		for (i = 0; i<elements_num; i++) {
			if (stat == X_OK) {
				stat = XCATALOG_FindById (cat_handle, &prog_handle, ProgramList[i]);
			}

			if (stat == X_OK) {
				stat = XCATALOG_CommitDeleteItem (cat_handle, prog_handle);

				if (stat == XSTATUS_ASYNCHRONOUS) {
					stat = X_OK;
				}
			}
		}
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordGetRecordHandle( _in_ RECORD_PROG * this,
										_out_ RECORD_HANDLE *pRec_handle)
/*!<
  \Description: Returns the external handle of program.
  \Parameters:
		this - the program to get handle for.
		pRec_handle - the external record handle.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordGetRecordHandle")

  	XSTATUS		stat = X_OK;

	*pRec_handle = (RECORD_HANDLE) this;

	return stat;
}

/*----------------------------------------------------------------------------*/
PKGFUNC XSTATUS RecordGetFromRecordHandle( _in_ RECORD_HANDLE rec_handle,
											_out_ RECORD_PROG **ppRecord_prog)
/*!<
  \Description: Retrieves a program from external handle.
  \Parameters:
		rec_handle - the external record handle.
		ppRecord_prog - the recording program
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordGetFromRecordHandle")

  	XSTATUS		stat = X_OK;

	if (rec_handle == RECORD_HANDLE_ILLEGAL) {
		stat = X_ERROR;
	}
	if (stat == X_OK) {
		*ppRecord_prog = (RECORD_PROG *) rec_handle;
	}

	if ((stat == X_OK) && ((*ppRecord_prog) -> prog_id == XPROGRAM_ID_ILLEGAL)) {
		stat = X_ERROR;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordFindThisByProgram(_in_ XPROGRAM_ID prog_id, _out_ RECORD_PROG **this)
/*!<
  \Description: finds the recording program object for a program.
  \Parameters:
 		prog_id - id of the program.
		this - the program object.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordFindThisByProgram")

	XSTATUS		stat = X_OK;
	int i = 0;

	*this = XNULL;

	/* search for program id in the array - program id is unique */
	for (i = 0; i < RECORD_MAX_HANDLES_NUM; i++) {
		if (RecordPrograms[i].prog_id == prog_id) {
			*this = &(RecordPrograms[i]);
			break;
		}
	}

	/* set status if no program was found */
	if ((stat == X_OK) && ((*this) == XNULL)) {
		stat = RECORD_ERR_NOT_FOUND;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordIsExistAnotherXcon(_in_ RECORD_PROG *this,
											_in_ XBOOL is_check_stopped, _out_ XBOOL *pIs_another_xcon )
/*!<
  \Description: Returns whether there is another recording program with the same xconnection.
  \Parameters:
 		this - the program querying for.
		pIs_another_xcon - whether there is another program with the same xconnection.
		is_check_stopped - whether to include in the search a connection which has been stopped already
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordIsExistAnotherXcon")

	XSTATUS		stat = X_OK;
	int			i = 0;

	*pIs_another_xcon = XFALSE;

	/* search for program id in the array - program id is unique */
	for (i = 0; i<RECORD_MAX_HANDLES_NUM; i++) {
		if ((RecordPrograms[i].prog_id != XPROGRAM_ID_ILLEGAL) && (RecordPrograms[i].prog_id != this -> prog_id) &&
			(RecordPrograms[i].xcon == this -> xcon) &&
			((is_check_stopped == XFALSE) || (RecordPrograms[i].has_been_stopped == XFALSE))) {
			*pIs_another_xcon = XTRUE;
			break;
		}
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordGetSameConnIdRecording(_in_ RECORD_PROG *this, _out_ RECORD_PROG **ppSecond_record)
/*!<
  \Description: Get a recording with the same conn_id as the current recording.
  \Parameters:
 		this - the program querying for same conn_id recording.
		ppSecond_record - the second recording using the same conn_id
  \Returns:
\*----------------------------------------------------------------------------*/
{
	/* NOTE: lock has not been done here - it will be done by the calling function */
	XDEBUG_DEFINE_FUNC("RecordGetSameConnIdRecording")

	XSTATUS		stat = X_OK;
	int			i = 0;

    /* loop over all recording programs */
	for (i = 0; i < RECORD_MAX_HANDLES_NUM; i++) {
		if ( (this != (&(RecordPrograms[i]))) && (RecordPrograms[i].prog_id != XPROGRAM_ID_ILLEGAL)) {
			/*check whether both programs have the same conn_id and whether
			  the second event has not already been stopped - if it is, then
			  the recording should not be returned */
             if ( (this -> conn_id == RecordPrograms[i].conn_id)
				&& (RecordPrograms[i].has_been_stopped == XFALSE)&&(this -> tuner == RecordPrograms[i].tuner)) {

                /* When XTVSER_LDAI_TUNER_SHARING is enabled, multiple record xconnections
                   on different services in same transport stream can share same tuner and
                   conn_id. So only match with RECORD on same service */
#ifdef XTVSER_LDAI_TUNER_SHARING
                XBOOL is_same_service = XFALSE;

                if (XSTATUS_OK != XMW_LOCATOR_IsSameService(&(this->event_locator),
                                                                 &(RecordPrograms[i].event_locator),
                                                                 &is_same_service))
                {
                    XDEBUG_ERROR_0(0u, "XMW_LOCATOR_IsSameService failed");
                }
                else
                {
                    XDEBUG_LOW_REPORT_1(0u, "Recordings are %s on same service",
                                        ((is_same_service == XTRUE) ? "" : "NOT"));
                }

                if (is_same_service)
#endif /* XTVSER_LDAI_TUNER_SHARING */
                {
					*ppSecond_record = &(RecordPrograms[i]);
					XDEBUG_HIGH_REPORT_3(0u,"Second active recording found on xconn: rec_handle=%d; prog_id=%d; prog_conn_id=%d",
										i, (*ppSecond_record)->prog_id, (*ppSecond_record)->conn_id);

					break;
                }
			}
		}
	}
	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordIsPlatformHDcapable (XBOOL *isHDcapable)
/*!<
  \Description: Checks if platform is HD capable
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordIsPlatformHDcapable")

	XSTATUS				stat = X_OK;
	XPLATFORM_INFO		platform_info;

	*isHDcapable = XFALSE;

	if (stat == X_OK) {
		XDEBUG_EXTBEFORE_0(0u, "XMW_GetPlatformInfo.");

		stat = XMW_GetPlatformInfo(&platform_info);

		XDEBUG_EXTAFTER_2(0u, "XMW_GetPlatformInfo. status:%d, is_video_HD_capable:%s",
			stat, XBOOL_TO_STRING(platform_info.is_video_HD_capable));
	}
	if ((stat == X_OK) && (platform_info.is_video_HD_capable == XTRUE)) {
		*isHDcapable = XTRUE;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordRBToggleOff(_in_ RECORD_PROG *this)
/*!<
  \Description: Toggle Off recording of RB event
  \Parameters:
  		this - the program to toggle off.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordRBToggleOff")

	XSTATUS			stat = X_OK;
	XSTATUS			lock_stat = X_ERROR;
	XSTATUS			handle_stat = X_ERROR;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;


	/* fetch handle to the DB for the program */
	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
	}

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* get program handle*/
	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, this -> prog_id);
		stat = handle_stat;
	}

	/* toggle off RB event*/
	if (stat == X_OK) {
		stat = RB_SetSaveItemFromRBInternal (cat_handle, prog_handle, XFALSE);
	}

	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}
	XDEBUG_LOW_REPORT_2(0u,"prog_id=%d; stat=%d", this->prog_id, stat);

	return stat;
}

#ifdef XTVSER_FEATURE_BDL
XBOOL Record_IsBDLEvent(XPROGRAM_ID prog_id)
{
#ifdef XTVSER_FEATURE_BDL
	XDEBUG_DEFINE_FUNC("Record_IsBDLEvent")

		XBOOL		  strategy_bdl = XFALSE;
	XSTATUS stat = X_OK;

	XSTATUS lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	/* fetch handle to the DB for the program */
	stat = RecordGetCatalogHandle (&cat_handle);

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* get program handle*/
	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}

	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &strategy_bdl);

	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	XDEBUG_HIGH_REPORT_2(0u,"prog_id=%d; strategy_bdl in catalog=%d", prog_id, strategy_bdl);



	return strategy_bdl;
#else
	return XFALSE;
#endif /* XTVSER_FEATURE_BDL */

}


PUBFUNC XBOOL RecordIsDataXPush(XPROGRAM_ID prog_id)
{
#ifdef XTVSER_FEATURE_BDL
	XDEBUG_DEFINE_FUNC("RecordIsDataXPush")

	XBOOL   is_data_xpush = XFALSE;
	XSTATUS stat = X_OK;

	XSTATUS lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	/* fetch handle to the DB for the program */
	stat = RecordGetCatalogHandle (&cat_handle);

	/* lock the record module data */
	if (stat == X_OK) {
        lock_stat = RecordLock ();
		stat = lock_stat;
	}

	/* get program handle*/
	if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}
	// TBD - to uncomment when catalog is ready
	//stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_DATA_CONTENT, &is_data_xpush);

	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}

	/* unlock the record module data */
	if (lock_stat == X_OK) {
        lock_stat = RecordUnlock ();
	}

	XDEBUG_HIGH_REPORT_2(0u,"prog_id=%d; E_XCATALOG_PROP_DATA_CONTENT=%d", prog_id, is_data_xpush);


	return is_data_xpush;
#else
	return XFALSE;
#endif /* XTVSER_FEATURE_BDL */

}

#endif /* XTVSER_FEATURE_BDL*/
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RecordCheckIfOnRBConnID (_in_ RECORD_PROG *this, _out_ RB_HANDLE *rbHandle, XBOOL *isOnRbConnId)
/*!<
  \Description: Checks if recording conn_id is same as RB conn_id
  \Parameters:
  		this - the record to be checked.
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RecordCheckIfOnRBConnID")

	XSTATUS				stat = X_OK;
  XPVR_RB_HANDLE	rbPvrHandle = XPVR_RB_HANDLE_ILLEGAL;
  RB_HANDLE			rb_handles[RB_MAX_HANDLE]; /* handles of review buffer */
  XCONNID			rb_conn_id = E_XCONNID_UNDEF;
  XULONG			  rb_tuner = TUNER_ID_INVALID;
	XULONG				rb_handles_num = 0; /* number of rb handles */
	int i = 0;
  XCONNECTION		rec_xcon = XCONNECTION_INVALID;

  RB_HANDLE 	  internal_rb_handle;
  PSC_RCM_JOB_HANDLE psc_rcm_job_handle;

#ifdef XTVSER_CONFIG_RB_STOP_IN_TWO_STEPS
  XBOOL rb_xcon_active=XFALSE;
#endif

  *isOnRbConnId = XFALSE;
  *rbHandle = RB_HANDLE_ILLEGAL;

  stat = RB_GetHandles(RB_MAX_HANDLE, rb_handles, &rb_handles_num);
  if (stat == X_OK) {
    for (i = 0 ; ((i < (int)(rb_handles_num)) && (i < RB_MAX_HANDLE)) ; i++) {
      if (rb_handles[i] != RB_HANDLE_ILLEGAL) {
        /* check RB record xconn - see ULive00401792 */
        stat = RB_GetRecordXcon(rb_handles[i], &rec_xcon);
#ifdef XTVSER_CONFIG_RB_STOP_IN_TWO_STEPS
	      /*CQ475118 fix for new RB design*/
	      if((stat == X_OK) && (rec_xcon != XCONNECTION_INVALID))
	        stat = RB_IsXconnActive(rec_xcon, &rb_xcon_active);
        if ((stat == X_OK) && (rec_xcon != XCONNECTION_INVALID) && (rb_xcon_active == XTRUE)) {
#else
        if ((stat == X_OK) && (rec_xcon != XCONNECTION_INVALID)) {
#endif
          *rbHandle = rb_handles[i];
          stat = RB_GetPvrRbHandle(rb_handles[i],&rbPvrHandle);
          if ((stat == X_OK) && (rbPvrHandle != XPVR_RB_HANDLE_ILLEGAL)) {
            stat = PSC_RCM_FindRbXconnId(rbPvrHandle, &rb_conn_id);

			if (stat == X_OK) {
				stat = RB_GetHandleByPvrRbHandle (rbPvrHandle, &internal_rb_handle);
			}
			if (stat == X_OK) {
				stat = RB_GetPscRcmJob (internal_rb_handle, &psc_rcm_job_handle);
			}
			if (stat == X_OK){
				stat = PSC_RCM_GetTunerId(psc_rcm_job_handle,&rb_tuner);
			}

            if ((stat == X_OK) && (rb_conn_id == this->conn_id)&& (rb_tuner == this ->tuner)) {
                /* When XTVSER_LDAI_TUNER_SHARING is enabled, multiple record xconnections
                   on different services in same transport stream can share same tuner and
                   conn_id. So only match with RB on same service */
#ifdef XTVSER_LDAI_TUNER_SHARING
                XBOOL is_same_service = XFALSE;
                XLOCATOR_EVENT rb_src_xloc;

                if (XSTATUS_OK != RB_GetSource(internal_rb_handle, &rb_src_xloc))
                {
                    XDEBUG_ERROR_1(0u, "RB_GetSource(%d) failed", internal_rb_handle);
                }
                else if (XSTATUS_OK != XMW_LOCATOR_IsSameService(&(this->event_locator),
                                                                 &rb_src_xloc,
                                                                 &is_same_service))
                {
                    XDEBUG_ERROR_0(0u, "XMW_LOCATOR_IsSameService failed");
                }
                else
                {
                    /* For debugging: */
                    XUCHAR this_src_xloc_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];
                    XUCHAR rb_src_xloc_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];

                    TYPE2STR_XlocatorEvent(&(this->event_locator), this_src_xloc_str);
                    TYPE2STR_XlocatorEvent(&rb_src_xloc, rb_src_xloc_str);

                    XDEBUG_LOW_REPORT_5(0u, "RBHandle %d (src:%s) and ProgId %d (src:%s), is_same_service:%d",
                                        internal_rb_handle, rb_src_xloc_str,
                                        this->prog_id, this_src_xloc_str,
                                        is_same_service);
                }

                if (is_same_service == XTRUE)
#endif /* XTVSER_LDAI_TUNER_SHARING */
                {
                    *isOnRbConnId = XTRUE;
                    XDEBUG_HIGH_REPORT_1(0u,"found same conn_id=%d", this->conn_id);
                    break;
                }
            }
          }
        }
      }
    }
  }

	return stat;
}


#ifdef XTVSER_FEATURE_BDL
PKGFUNC void RecordNotifyCEsStopped(_in_ RECORD_HANDLE record_handle)
{
	XDEBUG_DEFINE_FUNC("RecordNotifyCEsStopped");

	XSTATUS stat = X_OK;
	RECORD_PROG* this_record = NULL;

	XDEBUG_HIGH_REPORT_1(0u,"Start. record_handle=%d", record_handle);

	/* get this_record and send input to Record FSM */
	stat = RecordGetFromRecordHandle(record_handle, &this_record);
	if (stat!=X_OK)
	{
	XDEBUG_HIGH_REPORT_1(0u,"RecordGetFromRecordHandle() failed! \
		record_handle=%d",record_handle);
	}
	else
		RecordHandleFSMInput(this_record, E_RECORD_INP_BDL_CES_STOPPED, XFALSE);

}
#endif




//======================================================================================

PUBFUNC XSTATUS Record_PROG_is_to_be_stored(RECORD_HANDLE rec_handle, XBOOL *is_to_be_stored) {

	XSTATUS stat = X_OK;
	RECORD_PROG *ppRecord_prog=XNULL;

	*is_to_be_stored=XFALSE;

	stat = RecordGetFromRecordHandle(rec_handle,&ppRecord_prog);

	if(stat == X_OK) {
		*is_to_be_stored = ppRecord_prog->is_to_be_stored;
	}
	return stat;
}

//======================================================================================

PUBFUNC XSTATUS Record_PROGisMANREC(RECORD_HANDLE rec_handle, XBOOL *isManRec) {

	XSTATUS stat = X_OK;

	RECORD_PROG *ppRecord_prog=XNULL;

	*isManRec = XFALSE;

	stat = RecordGetFromRecordHandle(rec_handle,&ppRecord_prog);

	if(stat == X_OK) {
		*isManRec = ppRecord_prog->is_man_record;
	}
return stat;

}
//======================================================================================
PUBFUNC XSTATUS Record_PROGisappended(RECORD_HANDLE rec_handle, XBOOL *isAppended) {

	XSTATUS stat = X_OK;

	RECORD_PROG *ppRecord_prog=XNULL;

	*isAppended = XFALSE;

	stat = RecordGetFromRecordHandle(rec_handle,&ppRecord_prog);

	if(stat == X_OK) {
		*isAppended = ppRecord_prog->is_appended;
	}
return stat;
}

//======================================================================================
PUBFUNC XSTATUS	Record_SetProgInfo(
						_in_  XCONNECTION xconnection,
						_out_ XCONN_EXT_INFO *xconn_ext_info)
{
	XDEBUG_DEFINE_FUNC("Record_SetProgInfo")
	XSTATUS stat = X_OK;
	RECORD_HANDLE	record_handle;
	XCATHANDLE	cat_handle;
	XPROGHANDLE prog_handle;
	XSTATUS lock_stat = X_ERROR;
	RECORD_PROG			*this = XNULL;   /* recording program object */
#ifdef XTVSER_FEATURE_METADATA
	RECORD_AUDIO_LANGS audio_langs = {0};
    RECORD_SUBTITLE_LANGS subtitle_langs = {0};
	XDATA xcatalog_data;
	XUSHORT i =0;
#endif /* XTVSER_FEATURE_METADATA */
	XBOOL	IsRecordingInBodyState = XFALSE;
	XBOOL	IsCloseToBodyEnd = XFALSE;
	RECORD_STATE	record_state = E_RECORD_STATE_UNDEF;

  	if (stat == X_OK) {
        lock_stat = RecordLock();
		stat = lock_stat;
  	}

  	if (stat == X_OK) {
        stat = RecordGetCatalogHandle (&cat_handle);
  	}

	if(stat == X_OK){
		stat = Record_FindByXcon( xconnection,RECORD_HANDLE_ILLEGAL,&record_handle);
	}

	if (stat == X_OK) {
        stat = RecordGetFromRecordHandle (record_handle, &this);
	}

  	if (stat == X_OK) {
        stat = XCATALOG_FindById (cat_handle, &prog_handle,this->prog_id);
  	}

	if(stat == X_OK){
		stat = RecordGetExternalState(this, &record_state);
	}

	if(stat == X_OK)
			{
		IsRecordingInBodyState = (record_state == E_RECORD_STATE_BODY);

		if(IsRecordingInBodyState)
		{
#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
			IsCloseToBodyEnd = EVENT_IsCloseToEnd(cat_handle, prog_handle, XRECORD_END_OF_BODY_THRESHOLD);
#endif
		}

		XDEBUG_LOW_REPORT_4 (\
						0u,
						"prog_handle:%d IsRecordingBodyState:%d IsCloseToBodyEnd:%d rec_state:%d",
						prog_handle,
						IsRecordingInBodyState,
						IsCloseToBodyEnd,
						record_state );

		if(((xconn_ext_info->INFO.program.prog_info_type)&PROGRAM_INFO_CA_TO_DRM_ATTRIB)\
			&& ((IsRecordingInBodyState==XTRUE)&&(IsCloseToBodyEnd==XFALSE)))
			{
			stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_STREAMABLE,XFALSE);

			if(stat==X_OK)
			{
				stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_SIDELOADABLE,XFALSE);
			}

			if(stat==X_OK)
			{
				XDEBUG_LOW_REPORT_2 (\
					0u,
					"ca_to_drm_attrib:%d stat:%d",
					(xconn_ext_info->INFO.program.prog_info.ca_to_drm_attrib & 0x00000003),
					stat);

				if((xconn_ext_info->INFO.program.prog_info.ca_to_drm_attrib & 0x00000003)== 0x00000001)
				{
				stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_STREAMABLE,XTRUE);
			}
				else if((xconn_ext_info->INFO.program.prog_info.ca_to_drm_attrib & 0x00000003)== 0x00000002)
				{
					stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_STREAMABLE,XTRUE);

					if(stat==X_OK)
					{
				stat = XCATALOG_SetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_SIDELOADABLE,XTRUE);
			}
		}
			}
		}
#ifdef XTVSER_FEATURE_METADATA
		else if(((xconn_ext_info->INFO.program.prog_info_type)&PROGRAM_INFO_MULTIPLE_STREAM)\
                &&((record_state == E_RECORD_STATE_SGT)||(record_state == E_RECORD_STATE_BODY))){
			if(XNULL!=(xconn_ext_info->INFO.program.prog_info.multi_stream.stream_info_array)){
				for(i=0;i<(xconn_ext_info->INFO.program.prog_info.multi_stream.num_of_stream_info);i++){
					if ( XSTREAM_ENCODING_TYPE_AUDIO_ISO_11172_3 <= xconn_ext_info->INFO.program.prog_info.multi_stream.stream_info_array[i].encoding_type &&\
						 XSTREAM_ENCODING_TYPE_AUDIO_EAC3 >= xconn_ext_info->INFO.program.prog_info.multi_stream.stream_info_array[i].encoding_type &&\
						 '\0' != xconn_ext_info->INFO.program.prog_info.multi_stream.stream_info_array[i].lang[0] &&\
						 '\0' != xconn_ext_info->INFO.program.prog_info.multi_stream.stream_info_array[i].lang[1] &&\
						 '\0' != xconn_ext_info->INFO.program.prog_info.multi_stream.stream_info_array[i].lang[2] )
					{
						memcpy(&audio_langs.audio_lang_list[audio_langs.num_of_lang], xconn_ext_info->INFO.program.prog_info.multi_stream.stream_info_array[i].lang, RECORD_AUDIO_LANG_LENGTH);
						++audio_langs.num_of_lang;
					}
                    else if ( XSTREAM_ENCODING_TYPE_SUBTITLE_ETSI_300_743 == xconn_ext_info->INFO.program.prog_info.multi_stream.stream_info_array[i].encoding_type &&\
                              '\0' != xconn_ext_info->INFO.program.prog_info.multi_stream.stream_info_array[i].lang[0] &&\
                              '\0' != xconn_ext_info->INFO.program.prog_info.multi_stream.stream_info_array[i].lang[1] &&\
                              '\0' != xconn_ext_info->INFO.program.prog_info.multi_stream.stream_info_array[i].lang[2] )
                    {
                        memcpy(&subtitle_langs.subtitle_lang_list[subtitle_langs.num_of_lang], xconn_ext_info->INFO.program.prog_info.multi_stream.stream_info_array[i].lang, RECORD_SUBTITLE_LANG_LENGTH);
                        ++subtitle_langs.num_of_lang;
                    }
				}
                if(0 < audio_langs.num_of_lang)
                {
                    xcatalog_data.length = sizeof(RECORD_AUDIO_LANGS);
                    xcatalog_data.data = (XUCHAR *)&audio_langs;
                    stat = XCATALOG_SetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_AUDIO_LANGUAGE,(XCDATA *)&xcatalog_data);
                }
                if(0 < subtitle_langs.num_of_lang)
                {
                    xcatalog_data.length = sizeof(RECORD_SUBTITLE_LANGS);
                    xcatalog_data.data = (XUCHAR *)&subtitle_langs;
                    stat = XCATALOG_SetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_SUBTITLE_LANGUAGE,(XCDATA *)&xcatalog_data);
                }
			}
			else
				stat = XSTATUS_NULL_POINTER;
		}
#endif /* XTVSER_FEATURE_METADATA */

	}


  	if (lock_stat == X_OK) {
         lock_stat = RecordUnlock();
  	}
	XDEBUG_LOW_REPORT_2(0u,"return status %d for xconn %d",stat,xconnection);

	return stat;
}


/*----------------------------------------------------------------------------*/


PRVFUNC	XSTATUS RecordGetProgramHandles(_in_ RECORD_PROG *this,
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
	XDEBUG_DEFINE_FUNC("RecordGetProgramHandles")

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

  	if (stat == X_OK)
	{
        lock_stat = RecordLock();
		stat = lock_stat;
  	}

	if((this != NULL)&&(pCat_handle != NULL)&&(pProg_handle != NULL))
	{

		XDEBUG_HIGH_REPORT_1(0u,"prog_id = %d", this->prog_id);

		if ( this->prog_id != XPROGRAM_ID_ILLEGAL )
		{
			/* Get the catalog handle */
			stat = RecordGetCatalogHandle (pCat_handle);

			if (stat == X_OK)
			{
				/* Get a handle to the program associated with the session */
		        stat = XCATALOG_FindById (*pCat_handle, pProg_handle, this->prog_id);
			}
	    }
		else
		{
			stat = RECORD_ERR_PARAM_ERROR;
		}
	}
	else
	{
		stat = XSTATUS_NULL_POINTER;
	}

	if (lock_stat == X_OK)
	{
         lock_stat = RecordUnlock();
  	}

	XDEBUG_HIGH_REPORT_1(0u,"stat:%d",stat);

	return stat;
}


#ifdef XTVSER_FEATURE_PVR_WITH_DRM

/*----------------------------------------------------------------------------*/
PUBFUNC  XSTATUS RECORD_SetLicense(_in_ XCONNECTION xcon,_in_ XCONN_EXT_INFO *xconn_ext_info)

/*!<
  \Description: Sets the DRM license blob and sublicense index to catalog
  \Parameters:
		xcon - record xconnection for which license data needs to be stored.
		xconn_ext_info - License blob and sublicense index to be stored
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("RECORD_SetLicense")

	XSTATUS stat = X_OK;
	XBIGDATA		ldata;
	RECORD_PROG *this;
	XULONG		expiration_time;
	RECORD_HANDLE rec_handle;
	XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE program_hdl=XPROGHANDLE_ILLEGAL;
	XSTATUS lock_stat = X_ERROR;
	PSC_EVENT_DATA psc_event_data;

  	if (stat == X_OK)
	{
        lock_stat = RecordLock();
  	}

	if(xconn_ext_info != NULL)
	{

		stat = Record_FindByXcon(xcon,RECORD_HANDLE_ILLEGAL,&rec_handle);
		if(stat == X_OK)
		{
			stat = RecordGetFromRecordHandle(rec_handle,&this);
			if(stat == X_OK)
			{
				stat = RecordGetProgramHandles(this,&catalog_handle,&program_hdl);
			}

			if((stat == X_OK) && (xconn_ext_info->INFO.drm_info.drm_license_blob!=NULL))
			{
				ldata.data = xconn_ext_info->INFO.drm_info.drm_license_blob;
				ldata.length = xconn_ext_info->INFO.drm_info.drm_license_blob_length;
				stat =  XPVR_SetLicenseData( catalog_handle, program_hdl, ldata.data, ldata.length);
            }

			if((stat == X_OK) && ((xconn_ext_info->INFO.drm_info.drm_sublicense_index != NULL)))
			{
				ldata.data = xconn_ext_info->INFO.drm_info.drm_sublicense_index;
				ldata.length = xconn_ext_info->INFO.drm_info.drm_sublicense_index_length;
				stat = XCATALOG_SetPropData(catalog_handle, program_hdl,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&ldata);
			}

                psc_event_data.drm_license_data.drm_info = xconn_ext_info->INFO.drm_info;

                stat = Record_GetProgram(rec_handle,&(psc_event_data.drm_license_data.prog_id));

				if(stat == X_OK)
				{
                    XDEBUG_LOW_REPORT_0 ( 0u, " Send update for E_PSC_EVENT_DRM_LICENSE_UPDATE event to all PVR module" );
                    PVR_Notify(E_PSC_EVENT_DRM_LICENSE_UPDATE,&psc_event_data);
				}
			}
		else
		{
			stat = XSTATUS_NO_MATCH;
		}
	}
	else
	{
		stat = XSTATUS_PARAM_ERROR;
	}
	if (lock_stat == X_OK)
	{
         lock_stat = RecordUnlock();
  	}
	XDEBUG_HIGH_REPORT_1(0u,"stat:%d",stat);
	return stat;
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS RECORD_GetLicense(
                _in_  XCONNECTION xcon,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
/*!<
  \Description: Gets the DRM license blob and sublicense index from catalog
  \Parameters:
        xcon - record xconnection for which license data needs to be fetched.
        xconn_ext_info - License blob and sublicense index to be fetched
  \Returns:
\*----------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC("RECORD_GetLicense")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    RECORD_HANDLE    rec_handle;
    RECORD_PROG       *this;
    XCATHANDLE         cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE       prog_handle = XPROGHANDLE_ILLEGAL;

    XUCHAR      *license = NULL;
    XUCHAR      sub_license[MAX_DRM_SUB_LICENSE_LEN];
    XBIGDATA       licenseData;
	SUBLICENSE_ASSIGNMENT subLicenseAssignment;
	XDATA      sublicenseData;
    META_TIME play_position;
	XUCHAR file_name[XFILE_FULL_PATH_NAME_MAX_LEN] = "";

    if ( stat == X_OK )
    {
        stat = Record_FindByXcon(xcon, RECORD_HANDLE_ILLEGAL, &rec_handle);
    }

    XDEBUG_LOW_REPORT_2 ( 0u, "rec_handle:%d stat:%d", rec_handle, stat );

    if (stat == X_OK)
    {
        lock_stat = RecordLock ();
        stat = lock_stat;
    }

    if (stat == X_OK)
    {
        stat = RecordGetFromRecordHandle (rec_handle, &this);
    }
    else
    {
        stat = XSTATUS_NO_MATCH;
    }

    if(stat==X_OK)
    {
        stat = RecordGetProgramHandles(this, &cat_handle, &prog_handle);
    }
    else
    {
        stat = XSTATUS_NO_MATCH;
    }

    XDEBUG_LOW_REPORT_2 ( 0u, "catalog handle:%d prog_handle:%d", cat_handle, prog_handle );

	/*Read Licence from license.dat file store in XTVFS*/
    if(stat == X_OK)
    {
        license = xcalloc(sizeof(XUCHAR),MAX_DRM_LICENSE_LEN);
        if(license != NULL)
        {
	        licenseData.data = license;
	        licenseData.length = MAX_DRM_LICENSE_LEN;
	        stat = XPVR_GetLicenseData( cat_handle, prog_handle, licenseData.data, &licenseData.length);
	        XDEBUG_LOW_REPORT_2 ( 0u, "LICENSE_BLOB stat:%d len:%d", stat, licenseData.length );
			if(stat == X_OK)
	        {
		        if(licenseData.length > MAX_DRM_LICENSE_LEN)
		        {
		            XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid LICENSE_BLOB length! rounded off to MAX" );
		            licenseData.length = MAX_DRM_LICENSE_LEN;
		        }
	            if(xconn_ext_info->INFO.drm_info.drm_license_blob !=NULL)
	            {
	                memcpy(xconn_ext_info->INFO.drm_info.drm_license_blob,licenseData.data,licenseData.length);
	            }
	            /*Still copy the license length when pointer is NULL; there may be requirement of knowing the sublicense length*/
	            xconn_ext_info->INFO.drm_info.drm_license_blob_length = (XULONG)licenseData.length;
			    xcfree(license);
         	}
        }
        else
        {
            return X_ERROR;
        }
     }

	/*Read Sub license from MDI*/
    if(stat == X_OK)
    {
        subLicenseAssignment.pData = sub_license;
        subLicenseAssignment.data_length = MAX_DRM_SUB_LICENSE_LEN;
        XI64SetLong(&play_position,0x00,this->initial_play_position);
        Record_GetFullFilePath(rec_handle,file_name);
        stat = MetaSrvGetSubLicenseByDir(file_name,play_position,&subLicenseAssignment);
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
			sublicenseData.data= &sub_license;
			sublicenseData.length= MAX_DRM_SUB_LICENSE_LEN;
			/*Try to Fetch sublicense entry from Catalog */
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
    /* Unlock the play module data. */
    if (lock_stat == X_OK)
    {
        lock_stat = RecordUnlock ();
        if (stat == X_OK)
        {
            stat = lock_stat;
        }
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    return stat;
}

#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
PRVFUNC void RecordHandleTunerAllocFailure (_in_ RECORD_PROG *this)
{
	XDEBUG_DEFINE_FUNC("RecordHandleTunerAllocFailure")

	XSTATUS 				stat = X_OK;
	XSTATUS 				lock_stat = X_ERROR;
	XCATHANDLE			cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE 		prog_handle = XPROGHANDLE_ILLEGAL;

  	if (stat == X_OK)
	{
      lock_stat = RecordLock();
		stat = lock_stat;
  	}

	if(stat==X_OK)
	{
		 stat = RecordGetProgramHandles(this, &cat_handle, &prog_handle);
	}

	if (stat == X_OK)
	{
		XDEBUG_LOW_REPORT_2 (0u, "cat_handle:%d prog_handle:%d", cat_handle, prog_handle );

		/*
		 * This property is used to change the record status to
		 * TO_REC again after RB cleanup
		 *
		 *
		 */
		stat = CATALOG_SetPropBooleanInternal (
												cat_handle,
												prog_handle,
												E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED,
												XTRUE,
												XTRUE);
	}

	if (stat==X_OK)
	{
		/* E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT 	to valid value */
		/* SFRB 													to FALSE */
		stat = RB_SetSaveItemFromRBInternal (cat_handle, prog_handle, XFALSE);
	}



	/* Unlock the play module data. */
	if (lock_stat == X_OK)
	{
		 lock_stat = RecordUnlock ();
		 if (stat == X_OK)
		 {
			  stat = lock_stat;
		 }
	}

	XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

	return stat;
}
#endif




/*Getting the content encryption type property for the catalog entries while playback*/
PUBFUNC XSTATUS Record_GetEncryptionType(_in_  XCONNECTION xcon,
				_out_ XCONN_EXT_INFO *xconn_ext_info)
{

    XDEBUG_DEFINE_FUNC("Record_GetEncryptionType")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    RECORD_HANDLE    rec_handle;
    RECORD_PROG       *this;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;

    XCONTENT_ENCRYPTION_TYPE encryption_type = XCONTENT_ENCRYPTION_TYPE_UNDEF;

    if ( stat == X_OK )
    {
        stat = Record_FindByXcon(xcon, RECORD_HANDLE_ILLEGAL, &rec_handle);
    }

    XDEBUG_LOW_REPORT_3 ( 0u, "rec_handle:%d stat:%d,xcon = %d", rec_handle, stat,xcon );

    if (stat == X_OK)
    {
        lock_stat = RecordLock ();
        stat = lock_stat;
    }

    if (stat == X_OK)
    {
        stat = RecordGetFromRecordHandle (rec_handle, &this);
    }
    else
    {
        stat = XSTATUS_NO_MATCH;
    }


    if(stat==X_OK)
    {
        stat = RecordGetProgramHandles(this, &cat_handle, &prog_handle);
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
        lock_stat = RecordUnlock();

        if (stat == X_OK)
        {
            stat = lock_stat;
        }
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    return stat;
}

/*******************DEBUG DISPLAY FUNCITONS****************************/
#ifdef XDEBUG_LEVEL_EAPI_ENABLED

void RecordDebug()
{
    XDEBUG_DEFINE_FUNC("RecordDebug")

    int i = 0;
    XSTATUS             stat = X_OK;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;
	XSTATUS			catalog_lock_stat = X_ERROR;
  	XSTATUS			handle_stat = X_ERROR;
    XBOOL is_to_be_stored = XFALSE;
        XBOOL is_rb = XFALSE;

    if (stat == X_OK)
    {
        stat = RecordGetCatalogHandle (&cat_handle);
    }

	if (stat == X_OK)
	{
        catalog_lock_stat = XCATALOG_Lock (cat_handle);
		stat = catalog_lock_stat;
  	}

    /* loop over all recording programs */
    for (i = 0; i < RECORD_MAX_HANDLES_NUM; i++)
    {
        if(RecordPrograms[i].prog_id != XPROGRAM_ID_ILLEGAL)
        {
            if (stat == X_OK)
            {
                handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, RecordPrograms[i].prog_id);
                stat = handle_stat;
        }

             is_rb = CATALOG_IsReviewBuffer (cat_handle, prog_handle);

             stat = CATALOG_IsSaveRequestFromRB (cat_handle,prog_handle,
                                                 &(is_to_be_stored));

            XDEBUG_LOW_REPORT_5(0u," [PVRDEBUG] progid[%d],prog_handle[%d]  xcon[%d], is_rb[%d], is_to_be_stored[%d]",
            RecordPrograms[i].prog_id, prog_handle, RecordPrograms[i].xcon, is_rb, is_to_be_stored);
        }
    }


	if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
    }
}
#endif

#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
XSTATUS RecordNexusDurationUpdateTimer(ALARM_REL *pTimer){

	XDEBUG_DEFINE_FUNC("RecordNexusDurationUpdateTimer")
	RECORD_PROG *this =(RECORD_PROG *)(pTimer->userdata);
	unsigned long int duration;

	HDIGetFileDurationXt(this->xcon, &duration);
	this->nexus_file_duration = (XLONG) duration;
	XDEBUG_LOW_REPORT_1(0u,"RecordNexusDurationUpdateTimer nexus_file_duration:%d",duration);

	return XSTATUS_OK;
}
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */


