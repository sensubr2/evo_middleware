/*****************************************************************************
Copyright (C) 2004  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation details:
This module is responsible for XPVR cleanup in power up
===========================================================================
\File       : pvr_cleanup.c
\Created    : April 8, 2008 
===========================================================================
VSS file:    $Workfile: $    $Revision: $
VSS last change:    $Author: $    $Date: $    $Modtime: $
$History: $
*****************************************************************************/

/* Definitions for the new xdebug - necessary to support XERR_GO */
#define _FILE_NAME_ "PVR_CLEANUP"
/*****************************************************************************
* Include files
*****************************************************************************/
#include "pvr_common.h"
#include "xinfo.h"
#include "ctlg.h"
#include "pvr.h"
#include "pvr_cleanup.h"
#include "xtvmaapi.h"
#include "event.h"
#include "xinit_int.h"


XDEBUG_DEFINE_FILE("PVR_CLEANUP", PVR)

/*==============================================================================
/ Defines
================================================================================*/
#define MIN_FILE_DURATION (7 * MILI_PER_SEC)
#ifdef XTVSER_FEATURE_BDL
#define MIN_BDL_FILE_DURATION (2 * MILI_PER_SEC)
#define MIN_DATA_XPUSH_FILE_DURATION (0 * MILI_PER_SEC)
#endif

#define NUM_OF_EVENTS_PER_ITERATION 2
#define PVR_CLEANUP_DELAY_IN_MS 30000

XUSHORT	noOfCleanupProgHndles =0;
XPROGHANDLE CleanupProgHndle[XCATALOG_MAX_SIZE];

static ALARM_REL cleanupAlarm;
static XUSHORT noOfEventsHandled = 0;

PRVFUNC XSTATUS PvrCleanup_AlarmNotify(ALARM_REL *timer);

/*==============================================================================
/
================================================================================*/
PUBFUNC XSTATUS PvrCleanup_GetIsFgToDelete( _in_  XCATHANDLE   cat_handle,
										    _in_  XPROGHANDLE  prog_handle,
										    _out_ XBOOL		  *is_fg_to_delete)
{	
	XDEBUG_DEFINE_FUNC("PvrCleanup_GetIsFgToDelete")

	/* a FG program is to be deleted only if the default strategy is background recording */
	XBOOKING_STRATEGY default_fg_strategy;
	XBOOL			  is_fg;
	XSTATUS			  stat = XSTATUS_OK;

	*is_fg_to_delete = XFALSE;
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_FOREGROUND, &is_fg);
	XERR_GO(stat == XSTATUS_OK);

	if (is_fg == XTRUE)
	{
		stat = CATALOG_getDefaultFG (&default_fg_strategy);		XERR_GO(stat == XSTATUS_OK);
		if (STRATEGY_IS_BACKGROUND_RECORDING(default_fg_strategy))
		{
			*is_fg_to_delete = XTRUE;
		}
	}

	XDEBUG_EXIT_POINT;
	return stat;
}


/*==============================================================================
/
================================================================================*/
#ifdef XTVSER_FEATURE_CLEANUP_INVALID_LOCATOR_ENTRY

PUBFUNC XSTATUS PvrCleanup_DeleteInvalidLocatorItem(_in_ XCATHANDLE cat_handle,
															_in_ XPROGHANDLE prog_handle )
{
	XDEBUG_DEFINE_FUNC("PvrCleanup_DeleteInvalidLocatorItem")
	XSTATUS			stat = XSTATUS_OK;
#if  defined(XTVSER_FEATURE_PDL) || defined(XTVSER_FEATURE_BDL)
	XBOOL is_cimp = XFALSE;			/* indicates whether the program is a Content IMPort. */
	XBOOL is_bdl = XFALSE;
#endif
	XDATA data;
	XLOCATOR_EVENT event_ref = {0};
	XUCHAR event_ref_str [PSCTYPE_MAX_LOCATOR_STRING_LEN];
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	XUCHAR locator_type = XLOCATOR_TYPE_UNSPECIFIED;


#if  defined(XTVSER_FEATURE_PDL) || defined(XTVSER_FEATURE_BDL)
	/* Check the pdl event flag (cimp) */
	stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, &is_cimp);
