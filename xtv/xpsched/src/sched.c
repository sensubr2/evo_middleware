/*****************************************************************************\
  Copyright (c) Synamedia Limited 2019
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Synamedia Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Synamedia Limited. 
  Use of this material without an express license from Synamedia Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.

  ===========================================================================
  \Implementation details: Schedule  the next event to record/view
							the code here is written for phase 1 which means:
								-we only schedule events to be recorded
								-we only schedule one event at a time
								-i.e only one alarm

  ===========================================================================

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "pscser_common.h"

/* project include files */
#include "xinfo.h"
#include "ctlg.h"
#include "xsetup.h"
#include "event.h"
#include "xsems.h"
#include "xclient.h"
#include "rcm.h"
#include "tv_core.h"
#include "record.h"
#include "rb.h"
#include "type2str.h"
#include "xutils.h"
#include "mil_xtv_pscm_milestones.h"
#include "mil_debug_api.h"
#include "xpsched_version.h"
#include "xinit_int.h"
#include "xsched.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Minimum time before next recording, in which to set disk to sleep */
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
#define SCHEDULER_NO_SLEEP_THRESHOLD (60 * MILI_PER_MIN)
#else
#define SCHEDULER_NO_SLEEP_THRESHOLD XTVSER_CONFIG_SCHEDULER_NO_SLEEP_THRESHOLD
#endif

/* BDL bookings used for LINEAR_DAI projects are short so use short PreTuneTime.
 * 10 seconds is selected since it is shorter than smallest event duration seen. */
#ifndef XTVSER_CONFIG_SCHEDULER_BDL_PRETUNE_TIME
#define XTVSER_CONFIG_SCHEDULER_BDL_PRETUNE_TIME (10 * MILI_PER_SEC)
#endif

typedef struct
{
    XPROGRAM_ID prog_id;
    XBOOL is_used;
    XTIME time;
}
SCHEDULER_PRIVATE;

typedef struct
{
    SCHEDULER_PRIVATE data;
    ALARM_ABS prog_alarm; /*begin of program*/
    XCATHANDLE next_cat_handle;		/*filter to find the next always*/

}
SCHEDULER_OBJ;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string for WHAT.COM */
const char *PSCHED_VersionString = XTVSER_VERSION_STRING("XPSCHED", XPSCHED_VERSION);

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XDEBUG_DEFINE_VAR(XPSCHED)
XDEBUG_DEFINE_FILE(__FILE__, XPSCHED)

/* SARA: I'm currently counting on calls to XCATALOG_Lock/Unlock
	for synchronizing access to this data. */
static SCHEDULER_OBJ Sched;

/* For the CleanUp Process to disable the Scheduler */
static XBOOL IsSchedulerDisabled = XFALSE;

/* Save the STB init Time */
static XTIME  STBInitTime;

static XDEVMAN_USER_HANDLE SchedDeviceUser;
static XBOOL SchedulerIsEnabled = XFALSE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS SCHEDULER_initiateView (XCATHANDLE cat_handle _in_,
										XPROGHANDLE prog_handle _out_);

PRVFUNC XSTATUS SCHEDULER_initiateRecord (XCATHANDLE cat_handle _in_,
										  XPROGHANDLE prog_handle _out_);

PRVFUNC XSTATUS SCHEDULER_SendRemindRecordMsg (XUSHORT type,
											   XPROGRAM_ID prog_id);

PRVFUNC XSTATUS SCHEDULER_FindNextEvents (void);

PRVFUNC XSTATUS SCHEDULER_progNotify (ALARM_ABS *alarm _in_out_);

PRVFUNC XSTATUS SCHEDULER_progExecute (SCHEDULER_PRIVATE *data);

PRVFUNC XSTATUS SCHEDULER_clearAlarm (ALARM_ABS *alarm);

PRVFUNC XSTATUS SCHEDULER_setAlarm (ALARM_ABS *alarm,
									XTIME time_to_set,
									ALARM_ABS_PROC notifyFunc);

PRVFUNC XSTATUS SCHEDULER_getTriggerTime (XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle,
												 XTIME *trigger_time);

PRVFUNC XSTATUS SCHEDULER_getRecRemTime (XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle,
												 XTIME *rec_time);

PRVFUNC XSTATUS SCHEDULER_handlePastEvent (XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle);

PRVFUNC XBOOL SCHEDULER_filter (XCATHANDLE cat_handle,
								XPROGHANDLE prog_handle);   /* NEW DB */

PRVFUNC XLONG SCHEDULER_SortNext (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);


PRVFUNC XSTATUS SCHEDULER_GetHandle (XCATHANDLE *cat_handle);

PRVFUNC XSTATUS SCHEDULER_GetStartTimeAndDuration (XCATHANDLE   cat_handle,
                                                   XPROGHANDLE  prog_handle,
                                                   XTIME*       start_time,
                                                   XDURATION*   duration);

PRVFUNC XSTATUS SCHEDULER_CheckNext(void);

PRVFUNC XSTATUS SCHEDULER_GetDevices(XDEVMAN_LOGICAL_DEVICE_HANDLE* pPVRCapableDisks,
									 XUSHORT* pPVRCapableDisksCount);
PRVFUNC XSTATUS SCHEDULER_Disable(void);

PRVFUNC XSTATUS SCHEDULER_Enable(void);

#ifdef XTVSER_CONFIG_DISPLAY_DISAPPEARED
PRVFUNC XSTATUS SCHEDULER_handleDisappearedEvent (XCATHANDLE cat_handle,
												  XPROGHANDLE prog_handle);
#endif

