/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: PSC_RCM.c $    $Revision: 41 $
  VSS last change:    $Author: Snovogro $    $Date: 6/20/04 2:31p $    $Modtime: 6/20/04 2:02p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "pvr_common.h"

/* project include files */
#include "xinfo.h"
#include "ctlg.h"
#include "xsetup.h"
#include "event.h"
#include "xsched.h"
#include "xquota.h"
#include "pvr.h"
#include "xclient.h"
#include "rcm.h"
#include "tv_core.h"
#include "record.h"

#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT
#include "transcode.h"
#endif

#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
#include "transfer.h"
#endif

#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
#include "cstreaming.h"
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
#include "livehttp.h"
#endif

#include "live.h"
#include "dtune.h"
#include "rb.h"
#include "rcm.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "xutils.h"
#include "psc_rcm.h"
#include "series.h"
#include "xinit_int.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* max number of cached notifications */
#define PSC_RCM_MAX_BATCH_HANDLES 2

/* notifications received from the rcm component */
typedef enum PSC_RCM_NOTIFICATION_TYPE_ {
	E_PSC_RCM_NOTIFICATION_TYPE_UNDEF = 0,
	E_PSC_RCM_NOTIFICATION_TYPE_INSTRUCTION,  /* rcm instruction notification */
	E_PSC_RCM_NOTIFICATION_TYPE_RETRY,        /* rcm retry notification */
	E_PSC_RCM_NOTIFICATION_TYPE_LAST
} PSC_RCM_NOTIFICATION_TYPE;

/* payload received in the notifications - for caching it to handle the notification asynch - contains OR of all possible payloads*/
typedef struct PSC_RCM_NOTIFICATION_PAYLOAD_ {
	XULONG payload_id;    /* id - unique per each payload to ensure synchronization */
	PSC_RCM_NOTIFICATION_TYPE notify_type; /* the type of the notification */
	XRCM_JOB_HANDLE rcm_job_handle; /* the relevant rcm job handle */
	RCM_INSTRUCTION_ITERATOR	instruction_iterator; /* iterator for obtaining relevant instructions */
} PSC_RCM_NOTIFICATION_PAYLOAD;

/* max number of cached notifications */
#define PSC_RCM_MAX_NOTIFICATION_BUFFER_ITEMS 5

/* psc_rcm internal message type enum*/
typedef enum E_PSC_RCM_MSG_TYPE_ {
	E_PSC_RCM_MSG_TYPE_RECORD_STATES_UPDATE = E_PSC_NOTIFY_INTERNAL_PSC_RCM_MODULE_RANGE_START,  /* update to record states */
	E_PSC_RCM_MSG_TYPE_RCM_CALLBACK     /* rcm callback handling */
} E_PSC_RCM_MSG_TYPE;

/* The psc_rcm message payload. */
/* specific message type */
#define PSC_RCM_MSG_TYPE XTYPE
/* position of type of rcm callback */
#define PSC_RCM_MSG_CALLBACK_TYPE info.l[0]
/* position of id of the payload */
#define PSC_RCM_MSG_PAYLOAD_ID info.l[1]

/*MIN macro*/
#define PscRcmMIN(a,b)	(((a)>(b) ? (b):(a)))

#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

XDEBUG_DEFINE_FILE("PSC_RCM", PVR)
/* Handle to RCM client */
static RCM_CLIENT_HANDLE PscRcmClientHandle = RCM_CLIENT_HANDLE_ILLEGAL;
/* Handles to the open batch update sessions */
static RCM_BATCH_UPDATE_HANDLE PscRcmBatchUpdateHandle[PSC_RCM_MAX_BATCH_HANDLES];
static int PscRcmCurrentBatchUpdateHandle = -1;
/* Catalog for monitoring record states changes */
static XCATHANDLE PscRcmRecordStatesCatalog = XCATHANDLE_ILLEGAL;
/* timer for triggering record states updates */
static ALARM_ABS PscRcmRecordStatesTimer;
/* buffer for caching RCM notification data for asynch processing */
static PSC_RCM_NOTIFICATION_PAYLOAD PscRcmNotificationBuffer[PSC_RCM_MAX_NOTIFICATION_BUFFER_ITEMS];
/* flag to indicate that PSC_RCM has terminated, to prevent handeling of old msgs waiting in queue */
static XBOOL PscRcmIsTerminated = XFALSE;
/* flag to indicate if RCM jobs are created for all programs */
static XBOOL PscRcmProgramsInitialized = XFALSE;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* rcm callback functions */
PRVFUNC void PscRcmHandleRcmInstruction (_in_ RCM_INSTRUCTION_ITERATOR instruction_iterator);
PRVFUNC void PscRcmHandleRcmRetry (_in_ XRCM_JOB_HANDLE job);
PRVFUNC void PscRcmUpdateFailReason(_in_ XPROGRAM_ID prog_id,_in_ RCM_JOB_FAIL_REASON_INFO  failure_info);


/* handling rcm callbacks */
PRVFUNC XSTATUS PscRcmHandleRcmCallback (_in_ PSC_RCM_NOTIFICATION_TYPE rcm_notify_type, _in_ XULONG payload_id);
PRVFUNC XSTATUS PscRcmPerformRcmInstruction (_in_ RCM_INSTRUCTION_ITERATOR instruction_iterator);
PRVFUNC XSTATUS PscRcmPerformRcmRetry (_in_ XRCM_JOB_HANDLE rcm_job_handle);
PRVFUNC XSTATUS PscRcmPerformSingleRcmInstruction (_in_ RCM_CLIENT_INSTRUCTION *pRcm_instruction);
PRVFUNC XSTATUS PscRcmGetNewPayloadBuffer (_out_ PSC_RCM_NOTIFICATION_PAYLOAD **ppRcm_payload_buffer);
PRVFUNC XSTATUS PscRcmFindPayloadBuffer ( _in_ XULONG payload_id, _out_ PSC_RCM_NOTIFICATION_PAYLOAD **ppRcm_payload_buffer);
PRVFUNC XSTATUS PscRcmSendRcmCallbackMsg (_in_ PSC_RCM_NOTIFICATION_PAYLOAD *pRcm_payload_buffer);

/* perform rcm instructions */
PRVFUNC XSTATUS PscRcmRemoveProgram (_in_ XPROGRAM_ID prog_id);
PRVFUNC XSTATUS PscRcmStopRecording (_in_ XPROGRAM_ID prog_id, _in_ XBOOL is_cancel, _in_ XRECORD_REASON conf_reason);

PRVFUNC XSTATUS PscRcmRemoveProgramByStrategy (_in_ XPROGRAM_ID prog_id,
															_in_ E_DEL_STRATEGY strategy);

#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT

PRVFUNC XSTATUS PscRcmStopTranscoding (_in_ XPROGRAM_ID prog_id, _in_ XRECORD_REASON conf_reason);

#endif

PRVFUNC XSTATUS PscRcmMakeProgramGhost (_in_ XPROGRAM_ID prog_id);
PRVFUNC XSTATUS PscRcmSendClientInstruction (_in_ PSC_RCM_JOB_HANDLE job_handle, _in_ XNOTIFY_TYPE client_instruction,
											_in_ XRECORD_REASON conf_reason);
PRVFUNC XSTATUS PscRcmRetryRecording (_in_ XPROGRAM_ID prog_id);
PRVFUNC XSTATUS PscRcmDeleteTrack (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle);
PRVFUNC XSTATUS PscRcmStopNotRunningRecording (_in_ XPROGRAM_ID prog_id);

/* notification handling */
#ifdef ENABLE_LP64_SUPPORT
PUBFUNC XSTATUS PscRcm_ChangeLiveTypes(_in_ XUSHORT num_of_live_infos, _in_ LIVE_TYPE_CHANGE_INFO* p_live_change_info);
#endif /* ENABLE_LP64_SUPPORT */
PRVFUNC XSTATUS PscRcmHandleCatalogPropChanged(_in_ PSC_EVENT_DATA * pEventData);
PRVFUNC XSTATUS PscRcmHandleCatalogRefreshed(_in_ PSC_EVENT_DATA * pEventData);
PRVFUNC XSTATUS PscRcmHandleGuardTimeChanged(void);
PRVFUNC XSTATUS PscRcmHandleRecordStateChanged(_in_ PSC_EVENT_DATA * pEventData);
PRVFUNC XSTATUS PscRcmHandleEITStateChanged(_in_ PSC_EVENT_DATA* pEventData );
PRVFUNC XSTATUS PscRcmHandleLiveStopping(_in_ PSC_EVENT_DATA * pEventData);
PRVFUNC XSTATUS PscRcmHandleRecordStopping(_in_ PSC_EVENT_DATA * pEventData);
PRVFUNC XSTATUS PscRcmHandleRecordEnded(_in_ PSC_EVENT_DATA * pEventData);

/* handling rcm related functionality */
PRVFUNC XSTATUS PscRcmInitPrograms (void);
PRVFUNC XSTATUS PscRcmAssignFixedDisk (_in_ PSC_RCM_JOB_HANDLE job_handle, _in_ XBOOL release_tuner);
PRVFUNC XSTATUS PscRcmBeginReleasingTuner(_in_ PSC_RCM_JOB_HANDLE job_handle);
PRVFUNC XSTATUS PscRcmIsExistingBatchUpdate (_out_ XBOOL *pIs_exist_batch, _out_ RCM_BATCH_UPDATE_HANDLE *pRcm_batch_update_handle);
PRVFUNC XSTATUS PscRcmStartBatchUpdate (_out_ RCM_BATCH_UPDATE_HANDLE *pRcm_batch_update_handle);
PRVFUNC XSTATUS PscRcmEndBatchUpdate (_in_ RCM_BATCH_UPDATE_HANDLE rcm_batch_update_handle);
PRVFUNC XSTATUS PscRcmNotifyDiskOutOfSpace (void);
PRVFUNC XSTATUS PscRcmNotifyQuotaOutOfSpace (_in_ XQUOTA_PART_HANDLE part_handle);
#ifdef XTVSER_FEATURE_BDL
PRVFUNC XSTATUS PscRcmReserveDisk(_in_ PSC_RCM_JOB_HANDLE job_handle);
#endif /* XTVSER_FEATURE_BDL */
/* handle record reasons */
PRVFUNC XSTATUS PscRcmUpdateRecordReasons (_in_ XPROGRAM_ID prog_id, _in_ XRECORD_REASON reason, _in_ int num_jobs,
											_in_ XRCM_JOB_HANDLE *pConflicting_jobs);
PRVFUNC XSTATUS PscRcmConvertReason (_in_ RCM_JOB_FAIL_REASON_INFO *pFail_info,
											_out_ XRECORD_REASON *pConf_reason);
PRVFUNC XSTATUS PscRcmGetConflictText (_in_ int num_jobs, _in_ XRCM_JOB_HANDLE *pConflicting_jobs,
											_in_out_ XDATA *pConflict_names);
PRVFUNC XSTATUS PscRcmIsScheduleChanged (_in_ int num_jobs, _in_ XRCM_JOB_HANDLE *pConflicting_jobs,
											_out_ XBOOL *pIs_schedule_changed);

/* record states updating */
PRVFUNC XSTATUS PscRcmSendRecordStatesUpdateMsg (void);
PRVFUNC XSTATUS PscRcmSetRecordStatesTimer (_in_ XTIME next_timer_time);
PRVFUNC XSTATUS PscRcmHandleRecordStatesTimer (_in_out_ ALARM_ABS *pAlarm);
PRVFUNC XSTATUS PscRcmUpdateRecordStates (void);
PRVFUNC XSTATUS PscRcmUpdateProgramRecordState (_in_ XPROGRAM_ID prog_id);
PRVFUNC XSTATUS PscRcmCheckSetLegalRecordState (_in_ XPROGRAM_ID prog_id);

/* reocord states calculations */
PRVFUNC XSTATUS PscRcmGetRecordState (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle,
											_out_ XUCHAR *pRecord_state,  _out_ XTIME *pNextChangeTime);
PRVFUNC XSTATUS PscRcmCalculateRecordState (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle,
											_out_ XUCHAR *pRecord_state,  _out_ XTIME *pNextChangeTime);
PRVFUNC XSTATUS PscRcmCheckCurrentEit (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle,
											_out_ XBOOL *pIs_current_eit);

/* record states catalog handling */
PRVFUNC XBOOL PscRcmRecordStatesFilter (_in_ XCATHANDLE     cat_handle,	_in_ XPROGHANDLE prog_handle);
PRVFUNC XLONG PscRcmRecordStatesSort (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);
PRVFUNC XSTATUS PscRcmGetRecordStatesCatalog (_out_ XCATHANDLE *pRcm_record_states_catalog);

/* general functions */
PRVFUNC XSTATUS PscRcmGetHandle (_in_ XRCM_JOB_HANDLE rcm_job_handle, _out_ PSC_RCM_JOB_HANDLE *pPsc_rcm_job_handle);
PRVFUNC XSTATUS PscRcmGetRcmHandle (_in_ PSC_RCM_JOB_HANDLE psc_rcm_job_handle, _out_ XRCM_JOB_HANDLE *pRcm_job_handle);
PRVFUNC XSTATUS PscRcmLock (void);
PRVFUNC XSTATUS PscRcmUnlock (void);
PRVFUNC XSTATUS PscRcmSendMsg (_in_ XMSG *pMsg);
PRVFUNC XSTATUS PscRcmGetRcmClient (_out_ RCM_CLIENT_HANDLE *pRcm_client_handle);
PRVFUNC XSTATUS PscRcmGetCatalogHandle (_out_ XCATHANDLE *pCat_handle);
PRVFUNC XSTATUS PscRcmGetEventRef (_in_ XPROGRAM_ID prog_id,_out_ XLOCATOR_EVENT *event_ref);

#ifdef XTVSER_FEATURE_HDD_EXTENDER
 PRVFUNC XSTATUS PscRcmHandleEHDDContentAvailbility(_in_ XPROGRAM_ID prog_id);
#if  0
 PRVFUNC XSTATUS PscRcmHandleEHDDContentTransfer(_in_ XPROGRAM_ID prog_id);
 #endif