#ifdef XTVSER_FEATURE_BDL
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &is_bdl);
#endif
	/* only for regular and BDL events (not for PDL) */
	if ((stat == X_OK) && (is_cimp == XFALSE || is_bdl == XTRUE)) {
#endif

		data.data=(XUCHAR*)&event_ref;
		data.length=sizeof(event_ref);

		stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);

		XERR_GO(stat == XSTATUS_OK);

		stat = XCATALOG_GetPropData (cat_handle, prog_handle,
			E_XCATALOG_PROP_LOCATOR_EVENT,	&data);
		XERR_GO(stat == XSTATUS_OK);

		stat = XMW_LOCATOR_GetType(&event_ref, &locator_type);
		if(( stat == X_OK ) && (XLOCATOR_TYPE_EVENT_DVB_SI != locator_type))
		{
			/* Since getting locator is not proper for linear/BDL event, locator would have been corrupted; 
			 * hence it is gettting deleted here.
			 */
			XDEBUG_WARNING_2( 0u, "Delete prog_id: [prog_id %d; prog_handle %d], because it's locator is not proper",prog_id, prog_handle);
			stat = CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle, E_DEL_STRATEGY_DEL_CA);
			XERR_GO(stat == XSTATUS_OK);
        }
#if  defined(XTVSER_FEATURE_PDL) || defined(XTVSER_FEATURE_BDL)
		}
#endif

	XDEBUG_EXIT_POINT;
	return (stat);
}
#endif

/*==============================================================================
/
================================================================================*/
PUBFUNC XSTATUS PvrCleanup_DeleteDisappearedRec(_in_ XCATHANDLE    cat_handle,
												_in_ XPROGHANDLE   prog_handle)					
{	
	XDEBUG_DEFINE_FUNC("PvrCleanup_DeleteDisappearedRec")
		
	/* if event is both "failed and "disappeared" - delete it */
	XEVENT_STATUS	event_status;		/*program original status*/
	XBOOL			is_disappeared;		/* event is disappeared */   
	XSTATUS			stat = XSTATUS_OK;

	/* check event status */
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
	XERR_GO(stat == XSTATUS_OK);

	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_DISAPPEARED, &is_disappeared);
	XERR_GO(stat == XSTATUS_OK);

	if ((event_status == E_XEVENT_STAT_FAILED_RECORDING) && 
		(is_disappeared == XTRUE ) ) 
	{
		XDEBUG_WARNING_1( 0u, 
			"Delete prog_id: [prog_handle %d], because it failed and disappeared",prog_handle);
		stat = CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle, E_DEL_STRATEGY_DEL_CA);
		XERR_GO(stat == XSTATUS_OK);
	}				

	XDEBUG_EXIT_POINT;
	return (stat);
}
 
/*==============================================================================
/
================================================================================*/
PUBFUNC XSTATUS PvrCleanup_HandleReviewBuffer(_in_ XCATHANDLE	cat_handle,
											  _in_ XPROGHANDLE	prog_handle,
											  _in_ XBOOL		is_rb)
{
	XDEBUG_DEFINE_FUNC("PvrCleanup_HandleReviewBuffer")

	XUCHAR	    file_name[XFILE_NAME_MAX_LEN];
	XBOOL	    is_file_exist;
	XBOOL	    is_exfile_in_use;
	XSTATUS	    stat = XSTATUS_OK;
	XPROGRAM_ID	prog_id;	

	if (is_rb == XTRUE)
	{
		stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);
		XERR_GO(stat == XSTATUS_OK);

		if (file_name[0] != '\0')
		{
			stat = PVR_IsFileExist(cat_handle, prog_handle, XDURATION_MAX, &is_file_exist);
			XERR_GO(stat == XSTATUS_OK);

			if (is_file_exist == XTRUE)
			{
				stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);	XERR_GO(stat == XSTATUS_OK);
				stat = CATALOG_IsFileNameInViewedCatalog(cat_handle, prog_id, file_name, &is_exfile_in_use);
				XERR_GO(stat == XSTATUS_OK);
				if (is_exfile_in_use == XFALSE)
				{	                            /* Clear Review Buffer stat in order CATALOG_DeleteInternal will delete file attached to this entry */
					                            /* Case of reboot while Review Buffer recorded no RBFO/RBF1 file - Clean Ghost file */
					stat = CATALOG_SetIsReviewBuffer(cat_handle, prog_handle, XPVR_RB_HANDLE_ILLEGAL, XFALSE);
					XDEBUG_LOW_REPORT_3(0u, "[%s] Clear RB flag. prog_handle=%d, stat=%d",
						file_name, prog_handle, stat);
					stat = XSTATUS_OK;          /* Ignore Deletion error */
				}
			}
		}
	}

	XDEBUG_EXIT_POINT;

	return (stat);
}