PRVFUNC XSTATUS SCHEDULER_GetNextRecordingInfoInternal (_in_ XCATHANDLE cat_handle,
	XBOOL bCheckReminder, _out_ XPROGRAM_ID *next_prog_id, _out_ XTIME *next_trigger_time);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS XSCHED_GetNextRecordingInfo (_in_ XCATHANDLE hCatalog,
											 _out_ XPROGRAM_ID *pNextProgID,
											 _out_ XTIME *pNextTriggerTime)
{
    XDEBUG_DEFINE_FUNC(XSCHED_GetNextRecordingInfo)

    XSTATUS		stat = X_OK;
	XSTATUS		lock_stat = X_ERROR;
	filterFUNC	filter = XNULL;
	sortFUNC	sort = XNULL;

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
    sortFUNC    schedsort = XNULL;
#endif

	/* lock because accessing to some properties of the catalog */
    if (stat == X_OK) 
	{
		lock_stat = XCATALOG_Lock(hCatalog);
		stat = lock_stat;
	}

	if (stat == X_OK)
	{
		stat = CATALOG_GetFilterSort (hCatalog,&filter,&sort);
	}


#ifdef XTVSER_FEATURE_DB_OVER_SQLITE

	if (stat == X_OK)
		stat = APPFUNC_GetSortByType(E_XSORT_SCHEDULER, &schedsort);

    	if(stat == X_OK)
	{
		stat = CATALOG_FilterSort(hCatalog, filter,schedsort);
	}
#else
	if(stat == X_OK)
	{
		stat = CATALOG_FilterSort(hCatalog, filter, (sortFUNC)SCHEDULER_SortNext);
	}
#endif
	if(stat == X_OK)
	{
		stat = SCHEDULER_GetNextRecordingInfoInternal(hCatalog, XTRUE, pNextProgID, pNextTriggerTime);
	}

	if(stat == X_OK)
	{
		stat = CATALOG_FilterSort(hCatalog, filter, sort);
	}

    if (lock_stat == X_OK) 
	{
		lock_stat = XCATALOG_Unlock (hCatalog);
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_Init (void)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_Init)
    XSTATUS		stat = X_OK;

   #ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
    stat = XDEBUG_REGISTER(XPSCHED, XFALSE, NORMAL_DEBUG, PSCHED_VersionString, XDEBUG_UNIT_TEST_NONE);
   #else
	stat = XDEBUG_REGISTER(XPSCHED, XTRUE, NORMAL_DEBUG, PSCHED_VersionString, XDEBUG_UNIT_TEST_NONE);
   #endif
	if (stat != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "SCHEDULER_Init: XDEBUG_REGISTER failed (stat = %d)", stat);
		stat = XSTATUS_OK;
	}

	XDEBUG_APIENTER_0(0u, "started");

    Sched.data.prog_id = XPROGRAM_ID_ILLEGAL;
    Sched.data.is_used = XFALSE;
    Sched.data.time.time = 0;
    Sched.prog_alarm.userdata = &(Sched.data);
    Sched.prog_alarm.timer_proc = SCHEDULER_progNotify ;

    Sched.next_cat_handle = 0;
    STBInitTime.time      = 0;

    SchedulerIsEnabled = XFALSE;	
    
    XDEVMAN_AddDevicesUser((XCHAR*)("SCHED"), E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, &SchedDeviceUser);

    XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_Term (void)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_Term)

    XSTATUS stat;
    stat = X_OK;
	XDEBUG_APIENTER_0(0u, "started");

	XDEVMAN_RemoveDevicesUser(SchedDeviceUser, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_EnterMode(XSYSTEM_MODE_BITMASK mode,
									XSYSTEM_MODE_ACTION action,
									XINIT_CHANGE_MODE_CALLBACK cb_func,
									XULONG compTag)
{
	XDEBUG_DEFINE_FUNC(SCHEDULER_EnterMode)

	XSTATUS stat = XSTATUS_OK;

	/* currently DB mode is not the requirement. Later if only reminders will be supplied,
	then such mode should be checked here */
	if ((mode & (E_XMODE_PVR|E_XMODE_PDL))==0)
	{
		if (action == E_XMODE_ACTION_RUN)
		{
			stat = SCHEDULER_Disable();
			XERR_GO(stat == XSTATUS_OK);
		}
	}
	else /* one of the modes requiring XQuota is ON */
	{
		if (action == E_XMODE_ACTION_RUN)
		{
			stat = SCHEDULER_Enable();
			XERR_GO(stat == XSTATUS_OK);
		}
	}

XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_3(0u, "mode requested = %d, action = %d, stat = %d", mode, action, stat);
	
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
											 XSTOP_DEVICE_REASON reason,
											 XINIT_STOP_DEVICE_CALLBACK cb_func,
											 XULONG compTag)
{

	XSTATUS   stat = X_OK;

	/* temporary patch until merge from Shrek 1 with disk accessibility */
	stat = SCHEDULER_Disable();
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
        return stat;
#else

       return SCHEDULER_Update(); 
#endif

}

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_ReceiveMessage (XMSG *msg, XBOOL *b_used)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_ReceiveMessage)

    XSTATUS				stat = X_OK;			/*function status*/
	SCHEDULER_PRIVATE	data_struct;			/*strcuture of alarm*/

	XDEBUG_APIENTER_1(0u, "Message type = %d", msg -> XTYPE);

    *b_used = XTRUE;
	if(SchedulerIsEnabled == XTRUE){

	    /*get alarm private data from message*/
	    switch (msg -> XTYPE) {
			case E_PSC_NOTIFY_INTERNAL_SCHEDULER:
				data_struct.prog_id = msg -> SCHEDULER_MSG_PROGRAM_ID;
				data_struct.is_used = (msg -> SCHEDULER_MSG_PROGRAM_USED) ? XTRUE : XFALSE;
				stat = SCHEDULER_progExecute (&data_struct);
				break;
			case E_PSC_NOTIFY_INTERNAL_SCHEDULER_CHECK_NEXT:
				stat = SCHEDULER_CheckNext();
				break;
	    }

	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_Update (void)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_Update)

    XSTATUS		stat = X_OK;
	XBOOL		is_time = XFALSE;
    XBOOL		is_record_allowed = XFALSE;

	XDEBUG_APIENTER_0(0u, "started");

    XUTIL_PrintTimeStamp ((XUCHAR *)"SCHEDULER_Update", XTRUE);

    if (stat == X_OK)
        stat = XUTIL_IsTimeAvailable (&is_time);
    if ((stat == X_OK) && (is_time == XFALSE))
        stat = E_PSC_TIME_NOT_AVAILABLE;
	/* Don't trigger scheduler if system is not yet ready (in Sky - no SVL) */
    if (stat == X_OK)
        stat = XUTIL_IsRecordingAvailable (&is_record_allowed);
	/*find next events to be reminded*/
    if ((stat == X_OK) && (is_record_allowed == XTRUE)) {
        stat = SCHEDULER_FindNextEvents ();
    }

    XUTIL_PrintTimeStamp ((XUCHAR *)"SCHEDULER_Update", XFALSE);

	MIL_LOG_1(stat, SCHEDULER_UPDATE__STATUS_d, stat);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_UpdateSort (void)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_UpdateSort)

    XSTATUS			stat = X_OK;
    XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;


    XUTIL_PrintTimeStamp ((XUCHAR *)"SCHEDULER_UpdateSort", XTRUE);

    if (stat == X_OK) {
        stat = SCHEDULER_GetHandle (&cat_handle);
    }

    if (stat == X_OK) {
        stat = CATALOG_FilterSort (cat_handle, XNULL, XNULL);	/*calling CATALOG_FilterSort with NULL has no effect */
    }

    XDEBUG_LOW_REPORT_0(0u, "calling to SCHEDULER_Update \n" );

    if (stat == X_OK) {
        stat = SCHEDULER_Update();
    }

	if (stat == E_PSC_TIME_NOT_AVAILABLE) {
        stat = X_OK;
    }

    XUTIL_PrintTimeStamp ((XUCHAR *)"SCHEDULER_UpdateSort", XFALSE);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_TimeArrived(void)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_TimeArrived)

    XSTATUS   stat = X_OK;


    stat = TDATE_GetCurrent (&STBInitTime);

    if(stat != X_OK)
    {
        XDEBUG_ERROR_0(0u, " STB_init_time parameter setting failed, The error reason power_cut won't be supported");
        STBInitTime.time = 0;
        stat = X_OK; /* do not return the error - i want the box to init OK */
    }

	if((stat == X_OK) && (SchedulerIsEnabled == XTRUE))
	{
		/* do not return errors from the function */
		SCHEDULER_CheckNext();
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return  stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_IsSet (XBOOL *is_set)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_IsSet)

    XSTATUS		stat = X_OK;


    *is_set = Sched.data.is_used;

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, Is set = %d", (XLONG)stat, *is_set);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_GetProgramTriggerTime (_in_ XPROGRAM_ID prog_id,
												 _out_ XTIME *trigger_time)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_GetProgramTriggerTime)

    XSTATUS			stat = X_OK;
    XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XSTATUS			lock_stat = X_ERROR;
	XSTATUS			handle_stat = X_ERROR;

	XDEBUG_APIENTER_1(0u, "Program id = %d", prog_id);

    if (stat == X_OK) {
		stat = CATALOG_GetHandle (&cat_handle);
	}

	/* lock because accessing to some properties of the catalog */
    if (stat == X_OK) {
		lock_stat = XCATALOG_Lock(cat_handle);
		stat = lock_stat;
	}

    if (stat == X_OK) {
        handle_stat = XCATALOG_FindById(cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}

	if (stat == X_OK) {
		stat = SCHEDULER_getRecRemTime (cat_handle, prog_handle, trigger_time);
	} else if (stat == XCATALOG_WARN_DIDNT_FIND_BY_ID) {
		/* if program is not in the scheduler catalog - return null time */
		stat = X_OK;
		trigger_time -> time = 0;
		trigger_time -> milli = 0;
	}

    if (handle_stat == X_OK) {
        handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}

    if (lock_stat == X_OK) {
		lock_stat = XCATALOG_Unlock (cat_handle);
	}

	XDEBUG_APIEXIT_2(0u, "Finished with status = %d, Time = %d", (XLONG)stat, trigger_time->time);

    return stat;
}


/*===========================================================================*/
/* SARA: no explicit locks are done now, assuming lock solution will be merged
	into this version */
/* DANY: this duplicates the API above - we should merge them into 1 API
	that searches for the next N-th record */
/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_GetNextRecordingInfo (_out_ XPROGRAM_ID *next_prog_id,
												_out_ XTIME *next_trigger_time)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_GetNextRecordingInfo)

    XSTATUS			stat = X_OK;
    XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
    
	XDEBUG_APIENTER_0(0u, "started");

    *next_prog_id = XPROGRAM_ID_ILLEGAL;
    next_trigger_time -> time  = 0;
    next_trigger_time -> milli = 0;

    if (stat == X_OK) 
	{
        stat = SCHEDULER_GetHandle (&cat_handle);
    }

	if (stat == X_OK)
	{
		stat = SCHEDULER_GetNextRecordingInfoInternal(cat_handle, XFALSE, next_prog_id, next_trigger_time);
    }

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_RetryRecording( _in_ XPROGRAM_ID prog_id)
{
	XDEBUG_DEFINE_FUNC(SCHEDULER_RetryRecording)

	XSTATUS			stat = X_OK;
	XSTATUS			handle_stat = X_OK;
    XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;


	if (stat == X_OK) {
        stat = SCHEDULER_GetHandle (&cat_handle);
    }
    if (stat == X_OK) {
        handle_stat = XCATALOG_FindById(cat_handle,	&prog_handle, prog_id);
        stat = handle_stat;
    }

	if (stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED,
																						XFALSE, XTRUE);
	}
	if (stat == X_OK) {
			SCHEDULER_Update ();
	}

	if (handle_stat == X_OK) {
        handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
	}

    return stat;
}

/*===========================================================================*/
PUBFUNC XBOOL SCHEDULER_GetIsSchedulerDisabled(void) {

	XDEBUG_DEFINE_FUNC(Record_GetIsSchedulerDisabled)


    return IsSchedulerDisabled;
}