#endif


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_Init(void)
{
	XDEBUG_DEFINE_FUNC("PSC_RCM_Init")

	XSTATUS stat = X_OK;
	RCM_CLIENT_EX rcm_client_data;    /* data for creating the psc rcm client */
	int i = 0;

	/* creating rcm client */
	if (stat == X_OK) {
		rcm_client_data.retry_assignment = PscRcmHandleRcmRetry;
		rcm_client_data.perform_instructions = PscRcmHandleRcmInstruction;
		rcm_client_data.set_fail_reason = PscRcmUpdateFailReason;

		strcpy(rcm_client_data.name, "PSC_RCM");
		stat = RCM_AddClient_Ex(&rcm_client_data, &PscRcmClientHandle);
		XDEBUG_LOW_REPORT_1(0u,"After calling RCM_AddClient, stat = 0x%x\n", stat);
	}

	/* initializing batch update handles */
	if (stat == X_OK) {
		for (i = 0; i < PSC_RCM_MAX_BATCH_HANDLES; i++) {
			PscRcmBatchUpdateHandle[i] = RCM_BATCH_UPDATE_HANDLE_ILLEGAL;
		}
	}

	/* initializing the record states timer */
	if (stat == X_OK) {
		PscRcmRecordStatesTimer.timer_proc = PscRcmHandleRecordStatesTimer;
	}

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
        PscRcmCurrentBatchUpdateHandle = -1;
#endif

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_Run(void)
{
	XDEBUG_DEFINE_FUNC("PSC_RCM_Run")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
	XDB_FILTER  xdbfilterfunc;
	XDB_SORT	xdbsortfunc;
#endif

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}

#ifndef XTVSER_FEATURE_DB_OVER_SQLITE
	/* open the record states catalog */
	if (stat == X_OK) {
    	stat = CATALOG_OpenPSCCatalog (&PscRcmRecordStatesCatalog,
									(XDB_FILTER) PscRcmRecordStatesFilter,
									(XDB_SORT) PscRcmRecordStatesSort,
											(XUCHAR *) "PSC_RCM");
	}

#else /* XTVSER_FEATURE_DB_OVER_SQLITE */
	/*For Sqlite , use the below code.Done this way to maintain the interface*/
	stat = APPFUNC_GetFilterByType(E_XFILTER_PSCRCM,&xdbfilterfunc);
	if (stat == X_OK){
			XDEBUG_LOW_REPORT_0(0u, "status = ok for APPFUNC_GetFilterByType(E_XFILTER_PSCRCM)");
			stat = APPFUNC_GetSortByType(E_XSORT_PSCRCM_RECORDSTATE,&xdbsortfunc);
	}

	if (stat == X_OK){

			XDEBUG_LOW_REPORT_0(0u, " status = ok for APPFUNC_GetSortByType(E_XSORT_PSCRCM_RECORDSTATE)");
			stat = CATALOG_OpenPSCCatalog (&PscRcmRecordStatesCatalog,
				 xdbfilterfunc,xdbsortfunc, (XUCHAR *) "PSC_RCM");

			XDEBUG_LOW_REPORT_1(0u, "status of CATALOG_OpenPSCCatalog: %d",stat);
	}
#endif /* XTVSER_FEATURE_DB_OVER_SQLITE */

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_TimeArrived(void)
{
	XDEBUG_DEFINE_FUNC("PSC_RCM_TimeArrived")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}

	/* TODO - remove after stub is not needed */
#ifdef FOUR_T_DEBUG
	build_4T_env();
#endif

	/* initialize all the programs in the rcm */
	if (stat == X_OK) {
		stat = PscRcmInitPrograms();
	}
	/* set the correct recording state for all programs, can be done only after the box has real time */
	if (stat == X_OK) {
		stat = PscRcmUpdateRecordStates ();
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_1(0u,"finished. stat = 0x%x\n", stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_Term(void)
{
	PscRcmIsTerminated = XTRUE;
	PscRcmProgramsInitialized = XFALSE;
	return X_OK;
}

PUBFUNC XSTATUS PSC_RCM_ResetTimer(void)
{

    XTIME next_timer_update = XTIME_NULL;
    XSTATUS stat = X_OK;

    stat = PscRcmSetRecordStatesTimer (next_timer_update);

    return stat;


}
/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_DebugDisplay(void)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_Notify(_in_  E_PSC_EVENT event,
							_in_  PSC_EVENT_DATA * pEventData)
{
	XDEBUG_DEFINE_FUNC("PSC_RCM_Notify")

  	XSTATUS	stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;


	/* not handeling notifications after termination */
	if (PscRcmIsTerminated == XTRUE) {
		XDEBUG_LOW_REPORT_1(0u,"PSC_RCM received Notification after terminating. event = %d", event);
		return stat;
	}

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}

	if (stat == X_OK) {
		/* pass notification to the appropriate function according to type of change */
		switch (event) {
			case  E_PSC_EVENT_CATALOG_PROP_CHANGED:
                stat = PscRcmHandleCatalogPropChanged (pEventData);
				break;
			case E_PSC_EVENT_CATALOG_PROG_REFRESHED:
                stat = PscRcmHandleCatalogRefreshed (pEventData);
				break;
			case  E_PSC_EVENT_SETUP_SGT_CHANGED:
			case  E_PSC_EVENT_SETUP_EGT_CHANGED:
                stat = PscRcmHandleGuardTimeChanged ();
				break;
			case  E_PSC_EVENT_RECORD_STATE_CHANGED:
                stat = PscRcmHandleRecordStateChanged (pEventData);
				break;
			case E_PSC_EVENT_XCON_EIT_NEW_EVENT:
			case E_PSC_EVENT_XCON_EIT_STATE_CHANGED:
                stat = PscRcmHandleEITStateChanged (pEventData);
				break;
			case  E_PSC_EVENT_LIVE_STOPPING:
                stat = PscRcmHandleLiveStopping (pEventData);
				break;
			case  E_PSC_EVENT_RECORD_STOPPING:
                stat = PscRcmHandleRecordStopping (pEventData);
				break;
			case  E_PSC_EVENT_RECORD_ENDED:
                stat = PscRcmHandleRecordEnded (pEventData);
				break;
			default:
				break;
  		} /* switch */
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_ReceiveMsg (_in_  XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC("PSC_RCM_ReceiveMsg")

  	XSTATUS	stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;


	/* not handeling msgs after termination */
	if (PscRcmIsTerminated == XTRUE) {
		XDEBUG_LOW_REPORT_1(0u,"PSC_RCM received Message after terminating. type = %d", pMsg -> PSC_RCM_MSG_TYPE);
		return stat;
	}

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}

	/* dispatch message to the appropriate function according to the msg type */
	if (stat == X_OK) {
  		switch (pMsg -> PSC_RCM_MSG_TYPE) {
			case E_PSC_RCM_MSG_TYPE_RECORD_STATES_UPDATE:
				stat = PscRcmUpdateRecordStates ();
				break;
			case E_PSC_RCM_MSG_TYPE_RCM_CALLBACK:
                	stat = PscRcmHandleRcmCallback (
						(PSC_RCM_NOTIFICATION_TYPE) (pMsg -> PSC_RCM_MSG_CALLBACK_TYPE),
						(XULONG) (pMsg -> PSC_RCM_MSG_PAYLOAD_ID));
				break;
			case E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_OUT_OF_SPACE:
				stat = PscRcmNotifyDiskOutOfSpace();
				break;
			case E_PSC_NOTIFY_INTERNAL_DISK_QUOTA_OUT_OF_SPACE:
				stat = PscRcmNotifyQuotaOutOfSpace (pMsg -> MSG_XQUOTA_PART);
				break;
			default:
				XDEBUG_ASSERT_ZERO ("Unknown message type");
				break;
  		}
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

  	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_CreateRecordJob( _in_ XPROGRAM_ID prog_id, _out_ PSC_RCM_JOB_HANDLE *pJob_handle)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_CreateRecordJob")

    XSTATUS stat = X_OK;
    XSTATUS params_stat = X_ERROR;
  	XSTATUS	lock_stat = X_ERROR;
    XSTATUS mw_frontend_stat = X_ERROR;
	RCM_CLIENT_HANDLE rcm_client_handle = RCM_CLIENT_HANDLE_ILLEGAL;    /* rcm client handle for adding the job */
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;  /* the newly created rcm job handle */
	RCM_JOB_PARAMS_HANDLE job_params_handle;
    XFRONTEND_TYPE           frontend_type;
    XLOCATOR locator;
    XLOCATOR_EVENT locator_event;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS cat_lock_stat = X_OK;
    XPROGHANDLE prog_handle;
    XUCHAR locator_string [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    *pJob_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}

	/* Check if the PSC RCM initialized job creation process */
	/* if it is initialized already, PSC RCM will handle job creation */
	/* This API is called from CATALOG_actualAddItem also. When moving reminder booked in zapper mode  */
	/* to PVR mode entry will be created in catalog. That time duplication of rcm job is avoided */
	/* PSC RCM init programs will not overlap with CATALOG_actualAddItem because both the functions */
	/* are protected with catalog lock */
	if(stat == X_OK)
	{
		if(PscRcmProgramsInitialized == XFALSE)
		{
			XDEBUG_LOW_REPORT_1( 0u, "CreateJob is called for program %d. But ignored since PSC_RCM not intialized", prog_id );
			stat = XSTATUS_NOT_INITIALIZED;
		}
	}



	/* update the record state before adding the job to give the rcm correct data to start with */
	if (stat == X_OK) {
		stat = PscRcmUpdateProgramRecordState(prog_id);
	}



	/* retrieve rcm client handle*/
	if (stat == X_OK) {
		stat = PscRcmGetRcmClient (&rcm_client_handle);
	}



	/* create the job in the rcm */
	if (stat == X_OK) {
		stat = RCM_CreateJobParams( &job_params_handle );
		params_stat = stat;
	}



	if (stat == X_OK) {
		stat = RCM_SetJobType( job_params_handle, E_RCM_JOB_TYPE_RECORDING );
	}


	if (stat == X_OK) {
		stat = RCM_SetJobProgId( job_params_handle, prog_id );
	}


	if (stat == X_OK) {
		stat = RCM_SetJobClientHandle( job_params_handle, rcm_client_handle );
	}


	if (stat == X_OK) {
        stat = PscRcmGetEventRef (prog_id,&locator_event);
    }

    if(stat == X_OK){

        XMW_LOCATOR_MakeFromLocatorEvent(&locator_event, &locator);
    }


    if(stat == X_OK){
        mw_frontend_stat = XMW_LOCATOR_GetFrontEndType (&locator, &frontend_type);
    }
    if (stat == X_OK) {
		stat = TYPE2STR_Xlocator (&locator, locator_string);
	}
    XDEBUG_LOW_REPORT_3(0u," prog_id = %d, Locator = %s, frontend type = %d",prog_id,locator_string,frontend_type);

    if(mw_frontend_stat != X_OK && stat == X_OK)
    {
        stat = PscRcmGetCatalogHandle (&cat_handle);


        if (stat == X_OK)
        {
            cat_lock_stat = XCATALOG_Lock (cat_handle);
            stat = cat_lock_stat;
        }
        if (stat == X_OK)
        {
            stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);


        }
        if(stat == X_OK)
        {
            if((EVENT_IsPast(cat_handle,prog_handle)))
            {
                frontend_type = XSATELLITE_FRONTEND ;
                stat = X_OK;

            }
            else
            {

                XDEBUG_LOW_REPORT_0(0u,"Retrieving front end type failed for some valid event\n");
            }

        }
        if (cat_lock_stat == X_OK)
        {
            XCATALOG_Unlock (cat_handle);
        }
    }





    if (stat == X_OK){
        XDEBUG_LOW_REPORT_2(0u," prog_id = %d, Setting front end type %d", prog_id, frontend_type );
        stat =  RCM_SetFrontEndType( job_params_handle,frontend_type );
        }


	if (stat == X_OK) {
		stat = RCM_CreateJobWithParams( job_params_handle, &rcm_job_handle );
		XDEBUG_LOW_REPORT_2(0u,"After calling RCM_CreateJobWithParams rcm_job_handle = 0x%x stat = 0x%x\n", rcm_job_handle, stat);
	}




	if (params_stat == X_OK) {
		stat = RCM_ReleaseJobParams( job_params_handle );
	}


	/* retrieve psc_rcm handle */
	if (stat == X_OK) {
		stat = PscRcmGetHandle (rcm_job_handle, pJob_handle);
	}


	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. prog_id = %d, pJob_handle = 0x%x, stat = 0x%x\n", prog_id, *pJob_handle, stat);
	return stat;
}

#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_CreateCstreamingJob( _in_ XPROGRAM_ID prog_id, _out_ PSC_RCM_JOB_HANDLE *pJob_handle)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_CreateCstreamingJob")

    XSTATUS stat = X_OK;
    XSTATUS params_stat = X_ERROR;
  	XSTATUS	lock_stat = X_ERROR;
	RCM_CLIENT_HANDLE rcm_client_handle = RCM_CLIENT_HANDLE_ILLEGAL;    /* rcm client handle for adding the job */
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;  /* the newly created rcm job handle */
	RCM_JOB_PARAMS_HANDLE job_params_handle;
    *pJob_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}

	/* retrieve rcm client handle*/
	if (stat == X_OK) {
		stat = PscRcmGetRcmClient (&rcm_client_handle);
	}

	/* create the job in the rcm */
	if (stat == X_OK) {
		stat = RCM_CreateJobParams( &job_params_handle );
		params_stat = stat;
	}

	if (stat == X_OK) {
		stat = RCM_SetJobType( job_params_handle, E_RCM_JOB_TYPE_CONTENT_STREAM);
	}

	if (stat == X_OK) {
		stat = RCM_SetJobProgId( job_params_handle, prog_id );
	}

	if (stat == X_OK) {
		stat = RCM_SetJobClientHandle( job_params_handle, rcm_client_handle );
	}

	if (stat == X_OK) {
		stat = RCM_CreateJobWithParams( job_params_handle, &rcm_job_handle );
		XDEBUG_LOW_REPORT_2(0u,"After calling RCM_CreateJobWithParams rcm_job_handle = 0x%x stat = 0x%x\n", rcm_job_handle, stat);
	}

	if (params_stat == X_OK) {
		stat = RCM_ReleaseJobParams( job_params_handle );
	}

	/* retrieve psc_rcm handle */
	if (stat == X_OK) {
		stat = PscRcmGetHandle (rcm_job_handle, pJob_handle);
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. prog_id = %d, pJob_handle = 0x%x, stat = 0x%x\n", prog_id, *pJob_handle, stat);
	return stat;
}

#endif

#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_CreateTranscodeJob( _in_ XPROGRAM_ID prog_id, _out_ PSC_RCM_JOB_HANDLE *pJob_handle)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_CreateTranscodeJob")

    XSTATUS stat = X_OK;
    XSTATUS params_stat = X_ERROR;
  	XSTATUS	lock_stat = X_ERROR;
	RCM_CLIENT_HANDLE rcm_client_handle = RCM_CLIENT_HANDLE_ILLEGAL;    /* rcm client handle for adding the job */
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;  /* the newly created rcm job handle */
	RCM_JOB_PARAMS_HANDLE job_params_handle;
    *pJob_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}

	/* retrieve rcm client handle*/
	if (stat == X_OK) {
		stat = PscRcmGetRcmClient (&rcm_client_handle);
	}

	/* create the job in the rcm */
	if (stat == X_OK) {
		stat = RCM_CreateJobParams( &job_params_handle );
		params_stat = stat;
	}

	if (stat == X_OK) {
		stat = RCM_SetJobType( job_params_handle, E_RCM_JOB_TYPE_TRANSCODE);
	}

	if (stat == X_OK) {
		stat = RCM_SetJobProgId( job_params_handle, prog_id );
	}

	if (stat == X_OK) {
		stat = RCM_SetJobClientHandle( job_params_handle, rcm_client_handle );
	}

	if (stat == X_OK) {
		stat = RCM_CreateJobWithParams( job_params_handle, &rcm_job_handle );
		XDEBUG_LOW_REPORT_2(0u,"After calling RCM_CreateJobWithParams rcm_job_handle = 0x%x stat = 0x%x\n", rcm_job_handle, stat);
	}

	if (params_stat == X_OK) {
		stat = RCM_ReleaseJobParams( job_params_handle );
	}

	/* retrieve psc_rcm handle */
	if (stat == X_OK) {
		stat = PscRcmGetHandle (rcm_job_handle, pJob_handle);
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. prog_id = %d, pJob_handle = 0x%x, stat = 0x%x\n", prog_id, *pJob_handle, stat);
	return stat;
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_CreateLiveJob( _in_ LIVE_HANDLE live_handle, _out_ PSC_RCM_JOB_HANDLE *pJob_handle)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_CreateLiveJob")

    XSTATUS stat = X_OK;
    XSTATUS params_stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	RCM_CLIENT_HANDLE rcm_client_handle = RCM_CLIENT_HANDLE_ILLEGAL; /* rcm client handle for adding the job */
	XLOCATOR			live_src; /* current live source locator */
    XLOCATOR			live_dest; /* current live destination locator */
    XPVR_LIVE_CONFIG	live_config; /* current live configuration params */
	XBOOL		       	is_running_priority_valid;
    E_JOB_PRIORITY     	running_priority;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;  /* the newly created rcm job handle */
	RCM_JOB_PARAMS_HANDLE  job_params_handle;  /* parameters of the live job to be created */
    XFRONTEND_TYPE           frontend_type;
#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
    XUCHAR live_src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";	/* string representing live source locator*/
    XUCHAR live_dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";	/* string representing live destination locator */
#endif /* XDEBUG_LEVEL_LOW_REPORT_ENABLED */
	XULONG 				live_type = XPVR_LIVE_TYPE_MAIN;
	XULONG				rcm_live_type = E_RCM_LIVEJOB_TYPE_MAIN;
	XDATA				rcm_live_type_param;

	E_RCM_LIVE_PLAY_TYPE live_job_play_type = E_RCM_LIVE_PLAY_TYPE_NORMAL_LIVE  ;

    *pJob_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* retrieve rcm client handle*/
	if (stat == X_OK) {
		stat = PscRcmGetRcmClient (&rcm_client_handle);
	}
	/* retrieve live data */
	if (stat == X_OK) {
		stat = LIVE_GetInfo( live_handle, &live_src, &live_dest, &live_config,
							&is_running_priority_valid, &running_priority,&live_type );
	}
	/* create the job in the rcm */
	if (stat == X_OK) {
		stat = RCM_CreateJobParams( &job_params_handle );
		params_stat = stat;
	}
	if (stat == X_OK) {
		stat = RCM_SetJobType( job_params_handle, E_RCM_JOB_TYPE_LIVE );
	}
	if (stat == X_OK) {
		stat = RCM_SetJobSourceLocator( job_params_handle, &live_src );
	}
	if (stat == X_OK) {
		stat = RCM_SetJobDestLocator( job_params_handle, &live_dest );
	}
	if (stat == X_OK) {
		stat = RCM_SetJobStrategy( job_params_handle, live_config.strategy );
	}

    if(stat == X_OK){
  stat =  XMW_LOCATOR_GetFrontEndType (&live_src, &frontend_type);

    }

    if (stat == X_OK){
        stat =  RCM_SetFrontEndType( job_params_handle,frontend_type );
        }
	if (stat == X_OK) {
		stat = RCM_SetJobPriorityBefore( job_params_handle, (E_JOB_PRIORITY)live_config.priority );
	}
	if (stat == X_OK) {
		stat = RCM_SetJobPriorityAfter( job_params_handle,
					( XTRUE == is_running_priority_valid ) ? running_priority : E_JOB_PRIORITY_INVALID );
	}
	if (stat == X_OK) {
		stat = RCM_SetHostId( job_params_handle, RCM_SINGLE_HOST );
		if (stat == X_OK) {
			stat = RCM_SetJobSpecificTuner( job_params_handle, live_config.specific_physical_tuner );
		}
	}
	if (stat == X_OK) {
		stat = RCM_SetJobClientHandle( job_params_handle, rcm_client_handle );
		}
	if (stat == X_OK) {
      if(live_type == XPVR_LIVE_TYPE_RB)
	  {
    	live_job_play_type = E_RCM_LIVE_PLAY_TYPE_PAUSE_LIVE  ;
	  }
 	  stat = RCM_SetLivePlayType( job_params_handle,live_job_play_type);
	}

#if defined (XTVSER_FEATURE_FCZ) || defined (FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING)
    if(stat == X_OK)
    {
       switch(live_type)
	  {
		case XPVR_LIVE_TYPE_UNDEF:
       	case XPVR_LIVE_TYPE_MAIN:
			rcm_live_type = E_RCM_LIVEJOB_TYPE_MAIN;
			break;

		case XPVR_LIVE_TYPE_PIP:
			rcm_live_type = E_RCM_LIVEJOB_TYPE_PIP;
			break;

		case XPVR_LIVE_TYPE_FCZ:
			rcm_live_type = E_RCM_LIVEJOB_TYPE_FCZ;
			break;
	  }

	   rcm_live_type_param.data = &rcm_live_type;
	   rcm_live_type_param.length = sizeof(rcm_live_type);

		XDEBUG_LOW_REPORT_1(0u,"livejob type %d\n", rcm_live_type);

	   stat = RCM_SetJobCreationParam(job_params_handle, E_RCM_JOB_CREATION_PARAM_LIVEJOB_TYPE, &rcm_live_type_param);
	}
#endif /*XTVSER_FEATURE_FCZ OR FEATURE_EXCLUDE_PIP_LIVE_FROM_MONITORING_AND_SHARING*/

	if (stat == X_OK) {
		stat = RCM_CreateJobWithParams( job_params_handle, &rcm_job_handle );
		XDEBUG_LOW_REPORT_2(0u,"After calling RCM_CreateJobWithParams rcm_job_handle = 0x%x stat = 0x%x\n", rcm_job_handle, stat);
		}
	if (params_stat == X_OK) {
		stat = RCM_ReleaseJobParams( job_params_handle );
	}
	/* retrieve psc_rcm handle */
	if (stat == X_OK) {
		stat = PscRcmGetHandle (rcm_job_handle, pJob_handle);
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
	/* generate strings representing locators for debug output */
	if (stat == X_OK) {
		stat = TYPE2STR_Xlocator (&live_src, live_src_str);
	}
	if (stat == X_OK) {
		stat = TYPE2STR_Xlocator (&live_dest, live_dest_str);
	}
#endif /* XDEBUG_LEVEL_LOW_REPORT_ENABLED */

	/*if changed to LOW_REPORT, change #ifdefs too*/

#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
	XDEBUG_LOW_REPORT_7(0u,
		"finished. live_src = [%s], live_dest = [%s], strategy = 0x%x, priority = %d, tuner = %d, pJob_handle = 0x%x, stat = 0x%x\n",
		live_src_str, live_dest_str, live_config.strategy, live_config.priority, live_config.specific_physical_tuner,
		*pJob_handle, stat);
#endif

	return stat;
}

/*===========================================================================*/
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS PSC_RCM_CreateRBStreamingJob(
							_in_ XLOCATOR				*psrclocator,
							_in_ XLOCATOR 				*pdstlocator,
							_in_ XFRONTEND_TYPE  		frontend_type,
							_out_ PSC_RCM_JOB_HANDLE 	*pJob_handle)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_CreateRBStreamingJob")

    XSTATUS stat = X_OK;
    XSTATUS params_stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	RCM_CLIENT_HANDLE rcm_client_handle = RCM_CLIENT_HANDLE_ILLEGAL; /* rcm client handle for adding the job */
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;  /* the newly created rcm job handle */
	RCM_JOB_PARAMS_HANDLE  job_params_handle;  /* parameters of the live job to be created */
#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
    XUCHAR live_src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";	/* string representing live source locator*/
    XUCHAR live_dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";	/* string representing live destination locator */
#endif /* XDEBUG_LEVEL_LOW_REPORT_ENABLED */
	XDATA 					streaming_type_param;
	RCM_STREAMING_TYPE		rcm_streaming_type=E_RCM_STREAMING_TYPE_ENCODED_LIVE;
	*pJob_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* retrieve rcm client handle*/
	if (stat == X_OK) {
		stat = PscRcmGetRcmClient (&rcm_client_handle);
	}

	/* create the job in the rcm */
	if (stat == X_OK) {
		stat = RCM_CreateJobParams( &job_params_handle );
		params_stat = stat;
	}

	/* Step 1: Job type */
	if (stat == X_OK) {
		stat = RCM_SetJobType( job_params_handle, E_RCM_JOB_TYPE_STREAMING );
	}

	/* Step 2: Src locator */
	if (stat == X_OK) {
		stat = RCM_SetJobSourceLocator( job_params_handle, psrclocator );
	}

	/* Step 3: Dest locator */
	if (stat == X_OK) {
		stat = RCM_SetJobDestLocator( job_params_handle, pdstlocator );
	}

	/* Step 4: Streamign type */
	streaming_type_param.data = &rcm_streaming_type;
	streaming_type_param.length = sizeof(RCM_STREAMING_TYPE);

	if(stat == X_OK)
{
		stat = RCM_SetJobCreationParam(job_params_handle, E_RCM_JOB_CREATION_PARAM_STREAMING_TYPE, &streaming_type_param );
	}

	/* Step 5: Front end type */
    if (stat == X_OK){
        stat =  RCM_SetFrontEndType( job_params_handle,frontend_type );
    }


	/* Step 6: Create job */
	if (stat == X_OK) {
		stat = RCM_CreateJobWithParams( job_params_handle, &rcm_job_handle );
		XDEBUG_LOW_REPORT_2(0u,"After calling RCM_CreateJobWithParams rcm_job_handle = 0x%x stat = 0x%x\n", rcm_job_handle, stat);
	}

	/* Step 7: Free job params */
	if (params_stat == X_OK) {
		stat = RCM_ReleaseJobParams( job_params_handle );
	}

	/* retrieve psc_rcm handle */
	if (stat == X_OK) {
		stat = PscRcmGetHandle (rcm_job_handle, pJob_handle);
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
	/* generate strings representing locators for debug output */
	if (stat == X_OK) {
		stat = TYPE2STR_Xlocator (psrclocator, live_src_str);
	}
	if (stat == X_OK) {
		stat = TYPE2STR_Xlocator (pdstlocator, live_dest_str);
	}
#endif /* XDEBUG_LEVEL_LOW_REPORT_ENABLED */

#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
	/*if changed to LOW_REPORT, change #ifdefs too*/
	XDEBUG_LOW_REPORT_4(0u,
		"finished. livestreaming_src = [%s], livestreaming_dest = [%s], pJob_handle = 0x%x, stat = 0x%x\n",
		live_src_str, live_dest_str, *pJob_handle, stat);
#endif

	return stat;
}
#endif

PUBFUNC XSTATUS PSC_RCM_CreateLiveHttpStreamingJob(
                            _in_ XLOCATOR               *psrclocator,
                            _in_ XLOCATOR               *pdstlocator,
                            _in_ XFRONTEND_TYPE         frontend_type,
                            _out_ PSC_RCM_JOB_HANDLE    *pJob_handle)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_CreateLiveHttpStreamingJob")

    XSTATUS stat = X_OK;
    XSTATUS params_stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    RCM_CLIENT_HANDLE rcm_client_handle = RCM_CLIENT_HANDLE_ILLEGAL; /* rcm client handle for adding the job */
    XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;  /* the newly created rcm job handle */
    RCM_JOB_PARAMS_HANDLE  job_params_handle;  /* parameters of the live job to be created */
#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
    XUCHAR live_src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";  /* string representing live source locator*/
    XUCHAR live_dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = ""; /* string representing live destination locator */
#endif /* XDEBUG_LEVEL_LOW_REPORT_ENABLED */
    XDATA                   streaming_type_param;
    RCM_STREAMING_TYPE      rcm_streaming_type=E_RCM_STREAMING_TYPE_RAW_LIVE;
    *pJob_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;

    /* lock the psc_rcm module data */
    if (stat == X_OK) {
        lock_stat = PscRcmLock ();
        stat = lock_stat;
    }
    /* retrieve rcm client handle*/
    if (stat == X_OK) {
        stat = PscRcmGetRcmClient (&rcm_client_handle);
    }

    /* create the job in the rcm */
    if (stat == X_OK) {
        stat = RCM_CreateJobParams( &job_params_handle );
        params_stat = stat;
    }

    /* Step 1: Job type */
    if (stat == X_OK) {
        stat = RCM_SetJobType( job_params_handle, E_RCM_JOB_TYPE_STREAMING );
    }

    /* Step 2: Src locator */
    if (stat == X_OK) {
        stat = RCM_SetJobSourceLocator( job_params_handle, psrclocator );
    }

    /* Step 3: Dest locator */
    if (stat == X_OK) {
        stat = RCM_SetJobDestLocator( job_params_handle, pdstlocator );
    }

    /* Step 4: Streamign type */
    streaming_type_param.data = (XUCHAR *)&rcm_streaming_type;
    streaming_type_param.length = sizeof(RCM_STREAMING_TYPE);

    if(stat == X_OK)
{
        stat = RCM_SetJobCreationParam(job_params_handle, E_RCM_JOB_CREATION_PARAM_STREAMING_TYPE, &streaming_type_param );
    }

    /* Step 5: Front end type */
    if (stat == X_OK){
        stat =  RCM_SetFrontEndType( job_params_handle,frontend_type );
    }


    /* Step 6: Create job */
    if (stat == X_OK) {
        stat = RCM_CreateJobWithParams( job_params_handle, &rcm_job_handle );
        XDEBUG_LOW_REPORT_2(0u,"After calling RCM_CreateJobWithParams rcm_job_handle = 0x%x stat = 0x%x\n", rcm_job_handle, stat);
    }

    /* Step 7: Free job params */
    if (params_stat == X_OK) {
        stat = RCM_ReleaseJobParams( job_params_handle );
    }

    /* retrieve psc_rcm handle */
    if (stat == X_OK) {
        stat = PscRcmGetHandle (rcm_job_handle, pJob_handle);
    }

    /* unlock the psc_rcm module data */
    if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
    }

#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
    /* generate strings representing locators for debug output */
    if (stat == X_OK) {
        stat = TYPE2STR_Xlocator (psrclocator, live_src_str);
    }
    if (stat == X_OK) {
        stat = TYPE2STR_Xlocator (pdstlocator, live_dest_str);
    }
#endif /* XDEBUG_LEVEL_LOW_REPORT_ENABLED */

    /*if changed to LOW_REPORT, change #ifdefs too*/
#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
    XDEBUG_LOW_REPORT_4(0u,
        "finished. livestreaming_src = [%s], livestreaming_dest = [%s], pJob_handle = 0x%x, stat = 0x%x\n",
        live_src_str, live_dest_str, *pJob_handle, stat);
#endif

    return stat;
}
#if 0
PUBFUNC XSTATUS PSC_RCM_CreateLiveJobForClient( _in_ LIVE_HANDLE live_handle, _out_ PSC_RCM_JOB_HANDLE *pJob_handle, XBOOL is_horizontal)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_CreateLiveJob")

    XSTATUS stat = X_OK;
    XSTATUS params_stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    RCM_CLIENT_HANDLE rcm_client_handle = RCM_CLIENT_HANDLE_ILLEGAL; /* rcm client handle for adding the job */
    XLOCATOR            live_src; /* current live source locator */
    XLOCATOR            live_dest; /* current live destination locator */
    XPVR_LIVE_CONFIG    live_config; /* current live configuration params */
    XBOOL               is_running_priority_valid;
    E_JOB_PRIORITY      running_priority;
    XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;  /* the newly created rcm job handle */
    RCM_JOB_PARAMS_HANDLE  job_params_handle;  /* parameters of the live job to be created */
    XFRONTEND_TYPE           frontend_type;
#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
    XUCHAR live_src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";  /* string representing live source locator*/
    XUCHAR live_dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = ""; /* string representing live destination locator */
#endif /* XDEBUG_LEVEL_LOW_REPORT_ENABLED */
    XULONG  live_type = XPVR_LIVE_TYPE_DEFAULT;
    E_RCM_LIVE_PLAY_TYPE live_job_type = E_RCM_LIVE_PLAY_TYPE_NORMAL_LIVE  ;

    *pJob_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;

    /* lock the psc_rcm module data */
    if (stat == X_OK) {
        lock_stat = PscRcmLock ();
        stat = lock_stat;
    }
    /* retrieve rcm client handle*/
    if (stat == X_OK) {
        stat = PscRcmGetRcmClient (&rcm_client_handle);
    }

       XDEBUG_LOW_REPORT_1(0u," is_horizontal  = %d", is_horizontal);

    /* retrieve live data */
    if (stat == X_OK)
        stat = LiveToHorizontal_GetLiveInfo( live_handle, &live_src, &live_dest, &live_config,
                            &is_running_priority_valid, &running_priority,&live_type );

    /* create the job in the rcm */
    if (stat == X_OK) {
        stat = RCM_CreateJobParams( &job_params_handle );
        params_stat = stat;
    }
    if (stat == X_OK) {
        stat = RCM_SetJobType( job_params_handle, E_RCM_JOB_TYPE_LIVE );
    }
    if (stat == X_OK) {
        stat = RCM_SetJobSourceLocator( job_params_handle, &live_src );
    }
    if (stat == X_OK) {
        stat = RCM_SetJobDestLocator( job_params_handle, &live_dest );
    }
    if(stat == X_OK){
       stat =  XMW_LOCATOR_GetFrontEndType (&live_src, &frontend_type);
    }
    if (stat == X_OK){
        stat =  RCM_SetFrontEndType( job_params_handle,frontend_type );
        }

    if (stat == X_OK) {
        stat = RCM_SetJobClientHandle( job_params_handle, rcm_client_handle );
        }
    if (stat == X_OK) {
      if(live_type == XPVR_LIVE_TYPE_REVIEW_BUFFER)
      {
        live_job_type = E_RCM_LIVE_PLAY_TYPE_PAUSE_LIVE  ;
      }
      stat = RCM_SetLivePlayType( job_params_handle,live_job_type);
    }
    if (stat == X_OK) {
        stat = RCM_CreateJobWithParams( job_params_handle, &rcm_job_handle );
        XDEBUG_LOW_REPORT_2(0u,"After calling RCM_CreateJobWithParams rcm_job_handle = "
            " 0x%x stat = 0x%x\n", rcm_job_handle, stat);
        }
    if (params_stat == X_OK) {
        stat = RCM_ReleaseJobParams( job_params_handle );
    }
    /* retrieve psc_rcm handle */
    if (stat == X_OK) {
        stat = PscRcmGetHandle (rcm_job_handle, pJob_handle);
    }

    /* unlock the psc_rcm module data */
    if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
    }

#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
    /* generate strings representing locators for debug output */
    if (stat == X_OK) {
        stat = TYPE2STR_Xlocator (&live_src, live_src_str);
    }
    if (stat == X_OK) {
        stat = TYPE2STR_Xlocator (&live_dest, live_dest_str);
    }
#endif /* XDEBUG_LEVEL_LOW_REPORT_ENABLED */

    /*if changed to LOW_REPORT, change #ifdefs too*/
    XDEBUG_LOW_REPORT_7(0u,
        "finished. live_src = [%s], live_dest = [%s], strategy = 0x%x, priority = %d, tuner = %d, pJob_handle = 0x%x, stat = 0x%x\n",
        live_src_str, live_dest_str, live_config.strategy, live_config.priority, live_config.specific_physical_tuner,
        *pJob_handle, stat);

    return stat;
}
#endif

/*===========================================================================*/
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS PSC_RCM_CreateRBJob( _in_ XPVR_RB_HANDLE rb_handle, _in_ XPVR_RB_CLIENT_PROFILE ClientProfile, _out_ PSC_RCM_JOB_HANDLE *pJob_handle)
#else
PUBFUNC XSTATUS PSC_RCM_CreateRBJob( _in_ XPVR_RB_HANDLE rb_handle, _out_ PSC_RCM_JOB_HANDLE *pJob_handle)
#endif
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_CreateRBJob")

    XSTATUS stat = X_OK;
    XSTATUS params_stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	RCM_CLIENT_HANDLE rcm_client_handle = RCM_CLIENT_HANDLE_ILLEGAL;  /* rcm client handle for adding the job */
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;    /* the newly created rcm job handle */
	RCM_JOB_PARAMS_HANDLE  job_params_handle;  /* parameters of the live job to be created */
    XFRONTEND_TYPE           frontend_type;
    XPVR_RB_HANDLE          internal_rb_handle;
     XPROGRAM_ID progId;
    XLOCATOR locator;
    XLOCATOR_EVENT locator_event;
    *pJob_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* retrieve the rcm client handle */
	if (stat == X_OK) {
		stat = PscRcmGetRcmClient (&rcm_client_handle);
	}
	/* create the job in the rcm */
	if (stat == X_OK) {
		stat = RCM_CreateJobParams( &job_params_handle );
		params_stat = stat;
	}

	/* obtain the relevant psc_rcm job handle from the RB module */
    if (stat == X_OK) {
        stat = RB_GetHandleByPvrRbHandle (rb_handle, &internal_rb_handle);
	}

	if (stat == X_OK) {
          stat = RB_GetProgram(internal_rb_handle,&progId);

    }

    if(stat == X_OK){
            stat = PscRcmGetEventRef (progId,&locator_event);
        }
    if(stat == X_OK){

        XMW_LOCATOR_MakeFromLocatorEvent(&locator_event, &locator);
    }

    if(stat == X_OK){
        stat= XMW_LOCATOR_GetFrontEndType (&locator, &frontend_type);
    }
        if (stat == X_OK){
		stat = RCM_SetJobType( job_params_handle, E_RCM_JOB_TYPE_REVIEW_BUFFER );
        }
	if (stat == X_OK) {
        stat =  RCM_SetFrontEndType( job_params_handle,frontend_type );
	}

	if (stat == X_OK) {
		stat = RCM_SetJobRbHandle( job_params_handle, rb_handle );
	}
	if (stat == X_OK) {
		stat = RCM_SetJobClientHandle( job_params_handle, rcm_client_handle );
	}
	if (stat == X_OK) {
		stat = RCM_CreateJobWithParams( job_params_handle, &rcm_job_handle );
		XDEBUG_LOW_REPORT_2(0u,"After calling RCM_CreateJobWithParams rcm_job_handle = 0x%x stat = 0x%x\n", rcm_job_handle, stat);
	}
	if (params_stat == X_OK) {
		stat = RCM_ReleaseJobParams( job_params_handle );
	}
	/* retrieve psc_rcm handle */
	if (stat == X_OK) {
		stat = PscRcmGetHandle (rcm_job_handle, pJob_handle);
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. rb_handle = %d, pJob_handle = 0x%x, stat = 0x%x\n", rb_handle, *pJob_handle, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_CreateDTuneJob( _in_ DTUNE_HANDLE hDTune, _out_ PSC_RCM_JOB_HANDLE *pJob_handle)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_CreateDTuneJob")

    XSTATUS				stat = X_OK;
    XSTATUS					params_stat = X_OK;
  	XSTATUS				lock_stat = X_ERROR;
	RCM_CLIENT_HANDLE	rcm_client_handle = RCM_CLIENT_HANDLE_ILLEGAL;  /* rcm client handle for adding the job */
	XRCM_JOB_HANDLE		rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;    /* the newly created rcm job handle */
	XLOCATOR			*pSrc;
	size_t				size;
	E_JOB_PRIORITY	priority;
	RCM_JOB_PARAMS_HANDLE  job_params_handle;  /* parameters of the live job to be created */

	*pJob_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* retrieve the rcm client handle */
	if (stat == X_OK) {
		stat = PscRcmGetRcmClient (&rcm_client_handle);
	}
	/* retrieve DTune data */
	if( stat == X_OK )
	{
		size = sizeof(XLOCATOR*);
		stat = DTUNE_GetInfo( hDTune, E_DTUNE_GET_PSOURCE, &size, &pSrc );
	}
	if( stat == X_OK )
	{
		size = sizeof(E_JOB_PRIORITY);
		stat = DTUNE_GetInfo( hDTune, E_DTUNE_GET_PRIORITY, &size, &priority );
	}
	/* create the job in the rcm */
	if (stat == X_OK) {
		stat = RCM_CreateJobParams( &job_params_handle );
		params_stat = stat;
	}
	if (stat == X_OK) {
		stat = RCM_SetJobType( job_params_handle, E_RCM_JOB_TYPE_DATA_ACQUISITION );
	}
	if (stat == X_OK) {
		stat = RCM_SetJobSourceLocator( job_params_handle, pSrc );
	}
	if (stat == X_OK) {
		stat = RCM_SetJobPriorityBefore( job_params_handle, priority );
	}
	if (stat == X_OK) {
		stat = RCM_SetJobClientHandle( job_params_handle, rcm_client_handle );
	}
	if (stat == X_OK) {
		stat = RCM_CreateJobWithParams( job_params_handle, &rcm_job_handle );
		XDEBUG_LOW_REPORT_2(0u,"After calling RCM_CreateJobWithParams rcm_job_handle = 0x%x stat = 0x%x\n", rcm_job_handle, stat);
	}
	if (params_stat == X_OK) {
		stat = RCM_ReleaseJobParams( job_params_handle );
	}
	/* retrieve psc_rcm handle */
	if (stat == X_OK) {
		stat = PscRcmGetHandle (rcm_job_handle, pJob_handle);
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. hDTune = %d, pJob_handle = 0x%x, stat = 0x%x\n", hDTune, *pJob_handle, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_DestroyJob( _in_ PSC_RCM_JOB_HANDLE job_handle)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_DestroyJob")

    XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;   /* the rcm job handle corresponding to the given handle */

    /* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* get matching rcm handle */
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
	}
	/* call rcm to destroy the job */
	if (stat == X_OK) {
		stat = RCM_DestroyJob (rcm_job_handle);
		XDEBUG_LOW_REPORT_2(0u,"After calling RCM_DestroyJob with rcm_job_handle = 0x%x, stat = 0x%x\n", rcm_job_handle, stat);
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_2(0u,"finished. job_handle = 0x%x, stat = 0x%x\n", job_handle, stat);
	return stat;
}


#ifdef XTVSER_FEATURE_SAFE_REMOVAL
/*Destroy the PSC_RCM jobs created for recordings  here*/
XSTATUS PSC_RCM_FreeRecordJobs(void)
{

	XULONG  NumEntries = 0;
        int     i=0;
	XULONG progID =0;

	PSC_RCM_JOB_HANDLE pJob_handle;

	XPROGHANDLE prog_handle ;

	XSTATUS stat = X_OK;

    XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;

	/* If job handles/programs are not initialized, just return OK */
	if(PscRcmProgramsInitialized == XFALSE)
	{
		return X_OK;
	}

    stat = PscRcmGetCatalogHandle (&catalog_handle);

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(catalog_handle,&NumEntries);

    for(i=0;i<NumEntries;i++)
    {

          stat =  XCATALOG_GetItem (catalog_handle, &prog_handle, i);
          if(stat == X_OK)
            stat = XCATALOG_GetPropNumber( catalog_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_ID,&progID);
          if (stat == X_OK && (progID != XPROGRAM_ID_ILLEGAL))
          {
                  stat = PSC_RCM_FindRecordJobByProgId(progID, &pJob_handle);

                  if (stat == X_OK)
                  {
                           stat = PSC_RCM_DestroyJob(pJob_handle);
                  }


           }

    }

    return stat;


}
#endif

/*===========================================================================*/

XSTATUS PSC_RCM_TransferJobOwnership(_in_ XRCM_JOB_HANDLE job_handle, _out_ PSC_RCM_JOB_HANDLE *pNew_PscRcm_job_handle)
{
	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XRCM_JOB_HANDLE	new_job_handle = XRCM_JOB_HANDLE_ILLEGAL;

   	/* lock the psc_rcm module data */
	if (stat == X_OK) {
		lock_stat = PscRcmLock ();
		stat = lock_stat;
	}

	if (stat == X_OK)  {
		stat = RCM_TransferOwnership(job_handle, PscRcmClientHandle, &new_job_handle);
	}

	if (stat == X_OK) {
		stat = PscRcmGetHandle (new_job_handle, pNew_PscRcm_job_handle);
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
       	lock_stat = PscRcmUnlock ();
	}
	return stat;
}