/*==============================================================================
/
================================================================================*/
PUBFUNC XSTATUS PvrCleanup_DeleteProg(_in_  XCATHANDLE	cat_handle,
									  _in_  XPROGHANDLE	prog_handle,
									  _in_  XBOOL		is_only_temp,
									  _out_ XBOOL		*deleted)
{
	XDEBUG_DEFINE_FUNC("PvrCleanup_DeleteProg")
	XSTATUS	stat = XSTATUS_OK;
	XBOOL	is_resume_recording;

	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_RESUME, &is_resume_recording);
	XERR_GO(stat == XSTATUS_OK);

	if ( (is_only_temp == XTRUE) && (is_resume_recording == XTRUE) )
	{
		stat = XCATALOG_StartProcess(cat_handle, prog_handle);				XERR_GO(stat == XSTATUS_OK);
		stat = XCATALOG_FinishProcess (cat_handle, prog_handle, XTRUE);		XERR_GO(stat == XSTATUS_OK);
		XDEBUG_LOW_REPORT_1(0u,"finishprocess called for prog_handle:%d",prog_handle);
	}
	else if( is_only_temp == XTRUE )
	{
		XDEBUG_LOW_REPORT_1(0u, "DeleteInt prog_handle=%d", prog_handle);
		*deleted = XTRUE;
		stat = CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle, 
			E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_CANCEL_SRB);

		if ((stat == W_CATALOG_WAIT_STOP_RECORD) ||
			(stat == W_CATALOG_WAIT_STOP_PLAY)   ||
			(stat == XCATALOG_WARN_WAIT_STOP_CONVERSION) )
		{
			 XDEBUG_ERROR_1( 0u, "program will be deleted ,after it will stop %s", 
				(stat == W_CATALOG_WAIT_STOP_RECORD) ? "record" : 
				((stat == W_CATALOG_WAIT_STOP_PLAY) ? "play": "conversion") );
		}
		if (stat != X_OK) 
		{
			XDEBUG_ERROR_2( 0u, "[program %d] Failed To Delete - stat: 0x%x", prog_handle, stat);
			stat = X_OK;
		}
	}

	XDEBUG_EXIT_POINT;
	return (stat);
}

/*==============================================================================
/
================================================================================*/
PUBFUNC XSTATUS PvrCleanup_SetProgDuration(_in_ XCATHANDLE		cat_handle,
										   _in_ XPROGHANDLE		prog_handle,
										   _in_ XHISTORY_STATE	history_state)
{
	XDEBUG_DEFINE_FUNC("PvrCleanup_SetProgDuration")

	XUCHAR		file_name[XFILE_NAME_MAX_LEN];
  XUCHAR    full_file_path[XFILE_FULL_PATH_NAME_MAX_LEN];
	XDURATION	file_duration;
	XSTATUS		stat = XSTATUS_OK;
	XUSHORT     min_file_duration=0;
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
    XBOOL  is_fusion_rec = XFALSE;
#endif
#ifdef XTVSER_FEATURE_BDL
	XBOOL strategy_bdl=XFALSE;
	XBOOL data_xpush=XFALSE;
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &strategy_bdl);
	// TBD - to uncomment when catalog is ready
	//stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_DATA_CONTENT, &data_xpush);
#endif

#ifdef XTVSER_FEATURE_BDL
	if(strategy_bdl==XTRUE)
	{
		if(data_xpush==XTRUE)
			min_file_duration = MIN_DATA_XPUSH_FILE_DURATION;
		else
			min_file_duration = MIN_BDL_FILE_DURATION;
	}
	else
		min_file_duration = MIN_FILE_DURATION;
#else
	min_file_duration = MIN_FILE_DURATION;
#endif

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
    /* this is a temporary code since we are not returning the duration of recorded content and
    we donot want the code to delete the recordings;*/
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FUSION_RECORDING, &is_fusion_rec);
	XDEBUG_LOW_REPORT_2(0u,"prog_handle (0X%x) is fusion recording? %s",prog_handle,(is_fusion_rec?"XTRUE":"XFALSE"));
    XERR_GO(is_fusion_rec != XTRUE);
#endif
	stat = XCATALOG_GetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name);
	XERR_GO(stat == XSTATUS_OK);
  stat = XPVR_GetFileNameProperty(cat_handle, prog_handle, full_file_path);
  XERR_GO(stat == XSTATUS_OK);
  
	if ((EVENT_IsRecorded(cat_handle, prog_handle) == XTRUE) &&
		(history_state != E_XHISTORY_STATE_SAVING) && 
		(history_state != E_XHISTORY_STATE_SAVED) ) 
	{
		//stat = PANEL_GetFileDuration (file_name, &file_duration);
		stat = PVR_GetFileDuration (cat_handle, prog_handle, &file_duration);
		//stat= XTVMA_GetRecSafeTime(file_name, &file_duration);	
		XERR_GO(stat == XSTATUS_OK);

#ifdef	XTVSER_CONFIG_PROJECT_DIRECTV
		/* protect dummy events created by XCATALOG_CreateTestRecordings()  */
		if( (strlen (file_name) >= 2) &&
			(file_name[0] >= 'A') &&
			(file_name[0] <= 'D') &&
			(file_name[1] == 'F')) 
		{	/* we don't want our test catalog entries to be considered ghosts */
			file_duration = min_file_duration + 1;
		}
#endif
		if (file_duration <= min_file_duration)
		{
			stat = CATALOG_SetFailedEvent(cat_handle, prog_handle, E_XREC_ERR_FILE_LOST, E_XREC_REASON_POLICY_DEFAULT);
			XERR_GO(stat == XSTATUS_OK);
			XDEBUG_HIGH_REPORT_0(0u, "program is updated to be fail");
		}
		else
		{	/* update the real duration prop of the event to the real file duration */
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_REAL, 
				                                 file_duration, XFALSE);  XERR_GO(stat == XSTATUS_OK);
			XDEBUG_HIGH_REPORT_1(0u, "[prog_id ] duration updated to - %d",  file_duration);
		} 
	}

	XDEBUG_EXIT_POINT;
	return (stat);
}