/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_SetIsSchedulerDisabled(XBOOL new_value) {

	XDEBUG_DEFINE_FUNC(Record_SetIsSchedulerDisabled)

    XSTATUS		stat = X_OK;


    IsSchedulerDisabled = new_value;

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_GetNextRecordingInfoInternal (_in_ XCATHANDLE cat_handle,
														_in_ XBOOL bCheckReminder,		
														_out_ XPROGRAM_ID *next_prog_id,
														_out_ XTIME *next_trigger_time)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_GetNextRecordingInfoInternal)

    XSTATUS			stat = X_OK;
    XSTATUS			handle_stat = X_ERROR;
    XPROGHANDLE		temp_prog_handle = XPROGHANDLE_ILLEGAL;
	XBOOL			is_wait_for_resched = XFALSE;
    XULONG			size = 0;
    XULONG			i = 0;


    *next_prog_id = XPROGRAM_ID_ILLEGAL;
    next_trigger_time -> time  = 0;
    next_trigger_time -> milli = 0;

    if ((stat == X_OK) && (cat_handle != XCATHANDLE_ILLEGAL)) {
        stat = XCATALOG_GetNumItems(cat_handle, &size);
    }

    /* search for next recording program */
    if ((stat == X_OK) && (cat_handle != XCATHANDLE_ILLEGAL)) {

        for (i = 0; i < size; i++) {
            handle_stat = XCATALOG_GetItem (cat_handle, &temp_prog_handle, i);
            stat = handle_stat;
			/* If this program waits for being reschedule- ignore it */
			if (stat == X_OK) {
				stat = XCATALOG_GetPropBool (cat_handle, temp_prog_handle, E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED,
												&is_wait_for_resched);
			}
			if ((stat == X_OK) && (is_wait_for_resched == XFALSE)) {

				if ( bCheckReminder )
				{
					/* Reuse the argument to store the remind state */
					bCheckReminder  = EVENT_InToRemindState ( cat_handle, temp_prog_handle);
				}

				/* If this is a program for recording or reminder - acquire information and stop the search */
				if ((stat == X_OK) && (EVENT_InToRecordState (
					cat_handle, temp_prog_handle) || bCheckReminder ) == XTRUE) {

					stat = XCATALOG_GetProgramId (cat_handle,
						temp_prog_handle, next_prog_id);
					if (stat == X_OK) {
						stat = SCHEDULER_getTriggerTime(cat_handle,
							temp_prog_handle, next_trigger_time);
					}
					break;
				}
				if (handle_stat == X_OK) {
					handle_stat = XCATALOG_FreeProgramHandle (
						cat_handle, temp_prog_handle);
					handle_stat = X_ERROR;
				}
			}
		} /*for*/

    }

    if ((handle_stat == X_OK) && (cat_handle != XCATHANDLE_ILLEGAL)) {
        handle_stat = XCATALOG_FreeProgramHandle (cat_handle,
													temp_prog_handle);
    }

	XDEBUG_APIEXIT_3(0u, "Finished with status = %d, Next program id = %d, Next program trigger time = %d", 
		(XLONG)stat, *next_prog_id, next_trigger_time->time);

    return stat;
}

//NEWREMIND
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_initiateView (XCATHANDLE cat_handle _in_,
										XPROGHANDLE prog_handle _in_)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_initiateView)

    XSTATUS stat = X_OK;                      /*function status*/
    XPROGRAM_ID	progId = XPROGRAM_ID_ILLEGAL;		/*programs id's*/

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
    if (stat == X_OK) {
        XDEBUG_ERROR_0(0u, "====Time Arrived:Scheduler Starts View:===========\n");
        CATALOG_DisplayProg (cat_handle, prog_handle);
        XDEBUG_ERROR_0(0u, "=============Time Arrived:Scheduler:End===========\n");
    }
#endif

    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)(&progId));
        if (stat == X_OK) {
            stat = SCHEDULER_SendRemindRecordMsg (E_XCATALOG_NOTIFY_PROGRAM_REMINDER, progId);
		}
        if (stat == X_OK) {
            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_REMIND_STATUS,
													(XULONG)E_INTERNAL_REM_REMINDED, XTRUE);
		}

        /* mark also the global event status as reminded */

        if (stat == X_OK) {
            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS,
														E_XEVENT_STAT_REMINDED, XTRUE);
		}
    }

	MIL_LOG_2(stat, INITIATE_VIEWING__STATUS_d_PROGRAM_ID_d, stat, progId);

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_initiateRecord (XCATHANDLE cat_handle _in_,
										  XPROGHANDLE prog_handle _in_)
										  /*!<
  \Description: initiate recording -i.e. call start record with the right values

  \Parameters:
		In:
			cat_handle -catalog handle
			prog_handle-programHandle
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(SCHEDULER_initiateRecord)

    XSTATUS			stat = X_OK;
    XPROGRAM_ID		prog_id = XPROGRAM_ID_ILLEGAL;
	RECORD_HANDLE	rec_handle = RECORD_HANDLE_ILLEGAL;		/* record handle for the new recording */
	XLOCATOR_EVENT	event_ref;
	XLOCATOR		xloc_temp;
	RB_HANDLE		rb_handle = RB_HANDLE_ILLEGAL;
	XCONNECTION		rb_rec_xcon = XCONNECTION_INVALID;


	/* if event is RB and there is no RB recording -
		return that the event is in use, otherwise it may interfere with RB logic */
	if ((stat == X_OK) && (CATALOG_IsReviewBuffer(cat_handle, prog_handle) == XTRUE)) {
		stat = CATALOG_GetEventRef (cat_handle, prog_handle, &event_ref);
		if (stat == X_OK) {
			stat = RB_FindBySrc (XMW_LOCATOR_MakeFromLocatorEvent(&event_ref, &xloc_temp), &rb_handle);
		}
		if (stat == X_OK) {
			stat = RB_GetRecordXcon (rb_handle, &rb_rec_xcon);
		}
		if ((stat == X_OK) && (rb_rec_xcon == XCONNECTION_INVALID)) {
			stat = XSTATUS_IN_USE;
		}
	}

    if (stat == X_OK)
        stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);

    XDEBUG_LOW_REPORT_2(0u, "trying to record prog_id:%d prog_handle:%d \n", prog_id, prog_handle);

	if (stat == X_OK) {
	  stat = XPVR_RecordStart (prog_id);
	}

	/* if tuner conflict- RCM should retry again later by calling SCHEDULER_RetryRecording
	  * Included the condition check (stat == RECORD_ERR_OUT_OF_DISK) for CQ 276370 fix */
	  
	  /*Further condition extended during early EIT implementation, since scheduler will also trigger  recording for RB items,
	  	retry should not be done for RB items*/
	if (((stat == XSTATUS_TUNER_CONFLICT) || (stat == RECORD_ERR_OUT_OF_DISK)) && (CATALOG_IsReviewBuffer(cat_handle, prog_handle) == XFALSE)) {

		XDEBUG_LOW_REPORT_0(0u," RETRY only for non RB items");

		stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED,
																									XTRUE, XTRUE);
	}

	/* ignore those error status since the program was already set as failed */
	if ((stat == RECORD_ERR_XTV_NOT_ENTITLED) || (stat == RECORD_ERR_OUT_OF_DISK) || (stat == XPVR_ERR_UNKOWN_SERVICE )) {
		stat = X_OK;
	}

#if XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE
    if (stat == X_OK) {
        XDEBUG_LOW_REPORT_0(0u, "====Time Arrived:Scheduler Starts Record:===========\n");
        CATALOG_DisplayProg (cat_handle, prog_handle);
        XDEBUG_LOW_REPORT_0(0u, "=============Time Arrived:Scheduler:End===========\n");
    }