/*===========================================================================*/
XSTATUS PSC_RCM_AssignTuner( _in_ PSC_RCM_JOB_HANDLE job_handle,
             				_out_ XCONNID *pXconn_id, _out_ XBOOL *pIs_wait )
{

	XDEBUG_DEFINE_FUNC("PSC_RCM_AssignTuner")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;  /* the rcm job handle of the given job */
	RCM_RESOURCE_USES_ASSIGNMENT_SET resources_allocated;  /* the set of resources allocated to the job by the rcm */
	RCM_ASSIGNMENT_REQUEST_STATUS rcm_request_status = E_RCM_ASSIGNMENT_REQUEST_STATUS_UNDEF; /* status returned by assignment request */
    RCM_JOB_FAIL_REASON_INFO  failure_info;    /* information regarding denial in case tuner allocation failed for the job */
	RCM_JOB_INFO job_info;  /* information about the job from the rcm */
    XBOOL is_tuner_assigned = XFALSE;  /* whether tuner was assigned for the job */
    XBOOL is_tuner_pending = XFALSE;  /* whether tuner is pending for the job */
    XRECORD_REASON conf_reason = E_XREC_ERR_REASON_OK; /* the reason to be stored in the catalog in case the request was denied */
	int i = 0;

	*pXconn_id = E_XCONNID_UNDEF;
	*pIs_wait = XTRUE;
	resources_allocated.num_assignments = 0;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* retrieve the matching rcm job handle for the given gob */
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
	}
	/* get rcm information regarding the job */
	if (stat == X_OK) {
		stat = RCM_GetJobInfo (rcm_job_handle, &job_info);
	}
	/* make sure that program is in legal record state */
	if ((stat == X_OK) && (job_info.job_type == E_RCM_JOB_TYPE_RECORDING)) {
		stat = PscRcmCheckSetLegalRecordState (job_info.specific_info.recording_info.prog_id);
	}


	XDEBUG_LOW_REPORT_2 (0u, "Trying to allocate resoruce for job 0x%08x stat:%d", rcm_job_handle, stat );
	/* request rcm to assign resources for the job */
	if (stat == X_OK) {
        stat = RCM_AssignJobResources (rcm_job_handle, &resources_allocated, &rcm_request_status, &failure_info);
        XDEBUG_LOW_REPORT_3(0u,"After calling RCM_AssignJobResources: rcm_job_handle = 0x%x, rcm_request_status = %d, stat = 0x%x\n",
						rcm_job_handle, rcm_request_status, stat);
		if (stat == X_OK && rcm_request_status == E_RCM_ASSIGNMENT_REQUEST_STATUS_RELEASING_JOB) {
			stat = PSC_RCM_ERR_RELEASING;
			XDEBUG_LOW_REPORT_0(0u,"Allocation refused since RCM already requested job to be released.\n");
		}
	}
    /* check whether tuner was allocated, and in which state */
    if (stat == X_OK) {
        for (i = 0; i < resources_allocated.num_assignments; i++) {
            if (((resources_allocated.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_TUNER) != 0) &&
				(resources_allocated.resource_assignments[i].use_assignments[0].resource_use.use_type == E_RCM_USE_TYPE_TUNER_TRIVIAL)) {

                if (resources_allocated.resource_assignments[i].use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED) {
                    is_tuner_assigned = XTRUE;
                } else if (resources_allocated.resource_assignments[i].use_assignments[0].state == E_RCM_USE_ASSIGNMENT_STATE_PENDING) {
                    is_tuner_pending = XTRUE;
                }
                break;
            }
        }
    }

    if  ((stat == X_OK) && ((is_tuner_assigned == XTRUE) || (is_tuner_pending == XTRUE))) {
    	/* retrieve the con id matching the assigned or pending tuner */
        stat = RCM_JobGetConId (rcm_job_handle, pXconn_id);
	}
    /* handle the rcm results according to job type */
    if  ((stat == X_OK) && (is_tuner_assigned == XTRUE)) {
		*pIs_wait = XFALSE;
    } else if ((stat == X_OK) &&
				( ( (job_info.job_type != E_RCM_JOB_TYPE_LIVE)&&
					(job_info.job_type != E_RCM_JOB_TYPE_DATA_ACQUISITION))
						|| (is_tuner_pending == XFALSE))) {
		/* a live job is allowed to continue in pending mode, but other jobs don't */
		/* for recording job, store the denial reason in the catalog */
		if ((job_info.job_type == E_RCM_JOB_TYPE_RECORDING) && (rcm_request_status == E_RCM_ASSIGNMENT_REQUEST_STATUS_FAIL)) {
			stat = PscRcmConvertReason (&failure_info, &conf_reason);
			if (stat == X_OK) {
				stat = PscRcmUpdateRecordReasons (job_info.specific_info.recording_info.prog_id,
													conf_reason, failure_info.num_jobs, failure_info.job);
			}
		}
		else if (job_info.job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER) {
			stat = PscRcmConvertReason (&failure_info, &conf_reason);
		}
		if (stat == X_OK) {
			if ((job_info.job_type == E_RCM_JOB_TYPE_RECORDING || job_info.job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER) && (conf_reason == E_XREC_ERR_REASON_NO_DISK)) {
				/* For a recording job - if there is no disk on start time, return that there is no disk. RCM will return error
				 if according to job requirements you need a disk. */
				stat = PSC_RCM_ERR_NO_DISK;
			} else {
			   stat = XSTATUS_TUNER_CONFLICT;

			}
		}
	}
	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	for (i = 0; i < resources_allocated.num_assignments; ++i)
	{
		XDEBUG_LOW_REPORT_2(0u,"Resource Type %d instance id %d",
			resources_allocated.resource_assignments[i].resource_identifier.resource_type,
			resources_allocated.resource_assignments[i].resource_identifier.instance_id);
	}

	stat = (PSC_RCM_ERR_NO_DISK == stat) ? XSTATUS_DISK_FULL : stat;

	XDEBUG_LOW_REPORT_6(0u,"finished. job_handle = 0x%x, *pXconn_id = %d (%s), is_tuner_assigned = %d, is_tuner_pending = %d, stat = 0x%x\n",
						job_handle, *pXconn_id, TYPE2STR_XConnID(*pXconn_id), is_tuner_assigned,
                        is_tuner_pending, stat);
	return stat;
}




#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT

/*===========================================================================*/
XSTATUS PSC_RCM_AssignTranscodeResources( _in_ PSC_RCM_JOB_HANDLE job_handle,_out_ XCONNID *pXconn_id,_out_ XQUOTA_PART_HANDLE *pPart_handle)
{

	XDEBUG_DEFINE_FUNC("PSC_RCM_AssignTranscodeResources")

	XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;  /* the rcm job handle of the given job */
	RCM_RESOURCE_USES_ASSIGNMENT_SET resources_allocated;  /* the set of resources allocated to the job by the rcm */
	RCM_ASSIGNMENT_REQUEST_STATUS rcm_request_status = E_RCM_ASSIGNMENT_REQUEST_STATUS_UNDEF; /* status returned by assignment request */
    RCM_JOB_FAIL_REASON_INFO  failure_info;    /* information regarding denial in case  allocation failed for the job */
    XRECORD_REASON conf_reason = E_XREC_ERR_REASON_OK; /* the reason to be stored in the catalog in case the request was denied */
	int i = 0;
	int j = 0;

	*pXconn_id = E_XCONNID_UNDEF;
	resources_allocated.num_assignments = 0;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* retrieve the matching rcm job handle for the given gob */
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);

	}

	/* request rcm to assign resources for the job */
	if (stat == X_OK) {
        stat = RCM_AssignJobResources (rcm_job_handle, &resources_allocated, &rcm_request_status, &failure_info);
        XDEBUG_LOW_REPORT_3(0u,"After calling RCM_AssignJobResources: rcm_job_handle = 0x%x, rcm_request_status = %d, stat = 0x%x\n",
						rcm_job_handle, rcm_request_status, stat);
	}

    if (stat == X_OK) {
		if(rcm_request_status == E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS)
		{
	    	/* retrieve the con id matching the assigned decoder */
	        stat = RCM_JobGetConId (rcm_job_handle, pXconn_id);
			XDEBUG_LOW_REPORT_2(0u,"RCM_JobGetConId return Xconn_id = %d, stat = 0x%x\n", *pXconn_id, stat);
			if (stat == X_OK) {
				for (i = 0; i < resources_allocated.num_assignments; i++) {
					if ((resources_allocated.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_DISK) != 0) {
						for ( j = 0; j < resources_allocated.resource_assignments[i].num_uses; j++) {
							if ((resources_allocated.resource_assignments[i].use_assignments[j].resource_use.use_type ==
									E_RCM_USE_TYPE_DISK_RESERVATION) &&
								(resources_allocated.resource_assignments[i].use_assignments[j].state ==
									E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED)) {
					            stat = RCM_GetDiskQuotaPartId (resources_allocated.resource_assignments[i].resource_identifier.instance_id,
					                                           pPart_handle);
					            XDEBUG_LOW_REPORT_2(0u,"RCM_GetDiskQuotaPartId return part_handle = %ld, stat = 0x%x\n", *pPart_handle, stat);
							}
						}
					}

				}
			}
		}
		else
		{
			stat = PscRcmConvertReason (&failure_info, &conf_reason);
			if (stat == X_OK)
			{
				if (conf_reason == E_XREC_ERR_REASON_NO_DISK)
				{
					if(failure_info.reason == E_RCM_JOB_FAIL_REASON_DISK_WAIT_FOR_RETRY)
						stat = PSC_RCM_ERR_WAIT_DISK_RETRY;
					else
						stat = PSC_RCM_ERR_NO_DISK;
				}
				else
				{
					stat = PSC_RCM_ERR_NO_DECODER;
				}
			}
		}
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	for (i = 0; i < resources_allocated.num_assignments; ++i)
	{
		XDEBUG_LOW_REPORT_2(0u,"Resource Type %d instance id %d",
			resources_allocated.resource_assignments[i].resource_identifier.resource_type,
			resources_allocated.resource_assignments[i].resource_identifier.instance_id);
	}

	XDEBUG_LOW_REPORT_4(0u,"finished. job_handle = 0x%x, Xconn_id = %d, part_handle = %ld, stat = 0x%x\n",
						job_handle, *pXconn_id, *pPart_handle, stat);
	return stat;
}

/*===========================================================================*/
XSTATUS PSC_RCM_ReleaseTranscodeResources( _in_ PSC_RCM_JOB_HANDLE job_handle, XBOOL is_begin)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_ReleaseTranscodeResources")

    XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL; /* the rcm job handle for the job */
	RCM_JOB_INFO job_info;   /* information about the job from the rcm */

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* obtain the rcm job handle */
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
	}
	/* obtain the job information */
	if (stat == X_OK) {
		stat = RCM_GetJobInfo (rcm_job_handle, &job_info);
	}
	if (stat == X_OK) {
		if(is_begin)
			stat = RCM_BeginReleasing(rcm_job_handle, &(job_info.assignment));
		else
			stat = RCM_ResourcesReleased(rcm_job_handle, &(job_info.assignment));
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. job_handle = 0x%x, is_begin = %d ,stat = 0x%x\n",
						job_handle, is_begin, stat);
	return stat;
}


#endif

#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
/*===========================================================================*/
XSTATUS PSC_RCM_AssignCstreamingResources( _in_ PSC_RCM_JOB_HANDLE job_handle,_out_ XCONNID *pXconn_id )
{

	XDEBUG_DEFINE_FUNC("PSC_RCM_AssignTranscodeResources")
	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
	RCM_RESOURCE_USES_ASSIGNMENT_SET resources_allocated;
	RCM_ASSIGNMENT_REQUEST_STATUS rcm_request_status = E_RCM_ASSIGNMENT_REQUEST_STATUS_UNDEF;
    RCM_JOB_FAIL_REASON_INFO  failure_info;    /* information regarding denial in case  allocation failed for the job */
	int i = 0;
	int j = 0;

	*pXconn_id = E_XCONNID_UNDEF;
	resources_allocated.num_assignments = 0;

	/* lock the psc_rcm module data */
	if (stat == X_OK)
	{
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* retrieve the matching rcm job handle for the given gob */
	if (stat == X_OK)
	{
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
	}

	/* request rcm to assign resources for the job */
	if (stat == X_OK)
	{
        stat = RCM_AssignJobResources (\
						rcm_job_handle \
						, &resources_allocated \
						, &rcm_request_status \
						, &failure_info );

        XDEBUG_LOW_REPORT_3(\
						0u	\
						, "After calling RCM_AssignJobResources: rcm_job_handle = 0x%x, rcm_request_status = %d, stat = 0x%x\n" \
						, rcm_job_handle \
						, rcm_request_status \
						, stat );
	}

	if(stat==X_OK)
	{
		if(rcm_request_status==E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS)
		{
			XDEBUG_LOW_REPORT_2(0u,"RCM_JobGetConId return Xconn_id = %d, stat = 0x%x\n", *pXconn_id, stat);
			XDEBUG_LOW_REPORT_2(0u, "NoOfAssignments:%d ResourceType:%d", resources_allocated.num_assignments,
							resources_allocated.resource_assignments[0].resource_identifier.resource_type );
			if(resources_allocated.num_assignments==1 \
				&& (resources_allocated.resource_assignments[0].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_DECODER))
			{
				/* retrieve the con id matching the assigned decoder */
				stat = RCM_JobGetConId (rcm_job_handle, pXconn_id);

				stat = XSTATUS_OK;
			}
			else
			{
				stat = PSC_RCM_ERR_NO_DECODER;
			}
		}
		else if(rcm_request_status==E_RCM_ASSIGNMENT_REQUEST_STATUS_PENDING)
		{
			XDEBUG_LOW_REPORT_0 (0u, "CODEC resource is currently busy. RCM moves cstreaming to pending for some time" );
			stat=PSC_RCM_ERR_WAIT_CODEC_RETRY;
		}
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}
	return stat;
}

/*===========================================================================*/
XSTATUS PSC_RCM_ReleaseCstreamingResources( _in_ PSC_RCM_JOB_HANDLE job_handle, XBOOL is_begin)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_ReleaseCstreamingResources")

    XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL; /* the rcm job handle for the job */
	RCM_JOB_INFO job_info;   /* information about the job from the rcm */
	int i=0;
	int j=0;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* obtain the rcm job handle */
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
	}
	/* obtain the job information */
	if (stat == X_OK) {
		stat = RCM_GetJobInfo (rcm_job_handle, &job_info);
	}
	if (stat == X_OK) {
		if(is_begin)
			stat = RCM_BeginReleasing(rcm_job_handle, &(job_info.assignment));
		else
			stat = RCM_ResourcesReleased(rcm_job_handle, &(job_info.assignment));
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. job_handle = 0x%x, is_begin = %d ,stat = 0x%x\n",
						job_handle, is_begin, stat);
	return stat;
}



#endif

#if 0
/*===========================================================================*/
XSTATUS PSC_RCM_AssignLiveToHorizontalResources( _in_ PSC_RCM_JOB_HANDLE job_handle,_out_ XCONNID *pXconn_id )
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_AssignTranscodeResources")
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
    RCM_RESOURCE_USES_ASSIGNMENT_SET resources_allocated;
    RCM_ASSIGNMENT_REQUEST_STATUS rcm_request_status = E_RCM_ASSIGNMENT_REQUEST_STATUS_UNDEF;
        RCM_JOB_FAIL_REASON_INFO  failure_info;    /* information regarding denial in case  allocation failed for the job */
    int i = 0;
    int j = 0;

    *pXconn_id = E_XCONNID_UNDEF;
    resources_allocated.num_assignments = 0;

    /* lock the psc_rcm module data */
    if (stat == X_OK)
    {
        lock_stat = PscRcmLock ();
        stat = lock_stat;
    }
    /* retrieve the matching rcm job handle for the given gob */
    if (stat == X_OK)
    {
        stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
    }

    /* request rcm to assign resources for the job */
    if (stat == X_OK)
    {
        stat = RCM_AssignJobResources (\
                        rcm_job_handle \
                        , &resources_allocated \
                        , &rcm_request_status \
                        , &failure_info );

        XDEBUG_LOW_REPORT_3(\
                        0u  \
                        , "After calling RCM_AssignJobResources: rcm_job_handle = 0x%x, rcm_request_status = %d, stat = 0x%x\n" \
                        , rcm_job_handle \
                        , rcm_request_status \
                        , stat );
    }

    if(stat==X_OK)
    {
        if(rcm_request_status==E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS)
        {
            XDEBUG_LOW_REPORT_2(0u,"RCM_JobGetConId return Xconn_id = %d, stat = 0x%x\n", *pXconn_id, stat);
            XDEBUG_LOW_REPORT_2(0u, "NoOfAssignments:%d ResourceType:%d", resources_allocated.num_assignments,
                            resources_allocated.resource_assignments[0].resource_identifier.resource_type );
            if(resources_allocated.num_assignments==1 \
                && (resources_allocated.resource_assignments[0].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_DECODER))
            {
                /* retrieve the con id matching the assigned decoder */
                stat = RCM_JobGetConId (rcm_job_handle, pXconn_id);

                stat = XSTATUS_OK;
            }
            else
            {
                stat = PSC_RCM_ERR_NO_DECODER;
            }
        }
        else if(rcm_request_status==E_RCM_ASSIGNMENT_REQUEST_STATUS_PENDING)
        {
            XDEBUG_LOW_REPORT_0 (0u, "CODEC resource is currently busy. RCM moves cstreaming to pending for some time" );
            stat= PSC_RCM_ERR_WAIT_CODEC_RETRY;
        }
    }

    /* unlock the psc_rcm module data */
    if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
    }
    return stat;
}

/*===========================================================================*/
XSTATUS PSC_RCM_ReleaseLiveToHorizontalResources( _in_ PSC_RCM_JOB_HANDLE job_handle, XBOOL is_begin)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_ReleaseLiveToHorizontalResources")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL; /* the rcm job handle for the job */
    RCM_JOB_INFO job_info;   /* information about the job from the rcm */
    int i=0;
    int j=0;

    /* lock the psc_rcm module data */
    if (stat == X_OK) {
        lock_stat = PscRcmLock ();
        stat = lock_stat;
    }
    /* obtain the rcm job handle */
    if (stat == X_OK) {
        stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
    }
    /* obtain the job information */
    if (stat == X_OK) {
        stat = RCM_GetJobInfo (rcm_job_handle, &job_info);
    }
    if (stat == X_OK) {
        if(is_begin)
            stat = RCM_BeginReleasing(rcm_job_handle, &(job_info.assignment));
        else
            stat = RCM_ResourcesReleased(rcm_job_handle, &(job_info.assignment));
    }

    /* unlock the psc_rcm module data */
    if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
    }

    XDEBUG_LOW_REPORT_3(0u,"finished. job_handle = 0x%x, is_begin = %d ,stat = 0x%x\n",
                        job_handle, is_begin, stat);
    return stat;
}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_LiveRunningSignal( _in_ PSC_RCM_JOB_HANDLE job_handle )
{
	XDEBUG_DEFINE_FUNC("PSC_RCM_LiveRunningSignal")

	XSTATUS			stat = X_OK;
  	XSTATUS			lock_stat = X_ERROR;
	XRCM_JOB_HANDLE	rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;  /* the rcm job handle of the given job */
	RCM_JOB_INFO	job_info;  /* information about the job from the rcm */

	/* lock the psc_rcm module data */
	if( X_OK == stat )
	{
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* retrieve the matching rcm job handle for the given gob */
	if( X_OK == stat )
	{
		stat = PscRcmGetRcmHandle( job_handle, &rcm_job_handle );
	}
	/* get rcm information regarding the job */
	if( X_OK == stat )
	{
		stat = RCM_GetJobInfo( rcm_job_handle, &job_info );
	}
	/* make sure that program is in legal record state */
	if( ( X_OK == stat ) && ( E_RCM_JOB_TYPE_LIVE != job_info.job_type ) )
	{
		XDEBUG_ASSERT_ZERO( "unexpected job type" );
		stat = X_ERROR;
	}

	if( X_OK == stat )
	{
		stat = RCM_NotifyLiveRunning( rcm_job_handle );
		XDEBUG_LOW_REPORT_1(0u, "signal running live to RCM [job_handle = 0x%08X]", rcm_job_handle );
	}

	/* unlock the psc_rcm module data */
	if( X_OK == lock_stat )
	{
        lock_stat = PscRcmUnlock ();
	}

	return stat;
}

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
PUBFUNC XSTATUS PSC_RCM_SetForeground( _in_	PSC_RCM_JOB_HANDLE psc_rcm_job_handle,
                                                _in_ XBOOL is_foreground)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_SetForeground")

    XSTATUS stat = X_OK;
    XSTATUS batch_stat = X_ERROR;
    XSTATUS lock_stat = X_ERROR;
    XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
    RCM_JOB_INFO job_info;
    RCM_JOB_UPDATE_INFO update_info;
    RCM_BATCH_UPDATE_HANDLE batch_update_handle = RCM_BATCH_UPDATE_HANDLE_ILLEGAL;

    /* lock the psc_rcm module data */
    if (stat == X_OK) {
        lock_stat = PscRcmLock ();
        stat = lock_stat;
    }
    /* obtain the rcm job handle */
    if (stat == X_OK) {
        stat = PscRcmGetRcmHandle (psc_rcm_job_handle, &rcm_job_handle);
    }

    if (stat == X_OK)
    {
        stat = RCM_GetJobInfo (rcm_job_handle, &job_info);
        /* job type must be RECORDING to perform the update */
        if ((stat == X_OK) && (job_info.job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER))
        {
            /* update the record state before adding the job to give the rcm correct data to start with */
            /* open a new batch handle sesstion because need to make sure updates are correctly commited */
            batch_stat = PscRcmStartBatchUpdate (&batch_update_handle);
            stat = batch_stat;

            if (stat == X_OK)
            {
                update_info.type = E_RCM_JOB_UPDATE_TYPE_USER_PROPERTY;
                update_info.specific_info.user_property.type= E_RCM_JOB_UPDATE_USER_PROPERTY_TYPE_IS_FOREGROUND;
                update_info.specific_info.user_property.prop_value.dataType= E_PROP_DATA_TYPE_BOOL;
                update_info.specific_info.user_property.prop_value.value.boolVal= is_foreground;

                stat = RCM_UpdateJob (batch_update_handle, rcm_job_handle, &update_info);

                XDEBUG_LOW_REPORT_2(0u,"Updating RCM with is_foreground %ld stat = 0x%x\n",
                                is_foreground, stat);
            }
            if (batch_stat == X_OK)
            {
                batch_stat = PscRcmEndBatchUpdate(batch_update_handle);
            }
        }
    }
    /* unlock the psc_rcm module data */
    if (lock_stat == X_OK)
    {
        lock_stat = PscRcmUnlock ();
    }

    XDEBUG_LOW_REPORT_3(0u,"finished. psc_rcm_job_handle = 0x%x, is_forground = %d, stat = 0x%x\n",
                            psc_rcm_job_handle, is_foreground, stat);
    return stat;
}

PUBFUNC XSTATUS PSC_RCM_SetUserPriority( _in_	PSC_RCM_JOB_HANDLE psc_rcm_job_handle,
                                                _in_ XULONG  priority)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_SetUserPriority")

    XSTATUS stat = X_OK;
    XSTATUS batch_stat = X_ERROR;
    XSTATUS lock_stat = X_ERROR;
    XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;
    RCM_JOB_INFO job_info;
    RCM_JOB_UPDATE_INFO update_info;
    RCM_BATCH_UPDATE_HANDLE batch_update_handle = RCM_BATCH_UPDATE_HANDLE_ILLEGAL;

    /* lock the psc_rcm module data */
    if (stat == X_OK) {
        lock_stat = PscRcmLock ();
        stat = lock_stat;
    }
    /* obtain the rcm job handle */
    if (stat == X_OK) {
        stat = PscRcmGetRcmHandle (psc_rcm_job_handle, &rcm_job_handle);
    }

    if (stat == X_OK)
    {
        stat = RCM_GetJobInfo (rcm_job_handle, &job_info);
        /* job type must be RECORDING to perform the update */
        if ((stat == X_OK) && (job_info.job_type == E_RCM_JOB_TYPE_REVIEW_BUFFER))
        {
            /* update the record state before adding the job to give the rcm correct data to start with */
            /* open a new batch handle sesstion because need to make sure updates are correctly commited */
            batch_stat = PscRcmStartBatchUpdate (&batch_update_handle);
            stat = batch_stat;

            if (stat == X_OK)
            {
                update_info.type = E_RCM_JOB_UPDATE_TYPE_USER_PROPERTY;
                update_info.specific_info.user_property.type= E_RCM_JOB_UPDATE_USER_PROPERTY_TYPE_PRIORITY;
                update_info.specific_info.user_property.prop_value.dataType= E_PROP_DATA_TYPE_ULONG;
                update_info.specific_info.user_property.prop_value.value.ulongVal= priority;

                stat = RCM_UpdateJob (batch_update_handle, rcm_job_handle, &update_info);

                XDEBUG_LOW_REPORT_2(0u,"Updating RCM with priority %ld stat = 0x%x\n",
                                priority, stat);
            }
            if (batch_stat == X_OK)
            {
                batch_stat = PscRcmEndBatchUpdate(batch_update_handle);
            }
        }
    }
    /* unlock the psc_rcm module data */
    if (lock_stat == X_OK)
    {
        lock_stat = PscRcmUnlock ();
    }

    XDEBUG_LOW_REPORT_3(0u,"finished. psc_rcm_job_handle = 0x%x, priority = %d, stat = 0x%x\n",
                            psc_rcm_job_handle, priority, stat);
    return stat;
}
#endif

/*===========================================================================*/
XSTATUS PSC_RCM_AssignDisk( _in_ PSC_RCM_JOB_HANDLE job_handle, _out_ XBOOL *pIs_disk_available, _in_out_ XQUOTA_PART_HANDLE *pPart_handle )
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_AssignDisk")

    XSTATUS stat = X_OK;
	XSTATUS batch_stat = X_ERROR;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;   /* the rcm job handle of the given job */
	RCM_RESOURCE_USES_ASSIGNMENT_SET resources_allocated;  /* the resources allocated by the rcm to the job */
	RCM_ASSIGNMENT_REQUEST_STATUS rcm_request_status = E_RCM_ASSIGNMENT_REQUEST_STATUS_UNDEF; /* status returned by assignment request */
    RCM_JOB_FAIL_REASON_INFO  failure_info;    /* information regarding denial in case disk allocation failed for the job */
	RCM_JOB_INFO job_info;   /* information about the job from the rcm */
	RCM_BATCH_UPDATE_HANDLE batch_update_handle = RCM_BATCH_UPDATE_HANDLE_ILLEGAL; /* batch update handle for the batch update session */
  RCM_JOB_UPDATE_INFO update_info;  /* information regarding the update */
  XQUOTA_PART_HANDLE temp_part_handle = XQUOTA_PART_ILLEGAL;
	int i = 0;
	int j = 0;

	*pIs_disk_available = XFALSE;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* obtain the rcm job handle */
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
	}

	/* Patch because notify from psc to rcm is asynchronous, RCM receives Update of SGT after assigndisk ..*/
	/* so we must update this record here DANT TODO*/
	/* get information about the job */
	if (stat == X_OK) {
		stat = RCM_GetJobInfo (rcm_job_handle, &job_info);
		/* job type must be RECORDING to perform the update */
		if ((stat == X_OK) && (job_info.job_type == E_RCM_JOB_TYPE_RECORDING)) {
			/* update the record state before adding the job to give the rcm correct data to start with */
			/* open a new batch handle sesstion because need to make sure updates are correctly commited */
			batch_stat = PscRcmStartBatchUpdate (&batch_update_handle);
			stat = batch_stat;
			if (stat == X_OK) {
				stat = PscRcmUpdateProgramRecordState(job_info.specific_info.recording_info.prog_id);
			}
      if ((stat == X_OK) && (*pPart_handle != XQUOTA_PART_ILLEGAL)) {
        temp_part_handle = *pPart_handle;
        update_info.type = E_RCM_JOB_UPDATE_REQUIRED_RESOURCE;
        update_info.specific_info.quota_part_handle = *pPart_handle;
        stat = RCM_UpdateJob (batch_update_handle, rcm_job_handle, &update_info);
        XDEBUG_LOW_REPORT_2(0u,"Updating RCM with part_handle %ld stat = 0x%x\n",
						*pPart_handle, stat);
      }
			if (batch_stat == X_OK) {
				batch_stat = PscRcmEndBatchUpdate(batch_update_handle);
			}
		}
	}
#ifdef XTVSER_FEATURE_BDL
	if (stat == X_OK)
	{
		if(Record_IsBDLEvent(job_info.specific_info.recording_info.prog_id))
		{
			stat = PscRcmReserveDisk(job_handle);
			XDEBUG_HIGH_REPORT_1 (0u,"PscRcmReserveDisk returned stat=%d\n",stat);
		}

	}
#endif /* XTVSER_FEATURE_BDL */
	/* request rcm to assign resources for the job */
	if (stat == X_OK)  {
        stat = RCM_AssignJobResources (rcm_job_handle, &resources_allocated, &rcm_request_status, &failure_info);
        XDEBUG_LOW_REPORT_3(0u,"After calling RCM_AssignJobResources: rcm_job_handle = 0x%x, rcm_request_status = %d, stat = 0x%x\n",
						rcm_job_handle, rcm_request_status, stat);
	}
	/* check whether open-credit disk was assigned for the job */
	if (stat == X_OK) {
		for (i = 0; i < resources_allocated.num_assignments; i++) {
			if ((resources_allocated.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_DISK) != 0) {
				for ( j = 0; j < resources_allocated.resource_assignments[i].num_uses; j++) {
					if ((resources_allocated.resource_assignments[i].use_assignments[j].resource_use.use_type ==
							E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE) &&
						(resources_allocated.resource_assignments[i].use_assignments[j].state ==
							E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED)	) {
            stat = RCM_GetDiskQuotaPartId (resources_allocated.resource_assignments[i].resource_identifier.instance_id,
                                           pPart_handle);
            XDEBUG_LOW_REPORT_2(0u,"RCM_GetDiskQuotaPartId return part_handle = %ld, stat = 0x%x\n",
						*pPart_handle, stat);
            /* assert if given part handle is different from the returned part handle from RCM */
            if (temp_part_handle != XQUOTA_PART_ILLEGAL)
              XDEBUG_ASSERT (temp_part_handle == *pPart_handle);

						*pIs_disk_available = XTRUE;
						break;
					}
				}
				if ((*pIs_disk_available) == XTRUE) {
					break;
				}
			}
		}
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. job_handle = 0x%x, *pIs_disk_available = %d, stat = 0x%x\n",
						job_handle, *pIs_disk_available, stat);
	return stat;
}