PUBFUNC XSTATUS PvrCleanup_SetTimer(void)
{
	XDEBUG_DEFINE_FUNC("PvrCleanup_SetTimer")
	XSTATUS 	stat = XSTATUS_OK;

	cleanupAlarm.milli = PVR_CLEANUP_DELAY_IN_MS;
    cleanupAlarm.timer_proc = PvrCleanup_AlarmNotify;
    cleanupAlarm.userdata = XNULL;
    cleanupAlarm.repeat = XFALSE; 
    stat = ALARM_SetREL(&cleanupAlarm);		
	
	return stat;
}

PRVFUNC XSTATUS PvrCleanup_AlarmNotify(_in_ ALARM_REL *timer)
{
	XDEBUG_DEFINE_FUNC("PvrCleanup_AlarmNotify")
	XMSG msg;
	XSTATUS 	stat = XSTATUS_OK;
	
	msg.XCLASS = PSC_MSG_CLASS;
	msg.XTYPE = E_PSC_NOTIFY_INTERNAL_PVR_CLEANUP_TIMER_EXRIRY;
	
	stat = XTV_SendMessage(&msg);
	return stat;
}

PUBFUNC XSTATUS PvrCleanup_ReceiveMessage (_in_  XMSG *msg)
{
	XDEBUG_DEFINE_FUNC("PvrCleanup_ReceiveMessage")
	XSTATUS 	stat = XSTATUS_OK;
	XSTATUS 	lock_stat = XSTATUS_OK;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XCATHANDLE cat_handle;
	XUSHORT maxEvents;
	
	XDEBUG_ASSERT(msg->XTYPE == E_PSC_NOTIFY_INTERNAL_PVR_CLEANUP_TIMER_EXRIRY);
	XDEBUG_ASSERT(noOfEventsHandled < noOfCleanupProgHndles);

	stat = PVR_GetCatalogHandle(&cat_handle);

	lock_stat = XCATALOG_Lock(cat_handle);
	stat = lock_stat;

	if(stat == XSTATUS_OK)
	{
		if(noOfCleanupProgHndles <= noOfEventsHandled + NUM_OF_EVENTS_PER_ITERATION)
			maxEvents = noOfCleanupProgHndles;
		else
			maxEvents = noOfEventsHandled + NUM_OF_EVENTS_PER_ITERATION;
		
		for( ;noOfEventsHandled < maxEvents; noOfEventsHandled++)
		{
			stat = XCATALOG_GetPropNumber (cat_handle, CleanupProgHndle[noOfEventsHandled], E_XCATALOG_PROP_HISTORY_STATE, (XULONG *)&history_state);
			if(stat == XSTATUS_OK)
			   stat = PvrCleanup_SetProgDuration(cat_handle, CleanupProgHndle[noOfEventsHandled], history_state);
		}
		
		if(noOfEventsHandled < noOfCleanupProgHndles)
		{
			stat = PvrCleanup_SetTimer();
		}
		else
		{
			stat = ALARM_ClearREL(&cleanupAlarm);
		}
	}

	if(lock_stat == XSTATUS_OK)
		lock_stat = XCATALOG_Unlock(cat_handle);
	if(stat == XSTATUS_OK)
		stat = lock_stat;
	
	return stat;
}

PUBFUNC XSTATUS PvrCleanup_ClearTimer(void)
{
  XDEBUG_DEFINE_FUNC("PvrCleanup_ClearTimer")
 
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
  int i=0;

  /*Reset other variables */
  noOfEventsHandled = 0;
  noOfCleanupProgHndles =0;

  for (i=0;i<XCATALOG_MAX_SIZE ;i++)
        CleanupProgHndle[i]=XPROGHANDLE_ILLEGAL;
 #endif
 ALARM_ClearREL(&cleanupAlarm);
  return XSTATUS_OK;
}


/* EOF */