#endif

    /*mika 27/01/01 :if we succeeded recording -try to find the next to record*/
    if (stat == X_OK) {
        stat = SCHEDULER_Update ();
    } else if (stat == E_PSC_TUNING_INFO_NOT_AVAILABLE) {
        XDEBUG_ERROR_0(0u, "can't start record:tune info hasn't arrived yet\n");
        stat = X_OK;
    }

	MIL_LOG_2(stat, INITIATE_RECORDING__STATUS_d_PROGRAM_ID_d, stat, prog_id);

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_SendRemindRecordMsg (XUSHORT type,
											   XPROGRAM_ID prog_id)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_SendRemindRecordMsg)

    XSTATUS			stat = X_OK;
	XSTATUS			handle_stat = X_ERROR;
    XCLIENT_ID		client_id = XCLIENT_ILLEGAL_ID;
    XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;


	XDEBUG_ERROR_1(0u, "id:%d\n", prog_id);

    if (stat == X_OK) {
        stat = SCHEDULER_GetHandle (&cat_handle);
    }
    if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
        stat = handle_stat;
    }
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
    }

    /* Clients notification - no need to notify for temp programs. */
    if (stat == X_OK) {
        stat = XCLIENT_NotifyEvent(type, prog_id, 0, client_id);
    }

    if (handle_stat == X_OK) {
        handle_stat = XCATALOG_FreeProgramHandle(
												cat_handle, prog_handle);
    }
    if (stat == X_OK) {
        stat = handle_stat;
    }

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_FindNextEvents (void)
/*!<
  \Description: Find next events which we need to set timers for
				Note: implementation for phase 1 is based on fact
				that scheduler needs to record only one program
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_FindNextEvents)

    XSTATUS			stat = X_OK;
    XSTATUS			handle_stat = X_ERROR;
    XSTATUS			cat_lock_stat = X_ERROR;
    XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;	 /*the next program handle*/
    XTIME			trgger_time = XTIME_NULL;
    XPROGRAM_ID		prog_id = XPROGRAM_ID_ILLEGAL;


    /* clear the previos timer*/
    if (stat == X_OK) {
        stat = SCHEDULER_GetHandle (&cat_handle);
    }
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        handle_stat = XCATALOG_GetItem (cat_handle,	&prog_handle, 0);
        stat = handle_stat;
    }
    if (stat == X_OK) {
        stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
    }


	XDEBUG_LOW_REPORT_2(0u," prog_hdl %d prog_id %d ",prog_handle,prog_id);

    /*set timer time*/
    if (stat == X_OK) {
        stat = SCHEDULER_getTriggerTime (cat_handle, prog_handle, &trgger_time);
    }

    if ((stat == X_OK) && (Sched.data.is_used == XTRUE)) {
        /* Unset previous timer only if program id is different or time is different. */
        if ((Sched.data.prog_id != prog_id) || (Sched.data.time.time != trgger_time.time)) {
            SCHEDULER_clearAlarm (&(Sched.prog_alarm));
            Sched.data.is_used = XFALSE;
            Sched.data.prog_id = XPROGRAM_ID_ILLEGAL;
        }
    }

	if(SchedulerIsEnabled == XTRUE)
	{
		/*set data*/
		if ((stat == X_OK) && (Sched.data.is_used == XFALSE)) {
			Sched.data.is_used = XTRUE;
			Sched.data.prog_id = prog_id;
			Sched.data.time.time = trgger_time.time;
			Sched.data.time.milli = trgger_time.milli;
			stat = SCHEDULER_setAlarm (&(Sched.prog_alarm), trgger_time, SCHEDULER_progNotify);
		}
	}

    if (handle_stat == X_OK) {
        handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}
    if (stat == X_OK) {
        stat = handle_stat;
	}
    if (cat_lock_stat == X_OK) {
        cat_lock_stat = XCATALOG_Unlock(cat_handle);
    }
    if (stat == X_OK) {
        stat = cat_lock_stat;
    }

    if (stat == W_CATALOG_NO_INDEX) {
        /* no more events to schedule*/
        XDEBUG_LOW_REPORT_0(0u, "no more events to schedule\n");
        stat = X_OK;
    }

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_progNotify (ALARM_ABS *alarm _in_)
/*!<
  \Description: notify PSC that time arrived
  \Parameters:
		In:
			alarm: alarm needs to be executed
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_progNotify)

    XSTATUS				stat = X_OK;
	XMSG				msg;
    SCHEDULER_PRIVATE	*data;


    data = (SCHEDULER_PRIVATE *)(alarm -> userdata);

    /*instead of calling SCHEDULER_Exceutte directly we need to send a message,
    since timer is running in a diffrent thread (task) */
    msg.XCLASS = PSC_MSG_CLASS;
    msg.XTYPE = E_PSC_NOTIFY_INTERNAL_SCHEDULER;
    msg.SCHEDULER_MSG_PROGRAM_ID = data -> prog_id;
    msg.SCHEDULER_MSG_PROGRAM_USED = data -> is_used;

    stat = XTV_SendMessage (&msg);

	MIL_LOG_2(stat, TIMER_CALLBACK_IS_CALLED__STATUS_d_PROGRAM_ID_d, stat,
		data -> prog_id);

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_progExecute (SCHEDULER_PRIVATE *data)
/*!<
  \Description: execute all the things need to be done when time arrives.
  \Parameters:
		In:
			alarm: alarm needs to be executed
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_progExecute)

    XCATHANDLE		cat_handle;		/*catalog handle*/
    XPROGHANDLE		prog_handle;	/*program handle*/
    XSTATUS			stat = X_OK; /*function status*/
    XSTATUS			cat_lock_stat = X_ERROR; /*catalog lock status*/
    XSTATUS			handle_stat = X_ERROR; /*program handle status*/
    XBOOL			is_disappeared = XTRUE;				/*is program disappeared*/
    XBOOL			is_update_sched = XFALSE;


    if (SCHEDULER_GetIsSchedulerDisabled() == XTRUE) {
		Sched.data.is_used = XFALSE;
		Sched.data.time.time = 0;
        return X_ERROR;
    }

    if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
    }
    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /* Unset timer flag if it's for this program. */
    if ((stat == X_OK) && (Sched.data.prog_id == data -> prog_id)) {
        Sched.data.is_used = XFALSE;
    }

    /*get program handle*/
    if (stat == X_OK)
        handle_stat = XCATALOG_FindById (cat_handle,
			&prog_handle, data->prog_id);
    if ((handle_stat != X_OK) && (stat == X_OK))
        stat = handle_stat;

    XDEBUG_LOW_REPORT_2(0u, "id:%d, status:%d\n", data->prog_id, stat);

    if ((stat == X_OK) && (SCHEDULER_filter(cat_handle, prog_handle) == XTRUE)) 
	{
        stat = CATALOG_IsDisappearedItem (cat_handle, prog_handle, &is_disappeared);

        if ((stat == X_OK) && (is_disappeared == XTRUE)) 
		{
			/* case 1: program disappeared, delete it, and schedule to next one.*/
#ifdef XTVSER_CONFIG_DISPLAY_DISAPPEARED
			stat = SCHEDULER_handleDisappearedEvent(cat_handle, prog_handle);
#else
        	XDEBUG_LOW_REPORT_1(0u, "DeleteInt prog_handle=%d \n", prog_handle);
        	XDEBUG_ERROR_0(0u, "program disappeared, and therefore won't be recorded\n");
        	stat = CATALOG_CommitDeleteItemInternal (cat_handle,
				prog_handle, E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_CANCEL_SRB |
				E_DEL_STRATEGY_DELETE_CONTENT); /* Program is not recording or in playback. */
#endif /* XTVSER_CONFIG_DISPLAY_DISAPPEARED */
			is_update_sched = XTRUE;
        }

		/* case 2: event already finished or event was waiting for being rescheduled, but its end time arrived*/
		else if  ((stat == X_OK) && (EVENT_IsPast(cat_handle, prog_handle) == XTRUE)) 
		{
			stat = SCHEDULER_handlePastEvent(cat_handle, prog_handle);
            is_update_sched = XTRUE;
        }
			/* case 3: event should now be recorded */
		else
		{
			if ((stat == X_OK) && (EVENT_InToRecordState(cat_handle, prog_handle) == XTRUE)) 
			{
				stat = SCHEDULER_initiateRecord (cat_handle, prog_handle);
			}
			if ((stat == X_OK) && (EVENT_InToRemindState(cat_handle, prog_handle) == XTRUE)) 
			{
				stat = SCHEDULER_initiateView (cat_handle, prog_handle);
				XDEBUG_LOW_REPORT_0(0u, "SCHEDULER_initiateView\n");
				is_update_sched = XTRUE;
			}
    	}
    }
    /* fix CQ 267227*/
    else if (stat == X_OK){
		stat = CATALOG_CommitItem (cat_handle, prog_handle, E_COMMIT_CHANGE_FILTER);
		is_update_sched = XTRUE;
    }

    /*free program handle*/
    if (handle_stat == X_OK)
        handle_stat = XCATALOG_FreeProgramHandle (cat_handle,
			prog_handle);
    if ((handle_stat != X_OK) && (stat == X_OK))
        stat = handle_stat;

    /*IF PROGRAM DOENS'T EXIST OR CAN'T BE REACHED
		WE NEED TO FIND THE NEXT ONE THAT NEEDS TO BE RECORDED*/
    if (handle_stat == XCATALOG_WARN_DIDNT_FIND_BY_ID) {
        XDEBUG_ERROR_0(0u, "can't find by id,try to find next");
        is_update_sched = XTRUE;
        stat = X_OK;
    }

    if (is_update_sched == XTRUE) { /* Update scheduler regardless of errors on the way */
        SCHEDULER_Update ();
    }

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if (stat == X_OK)
        stat = cat_lock_stat;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_clearAlarm (ALARM_ABS *alarm)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_clearAlarm)

    XSTATUS		stat = X_OK;


    stat = ALARM_ClearABS (alarm);

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_setAlarm (ALARM_ABS *alarm,
									XTIME time_to_set,
									ALARM_ABS_PROC notifyFunc)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_setAlarm)

	XSTATUS		stat = X_OK;
    XTIME		current_time = XTIME_NULL;
    XUCHAR		time_str[20];
    RB_HANDLE         rbHandle = RB_HANDLE_ILLEGAL;
    XPVR_RB_HANDLE    pvrRbHandle = XPVR_RB_HANDLE_ILLEGAL;
    XBOOL             isInStopRB_Process = XFALSE;
    XCONNID           rb_stop_rec_con = E_XCONNID_UNDEF; /* the connection id which the RB is currently in stop process on */

    /*set the alarm*/
    alarm -> time = time_to_set;
    alarm -> timer_proc = notifyFunc ;


    TYPE2STR_Xtime (time_to_set, time_str);
    XDEBUG_LOW_REPORT_2(0u, "prog_id=%d, time=%s\n", Sched.data.prog_id, time_str);

	/*get time*/
    if (stat == X_OK) {
        stat = X_ERROR;
        current_time.time = 0;
        current_time.milli = 0;
        stat = TDATE_GetCurrent (&current_time);
    }
    if (stat == X_OK) {
        if (TDATE_Diff(time_to_set, current_time) <= 0) {
            stat = RB_GetHandleByPvrRbHandle (pvrRbHandle, &rbHandle);
            if (stat == X_OK){
                isInStopRB_Process = RB_IsStopping(rbHandle,&rb_stop_rec_con);
                if(isInStopRB_Process==XTRUE)
                {
                /*

                Fix for CSCvk64030 :[OSN 73565] Box is not coming out from STANDBY.

                One of the scenario identified to reproduce the issue: 

                1. RB is set ON
                2. Schedule one future event for recording
                3. Press "STANDBY" key during pretune time before SGT of scheduled recording.

                On step 3, STB doesn't go to standby

                RCA : When "STANDBY" key is pressed, XTV tries to close RB, at the same time schedular 
                        task tries to allocate resource (tuner) to intiate scheduled recording. Since RB is 
                        not yet closed and tuner is not available, schedular fails to intiate recording and 
                        continuously retries. Since schedular is running at high priority, it does'nt allow 
                        to close RB and hogs ~90% of CPU time and hence STB does'nt enter into standby.

                Fix Implemented: When RB stop is in progress, allow it to stop by intoducing small delay 
                                between schedular retries.

                */
                    OSTimeDly(100);
                }
            }
            stat = (notifyFunc) (alarm);
        }
        else {
            stat = ALARM_SetABS (alarm);
        }
    }

	MIL_LOG_3(stat, SET_TIMER__STATUS_d_PROGRAM_ID_d_START_TIME_s, stat,
		Sched.data.prog_id, time_str);

	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_getTriggerTime (XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle,
												 XTIME *trigger_time)