#ifdef XTVSER_FEATURE_BDL
PRVFUNC XSTATUS PscRcmReserveDisk(_in_ PSC_RCM_JOB_HANDLE job_handle)
{
	XDEBUG_DEFINE_FUNC("PscRcmReserveDisk")

	XSTATUS stat = X_OK;
	XSTATUS batch_stat = X_ERROR; /* whether batch update started successfully */
	RCM_JOB_UPDATE_INFO update_info;  /* information regarding the update */
	XBOOL is_exist_batch = XFALSE; /* whether there is a batch update session that can be used */
	RCM_BATCH_UPDATE_HANDLE batch_update_handle = RCM_BATCH_UPDATE_HANDLE_ILLEGAL; /* batch update handle for the batch update session */

	XDEBUG_HIGH_REPORT_1 (0u,"Start. job_handle = 0x%x\n", job_handle);

	/* check if need to start batch update session - and if so, then start it */
	if (stat == X_OK) {
		stat = PscRcmIsExistingBatchUpdate (&is_exist_batch, &batch_update_handle);
		XDEBUG_HIGH_REPORT_3 (0u,"PscRcmIsExistingBatchUpdate returned stat=%d is_exist_batch=%d batch_update_handle=(%ld)\n",
			stat, is_exist_batch, batch_update_handle);
	}
	if ((stat == X_OK) && (is_exist_batch == XFALSE)) {
		batch_stat = PscRcmStartBatchUpdate (&batch_update_handle);
		XDEBUG_HIGH_REPORT_1 (0u,"PscRcmStartBatchUpdate returned batch_stat=%d\n", batch_stat);
	}
	if (stat == X_OK) {
		update_info.type = E_RCM_JOB_UPDATE_ASSIGNMENT_PURPOSE;
		update_info.specific_info.assign_purpose = 0;
		update_info.specific_info.assign_purpose |=	F_RCM_ASSIGN_PURPOSE_DISK_RESERVATION;
		stat = RCM_UpdateJob(batch_update_handle, job_handle, &update_info);
		XDEBUG_HIGH_REPORT_1 (0u,"RCM_UpdateJob returned stat=%d\n", stat);
	}
	/* close the batch update session if started a new one */
	if (batch_stat == X_OK) {
		batch_stat = PscRcmEndBatchUpdate(batch_update_handle);
		XDEBUG_HIGH_REPORT_1 (0u,"PscRcmEndBatchUpdate returned batch_stat=%d\n", batch_stat);
	}

	XDEBUG_HIGH_REPORT_2 (0u,"End. stat=%d batch_stat=%d\n", stat, batch_stat);

	return stat;
}
#endif /* XTVSER_FEATURE_BDL */

/*===========================================================================*/
XSTATUS PSC_RCM_ReleaseTuner ( _in_ PSC_RCM_JOB_HANDLE job_handle)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_ReleaseTuner")

    XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL; /* the rcm job handle for the job */
	RCM_RESOURCE_USES_ASSIGNMENT_SET released_resource_set;  /* the set of resources to release */
	RCM_JOB_INFO job_info;   /* information about the job from the rcm */
	int i=0;
	int j=0;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}

	/* obtain the rcm job handle */
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
	}
	/* obtain the job information */
	if (stat == X_OK) {
		stat = RCM_GetJobInfo (rcm_job_handle, &job_info);
	}
	/* prepare a list of all the resources to release - tuner & disk open_credit, based on the resources assigned for the job */
	if (stat == X_OK) {
		released_resource_set.num_assignments = 0;
		for (i=0; i < job_info.assignment.num_assignments; i++) {
			if ((job_info.assignment.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_TUNER) != 0) {
				memcpy (&(released_resource_set.resource_assignments[released_resource_set.num_assignments]),
							&(job_info.assignment.resource_assignments[i]), sizeof (RCM_RESOURCE_USES_ASSIGNMENT));
				released_resource_set.num_assignments ++;
			} else if ((job_info.assignment.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_DISK) != 0) {
						for ( j = 0; j < job_info.assignment.resource_assignments[i].num_uses; j++) {
							if (job_info.assignment.resource_assignments[i].use_assignments[j].resource_use.use_type ==
									E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE) {

								memcpy (&(released_resource_set.resource_assignments[released_resource_set.num_assignments].resource_identifier),
										&(job_info.assignment.resource_assignments[i].resource_identifier),
				    					sizeof (RCM_RESOURCE_IDENTIFIER));
								released_resource_set.resource_assignments[released_resource_set.num_assignments].num_uses = 1;
								memcpy (&(released_resource_set.resource_assignments[released_resource_set.num_assignments].use_assignments[0]),
										&(job_info.assignment.resource_assignments[i].use_assignments[j]),
										sizeof (RCM_USE_ASSIGNMENT));

								released_resource_set.num_assignments ++;
								break;
							}
						} /* for j  */
			}
		} /* for i*/
	}

	/* Assert only if stat is OK. If not, the released_resource_set may not be valid. */
	if (stat == X_OK) {
		XDEBUG_ASSERT (released_resource_set.num_assignments <= RCM_MAX_RESOURCES_IN_SET);
	}

	/* if found any resources to release - call rcm to do the release */
	if ((stat == X_OK) && (released_resource_set.num_assignments > 0)) {
		stat = RCM_ResourcesReleased(rcm_job_handle, &released_resource_set);
		XDEBUG_LOW_REPORT_3(0u,"After calling RCM_ResourcesReleased: rcm_job_handle = 0x%x, num_assignments = %d, stat = 0x%x\n",
							rcm_job_handle, released_resource_set.num_assignments, stat);
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. job_handle = 0x%x, num_resources released = %d, stat = 0x%x\n",
						job_handle, released_resource_set.num_assignments, stat);
	return stat;
}



/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_ReleaseDisk ( _in_ PSC_RCM_JOB_HANDLE job_handle)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_ReleaseDisk")

    XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL; /* the relevant rcm job handle */
	RCM_RESOURCE_USES_ASSIGNMENT_SET released_resource_set;   /* list of resources to release */
	RCM_JOB_INFO job_info; /* information about the job that needs release its resources */
	int i=0;
	int j=0;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* obtain the rcm job handle */
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
	}
	/* obtain rcm information about the job */
	if (stat == X_OK) {
		stat = RCM_GetJobInfo (rcm_job_handle, &job_info);
	}

	/* prepare a list of all the resources to release - fixed disk, based on the resources assigned for the job */
	if (stat == X_OK) {
		released_resource_set.num_assignments = 0;
		for (i=0; i < job_info.assignment.num_assignments; i++) {
			if ((job_info.assignment.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_DISK) != 0) {
				for ( j = 0; j < job_info.assignment.resource_assignments[i].num_uses; j++) {
					if (job_info.assignment.resource_assignments[i].use_assignments[j].resource_use.use_type ==
							E_RCM_USE_TYPE_DISK_SPACE) {

						memcpy (&(released_resource_set.resource_assignments[released_resource_set.num_assignments].resource_identifier),
								&(job_info.assignment.resource_assignments[i].resource_identifier),
				    			sizeof (RCM_RESOURCE_IDENTIFIER));
						released_resource_set.resource_assignments[released_resource_set.num_assignments].num_uses = 1;
						memcpy (&(released_resource_set.resource_assignments[released_resource_set.num_assignments].use_assignments[0]),
								&(job_info.assignment.resource_assignments[i].use_assignments[j]),
								sizeof (RCM_USE_ASSIGNMENT));

						released_resource_set.num_assignments ++;
						break;
					}
				} /* for j  */
			}
		} /* for */
	}

	/* Assert only if stat is OK, if not, the released_resource_set will not be filled */
	if (stat == X_OK) {
		XDEBUG_ASSERT (released_resource_set.num_assignments <= RCM_MAX_RESOURCES_IN_SET);
	}

	/* release the disk resources, if they were assigned */
	if ((stat == X_OK) && (released_resource_set.num_assignments > 0)) {
		stat = RCM_ResourcesReleased(rcm_job_handle, &released_resource_set);
		XDEBUG_LOW_REPORT_3(0u,"After calling RCM_ResourcesReleased: rcm_job_handle = 0x%x, num_assignments = %d, stat = 0x%x\n",
							rcm_job_handle, released_resource_set.num_assignments, stat);
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. job_handle = 0x%x, num_resources released = %d, stat = 0x%x\n",
						job_handle, released_resource_set.num_assignments, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_SetPriority( _in_ PSC_RCM_JOB_HANDLE job_handle, E_JOB_PRIORITY priority )
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_SetPriority")

    XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL; /* the relevant rcm job handle */

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* obtain the rcm job handle */
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
	}

	if (stat == X_OK) {
		stat = RCM_SetJobPriority( rcm_job_handle, priority );
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. job_handle = 0x%x, priority = %d, stat = 0x%x\n",
						job_handle, priority, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_SetStrategy( _in_ PSC_RCM_JOB_HANDLE job_handle, XULONG strategy )
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_SetStrategy")

    XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL; /* the relevant rcm job handle */

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* obtain the rcm job handle */
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
	}

	if (stat == X_OK) {
		stat = RCM_UpdateJobStrategy( rcm_job_handle, strategy );
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. job_handle = 0x%x, strategy = %d, stat = 0x%x\n",
						job_handle, strategy, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_FindRecordJobByProgId( _in_ XPROGRAM_ID prog_id, _out_ PSC_RCM_JOB_HANDLE *pJob_handle)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_FindRecordJobByProgId")

    XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL; /* the rcm job handle of the job which is found */

	*pJob_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* set the parameters for the search */
	if (stat == X_OK) {
		stat = XRCM_GetRecordJobByProgId(prog_id, &rcm_job_handle);
		if ((stat != X_OK) || (rcm_job_handle == XRCM_JOB_HANDLE_ILLEGAL)) {
        	XDEBUG_CAUTION_3(0u,"After calling XRCM_GetRecordJobByProgId: prog_id = %d, rcm_job_handle = 0x%x,  stat = 0x%x\n",
								prog_id, rcm_job_handle, stat);
			/* if the program wasn't found - return error */
			stat = PSC_RCM_ERR_NOT_FOUND;
		}
	}
	/* convert the rcm job handle to psc internal handle */
	if (stat == X_OK) {
		stat = PscRcmGetHandle (rcm_job_handle, pJob_handle);
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

    XDEBUG_LOW_REPORT_3(0u,"finished. *pJob_handle = 0x%x, prog_id = %d, stat = 0x%x\n",
						*pJob_handle, prog_id, stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_FindRbXconnId( _in_ XPVR_RB_HANDLE rb_handle, _out_ XCONNID *pXconn_id)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_FindRbXconnId")

    XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL; /* the RB RCM job handle */
	PSC_RCM_JOB_HANDLE psc_rcm_job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;  /* the RB psc_rcm job handle */
    RB_HANDLE internal_rb_handle = RB_HANDLE_ILLEGAL;

	*pXconn_id = E_XCONNID_UNDEF;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* obtain the relevant psc_rcm job handle from the RB module */
    if (stat == X_OK) {
        stat = RB_GetHandleByPvrRbHandle (rb_handle, &internal_rb_handle);
	}
    if (stat == X_OK) {
        stat = RB_GetPscRcmJob (internal_rb_handle, &psc_rcm_job_handle);
	}
	/* convert the job handle to rcm job handle */
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (psc_rcm_job_handle, &rcm_job_handle);
	}
	/* obtain the con_id of the job from the RCM */
	if (stat == X_OK) {
		stat = RCM_JobGetConId (rcm_job_handle, pXconn_id);
		XDEBUG_LOW_REPORT_3(0u,"After calling RCM_JobGetConId: rcm_job_handle = 0x%x,  *pXconn_id = %d, stat = 0x%x\n",
							rcm_job_handle, *pXconn_id, stat);
	}
	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. rb_handle = %d, *pXconn_id = %d, stat = 0x%x\n",
						rb_handle, *pXconn_id, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_ComparePriority( _in_ XPROGRAM_ID prog_id1, _in_ RECORD_STATE record_state1, _in_ XPROGRAM_ID prog_id2,
             							_in_ RECORD_STATE record_state2, _out_ int *pResult)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_ComparePriority")

    XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	PSC_RCM_JOB_HANDLE psc_rcm_job_handle1 = PSC_RCM_JOB_HANDLE_ILLEGAL; /* psc_rcm job handle for the first program */
	PSC_RCM_JOB_HANDLE psc_rcm_job_handle2 = PSC_RCM_JOB_HANDLE_ILLEGAL; /* psc_rcm job handle for the second program */
	XRCM_JOB_HANDLE rcm_job_handle1 = XRCM_JOB_HANDLE_ILLEGAL;  /* rcm job handle for the first program */
	XRCM_JOB_HANDLE rcm_job_handle2 = XRCM_JOB_HANDLE_ILLEGAL;  /* rcm job handle for the second program */
	RCM_JOB_COMPARE_INFO rcm_job_info1;     /* rcm comparison info for the first program */
	RCM_JOB_COMPARE_INFO rcm_job_info2;   /* rcm comparison info for the second program */

	*pResult = 0;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}
	/* get job handles for the programs */
	if (stat == X_OK) {
		stat = PSC_RCM_FindRecordJobByProgId (prog_id1, &psc_rcm_job_handle1);
	}
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (psc_rcm_job_handle1, &rcm_job_handle1);
	}
	if (stat == X_OK) {
		stat = PSC_RCM_FindRecordJobByProgId (prog_id2, &psc_rcm_job_handle2);
	}
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (psc_rcm_job_handle2, &rcm_job_handle2);
	}

	/* call RCM for doing the comaprison */
	if (stat == X_OK) {
		rcm_job_info1.type = E_RCM_JOB_COMPARE_TYPE_RECORDING_BY_STATE;
		rcm_job_info1.specific_info.state = record_state1;
		rcm_job_info2.type = E_RCM_JOB_COMPARE_TYPE_RECORDING_BY_STATE;
		rcm_job_info2.specific_info.state = record_state2;
		if (record_state1 == E_RECORD_STATE_UNDEF) {
			*pResult= -1;
			XDEBUG_LOW_REPORT_0(0u,"Force result to -1 since state1 is UNDEF");
		} else if (record_state2 == E_RECORD_STATE_UNDEF) {
			*pResult= 1;
			XDEBUG_LOW_REPORT_0(0u,"Force result to 1 since state2 is UNDEF");
		} else {
			stat = RCM_CompareJobs (E_RCM_JOB_COMPARE_TYPE_RECORDING_BY_STATE,
					rcm_job_handle1, &rcm_job_info1, rcm_job_handle2, &rcm_job_info2, pResult);
			XDEBUG_LOW_REPORT_2(0u,"After calling RCM_CompareJobs: *pResult = %d,  stat = 0x%x\n", *pResult, stat);
		}
	}
	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_6(0u,"finished. first: prog_id = %d, state = %d, second: prog_id = %d, state = %d, *pResult = %d, stat = 0x%x\n",
						prog_id1, record_state1, prog_id2, record_state2, *pResult, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_GetHighestPriorityRecording( _in_ XLOCATOR *pDestination, _out_ XPROGRAM_ID *pProg_id)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_GetHighestPriorityRecording")

    XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;  /* the rcm job handle retrieved */
/*	XRCM_JOB_SEARCH_DATA rcm_job_search_data; */ 	/*  search data for the rcm */
/*	XRCM_JOB_SET rcm_job_set; */ 					/* returned jobs found by the rcm */
	RCM_JOB_INFO job_info;   						/* information about the job found by the rcm */

#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = ""; /* debug string representing the destination */
#endif /* #ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED */

	UNUSED_ARG(*pDestination)

	/* Eitan - Old code was commented out for compilation. This function was never implemented
	by RCM and has an assert for this search type so I assume it is never used */
	XDEBUG_ASSERT_ZERO("Not implemented");

	*pProg_id = XPROGRAM_ID_ILLEGAL;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}

	/* call rcm to search for the highest priority job */
	if (stat == X_OK) {
/*
		rcm_job_search_data.type = E_XRCM_SEARCH_TYPE_HIGH_PRIORITY_FG_BY_DESTINATION;
		rcm_job_search_data.info.destination = *pDestination;
		rcm_job_set.p_jobs = &rcm_job_handle;
		rcm_job_set.max_jobs  = 1;
		rcm_job_set.is_all = XFALSE;

		stat = XRCM_FindJobs (&rcm_job_search_data, &rcm_job_set);
*/
		XDEBUG_LOW_REPORT_2(0u,"After calling XRCM_FindJobs: rcm_job_handle = 0x%x,  stat = 0x%x\n",  rcm_job_handle, stat);
	}

	/* update the return status if no job was found */
/*
	if ((stat == X_OK) && (rcm_job_set.actual_num_jobs < 1)) {
		stat = PSC_RCM_ERR_NOT_FOUND;
	} else if ((stat == X_OK) && (rcm_job_set.is_all == XFALSE)) {
*/		/* if more than one job exists in the rcm - return error, as this is not expected... */
/*		XDEBUG_ASSERT (rcm_job_set.is_all == XTRUE);
 		stat = X_ERROR;
	}
*/

	/* obtain the program id from the job data */
	if (stat == X_OK) {
		stat = RCM_GetJobInfo (rcm_job_handle, &job_info);
	}
	if (stat == X_OK) {
		*pProg_id = job_info.specific_info.recording_info.prog_id;
	}

	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
	/* generate string representing locator for debug output */
	if (stat == X_OK) {
		stat = TYPE2STR_Xlocator (pDestination, dest_str);
	}
#endif /* XDEBUG_LEVEL_LOW_REPORT_ENABLED */

#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
	/*if changed to LOW_REPORT, change #ifdefs too*/
	XDEBUG_LOW_REPORT_3(0u,"finished. dest = [%s] *pProg_id = %d, stat = 0x%x\n", dest_str, *pProg_id, stat);
#endif

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_GetTunerId ( _in_ PSC_RCM_JOB_HANDLE job_handle, _out_ XULONG *pTuner_id)
{
    XDEBUG_DEFINE_FUNC("PSC_RCM_GetTunerId")

    XSTATUS stat = X_OK;
  	XSTATUS	lock_stat = X_ERROR;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;  /* the rcm job handle matching the psc rcm job handle */
	RCM_JOB_INFO job_info;   /* information about the job */
	int i;


	*pTuner_id = 0;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}

	/* convert the job handle to rcm job handle */
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
	}

	/* obtain rcm information about the job */
	if (stat == X_OK) {
		stat = RCM_GetJobInfo (rcm_job_handle, &job_info);
	}

	/* search the list of resources allocated for the program for a tuner */
	if (stat == X_OK) {
		for (i=0; i < job_info.assignment.num_assignments; i++) {
			if ((job_info.assignment.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_TUNER) != 0)  {
				*pTuner_id = job_info.assignment.resource_assignments[i].resource_identifier.instance_id;
				break;
			}
		} /* for */
	}
	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. job_handle = 0x%x *pTuner_id = %d, stat = 0x%x\n", job_handle, *pTuner_id, stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSC_RCM_GetPartHandle ( _in_ XPROGRAM_ID prog_id, _out_ XQUOTA_PART_HANDLE *pPart_handle)
{
  XDEBUG_DEFINE_FUNC("PSC_RCM_GetPartHandle")

  XSTATUS stat = X_OK;
  XSTATUS	lock_stat = X_ERROR;
	RCM_JOB_INFO job_info;   /* information about the job */
	int i = 0;
  int j = 0;

	*pPart_handle = XQUOTA_PART_ILLEGAL;

	/* lock the psc_rcm module data */
	if (stat == X_OK) {
        lock_stat = PscRcmLock ();
		stat = lock_stat;
	}


	/* obtain rcm information (from prog id) about the job */
	if (stat == X_OK) {
		stat = RCM_GetJobInfoByProgId (prog_id, &job_info);
	}


	/* search the list of resources allocated for the part handle */
	if (stat == X_OK) {
		for (i=0; i < job_info.assignment.num_assignments; i++) {
			if ((job_info.assignment.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_DISK) != 0) {
				for ( j = 0; j < job_info.assignment.resource_assignments[i].num_uses; j++) {
					if ((job_info.assignment.resource_assignments[i].use_assignments[j].resource_use.use_type ==
							E_RCM_USE_TYPE_DISK_RESERVATION) &&
						  (job_info.assignment.resource_assignments[i].use_assignments[j].state ==
							 E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED)) {
            stat = RCM_GetDiskQuotaPartId (job_info.assignment.resource_assignments[i].resource_identifier.instance_id,
                                           pPart_handle);
            XDEBUG_LOW_REPORT_2(0u,"RCM_GetDiskQuotaPartId return part_handle = %ld, stat = 0x%x\n",
						*pPart_handle, stat);
						break;
					}
				} /* for j */
			}
		} /* for i */
	}
	/* unlock the psc_rcm module data */
	if (lock_stat == X_OK) {
        lock_stat = PscRcmUnlock ();
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. prog_id = %d *pPart_handle = %d, stat = 0x%x\n", prog_id, *pPart_handle, stat);

	return stat;
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PSC_RCM_ActiveSFRBExist(_in_ PSC_RCM_JOB_HANDLE psc_rcm_job_handle,
										_out_ XBOOL *is_Active_SFRB_exists)

/*!<
  \Description: Gets if any of the active recordings is sfrb
  \Parameters:
	  \- msg :
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC("PSC_RCM_ActiveSFRBExist")

	RB_HANDLE 		rbHandle = RB_HANDLE_ILLEGAL;
	XSTATUS 		stat = X_OK;

	*is_Active_SFRB_exists = XFALSE;


	/* Get RB handle from given PSC RCM job handle */
	stat = RB_FindByPscRcmJob( psc_rcm_job_handle, &rbHandle );


	XDEBUG_LOW_REPORT_2(0u,"Inside PSC_RCM_ActiveSFRBExist API %d %d", psc_rcm_job_handle, rbHandle );

	stat = Record_IsSFRBIsGoingON(rbHandle, is_Active_SFRB_exists);


	if(*is_Active_SFRB_exists==XTRUE)
	{
		XDEBUG_LOW_REPORT_0(0u,"Active SFRB record exits" );
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"No active SFRB record exits" );
	}
	return stat;
}


/*----------------------------------------------------------------------------*\
  Internal functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*\
  rcm callback functions
\*----------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC void PscRcmHandleRcmInstruction (_in_ RCM_INSTRUCTION_ITERATOR instruction_iterator)
/*!<
  \Description: Handles the RCM instruction callback.
  \Parameters:
		instruction_iterator - the rcm iterator for obtaining instruction batch
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmHandleRcmInstruction")

	XSTATUS stat = X_OK;
	PSC_RCM_NOTIFICATION_PAYLOAD *pPayload_buffer = XNULL;  /* buffer storing the payload of the instruction */


	if (PscRcmIsTerminated == XTRUE) {
		XDEBUG_LOW_REPORT_0(0u,"Callback function been called after terminating.");
		return;
	}

	/* allocate a new buffer */
	if (stat == X_OK) {
		stat = PscRcmGetNewPayloadBuffer (&pPayload_buffer);
	}
	/* store the data in the buffer and send notification to the psc task */
	if (stat == X_OK) {
		pPayload_buffer->notify_type = E_PSC_RCM_NOTIFICATION_TYPE_INSTRUCTION;
		pPayload_buffer->instruction_iterator = instruction_iterator;
		stat = PscRcmSendRcmCallbackMsg (pPayload_buffer);
	}
	XDEBUG_LOW_REPORT_3(0u,"finished. pPayload_buffer = 0x%x, instruction_iterator = %d, stat = 0x%x\n",
						pPayload_buffer, instruction_iterator, stat);
	XDEBUG_ASSERT (stat == X_OK);
	return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void PscRcmHandleRcmRetry (_in_ XRCM_JOB_HANDLE job)
/*!<
  \Description: Handles the RCM retry callback.
  \Parameters:
 		job - the job to retry.
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmHandleRcmRetry")

	XSTATUS stat = X_OK;
	PSC_RCM_NOTIFICATION_PAYLOAD *pPayload_buffer = XNULL; /* buffer storing the payload of the retry call */


	if (PscRcmIsTerminated == XTRUE) {
		XDEBUG_LOW_REPORT_0(0u,"Callback function been called after terminating.");
		return;
	}

	/* allocate a new buffer */
	if (stat == X_OK) {
		stat = PscRcmGetNewPayloadBuffer (&pPayload_buffer);
	}
	/* store the data in the buffer and send notification to the psc task */
	if (stat == X_OK) {
		pPayload_buffer->notify_type = E_PSC_RCM_NOTIFICATION_TYPE_RETRY;
		pPayload_buffer->rcm_job_handle = job;
		stat = PscRcmSendRcmCallbackMsg (pPayload_buffer);
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. pPayload_buffer = 0x%x, job = %d, stat = 0x%x\n", pPayload_buffer, job, stat);
	XDEBUG_ASSERT (stat == X_OK);

	return;
}

/*---------------------------------------------------------------------------*/
/*!<
  \Description: This call back was added to set the correct reason for prog_id's that failed due
  			to lack of disk space in Full disk scenario. This call back will be called by RCM when
  			RCM drops a retry notification to PSC_RCM because of Disk spce not available
  			See MSCQ871776-The "Record failure" reason is wrongly displayed, in HDD full state.

\*---------------------------------------------------------------------------*/


PRVFUNC void PscRcmUpdateFailReason(_in_ XPROGRAM_ID prog_id,_in_ RCM_JOB_FAIL_REASON_INFO  failure_info)
{
	XDEBUG_DEFINE_FUNC("PscRcmHandleRcmCallback")

	XSTATUS stat = X_OK;
	XRECORD_REASON conf_reason = E_XREC_ERR_REASON_OK;
#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT
	TRANSCODE_HANDLE transcodeHandle = TRANSCODE_HANDLE_ILLEGAL;
#endif

	XDEBUG_LOW_REPORT_1(0u,"RCM callback to update failure reason for prog_id %d",prog_id);

	stat = PscRcmConvertReason (&failure_info, &conf_reason);

#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT
	if(stat == X_OK)
		stat = Transcode_FindByProgram(prog_id,&transcodeHandle);

	if(stat == X_OK)
	{
		stat = Transcode_HandleRcmFailReason(transcodeHandle,conf_reason);
		return;
	}
	else if(stat == TRANSCODE_ERR_NOT_FOUND)
		stat = X_OK;

#endif

	if (stat == X_OK) {
		stat = PscRcmUpdateRecordReasons (prog_id,
								conf_reason, failure_info.num_jobs, failure_info.job );
	}
	return ;
}