/*!<
  \Description: Get the time when program should be triggered by scheduler
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
     XDEBUG_DEFINE_FUNC(SCHEDULER_getTriggerTime)

	XDURATION		temp_duration = XDURATION_NULL;
    XSTATUS stat = X_OK;
	XBOOL is_disappeared = XFALSE;
	XBOOL			is_wait_for_resched = XFALSE;


    /*get start time*/
    if (stat == X_OK) {
        trigger_time -> milli = 0;
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED,
											(XULONG *)(&(trigger_time -> time)));
    }

    if (stat == X_OK) {
		/* case 1 - event disappeared */
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_DISAPPEARED, &is_disappeared);
		if((stat == X_OK) && (is_disappeared == XTRUE)) {
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_EXTENDED,
											(XULONG *)(&temp_duration));
			*trigger_time = TDATE_Add(*trigger_time, temp_duration);
		} else {
			/*  case 2- event is for recording and is waiting to be reschedule */
			if (stat == X_OK) {
				stat = XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED,
												&is_wait_for_resched);
			}

			XDEBUG_LOW_REPORT_1(0u," case 2- event is for recording and is waiting to be reschedule %d ",is_wait_for_resched);
			if ((stat == X_OK) && (EVENT_InToRecordState(cat_handle, prog_handle) == XTRUE)
															&& (is_wait_for_resched == XTRUE)) {
				/* trigger time is the event's end */
				stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION,
																					(XULONG *)(&temp_duration));
				*trigger_time = TDATE_Add (*trigger_time, temp_duration);

				XDEBUG_LOW_REPORT_2(0u," trigger time is %d  duration %d ",*trigger_time,temp_duration);
			} else {
				/* case 3 -   viewed reminder */
				if (EVENT_InViewedState(cat_handle, prog_handle) == XTRUE) {
					/* set timer to end of program */
					stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_EXTENDED,
															(XULONG *)(&temp_duration));
					*trigger_time = TDATE_Add (*trigger_time, temp_duration);
				} else {
					/* case 4 - event is to be record or for reminder */
					if (((stat == X_OK)
						&& ((EVENT_InToRecordState(cat_handle, prog_handle) == XTRUE) || (EVENT_InRecordingState(cat_handle, prog_handle) == XTRUE)))
						|| (EVENT_InToRemindState(cat_handle, prog_handle) == XTRUE))
					{
						stat = SCHEDULER_getRecRemTime(cat_handle, prog_handle, trigger_time);

						XDEBUG_LOW_REPORT_1(0u," case 4 - event is to be record or for reminder %d ",*trigger_time);
					} else {
						/* "Ghost event" */
						/* set timer to end of program */
						stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
												E_XCATALOG_PROP_DURATION_EXTENDED, (XULONG *)(&temp_duration));
						*trigger_time = TDATE_Add (*trigger_time, temp_duration);
					}
				}
			}
		}
	}

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_getRecRemTime (XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle,
												 XTIME *rec_time)
/*!<
  \Description: Get the time when program should be triggered by scheduler
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SCHEDULER_getRecRemTime)

	XSTATUS stat = X_OK;
	XDURATION temp_duration = XDURATION_NULL;
    XDURATION startGuardTime = XDURATION_NULL;
	XDURATION conflictResolutionTime = 0;
#ifdef XTVSER_DAI_BDL_DELIVERY
    XBOOL strategy_bdl = XFALSE;
#endif

	 /*get start time*/
    if (stat == X_OK) {
        rec_time->milli = 0;
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED,
											(XULONG *)(&(rec_time -> time)));
    }


	if (stat == X_OK)
	{
		if (EVENT_InToRemindState(cat_handle, prog_handle) == XTRUE)
		{
			stat = XSETUP_GetTimeBeforeReminder (&temp_duration);
			*rec_time = TDATE_Add (*rec_time, (-1) * temp_duration);
		}
		else
		{
			if ((EVENT_InToRecordState(cat_handle, prog_handle) == XTRUE) ||
				(EVENT_InRecordingState(cat_handle, prog_handle) == XTRUE))
			{
			/* trigger time for recording event is the (start time - max (pre-tune time, SGT, conflict resolution time)) */
				stat = XSETUP_GetTimeBeforeRecord(&temp_duration);
				if (stat == X_OK)
				{
					stat = CATALOG_GetProgStartGuardTime(cat_handle, prog_handle, &startGuardTime);
				}
				if (stat == X_OK)
				{
					stat = XSETUP_GetConflictResolutionTime (&conflictResolutionTime);
				}

#ifdef XTVSER_DAI_BDL_DELIVERY
                /* For Linear Dynamic Ad Insertion BDL, event duration is short so apply shorter PreTuneTime.
                 * ConflictResolution is automatic for BDL so '1 minute before' user conflict resolution does
                 * not apply and hence not including conflictResolutionTime */
                stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &strategy_bdl);
                if((stat == X_OK) && (strategy_bdl == XTRUE))
                {
                    XDEBUG_HIGH_REPORT_2(0u, "prog_hdl %d is BDL and LINEAR_DAI enabled so PreTuneTime %u ms",
                                         prog_handle, XTVSER_CONFIG_SCHEDULER_BDL_PRETUNE_TIME);
                    temp_duration = XTVSER_CONFIG_SCHEDULER_BDL_PRETUNE_TIME;
                }
                else
#endif
                {
                    temp_duration = max (temp_duration, startGuardTime);
                    temp_duration = max (temp_duration, conflictResolutionTime);
                }
				*rec_time = TDATE_Add(*rec_time, ( -1) * temp_duration);
			}
		}
	}

	return stat;
}

/*===========================================================================*/
/*!<
  \Description: Get event start time and duration.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_GetStartTimeAndDuration(XCATHANDLE     cat_handle,
                                                  XPROGHANDLE    prog_handle,
                                                  XTIME*         start_time,
                                                  XDURATION*     duration)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_GetStartTimeAndDuration)

    XSTATUS stat = X_OK;	/*function status*/

    start_time->milli = 0;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED, (XULONG*) & (start_time->time) );

    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_EXTENDED, (XULONG *)duration);

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL SCHEDULER_IsPowerCutEvent (XCATHANDLE      cat_handle,
                                         XPROGHANDLE     prog_handle)
/*!<
  \Description: If the current handle event is time passed, the system will determine the reason for failure by
                comparing between: 1) Event 'end time + guard time'.
                                   2) System initialization time.
                If the event 'end time + guard time' is earlier than the STB initialization time,
                then the event will be mark failure, reason 'TIME_PASSED'.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_IsPowerCutEvent)

    XTIME       start_time;
    XTIME       end_time;
    XDURATION   duration;
    XSTATUS     stat = X_OK;

    stat = SCHEDULER_GetStartTimeAndDuration (cat_handle, prog_handle, &start_time, &duration);

    /*Calculate the program end time*/
    end_time.time = 0;
    end_time.milli = 0;
    if (stat == X_OK)
    {
        end_time = TDATE_Add (start_time, duration);
    }

     XDEBUG_LOW_REPORT_2(0u, "SCHEDULER_IsPowerCutEvent end_time=%d, STBInitTime=%d", end_time.time, STBInitTime.time);
    /*   comparing between:
         1) Event 'end time + guard time'.
         2) System initialization time. */
    if ( ( stat == X_OK ) && ( STBInitTime.time > 0 ) &&
         ( TDATE_Compare(STBInitTime, end_time) > 0))
    {
        return  XTRUE;
    }
    else
    {
        return  XFALSE;
    }
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_handlePastEvent (XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle)
/*!<
  \Description: remove old viewed programs and change status
				for non recorded events
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(SCHEDULER_handlePastEvent)

    XSTATUS		stat = X_OK;
	XBOOL		is_temp = XFALSE;		/*is program temporary*/
	XBOOL 		is_reminder = XFALSE;
	XBOOL 		is_disapp = XFALSE;
#ifdef XTVSER_FEATURE_BDL            
	XBOOL		strategy_bdl = XFALSE;
	XEVENT_STATUS 	     event_status;  
	XULONG 		bdl_last_transmission_time=0; 				/* BDL LTT */
	XTIME 		current_time = XTIME_NULL;					/*current time*/
    XCLIENT_ID client_id = XCLIENT_ILLEGAL_ID;
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
#endif

    if (EVENT_InToRecordState(cat_handle, prog_handle) == XTRUE) {
        /*
        if status=record change status to record failed-reason time passed
        */
		if (stat == X_OK) {
            stat = CATALOG_IsTempItem (cat_handle,
				prog_handle, &is_temp);
        }
		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_DISAPPEARED, &is_disapp);
		}
        if ((stat == X_OK) &&
            (EVENT_IsRecorded(cat_handle, prog_handle) == XFALSE)) {
#ifdef XTVSER_FEATURE_BDL            
            /*We need to retain Suspended BDL recordings past the end time till the Last Transmission Time */
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &strategy_bdl);
			if((stat==X_OK)&&(strategy_bdl == XTRUE))
			{
				if (stat==X_OK){
					stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
				}
				if((stat==X_OK) && (event_status == E_XEVENT_STAT_SUSPENDED_RECORDING)){
					stat=XCATALOG_GetPropLong(cat_handle, prog_handle, E_XCATALOG_PROP_LAST_TRANMISSION_TIME,&bdl_last_transmission_time);
					if(stat==X_OK)
					{
					 stat = TDATE_GetCurrent(&current_time);
					 if((stat==X_OK)&&(current_time.time > bdl_last_transmission_time))
					 {
						  XDEBUG_LOW_REPORT_1(0u,"Deleting Suspended BDL event Prog Handle[%d] past LTT",prog_handle); 
						  XDEBUG_LOW_REPORT_2(0u," Current Time [%u] LTT [%u]",current_time.time,bdl_last_transmission_time);
						  stat = CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle,
							E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_CANCEL_SRB | E_DEL_STRATEGY_DELETE_CONTENT);
						  
					 }
					 else
					 {
					  /* Need to retain the suspended event as still not past LTT*/
					  stat = CATALOG_SetPropNumberInternal (cat_handle,
                             prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED, XTRUE);


#ifdef XTVSER_DAI_BDL_DELIVERY
                         if (stat == X_OK) {
                             stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
                         }
                         if (stat == X_OK) {
                             stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
                         }

                         if (stat == X_OK) {
                        /* Send notification to initiate booking  of the next instance of this asset */
                         XCLIENT_NotifyEvent(E_BDL_NOTIFY_REBOOK_ASSET,prog_id, 0,client_id);
                         XDEBUG_LOW_REPORT_0(0u,"SCHEDULER_handlePastEvent Notify E_BDL_NOTIFY_REBOOK_ASSET \n");
                         }
#endif
					 }
					 return(stat);
					}
				
				} /* event_status ==  E_XEVENT_STAT_SUSPENDED_RECORDING*/
			}/* strategy_bdl == XTRUE */
#endif				
            /* Set an TIME_PASSED reason */
            if(SCHEDULER_IsPowerCutEvent(cat_handle, prog_handle) == XTRUE)
            {
                XDEBUG_LOW_REPORT_3(0u, "Power_Cut prog_id=%d, reason=%d, stat=0x%x\n",prog_handle,E_REC_ERR_REASON_TIME_PASSED,stat);
                stat = CATALOG_SetFailedEvent (cat_handle, prog_handle,
                                               E_REC_ERR_REASON_TIME_PASSED, E_XREC_REASON_POLICY_DEFAULT);
            }
			else if((stat == X_OK) && (is_disapp == XTRUE))
			{
				XDEBUG_LOW_REPORT_3(0u, "Event disappeared prog_id=%d, reason=%d, stat=0x%x\n",prog_handle,E_XREC_ERR_REASON_DISAPPEARED,stat);
				stat = CATALOG_SetFailedEvent (cat_handle, prog_handle,E_XREC_ERR_REASON_DISAPPEARED, E_XREC_REASON_POLICY_DEFAULT);
			}
            else /* Only if there is no better one, set default */
            {
                XDEBUG_LOW_REPORT_3(0u, "NO_DISK prog_id=%d, reason=%d, stat=0x%x\n",prog_handle,E_XREC_ERR_REASON_UNKNOWN,stat);
                stat = CATALOG_SetFailedEvent (cat_handle, prog_handle,
                                               E_XREC_ERR_REASON_REC_TRIGGER_FAILED_UNKNOWN, E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK);
            }
        }
        else {
            /* for recording that was resumed right before it ended - just set internal status to correct value */
            stat = CATALOG_SetPropNumberInternal (cat_handle,
                                                  prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED, XTRUE);
        }
        if (stat == X_OK) {
            stat = XSEMS_Delete (cat_handle, prog_handle);
        }
        /*mika added 03/07/01-if event is temp, need to be sepecificlly commited*/
        if ((stat == X_OK) && (is_temp == XTRUE)) {
            stat = CATALOG_CommitItem (cat_handle, prog_handle, E_COMMIT_CHANGE_SORT);
        }
    }
    else {   /* reminder or ghose event */
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,	E_XCATALOG_PROP_STRATEGY_REMIND, &is_reminder);
		if((stat == X_OK) && (is_reminder))
		{
			/*convert the reminder entry to history only entry if required or delete it*/
	        XDEBUG_LOW_REPORT_1(0u, "Delete reminder prog_handle=%d \n", prog_handle);
			stat = CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle,
				E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_CANCEL_SRB | E_DEL_STRATEGY_DELETE_CONTENT);
		}
		else if(stat == X_OK)
		{
			/* Delete past ghosts*/
			XDEBUG_LOW_REPORT_1(0u, "Delete ghost prog_handle=%d \n", prog_handle);
			stat = CATALOG_CommitDeleteItemInternal(cat_handle,	prog_handle, E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_CANCEL_SRB);
		}

    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL SCHEDULER_filter (XCATHANDLE cat_handle,
								XPROGHANDLE prog_handle)
/*!<
  \Description: Filter Function to get next programs
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{    /* NEW DB */
    XDEBUG_DEFINE_FUNC(SCHEDULER_filter)

    XSTATUS			stat = X_OK;
    XBOOL res = XTRUE;
    XBOOL			is_deleted = XFALSE;
    XBOOL			is_temp = XFALSE;
    E_INTERNAL_REC rec_stat;
    XBOOL is_SaveRB = XFALSE;
	XBOOL isCanceled = XFALSE;
    XBOOL is_SWdownload = XFALSE;
 	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
	XBOOL isIp = XFALSE;
#ifdef RECORD_EXTENSIONS
	XBOOL is_temp_rex = XFALSE;