/*----------------------------------------------------------------------------*\
  handling rcm callbacks
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmHandleRcmCallback (_in_ PSC_RCM_NOTIFICATION_TYPE rcm_notify_type, _in_ XULONG payload_id)
/*!<
  \Description: handle an RCM callback message
  \Parameters:
		rcm_notify_type - the type of notification received from the RCM
		payload_id - id to the payload buffer for the message data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PscRcmHandleRcmCallback")

	XSTATUS	stat = X_OK;
	PSC_RCM_NOTIFICATION_PAYLOAD *pPayload_buffer = XNULL;  /* the buffer containing the rcm callback data */

	/* locate the payload buffer */
	if (stat == X_OK) {
		stat = PscRcmFindPayloadBuffer (payload_id, &pPayload_buffer);
	}
	/* send the instruction to the correct function for handling it */
	if (stat == X_OK) {
		switch (rcm_notify_type) {
			case E_PSC_RCM_NOTIFICATION_TYPE_INSTRUCTION:
				stat = PscRcmPerformRcmInstruction (pPayload_buffer->instruction_iterator);
				break;
			case E_PSC_RCM_NOTIFICATION_TYPE_RETRY:
				stat = PscRcmPerformRcmRetry (pPayload_buffer->rcm_job_handle);
				break;
			default:
				XDEBUG_ASSERT_ZERO ("unknown notify type");
				break;
		} /* switch */
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmPerformRcmInstruction (_in_ RCM_INSTRUCTION_ITERATOR instruction_iterator)
/*!<
  \Description: Perform the RCM instructions.
  \Parameters:
		instruction_iterator - the RCM iterator for obtaining instructions
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmPerformRcmInstruction")

	XSTATUS stat = X_OK;
	RCM_CLIENT_INSTRUCTION rcm_instruction; /* Current RCM instruction */
	XBOOL is_valid = XFALSE; /* Whether current instruction received from RCM is valid */


	if (stat == X_OK) {
		stat = RCM_GetNextInstruction (instruction_iterator, &rcm_instruction, &is_valid);
	}

	while ((stat == X_OK) && (is_valid == XTRUE)) {
		stat = PscRcmPerformSingleRcmInstruction (&rcm_instruction);
		/* Status should be OK, but ignoring the status so that all RCM instructions can be executed. */
		XDEBUG_ASSERT ((stat == X_OK) || (stat == XSTATUS_OK_NO_SUCH_JOB));
		stat = RCM_GetNextInstruction (instruction_iterator, &rcm_instruction, &is_valid);
	}

	/* release iterator regardless of status to avoid memory leaks */
	RCM_ReleaseInstructionIterator (instruction_iterator);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmPerformRcmRetry (_in_ XRCM_JOB_HANDLE rcm_job_handle)
/*!<
  \Description: handle the RCM retry callback.
  \Parameters:
		pRcm_job_handle - the RCM job that needs to be retried
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmPerformRcmRetry")

	XSTATUS stat = X_OK;
	RCM_JOB_INFO job_info; /* information regarding the job to be retried */
	PSC_RCM_JOB_HANDLE psc_rcm_job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL; /* the relevant psc_rcm job handle */

	/* obtain information regarding the job */
	if (stat == X_OK) {
		stat = RCM_GetJobInfo (rcm_job_handle, &job_info);
	}
	/* convert the rcm job handle to a psc job handle */
	if (stat == X_OK) {
		stat = PscRcmGetHandle (rcm_job_handle, &psc_rcm_job_handle);
	}

	/* handle the retry according to the job type */
	if (stat == X_OK) {
		switch (job_info.job_type) {
			case E_RCM_JOB_TYPE_RECORDING:
				/* call the scheduler to execute the retry */
                stat = PscRcmRetryRecording (job_info.specific_info.recording_info.prog_id);
				break;
			case E_RCM_JOB_TYPE_LIVE:
				/* retry the live job */
				stat = LIVE_RcmInstruction( psc_rcm_job_handle, E_LIVE_RCM_RETRY );
				break;
			case E_RCM_JOB_TYPE_DATA_ACQUISITION:
				/* retry the DTune job */
				stat = DTUNE_RcmInstruction( psc_rcm_job_handle, E_DTUNE_RCM_RETRY );
				break;
#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT
			case E_RCM_JOB_TYPE_TRANSCODE:
				/* retry the Transcode job */
				stat = Transcode_ResourceRetry(job_info.specific_info.transcode_info.prog_id);
				break;
#endif
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
			case E_RCM_JOB_TYPE_CONTENT_STREAM:
				stat = Cstreaming_ResourceRetry(rcm_job_handle);
				break;
#endif

            case E_RCM_JOB_TYPE_STREAMING:
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                stat = RBStreamingResourceRetry(rcm_job_handle);
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
                stat = LiveHttpRCMResourceRetry(rcm_job_handle);
#endif
                break;

			default:
				XDEBUG_ASSERT_ZERO ("unexpected job type");
				break;
		} /* switch */
	}

	XDEBUG_LOW_REPORT_3(0u,"rcm_job_handle = 0x%x, job_type = %d, stat = 0x%x\n", rcm_job_handle, job_info.job_type, stat);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmPerformSingleRcmInstruction (_in_ RCM_CLIENT_INSTRUCTION *pRcm_instruction)
/*!<
  \Description: Perform the RCM instructions.
  \Parameters:
		pRcm_instruction - pointer to RCM instruction data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmPerformSingleRcmInstruction")

	XSTATUS stat = X_OK;
	RCM_JOB_INFO job_info;  /* information about the job */
	XRECORD_REASON conf_reason = E_XREC_ERR_REASON_OK; /* the conflict reason matching the release request */
	PSC_RCM_JOB_HANDLE psc_rcm_job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;  /* the psc_rcm job handle matching the rcm job */
	RECORD_STATE record_state = E_RECORD_STATE_UNDEF; /* the record state of the program */
	RECORD_HANDLE rec_handle = RECORD_HANDLE_ILLEGAL; /* record handle of the program */

	/* obtain rcm job information */
	if (stat == X_OK) {
		stat = RCM_GetJobInfo (pRcm_instruction -> job, &job_info);
	}
	/* convert the rcm job handle to a psc job handle */
	if (stat == X_OK) {
		stat = PscRcmGetHandle (pRcm_instruction -> job, &psc_rcm_job_handle);
	}
	/* calculate the record reason for the job */
	if (stat == X_OK) {
		stat = PscRcmConvertReason (&(pRcm_instruction -> info), &conf_reason);
	}
    XDEBUG_LOW_REPORT_4(0u,"rcm_job_handle = 0x%x, job_type = %d, instruct = 0x%x, stat = 0x%x\n",
                        pRcm_instruction -> job, job_info.job_type, pRcm_instruction->instruction ,stat);

	XDEBUG_ASSERT ((stat == X_OK) || (stat == XSTATUS_OK_NO_SUCH_JOB));
	/* handle the instruction according to the job type. Currently the PSC looks at the instruction and not at the list
	 of released resources.  */
	if (stat == X_OK)
	{
		switch (job_info.job_type)
		{
			/* handling a recording job */
			case E_RCM_JOB_TYPE_RECORDING:
			{
				XDEBUG_LOW_REPORT_1(0u,"prog_id = %d\n", job_info.specific_info.recording_info.prog_id);

				if ((pRcm_instruction->instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG) != 0)
				{
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
					if(pRcm_instruction->info.reason == E_RCM_JOB_FAIL_REASON_DISK_DELETE_FOR_CSER)
					{
						if((pRcm_instruction->instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_DELETE_ONLY_CSER_RECORDING) != 0)
						{
							/* if the instruction is to delete the recording then remove it without checking anything else */
							stat = PscRcmRemoveProgramByStrategy (job_info.specific_info.recording_info.prog_id, E_DEL_STRATEGY_CANCEL_CSER);
						}
						else
						{
							/* if the instruction is to delete the recording then remove it without checking anything else */
							stat = PscRcmRemoveProgramByStrategy (job_info.specific_info.recording_info.prog_id, E_DEL_STRATEGY_DELETE_CONTENT);
						}
					}
					else
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
					{
					/* if the instruction is to delete the recording then remove it without checking anything else */
					stat = PscRcmRemoveProgram (job_info.specific_info.recording_info.prog_id);
					}
				}
				else if ((pRcm_instruction->instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_MAKE_GHOST) != 0)
				{
					stat = PscRcmMakeProgramGhost (job_info.specific_info.recording_info.prog_id);
				}
				else if ( ((pRcm_instruction->instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_RECORDING) != 0)
					&& ((pRcm_instruction->instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_FORGO) == 0))
				{
						/* cancel the recording, according to RCM request, no need to update the reason since the recording
					 	restarts and it will be updated on the retry attempts.  */
					/*
					   if F_RCM_CLIENT_INSTRUCTION_TYPE_FORGO == XFALSE
					   		Stop recording but keep the recorded content and entry
					 */

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
					{
						XBOOL cancel_recording = XTRUE;

						if((pRcm_instruction->info.reason == E_RCM_JOB_FAIL_REASON_TBC_USER_CANCELLED_WITH_CSER)
							|| (pRcm_instruction->info.reason == E_RCM_JOB_FAIL_REASON_TIC_CANCELLED_WITH_CSER))
						{
							cancel_recording = XFALSE;
						}



						stat = PscRcmStopRecording (job_info.specific_info.recording_info.prog_id,
															cancel_recording,
															conf_reason);
					}
#else
					stat = PscRcmStopRecording (job_info.specific_info.recording_info.prog_id,
														XTRUE,
														conf_reason);
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
				}
				else if (((pRcm_instruction->instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_RECORDING) != 0)
					&& ((pRcm_instruction->instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_FORGO) != 0))
				{
						/* If the event is already stopping don't stop it again (not needed) and don't update the reason */
						stat = Record_FindByProgram(job_info.specific_info.recording_info.prog_id, &rec_handle);

					if (stat == RECORD_ERR_NOT_FOUND)
					{
							stat = X_OK;
					}
					else if (stat == X_OK && rec_handle != RECORD_HANDLE_ILLEGAL)
					{
							stat = Record_GetState(rec_handle, &record_state);
						}

					if (record_state != E_RECORD_STATE_STOPPING)
					{
						/* In this case the RCM requests that recording is stopped due to a conflict */
						/* store the relevant record reason and text */
						stat = PscRcmUpdateRecordReasons (job_info.specific_info.recording_info.prog_id,
																	conf_reason,
															pRcm_instruction -> info.num_jobs,
															pRcm_instruction -> info.job);
						/* stop the recording */
						if (stat == X_OK)
						{
							/* if F_RCM_CLIENT_INSTRUCTION_TYPE_FORGO
									Stop recording also delete the recorded content and entry
							 */
							stat = PscRcmStopRecording (job_info.specific_info.recording_info.prog_id,
																XFALSE,
																conf_reason);
						}
						}
					}
				else
				{
					XDEBUG_ASSERT_ZERO ("Unknown instruction");
				}
			}
				break;

			/* handling of live job */
			case E_RCM_JOB_TYPE_LIVE:
			{
				if ((pRcm_instruction -> instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_END_LIVE) != 0)
				{
					/* need to call epg to stop the live viewing */
					/* notify epg to stop live */
					if (stat == X_OK)
					{
						stat = PscRcmSendClientInstruction (psc_rcm_job_handle, E_XPVR_NOTIFY_END_LIVE, conf_reason);
					}
				}
				else if (((pRcm_instruction -> instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_LIVE) != 0))
				{
                        /* call live module to do snatching */
                        stat = LIVE_RcmInstruction( psc_rcm_job_handle, E_LIVE_RCM_SNATCH );
				}
				else if (((pRcm_instruction -> instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_REPLACE_LIVE) != 0))
				{
                        /* ignore replaced live since live module is closing all live requests on the destination anyway */
				}
				else
				{
					XDEBUG_ASSERT_ZERO ("Unknown instruction");
				}
			}
				break;

			case E_RCM_JOB_TYPE_DATA_ACQUISITION:
			{
				/* snatch the DTune job */
				stat = DTUNE_RcmInstruction( psc_rcm_job_handle, E_DTUNE_RCM_SNATCH );
			}
				break;

			case E_RCM_JOB_TYPE_REVIEW_BUFFER:
			{
				if ((pRcm_instruction -> instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_END_RB) != 0)
				{
					/* send notification to the epg for stopping the RB */
					if (stat == X_OK)
					{
						stat = PscRcmSendClientInstruction (psc_rcm_job_handle, E_XPVR_NOTIFY_END_REVIEW_BUFFER, conf_reason);
					}
				}
				else
				{
					XDEBUG_ASSERT_ZERO ("Unknown instruction");
				}
			}
				break;
#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT

			case E_RCM_JOB_TYPE_TRANSCODE:
			{
				if ((pRcm_instruction -> instruction & F_RCM_CLIENT_INSTRUCTION_TYPE_STOP_TRANSCODE) != 0)
				{
					/* stop the Transcoding job */
					stat = PscRcmStopTranscoding(job_info.specific_info.transcode_info.prog_id,conf_reason);
				}
				else
				{
					XDEBUG_ASSERT_ZERO ("Unknown instruction");
				}
			}
				break;

#endif
			default:
				XDEBUG_ASSERT_ZERO ("unexpected job type");
				break;
		} /* switch */
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmGetNewPayloadBuffer (_out_ PSC_RCM_NOTIFICATION_PAYLOAD **ppRcm_payload_buffer)
/*!<
  \Description: Allocates a new buffer for the RCM callback payload.
  \Parameters:
		pRcm_payload_buffer - the record states timer
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmGetNewPayloadBuffer")

	static XULONG payload_counter = 0; /* counter for setting unique payload ids */
	XSTATUS stat = X_OK;

	/* allocate the next payload buffer in a cyclic queue */
	PscRcmNotificationBuffer[payload_counter % PSC_RCM_MAX_NOTIFICATION_BUFFER_ITEMS].payload_id = payload_counter;
	*ppRcm_payload_buffer = &(PscRcmNotificationBuffer[payload_counter % PSC_RCM_MAX_NOTIFICATION_BUFFER_ITEMS]);
	payload_counter++;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmFindPayloadBuffer ( _in_ XULONG payload_id, _out_ PSC_RCM_NOTIFICATION_PAYLOAD **ppRcm_payload_buffer)
/*!<
  \Description: Finds a payload buffer according to id.
  \Parameters:
		payload_id - the payload id
		ppRcm_payload_buffer - the payload buffer matching the id
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmFindPayloadBuffer")

	XSTATUS stat = X_OK;
	int i = 0;

	*ppRcm_payload_buffer = XNULL;

	/* search for the given payload id in the buffer */
	if (stat == X_OK) {
		for (i=0; i < PSC_RCM_MAX_NOTIFICATION_BUFFER_ITEMS; i++) {
			if (PscRcmNotificationBuffer[i].payload_id == payload_id) {
				*ppRcm_payload_buffer = &(PscRcmNotificationBuffer[i]);
				break;
			}
		}
	}
	/* return error if not found */
	if ((stat == X_OK) && (*ppRcm_payload_buffer == XNULL)) {
		stat = X_ERROR;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmSendRcmCallbackMsg (_in_ PSC_RCM_NOTIFICATION_PAYLOAD *pRcm_payload_buffer)
/*!<
  \Description: Send RCM callback message to the PSC_RCM module.
  \Parameters:
		pRcm_payload_buffer - the RCM callback payload buffer
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmSendRcmCallbackMsg")

	XSTATUS stat = X_OK;
	XMSG msg;

	/* place the relevant parameters in the payload and send the message */
	if (stat == X_OK) {
		msg.PSC_RCM_MSG_TYPE = E_PSC_RCM_MSG_TYPE_RCM_CALLBACK;
		msg.PSC_RCM_MSG_CALLBACK_TYPE = pRcm_payload_buffer -> notify_type;
		msg.PSC_RCM_MSG_PAYLOAD_ID = pRcm_payload_buffer -> payload_id;
		stat = PscRcmSendMsg (&msg);
	}

	return stat;
}

/*----------------------------------------------------------------------------*\
  perform rcm instructions
\*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PscRcmRemoveProgramByStrategy (_in_ XPROGRAM_ID prog_id,
															_in_ E_DEL_STRATEGY strategy)
{
	XDEBUG_DEFINE_FUNC("PscRcmRemoveProgramByStrategy")

	XSTATUS stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	/* obtain catalog handle for the PSC */
	if (stat == X_OK)
	{
		stat = PscRcmGetCatalogHandle (&cat_handle);
	}

	/* locate the program */
	if (stat == X_OK)
	{
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}

	/* remove the tracking if the program is a child event */
	if (stat == X_OK)
	{
		stat = PscRcmDeleteTrack (cat_handle, prog_handle);
	}

	/* remove the program from the PSC */
	/* purchasing should be cancelled for this deletion */
	if (stat == X_OK)
	{
		stat = CATALOG_CommitDeleteItemInternal (cat_handle, prog_handle, strategy);

		/* ignore ASYNCH status - the deletion will be done asynch */
		switch (stat)
		{
			case XSTATUS_ASYNCHRONOUS:
			case W_CATALOG_WAIT_STOP_RECORD:
			case W_CATALOG_WAIT_STOP_PLAY:
			case XCATALOG_WARN_WAIT_STOP_CONVERSION:
				stat = X_OK;
				break;

			default:
				break;
		}
	}

	if (handle_stat == X_OK)
	{
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. prog_id[%d], strategy[0x%x], stat[0x%x]\n", prog_id, strategy, stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmRemoveProgram (_in_ XPROGRAM_ID prog_id)
/*!<
  \Description: Remove a program due to instruction from the RCM module.
  \Parameters:
		prog_id - the program to remove
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC("PscRcmRemoveProgram")

	XSTATUS stat = X_OK;

	stat = PscRcmRemoveProgramByStrategy (prog_id, E_DEL_STRATEGY_CANCEL_SRB);

	XDEBUG_LOW_REPORT_2(0u,"finished. prog_id[%d], stat[0x%x]\n", prog_id, stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmStopRecording (_in_ XPROGRAM_ID prog_id, _in_ XBOOL is_cancel, _in_ XRECORD_REASON conf_reason)
/*!<
  \Description: Stop a currently recording program.
  \Parameters:
		prog_id - the program to stop recording
		is_cancel - whether to cancel a recording or just stop it.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmStopRecording")

	XSTATUS stat = X_OK;
	RECORD_HANDLE rec_handle = RECORD_HANDLE_ILLEGAL;  /* handle for the recording to be stopped */
	XCATHANDLE catalog_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE program_handle = XPROGHANDLE_ILLEGAL;
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
		XUCHAR			*reason_str;

		XBOOL			bIsCSERRecording=XFALSE;
		XBOOL			bIsNormalRecording=XFALSE;
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

	if (stat == X_OK) {
		if (is_cancel == XFALSE) {

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
		if (E_XREC_WARN_REASON_CONFLICT == conf_reason)
		{
			if(stat==X_OK)
			{
				stat = PscRcmGetCatalogHandle (&catalog_handle);
			}

			if ( stat == X_OK)
			{
				stat = XCATALOG_FindById(catalog_handle, &program_handle, prog_id);
			}
			else
			{
				XDEBUG_LOW_REPORT_0 ( 0u, "Catalog handle retrieval failed" );
			}

		/* update record_reason */
			if ( stat == X_OK)
			{
				stat = CATALOG_UpdateRecReason(catalog_handle, program_handle, E_REC_ERR_REASON_REQUESTED, E_XREC_REASON_POLICY_DEFAULT, XTRUE);
			}

		/* call the internal function which does all the work */
			if ( stat == X_OK)
			{
				stat = XPVR_StopCurrentRecording_internal(prog_id);
			}
		}
		else

#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

		{
			/* for a regular stop - call the pvr function that also handles cases of RB */
			stat = XPVR_StopCurrentRecording (prog_id);
			if (stat == PVR_ERR_NOT_RUNNING) {
				stat = PscRcmStopNotRunningRecording (prog_id);
				if (stat==X_OK)
				{
					stat=XCLIENT_NotifyEvent(
								 E_XPVR_NOTIFY_STOP_RECORD,
								 XCONNECTION_INVALID,
								 E_XREC_WARN_REASON_CONFLICT_USER_REQUEST,
								 XCLIENT_ILLEGAL_ID );
				}
			}
			}
		} else {
			/* for cancel - find the record handle and call in record module directly */
			stat = Record_FindByProgram (prog_id, &rec_handle);
			if (stat == X_OK) {
				stat = Record_Stop (rec_handle, XTRUE);
			} else if (stat == RECORD_ERR_NOT_FOUND) {
				if(	conf_reason != E_XREC_ERR_REASON_NO_DISK){

					/* ignore the case when there is no record handle for the program, as there may be some race condition here */
					stat = X_OK;
				}
				/*
				PscRcmStopNotRunningRecording is added for cq 883997
				In full HDD, when trying to book some background (current) event
				DIC will be raised. When user tries to stop current recording
				(RCM assumes this recording is active recording)
				RCM will send stop instruction. For a recording which is not started yet
				when stop instruction received it should be moved to FAILED, so that
				the event will not appear in booked tab.
				 */
				 else{
				stat = PscRcmStopNotRunningRecording(prog_id);
				if(stat==X_OK)
				{
					stat = PscRcmGetCatalogHandle (&catalog_handle);
				}

				if ( stat == X_OK)
				{
					XDEBUG_LOW_REPORT_1 ( 0u, "Catalog handle is %x", catalog_handle );
					stat = XCATALOG_FindById(
								catalog_handle,
								&program_handle,
								prog_id );
				}
				else
				{
					XDEBUG_LOW_REPORT_0 ( 0u, "Catalog handle retrieval failed" );
				}
				if(stat==X_OK)
				{
					XDEBUG_LOW_REPORT_2 ( 0u, "program id %d program handle %d", prog_id, program_handle );

					stat = CATALOG_SetPropBooleanInternal (
													catalog_handle,
													program_handle,
													E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED,
													XFALSE,
													XTRUE);
					if(stat==X_OK)
					{
						XDEBUG_LOW_REPORT_1 ( 0u, "WAIT_FOR_RESCHED is set to XFALSE for prog %d", program_handle );
					}
					else
					{
						XDEBUG_LOW_REPORT_1 ( 0u, "failed to update prog WAIT_FOR_RESCHED for prog %d", program_handle );
					}
				}
				else
				{
					XDEBUG_LOW_REPORT_1 ( 0u, "Failed to get program handle for program %d", prog_id );
				}
				 }
			}
		}
	}

	XDEBUG_LOW_REPORT_4(0u,"finished. prog_id = %d, is_cancel = %d, rec_handle = 0x%x, stat = 0x%x\n",
						prog_id, is_cancel, rec_handle, stat);
	return stat;
}

#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmStopTranscoding (_in_ XPROGRAM_ID prog_id, _in_ XRECORD_REASON conf_reason)
/*!<
  \Description: Stop a transcoding
  \Parameters:
		prog_id - the program to stop transcoding
		conf_reason - conflict reason to stop it.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmStopTranscoding")

	XSTATUS stat = X_OK;
	TRANSCODE_HANDLE tc_handle = TRANSCODE_HANDLE_ILLEGAL;

	/* Search if program is in the record module */
	if (stat == X_OK) {
		stat = Transcode_FindByProgram (prog_id, &tc_handle);
	}
	/* If program is already in the record module - call record */
	if (stat == X_OK) {
		stat = Transcode_Stop(tc_handle, conf_reason);
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. prog_id = %d, tc_handle = 0x%x, stat = 0x%x\n", prog_id, tc_handle, stat);

	return stat;
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmMakeProgramGhost (_in_ XPROGRAM_ID prog_id)
/*!<
  \Description: Set a program as a "ghost" event due to instruction from the RCM module.
  \Parameters:
		prog_id - the program to remove
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmMakeProgramGhost")

	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	/* obtain catalog handle for the PSC */
	if (stat == X_OK) {
		stat = PscRcmGetCatalogHandle (&cat_handle);
	}
	/* lock the catalog */
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	/* locate the program */
	if (stat == X_OK) {
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}
	/* Set the program as "ghost" in the CATALOG */
	if (stat == X_OK) {
		stat = XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, XFALSE);
	}
	if (stat == X_OK) {
		stat = XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, XFALSE);
	}
	if (stat == X_OK) {
		stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SHOW_ITEM, (XULONG) XFALSE);
	}
	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}

	/* unlock the catalog */
	if (cat_lock_stat == X_OK) {
		XCATALOG_Unlock (cat_handle);
	}

	XDEBUG_LOW_REPORT_2(0u,"finished. prog_id = %d, stat = 0x%x\n", prog_id, stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmSendClientInstruction (_in_ PSC_RCM_JOB_HANDLE job_handle, _in_ XNOTIFY_TYPE client_instruction,
											_in_ XRECORD_REASON conf_reason)
/*!<
  \Description: Send an instruction to a client, following an RCM request.
  \Parameters:
		job_handle - the job to which the instruction relates to.
		client_instruction - the instruction to the client.
		conf_reason - the PSC reason for the instruction
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmSendClientInstruction")

	XSTATUS stat = X_OK;
	LIVE_HANDLE live_handle = LIVE_HANDLE_ILLEGAL;  /* handle to the live viewing matching the job handle */
	RB_HANDLE rb_handle = RB_HANDLE_ILLEGAL;   /* handle to the review buffer matching the job handle */
	XCONNECTION xconn = XCONNECTION_INVALID;   /* xconnection to be sent in the message*/
	XPVR_LIVE_CONFIG xpvrLiveConfig;
	XBOOL is_running_priority_valid;
    E_JOB_PRIORITY running_priority;
	XLOCATOR destLocator;
	XLOCATOR srcLocator;
	XULONG 	live_type = XPVR_LIVE_TYPE_MAIN;
#ifdef	XTVSER_FEATURE_FAST_CHANNEL_ZAP
	LIVE_HANDLE live_handles[LIVE_MAX_NUM_OF_HANDLES];  /* handle to the live viewing matching the job handle */
	XUSHORT no_of_live_waiting_for_xcon = 0;
	XSHORT i;
#endif

	/* obtain the xconnection needed for the notifications */
	if (stat == X_OK) {
		switch (client_instruction) {
			case E_XPVR_NOTIFY_END_LIVE:
	              /* search live module */
                stat = LIVE_FindByJobHandle( job_handle, &live_handle );
				/* if there is no live handle, set status as error to simplify code below */
				if ((stat == X_OK) && (live_handle == LIVE_HANDLE_ILLEGAL)) {
					stat = PSC_RCM_ERR_NOT_FOUND;
				}
				if (stat == X_OK) {
					stat = LIVE_GetXcon( live_handle, &xconn );
				}
				if (stat == X_OK) {
					stat = LIVE_GetInfo( live_handle, &srcLocator, &destLocator, &xpvrLiveConfig,
										&is_running_priority_valid, &running_priority ,&live_type);
				}
				/* send notification to the client */
				if (stat == X_OK) {
					stat = XPVR_XCLIENT_NotifyEventByDestination (client_instruction, xconn, conf_reason, XCLIENT_ILLEGAL_ID, &destLocator);
				}
#ifdef	XTVSER_FEATURE_FAST_CHANNEL_ZAP
	            stat = LIVE_FindByWaitForJobHandle( job_handle,LIVE_MAX_NUM_OF_HANDLES, live_handles,&no_of_live_waiting_for_xcon );

				if (stat == X_OK)
				{
					for(i = no_of_live_waiting_for_xcon-1; i >=0 ; i--)
					{
						stat = LIVE_GetXcon(live_handles[i], &xconn );
						if (stat == X_OK)
							stat = LIVE_GetInfo( live_handles[i], &srcLocator, &destLocator, &xpvrLiveConfig,
										&is_running_priority_valid, &running_priority,&live_type);
						if (stat == X_OK)
							stat = XPVR_XCLIENT_NotifyEventByDestination ((XUSHORT)client_instruction, xconn, conf_reason, XCLIENT_ILLEGAL_ID, &destLocator);
            		}
				}
#endif
			break;


			case E_XPVR_NOTIFY_END_REVIEW_BUFFER:
				/* search review buffer module */
                stat = RB_FindByPscRcmJob (job_handle, &rb_handle);
    			if (stat == RB_ERR_NOT_FOUND) {
 					stat = PSC_RCM_ERR_NOT_FOUND;
				}
				if (stat == X_OK) {
					stat = RB_SendRcmMsg (rb_handle, E_XPVR_NOTIFY_END_REVIEW_BUFFER, conf_reason);
				}
				break;
			default:
				XDEBUG_ASSERT_ZERO ("unknown instruction");
				stat = X_ERROR;
		} /* switch */
	}
	/* ignore cases job is not found, because there may be some race conditions here */
    if (stat == PSC_RCM_ERR_NOT_FOUND) {
		stat = X_OK;
	}
	XDEBUG_LOW_REPORT_5(0u,"finished. job_handle = 0x%x, xconn = %d, client_instruction = %d, conf_reason = %d, stat = 0x%x\n",
						job_handle, xconn, client_instruction, conf_reason, stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmRetryRecording (_in_ XPROGRAM_ID prog_id)
/*!<
  \Description: Retry assigning resources for a recording.
  \Parameters:
		prog_id - the program to retry
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmRetryRecording")

	XSTATUS stat = X_OK;
	RECORD_HANDLE rec_handle = RECORD_HANDLE_ILLEGAL;

	/* Search if program is in the record module */
	if (stat == X_OK) {
		stat = Record_FindByProgram (prog_id, &rec_handle);
	}
	/* If program is already in the record module - call record */
	if (stat == X_OK) {
        stat = Record_RetryResourceAllocation (rec_handle);
	} else if (stat == RECORD_ERR_NOT_FOUND) {
        stat = SCHEDULER_RetryRecording (prog_id);
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. prog_id = %d, rec_handle = 0x%x, stat = 0x%x\n", prog_id, rec_handle, stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmDeleteTrack (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Remove a the program tracking functionality.
  \Parameters:
		cat_handle - the catalog handle containing the program
		prog_handle - the program whose tracking functionality should be removed
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmDeleteTrack")

	XSTATUS stat = X_OK;
/* this functionality is only relevant if Series is on */
#ifdef XTVSER_CONFIG_SERIES_ON
	XSTATUS lock_stat = X_ERROR;
	XBOOL is_tracked = XFALSE; /* whether event has child event tracking on */
	XULONG series_id = SER_DEF_ID_NUMBER; /* series ID for the tracking */
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL; /* program id of the program */
	XTIME start_time = XTIME_NULL;  /* program start time */
	XTIME current_time = XTIME_NULL; /* current time */
	XDURATION duration = XDURATION_NULL; /* current duration */

	/* Check whether there is tracking */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_EVENT_TRACKED, &is_tracked);
	}
	/* obtaing the series id, program id, time and duration */
	if ((stat == X_OK) && (is_tracked == XTRUE)) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_SERIES_ID, &series_id);
	}
	if ((stat == X_OK) && (is_tracked == XTRUE)) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_ID, &prog_id);
	}
	if ((stat == X_OK) && (is_tracked == XTRUE)) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME, &(start_time.time));
	}
	if ((stat == X_OK) && (is_tracked == XTRUE)) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION, (XULONG *) &duration);
	}
	if ((stat == X_OK) && (is_tracked == XTRUE)) {
		stat = TDATE_GetCurrent (&current_time);
	}
	/* remove the tracking if event is tracked and not past  */
	if ((stat == X_OK) && (is_tracked == XTRUE) && (series_id != SER_DEF_ID_NUMBER) &&
		(TDATE_Compare (TDATE_Add (start_time, duration), current_time) > 0)) {
		/* Need to unlock before calling track delete to ensure lock order is correct of both series and catalog dbs to avoid deadlocks. */
		lock_stat = PscRcmUnlock();
		stat = lock_stat;
		if (stat == X_OK) {
			stat = TRACK_Delete(series_id, prog_id);
			XDEBUG_LOW_REPORT_3(0u,"after TRACK_Delete. series_id = %d, prog_id = %d, stat = 0x%x\n", series_id, prog_id, stat);
		}
		if (lock_stat == X_OK) {
			stat = PscRcmLock();
		}
	}

	XDEBUG_LOW_REPORT_2(0u,"finished. prog_id = %d, stat = 0x%x\n", prog_id, stat);
#endif /* XTVSER_CONFIG_SERIES_ON */
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmStopNotRunningRecording (_in_ XPROGRAM_ID prog_id)
/*!<
  \Description: "Stop" a recording which is not really recording, done due to instruction from the RCM module.
  \Parameters:
		prog_id - the program to "stop"
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmStopNotRunningRecording")

	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	/* obtain catalog handle for the PSC */
	if (stat == X_OK) {
		stat = PscRcmGetCatalogHandle (&cat_handle);
	}
	/* lock the catalog */
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	/* locate the program */
	if (stat == X_OK) {
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}
	/* If the event is already in recorded state (internal state) then we don't need to do anything */
	if ((stat == X_OK) && (EVENT_InRecordedState (cat_handle, prog_handle) == XFALSE)) {
		/* Event is recorded or partial according to external state, meaning that it needs to be "unresumed". */
		if ((stat == X_OK) && (EVENT_IsRecorded (cat_handle, prog_handle) == XTRUE)) {


			stat = XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_RESUME, XFALSE);

			/* To Fix  ULive00986451 : Changed the position down since the E_XCATALOG_PROP_STRATEGY_RESUME
			was not set to XFASLE, if we first change the E_XCATALOG_PROP_INTERNAL_RECORD_STATUS to
			E_INTERNAL_REC_RECORDED and  set E_XCATALOG_PROP_STRATEGY_RESUME to XFALSE*/

			stat = CATALOG_SetPropNumberInternal (cat_handle,
									  prog_handle,
									  E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
									  (XULONG)E_INTERNAL_REC_RECORDED,
									  XTRUE);
		} else if (stat == X_OK) {
			/* If event is not to be unresumed then it means event didn't start recording yet, so it should be set as failed. */
			stat = CATALOG_SetFailedEvent (cat_handle, prog_handle, E_XREC_ERR_REASON_NO_DISK, E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK);
		}
	}

	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}

	/* unlock the catalog */
	if (cat_lock_stat == X_OK) {
		XCATALOG_Unlock (cat_handle);
	}

	XDEBUG_LOW_REPORT_2(0u,"finished. prog_id = %d, stat = 0x%x\n", prog_id, stat);
	return stat;
}

/*----------------------------------------------------------------------------*\
  notification handling
\*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PscRcm_ChangeLiveTypes(_in_ XUSHORT num_of_live_infos, _in_ LIVE_TYPE_CHANGE_INFO* p_live_change_info)
{
    XDEBUG_DEFINE_FUNC("PscRcm_ChangeLiveTypes")
	XSTATUS stat = X_OK;
	XUSHORT i = 0;

	XDEBUG_LOW_REPORT_1(0u,"ENTER: NoOfLiveInfo[%d]", num_of_live_infos);

	for( i = 0; i < num_of_live_infos; i++)
	{
		int live_type = E_RCM_LIVEJOB_TYPE_MAIN;

		switch(p_live_change_info[i].live_type)
		{
			case XPVR_LIVE_TYPE_FCZ:
				live_type = E_RCM_LIVEJOB_TYPE_FCZ;
				break;

			case XPVR_LIVE_TYPE_PIP:
				live_type = E_RCM_LIVEJOB_TYPE_PIP;
				break;

			case XPVR_LIVE_TYPE_MAIN:
			default:
				live_type = E_RCM_LIVEJOB_TYPE_MAIN;
				break;
		}

		XDEBUG_LOW_REPORT_2(0u,"Changing LiveType for Job[%0x], LiveType[%d]", p_live_change_info[i].job_handle, live_type);
#ifdef XTVSER_FEATURE_FCZ
		stat = RCM_ChangeLiveJobType(p_live_change_info[i].job_handle, live_type);
#endif /*XTVSER_FEATURE_FCZ*/
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmHandleCatalogPropChanged(_in_ PSC_EVENT_DATA * pEventData)
/*!<
  \Description: Handle changes to catalog properties.
  \Parameters:
		pEventData - the change data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmHandleCatalogPropChanged")

	XSTATUS stat = X_OK;
	XSTATUS batch_stat = X_ERROR; /* whether batch update started successfully */
	RCM_JOB_UPDATE_INFO update_info;  /* information regarding the update */
	XBOOL is_exist_batch = XFALSE; /* whether there is a batch update session that can be used */
	RCM_BATCH_UPDATE_HANDLE batch_update_handle = RCM_BATCH_UPDATE_HANDLE_ILLEGAL; /* batch update handle for the batch update session */

	/* check if need to start batch update session - and if so, then start it */
	if (stat == X_OK) {
		stat = PscRcmIsExistingBatchUpdate (&is_exist_batch, &batch_update_handle);
	}
	if ((stat == X_OK) && (is_exist_batch == XFALSE)) {
		batch_stat = PscRcmStartBatchUpdate (&batch_update_handle);
		stat = batch_stat;
	}
	if (stat == X_OK) {
		update_info.type = E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED;
		update_info.specific_info.xcatalog_prop = pEventData->catalog_data.prop_num;
		stat = RCM_UpdateJobByProgID (batch_update_handle, pEventData->catalog_data.prog_id, &update_info);
		if (stat != X_OK) {
			XDEBUG_CAUTION_3(0u,"After calling RCM_UpdateJobByProgID  prog_id = %d, PscRcmBatchUpdateHandle = %d, stat = 0x%x\n",
				pEventData->catalog_data.prog_id, PscRcmBatchUpdateHandle, stat);
		}
	}
	/* close the batch update session if started a new one */
	if (batch_stat == X_OK) {
		batch_stat = PscRcmEndBatchUpdate(batch_update_handle);
	}
	/* handle property changes that affect the psc_rcm module */
	if (stat == X_OK) {
		switch (pEventData->catalog_data.prop_num) {
			case E_XCATALOG_PROP_START_TIME:
			case E_XCATALOG_PROP_DURATION:
	#ifdef RECORD_EXTENSIONS
			case E_XCATALOG_PROP_START_TIME_EXTENSION:
			case E_XCATALOG_PROP_END_TIME_EXTENSION:
	#endif
			case E_XCATALOG_PROP_STRATEGY_RESUME:
			case E_XCATALOG_PROP_MANUAL_RECORD:
			case E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE:
			case E_XCATALOG_PROP_IS_ENABLE_GT_USE:
			case E_XCATALOG_PROP_INTERNAL_RECORD_STATUS:
#ifdef XTVSER_FEATURE_EGT_EXTENSION
			case E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION:
#endif
				/* need to recalculate record states when the relevant properties are changed */
            	stat = PscRcmSendRecordStatesUpdateMsg ();
				break;
#ifdef XTVSER_FEATURE_HDD_EXTENDER


			case E_XCATALOG_PROP_IS_CONTENT_AVAILABLE:
                /*MSCQ1722882 Check PscRcmProgramsInitialized is initialised,so that on No RF
                PscRcmHandleEHDDContentAvailbility() is not called*/
                if(PscRcmProgramsInitialized)
                {
				     stat = PscRcmHandleEHDDContentAvailbility(pEventData->catalog_data.prog_id);
                }
                else
                {
                    stat = X_OK;
                }
				 break;
#if 0
			case E_XCATALOG_PROP_CONTENT_MOVE_STATE:
				 stat = PscRcmHandleEHDDContentTransfer(pEventData->catalog_data.prog_id);
				 break;
#endif
#endif
			default:
				break;
		} /* switch */

	}
	/* ignore the case when the event is not yet registered in the RCM */
	if (stat == PSC_RCM_ERR_NOT_FOUND) {
		stat = X_OK;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmHandleCatalogRefreshed(_in_ PSC_EVENT_DATA * pEventData)
/*!<
  \Description: Handle refresh to catalog entry.
  \Parameters:
		pEventData - the change data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmHandleCatalogRefreshed")

	XSTATUS stat = X_OK;

	UNUSED_ARG(*pEventData)

	if (stat == X_OK) {
		stat = PscRcmSendRecordStatesUpdateMsg ();
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmHandleGuardTimeChanged(void)
/*!<
  \Description: Handle changes to guard time.
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmHandleGuardTimeChanged")

	XSTATUS stat = X_OK;

	/* need to recalculate record states when the GT values are changed */
	if (stat == X_OK) {
    	stat = PscRcmSendRecordStatesUpdateMsg ();
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmHandleRecordStateChanged(_in_ PSC_EVENT_DATA * pEventData)
/*!<
  \Description: Handle changes to record states in the record stm.
  \Parameters:
		pEventData - the change data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmHandleRecordStateChanged")

	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
  	XSTATUS	handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XUCHAR old_record_state = E_RECORD_STATE_UNDEF;   /* the old record state of the program */
	XUCHAR new_record_state = E_RECORD_STATE_UNDEF;   /* the new record state of the program */

	new_record_state = pEventData -> record_state_data.record_state;
	/* search for the program in the internal catalog, used for updating record states */
	if (stat == X_OK) {
		stat = PscRcmGetRecordStatesCatalog (&cat_handle);
	}
	/* lock the catalog before checking the record state and changing it */
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	if (stat == X_OK) {
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, pEventData -> record_state_data.prog_id);
		stat = handle_stat;
	}
	/* obtain the old record state of the program */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropU8 (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_STATE, &old_record_state);
	}
	/* trigger an update to the states of all the programs as this change could impact other programs and also because there
	 	may be a few changes done synchronously. Handle the notification only if there is a real change to the state */
	if ((stat == X_OK) && (old_record_state != new_record_state)) {
		stat = PscRcmSendRecordStatesUpdateMsg ();
		/* if the new state is SGT - make the update immediately because in this state the psc attempts to assign disk */
		if ((new_record_state == E_RECORD_STATE_SGT) && (old_record_state == E_RECORD_STATE_PRE_TUNE)) {
			stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_STATE, new_record_state);
		}
	}

	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	} else if (handle_stat == XCATALOG_WARN_DIDNT_FIND_BY_ID) {
		/* the notification should arrive synchronously, so there shouldn't be a case of program not found */
		XDEBUG_ASSERT_ZERO ("program not in record states catalog");
		stat = X_OK;
	}
	/* unlock the catalog */
	if (cat_lock_stat == X_OK) {
		XCATALOG_Unlock (cat_handle);
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmHandleEITStateChanged(_in_ PSC_EVENT_DATA* pEventData )
/*!<
  \Description: Handle changes to eit state.
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmHandleEITStateChanged")

	XSTATUS stat = X_OK;
	XBOOL is_auto_start_guard_time = XFALSE; /* whether the start GT is set to automatic  */
	XBOOL is_auto_end_guard_time = XFALSE;  /* whether the end GT is set to automatic */
#ifdef XTVSER_FEATURE_EGT_EXTENSION
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS	handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
  XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
#endif

  	UNUSED_ARG(*pEventData)

#ifdef XTVSER_FEATURE_EGT_EXTENSION
	/* search for the program in the internal catalog, used for updating record states */
	if (stat == X_OK) {
		stat = PscRcmGetRecordStatesCatalog (&cat_handle);
	}
	/* lock the catalog before checking the record state and changing it */
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

  if (stat == X_OK) {
    stat = XPVR_GetProgramId (pEventData -> xcon_data.xcon, &prog_id);
  }

	if (stat == X_OK) {
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}

  XDEBUG_LOW_REPORT_3(0u,"prog_id = %d, xconn = %d, stat =%d\n", prog_id, pEventData -> xcon_data.xcon, stat);
#endif
	/* check whether system is in automatic guard time mode or not */
	if (stat == X_OK) {
        stat = XSETUP_GetStartAutoRecordGuardTime (&is_auto_start_guard_time);
	}
	if (stat == X_OK) {
#ifdef XTVSER_FEATURE_EGT_EXTENSION
		stat=CATALOG_GetProgEndAutoGuardTime (cat_handle, prog_handle, &is_auto_end_guard_time);
#else
		stat = XSETUP_GetEndAutoRecordGuardTime (&is_auto_end_guard_time);
#endif /* XTVSER_FEATURE_EGT_EXTENSION */
	}
	/* need to check states of events only if the GT mode is automatic, otherwise there is no effect on the states */
	if ((stat == X_OK) && ((is_auto_start_guard_time == XTRUE) || (is_auto_end_guard_time == XTRUE))) {
		stat = PscRcmSendRecordStatesUpdateMsg ();
	}

#ifdef XTVSER_FEATURE_EGT_EXTENSION
	if (handle_stat == X_OK)
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);

	/* unlock the catalog */
	if (cat_lock_stat == X_OK) {
		XCATALOG_Unlock (cat_handle);
	}
#endif

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmHandleLiveStopping(_in_ PSC_EVENT_DATA * pEventData)
/*!<
  \Description: Handle the notfication that live viewing is now stopping.
  \Parameters:
		pEventData - the live viewing notification data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmHandleLiveStopping")

	XSTATUS stat = X_OK;
	PSC_RCM_JOB_HANDLE job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL; /* psc_rcm job handle for the live viewing job */
	XBOOL live_waiting_for_job = XFALSE;
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
	LIVE_HANDLE live_handles[LIVE_MAX_NUM_OF_HANDLES];	/* handle to the live viewing matching the job handle */
	XUSHORT no_of_live_waiting_for_xcon = 0;
	XSTATUS status = X_OK;
#endif

	/* obtain job handle for the live viewing */
	if (stat == X_OK) {
		stat = LIVE_GetJobHandle ((LIVE_HANDLE) pEventData -> live_data.live_handle, &job_handle);
	}

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
	status = LIVE_FindByWaitForJobHandle(job_handle,LIVE_MAX_NUM_OF_HANDLES, live_handles,&no_of_live_waiting_for_xcon);

	if(job_handle == PSC_RCM_JOB_HANDLE_ILLEGAL)
	{
		/* The pEventData -> live_data.live_handle is waiting for this job.
		Check whether any one else is also waiting for this job other than  it */
		if((status == X_OK) && (no_of_live_waiting_for_xcon > 1))
		{
			live_waiting_for_job = XTRUE;
		}/* Find the proper owner of this job */
		else if((LIVE_FindByJobHandle(job_handle,live_handles) == X_OK) &&
				(live_handles[0] != LIVE_HANDLE_ILLEGAL))
		{
			/* live_handles[0] is the owner of the job handle. Check whether this live can
			call PscRcmBeginReleasingTuner later then make the flag as TRUE*/
			if(LIVE_CanCallBeginReleasingTuner(live_handles[0]))
			{
				live_waiting_for_job = XTRUE;
			}
		}
	}
	else
	{
		/* pEventData -> live_data.live_handle currently owns this job. Check whether any one is waiting for this job*/
		if((status == X_OK) && (no_of_live_waiting_for_xcon))
			live_waiting_for_job = XTRUE;
	}
#endif

	if((stat == X_OK)&& (!live_waiting_for_job))
	{
		/* notify rcm the job is about to release tuner */
		if (stat == X_OK) {
			stat = PscRcmBeginReleasingTuner (job_handle);
		}
	}
#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u)
	else
	{
		XDEBUG_LOW_REPORT_2(0u,"Not called PscRcmBeginReleasingTuner for"
								"live_handle = %d, job_handle = 0x%x since it is"
								" wanted by another live\n",pEventData ->live_data.live_handle,
								job_handle);
	}
#endif

	XDEBUG_LOW_REPORT_3(0u,"finished. live_handle = %d, job_handle = 0x%x, stat = 0x%x\n",
						pEventData -> live_data.live_handle, job_handle, stat);

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmHandleRecordStopping(_in_ PSC_EVENT_DATA * pEventData)
/*!<
  \Description: Handle the notfication that recording is now stopping.
  \Parameters:
		pEventData - the recording notification data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmHandleRecordStopping")

	XSTATUS stat = X_OK;
	PSC_RCM_JOB_HANDLE job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL; /* psc_rcm job handle for the recording program job */

	/* obtain job handle for the recording program */
	if (stat == X_OK) {
		stat = PSC_RCM_FindRecordJobByProgId (pEventData -> play_record_data.prog_id, &job_handle);
	}
	/* notify rcm the job is about to release tuner */
	if (stat == X_OK) {
		stat = PscRcmBeginReleasingTuner (job_handle);
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. prog_id = %d, job_handle = 0x%x, stat = 0x%x\n",
						pEventData -> play_record_data.prog_id, job_handle, stat);

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmHandleRecordEnded(_in_ PSC_EVENT_DATA * pEventData)
/*!<
  \Description: Handle the notfication that recording has ended.
  \Parameters:
		pEventData - the recording notification data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmHandleRecordEnded")

	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
  	XSTATUS	handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	/* search for the program in the internal catalog, used for updating record states */
	if (stat == X_OK) {
		stat = PscRcmGetRecordStatesCatalog (&cat_handle);
	}
	/* lock the catalog before checking the record state and changing it */
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	if (stat == X_OK) {
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, pEventData -> play_record_data.prog_id);
		stat = handle_stat;
	}
	/* if program that just ended is in the catalog, that means we need to retest the recording states, otherwise - no need */
	if (stat == X_OK) {
		stat = PscRcmSendRecordStatesUpdateMsg ();
		XDEBUG_LOW_REPORT_2(0u,"sending state refresh message. prog_id = %d, stat = 0x%x\n",
							pEventData -> play_record_data.prog_id, stat);
	}
	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	} else if (handle_stat == XCATALOG_WARN_DIDNT_FIND_BY_ID) {
		stat = X_OK;
	}
	/* unlock the catalog */
	if (cat_lock_stat == X_OK) {
		XCATALOG_Unlock (cat_handle);
	}

	XDEBUG_LOW_REPORT_2(0u,"finished. prog_id = %d, stat = 0x%x\n",
						pEventData -> play_record_data.prog_id, stat);

    return stat;
}
/*----------------------------------------------------------------------------*\
  handling rcm related functionality
\*----------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmInitPrograms (void)
/*!<
  \Description: Perform required initializations for all the programs in the catalog.
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmInitPrograms")

	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;  /* catalog of all psc programs */
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;  /* the program currently being handled */
	XRECORD_REASON  reason = E_XREC_ERR_REASON_OK;
#if  defined(XTVSER_FEATURE_PDL) || defined(XTVSER_FEATURE_BDL)
	XBOOL is_cimp = XFALSE;			/* indicates whether the program is a Content IMPort. */
	XBOOL is_bdl = XFALSE;
#endif
	PSC_RCM_JOB_HANDLE psc_rcm_job = PSC_RCM_JOB_HANDLE_ILLEGAL; /* the job created for the program */
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XUCHAR		event_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
	XBOOL is_content_available=XFALSE;
#else
	XUCHAR		event_file_name[XFILE_NAME_MAX_LEN]="";
#endif
	XULONG num_items = 0;   /* number of items in the catalog */
    XULONG internal_rec_status = E_INTERNAL_REC_NONE;
    XULONG event_status = E_XEVENT_STAT_ILLEGAL;
	XBOOL Is_exist= XFALSE;
    XBOOL release_tuner = XFALSE ;
	 XBOOL          resumestatus = XFALSE;
	 XBOOL			tempresumestatus=XFALSE;

	int i = 0;



	/* obtain the catalog */
	if (stat == X_OK) {
		stat = PscRcmGetCatalogHandle (&cat_handle);
	}
	/* lock the catalog before making a loop over it */
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}

	/* Set the flag to TRUE which will be used to validate if the CreateJob call is valid or not */
	if(stat == X_OK)
	{
		XDEBUG_LOW_REPORT_0 ( 0u, "RCM job creation started" );
		PscRcmProgramsInitialized = XTRUE;
	}

	/* loop over all items in the catalog */
	if (stat == X_OK) {
		stat = XCATALOG_GetNumItems (cat_handle, &num_items);
	}
	if (stat == X_OK) {
		for (i=0; i < (int)(num_items); i++) {
			handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
			stat = handle_stat;
			if (stat == X_OK) {
				stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
			}

			/* If the event status is TO_RECORD and the internal is PART_RECORDED, RCM will allocate tuner */
			/* Only in this case, PSC_RCM will release the tuner that should be allocated only by record module */
	        if (stat == X_OK)
                 stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);


            if (stat == X_OK)
                 stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) &internal_rec_status);
			if (stat == X_OK)
                 stat = XCATALOG_GetPropBool( cat_handle,  prog_handle, E_XCATALOG_PROP_STRATEGY_RESUME, &resumestatus );
/* Newco DB curruption changes MSCQ2337498*/
			if((stat == X_OK)&&((internal_rec_status < E_INTERNAL_REC_NONE)||(internal_rec_status>E_INTERNAL_LIVE_CHANNEL))){
				reason = E_XREC_WARN_REASON_RECORD_FAILED;
					stat = CATALOG_SetFailedEvent       (cat_handle,
													 prog_handle,
													 reason,
													 E_XREC_REASON_POLICY_DEFAULT);
			XDEBUG_LOW_REPORT_3(0u,"internal record status is illegal val %d prog_handle =%d, stat = %d\n",internal_rec_status,prog_handle,stat);
			}
			tempresumestatus = resumestatus;
			/*PFR sets resume state even for past events, so turning off the property here*/
			if(resumestatus && EVENT_IsPast(cat_handle,  prog_handle))
			{
				stat = XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_RESUME, XFALSE);
				resumestatus = XFALSE;

				if(stat == X_OK)
				#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
				stat=CATALOG_GetProgramFileName(cat_handle, prog_handle, event_file_name);
				#else
				stat = XPVR_GetFileNameProperty(cat_handle, prog_handle, event_file_name);
				#endif

				if(stat == X_OK)
				stat = PANEL_IsFileExist (event_file_name,&Is_exist);

				if((stat == X_OK) && (!Is_exist))
				{
	 				reason = E_XREC_ERR_REASON_TIME_PASSED;
					stat = CATALOG_SetFailedEvent       (cat_handle,
													 prog_handle,
													 reason,
													 E_XREC_REASON_POLICY_DEFAULT);

					if(stat != X_OK)
					{
						 /* event should not be re booked by the scheduler */
						stat = CATALOG_SetPropNumberInternal (cat_handle,
												  prog_handle,
												  E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
												  (XULONG)E_INTERNAL_REC_NONE,
												  XTRUE);

						 /* set the event status to be corrupted */
						stat = CATALOG_SetPropNumberInternal(cat_handle,
															  prog_handle,
															  E_XCATALOG_PROP_EVENT_STATUS,
															  (XULONG) E_XEVENT_STAT_FAILED_RECORDING_CORRUPTED,
															  XTRUE);

						XDEBUG_LOW_REPORT_2(0u,"Status set for failed corrupted prog_handle =%d, stat = %d\n",prog_handle,stat);
					}
				}
			}


			XDEBUG_LOW_REPORT_3(0u,"prog_id = %d internal_rec_status = %d  event_status =%d", prog_id, internal_rec_status, event_status);
      /*Set release_tuner to XTRUE also in case STRATEGY_RESUME is set.This is done since PFR events
        will get tuner and disk in this case and this will lead to assert in PscRcmAssignFixedDisk */
            if ((stat == X_OK)  && ((((event_status == E_XEVENT_STAT_PARTIAL_RECORDED) || (event_status == E_XEVENT_STAT_RECORDED))
								&& (internal_rec_status == E_INTERNAL_REC_TO_RECORD)) || (resumestatus == XTRUE))) {
				release_tuner = XTRUE;
            } else {
				release_tuner = XFALSE;
			}

#if  defined(XTVSER_FEATURE_PDL) || defined(XTVSER_FEATURE_BDL)

			/* PDL Iteration 2 stub: RCM jobs should not be created for PDL's - even completed downloads. */
			stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, &is_cimp);
#ifdef XTVSER_FEATURE_BDL
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &is_bdl);
#endif
			/* only for regular and BDL events (not for PDL) */
			if ((stat == X_OK) && (is_cimp == XFALSE || is_bdl == XTRUE)) {
#endif
#ifdef XTVSER_FEATURE_HDD_EXTENDER
			stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,&is_content_available);
			if((stat == X_OK) && (is_content_available == XTRUE))
			{
#endif
				if (stat == X_OK) {
					/* need to create a job for every non-PDL program */
					stat = PSC_RCM_CreateRecordJob (prog_id, &psc_rcm_job);
				}

				/* for recorded non-rb events, assign fixed disk, rb events will be deleted anyway so no need to deal with them */
				/* 2SR,PB then reboot leads to blue screen
				 * NOTE: The fix of verifyign the event 'resume status' is just a *PATCH*. need to
				 * identify and fix the issue in a more opt way.
				 */
				XDEBUG_LOW_REPORT_3(0u,"Prog: %d resumestate %d eventelapsed %d", prog_handle, EVENT_IsPast(cat_handle,  prog_handle),resumestatus);

				/*
				 Following code added to fix the 884557. Which is specific to DVR lite projects
				 Initially PscRcmAssignFixedDisk called for all recorded events.

				 If the event is a past event or user stopped the recording explictly,
				 	there is no need to assign all the resources (RCM open credit). Only disc should be assigned
				 otherwise (for all events which is expected to continue after rebooting)
				 	all the resources including tuner & disc should be assigned (RCM fixed disc)

				 In RCM depending on the E_XCATALOG_PROP_INTERNAL_RECORD_STATUS property, either open credit or fixed disc alone
				 will be assigned.
				 	RCM_AssignJobResources checks the E_XCATALOG_PROP_INTERNAL_RECORD_STATUS. If the value is E_INTERNAL_REC_RECORDED
				 	only disc is assigned. If it is E_INTERNAL_REC_TO_RECORD, both tuner and disc will be allocated.

				 On conflict OSD if user prefers to stop the recording, if OPEN credit is assigned, the record will be deleted
				 The code is added to avoid that

				 */


				if ((stat == X_OK) && \
					(EVENT_IsRecorded (cat_handle, prog_handle) == XTRUE)&&\
					(CATALOG_IsReviewBuffer (cat_handle, prog_handle) == XFALSE))

				{
					/* If event is past event or explictly stopped, assign fixed disk directly*/
					if(EVENT_IsPast(cat_handle,  prog_handle)||(tempresumestatus==XFALSE))
					{
						XDEBUG_LOW_REPORT_1( 0u, "PscRcmAssignFixedDisk CALLED FOR JOB[%08x] PAST EVENT", psc_rcm_job  );
						stat = PscRcmAssignFixedDisk (psc_rcm_job, release_tuner);

					}
					else if((EVENT_IsPast(cat_handle,  prog_handle)==XFALSE)&&(tempresumestatus==XTRUE))
					{
						 /* if the event is not past event i.e still recording is going on */
						 /* Change the recording state to REC_RECORDED. so that fixed disc will be assigned */
						XDEBUG_LOW_REPORT_1( 0u, "Event is currently recording. internal rec state is %d", internal_rec_status  );
						stat = CATALOG_SetPropNumberInternal (
											cat_handle,prog_handle,
											E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
											(XULONG )E_INTERNAL_REC_RECORDED,
											XTRUE);
						if(stat==X_OK)
						{
							stat = PscRcmAssignFixedDisk (psc_rcm_job, release_tuner);
						}

						stat = CATALOG_SetPropNumberInternal (
											cat_handle,prog_handle,
											E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
											(XULONG )internal_rec_status,
											XTRUE);
					}

				}
#ifdef XTVSER_FEATURE_HDD_EXTENDER
			}
#endif
#if  defined(XTVSER_FEATURE_PDL) || defined(XTVSER_FEATURE_BDL)
			}
#endif

			if (handle_stat == X_OK) {
				XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
			}
			if (stat != X_OK) {
				break;
			}
		}
	}


	/* unlock the catalog */
	if (cat_lock_stat == X_OK) {
		XCATALOG_Unlock (cat_handle);
	}

	XDEBUG_LOW_REPORT_2(0u,"finished. num_items = %d, stat = 0x%x\n", num_items, stat);

	return stat;

}

#ifdef XTVSER_FEATURE_HDD_EXTENDER

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmHandleEHDDContentAvailbility(_in_ XPROGRAM_ID prog_id)
/*!<
  \Description: Handles the content availblity property change of an eHDD record.
  \Parameters:
		prog_id - Updated program ID.
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PscRcmHandleEHDDContentAvailbility")

	XSTATUS stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XULONG content_move_status = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;
	XBOOL is_content_available=XFALSE;
	PSC_RCM_JOB_HANDLE psc_rcm_job = PSC_RCM_JOB_HANDLE_ILLEGAL;

	/* obtain catalog handle for the PSC */
	if (stat == X_OK) {
		stat = PscRcmGetCatalogHandle (&cat_handle);
	}

	if( cat_handle != XCATHANDLE_ILLEGAL) {
	/* locate the program */
		if (stat == X_OK) {
			handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
			stat = handle_stat;
		}
		if (stat == X_OK) {
			stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_MOVE_STATE, (XULONG *)&content_move_status);
		}
		/*Handle content availblity property change only for eHDD record*/
		if ((stat == X_OK) && (content_move_status == E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE)) {
			stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_CONTENT_AVAILABLE, &is_content_available);
			if((stat == X_OK) && (is_content_available == XTRUE)){
				stat = PSC_RCM_CreateRecordJob (prog_id, &psc_rcm_job);
				if(stat == X_OK)
					stat = PscRcmAssignFixedDisk (psc_rcm_job, XTRUE);
			}
			else if((stat == X_OK) && (is_content_available == XFALSE)){
				if (stat == X_OK)
				   stat = PSC_RCM_FindRecordJobByProgId(prog_id, &psc_rcm_job);
				if (stat == X_OK)
				   stat = PSC_RCM_DestroyJob(psc_rcm_job);
			}
		}
		if (handle_stat == X_OK) {
			XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		}
	}
	XDEBUG_LOW_REPORT_2(0u,"finished. prog_id = %d, stat = 0x%x\n", prog_id, stat);
	return stat;

}