#endif

	 /* filter out IP assets */
	if ((stat == X_OK) && (res == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIp);
		if((stat == X_OK) && (isIp == XTRUE))
			res = XFALSE;
	}

    if ((stat == X_OK) && (res == XTRUE)) {
        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);
        if ((stat == X_OK) && (is_deleted == XTRUE)) {
            res = XFALSE;
        }
    }
    /*if program is temporary -ignore it*/
    if ((stat == X_OK) && (res == XTRUE)) {
        stat = CATALOG_IsTempItem (cat_handle,
			prog_handle, &is_temp);
        if ((stat == X_OK) && (is_temp == XTRUE)) {
            res = XFALSE;
        }
    }
    /* if program is RB - ignore it */
    if ((stat == X_OK) && (res == XTRUE)) {
        if (CATALOG_IsReviewBuffer(cat_handle, prog_handle) == XTRUE)  {   //NEW_RB

		/*
            CATALOG_IsSaveRequestFromRB (cat_handle,
				prog_handle, &is_SaveRB); //Shlomi changes with reuven
			*/
            stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);

		
			XDEBUG_LOW_REPORT_2(0u," prog_hdl %d rec_stat %d  ",prog_handle,rec_stat);
			
			if(rec_stat == E_INTERNAL_REC_TO_RECORD){		
				res = XTRUE;
			}
			else{
				res = XFALSE;
			}
		/*changed during early EIT implementation so that scheduler will consider RB events*/
		#if 0
            if ((is_SaveRB == XTRUE) && (rec_stat == E_INTERNAL_REC_TO_RECORD))
                res = XTRUE;
            else
                res = XFALSE;
		#endif

			}


     }

    /*in future-check if defered then change it to false*/
    if ((stat == X_OK) && (res == XTRUE)) {
        if (EVENT_IsDeffered (cat_handle, prog_handle) == XTRUE)
            res = XFALSE;
		}


	if ((stat == X_OK) && (res == XTRUE)
            && (!EVENT_InToRecordState (cat_handle, prog_handle))
            && (!EVENT_InToRemindState (cat_handle, prog_handle))
            && (! EVENT_InViewedState(cat_handle, prog_handle)) /* viewed reminder */
            &&  /* ghost */ (!((EVENT_InNoRecordState (cat_handle,
            prog_handle)) && (EVENT_InNoRemindState (cat_handle,
			prog_handle))))) {

        res = XFALSE;
    }

	if((stat == X_OK)&& (res==XTRUE))
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_CANCELLED, &isCanceled);
	}

	if((stat == X_OK)&&(res==XTRUE)&&(isCanceled))
	{
		res = XFALSE;
	}
	if((stat == X_OK)&&(res==XTRUE))
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD, &is_SWdownload);

		if ((stat == X_OK)&&(res==XTRUE) && (is_SWdownload))
			res = XFALSE;
	}

#ifdef RECORD_EXTENSIONS
	/*if the program marked as temp recording extension is */
	if ((stat == X_OK) && (res == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_TEMP_REX,&is_temp_rex);

		if ((stat == X_OK) && (is_temp_rex == XTRUE))
			res = XFALSE;
	}