#if 0

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmHandleEHDDContentTransfer(_in_ XPROGRAM_ID prog_id)
/*!<
  \Description: Handles the content move property change of an eHDD record.
  \Parameters:
		prog_id - Updated program ID.
  \Returns: XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PscRcmHandleEHDDContentTransfer")

	XSTATUS stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XULONG content_move_status = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;
	PSC_RCM_JOB_HANDLE psc_rcm_job = PSC_RCM_JOB_HANDLE_ILLEGAL;

	/* obtain catalog handle for the PSC */
	if (stat == X_OK) {
		stat = PscRcmGetCatalogHandle (&cat_handle);
	}
	/* locate the program */
	if (stat == X_OK) {
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_MOVE_STATE, (XULONG *)&content_move_status);
	}
	/*Handle content move property change only for eHDD record*/
	if ((stat == X_OK) && (content_move_status == E_XCATALOG_CONTENT_MOVE_STATE_COMPLETE)) {
		stat = PSC_RCM_FindRecordJobByProgId(prog_id, &psc_rcm_job);
		if (stat == X_OK)
			stat = PSC_RCM_ReleaseDisk(psc_rcm_job);
		if (stat == X_OK)
			stat = PscRcmAssignFixedDisk (psc_rcm_job, XTRUE);
	}
	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}

	XDEBUG_LOW_REPORT_2(0u,"finished. prog_id = %d, stat = 0x%x\n", prog_id, stat);
	return stat;

}
#endif
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmAssignFixedDisk (_in_ PSC_RCM_JOB_HANDLE job_handle, _in_ XBOOL release_tuner)
/*!<
  \Description: Assign fixed disk for the given job.
  \Parameters:
 		psc_rcm_job_handle - the job to assign disk for.
		release_tuner - if the tuner should be released.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmAssignFixedDisk")

	XSTATUS stat = X_OK;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL; /* the rcm job handle for the given job */
	RCM_RESOURCE_USES_ASSIGNMENT_SET resources_allocated; /* the set of resources assigned for that job */
	RCM_ASSIGNMENT_REQUEST_STATUS rcm_request_status = E_RCM_ASSIGNMENT_REQUEST_STATUS_UNDEF; /* status returned by assignment request */
    RCM_JOB_FAIL_REASON_INFO  failure_info;    /* information regarding denial in case disk allocation failed for the job */
	int i = 0;
	int j = 0;
	XBOOL is_disk_assigned = XFALSE;  /* whether fixed disk was assigned for the job */
	XBOOL is_tuner_assigned = XFALSE;  /* whether tuner was assigned for the job */

	/* obtain the rcm job handle for that job */
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
	}
	/* call rcm to assign resources for the job */
	if (stat == X_OK) {
		stat = RCM_AssignJobResources (rcm_job_handle, &resources_allocated, &rcm_request_status, &failure_info);
        XDEBUG_LOW_REPORT_3(0u,"After calling RCM_AssignJobResources: rcm_job_handle = 0x%x, rcm_request_status = %d, stat = 0x%x\n",
						rcm_job_handle, rcm_request_status, stat);
	}
	/* verify that fixed disk was allocated for the job */
	if (stat == X_OK) {
		for (i = 0; i < resources_allocated.num_assignments; i++) {
			if ((resources_allocated.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_DISK) != 0) {
				for ( j = 0; j < resources_allocated.resource_assignments[i].num_uses; j++) {
					if ((resources_allocated.resource_assignments[i].use_assignments[j].resource_use.use_type ==
							E_RCM_USE_TYPE_DISK_SPACE) &&
						(resources_allocated.resource_assignments[i].use_assignments[j].state ==
							E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED)	) {

						is_disk_assigned = XTRUE;
						break;
					}
				}
				if (is_disk_assigned == XTRUE) {
					break;
				}
			}
		}
	}

	/* Check if the tuner should be released */
	if ((resources_allocated.num_assignments > 1) && (release_tuner == XTRUE)) {

		XDEBUG_LOW_REPORT_0(0u,"More than 1 resource has been allocated and the tuner can be released if needed ");

		/* verify that tuner was allocated for the job */
		if (stat == X_OK) {
			for (i = 0; i < resources_allocated.num_assignments; i++) {
				if ((resources_allocated.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_TUNER) != 0) {
					is_tuner_assigned = XTRUE;
				}
			}
		}


		if (is_tuner_assigned == XTRUE) {
			XDEBUG_LOW_REPORT_0(0u,"1 tuner is allocated, calling ");
			stat = PSC_RCM_ReleaseTuner(job_handle);
		}

		if (stat == X_OK) {
			resources_allocated.num_assignments --;
		}
	}

	/* no more resources are expected to be allocated except the fixed disk */
	XDEBUG_ASSERT ((resources_allocated.num_assignments == 1) && (is_disk_assigned == XTRUE));

	/* if disk wasn't assigned for the job, return an error */
	if ((stat == X_OK) && (is_disk_assigned != XTRUE)) {
		stat = X_ERROR;
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. job_handle = 0x%x, is_disk_assigned = %d, stat = 0x%x\n",
						job_handle, is_disk_assigned, stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmBeginReleasingTuner(_in_ PSC_RCM_JOB_HANDLE job_handle)
/*!<
  \Description: Notify RCM that a job had begun a process that will result in
				releasing tuner and opeb-credit disk.
  \Parameters:
		job_handle - the handle of the job about to release tuner
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmBeginReleasingTuner")

	XSTATUS stat = X_OK;
	XRCM_JOB_HANDLE rcm_job_handle = XRCM_JOB_HANDLE_ILLEGAL;  /* rcm job handle for the job */
	RCM_RESOURCE_USES_ASSIGNMENT_SET releasing_resource_set;  /* the set of resources being released */
	RCM_JOB_INFO job_info;   /* information about the job from the rcm */
	int i = 0;
	int j = 0;

	/* obtain rcm job handle*/
	if (stat == X_OK) {
		stat = PscRcmGetRcmHandle (job_handle, &rcm_job_handle);
	}
	/* obtain the job information */
	if (stat == X_OK) {
		stat = RCM_GetJobInfo (rcm_job_handle, &job_info);
	}
	/* prepare a list of all the resources being released - tuner and disk open-credit */
	if (stat == X_OK) {
		releasing_resource_set.num_assignments = 0;
		for (i=0; i < job_info.assignment.num_assignments; i++) {
			if ((job_info.assignment.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_TUNER) != 0) {
				memcpy (&(releasing_resource_set.resource_assignments[releasing_resource_set.num_assignments]),
							&(job_info.assignment.resource_assignments[i]), sizeof (RCM_RESOURCE_USES_ASSIGNMENT));
				releasing_resource_set.num_assignments ++;
			} else if ((job_info.assignment.resource_assignments[i].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_DISK) != 0) {
						for ( j = 0; j < job_info.assignment.resource_assignments[i].num_uses; j++) {
							if (job_info.assignment.resource_assignments[i].use_assignments[j].resource_use.use_type ==
									E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE) {

								memcpy (&(releasing_resource_set.resource_assignments[releasing_resource_set.num_assignments].resource_identifier),
										&(job_info.assignment.resource_assignments[i].resource_identifier),
				    					sizeof (RCM_RESOURCE_IDENTIFIER));
								releasing_resource_set.resource_assignments[releasing_resource_set.num_assignments].num_uses = 1;
								memcpy (&(releasing_resource_set.resource_assignments[releasing_resource_set.num_assignments].use_assignments[0]),
										&(job_info.assignment.resource_assignments[i].use_assignments[j]),
										sizeof (RCM_USE_ASSIGNMENT));

								releasing_resource_set.num_assignments ++;
								break;
							}
						} /* for j  */
			}
		} /* for i*/
	}

	/* Assert only if stat is OK. If not, the released_resource_set may not be valid. */
	if (stat == X_OK) {
		XDEBUG_ASSERT (releasing_resource_set.num_assignments <= RCM_MAX_RESOURCES_IN_SET);
	}

	/* if found relevant resources currently releasing - call rcm to notify about the releasing */
	if ((stat == X_OK) && (releasing_resource_set.num_assignments > 0)) {
		stat = RCM_BeginReleasing(rcm_job_handle, &releasing_resource_set);
		XDEBUG_LOW_REPORT_3(0u,"After calling RCM_BeginReleasing: rcm_job_handle = 0x%x, num_assignments = %d, stat = 0x%x\n",
							rcm_job_handle, releasing_resource_set.num_assignments, stat);
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. job_handle = 0x%x, num_resources releasing = %d, stat = 0x%x\n",
						job_handle, releasing_resource_set.num_assignments, stat);

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmIsExistingBatchUpdate (_out_ XBOOL *pIs_exist_batch, _out_ RCM_BATCH_UPDATE_HANDLE *pRcm_batch_update_handle)
/*!<
  \Description: Check whether there is a batch update session to use and return the handle in case one exists.
  \Parameters:
 		pIs_exist_batch - whether to use the existing batch update session.
	   	pRcm_batch_update_handle - the rcm batch update handle for the batch update to be used
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmIsExistingBatchUpdate")

	XSTATUS stat = X_OK;

	*pRcm_batch_update_handle = RCM_BATCH_UPDATE_HANDLE_ILLEGAL;
	*pIs_exist_batch = XFALSE;

	/* start the batch update session in the rcm */
	if ((stat == X_OK) && (PscRcmCurrentBatchUpdateHandle > (-1))) {
		*pRcm_batch_update_handle = PscRcmBatchUpdateHandle[PscRcmCurrentBatchUpdateHandle];
		*pIs_exist_batch = XTRUE;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmStartBatchUpdate (_out_ RCM_BATCH_UPDATE_HANDLE *pRcm_batch_update_handle)
/*!<
  \Description: Start batch update in the RCM.
  \Parameters:
	   pRcm_batch_update_handle - the rcm batch update handle for the batch update that started
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmStartBatchUpdate")

	XSTATUS stat = X_OK;

	*pRcm_batch_update_handle = RCM_BATCH_UPDATE_HANDLE_ILLEGAL;
	/* increase current batch update pvr_index */
	PscRcmCurrentBatchUpdateHandle ++;

	/* rcm batch handle should be null at this point */
	XDEBUG_ASSERT (PscRcmCurrentBatchUpdateHandle < PSC_RCM_MAX_BATCH_HANDLES);
	XDEBUG_ASSERT (PscRcmBatchUpdateHandle[PscRcmCurrentBatchUpdateHandle] == RCM_BATCH_UPDATE_HANDLE_ILLEGAL);

	/* start the batch update session in the rcm */
	if (stat == X_OK) {
		stat = RCM_BeginBatchUpdate (&(PscRcmBatchUpdateHandle[PscRcmCurrentBatchUpdateHandle]));
		*pRcm_batch_update_handle = PscRcmBatchUpdateHandle[PscRcmCurrentBatchUpdateHandle];
		if (stat != X_OK) {
			XDEBUG_CAUTION_3(0u,"After calling RCM_BeginBatchUpdate  PscRcmCurrentBatchUpdateHandle = %d, PscRcmBatchUpdateHandle = %d, stat = 0x%x\n",
								PscRcmCurrentBatchUpdateHandle, PscRcmBatchUpdateHandle[PscRcmCurrentBatchUpdateHandle], stat);
		}
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmEndBatchUpdate (_in_ RCM_BATCH_UPDATE_HANDLE rcm_batch_update_handle)
/*!<
  \Description: End batch update in the RCM.
  \Parameters:
			rcm_batch_update_handle - the handle of the batch update to end.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmEndBatchUpdate")

	XSTATUS stat = X_OK;

	UNUSED_ARG(rcm_batch_update_handle)

	/* there is only one batch update handle */
	XDEBUG_ASSERT (PscRcmBatchUpdateHandle[PscRcmCurrentBatchUpdateHandle] == rcm_batch_update_handle);

	/* end the batch update session in the rcm */
	if (stat == X_OK) {
		if (PscRcmBatchUpdateHandle[PscRcmCurrentBatchUpdateHandle] != RCM_BATCH_UPDATE_HANDLE_ILLEGAL) {
			stat = RCM_EndBatchUpdate (PscRcmBatchUpdateHandle[PscRcmCurrentBatchUpdateHandle]);
			if (stat != X_OK) {
				XDEBUG_CAUTION_3(0u,"After calling RCM_EndBatchUpdate  PscRcmCurrentBatchUpdateHandle = %d, PscRcmBatchUpdateHandle = %d, stat = 0x%x\n",
								PscRcmCurrentBatchUpdateHandle, PscRcmBatchUpdateHandle[PscRcmCurrentBatchUpdateHandle], stat);
			}
		} else {
			XDEBUG_ASSERT (PscRcmBatchUpdateHandle[PscRcmCurrentBatchUpdateHandle] != RCM_BATCH_UPDATE_HANDLE_ILLEGAL);
			stat = X_ERROR;
		}
	}

	/* set the batch update handle to null - for safety */
	PscRcmBatchUpdateHandle[PscRcmCurrentBatchUpdateHandle] = RCM_BATCH_UPDATE_HANDLE_ILLEGAL;
	/* decrease current batch update pvr_index */
	PscRcmCurrentBatchUpdateHandle --;
	XDEBUG_ASSERT (PscRcmCurrentBatchUpdateHandle >= (-1));

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmNotifyDiskOutOfSpace (void)
/*!<
  \Description: Notify the RCM disk is running out of space.
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmNotifyDiskOutOfSpace")

	XSTATUS stat = X_OK;
	RCM_RESOURCE_UPDATE_INFO resource_update_info; /* the rcm update information */

	/* obtain the free disk space */
	if (stat == X_OK) {
		stat = XUTIL_DiskFreeSizeInKB ((XULONG *) &(resource_update_info.specific_info.disk_info.event_info.total_kb_left));
	}
	/* notify rcm about the disk running out of space */
	if (stat == X_OK) {
		resource_update_info.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;
		resource_update_info.resource_identifier.host_id = RCM_SINGLE_HOST;
		resource_update_info.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
		resource_update_info.event = E_RCM_RESOURCE_UPDATE_EVENT_PASSED_THRESHOLD;
		/* set quota id to illegal when called for the whole disk */
		resource_update_info.specific_info.disk_info.quota_part_handle  = XQUOTA_PART_ILLEGAL;
		stat = RCM_UpdateResource (&resource_update_info);
		XDEBUG_LOW_REPORT_2(0u,"After calling RCM_UpdateResource  free disk = %d, stat = 0x%x\n",
								resource_update_info.specific_info.disk_info.event_info.total_kb_left, stat);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmNotifyQuotaOutOfSpace (_in_ XQUOTA_PART_HANDLE part_handle)
/*!<
  \Description: Notify the RCM a specific disk quota is running out of space.
  \Parameters:
		quota_id - the id of the quota which is running out of space
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmNotifyQuotaOutOfSpace")

	XSTATUS stat = X_OK;
	RCM_RESOURCE_UPDATE_INFO resource_update_info; /* the rcm update information */

	/* obtain the free space in the quota */
	if (stat == X_OK) {
		stat = XQUOTA_GetFreeSizeInKB (part_handle,
										(XULONG *) &(resource_update_info.specific_info.disk_info.event_info.total_kb_left));
	}
	/* notify rcm about the quota running out of space */
	if (stat == X_OK) {
		resource_update_info.resource_identifier.resource_type = F_RCM_RESOURCE_TYPE_DISK;
		resource_update_info.resource_identifier.host_id = RCM_SINGLE_HOST;
		resource_update_info.resource_identifier.instance_id = RCM_RESOURCE_INSTANCE_ID_ILLEGAL;
		resource_update_info.event = E_RCM_RESOURCE_UPDATE_EVENT_PASSED_THRESHOLD;
		resource_update_info.specific_info.disk_info.quota_part_handle  = part_handle;
		stat = RCM_UpdateResource (&resource_update_info);
		XDEBUG_LOW_REPORT_3(0u,"After calling RCM_UpdateResource  part_handle = %d, free space = %d, stat = 0x%x\n",
								part_handle, resource_update_info.specific_info.disk_info.event_info.total_kb_left, stat);
	}

	return stat;
}

/*----------------------------------------------------------------------------*\
  handle record reasons
\*----------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmUpdateRecordReasons (_in_ XPROGRAM_ID prog_id, _in_ XRECORD_REASON reason,
											_in_ int num_jobs, _in_ XRCM_JOB_HANDLE *pConflicting_jobs)
/*!<
  \Description: Update record reason field according to the RCM denial / instruction information.
  \Parameters:
		prog_id - the id of the program which was denied of resources
		reason - the reason for the denial
 		num_jobs - the number of conflicting jobs that caused the denial
		pConflicting_jobs - list of the conflicting jobs that caused the denial
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmUpdateRecordReasons")

	XSTATUS stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XDATA conflict_text_data;  /* structure for obtaining conflicting text data */
	XUCHAR conflict_programs_text[XCATALOG_REASON_TEXT_MAX_LEN] = ""; /* buffer for storing conflict text */
	XBOOL is_schedule_changed = XFALSE; /* whether the program had been schedule changed */

	conflict_text_data.data =  conflict_programs_text;
	conflict_text_data.length = XCATALOG_REASON_TEXT_MAX_LEN;

	/* locate the program in the catalog */
	if (stat == X_OK) {
		stat = PscRcmGetCatalogHandle (&cat_handle);
	}
	if (stat == X_OK) {
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
	}

	/* for tuner conflict reason - check if the program itself didn't go through schedule change */
	if ((stat == X_OK) && (reason == E_XREC_WARN_REASON_CONFLICT)) {
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULE_CHANGED, &is_schedule_changed);
		if ((stat == X_OK) && (is_schedule_changed == XTRUE)) {
			reason = E_XREC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE;
		}
	}
	/* do special settings according to conflict reason */
	switch (reason) {
		case E_XREC_WARN_REASON_CONFLICT:
		case E_XREC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE:
		case E_XREC_WARN_REASON_CONFLICT_USER_REQUEST:
			/* calculate and set the reason text data */
			if (stat == X_OK) {
				stat = PscRcmGetConflictText (num_jobs, pConflicting_jobs, &conflict_text_data);
			}
			if (stat == X_OK) {
 				stat = XCATALOG_SetPropData(cat_handle, prog_handle, E_XCATALOG_PROP_REASON_TEXT,
												(XCDATA *) &conflict_text_data);
			}
			break;
		case E_XREC_ERR_REASON_NO_DISK:
			break;
		default:
			XDEBUG_ASSERT_ZERO ("unknown reason");
			stat = X_ERROR;
			break;
	} /* switch */

	/* update the record reason */
    if (stat == X_OK) {
        stat = CATALOG_UpdateRecReason (cat_handle, prog_handle, reason, E_XREC_REASON_POLICY_DEFAULT, XTRUE);
    }
	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}

	XDEBUG_LOW_REPORT_4(0u,"finished. prog_id = %d, reason = %d, num_jobs = %d, stat = 0x%x\n",
						prog_id, reason, num_jobs, stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmConvertReason (_in_ RCM_JOB_FAIL_REASON_INFO *pFail_info,
											_out_ XRECORD_REASON *pConf_reason)
/*!<
  \Description: Convert an RCM failure reason to an internal reason.
  \Parameters:
		pFail_info - the RCM information regarding failure
		pConf_reason - the corresponding PSC reason
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmConvertReason")

	XSTATUS stat = X_OK;
	XBOOL is_schedule_changed = XFALSE; /* whether any of the jobs had been schedule changed */

	*pConf_reason = E_XREC_ERR_REASON_OK;

	/* set the psc reason according to the rcm denial reason */
	if (stat == X_OK) {
		switch (pFail_info -> reason) {
			case E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_AUTOMATIC:
				/* a different reason if the tuner conflict was caused by programs that had been scheudle changed */
				stat = PscRcmIsScheduleChanged (pFail_info -> num_jobs, pFail_info -> job, &is_schedule_changed);
				if ((stat == X_OK) && (is_schedule_changed == XTRUE)) {
					*pConf_reason = E_XREC_WARN_REASON_CONFLICT_SCHEDULE_CHANGE;
				} else {
					*pConf_reason = E_XREC_WARN_REASON_CONFLICT;
				}
				break;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
			case E_RCM_JOB_FAIL_REASON_TBC_USER_CANCELLED_WITH_CSER:
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
			case E_RCM_JOB_FAIL_REASON_TUNER_BOOK_CONFLICT_USER_CANCELLED:
			case E_RCM_JOB_FAIL_REASON_TUNER_CONFLICT_USER_CANCELLED:
				*pConf_reason = E_XREC_WARN_REASON_CONFLICT_USER_REQUEST;
				break;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
			case E_RCM_JOB_FAIL_REASON_DISK_DELETE_FOR_CSER:
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
			case E_RCM_JOB_FAIL_REASON_DISK_CANT_START:
			case E_RCM_JOB_FAIL_REASON_DISK_STOP:
			case E_RCM_JOB_FAIL_REASON_DISK_DELETE:
#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
			case E_RCM_JOB_FAIL_REASON_DISK_WAIT_FOR_RETRY:
#endif
				*pConf_reason = E_XREC_ERR_REASON_NO_DISK;
				break;
			case E_RCM_JOB_FAIL_REASON_REPLACE_LIVE:
 				*pConf_reason = E_XREC_ERR_REASON_OK;
				break;
#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
			case E_RCM_JOB_FAIL_REASON_DECODER_CONFLICT_AUTOMATIC:
				*pConf_reason = E_XREC_ERR_REASON_NO_DECODER;
			break;
#endif

			default:
				XDEBUG_ERROR_1(0u,"RCM failure reason 0x%x",pFail_info -> reason );
				XDEBUG_ASSERT_ZERO ("unknown failure reason");
				stat = X_ERROR;
		} /* switch */
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmGetConflictText (_in_ int num_jobs, _in_ XRCM_JOB_HANDLE *pConflicting_jobs,
											_in_out_ XDATA *pConflict_text)
/*!<
  \Description: Generate string with conflict names to be stored in the catalog for a program.
  \Parameters:
		num_jobs - the number of jobs in the list
		pConflicting_jobs - the list of the jobs
 		pConflict_names - in the data part - buffer with the string of the conflicting names.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmGetConflictText")

	XSTATUS stat = X_OK;
#if 0
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;  /* the program currently looked at */
	RCM_JOB_INFO job_info; /* information regarding the job currently being looked at */
	int i = 0;
#endif
	XUCHAR event_name[MW_MAX_EVENT_NAME + 1] = ""; /* the name of the program */
	int conflict_programs_text_len = 0;  /* actual length of the text string (including the null-terminator) */
	int max_conflict_programs_text_len = 0;  /* total length of the text string buffer (including the null-terminator) */

	UNUSED_ARG(*pConflicting_jobs)
	UNUSED_ARG(num_jobs)

	memset(event_name, 0 , MW_MAX_EVENT_NAME + 1);
	memset(pConflict_text -> data, 0 , pConflict_text -> length);

	strncpy((char *)(pConflict_text -> data),"N",1);

	conflict_programs_text_len = 1;
	max_conflict_programs_text_len = pConflict_text -> length;

/* There are bugs here! Since this property is not actually used, we're not going
 * to put time into fixing the bug, just #if-fing it out; if this is ever needed,
 * and the #if 0 is removed, make sure to fix the bugs!
 *
 * The bug is that when calculating how much to copy in the strncats, we use the
 * length of what we would have liked to add, not the real length of the string;
 * and so, we may end up passing strncat a negative number...
 *
 * Possible solution: write a new function to safely add the event name, which
 * returns true if there was enough room and false if not. Replace all calls
 * to strncat with the new function.
 *
 * See also CQ133383
 */
#if 0
	/* get a catalog handle */
	if (stat == X_OK) {
		stat = PscRcmGetCatalogHandle (&cat_handle);
	}

	/* loop over all the jobs in the input for creating the names string */
	if (stat == X_OK) {
		for (i = 0; i < num_jobs; i++) {
			/* get information about the job */
			stat = RCM_GetJobInfo (pConflicting_jobs[i], &job_info);
			/* handle according to job type */
			if ((stat == X_OK) && (job_info.job_type == E_RCM_JOB_TYPE_RECORDING)) {
				/* locate the program in the catalog  */
				handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, job_info.specific_info.recording_info.prog_id);
				stat = handle_stat;
				/* append the event name to the reason text string */
				if (stat == X_OK) {
					stat = XCATALOG_GetPropString (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_NAME,	event_name);
					if (stat == X_OK){
						strncat ((char *) (pConflict_text -> data), (char *) event_name,
									max_conflict_programs_text_len - conflict_programs_text_len);

						conflict_programs_text_len += strlen ((char *) event_name);

					}
				}
				// STUB: [begin]
				else
				{
					strncat ((char *) (pConflict_text -> data), "RCM dummy",
									max_conflict_programs_text_len - conflict_programs_text_len);


					conflict_programs_text_len += strlen ("RCM dummy");

					XERR_RECOVER(stat);
				}
				// STUB: [end]
				if (handle_stat == X_OK) {
					XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
				}
			} else if ((stat == X_OK) && (job_info.job_type == E_RCM_JOB_TYPE_LIVE)) {
						/* for a live job append the live name to the reason text string */
						strncat ((char *) (pConflict_text -> data), XCATALOG_REASON_TEXT_LIVE_STRING,
									max_conflict_programs_text_len - conflict_programs_text_len);

						conflict_programs_text_len += strlen (XCATALOG_REASON_TEXT_LIVE_STRING);

			}

			/* append the separator character to the string */
			if (stat != XSTATUS_OK_NO_SUCH_JOB) {
				strncat ((char *) (pConflict_text -> data) ,XCATALOG_REASON_TEXT_SEPARATOR,
							max_conflict_programs_text_len - conflict_programs_text_len);

				conflict_programs_text_len ++;
			} else {
				/* ignore the case when the job is not available since maybe it got deleted due to a race condition */
				stat = X_OK;
			}

		}  /* for */
	}

	/* check buffer overrun */
	XDEBUG_ASSERT (max_conflict_programs_text_len >= conflict_programs_text_len);
#endif
	/* return the total length of the string */

	pConflict_text -> length = min(conflict_programs_text_len, max_conflict_programs_text_len);

	XDEBUG_LOW_REPORT_4(0u,"finished. conflict_programs_text_len = %d, max_conflict_programs_text_len = %d, text = [%s], stat = 0x%x\n",
						conflict_programs_text_len, max_conflict_programs_text_len, pConflict_text -> data, stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmIsScheduleChanged (_in_ int num_jobs, _in_ XRCM_JOB_HANDLE *pConflicting_jobs,
											_out_ XBOOL *pIs_schedule_changed)
/*!<
  \Description: Check whether one of the jobs in the list had been schedule changed.
  \Parameters:
		num_jobs - the number of jobs in the list
		pConflicting_jobs - the list of the jobs
 		pIs_schedule_changed - XTRUE if one of the jobs is a program that had been schedule changed, XFALSE otherwise.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmIsScheduleChanged")

	XSTATUS stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL; /* program handle for the job */
	int i = 0;
	RCM_JOB_INFO job_info;   /* information about the job */

	 *pIs_schedule_changed = XFALSE;

	/* obtain a catalog handle */
	if (stat == X_OK) {
		stat = PscRcmGetCatalogHandle (&cat_handle);
	}
	/* loop over the programs and check is schedule changed */
	if (stat == X_OK) {
		for (i = 0; i < num_jobs; i++) {
			/* get job information */
			stat = RCM_GetJobInfo (pConflicting_jobs[i], &job_info);
			/* need to look only at recording jobs */
			if ((stat == X_OK) && (job_info.job_type == E_RCM_JOB_TYPE_RECORDING)) {
				handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, job_info.specific_info.recording_info.prog_id);
				stat = handle_stat;
				if (stat == X_OK) {
					stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULE_CHANGED,
													pIs_schedule_changed);
				}
				if (handle_stat == X_OK) {
					XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
				}
			}
			/* ignore the case when the job is not available since maybe it got deleted due to a race condition */
			if (stat == XSTATUS_OK_NO_SUCH_JOB) {
				stat = X_OK;
			}
			/* stop if found a program which was scheudle changed */
			if (*pIs_schedule_changed == XTRUE) {
				break;
			}
		}  /* for */
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. num_jobs = %d, *pIs_schedule_changed = %d, stat = 0x%x\n",
						num_jobs, *pIs_schedule_changed, stat);
	return stat;
}

/*----------------------------------------------------------------------------*\
  record states updating
\*----------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmSendRecordStatesUpdateMsg (void)
/*!<
  \Description: Send message to update the record states of programs.
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmSendRecordStatesUpdateMsg")

	XSTATUS stat = X_OK;
	XMSG msg;  /* the message to be sent */
	XBOOL is_time = XFALSE; /* whether time is available in the system */
	XBOOL			is_record_allowed = XFALSE;

    if (stat == X_OK) {
        stat = XUTIL_IsTimeAvailable (&is_time);
	 stat = XUTIL_IsRecordingAvailable (&is_record_allowed);
		/* send message only if time information is available in the system */
        if ((stat == X_OK) && (is_time == XTRUE) && (is_record_allowed == XTRUE)) {
			msg.PSC_RCM_MSG_TYPE = E_PSC_RCM_MSG_TYPE_RECORD_STATES_UPDATE;
			stat = PscRcmSendMsg (&msg);
		}
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmSetRecordStatesTimer (_in_ XTIME next_timer_time)
/*!<
  \Description: Sets the record states timer to the next time is should be triggered.
  \Parameters:
 		next_timer_time - the time for the next timer.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmSetRecordStatesTimer")

	XSTATUS stat = X_OK;

	/* clear the timer if already set */
	if (stat == X_OK) {
		stat = ALARM_ClearABS (&PscRcmRecordStatesTimer);
		stat = X_OK;
	}
	/* update the timer for the next time */
	if ((stat == X_OK) && (next_timer_time.time != 0)) {
		PscRcmRecordStatesTimer.time = next_timer_time;
		stat = ALARM_SetABS (&PscRcmRecordStatesTimer);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmHandleRecordStatesTimer (_in_out_ ALARM_ABS *pAlarm)
/*!<
  \Description: Handles the RCM record states timer wakeup.
  \Parameters:
		pAlarm - the record states timer
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmHandleRecordStatesTimer")

	XSTATUS stat = X_OK;
	UNUSED_ARG(*pAlarm)

	/* send message to update record states */
	if (stat == X_OK) {
		stat = PscRcmSendRecordStatesUpdateMsg ();
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmUpdateRecordStates (void)
/*!<
  \Description: Update record states of all items in the catalog.
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmUpdateRecordStates")

	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XSTATUS batch_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;  /* the current program being changed */
	XULONG num_items = 0;      /* number of items in the record states catalog */
	int i = 0;
	XUCHAR old_record_state = E_RECORD_STATE_UNDEF; /* old state of the event */
	XUCHAR new_record_state = E_RECORD_STATE_UNDEF;   /* new state of the event */
	XTIME next_timer_update = XTIME_NULL;      /* the next time to set the timer for */
	XTIME next_state_change_time = XTIME_NULL; /* the time of the next state change for the current program */
	XBOOL is_exist_batch = XFALSE; /* whether there is a batch update session that can be used */
	RCM_BATCH_UPDATE_HANDLE batch_update_handle = RCM_BATCH_UPDATE_HANDLE_ILLEGAL; /* batch update handle for the batch update session */

#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
#endif /* XDEBUG_LEVEL_LOW_REPORT_ENABLED */

	/* get the catalog of the events that have their record state monitored */
	if (stat == X_OK) {
		stat = PscRcmGetRecordStatesCatalog (&cat_handle);
	}
	/* lock the catalog before performing a loop */
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	/* loop over all the items in the catalog, to see which program had changed states */
	if (stat == X_OK) {
		stat = XCATALOG_GetNumItems (cat_handle, &num_items);
	}
	if (stat == X_OK) {
		for (i=0; i < (int)(num_items); i++) {
			handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
			stat = handle_stat;
			/* calculate the new record state and the next time the state is expected to change */
			if (stat == X_OK) {
				stat = PscRcmGetRecordState (cat_handle, prog_handle, &new_record_state, &next_state_change_time);
			}
			if (stat == X_OK) {
				stat = XCATALOG_GetPropU8 (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_STATE, &old_record_state);
			}
			/* change the record state only if the state had really changed, to avoid "false alarms" for the RCM */
			if ((stat == X_OK) && (new_record_state != old_record_state)) {

#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
				XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
#endif /* XDEBUG_LEVEL_LOW_REPORT_ENABLED */

                /*if changed to LOW_REPORT, change #ifdefs too*/
#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
				XDEBUG_LOW_REPORT_3(0u,"prog_id = %d, new_record_state = %s, old_record_state = %s.",
					prog_id, TYPE2STR_RecordState (new_record_state),TYPE2STR_RecordState (old_record_state) );
#endif

				/* start a new batch update session only if not yet started, this way all the property updates to the PSC in
				 	this session will be done in a single batch session */
				if (batch_stat == X_ERROR) {
					stat = PscRcmIsExistingBatchUpdate (&is_exist_batch, &batch_update_handle);
					if ((stat == X_OK) && (is_exist_batch == XFALSE)) {
						batch_stat = PscRcmStartBatchUpdate (&batch_update_handle);
						stat = batch_stat;
					}
				}
				/* update the state in the catalog */
				if (stat == X_OK) {
					stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_STATE, (XULONG) new_record_state);
				}
			}
			/* set the next time for the timer to the earliest state change time */
			if ((stat == X_OK) &&  (next_state_change_time.time != 0) &&
				((TDATE_Compare (next_timer_update, next_state_change_time) > 0) || (next_timer_update.time == 0))) {
				next_timer_update = next_state_change_time;
			}


			if (handle_stat == X_OK) {
				XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
			}

			/* As the 'PscRcmRecordStatesCatalog' catalog is time sorted, all following events will be future events. Hence, there would not be any
			  * change in events 'record_state' and also in 'next_timer_update'. so, break the loop.
			  */
			if ((stat != X_OK) || ((new_record_state == E_RECORD_STATE_UNDEF) && (next_timer_update .time != 0))) {
				break;
			}
		}
	}
	/* if a batch session had been started by this loop - close the session */
	if (batch_stat == X_OK) {
		PscRcmEndBatchUpdate (batch_update_handle);
	}
	/* unlock the catalog */
	if (cat_lock_stat == X_OK) {
		XCATALOG_Unlock (cat_handle);
	}
	/* set the timer for the next time a state change is expected */
	if (stat == X_OK) {
			stat = PscRcmSetRecordStatesTimer (next_timer_update);
	}
	XDEBUG_LOW_REPORT_3(0u,"finished. num_items = %d, next_timer_update = 0x%x, stat = 0x%x\n",
						num_items, next_timer_update.time, stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmUpdateProgramRecordState (_in_ XPROGRAM_ID prog_id)
/*!<
  \Description: Update record state of a specific program.
  \Parameters:
 		prog_id - the program to update the state for.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmUpdateProgramRecordState")

	XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XUCHAR new_record_state = E_RECORD_STATE_UNDEF; /* the new record state of the program */
	XTIME next_timer_update = XTIME_NULL;  /* in this function - dummy */

	/* use the general catalog because it needs to cover also programs which are not in the record states catalog yet, such
	 	as temp programs */
	if (stat == X_OK) {
		stat = PscRcmGetCatalogHandle (&cat_handle);
	}
	/* lock the catalog */
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	if (stat == X_OK) {
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}
	/* calculate the new state and set it */
	if (stat == X_OK) {
		stat = PscRcmGetRecordState (cat_handle, prog_handle, &new_record_state, &next_timer_update);
	}
	if (stat == X_OK) {
		stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_STATE, (XULONG) new_record_state);
	}
	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}
	/* unlock the catalog */
	if (cat_lock_stat == X_OK) {
		XCATALOG_Unlock (cat_handle);
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. prog_id = %d, new_record_state = %d, stat = 0x%x\n",
						prog_id, new_record_state, stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmCheckSetLegalRecordState (_in_ XPROGRAM_ID prog_id)
/*!<
  \Description: Ensure the program is in legal recording state - if not, change its state to pre-tune.
  \Parameters:
 		prog_id - the program to check and update the state for.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmCheckSetLegalRecordState")

	XSTATUS stat = X_OK;
	XSTATUS batch_stat = X_ERROR;
	XSTATUS cat_lock_stat = X_ERROR;
	XSTATUS handle_stat = X_ERROR;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XUCHAR old_record_state = E_RECORD_STATE_UNDEF; /* the current record state of the program */
	RCM_BATCH_UPDATE_HANDLE batch_update_handle = RCM_BATCH_UPDATE_HANDLE_ILLEGAL; /* batch update handle for the batch update session */

	/* use the general catalog because it needs to cover also programs which are not in the record states catalog yet, such
	 	as temp programs */
	if (stat == X_OK) {
		stat = PscRcmGetCatalogHandle (&cat_handle);
	}
	/* lock the catalog */
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	if (stat == X_OK) {
		handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}
	/* obtain the current state of the event */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropU8 (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_STATE, &old_record_state);
	}
	/* if state is illegal - set it to pre-tune */
	if ((stat == X_OK) && (old_record_state == E_RECORD_STATE_UNDEF)) {
		/* open a new batch handle sesstion because need to make sure updates are correctly commited */
		batch_stat = PscRcmStartBatchUpdate (&batch_update_handle);
		stat = batch_stat;
		if (stat == X_OK) {
			stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_STATE, (XULONG) E_RECORD_STATE_PRE_TUNE);
		}
		if (batch_stat == X_OK) {
			batch_stat = PscRcmEndBatchUpdate(batch_update_handle);
		}
	}
	if (handle_stat == X_OK) {
		XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}
	/* unlock the catalog */
	if (cat_lock_stat == X_OK) {
		XCATALOG_Unlock (cat_handle);
	}

	XDEBUG_LOW_REPORT_3(0u,"finished. prog_id = %d, old_record_state = %d, stat = 0x%x\n",
						prog_id, old_record_state, stat);
	return stat;
}

/*----------------------------------------------------------------------------*\
  reocord states calculations
\*----------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmGetRecordState (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle,
											_out_ XUCHAR *pRecord_state,  _out_ XTIME *pNextChangeTime)
/*!<
  \Description: Get the current record state of the given program.
  \Parameters:
 		cat_handle - the catalog handle for the program.
 		prog_handle - the program to calculate record state for.
 		pRecord_state - the record state of the program.
		pNextChangeTime - the next time the state is expected to change (if unknown - set to 0)
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmGetRecordState")

	XSTATUS stat = X_OK;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	RECORD_HANDLE rec_handle = RECORD_HANDLE_ILLEGAL;
	RECORD_STATE rec_state = E_RECORD_STATE_UNDEF;

	*pRecord_state = E_RECORD_STATE_UNDEF;
	pNextChangeTime -> time = 0;
	pNextChangeTime -> milli = 0;

	/* get the program id of the relevant program */
	if (stat == X_OK) {
		stat = XCATALOG_GetProgramId  (cat_handle, prog_handle, &prog_id);
	}
	/* search for the program in the record module */
	if (stat == X_OK) {
		stat = Record_FindByProgram (prog_id, &rec_handle);
	}
	if (stat == X_OK) {
		/* if found in the record module - use the record module state */
		stat = Record_GetSetState (rec_handle, &rec_state);
		if (stat == X_OK) {
			 *pRecord_state = rec_state;
			 XDEBUG_LOW_REPORT_2(0u,"prog_id = %d, (from rec) record_state = %s",
				 prog_id, TYPE2STR_RecordState (rec_state) );
		}
	}

	if ( (rec_state == E_RECORD_STATE_STOPPED || rec_state == E_RECORD_STATE_STOPPING || rec_state == E_RECORD_STATE_PRE_TUNE)
		|| ( stat == RECORD_ERR_NOT_FOUND ) ){

			/* if not in the record module - caculate the state according to time and eit data */
			stat = PscRcmCalculateRecordState (cat_handle, prog_handle, pRecord_state, pNextChangeTime);
			XDEBUG_LOW_REPORT_2(0u,"prog_id = %d, (calculated) record_state = %s",
				prog_id, TYPE2STR_RecordState (*pRecord_state) );

	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmCalculateRecordState (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle,
											_out_ XUCHAR *pRecord_state,  _out_ XTIME *pNextChangeTime)
/*!<
  \Description: Calculate the record state of the given program, according to time and eit.
  \Parameters:
 		cat_handle - the catalog handle for the program.
 		prog_handle - the program to calculate record state for.
 		pRecord_state - the record state of the program.
		pNextChangeTime - the next time the state is expected to change
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmCalculateRecordState")

	XSTATUS stat = X_OK;
	XTIME current_time = XTIME_NULL;
	XTIME start_time = XTIME_NULL;    /* the start time of the program */
	XTIME trigger_time = XTIME_NULL; /* the time when the program is supposed to be triggered for the first time */
	XTIME temp_time = XTIME_NULL;   /* temporary variable for caculations */
	XDURATION start_guard_time = XDURATION_NULL;  /* start GT of the program */
	XDURATION end_guard_time = XDURATION_NULL;   /* end GT of the program */
	XDURATION start_rex = XDURATION_NULL;    /* start REX of the program */
	XDURATION end_rex = XDURATION_NULL;      /* end REX of the program */
	XDURATION duration = XDURATION_NULL;     /* duration of the program */
	XBOOL is_current_eit = XFALSE;          /* whether the program is signalled as current according to eit */
	XBOOL is_auto_start_guard_time = XFALSE;  /* whether start GT is set to automatic mode */
	XBOOL is_auto_end_guard_time = XFALSE;    /* whether end GT is set to automatic mode */
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;   /* id of the program */

    *pRecord_state = E_RECORD_STATE_UNDEF;
	pNextChangeTime -> time = 0;
	pNextChangeTime -> milli = 0;

	/* get the current time */
	if (stat == X_OK) {
		stat = TDATE_GetCurrent(&current_time);
	}
	/* get the time when the program is supposed to be triggered first */
	if (stat == X_OK) {
		stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
	}
	if (stat == X_OK) {
		stat = SCHEDULER_GetProgramTriggerTime (prog_id, &trigger_time);
	}
	/* get relevant data for the program */
	if (stat == X_OK) {
		start_time.milli = 0;
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME, &(start_time.time));
	}
#ifdef RECORD_EXTENSIONS
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENSION, (XULONG *) &start_rex);
	}
#endif
	if (stat == X_OK) {
		stat = CATALOG_GetProgStartGuardTime (cat_handle, prog_handle, &start_guard_time);
	}
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION, (XULONG *) &duration);
	}
#ifdef RECORD_EXTENSIONS
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_END_TIME_EXTENSION, (XULONG *) &end_rex);
	}
#endif
	if (stat == X_OK) {
		stat = CATALOG_GetProgStopGuardTime (cat_handle, prog_handle, &end_guard_time);
	}
	/* check whether system is in automatic guard time mode or not */
	if (stat == X_OK) {
        stat = CATALOG_GetProgStartAutoGuardTime (cat_handle, prog_handle, &is_auto_start_guard_time);
	}
	if (stat == X_OK) {
        stat = CATALOG_GetProgEndAutoGuardTime (cat_handle, prog_handle, &is_auto_end_guard_time);
	}

	/* calculate state according to time, in an "increasing" way - if the current time is past the time for entering the state
	 then increase the state, else this time is the time for the next state change */
	/* check if in pre-tune state or afterwards */
	if ((stat == X_OK) && (TDATE_Compare (current_time, trigger_time) >= 0)) {
		*pRecord_state = E_RECORD_STATE_PRE_TUNE;
	} else {
		*pNextChangeTime = trigger_time;
	}
	/* check if in SGT state */
	if ((stat == X_OK) && ((*pRecord_state) == E_RECORD_STATE_PRE_TUNE)) {
		temp_time = TDATE_Add (start_time, (-1) * start_rex);
		temp_time = TDATE_Add (temp_time, (-1) * start_guard_time);
		if (TDATE_Compare (current_time, temp_time) >= 0) {
			*pRecord_state = E_RECORD_STATE_SGT;
		} else {
			*pNextChangeTime = temp_time;
		}
	}

	/* check if in SREX state */
	if ((stat == X_OK) && ((*pRecord_state) == E_RECORD_STATE_SGT)) {
#ifdef RECORD_EXTENSIONS
		temp_time = TDATE_Add (start_time, (-1) * start_rex);
		if (TDATE_Compare (current_time, temp_time) >= 0) {
			*pRecord_state = E_RECORD_STATE_SREX;

		} else {
			*pNextChangeTime = temp_time;
		}

	}

	/* check if in BODY state */
	if ((stat == X_OK) && ((*pRecord_state) == E_RECORD_STATE_SREX)) {
#endif
		if (TDATE_Compare (current_time, start_time) >= 0) {
			*pRecord_state = E_RECORD_STATE_BODY;
		} else {
			*pNextChangeTime = start_time;
		}
	}

	/* check if in EREX state */
	if ((stat == X_OK) && ((*pRecord_state) == E_RECORD_STATE_BODY)) {
#ifdef RECORD_EXTENSIONS
		temp_time = TDATE_Add (start_time, duration);
		if ((stat == X_OK) && (TDATE_Compare (current_time, temp_time) >= 0)) {
			*pRecord_state = E_RECORD_STATE_EREX;
		} else {
			*pNextChangeTime = temp_time;
		}

	}

	/* check if in EGT state */
	if ((stat == X_OK) && ((*pRecord_state) == E_RECORD_STATE_EREX)) {
#endif
		temp_time = TDATE_Add (start_time, duration);
		temp_time = TDATE_Add (temp_time, end_rex);
		if ((stat == X_OK) && (TDATE_Compare (current_time, temp_time) >= 0)) {
			*pRecord_state = E_RECORD_STATE_EGT;
		} else {
			*pNextChangeTime = temp_time;
		}

	}

	/* check if past EGT state - in this case, set the state value to the past_egt state  */
	if ((stat == X_OK) && ((*pRecord_state) == E_RECORD_STATE_EGT)) {
		temp_time = TDATE_Add (start_time, duration);
		temp_time = TDATE_Add (temp_time, end_rex);
		temp_time = TDATE_Add (temp_time, end_guard_time);
		if ((stat == X_OK) && (TDATE_Compare (current_time, temp_time) >= 0)) {
			*pRecord_state = E_RECORD_STATE_PAST_EGT;
		} else {
			*pNextChangeTime = temp_time;
		}
	}

	/* if the program is not in body state according to time, check if it shouldn't be in body state according to eit */
	/* check is to be done only if at least one of the GT modes is automatic */
	if ((stat == X_OK) && ((*pRecord_state) != E_RECORD_STATE_BODY) &&
		((is_auto_start_guard_time == XTRUE) || (is_auto_end_guard_time == XTRUE))) {
		/* check if program is current according to eit */
		stat = PscRcmCheckCurrentEit (cat_handle, prog_handle, &is_current_eit);
		temp_time = TDATE_Add (start_time, duration);
		if ((stat == X_OK) && (is_current_eit == XTRUE)) {
			/* EIT for this event alraedy arrived */
			if (stat== X_OK) {
				stat = XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_EIT_ARRIVED, XTRUE);
			}
			if ((is_auto_start_guard_time == XTRUE) && (TDATE_Compare (current_time, start_time) <= 0)) {
				/* early eit case - program is not yet in body according to time but already started according to eit */
				*pRecord_state = E_RECORD_STATE_BODY;
				/* re-evaluate state at the end of the event */
				*pNextChangeTime = TDATE_Add (start_time, duration);
			} else if ((is_auto_end_guard_time == XTRUE) && (TDATE_Compare (current_time, temp_time) >= 0)) {
					/* late eit case - program is past the end according to schedule but not according to eit */
					*pRecord_state = E_RECORD_STATE_BODY;
					/* time for next state change is unknown and need to wait for eit transition */
					pNextChangeTime -> time = 0;
					pNextChangeTime -> milli = 0;
			}
		}
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmCheckCurrentEit (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle,
											_out_ XBOOL *pIs_current_eit)
/*!<
  \Description: checks whether a given program is current according to EIT.
  \Parameters:
 		cat_handle - the catalog handle for the program.
 		prog_handle - the program to check if current in the eit.
 		pIs_current_eit - whether the program is current according to EIT.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmCheckCurrentEit")

	XSTATUS stat = X_OK;
	XLOCATOR_EVENT event_ref;    /* locator of the program */
	RECORD_HANDLE rec_handle = RECORD_HANDLE_ILLEGAL; /* handle for recording event on same service */
	XCONNECTION rec_xcon = XCONNECTION_INVALID; /* connection for the same service */
	PANEL_EVENT_INFO rec_eit_info; /* information for the current EIT event on the recording connection */
	XBOOL is_same_event = XFALSE;    /* whether the locators of the EIT and the program are the same */
	XBOOL is_eit_exist = XFALSE;    /* whether the EIT info exists for the service of the event */

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
	XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
	XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

	*pIs_current_eit = XFALSE;

	/* get event locator */
	if (stat == X_OK) {
		stat = CATALOG_GetEventRef (cat_handle, prog_handle, &event_ref);
	}
	/* check if there is a recording for the same service */
	if (stat == X_OK) {
		stat = Record_FindByService (event_ref, RECORD_HANDLE_ILLEGAL, &rec_handle);
	}
	/* if there is a recording get EIT data */
	if (stat == X_OK) {
		stat = Record_GetXcon (rec_handle, &rec_xcon);
	}
	/* to avoid edge cases, if the connection is invalid, handle it as if there is no recording */
	if ((stat ==X_OK) && (rec_xcon == XCONNECTION_INVALID)) {
	   stat = RECORD_ERR_NOT_FOUND;
	}
	if (stat == X_OK) {
		stat = PANEL_RecordGetEventInfo (rec_xcon, &rec_eit_info);
	}
	/* check if EIT and current event are the same */
	if (stat == X_OK) {
		is_eit_exist = XTRUE;

		TYPE2STR_EAPI_XLOCATOR_EVENT(&(rec_eit_info.event), src_str);
		TYPE2STR_EAPI_XLOCATOR_EVENT(&event_ref, dest_str);
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
		XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_EVENT_IsSame. src:%s, dest:%s", src_str, dest_str);
#endif

		stat = XMW_LOCATOR_EVENT_IsSame (&(rec_eit_info.event), &event_ref, &is_same_event);

		XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_EVENT_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same_event));

	} else if (stat == XSTATUS_NOT_AVAILABLE) {
		stat = X_OK;
	}
	/* set status to be OK if there is no recording on the service */
	if (stat == RECORD_ERR_NOT_FOUND) {
		stat = X_OK;
	}

	if ((stat == X_OK) && (is_eit_exist == XTRUE) && (is_same_event == XTRUE)) {
   		*pIs_current_eit = XTRUE;
	}
	return stat;
}

/*----------------------------------------------------------------------------*\
  reocord states catalog handling
\*----------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL PscRcmRecordStatesFilter (_in_ XCATHANDLE  cat_handle, _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Filter for the record states catalog.
  \Parameters:
		cat_handle - the catalog handle for the filter
		prog_handle - the program handle to filter
  \Returns: XTRUE if program is in the filter, XFALSE otherwise
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmRecordStatesFilter")

	XBOOL finished		= XFALSE;
	XBOOL filter_result = XFALSE;

#ifdef XTVSER_FEATURE_PDL
	XBOOL isIp = XFALSE;
	XSTATUS stat = X_OK;


	if (finished == XFALSE)
	{
		/* Filter out IP assets. */
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIp);
		if((stat == X_OK) && (isIp == XTRUE))
		{
			finished = XTRUE;
		}
	}
#endif

	/* Otherwise, check if events are to be recorded or currently recording, to include them. */
	if ((finished == XFALSE) && (EVENT_InToRecordState (cat_handle, prog_handle) == XTRUE)) {
		filter_result = XTRUE;
		finished = XTRUE;
	}

	if ((finished == XFALSE) && (EVENT_InRecordingState (cat_handle, prog_handle) == XTRUE)) {
		filter_result = XTRUE;
		finished = XTRUE;
	}

	return filter_result;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG PscRcmRecordStatesSort (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
								  /*!<
  \Description: Sort for the record states catalog.
  \Parameters:
		cat_handle - the catalog handle for the filter
		prog_handle - the program handle to filter
  \Returns: XLONG
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PscRcmRecordStatesSort")

	XSTATUS			stat1 = X_OK;
	XSTATUS			stat2 = X_OK;
	XTIME			time1 = XTIME_NULL;				/*start time*/
    	XTIME			time2 = XTIME_NULL;				/*start time*/

	if (progHandle1 == progHandle2) {
		return 0;
	}

	time1 .milli = 0;
	time2 .milli = 0;
	stat1 = XCATALOG_GetPropNumber (cat_handle, progHandle1, E_XCATALOG_PROP_START_TIME_EXTENDED,
										(XULONG *)(&(time1 .time)));
	stat2 = XCATALOG_GetPropNumber (cat_handle, progHandle2, E_XCATALOG_PROP_START_TIME_EXTENDED,
										(XULONG *)(&(time2 .time)));

	/* If I can't read one's time ,it is to be last and if I can't read both the order should be preserved*/
	if (stat2 != X_OK) {
	    return -1;
	}

	if (stat1 != X_OK) {
	    return 1;
	}

    	return TDATE_Compare (time1, time2);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmGetRecordStatesCatalog (_out_ XCATHANDLE *pRcm_record_states_catalog)
/*!<
  \Description: Retrieve the RCM record states catalog handle.
  \Parameters:
 		pRcm_record_states_catalog - the rcm record states catalog handle.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmGetRecordStatesCatalog")

	XSTATUS stat = X_OK;

	if ((stat == X_OK) && (PscRcmRecordStatesCatalog != XCATHANDLE_ILLEGAL)) {
		*pRcm_record_states_catalog = PscRcmRecordStatesCatalog;
	} else {
		XDEBUG_ASSERT_ZERO ("RCM record states catalog not initialized");
		stat = X_ERROR;
	}

	return stat;
}

/*----------------------------------------------------------------------------*\
  general functions
\*----------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmGetHandle (_in_ XRCM_JOB_HANDLE rcm_job_handle, _out_ PSC_RCM_JOB_HANDLE *pPsc_rcm_job_handle)
/*!<
  \Description: Retrieve the PSC RCM job handle corresponding to the rcm job handle.
  \Parameters:
 		rcm_job_handle - the rcm job handle.
 		pPsc_rcm_ojob_handle - the psc_rcm job handle.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmGetHandle")

	XSTATUS stat = X_OK;

	if ((stat == X_OK) && (rcm_job_handle != XRCM_JOB_HANDLE_ILLEGAL)) {
		*pPsc_rcm_job_handle = rcm_job_handle;
	} else {
		XDEBUG_ASSERT_ZERO ("RCM job illegal");
		stat = X_ERROR;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmGetRcmHandle (_in_ PSC_RCM_JOB_HANDLE psc_rcm_job_handle, _out_ XRCM_JOB_HANDLE *pRcm_job_handle)
/*!<
  \Description: Retrieve the RCM job handle corresponding to the psc_rcm job handle.
  \Parameters:
 		psc_rcm_job_handle - the psc_rcm job handle.
 		pRcm_job_handle - the rcm job handle.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmGetRcmHandle")

	XSTATUS stat = X_OK;

	if ((stat == X_OK) && (psc_rcm_job_handle != PSC_RCM_JOB_HANDLE_ILLEGAL)) {
		*pRcm_job_handle = psc_rcm_job_handle;
	} else {
		XDEBUG_ASSERT_ZERO ("PSC_RCM job illegal");
		stat = X_ERROR;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmLock(void)
/*!<
  \Description: Locks the psc_rcm module internal data
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PscRcmLock")

	XSTATUS	stat = X_OK;

	if (stat == X_OK) {
        stat = PVR_Lock ();
	}
	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmUnlock(void)
/*!<
  \Description: Unlocks the psc_rcm module internal data
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PscRcmUnlock")

	XSTATUS	stat = X_OK;

	if (stat == X_OK) {
        stat = PVR_Unlock ();
	}

	XDEBUG_ASSERT (stat == X_OK);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmSendMsg (_in_ XMSG *pMsg)
/*!<
  \Description: Send asynch message to the PSC_RCM module .
  \Parameters:
		pMsg - the message to send
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmSendMsg")

	XSTATUS stat = X_OK;

	/* add general fields used for all the messages of the psc_rcm module */
	pMsg -> XCLASS = PSC_MSG_CLASS;

	/* send the message */
	if (stat == X_OK) {
		stat = XTV_SendMessage (pMsg);
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmGetRcmClient (_out_ RCM_CLIENT_HANDLE *pRcm_client_handle)
/*!<
  \Description: Retrieve the RCM client handle stored by the psc_rcm module.
  \Parameters:
 		pRcm_client_handle - the rcm client handle.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PscRcmGetRcmClient")

	XSTATUS stat = X_OK;

	if ((stat == X_OK) && (PscRcmClientHandle != RCM_CLIENT_HANDLE_ILLEGAL)) {
		*pRcm_client_handle = PscRcmClientHandle;
	} else {
		XDEBUG_ASSERT_ZERO ("RCM client not initialized");
		stat = X_ERROR;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PscRcmGetCatalogHandle (_out_ XCATHANDLE *pCat_handle)
/*!<
  \Description: Retrieves a general operation catalog handle
  \Parameters:
		pCat_handle - the general catalog handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("PscRcmGetCatalogHandle")

	XSTATUS	stat = X_OK;

	if (stat == X_OK) {
		stat = PVR_GetCatalogHandle (pCat_handle);
	}

	return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PscRcmGetEventRef (_in_ XPROGRAM_ID prog_id,_out_ XLOCATOR_EVENT *event_ref)
    /*!<
      \Description: Retrieves the Event reference
      \Parameters:
            prog_id - the program id
            out = event_ref
      \Returns: XSTATUS_OK on successful completion
            other XSTATUS value if error occured
    \*----------------------------------------------------------------------------*/

{

    XDEBUG_DEFINE_FUNC("PscRcmGetEventRef")


         XSTATUS stat = X_OK;
        XSTATUS cat_lock_stat = X_ERROR;
        XSTATUS handle_stat = X_ERROR;
        XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
        XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
        XDATA data;
	    XLOCATOR_EVENT tmp_event_ref;
        XUCHAR event_ref_str [PSCTYPE_MAX_LOCATOR_STRING_LEN];

        data.data=(XUCHAR*)&tmp_event_ref;
	    data.length=sizeof(tmp_event_ref);

        /* use the general catalog because it needs to cover also programs which are not in the record states catalog yet, such
            as temp programs */
        if (stat == X_OK) {
            stat = PscRcmGetCatalogHandle (&cat_handle);
        }
        /* lock the catalog */
        if (stat == X_OK) {
            cat_lock_stat = XCATALOG_Lock (cat_handle);
            stat = cat_lock_stat;
        }
        if (stat == X_OK) {
            handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
            stat = handle_stat;
        }
        /* find the xlocator_event */

        if (stat == X_OK)
	    {
        stat = XCATALOG_GetPropData (cat_handle, prog_handle,
			E_XCATALOG_PROP_LOCATOR_EVENT,	&data);
	        memcpy(event_ref,&tmp_event_ref,sizeof(tmp_event_ref));
	    }
        if(stat == X_OK){
            stat = TYPE2STR_XlocatorEvent(event_ref, event_ref_str);
        }
        if (handle_stat == X_OK) {
            XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
        }
        /* unlock the catalog */
        if (cat_lock_stat == X_OK) {
            XCATALOG_Unlock (cat_handle);
        }

        XDEBUG_LOW_REPORT_3(0u,"finished. prog_id = %d, eventref = %s, stat = 0x%x\n",
                            prog_id, event_ref_str, stat);
        return stat;


}