#endif
	/* if the program is the history only entry - filter out it */
    if ((stat == X_OK) && (res == XTRUE))
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,	E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED || history_state == E_XHISTORY_STATE_SAVING))
		{
			res = XFALSE;
		}
	}

    return res;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG SCHEDULER_SortNext (XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
/*!<
  \Description: Sort the programs so that next program to schedule comes first
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_SortNext)

	XSTATUS			stat = X_OK;
	XSTATUS			stat1 = X_OK;
	XSTATUS			stat2 = X_OK;
	XTIME			time1 = XTIME_NULL;				/*start time*/
    XTIME			time2 = XTIME_NULL;				/*start time*/
    XTIME			current_time = XTIME_NULL;		/*current time*/
	XLONG			time_comp = 0;
    XDURATION		diff = 0;
    XULONG			lg_id1 = 0;
	XULONG			lg_id2 = 0;
	XPROGRAM_ID		progId1 = XPROGRAM_ID_ILLEGAL;
	XPROGRAM_ID		progId2 = XPROGRAM_ID_ILLEGAL;


	if (progHandle1 == progHandle2) {
		return 0;
	}

    /*compare according to scheduled time*/
    stat1 = SCHEDULER_getTriggerTime(cat_handle, progHandle1, &time1);
    stat2 = SCHEDULER_getTriggerTime(cat_handle, progHandle2, &time2);
    /* If I can't read one's time ,it is to be last and if I can't read both the order should be preserved*/
    if (stat2 != X_OK) {
        return -1;
	}
    if (stat1 != X_OK) {
        return 1;
	}

    /* Now ,it is ensure that both times acquired normally : */
    /* return the right order if no equality */

	stat = TDATE_GetCurrent(&current_time);
	if (stat != X_OK) {
		current_time.time = 0;
		current_time.milli = 0;
		stat = X_OK;
	}

    time_comp = TDATE_Compare (time1, time2);
    if (time_comp != 0) {
        if (time_comp < 0) {
            diff = TDATE_Diff (time2, current_time);
        } else {
            diff = TDATE_Diff (time1, current_time);
        }
        if (diff > 5 * MILI_PER_SEC) {
            return time_comp;
        }
    }

    /* Fix for Msky3657 */
    /* the problem was that we check the case of logical channel before the time*/

	/*if both events are InViewedState or both are InToRemindState*/
    if (((EVENT_InViewedState(cat_handle, progHandle1)) && (EVENT_InViewedState(cat_handle, progHandle2)))
		|| ((EVENT_InToRemindState(cat_handle, progHandle1)) && (EVENT_InToRemindState(cat_handle, progHandle2)))) {

        if (stat == X_OK) {
            stat = XCATALOG_GetPropNumber (cat_handle, progHandle1, E_XCATALOG_PROP_LOGICAL_CHANNEL,
											&lg_id1);
		}
		if (stat == X_OK) {
            stat = XCATALOG_GetPropNumber (cat_handle, progHandle2, E_XCATALOG_PROP_LOGICAL_CHANNEL,
											&lg_id2);
		}
        if ((stat == X_OK) && (lg_id1 < lg_id2)) {
            return -1;
		} else {
            return 1;
		}
    }
    /* End of the fix */

	/*if one is for remind and the other is for record- InToRemindState even comes before InToRecordState event*/
    if ((EVENT_InToRecordState(cat_handle, progHandle1)) && (EVENT_InToRemindState(cat_handle, progHandle2))) {
        return 1;
	}
    if ((EVENT_InToRecordState(cat_handle, progHandle2)) && (EVENT_InToRemindState(cat_handle, progHandle1))) {
        return -1;
	}

    /* otherwhise -decide by progid*/
	if (stat == X_OK) {
		stat1 = XCATALOG_GetPropNumber (cat_handle, progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)(&progId1));
		stat2 = XCATALOG_GetPropNumber (cat_handle, progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)(&progId2));
	}

	/* If can't read one's progId ,it is to be last */
    if (stat2 != X_OK) {
        return -1;
	}
    if (stat1 != X_OK) {
        return 1;
	}

	if (progId1 < progId2) {
		return -1;
	} else {
		return 1;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_GetHandle (XCATHANDLE *cat_handle)
/*!<
  \Description: get catalog handle with scheduler filter and sort
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_GetHandle)

    XSTATUS			stat = X_OK;

    if (Sched.next_cat_handle != XCATHANDLE_ILLEGAL) {
        *cat_handle = Sched.next_cat_handle;
    } else {
        stat = E_CATALOG_NULL_POINTER;
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_GetDevices(XDEVMAN_LOGICAL_DEVICE_HANDLE* pPVRCapableDisks,
									XUSHORT* pPVRCapableDisksCount)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_GetDevices)

	XSTATUS stat = X_OK;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingDiskCount=0;
	XUSHORT i = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;

	*pPVRCapableDisksCount = 0;

	XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, existingDisks, &existingDiskCount);
	if(existingDiskCount < 1)
	{
		XDEBUG_ASSERT_ZERO("number of devices less than 1!!!");
		stat = X_ERROR;
	}
	else
	{
		for(i=0; i<existingDiskCount && stat == X_OK; i++)
		{
			stat = XDEVMAN_GetDeviceInfo(existingDisks[i], &deviceInfo);
						
			if((stat == X_OK) && ((deviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) != 0))
			{
				pPVRCapableDisks[*pPVRCapableDisksCount] = existingDisks[i];
				(*pPVRCapableDisksCount)++;
			}
		}
	}

	return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_CheckNext(void)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_CheckNext)
	
	XSTATUS stat = X_OK;
	
    XTIME current_time = XTIME_NULL;
    XTIME next_trigger_time = XTIME_NULL;
    XPROGRAM_ID next_prog_id = XPROGRAM_ID_ILLEGAL;
    XBOOL is_time_init = XFALSE; /* whether time was initialized */
	XBOOL go_to_sleep = XTRUE;
	XBOOL is_power_on = XFALSE;
	XDEVMAN_LOGICAL_DEVICE_HANDLE pPVRCapableDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT nPVRCapableDisksCount = 0;
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;
	XDEVMAN_DEVICE_NEED deviceNeed = XDEVMAN_DEVICE_NEED_UNDEF;
	XUSHORT i = 0;
	
   
    if (XUTIL_IsTimeAvailable (&is_time_init) != X_OK) {
        go_to_sleep = XFALSE;
    }
    if (!is_time_init) {
        go_to_sleep = XTRUE;
    }
    /* Check whether a recording is due to start */
    if (TDATE_GetCurrent (&current_time) != X_OK)
        go_to_sleep = XFALSE;
	
    if (SCHEDULER_GetNextRecordingInfo (& next_prog_id, & next_trigger_time) != X_OK)
        go_to_sleep = XFALSE;
    if ((next_prog_id != XPROGRAM_ID_ILLEGAL) &&
		(TDATE_Diff (next_trigger_time, current_time) < SCHEDULER_NO_SLEEP_THRESHOLD))
        go_to_sleep = XFALSE;
	
	stat = SCHEDULER_GetDevices(pPVRCapableDisks, &nPVRCapableDisksCount);

	if(nPVRCapableDisksCount > 0)
	{
		if(stat == X_OK)
		{
			stat = XDEVMAN_GetDeviceInfo(pPVRCapableDisks[0], &deviceInfo);
		}

		if(stat == X_OK)
		{
			stat = XDEVMAN_GetDeviceNeed(SchedDeviceUser, pPVRCapableDisks[0], &deviceNeed);
		}
		if(stat == X_OK)
		{
			is_power_on = (XBOOL)(deviceInfo.DeviceStates.DiskStates.PowerState == E_XDEVMAN_POWER_STATE_ON);
			XDEBUG_LOW_REPORT_1(0u," go_to_sleep = %d  ",go_to_sleep);				
			//go_to_sleep means that the next recording exceeds SCHEDULER_NO_SLEEP_THRESHOLD.

			//If go_to_sleep is false we request the disk only if it is awake.
			//If go_to_sleep is true we always release the disk.
			if(go_to_sleep == XTRUE)
			{

				for(i=0; i<nPVRCapableDisksCount; i++)
					{
						stat = XDEVMAN_SetDeviceNeed(SchedDeviceUser, pPVRCapableDisks[i], XDEVMAN_DEVICE_NEED_NONE);
					}
			
// No need to check the device need from clients before setting to device man
#if 0			
				if(deviceNeed != XDEVMAN_DEVICE_NEED_NONE)
				{
					for(i=0; i<nPVRCapableDisksCount; i++)
					{
						stat = XDEVMAN_SetDeviceNeed(SchedDeviceUser, pPVRCapableDisks[i], XDEVMAN_DEVICE_NEED_NONE);
					}
				}
#endif 
			}
			else
			{
				if(is_power_on == XTRUE)
				{
					for(i=0; i<nPVRCapableDisksCount; i++)
						{
							stat = XDEVMAN_SetDeviceNeed(SchedDeviceUser, pPVRCapableDisks[i], XDEVMAN_DEVICE_NEED_SHARE);
						}
// No need to check the device need from clients before setting to device man					
#if 0				
					if(deviceNeed != XDEVMAN_DEVICE_NEED_SHARE)
					{
						for(i=0; i<nPVRCapableDisksCount; i++)
						{
							stat = XDEVMAN_SetDeviceNeed(SchedDeviceUser, pPVRCapableDisks[i], XDEVMAN_DEVICE_NEED_SHARE);
						}
					}
#endif					
				}	
			}
		}
	}
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS SCHEDULER_XCLIENT_Notify(_in_ XCLIENT_notifyParams *params)
{
	XDEBUG_DEFINE_FUNC(SCHEDULER_XCLIENT_Notify)
	
	XSTATUS	stat = X_OK;
	XMSG msg;
	
	msg.XCLASS = PSC_MSG_CLASS;	
	msg.XTYPE = E_PSC_NOTIFY_INTERNAL_SCHEDULER_CHECK_NEXT;

	switch (params->reason)
	{
	case E_XDEVMAN_NOTIFY_POWER_STATE_CHANGED:
	case E_XDEVMAN_NOTIFY_ACTIVATION_STATE_CHANGED:
	case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
	case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
	case E_XPVR_NOTIFY_RB_EVENT_CUT_AND_SAVED:
	case E_XPVR_NOTIFY_STOP_RECORD:
	case E_XPVR_NOTIFY_STOP_PLAY:
		stat = XTV_SendMessage(&msg);
		break;
	case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
		switch(params->result.unsigned_val)
		{
		case E_XCATALOG_PROP_START_TIME:
		case E_XCATALOG_PROP_STRATEGY_RECORD:
		case E_XCATALOG_PROP_STRATEGY_REMIND:
			stat = XTV_SendMessage(&msg);
			break;
		default: 
			break;
		}
		break;
	case E_XSETUP_NOTIFY_VALUE_CHANGED:
		switch(params->identifier){
		case E_XSETUP_PROP_START_RECORD_GUARD_TIME:
			stat = XTV_SendMessage(&msg);
		/* no break here, because the scheduler sort update required for SGT change */
		case E_XSETUP_PROP_TIME_BEFORE_RECORD:
		case E_XSETUP_PROP_TIME_BEFORE_TUNE:
			SCHEDULER_UpdateSort();
		break;
		}
	default:
		break;
	}
	return stat;		
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_Disable(void)
{
	XSTATUS stat = X_OK;

	if(SchedulerIsEnabled == XTRUE)
	{
        SCHEDULER_clearAlarm (&(Sched.prog_alarm));
        Sched.data.is_used = XFALSE;
        Sched.data.prog_id = XPROGRAM_ID_ILLEGAL;

		stat = XCATALOG_Close(Sched.next_cat_handle);

		Sched.next_cat_handle = XCATHANDLE_ILLEGAL;
		SchedulerIsEnabled = XFALSE;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_Enable(void)
{
    XDEBUG_DEFINE_FUNC(SCHEDULER_Enable)

    XSTATUS		stat = X_OK;

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
	XDB_FILTER  schedfilterfunc;
	XDB_SORT schedSort;
#endif 	

	if(SchedulerIsEnabled == XFALSE)
	{

#ifndef XTVSER_FEATURE_DB_OVER_SQLITE
		stat = CATALOG_OpenPSCCatalog (&Sched.next_cat_handle,
		(XDB_FILTER) SCHEDULER_filter, (XDB_SORT) SCHEDULER_SortNext, (XUCHAR *) "Sched");

#else /* XTVSER_FEATURE_DB_OVER_SQLITE */
		stat = APPFUNC_GetFilterByType(E_XFILTER_SCHEDULER,&schedfilterfunc);

		if (stat == X_OK){
			XDEBUG_LOW_REPORT_0(0u,  "status = ok for APPFUNC_GetFilterByType(E_XFILTER_SCHEDULER)");
			stat = APPFUNC_GetSortByType(E_XSORT_SCHEDULER,&schedSort);
		}


		if (stat == X_OK){
			XDEBUG_LOW_REPORT_0(0u, "status = ok for APPFUNC_GetSortByType(E_XSORT_SCHEDULER)");
			stat = CATALOG_OpenPSCCatalog (&Sched.next_cat_handle,
						schedfilterfunc,schedSort, (XUCHAR *) "Sched");
		}
#endif /* XTVSER_FEATURE_DB_OVER_SQLITE */ 		
		if (stat == X_OK)
		{
			SchedulerIsEnabled = XTRUE;
		}
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
               IsSchedulerDisabled = XFALSE;
#endif

	}
    return stat;
}

#ifdef XTVSER_CONFIG_DISPLAY_DISAPPEARED 
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS SCHEDULER_handleDisappearedEvent (XCATHANDLE cat_handle,
										          XPROGHANDLE prog_handle)
/*!<
  \Description: Set booked/current recordings that are disappeared as failed events without
                actually deleting them (request by YES)
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
      XDEBUG_DEFINE_FUNC(SCHEDULER_handleDisappearedEvent)
	 XBOOL is_temp = XFALSE;			/*is program temporary*/
	 XSTATUS stat = X_OK;			/*function status*/
	 XBOOL is_reminder = XFALSE;
   
    if (stat == X_OK) {
         stat = CATALOG_IsTempItem (cat_handle,
       		prog_handle, &is_temp);
    }
	 /* if status is in any record state, change status to record failed-reason: disappeared */
    if ((stat == X_OK) &&
       (EVENT_InNoRecordState(cat_handle, prog_handle) == XFALSE)) {  /* it is in a record state */
	    XDEBUG_LOW_REPORT_1(0u, "Setting disappeared record event - prog_handle=%d as failed\n", prog_handle);
        stat = CATALOG_SetFailedEvent (cat_handle, prog_handle,
		    	E_XREC_ERR_REASON_DISAPPEARED, E_XREC_REASON_POLICY_KEEP_LAST_NON_OK); 
    }
    if (stat == X_OK) {
        stat = XSEMS_Delete (cat_handle, prog_handle);
    }
    /*mika added 03/07/01-if event is temp, need to be sepecificlly commited*/
    if ((stat == X_OK) && (is_temp == XTRUE)) {
        stat = CATALOG_CommitItem (cat_handle, prog_handle, E_COMMIT_CHANGE_SORT);
    }
    else {   /* if reminder, just delete it anyway */
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle, 
			E_XCATALOG_PROP_STRATEGY_REMIND, &is_reminder);
		if((stat == X_OK) && (is_reminder))
		{
	        XDEBUG_LOW_REPORT_1(0u, " Delete reminder prog_handle=%d \n", prog_handle);
			stat = CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle, 
				E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_CANCEL_SRB | E_DEL_STRATEGY_DELETE_CONTENT);
		}
		else if(stat == X_OK)
		{
			XDEBUG_LOW_REPORT_2(0u, "Disappeared event prog_handle=%d not for recording or reminder. Stat = %d!\n", prog_handle, stat);
		}

    }

    return stat;
}

#endif /* XTVSER_CONFIG_DISPLAY_DISAPPEARED */
