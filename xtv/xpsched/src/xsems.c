/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: xsems-handling sems and messages

    CODE STANDARDS - for developer to do:
    1. Add implementation details above
    2. Fill in function headers
    3. Move public functions to beginning, statics to end
    4. Write comments for lines with "????"
    5. Translate comments to understandable English

  ===========================================================================
  VSS file:    $Workfile: xSEMS.c $    $Revision: 63 $
  VSS last change:    $Author: Isloutsk $    $Date: 8/29/04 10:31a $    $Modtime: 8/26/04 3:56p $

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
#include "event.h"
#include "appfunc.h"
#include "xutils.h"
#include "xsems.h"
#include "pvr.h"
#include "type2str.h"
#include "mil_xtv_pscm_milestones.h"
#include "mil_debug_api.h"
#include "xinit_int.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XPSCHED)

/*MAX_TIME_DIFF is now replaced with two new feature defines in makefile-
XTVSER_CFG_MAX_TIME_DIFF_EVENT_MOVED and XTVSER_CFG_MAX_TIME_DIFF_EVENT_DISAPPEARED */
#if 0
#if defined (XTVSER_CONFIG_PROJECT_SKY_PLUS) || (XTVSER_CONFIG_PROJECT_MOR)
/* if differemce between event new time and old time is bigger
than this value - remove event. (Sky requirements) */
#define MAX_TIME_DIFF   (6*MILI_PER_HOUR)

#elif defined (XTVSER_CONFIG_PROJECT_DIRECTV)
/* In DirecTV there is requirement not to delete events after any move in schedule.
 Also negative value used to say that disappeared events should be moved to the end of
 the events (not to 6 hours forward). */
#define MAX_TIME_DIFF   (-1)

#endif
#endif


/*Max number of programs in catalog per one monitoring event*/
#define MAX_PROGRAMS XCATALOG_MAX_SAME_REF_ITEMS
/* required spare entries in the monitoring list (MAX-spare max we allow to add explicit)*/
#define REQUIRED_SPARE_ENTRIES 2

/* Error codes */
#define _XSEMS_MODULE 19
#define XSTATUS_XSEMS_DELETED 1
#define W_XSEMS_ITEM_DELETED X_WARN_CREATE(_XSEMS_MODULE,XSTATUS_XSEMS_DELETED,"")
#define XSEMS_WARN_NO_MATCH X_WARN_CREATE(_XSEMS_MODULE,XSTATUS_NO_MATCH,"")
#define XSEMS_ERR_LIST_FULL X_ERR_CREATE(_XSEMS_MODULE,XSTATUS_LIST_FULL,"")
#define XSEMS_ERR_NO_MATCH X_ERR_CREATE(_XSEMS_MODULE,XSTATUS_NO_MATCH,"")
#define XSEMS_ERR_INVALID_PARAMS X_ERR_CREATE(_XSEMS_MODULE,XSTATUS_INVALID_PARAMS,"")

/* Definitions of the service/event related monitor types */
#define XSEMS_EVENT_MONITOR_TYPES (XSEMS_MONITOR_TYPE_SCHEDULE_CHANGE|XSEMS_MONITOR_TYPE_EVENT_INFO)
#define XSEMS_SERVICE_MONITOR_TYPE (XSEMS_MONITOR_TYPE_SERVICE_INFO)

#define DISK_POWER_ON info.l[0]

/* holds module static data */
typedef struct _XSEMS_OBJ {
    XCATHANDLE          cat_handle;
    XCATHANDLE          disappear_handle;
    XPROGRAM_ID         changed_programs[MAX_PROGRAMS];
} XSEMS_OBJ;

typedef struct _XSEMS_LINK_OBJ
{
	XLOCATOR_EVENT event_ref;
	MW_SEMS_HANDLE mw_handle;
	XSEMS_MONITOR_TYPE monitor_type;
} XSEMS_LINK_OBJ;

static int monitor_debug = 0;
static XBOOL Is_spin_down = XFALSE;
static XBOOL Is_xsems_running = XFALSE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XSEMS_OBJ Xsems = {0, 0};

/* if max monitored events number will be changed,
than size of this array should be changed also */
#if defined(XTVSER_CONFIG_PROJECT_DIRECTV) || defined(XTVSER_CONFIG_PROJECT_MOR)
#define MAX_MONITORED_EVENTS 150
#else
#define MAX_MONITORED_EVENTS 50
#endif
static XSEMS_LINK_OBJ Links[MAX_MONITORED_EVENTS];

static XBOOL XsemsIsEnabled = XFALSE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS XSEMS_addInternal (_in_ XCATHANDLE cat_handle ,
								   _in_ XPROGHANDLE prog_handle );

PRVFUNC XSTATUS XSEMS_DeleteInternal (_in_ XCATHANDLE     cat_handle ,
									  _in_ XPROGHANDLE prog_handle,
									  _out_ XBOOL* is_another);

PRVFUNC XSTATUS XSEMS_SetTimeDurationToCatalog (_in_ XCATHANDLE     cat_handle ,
												_in_ XPROGHANDLE prog_handle ,
												_in_ XTIME          new_time,
												_in_ XDURATION      new_duration);

PRVFUNC XSTATUS XSEMS_SetDisappearTimeToCatalog (_in_ XCATHANDLE     cat_handle ,
												 _in_ XPROGHANDLE prog_handle);

PRVFUNC XSTATUS XSEMS_isExistAnother(_in_ XCATHANDLE  cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _out_ XBOOL      *pIs_another);

PRVFUNC XSTATUS XSEMS_updateIfDisappeared (_in_ XCATHANDLE     cat_handle,
										   _in_ XPROGHANDLE prog_handle,
										   _in_ XUSHORT        type);

PRVFUNC XBOOL XSEMS_filterSems (_in_ XCATHANDLE     cat_handle,
								_in_ XPROGHANDLE prog_handle);

PRVFUNC XBOOL XSEMS_FilterDissappered (_in_ XCATHANDLE     cat_handle,
									   _in_ XPROGHANDLE prog_handle);

PRVFUNC XSTATUS XSEMS_getHandle(_out_ XCATHANDLE *pCat_handle);

PRVFUNC XSTATUS XSEMS_HandleEvent(void);

PRVFUNC XSTATUS XSEMS_EventChange(MW_SEMS_HANDLE handleEvent,
								  XSEMS_EVENT_INFO* pEventInfo,
								  XSEMS_CHANGE eventChange);

PRVFUNC XSTATUS XSEMS_StoreUpdatedPrograms(_in_ XCATHANDLE     cat_handle,
										   _in_ XLOCATOR_EVENT xlocator);

PRVFUNC XSTATUS XSEMS_UpdatePrograms(_in_ XCATHANDLE cat_handle,
									 _in_ XUSHORT	 type,
									 _in_ XSEMS_EVENT_INFO* pEventInfo,
									 _in_ XBOOL bLocatorChanged);

PRVFUNC XSTATUS XSEMS_SetUpdateProgram (_in_ XCATHANDLE     cat_handle ,
										_in_ XPROGHANDLE prog_handle ,
										_in_ XUSHORT	    type ,
										_in_ XTIME          new_time ,
										_in_ XDURATION      new_duration);

PRVFUNC XSTATUS XSEMS_MonitorOn(_in_ const XLOCATOR_EVENT* pEvent_ref,
								_in_ const XSEMS_WINDOW* pNominal_schedule,
								_in_ XSEMS_MONITOR_TYPE monitor_type,
								_out_ MW_SEMS_HANDLE *pMw_event_handle);

PRVFUNC XSTATUS XSEMS_MonitorOff (_in_ MW_SEMS_HANDLE  mw_event_handle);

PRVFUNC XSTATUS XSEMS_AddSemsHandle(XLOCATOR_EVENT event_ref,
									XSEMS_MONITOR_TYPE monitor_type,
									MW_SEMS_HANDLE mw_handle);

PRVFUNC XSTATUS XSEMS_DeleteSemsHandle(MW_SEMS_HANDLE mw_handle);

PRVFUNC XBOOL XSEMS_IsEmpty(XULONG indx);

PRVFUNC XSTATUS XSEMS_GetEventHandleByRef(XLOCATOR_EVENT event_ref,
										  XSEMS_MONITOR_TYPE monitor_type,
										  MW_SEMS_HANDLE* pMw_handle);

PRVFUNC XSTATUS XSEMS_GetRefByEventHandle(MW_SEMS_HANDLE mw_handle,
										  XLOCATOR_EVENT* pEvent_ref);

PRVFUNC XSTATUS XSEMS_CheckLocator(XLOCATOR_EVENT old_event_ref,
								   XLOCATOR_EVENT new_event_ref,
								   XBOOL* pbLocatorChanged,
								   XBOOL* pbExist);

PRVFUNC XSTATUS XSEMS_ClearAll(void);

PRVFUNC XSTATUS XSEMS_ServiceMonitorIsRequired(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XBOOL* pIsRequired,
											   XLOCATOR_EVENT* pServiceLocator);

PRVFUNC XSTATUS XSEMS_StopServiceMonitorIsRequired(XBOOL* pIsRequired);

PRVFUNC XSTATUS XSEMS_ServiceChange(MW_SEMS_HANDLE handleEvent,
									XSEMS_EVENT_INFO* pEventInfo);

PRVFUNC XSTATUS XSEMS_CreateServiceLocator(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XLOCATOR_EVENT* pServiceLocator);

PRVFUNC XSTATUS XSEMS_Enable(void);

PRVFUNC XSTATUS XSEMS_Disable(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS XSEMS_Init (void)
{
	XDEBUG_DEFINE_FUNC(XSEMS_Init)

	XSTATUS stat = X_OK;
	XULONG i = 0;

	Is_xsems_running = XFALSE;
	Is_spin_down = XFALSE;

	XDEBUG_APIENTER_0(0u, "started");

    /* Initialize XSEMS module */
    if (stat == X_OK)
	{
		memset(Xsems.changed_programs, 0, MAX_PROGRAMS * sizeof (XPROGRAM_ID));

		for(i = 0; i<MAX_MONITORED_EVENTS; i++)
		{
			Links[i].mw_handle = MW_SEMS_HANDLE_INVALID;
		}
	}

   XsemsIsEnabled = XFALSE;
	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XSEMS_Term (void)
{
	XDEBUG_DEFINE_FUNC(XSEMS_Term)

	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_0(0u, "started");

	Is_xsems_running = XFALSE;

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

PUBFUNC XSTATUS XSEMS_EnterMode(XSYSTEM_MODE_BITMASK mode,
								XSYSTEM_MODE_ACTION action,
								XINIT_CHANGE_MODE_CALLBACK cb_func,
								XULONG compTag)
{
	XDEBUG_DEFINE_FUNC(XSEMS_EnterMode)

	XSTATUS stat = XSTATUS_OK;

	if ((mode & (E_XMODE_PVR|E_XMODE_PDL|E_XMODE_DB))==0)
	{
		if (XsemsIsEnabled == XTRUE)
		{
			if (action == E_XMODE_ACTION_RUN)
			{
				stat = XSEMS_Disable();
				XERR_GO(stat == XSTATUS_OK);

				XsemsIsEnabled = XFALSE;
			}
		}
	}
	else /* one of the modes requiring XSems is ON */
	{
		if (action == E_XMODE_ACTION_RUN)
		{


			stat = XSEMS_Enable();
			XERR_GO(stat == XSTATUS_OK);
		}
		XsemsIsEnabled = XTRUE;
	}

XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_3(0u, "mode requested = %d, action = %d, stat = %d", mode, action, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSEMS_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
										 XSTOP_DEVICE_REASON reason,
										 XINIT_STOP_DEVICE_CALLBACK cb_func,
										 XULONG compTag)
{
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	Is_xsems_running = XFALSE;
#endif

	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSEMS_ReceiveMessage (_in_  XMSG  *msg)
{
	XDEBUG_DEFINE_FUNC(XSEMS_ReceiveMessage)

	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_1(0u, "Message type = %d", msg->XTYPE);

    /* currently we have just one message for XSEMS*/
	switch (msg->XTYPE) {
        case E_PSC_NOTIFY_INTERNAL_XSEMS_CHANGE:
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
		if(Is_xsems_running == XTRUE){

#endif
            stat=XSEMS_HandleEvent();
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	       }
#endif
            break;
		case E_PSC_NOTIFY_INTERNAL_XDB_POWER_CHANGE:
			if(Is_spin_down == XTRUE && msg->DISK_POWER_ON == XTRUE){
				Is_spin_down = XFALSE;
				if(Is_xsems_running == XTRUE){
				stat = XSEMS_Update();
			}
			}
			if(Is_spin_down == XFALSE && msg->DISK_POWER_ON == XFALSE){
				Is_spin_down = XTRUE;
				if(Is_xsems_running == XTRUE){
				stat = XSEMS_Update();
			}
			}
			break;
        default:
            break;
    } /* switch */

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSEMS_Add (_in_ XCATHANDLE     cat_handle ,
						   _in_ XPROGHANDLE prog_handle )
{
	XDEBUG_DEFINE_FUNC(XSEMS_Add)

	XSTATUS stat      = X_OK;   /* function status */
    XBOOL   is_time   = XFALSE; /* is time info avaialble */
    XBOOL   is_stream = XFALSE; /* is tuning info avaialble */
    XUSHORT  num       = 0;      /* num of events in SEMS */
    XUSHORT  max       = 0;      /* max possible num of events in SEMS */

	XDEBUG_APIENTER_2(0u, "Catalog handle = 0x%x, program handle = %d", cat_handle, prog_handle);

    if (stat == X_OK)
        stat = XUTIL_IsTimeAvailable (&is_time);
    if ((stat == X_OK) && (is_time == XFALSE))
        stat = E_PSC_TIME_NOT_AVAILABLE;
    if (stat == X_OK)
        stat = XUTIL_IsTuningInfoAvailable (&is_stream);
    if ((stat == X_OK) && (is_stream == XFALSE))
        stat = E_PSC_TUNING_INFO_NOT_AVAILABLE;

	/*get current and max number of events in SEMS*/
    if (stat == X_OK)
	{
        stat = XMW_SEMS_GetTotalMonitoredEvents (&num);
		XDEBUG_EXTAFTER_2(0u, "XMW_SEMS_GetTotalMonitoredEvents, status = %d, Number = %d", stat, num);
	}
    if (stat == X_OK)
	{
        stat = XMW_SEMS_GetMaxTotalMonitoredEvents (&max);
		XDEBUG_EXTAFTER_2(0u, "XMW_SEMS_GetMaxTotalMonitoredEvents, status = %d, Max Number = %d", stat, max);

	/* This assertion is added because of array of mw_handles of size 50
	If here is possible more than 50 items to monitoring, then should increase this number */
		XDEBUG_ASSERT(max <= MAX_MONITORED_EVENTS);

        /* If SEMS is full then we need to put in the first 50 events
		in the catalog - so we need to refresh. */
		/* We check if there is 2 free entries for
		possible service monitoring related to the event*/
        if ( num >= max-REQUIRED_SPARE_ENTRIES )
            stat = XSEMS_Update ();
        else {
            /* There is room in the SEMS - so just add the new event. */
            stat = XSEMS_addInternal (cat_handle, prog_handle);
        } /*else*/
    }

	/* for trace only */
    if (stat == X_OK)
	{
        stat = XMW_SEMS_GetTotalMonitoredEvents (&num);
		XDEBUG_EXTAFTER_2(0u, "XMW_SEMS_GetTotalMonitoredEvents, status = %d, Number = %d", stat, num);

	}

	MIL_LOG_3(stat, MONITOR_START__STATUS_d_PROGRAM_HANDLE_d_NUM_MONITORED_EVENTS_d,
		stat, prog_handle, num);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSEMS_Delete (_in_ XCATHANDLE     cat_handle ,
							  _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(XSEMS_Delete)

	XSTATUS			stat		= X_OK;   /* function status */
    XBOOL			is_stream	= XFALSE; /* is tuning info avaialble */
    XBOOL			is_another	= XFALSE; /* is there another entry
											in the PSC for that event. */
    XUSHORT			num			= 0;      /* num of events in SEMS */
    XUSHORT			max			= 0;      /* max possible num of events in SEMS */

	XDEBUG_APIENTER_2(0u, "Catalog handle = 0x%x, program handle = %d", cat_handle, prog_handle);

    if (stat == X_OK)
        stat = XUTIL_IsTuningInfoAvailable (&is_stream);

    if ((stat == X_OK) && (is_stream == XFALSE))
        stat = E_PSC_TUNING_INFO_NOT_AVAILABLE;

	/* Delete the event from SEMS*/
    if (stat == X_OK)

        stat = XSEMS_DeleteInternal(cat_handle, prog_handle,
			&is_another);

    /* If we are on the edge of SEMS size we need to update the whole list */
    if ((stat == X_OK) && (!is_another))
	{
	    stat = XMW_SEMS_GetTotalMonitoredEvents (&num);
		XDEBUG_EXTAFTER_2(0u, "XMW_SEMS_GetTotalMonitoredEvents, status = %d, Number = %d", stat, num);
	}

    if ((stat == X_OK) && (!is_another))
	{
        stat = XMW_SEMS_GetMaxTotalMonitoredEvents (&max);
		XDEBUG_EXTAFTER_2(0u, "XMW_SEMS_GetMaxTotalMonitoredEvents, status = %d, Max number = %d", stat, max);
	}

	/* This assertion is added because of array of mw_handles of size 50
	If here is possible more than 50 items to monitoring, then should increase this number */
	XDEBUG_ASSERT(max <= MAX_MONITORED_EVENTS);

	if ((stat == X_OK) && (!is_another)) {
        if (num >= max - (2*REQUIRED_SPARE_ENTRIES))
            stat = XSEMS_Update ();
    }

	MIL_LOG_3(stat, MONITOR_END__STATUS_d_PROGRAM_HANDLE_d_NUM_MONITORED_EVENTS_d,
		stat, prog_handle, num);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSEMS_Update (void)
{
	XDEBUG_DEFINE_FUNC(XSEMS_Update)

    XSTATUS        stat        = X_OK;    /* function status*/
    XSTATUS        handle_stat = X_ERROR; /* program handle status*/
    XCATHANDLE     cat_handle;  /* temporary catalog handle*/
    XPROGHANDLE prog_handle; /* program handle (running in loop)*/
    XULONG            size;        /* size of catalog to enter SEMS*/
    int            i;           /* index in loop*/
    XUSHORT         num_events = 0; /* Number of events currently monitored by SEMS */
    XUSHORT			max			= 0;      /* max possible num of events in SEMS */
    XSTATUS 	   cat_lock_stat = X_ERROR;
	XBOOL 			is_stream = XFALSE;
	XDEBUG_APIENTER_0(0u, "started");

	if (stat == X_OK)
		stat = XUTIL_IsTuningInfoAvailable (&is_stream);
	if ((stat == X_OK) && (is_stream == XFALSE))
		stat = E_PSC_TUNING_INFO_NOT_AVAILABLE;

	MIL_LOG_1(stat, UPDATE_MONITOR_LIST_STARTED__STATUS_d, stat);

	if (stat == X_OK) {
        stat = XSEMS_getHandle(&cat_handle);
	}

    if (stat != X_OK){
        XDEBUG_ERROR_1(0u, "#### 1 : [%x]\n", stat);
	}

    /* Delete all XSEMS elements */
	if(stat == X_OK){
	stat = XSEMS_ClearAll();
	}

    if (stat != X_OK){
        XDEBUG_ERROR_1(0u, "#### 2 : [%x]\n",  stat);
	}

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
    }

    if (stat == X_OK)

        stat = XCATALOG_GetNumItems (cat_handle,
			(XULONG *) &size);

	/* pass on all programs to add the first to record programs to SEMS*/
    if (stat == X_OK) {
        for (i = 0;i < size;i++) {
            /* get program */

            handle_stat = XCATALOG_GetItem (cat_handle,
				&prog_handle, i);

            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;

            if (stat != X_OK){
                XDEBUG_ERROR_2(0u, "#### 3 : [%x] [%d]\n", stat, i);
			}

            if (stat == X_OK)
                stat = XSEMS_addInternal (cat_handle, prog_handle);

            if (stat != X_OK){
                XDEBUG_ERROR_2(0u, "#### 4 : [%x] [%d]\n", stat, i);
			}

            /* free program handle */
            if (handle_stat == X_OK)

                handle_stat = XCATALOG_FreeProgramHandle (
					cat_handle, prog_handle);

            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;

            if (stat != X_OK){
                XDEBUG_ERROR_2(0u, "#### 5 : [%x] [%d]\n", stat, i);
			}

            /* we can put number only as much as exist in SEMS */
		    if (stat == X_OK)
			{
				stat = XMW_SEMS_GetTotalMonitoredEvents (&num_events);
				XDEBUG_EXTAFTER_2(0u, "XMW_SEMS_GetTotalMonitoredEvents, status = %d, Number = %d", stat, num_events);
			}
			if (stat == X_OK)
			{
				stat = XMW_SEMS_GetMaxTotalMonitoredEvents (&max);
				XDEBUG_EXTAFTER_2(0u, "XMW_SEMS_GetMaxTotalMonitoredEvents, status = %d, Max Number = %d", stat, max);
			}

			/* This assertion is added because of array of mw_handles of size 50
			If here is possible more than 50 items to monitoring, then should increase this number */
			XDEBUG_ASSERT(max <= MAX_MONITORED_EVENTS);

            if ((stat == X_OK) && (num_events > max-REQUIRED_SPARE_ENTRIES))
                break;
        }
    }

	    /*unlock catalog*/
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	if (stat != X_OK){
        XDEBUG_ERROR_1(0u, "#### 6 : [%x]\n", stat);
	}

	MIL_LOG_1(stat, UPDATE_MONITOR_LIST_FINISHED__STATUS_d, stat);

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XSEMS_DeleteDissappearIfCatalogFull (void)
{
	XDEBUG_DEFINE_FUNC(XSEMS_DeleteDissappearIfCatalogFull)

    XCATHANDLE      cat_handle;        /* temporary catalog handle */
    XPROGHANDLE  prog_handle;       /* program handle of first program in filter */
#ifdef PSC_DEBUG_ON
    XPROGRAM_ID     prog_id;           /* prog_id of program */
#endif
    XSTATUS         stat        = X_OK;/* function status */
    XSTATUS         handle_stat = X_ERROR;/* program handle status */

	XDEBUG_APIENTER_0(0u, "Started");

	if (stat == X_OK) {
		cat_handle = Xsems.disappear_handle;
		if (cat_handle == XCATHANDLE_ILLEGAL) {
			stat = E_CATALOG_NULL_POINTER;
		}
	}

    /* find first program in filter */
    if (stat == X_OK)

        handle_stat = XCATALOG_GetItem (cat_handle,
			&prog_handle, 0);

    if ((handle_stat != X_OK) && (stat == X_OK))
        stat = handle_stat;

/*CQ464136*/
#ifdef PSC_DEBUG_ON
   /* if found disapered program delete it */
    if (stat == X_OK)
        stat = XCATALOG_GetProgramId (cat_handle,
			prog_handle, &prog_id);
#endif

    if (stat == X_OK){
		XDEBUG_LOW_REPORT_1(0u, "DeleteInt prog_handle=%d \n",prog_handle);

        stat=CATALOG_CommitDeleteItemInternal (cat_handle,
			prog_handle, E_DEL_STRATEGY_DEL_CA);

	}
    /* might be that we need to wait to stop play or record */
    if (stat == W_CATALOG_WAIT_STOP_RECORD) {

        XDEBUG_ERROR_1(0u, "Program %d will be deleted ,after it will stop record\n",
			prog_id);

        stat = X_OK;
    }
    if (stat == W_CATALOG_WAIT_STOP_PLAY) {

        XDEBUG_ERROR_1(0u, "Program %d will be deleted ,after it will stop play\n",
			prog_id);

        stat = X_OK;
    }
	if (stat == XCATALOG_WARN_WAIT_STOP_CONVERSION)
	{
		XDEBUG_ERROR_1(0u, "program %d will be deleted ,after it will stop conversion\n",
			prog_id);
		XDEBUG_ASSERT_ZERO("Conversion of disappeared program!");
		stat = X_OK;
	}

    /* free program handle */
    if (handle_stat == X_OK)

        handle_stat = XCATALOG_FreeProgramHandle (
			cat_handle, prog_handle);

    if ((handle_stat != X_OK) && (stat == X_OK))
        stat = handle_stat;

    /* if no program found , id will be wrong*/
    if (handle_stat == W_CATALOG_NO_INDEX) {
        XDEBUG_ERROR_0(0u, "No dissppeared program to delete\n");
        stat = X_OK;
    }

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}



/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS X48_SEMS_Notify_Changed(void)
/*!<
  \Description: callback function for handling SEMS messages
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(X48_SEMS_Notify_Changed)

	XMSG msg;
	XSTATUS stat;
	stat=X_OK;

	XDEBUG_EAPIENTER_0(0u,"started");

	msg.XCLASS=PSC_MSG_CLASS;
	msg.info.l[0] = 0;
	msg.info.l[1] = 0;

	/* currently here is only one message type for XSEMS*/
	msg.XTYPE=E_PSC_NOTIFY_INTERNAL_XSEMS_CHANGE;

    stat=XTV_SendMessage (&msg);

	XDEBUG_EAPIEXIT_1(0u, "Finished with status = %d", stat);

	return stat;

}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_addInternal (_in_ XCATHANDLE cat_handle ,
								   _in_ XPROGHANDLE prog_handle )
/*!<
  \Description:
 * SARA: if we have more than one PSC entries of the same event, then we will
 * replace the SEMS for the first entry with the SEMS for the last entry.
 * This shouldn't be a problem, but we might have some synchronization problems
 * if we are exactly at the time when the event time changed.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_addInternal)

    XSTATUS   stat     = X_OK;

    XLOCATOR_EVENT eventRef;
	XSEMS_WINDOW window;
	MW_SEMS_HANDLE mw_handle = MW_SEMS_HANDLE_INVALID;
    XTIME     start_time     = XTIME_NULL;     /* program start time */
    XDURATION duration = XDURATION_NULL; /* program duration */
    XSTATUS   cat_lock_stat = X_ERROR;
    XBOOL       is_info_available = XFALSE;
	XSEMS_MONITOR_TYPE monitor=0;
	XBOOL is_required = XFALSE;
#ifdef XTVSER_CONFIG_PROJECT_DBS
    XBOOL   is_disapp = XFALSE;     /* is program disappeared */
	XBOOL  remonitor = XTRUE;
#endif
	XLOCATOR_EVENT service_locator;
    XUSHORT  num       = 0;      /* num of events in SEMS */
    XUSHORT  max       = 0;      /* max possible num of events in SEMS */


    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
    }
	XDEBUG_LOW_REPORT_1(0u, "Add XSems started prog_handle = %d", prog_handle);

	memset(&eventRef, 0, sizeof(XLOCATOR_EVENT));

	if((stat == X_OK) && (XSEMS_filterSems(cat_handle, prog_handle)))
	{
		if(Is_spin_down == XFALSE){
		/* Check here if the service monitoring for the event is required */
		memset(&service_locator, 0, sizeof(XLOCATOR_EVENT));
		stat = XSEMS_ServiceMonitorIsRequired(cat_handle, prog_handle, &is_required,
			&service_locator);

		if(is_required == XTRUE)
		{
			/* Check if the service already is being monitored by the XSEMS */
			if(stat == X_OK)
			{
                stat = XSEMS_GetEventHandleByRef(service_locator, XSEMS_MONITOR_TYPE_SERVICE_INFO, &mw_handle);
			}

			if(stat == X_OK)
			{
				XDEBUG_ASSERT(mw_handle != MW_SEMS_HANDLE_INVALID);
			}
			/* Only if the service is not being monitored currently we should add it to XSEMS monitoring */
			else if (stat == XSEMS_WARN_NO_MATCH)
			{
				stat = XSEMS_MonitorOn(&service_locator, &window,
					XSEMS_MONITOR_TYPE_SERVICE_INFO,&mw_handle);
			}
		}
		}

		/* check if there is still a free entry in the XSEMS list to add the event */
		/*get current and max number of events in SEMS*/
		if(stat == X_OK)
		{
			XDEBUG_EXTBEFORE_0(0u, "XMW_SEMS_GetTotalMonitoredEvents");
	        stat = XMW_SEMS_GetTotalMonitoredEvents (&num);
			XDEBUG_EXTAFTER_2(0u, "XMW_SEMS_GetTotalMonitoredEvents, status = %d, Number = %d", stat, num);
		}

	    if (stat == X_OK)
		{
			XDEBUG_EXTBEFORE_0(0u, "XMW_SEMS_GetMaxTotalMonitoredEvents");
	        stat = XMW_SEMS_GetMaxTotalMonitoredEvents (&max);
			XDEBUG_EXTAFTER_2(0u, "XMW_SEMS_GetMaxTotalMonitoredEvents, status = %d, Max number = %d", stat, max);
		}

		if((stat == X_OK)&&(num < max))
		{

			/* Get locator,time and duration from catalog and build XSEMS_Window entry. */
			if(stat == X_OK)
			{
				stat = CATALOG_GetEventRef(cat_handle, prog_handle, &eventRef);
			}

			if (stat == X_OK) {
				start_time.milli = 0;

				stat = XCATALOG_GetPropNumber (cat_handle,
					prog_handle, E_XCATALOG_PROP_START_TIME, &(start_time.time));
			}
			if (stat == X_OK)

				stat = XCATALOG_GetPropNumber (cat_handle,
					prog_handle, E_XCATALOG_PROP_DURATION, (XULONG *) & duration);

			if (stat == X_OK) {
				stat = X_ERROR;
				window.duration = duration;
				window.start_time= start_time;
				stat = X_OK;
			}

			if (stat != X_OK){
				XDEBUG_ERROR_1(0u, "#### 2 : [%x]\n", stat);
			}

			if (stat == X_OK)
			{
				stat = XSEMS_GetEventHandleByRef(eventRef, XSEMS_EVENT_MONITOR_TYPES, &mw_handle);
			}

			if(stat == X_OK)
			{
				XDEBUG_ASSERT(mw_handle != MW_SEMS_HANDLE_INVALID);
			}
			else if (stat == XSEMS_WARN_NO_MATCH)
			{
				XDEBUG_LOW_REPORT_1(0u, "Handle not found prog_handle = %d", prog_handle);
				stat = X_OK;
			}

			/* if event exist , we need to delete it, since we need to change it*/
			if (stat == X_OK)
			{
				if((stat == X_OK) && (mw_handle != MW_SEMS_HANDLE_INVALID))
				{
#ifdef XTVSER_CONFIG_PROJECT_DBS  /* partial fix for CQ 267205 */
				    stat = CATALOG_IsDisappearedItem (cat_handle, prog_handle, &is_disapp);
					if ((stat == X_OK)&&(is_disapp == XTRUE))  /* we don't want to turn monitor off (and back on again) if is disappeared
									   event.  Otherwise CORE won't give noitification that it's reappeared */
					{
						remonitor = XFALSE;
						XDEBUG_LOW_REPORT_2(0u, "Event with prog handle %d, mw_handle %d is marked disappeared so not turning monitoring off/on!\n",
							 prog_handle, mw_handle);
					}
					else
					{
#endif
					stat = XSEMS_MonitorOff(mw_handle);

#ifdef XTVSER_CONFIG_PROJECT_DBS
				    }
#endif
				}

				else
                {
                    XDEBUG_LOW_REPORT_0(0u, "Not calling XSEMS_MonitorOff!\n");
				}

#ifdef XTVSER_CONFIG_PROJECT_DBS
			  if (remonitor == XTRUE)
			  {
#endif
				if(stat == X_OK)
				{
					stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
						E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, &is_info_available);
				}

				if(stat == X_OK)
				{
					monitor=XSEMS_MONITOR_TYPE_SCHEDULE_CHANGE;

					if(!is_info_available && Is_spin_down == XFALSE)
					{
						monitor|=XSEMS_MONITOR_TYPE_EVENT_INFO;
					}

					stat=XSEMS_MonitorOn(&eventRef,&window, monitor, &mw_handle);
				}
#ifdef XTVSER_CONFIG_PROJECT_DBS
			  }
#endif
			}

			if (stat != X_OK){
				XDEBUG_LOW_REPORT_1(0u, "#### 4 : [%x]\n", stat);
		}
		}
		else
		{
			XDEBUG_LOW_REPORT_1(0u, "There is no free entry to monitor the event %d", prog_handle);
		}

		XDEBUG_LOW_REPORT_2(0u, "Add XSems finished with stat = %d, prog_handle = %d",
			stat, prog_handle);
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "The event prog_handle = %d is not in XSEMS filter", prog_handle);
	}
	    /*unlock catalog*/
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_DeleteInternal (_in_ XCATHANDLE     cat_handle ,
									  _in_ XPROGHANDLE prog_handle,
									  _out_ XBOOL* is_another)
/*!<
  \Description: cancels monitoring for a program
  \Parameters:
      \- cat_handle :
      \- prog_handle :
      \- is_another :
  \Returns:
\*---------------------------------------------------------------------------*/

{

	XDEBUG_DEFINE_FUNC(XSEMS_DeleteInternal)

    XLOCATOR_EVENT	event_ref;
	MW_SEMS_HANDLE mw_handle = MW_SEMS_HANDLE_INVALID;
	XSTATUS stat=X_OK;
	XSTATUS cat_lock_stat = X_ERROR;
	XBOOL is_required = XFALSE;
	XLOCATOR_EVENT service_locator;

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
    }

	XDEBUG_LOW_REPORT_1(0u, "Delete internal started, prog_handle = %d", prog_handle);

	memset(&event_ref,0, sizeof(XLOCATOR_EVENT));
	memset(&service_locator,0, sizeof(XLOCATOR_EVENT));

	/* check if the XSEMS should stop the service monitoring for the event */
	if(stat == X_OK)
	{
		stat = XSEMS_StopServiceMonitorIsRequired(&is_required);
	}

	if(is_required == XTRUE)
	{
		if (stat == X_OK)
		{
			stat = XSEMS_GetRefByEventHandle(mw_handle, &service_locator);
		}
		if (stat == X_OK)
		{
			stat = XSEMS_MonitorOff(mw_handle);
		}
		else if (stat == XSEMS_WARN_NO_MATCH)
		{
			XDEBUG_LOW_REPORT_0(0u, "There is no service to delete");
			stat = X_OK;
		}
	}

	if (stat == X_OK)

        stat = CATALOG_GetEventRef(cat_handle,
			prog_handle, &event_ref);


    /* Check if program is in SEMS and needs to be deleted */
	if (stat == X_OK)
	{
		stat = XSEMS_GetEventHandleByRef(event_ref, XSEMS_EVENT_MONITOR_TYPES, &mw_handle);
	}
	if(stat == X_OK)
	{
		XDEBUG_ASSERT(mw_handle != MW_SEMS_HANDLE_INVALID);
	}
	else if (stat == XSEMS_WARN_NO_MATCH)
	{
		XDEBUG_LOW_REPORT_1(0u, "Handle not found prog_handle = %d", prog_handle);
		stat = X_OK;
	}

	if((stat == X_OK) && (mw_handle != MW_SEMS_HANDLE_INVALID))
	{
        /* Delete only if there is no other PSC entry for that event ref. */
        stat = XSEMS_isExistAnother(cat_handle, prog_handle,
			is_another);

        if ((stat == X_OK) && (!(*is_another)))
		{
			stat = XSEMS_MonitorOff(mw_handle);
		}
	}

	XDEBUG_LOW_REPORT_3(0u, "Delete internal was finished with stat = %d, prog_handle = %d, is_another = %d",
		stat, prog_handle, *is_another);
   /*unlock catalog*/
	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_SetTimeDurationToCatalog (_in_ XCATHANDLE     cat_handle ,
												_in_ XPROGHANDLE prog_handle ,
												_in_ XTIME          new_time,
												_in_ XDURATION      new_duration)
/*!<
  \Description: Set new time and duration for messages appear and change
  \Parameters:
      \- cat_handle :
      \- prog_handle :
      \- new_time :
      \- new_duration :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_SetTimeDurationToCatalog)

	XSTATUS           stat     = X_OK;
    XTIME             old_time = XTIME_NULL;
    XDURATION         time_diff;
    XDURATION         old_duration = XDURATION_NULL;
    XBOOL             is_info_available = XTRUE;
    XSTATUS   		  cat_lock_stat = X_ERROR;
	XBOOL	is_schedule_invalid = XFALSE;
    XUCHAR		time_str[20];

	/* not E_XCATALOG_PROP_START_TIME_EXTENDED */
    if ( stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME, &old_time.time);
	}
    if ( stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION, (XULONG *)&old_duration);
	}
	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
			E_XCATALOG_PROP_SCHEDULE_INFO_IS_INVALID, &(is_schedule_invalid));
	}

    if ( stat == X_OK ) {
        /* If program has moved by more than 6 hours then
		it will be deleted (Sky+ req.) */
        old_time.milli = 0;
        time_diff = TDATE_Diff(new_time, old_time);
        if ((XTVSER_CFG_MAX_TIME_DIFF_EVENT_MOVED >= 0) &&
			((time_diff > XTVSER_CFG_MAX_TIME_DIFF_EVENT_MOVED) || (time_diff < (-1 * XTVSER_CFG_MAX_TIME_DIFF_EVENT_MOVED))) &&
			(!is_schedule_invalid)) {
			XDEBUG_LOW_REPORT_1(0u, "DeleteInt prog_handle=%d \n",prog_handle);

            stat = CATALOG_CommitDeleteItemInternal (cat_handle,
				prog_handle,E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_CANCEL_SRB |
				E_DEL_STRATEGY_DELETE_CONTENT);

            /* If currently recording or in playback
			deletion will not be done immediately.*/
            if ((stat == W_CATALOG_WAIT_STOP_RECORD) ||
                (stat == W_CATALOG_WAIT_STOP_PLAY) ||
				(stat == XCATALOG_WARN_WAIT_STOP_CONVERSION)||
                (stat == X_OK)) {
                stat = W_XSEMS_ITEM_DELETED;
            }
        }
        else {
    		/*lock catalog*/
    		if (stat == X_OK) {
                cat_lock_stat = XCATALOG_Lock (cat_handle);
				stat = cat_lock_stat;
    		}
            /* Store new time and duration */
			if((stat == X_OK) && (TDATE_Compare(old_time, new_time)!=0))
			{
                stat = CATALOG_SetPropNumberInternal (cat_handle,
					prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG) new_time.time,XTRUE);
			}
			if((stat == X_OK) && (new_duration != old_duration))
			{
                stat = CATALOG_SetPropNumberInternal (cat_handle,
					prog_handle, E_XCATALOG_PROP_DURATION, (XULONG) new_duration,XTRUE);
			}

            /* If this is the first time we get information for that program,
			don't set schedule changed flag. */
            if (stat == X_OK)
			{
				stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
					E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, &is_info_available);
            }
            if ((stat == X_OK) && is_info_available && ((old_duration != new_duration) || (TDATE_Diff (new_time, old_time) != 0))) {
                /* Set schedule change flag */
                stat = CATALOG_SetPropBooleanInternal (cat_handle, prog_handle,
					E_XCATALOG_PROP_SCHEDULE_CHANGED, XTRUE,XTRUE);
            }
			if ((stat == X_OK) && (EVENT_IsPast(cat_handle,prog_handle)== XTRUE)&& (EVENT_InRecordingState(cat_handle, prog_handle) == XFALSE)&&(EVENT_InRecordedState(cat_handle,prog_handle)==XFALSE))
			{
				stat =CATALOG_SetFailedEvent(cat_handle,prog_handle,
						E_XREC_ERR_REASON_MOVED_TO_PAST,E_XREC_REASON_POLICY_KEEP_LAST_NON_OK);
				XDEBUG_LOW_REPORT_1(0u,"Its the past event for the prog id %d",prog_handle);
				if (stat == X_OK) {
            	stat = XSEMS_Delete (cat_handle, prog_handle);
        		}
			}

		   /*unlock catalog*/
			if (cat_lock_stat == X_OK)
                cat_lock_stat = XCATALOG_Unlock (cat_handle);
			if ((cat_lock_stat != X_OK) && (stat == X_OK))
				stat = cat_lock_stat;
        }
    }

    /* Do finish process in order to update all PSC modules about this change. */
    if (stat == X_OK)
	{
        stat = CATALOG_RefreshProgram (cat_handle, prog_handle);
	}

    TYPE2STR_Xtime (new_time, time_str);

	MIL_LOG_4(stat, SET_TIME_DURATION_TO_CATALOG__STATUS_d_PROGRAM_HANDLE_d_START_TIME_s_DURATION_d,
		stat, prog_handle, time_str, new_duration);

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_SetDisappearTimeToCatalog (_in_ XCATHANDLE     cat_handle ,
												 _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Set new time and duration for message disappear
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_SetDisappearTimeToCatalog)

	XTIME   start_time      = XTIME_NULL;   /* time of program */
    XBOOL   is_disapp = XTRUE;          /* is program disappeared */
    XUCHAR  updates   = UPDATE_DEFAULT; /* updates property */
    XSTATUS stat      = X_OK;
    XSTATUS cat_lock_stat = X_ERROR;
	XBOOL	is_disappear_allowed = XTRUE;
    XUCHAR		time_str[20];

    /* Mika added:27/05/01:if program is already disappeared,
	ignore new message */
    stat = CATALOG_IsDisappearedItem (cat_handle,
		prog_handle, &is_disapp);

	if (stat == X_OK)
	{
		stat = XPVR_IsDisappearAllowed(cat_handle, prog_handle, &is_disappear_allowed);
	}

    if ((is_disappear_allowed == XTRUE) && (is_disapp == XFALSE)) {
    	/*lock catalog*/
    	if (stat == X_OK)
		{
            cat_lock_stat = XCATALOG_Lock (cat_handle);
			stat = cat_lock_stat;
    	}
		/* For DirecTv project no need to move start time to the future,
		so enter here for other projects only*/
		if(XTVSER_CFG_MAX_TIME_DIFF_EVENT_DISAPPEARED>=0)
		{
        /* Set duration and  original time + 6 hours (in order to catch
		future changes to that event or delete it if it doesn't appear
		more than 6 hours after original time */
        if (stat == X_OK)
			{
			/* not E_XCATALOG_PROP_START_TIME_EXTENDED */
            stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG *) &start_time.time);
			}
		if (stat == X_OK)
			{
				start_time = TDATE_Add (start_time, XTVSER_CFG_MAX_TIME_DIFF_EVENT_DISAPPEARED);
			}
        if (stat == X_OK)
			{
            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG) start_time.time,XTRUE);
			}
		}
        /* turn on the disappear flag*/
        if (stat == X_OK)

            stat = XCATALOG_GetPropU8 (cat_handle,
				prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, &updates);

        if (stat == X_OK)
            UPDATE_SET_DISAPP (updates);

        if (stat == X_OK)
		{
            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, updates,XTRUE);
		}

        if (stat == X_OK)
		{
			stat = CATALOG_UpdateRecReason(cat_handle,prog_handle,
				E_XREC_ERR_REASON_DISAPPEARED,E_XREC_REASON_POLICY_KEEP_LAST_NON_OK,XTRUE);

			XDEBUG_LOW_REPORT_1(0u, "Setting disappeared reason , stat=%d", stat);
		}

		/* Do finish process in order to update all PSC modules about this change. */
		if (stat == X_OK)
		{
			stat = CATALOG_RefreshProgram (cat_handle, prog_handle);
		}

		/*unlock catalog*/
		if (cat_lock_stat == X_OK)
            cat_lock_stat = XCATALOG_Unlock (cat_handle);
		if ((cat_lock_stat != X_OK) && (stat == X_OK))
			stat = cat_lock_stat;
    }
	else
	{
		if (is_disappear_allowed == XFALSE)
		{
			XDEBUG_ASSERT_ZERO("Disappearance of the entry is not allowed");
		}
	}
    TYPE2STR_Xtime (start_time, time_str);

	MIL_LOG_3(stat, SET_DISAPPERED_TO_CATALOG__STATUS_d_PROGRAM_HANDLE_d_START_TIME_s,
		stat, prog_handle, time_str);

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_isExistAnother(_in_ XCATHANDLE  cat_handle,
									 _in_ XPROGHANDLE prog_handle,
									 _out_ XBOOL       *pIs_another)
/*!<
  \Description: Check if there is another entry in the PSC for that event ref.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
      \- pIs_another :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_isExistAnother)

	XSTATUS        stat        = X_OK;
    XLOCATOR_EVENT xlocator;
    XTIME          start_time = XTIME_NULL;
    XCATHANDLE     sems_cat_handle;
    int numItemsFound = 0;

	memset(&xlocator,0, sizeof(XLOCATOR_EVENT));

    /* Get program event ref */
    if (stat == X_OK) {
        stat = CATALOG_GetEventRef(cat_handle, prog_handle, &xlocator);
    }
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
            E_XCATALOG_PROP_START_TIME, &(start_time.time));
    }

    if (stat == X_OK) {
        stat = XSEMS_getHandle(&sems_cat_handle);
    }

    //get the num of events with this event ref
    if (stat == X_OK) {
        stat = CATALOG_GetNumOfProgsWithSameRef(sems_cat_handle, &xlocator, &start_time, &numItemsFound);
    }

    if (stat==X_OK && numItemsFound > 1)
        *pIs_another = XTRUE;
    else
        *pIs_another = XFALSE;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_updateIfDisappeared (_in_ XCATHANDLE     cat_handle,
										   _in_ XPROGHANDLE prog_handle,
										   _in_ XUSHORT   type)
/*!<
  \Description: update program if it was disappeared by message type
  \Parameters:
      \- cat_handle :
      \- prog_handle :
      \- type :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_updateIfDisappeared)

	XTIME   start_time    = XTIME_NULL;   /* time of program */
    XUCHAR  updates = UPDATE_DEFAULT; /* updates property */
    XSTATUS stat    = X_OK;           /* function status */
    XSTATUS        cat_lock_stat = X_ERROR; /* catalog lock status */

    switch (type) {
        case XSEMS_CHANGE_CANCELLED:
            /* mika changed :07/08/01 removed code from here to SetDisapper function,
               since we need to check if disappear before we set the flag*/
            break;

        case XSEMS_CHANGE_MOVED:
        case XSEMS_CHANGE_REAPPEARED:
        	if (stat == X_OK) {
                cat_lock_stat = XCATALOG_Lock (cat_handle);
            	stat = cat_lock_stat;
        	}
            if (stat == X_OK)

                stat = XCATALOG_GetPropU8 (cat_handle,
					prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, &updates);

            /*mika adeed 09/04/01- if program was disappeared
				we added it 6 hours so we need to remove them*/
			/* For DirecTv project start time was not changed,
			so no need to enter to the code below */
            if ((UPDATE_IS_DISAPP(updates) == XTRUE) && (XTVSER_CFG_MAX_TIME_DIFF_EVENT_DISAPPEARED>=0))
			{
				/* not E_XCATALOG_PROP_START_TIME_EXTENDED */
                stat = XCATALOG_GetPropNumber (cat_handle,
					prog_handle, E_XCATALOG_PROP_START_TIME, &start_time.time);

				if (stat == X_OK)
				{
                    start_time = TDATE_Add (start_time, ( -1 * XTVSER_CFG_MAX_TIME_DIFF_EVENT_DISAPPEARED));

                    stat = CATALOG_SetPropNumberInternal (
						cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME, start_time.time,XTRUE);
                }
            }
            /* Clear disappear flag */
            if (stat == X_OK) {
                UPDATE_CLR_DISAPP (updates);
            }
            if (stat == X_OK)

                stat = CATALOG_SetPropNumberInternal (cat_handle,
					prog_handle, E_XCATALOG_PROP_UPDATES_TEMPORARY, updates,XTRUE);

        	if (cat_lock_stat == X_OK)
                cat_lock_stat = XCATALOG_Unlock (cat_handle);
        	if ((cat_lock_stat != X_OK) && (stat == X_OK))
            	stat = cat_lock_stat;
            break;
    } /* switch */

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL XSEMS_filterSems (_in_ XCATHANDLE     cat_handle,
								_in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Filter in all programs which needs to be in SEMS
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_filterSems)

	XSTATUS     stat       = X_OK;   /* function status*/
    XBOOL       is_deleted = XFALSE; /* is program deleted*/
    XBOOL       is_temp    = XFALSE; /* filter out temporary programs*/
    XBOOL       res        = XTRUE;  /* return value*/
    XBOOL       is_manual_rec = XFALSE;
	XBOOL		is_cancelled = XFALSE;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;

    XBOOL isIp = XFALSE;

#ifdef XTVSER_DAI_BDL_DELIVERY
    XBOOL strategy_bdl = XFALSE;

        /* filter out bdl assets */
        if ((stat == X_OK) && (res == XTRUE)){
                stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &strategy_bdl);
                if((stat == X_OK) && (strategy_bdl == XTRUE))
                        res = XFALSE;
        }
#endif
	 /* filter out IP assets */
	if ((stat == X_OK) && (res == XTRUE)){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&isIp);
		if((stat == X_OK) && (isIp == XTRUE))
			res = XFALSE;
	}

	/* question - should we record marked to delete programs-
       I think we at least don't need to count them */
    if (stat == X_OK) {

        stat = CATALOG_IsDeletedItem (cat_handle,
			prog_handle, &is_deleted);

	}
    if (stat == X_OK) {
        if (is_deleted == XTRUE)
            res = XFALSE;
    }

    /* No use for sems for manual record events */
    if ((stat == X_OK) && (res == XTRUE)) {

        is_manual_rec = CATALOG_IsManualRecordItem(
			cat_handle, prog_handle);

        if (is_manual_rec == XTRUE)
            res = XFALSE;
    }

    /* if program is temporary -ignore it */
    if (stat == X_OK)

        stat = CATALOG_IsTempItem (cat_handle,
			prog_handle, &is_temp);

    if ((stat == X_OK) && (is_temp == XTRUE))
        res = XFALSE;

	if ((stat == X_OK) && (res == XTRUE))
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_CANCELLED, &is_cancelled);
	}

	if((stat == X_OK)&&(is_cancelled == XTRUE))
	{
		res = XFALSE;
	}

	/* if the program is the history only entry - filter out it */
    if ((stat == X_OK) && (res == XTRUE))
	{
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &history_state);

		if ((stat == X_OK) &&
			(history_state == E_XHISTORY_STATE_SAVED ||
			history_state == E_XHISTORY_STATE_SAVING))
		{
			res = XFALSE;
		}
	}

    /* If event is recorded / reminded then we don't need to monitor time changes. */

    if ((stat == X_OK) && (res == XTRUE) &&
        ((EVENT_InRecordedState(cat_handle, prog_handle)) ||
        (EVENT_InViewedState(cat_handle, prog_handle)))) {
        res = XFALSE;
    }
    return res;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL XSEMS_FilterDissappered (_in_ XCATHANDLE     cat_handle,
									   _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: Filter in only disappeared messages
                ???? disappeared has one "S"
  \Parameters:
      \- cat_handle :
      \- prog_handle:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_FilterDissappered)

	XBOOL  is_disappeared;

    CATALOG_IsDisappearedItem (cat_handle, prog_handle,
		&is_disappeared);

    return is_disappeared;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_getHandle(_out_ XCATHANDLE *pCat_handle)
/*!<
  \Description: Return sems internal catalog handle
  \Parameters:
      \- pCat_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_getHandle)

	XSTATUS stat = X_OK;

   	if (Xsems.cat_handle != XCATHANDLE_ILLEGAL)
	{
    	*pCat_handle = Xsems.cat_handle;
	} else {
		stat = E_CATALOG_NULL_POINTER;
	}

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_HandleEvent(void)
/*!<
  \Description: handles SEMS events
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_HandleEvent)

	XSTATUS stat=X_OK;
	MW_SEMS_HANDLE handleEvent = MW_SEMS_HANDLE_INVALID;
	XSEMS_EVENT_INFO eventInfo;
	XSEMS_CHANGE eventChange = XSEMS_CHANGE_UNDEF;
    XUCHAR event_ref_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";


	memset(&eventInfo, 0, sizeof(eventInfo));

	for(;stat == X_OK;)
	{
		if(stat == X_OK)
		{
			XDEBUG_EXTBEFORE_0(0u, "XMW_SEMS_GetChangedEventInfo");
			stat = XMW_SEMS_GetChangedEventInfo(&handleEvent, &eventInfo, &eventChange);
			TYPE2STR_XlocatorEvent( &(eventInfo.event_ref), event_ref_str );
			XDEBUG_EXTAFTER_8(0u, "XMW_SEMS_GetChangedEventInfo, status = %d, MW handle = %d, Locator = %s, \
								  Start time = %d, Duration = %d, Cached info is valid= %d, \
								  Extended info is valid = %d, Change event = %d",
								  stat, handleEvent, event_ref_str, eventInfo.schedule.start_time,
								  eventInfo.schedule.duration, eventInfo.is_cached_valid,
								  eventInfo.is_extended_valid, eventChange);
		}

		if(stat == X_OK)
		{
			if(handleEvent == MW_SEMS_HANDLE_INVALID)
			{
				break;
			}
			switch (eventChange)
			{
			case XSEMS_CHANGE_MOVED:
			case XSEMS_CHANGE_REAPPEARED:
			case XSEMS_CHANGE_CANCELLED:
			case XSEMS_CHANGE_EVENT_INFO_AVAILABLE:
                stat=XSEMS_EventChange(handleEvent, &eventInfo,eventChange);
				break;
			case XSEMS_CHANGE_SERVICE_INFO_AVAILABLE:
				/* in service info updates schedule information is not valid and ignored */
				stat = XSEMS_ServiceChange(handleEvent,	&eventInfo);
				break;
			default:
				XDEBUG_ERROR_1(0u, "Unknown event change = %d", eventChange);
				break;
			}
		}
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_EventChange(MW_SEMS_HANDLE handleEvent,
								  XSEMS_EVENT_INFO* pEventInfo,
								  XSEMS_CHANGE eventChange)
/*!<
  \Description: handles change of event`s time and duration
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_EventChange)

	XSTATUS stat=X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /* catalog lock status */

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    XSTATUS cser_stat = X_ERROR; /* catalog lock status */
#endif

	XLOCATOR_EVENT event_ref;
	MW_EVENT_REF mw_event_ref;
	XBOOL valid_event_id;
	XCATHANDLE cat_handle;
	XBOOL bLocatorChanged = XFALSE;
	XBOOL bExist = XFALSE;
	XSEMS_CHANGE eventChangeInt = eventChange;
    XUCHAR event_ref_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR time_str[20];
#ifdef XTVSER_FEATURE_MOR_IGNORE_EVENTID_CHANGE
	XLOCATOR_EVENT new_event_ref;
#endif

	TYPE2STR_XlocatorEvent( &(pEventInfo->event_ref), event_ref_str );
    TYPE2STR_Xtime (pEventInfo->schedule.start_time, time_str);

	MIL_LOG_7(stat, EVENT_CHANGE__STATUS_d_MIDDLEWARE_HANDLE_x_LOCATOR_EVENT_s_START_TIME_s_DURATION_d_CACHED_INFO_VALID_d_EXTENDED_INFO_VALID_d,
		stat, handleEvent, event_ref_str, time_str, pEventInfo->schedule.duration,
		pEventInfo->is_cached_valid, pEventInfo->is_extended_valid);

	memset(&mw_event_ref,0, sizeof(MW_EVENT_REF));
	memset(&event_ref,0, sizeof(XLOCATOR_EVENT));

    /* get SEMS catalog handle - use for getting programs according to filter. */
	if (stat == X_OK) {
        stat = XSEMS_getHandle (&cat_handle);
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	XDEBUG_LOW_REPORT_1(0u, "Event change started handle = %d", handleEvent);

	if((stat == X_OK)&&(eventChange == XSEMS_CHANGE_EVENT_INFO_AVAILABLE))
	{
		eventChangeInt = XSEMS_CHANGE_MOVED;
	}

	if (stat == X_OK)
	{
		stat = XSEMS_GetRefByEventHandle(handleEvent, &event_ref);
	}

	if (eventChange == XSEMS_CHANGE_CANCELLED)
	{
#ifdef XTVSER_FEATURE_MOR_IGNORE_EVENTID_CHANGE

	/*DOXTV requirement update the locater if eventID changes*/
	if (stat == X_OK){
	/*Ask MW if the event is really disappeared or not ?? */
		stat = XMW_GetDisappearedLocator(event_ref, pEventInfo->schedule,&new_event_ref);

		if(stat == X_OK){
		/* MW replies: event is not disappeared but event ID is changed.
		Update the new locater*/
			pEventInfo->event_ref = new_event_ref;
			eventChangeInt = XSEMS_CHANGE_MOVED;
		}else if(stat== XSTATUS_NOT_AVAILABLE){
			/* MW relpies: Yes event is actually disappeared.*/

			stat = XMW_LOCATOR_EVENT_Read(&event_ref, &valid_event_id,&mw_event_ref);

			if (stat == X_OK)
			{
				stat = XMW_LOCATOR_EVENT_Make(valid_event_id, mw_event_ref, &(pEventInfo->event_ref));
			}
		}else{
			XDEBUG_ERR1_1("Middleware: Event info not found or parameter error = %d",stat);
			XDEBUG_ASSERT(stat == X_OK);
		}
	}

#else
		if (stat == X_OK)
		{
			TYPE2STR_XlocatorEvent(&event_ref, event_ref_str);
			XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_EVENT_Read, event ref = %s", event_ref_str);
			stat = XMW_LOCATOR_EVENT_Read(&event_ref, &valid_event_id,&mw_event_ref);
			XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_EVENT_Read, status = %d, Event is valid = %d",
				stat, valid_event_id);
		}
		if (stat == X_OK)
		{
			XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_EVENT_Make, valid_event_id = %d", valid_event_id);
			stat = XMW_LOCATOR_EVENT_Make(valid_event_id, mw_event_ref, &(pEventInfo->event_ref));
			TYPE2STR_XlocatorEvent(&(pEventInfo->event_ref), event_ref_str);
			XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_EVENT_Make, status = %d, Locator = %s", stat, event_ref_str);
		}
#endif
	}

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
         if(eventChange == XSEMS_CHANGE_MOVED)
         {
            cser_stat = XSIGNUP_HandleSems_EventScheduleUpdate(cat_handle,&event_ref);
            if(cser_stat != X_OK)
            {
                 stat = cser_stat;
 	   		     XDEBUG_LOW_REPORT_1(0u,"\n\n Failed to handle the Prime Event : XSIGNUP_HandleSems_EventScheduleUpdate returned %d ",stat);
            }
            else
            {
                 stat =  X_ERROR;
            }
         }
#endif

	if (stat == X_OK)
	{
		stat = XSEMS_CheckLocator(event_ref, pEventInfo->event_ref, &bLocatorChanged, &bExist);
	}
	/*Store all the programs relevant for that locator - we need to get all programs
	  before changing them because changes affect the sort (the find next). */
	if (stat == X_OK)
		stat = XSEMS_StoreUpdatedPrograms(cat_handle, event_ref);

	if(bExist)
	{
		if (stat == X_OK)
		{


            #ifdef XTVSER_CONFIG_PROJECT_DIRECTV
				XDEBUG_LOW_REPORT_2(0u, "Event locator changed and exists: from channel: %d to channel: %d",
				                 event_ref.channel_object_id, pEventInfo->event_ref.channel_object_id);

            #elif defined XTVSER_CONFIG_PROJECT_SKY_PLUS
			XDEBUG_LOW_REPORT_2(0u, "Event locator changed and exists: from channel: %d to channel: %d",
				                 event_ref.channel_key, pEventInfo->event_ref.channel_key);
            #endif

			stat = XSEMS_UpdatePrograms(cat_handle, XSEMS_CHANGE_CANCELLED, pEventInfo,
				                             bLocatorChanged);

		}
	}
	else
	{
		if (stat == X_OK)
		{
			stat = XSEMS_UpdatePrograms(cat_handle, eventChangeInt, pEventInfo, bLocatorChanged);
		}

		/*we have to disable monitoring for info changes of this event*/
		if(eventChange == XSEMS_CHANGE_EVENT_INFO_AVAILABLE)
		{
			if(stat == X_OK)
			{
				/*The function UpdatePrograms, after changing of start time and duration of
				an event, calls monitor off and monitor on for the event,
				so handleEvent is invalid and should be updated from core*/
				stat = XSEMS_GetEventHandleByRef(pEventInfo->event_ref,
					XSEMS_EVENT_MONITOR_TYPES, &handleEvent);
				if (stat == XSEMS_WARN_NO_MATCH)
				{
					/*if an event wasn`t monitored by the PSC,
					it is not error, we just should not do MonitorOff for it */
					stat = X_OK;
				}
			}

			if((stat==X_OK)&&(handleEvent != MW_SEMS_HANDLE_INVALID))
			{
				stat = XSEMS_MonitorOff(handleEvent);
			}

			if(stat==X_OK)
			{
				stat=XSEMS_MonitorOn(&(pEventInfo->event_ref),&(pEventInfo->schedule),
					XSEMS_MONITOR_TYPE_SCHEDULE_CHANGE, &handleEvent);
			}
		}
	}

	if (stat == XSEMS_WARN_NO_MATCH)
	{
		/* We don`t want to assert if the event was not monitored by the PSC,
			because of possible edge cases (notification came at the same time,
			when the event is being deleted by the PSC)*/
		stat = X_OK;
		XDEBUG_ERROR_1(0u, "Cann`t find event locator for the mw_handle: %d", handleEvent);
	}

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);

    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    if((cser_stat == X_OK)&& (stat == X_ERROR))
        stat = X_OK;
#endif



	XDEBUG_LOW_REPORT_2(0u, "Event change finished handle = %d with status = %d", handleEvent, stat);

	MIL_LOG_2(stat, EVENT_CHANGED__STATUS_d_MIDDLEWARE_HANDLE_x, stat, handleEvent);
#ifndef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
	/* Unsafe removal changes */
	XDEBUG_ASSERT(stat == X_OK);
#endif
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_StoreUpdatedPrograms(_in_ XCATHANDLE     cat_handle,
										   _in_ XLOCATOR_EVENT xlocator)
/*!<
  \Description: Store all program ids for the changed locator
				before any changes are done to the catalog.
  \Parameters:
      \- cat_handle: Catalog handle.
      \- xlocator  : Locator changed event.
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_StoreUpdatedPrograms)

	XSTATUS        stat            = X_OK;
    XSTATUS        handle_stat     = X_ERROR;
    XPROGRAM_ID    prog_id;
    int i = 0;
    int numItemsFound = 0;
    XPROGHANDLE progHandleArray[XCATALOG_MAX_SAME_REF_ITEMS];


    //find all events with the given ref
    stat = XCATALOG_FindByRefAll (cat_handle, &xlocator, XNULL, &numItemsFound, progHandleArray);

    for (i=0; (i<numItemsFound) && (stat==X_OK); i++) {

        stat = XCATALOG_GetProgramId (cat_handle, progHandleArray[i], &prog_id);

        /* Store program in array */
        if (stat == X_OK)
            Xsems.changed_programs[i] = prog_id;
    }

    //free all program handles, ignore errors
    for (i=0; i<numItemsFound ; i++) {
        handle_stat = XCATALOG_FreeProgramHandle(cat_handle, progHandleArray[i]);
        if (handle_stat!=X_OK && stat==X_OK)
        stat = handle_stat;
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_UpdatePrograms(_in_ XCATHANDLE cat_handle,
									 _in_ XUSHORT	 type,
									 _in_ XSEMS_EVENT_INFO* pEventInfo,
									 _in_ XBOOL bLocatorChanged)
/*!<
  \Description: Update the time and duration for the programs
				according to the message type.
  \Parameters:
      \- cat_handle  : Catalog handle.
      \- type        : Message type.
      \- new_time    : New time.
      \- new_duration: New duration.
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_UpdatePrograms)

	XSTATUS stat = X_OK;
    XSTATUS handle_stat = X_ERROR; /*program handle status*/
    XPROGHANDLE prog_handle;
	XLOCATOR_EVENT old_event_ref;
	MW_SEMS_HANDLE mw_handle;

    XULONG i = 0;

	memset(&old_event_ref,0, sizeof(XLOCATOR_EVENT));

    /* Loop for all changed programs */
    while ((stat == X_OK) && (Xsems.changed_programs[i] != XPROGRAM_ID_ILLEGAL)) {
        handle_stat = XCATALOG_FindById(cat_handle,
			&prog_handle, Xsems.changed_programs[i]);
        stat = handle_stat;

		if ((bLocatorChanged) && (type != XSEMS_CHANGE_CANCELLED))
		{
			if(stat == X_OK)
			{
				stat = CATALOG_GetEventRef(cat_handle, prog_handle, &old_event_ref);
			}

			if(stat == X_OK)
			{
				stat = CATALOG_SetEventRef (cat_handle, prog_handle, pEventInfo->event_ref);
			}

			if(stat == X_OK)
			{
				stat = XSEMS_GetEventHandleByRef(old_event_ref,
					XSEMS_EVENT_MONITOR_TYPES, &mw_handle);
			}

			/* if we have some events with the same locator, then locator can be changed already
				by update of the previous program, so we should search handle with a new locator */
			if(stat == XSEMS_WARN_NO_MATCH)
			{
				stat = XSEMS_GetEventHandleByRef(pEventInfo->event_ref,
					XSEMS_EVENT_MONITOR_TYPES, &mw_handle);
			}

			if(stat == X_OK)
			{
				stat = XSEMS_MonitorOff(mw_handle);
			}
			else if(stat == XSEMS_WARN_NO_MATCH)
			{
				XDEBUG_ERROR_0(0u, "Middleware handle is not found");
				stat = X_OK;
			}

			if(stat == X_OK)
		{
				stat = XSEMS_addInternal(cat_handle, prog_handle);
			}

		}

		if (stat == X_OK)
		{
			stat = XSEMS_SetUpdateProgram (cat_handle, prog_handle,
				type, pEventInfo->schedule.start_time, pEventInfo->schedule.duration);
		}

	   /* Update cached and extended data */
		if(pEventInfo->is_cached_valid == XTRUE)
		{
			if (stat == X_OK)
			{
					stat = XCATALOG_SetCachedData(cat_handle, prog_handle, &(pEventInfo->cached_info));
			}
			if (stat == X_OK)
			{
				stat = XCATALOG_SetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, XTRUE);
			}
		}

		if (stat == X_OK)
		{
			if(pEventInfo->is_extended_valid == XTRUE)
			{
				stat = XCATALOG_SetExtendedData(cat_handle, prog_handle, &(pEventInfo->extended_info));
			}
		}

        /* free program handle */
        if (handle_stat == X_OK)
		{
            handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
		}

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;
        Xsems.changed_programs[i] = XPROGRAM_ID_ILLEGAL ;
        i++;
    }
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_SetUpdateProgram (_in_ XCATHANDLE     cat_handle ,
										_in_ XPROGHANDLE prog_handle ,
										_in_ XUSHORT	    type ,
										_in_ XTIME          new_time ,
										_in_ XDURATION      new_duration)
/*!<
  \Description: Set program to dissappeared and put timer on
                - this function should be called when disappear message arrive
  \Parameters:
      \- cat_handle :
      \- prog_handle :
      \- type :
      \- new_time :
      \- new_duration :
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_SetUpdateProgram)

    XSTATUS stat    = X_OK;   /* function status*/

    /* Handle changes to disappeared program */
    stat = XSEMS_updateIfDisappeared (cat_handle,
		prog_handle, type);

    /* Update new time and duration */
    switch (type) {
		case XSEMS_CHANGE_MOVED:
        case XSEMS_CHANGE_REAPPEARED:
            if (stat == X_OK)
				/* set new time and duration to the catalog for this event*/
                stat = XSEMS_SetTimeDurationToCatalog (cat_handle,
					prog_handle, new_time, new_duration);
            break;

        case XSEMS_CHANGE_CANCELLED:

            if (stat == X_OK)
				/* set disappeared time (+6 hours) to the catalog for this event*/
                stat = XSEMS_SetDisappearTimeToCatalog (cat_handle,
					prog_handle);
            break;

        default:
            XDEBUG_ERROR_1(0u, "Unknown type:%d\n", type);
            stat = XSTATUS_INVALID_PARAMS;
            break;
    } /* switch */

    if (stat == W_XSEMS_ITEM_DELETED)
        stat = X_OK;

	if(stat == X_OK)
	{
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_SCHEDULE_INFO_IS_INVALID, XFALSE, XTRUE);
	}


	XDEBUG_LOW_REPORT_2(0u, "Set Update Program finished with stat = %d, prog_handle = %d", stat, prog_handle);

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_MonitorOn(_in_ const XLOCATOR_EVENT* pEvent_ref,
								_in_ const XSEMS_WINDOW* pNominal_schedule,
								_in_ XSEMS_MONITOR_TYPE monitor_type,
								_out_ MW_SEMS_HANDLE *pMw_event_handle)
/*!<
  \Description: start monitoring the specified event.
				Stores retrieved middleware handle.
  \Parameters:
      \- event_ref : the event to start monitoring
      \- nominal_schedule : the period to monitor, XNULL if unknown
      \- monitor_type : bitmask of monitoring type flags
      \- pMw_event_handle : MW handle to identify this SEMS event, or
        MW_SEMS_HANDLE_INVALID if the function failed
  \Returns: X_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_MonitorOn)

	XSTATUS stat = X_OK;
    XUCHAR event_ref_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";

	*pMw_event_handle = MW_SEMS_HANDLE_INVALID;

	if((monitor_type == 0) ||
		(((monitor_type & XSEMS_EVENT_MONITOR_TYPES) != 0) &&
		((monitor_type & XSEMS_SERVICE_MONITOR_TYPE) != 0)))
	{
		stat = XSEMS_ERR_INVALID_PARAMS;
	}

	if(stat == X_OK)
	{
		TYPE2STR_XlocatorEvent(pEvent_ref, event_ref_str);
		XDEBUG_EXTBEFORE_4(0u, "XMW_SEMS_MonitorOn, Event locator = %s, start_time = %d, duration = %d, monitor type = %d ",
			event_ref_str, pNominal_schedule->start_time.time, pNominal_schedule->duration, monitor_type);
		stat = XMW_SEMS_MonitorOn(pEvent_ref,pNominal_schedule, monitor_type, pMw_event_handle);
		XDEBUG_EXTAFTER_2(0u, "XMW_SEMS_MonitorOn, status = %d, MW handle = %d", stat, *pMw_event_handle);
	}

	if((stat == X_OK)&&(*pMw_event_handle == MW_SEMS_HANDLE_INVALID))
	{
		stat = X_ERROR;
	}

	if(stat == X_OK)
	{
		monitor_debug++;
		XDEBUG_LOW_REPORT_3(0u, "Monitor on, handle = %d, monitored events = %d, stat = %d", *pMw_event_handle,monitor_debug, stat);
		stat = XSEMS_AddSemsHandle(*pEvent_ref, monitor_type, *pMw_event_handle);
	}

	MIL_LOG_2(stat, MONITOR_STARTED__STATUS_d_MIDDLEWARE_HANDLE_x,
		stat, *pMw_event_handle);

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_MonitorOff (_in_ MW_SEMS_HANDLE  mw_event_handle)
/*!<
  \Description: stop monitoring the specified SEMS event,
				removes stored middleware handle
  \Parameters:
      \- mw_event_handle : the SEMS event handle
  \Returns: X_OK on successful completion
        other XSTATUS value if error occured
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_MonitorOff)

	XSTATUS stat = X_OK;

	if(stat == X_OK)
	{
		XDEBUG_EXTBEFORE_1(0u, "XMW_SEMS_MonitorOff, MW handle = %d", mw_event_handle);
		stat = XMW_SEMS_MonitorOff(mw_event_handle);
		XDEBUG_EXTAFTER_1(0u, "XMW_SEMS_MonitorOff, status = %d", stat);
	}

	XDEBUG_ASSERT(stat == X_OK);

	if (stat == X_OK)
	{
		monitor_debug--;
		XDEBUG_LOW_REPORT_3(0u, "Monitor off, handle = %d, monitored events = %d, stat = %d", mw_event_handle, monitor_debug, stat);
		stat = XSEMS_DeleteSemsHandle(mw_event_handle);
	}

	MIL_LOG_2(stat, MONITOR_ENDED__STATUS_d_MIDDLEWARE_HANDLE_x, stat,mw_event_handle);

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_AddSemsHandle(XLOCATOR_EVENT event_ref,
									XSEMS_MONITOR_TYPE monitor_type,
									MW_SEMS_HANDLE mw_handle)
/*!<
  \Description: Adds sems handle to the monitored events list
  \Parameters:
      \- event_ref : locator to which an event handle will be assigned
      \- mw_handle : the event handle
  \Returns: X_OK or XSEMS_ERR_LIST_FULL if there is no place for new handle
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_AddSemsHandle)

	XSTATUS stat = X_OK;
	XULONG i = 0;

	for(i=0; i<MAX_MONITORED_EVENTS && stat == X_OK; i++)
	{
		if(XSEMS_IsEmpty(i))
		{
			Links[i].mw_handle = mw_handle;
			Links[i].event_ref = event_ref;
			Links[i].monitor_type = monitor_type;
			break;
		}
	}

	if((stat==X_OK)&&(i>=MAX_MONITORED_EVENTS))
	{
		stat = XSEMS_ERR_LIST_FULL;
		XDEBUG_ASSERT_ZERO("List is full, bounds violation");
	}

   #ifdef XTVSER_CONFIG_PROJECT_DIRECTV
       XDEBUG_LOW_REPORT_3(0u, "Add sems handle finished mw_handle = %d, channel_object_id = 0x%x, stat = %d", mw_handle, event_ref.channel_object_id,stat);
   #elif defined XTVSER_CONFIG_PROJECT_SKY_PLUS
	XDEBUG_LOW_REPORT_3(0u, "Add sems handle finished mw_handle = %d, channel = %d, stat = %d", mw_handle, event_ref.channel_key[1],stat);
   #endif


	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_DeleteSemsHandle(MW_SEMS_HANDLE mw_handle)
/*!<
  \Description: Deletes an event handle from the list of monitored events
  \Parameters:
      \- mw_handle : the event handle to delete
  \Returns: X_OK or XSEMS_ERR_NO_MATCH if the event handle is not in the list
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_DeleteSemsHandle)

	XSTATUS stat = X_OK;
	XULONG i = 0;

	for(i=0; i<MAX_MONITORED_EVENTS && stat == X_OK; i++)
	{
		if(Links[i].mw_handle == mw_handle)
		{
			Links[i].mw_handle = MW_SEMS_HANDLE_INVALID;
			break;
		}
	}

	if((stat==X_OK)&&(i>=MAX_MONITORED_EVENTS))
	{
//		stat = XSEMS_ERR_NO_MATCH;
		XDEBUG_ERROR_0(0u, "Cann`t delete handle, it does not exist  in list");
	}

	XDEBUG_LOW_REPORT_2(0u, "Delete sems handle finished mw_handle = %d, stat = %d", mw_handle, stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL XSEMS_IsEmpty(XULONG indx)
/*!<
  \Description: Checks if there is free place at the index
  \Parameters:
      \- indx : index in a list
  \Returns: XTRUE if the entry is empty, XFALSE in another case
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_IsEmpty)

	XDEBUG_ASSERT(indx<MAX_MONITORED_EVENTS);

	if(Links[indx].mw_handle == MW_SEMS_HANDLE_INVALID)
	{
		return XTRUE;
	}
	else
	{
		return XFALSE;
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_GetEventHandleByRef(XLOCATOR_EVENT event_ref,
										  XSEMS_MONITOR_TYPE monitor_type,
										  MW_SEMS_HANDLE* pMw_handle)
/*!<
  \Description: Searches for an event handle assigned a locator
  \Parameters:
      \- event_ref : locator
      \- pMw_handle : event handle
  \Returns: X_OK
			XSEMS_WARN_NO_MATCH if there is no event handle with this locator
			Other XSTATUS errors
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_GetEventHandleByRef)

	XSTATUS stat = X_OK;
	XULONG i = 0;
	XBOOL is_same_locator = XFALSE;
	XSEMS_MONITOR_TYPE flags = 0;


	*pMw_handle = MW_SEMS_HANDLE_INVALID;

	for (i = 0; i<MAX_MONITORED_EVENTS && stat == X_OK; i++)
	{
		if(!XSEMS_IsEmpty(i))
		{
			flags = monitor_type & Links[i].monitor_type;
			/* if it is the event monitor type, then we should check that we have the same locators for the event */
			if((flags != 0) && ((flags & XSEMS_EVENT_MONITOR_TYPES)!=0))
			{
				stat = XMW_LOCATOR_EVENT_IsSame ( &(event_ref), &(Links[i].event_ref), &is_same_locator );
			}
			/* if it is the service monitor type, then we should check that it is the same services */
			else if ((flags != 0) && ((flags & XSEMS_SERVICE_MONITOR_TYPE) != 0))
			{
				stat = XMW_LOCATOR_IsSameService(&event_ref, &(Links[i].event_ref),
					&is_same_locator);
				XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSameService, status = %d, Is same = %d",
					stat, is_same_locator);
			}
			if((stat == X_OK)&&(is_same_locator))
			{
				*pMw_handle = Links[i].mw_handle;
				break;
			}
		}
	}

	if((stat == X_OK)&&(!is_same_locator))
	{
		stat = XSEMS_WARN_NO_MATCH;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_GetRefByEventHandle(MW_SEMS_HANDLE mw_handle,
										  XLOCATOR_EVENT* pEvent_ref)
/*!<
  \Description: Searches for a locator by event handle
  \Parameters:
      \- mw_handle : event handle
      \- pEvent_ref : locator
  \Returns: X_OK
			XSEMS_WARN_NO_MATCH if there is no locator with given event handle
			Other XSTATUS errors
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_GetRefByEventHandle)

	XSTATUS stat = X_OK;
	XULONG i = 0;

	XDEBUG_ASSERT(mw_handle != MW_SEMS_HANDLE_INVALID);

	for(i = 0; i<MAX_MONITORED_EVENTS && stat == X_OK; i++)
	{
		if(mw_handle == Links[i].mw_handle)
		{
			*pEvent_ref = Links[i].event_ref;
			break;
		}
	}

	if((stat == X_OK)&&(i>=MAX_MONITORED_EVENTS))
	{
		stat = XSEMS_WARN_NO_MATCH;
	}

	return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_CheckLocator(XLOCATOR_EVENT old_event_ref,
								   XLOCATOR_EVENT new_event_ref,
								   XBOOL* pbLocatorChanged,
								   XBOOL* pbExist)
/*!<
  \Description: Checks if old locator and new locator are the same.
				If yes, then pbLocatorChanged and pbExist equal to XFALSE.
				If no, then pbLocatorChanged equal to XTRUE and:
					if there is in the XCATALOG other events with the new locator,
					then pbExists equals to XTRUE in another case it equals to XFALSE

  \Parameters:
	in:
      \- old_event_ref : old locator
      \- new_event_ref : new locator
	out:
      \- pbLocatorChanged : XTRUE if new locator differs from old locator
      \- pbExist : XTRUE if locators differs and new locator is presented in XCATALOG
  \Returns: X_OK
			Other XSTATUS errors
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_CheckLocator)

	XSTATUS stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
	XBOOL is_same_locator = XFALSE;
	XCATHANDLE cat_handle;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	*pbLocatorChanged = XFALSE;
	*pbExist = XFALSE;

	if(stat == X_OK)
	{
		stat = XMW_LOCATOR_EVENT_IsSame (&old_event_ref,&new_event_ref,&is_same_locator);
		XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_EVENT_IsSame, status = %d, Is same = %d",
			stat, is_same_locator);
	}

	if((stat == X_OK)&&(!is_same_locator))
	{
		*pbLocatorChanged = XTRUE;
	}

	if(*pbLocatorChanged)
	{
		if(stat == X_OK)
		{
			stat = CATALOG_GetHandle(&cat_handle);

		}
		if(stat == X_OK)
		{
			handle_stat = XCATALOG_FindByRef(cat_handle,&prog_handle,&new_event_ref,XNULL);
		}

		if((handle_stat == X_OK)&&(prog_handle!=XPROGHANDLE_ILLEGAL))
		{
			*pbExist = XTRUE;

            handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
		}

	}

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_ClearAll(void)
/*!<
  \Description: The function deletes all events from the SEMS monitoring list
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_ClearAll)

	XSTATUS stat = X_OK;
	XULONG i = 0;

	if(stat == X_OK)
	{
		XDEBUG_EXTBEFORE_0(0u, "XMW_SEMS_ClearAll");
		stat = XMW_SEMS_ClearAll();
		XDEBUG_EXTAFTER_1(0u, "XMW_SEMS_ClearAll, status = %d", stat);
	}

	XDEBUG_ASSERT(stat == X_OK);

	if (stat == X_OK)
	{
		for(i = 0; i<MAX_MONITORED_EVENTS; i++)
		{
			Links[i].mw_handle = MW_SEMS_HANDLE_INVALID;
		}
	}

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_ServiceMonitorIsRequired(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XBOOL* pIsRequired,
											   XLOCATOR_EVENT* pServiceLocator)
/*!<
  \Description: The function checks if the service monitoring for the event is required
  				If the monitoring is required, then in pIsRequired it returns XTRUE and
				in pServiceLocator it returns locator of the service to monitor.
  \Parameters:
    \- In
      \- cat_handle :
      \- prog_handle :
	\- Out
      \- pIsRequired : XTRUE if monitoring is required, otherwise XFALSE .
      \- pServiceLocator : Locator of the service to be monitored.
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_ServiceMonitorIsRequired)

	XSTATUS stat = X_OK;

#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)

	XBOOL is_child_event = XFALSE;
	XBOOL is_info_available = XFALSE;

	*pIsRequired = XFALSE;

	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
			E_XCATALOG_PROP_PARENT_EVENT_VALID, &is_child_event);
	}

	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
			E_XCATALOG_PROP_SERVICE_INFO_AVAILABLE, &is_info_available);
	}

	if((is_child_event == XTRUE) && (is_info_available == XFALSE))
	{
		if(stat == X_OK)
		{
			stat = XSEMS_CreateServiceLocator(cat_handle, prog_handle, pServiceLocator);
		}
		if(stat == X_OK)
		{
			*pIsRequired = XTRUE;
            XDEBUG_LOW_REPORT_1(0u, "Service monitoring required for prog_handle %d",prog_handle);
		}
	}

#else
	*pIsRequired = XFALSE;
#endif

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_StopServiceMonitorIsRequired(XBOOL* pIsRequired)
/*!<
  \Description: Checks if XSEMS should stop the service monitoring for the event
  				If the monitoring should be stopped, then in pIsRequired it
				returns XTRUE and in pServiceLocator it returns locator of
				the service to stop monitoring.
  \Parameters:
    \- In
      \- cat_handle :
      \- prog_handle :
	\- Out
      \- pIsRequired : XTRUE if monitoring stop is required, otherwise XFALSE .
      \- pServiceLocator : Locator of the service to be stopped.
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_StopServiceMonitorIsRequired)

	XSTATUS stat = X_OK;

	/* 	Theoretically, when PSC starts monitoring of a service, there is always required information
	in the stream, so the answer will be received shortly and the service monitoring will be deleted.
	Currently, we always return XFALSE from the function. */

	*pIsRequired = XFALSE;

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_ServiceChange(MW_SEMS_HANDLE mw_handle,
									XSEMS_EVENT_INFO* pEventInfo)
/*!<
  \Description: The function updates appropriate data in the events related
				to the service. After finish it stops the service monitoring.
  \Parameters:
      \- mw_handle : Middleware handle of the monitoring
      \- pEventInfo : Updated service data from MW.
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_ServiceChange)

	XSTATUS stat = X_OK;

#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)
    XSTATUS cat_lock_stat = X_ERROR; /* catalog lock status */
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XLOCATOR_EVENT service_locator;
	XBOOL is_child_event;
	XLOCATOR_EVENT parent_service_locator;
	XBOOL is_same_service = XFALSE;
	XULONG number = 0;
	XULONG i = 0;
    XUCHAR event_ref_str1 [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR event_ref_str2 [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";

	memset(&service_locator,0, sizeof(XLOCATOR_EVENT));
	memset(&parent_service_locator,0, sizeof(XLOCATOR_EVENT));

    /* get SEMS catalog handle - use for getting programs according to filter. */
	if (stat == X_OK) {
        stat = XSEMS_getHandle (&cat_handle);
	}

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }
	XDEBUG_LOW_REPORT_1(0u, "Service change started = %d", mw_handle);

	if(pEventInfo->is_cached_valid == XTRUE)
	{
		if (stat == X_OK)
		{
			stat = XSEMS_GetRefByEventHandle(mw_handle, &service_locator);
		}

		/* search all child events of the service and change its channel name */
		if (stat == X_OK)
		{
			stat = XCATALOG_GetNumItems(cat_handle, &number);
		}

		for(i = 0; i < number && stat == X_OK; i++)
		{
			is_child_event = XFALSE;
			is_same_service = XFALSE;

			stat = XCATALOG_GetItem(cat_handle, &prog_handle, i);

			if(stat == X_OK)
			{
				stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
					E_XCATALOG_PROP_PARENT_EVENT_VALID, &is_child_event);
			}

			if(is_child_event == XTRUE)
			{
				if(stat == X_OK)
				{
					stat = XSEMS_CreateServiceLocator(cat_handle, prog_handle, &parent_service_locator);
				}
				if(stat == X_OK)
				{
					TYPE2STR_XlocatorEvent(&(parent_service_locator), event_ref_str1);
					TYPE2STR_XlocatorEvent(&(pEventInfo->event_ref), event_ref_str2);
					XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSameService, Parent event Locator = %s, Locator 2 = %s",
						event_ref_str1, event_ref_str2);
					stat = XMW_LOCATOR_IsSameService (&parent_service_locator,
						&(pEventInfo->event_ref), &is_same_service);
					XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSameService, status = %d, Is same = %d",
						stat, is_same_service);
				}
				if(is_same_service)
				{
#ifndef XTVSER_CONFIG_PROJECT_MOR
					if(stat == X_OK)
					{
						/* if there is brand name- take it as channel name */
						if(pEventInfo->cached_info.brand_name.length != -1){
							stat = CATALOG_SetPropStringInternal(cat_handle, prog_handle,
								E_XCATALOG_PROP_CHANNEL_NAME,
								(XUCHAR*)(pEventInfo->cached_info.brand_name.data), XFALSE);
						} else {
							stat = CATALOG_SetPropStringInternal(cat_handle, prog_handle,
														E_XCATALOG_PROP_CHANNEL_NAME,
														(XUCHAR*)(pEventInfo->cached_info.channel_name), XFALSE);
						}
					}

					if(stat == X_OK)
					{
						stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
							E_XCATALOG_PROP_LOGICAL_CHANNEL,
							pEventInfo->cached_info.logical_channel_id, XFALSE);
					}
#else
					if(stat == X_OK)
					{
						stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
							E_XCATALOG_PROP_LOGICAL_CHANNEL,
							pEventInfo->cached_info.pseudo_ch, XFALSE);
					}
#endif
					if(stat == X_OK)
					{
						stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
							E_XCATALOG_PROP_SERVICE_INFO_AVAILABLE, XTRUE, XTRUE);
					}
				}
			}
		}

		/* monitor off the service */
		if(stat == X_OK)
		{
			stat = XSEMS_MonitorOff(mw_handle);
		}
		/* should we do anything update here????? */
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u, "The cached info is invalid!!!");
	}
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);

    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	if (stat == XSEMS_WARN_NO_MATCH)
	{
		/* We don`t want to assert if the event was not monitored by the PSC,
			because of possible edge cases (notification came at the same time,
			when the event is being deleted by the PSC)*/
		stat = X_OK;
		XDEBUG_ERROR_1(0u, "Cann`t find a service for the mw_handle: %d", mw_handle);
	}

	XDEBUG_LOW_REPORT_2(0u, "Service change finished handle = %d with status = %d", mw_handle, stat);
#endif

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_CreateServiceLocator(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XLOCATOR_EVENT* pServiceLocator)
/*!<
  \Description: creates the service locator to monitor for the given event
				(NOT service locator of the event!!!)
  \Parameters:
      \- cat_handle :
      \- prog_handle :
      \- pServiceLocator : Service locator to monitor
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XSEMS_CreateServiceLocator)

	XSTATUS stat = X_OK;
    XUCHAR event_ref_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";

#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)
	XUSHORT parent_channel_key = 0;
	MW_EVENT_REF event_ref;

	memset(&event_ref,0, sizeof(MW_EVENT_REF));

	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropShort(cat_handle, prog_handle,
            E_XCATALOG_PROP_PARENT_CHANNEL_KEY, &parent_channel_key);
        XDEBUG_LOW_REPORT_1(0u, "Parent channel key = %d\n", parent_channel_key);
	}

	if(stat == X_OK)
	{
#ifndef XTVSER_CONFIG_PROJECT_MOR
		event_ref.service_ref.channel_key = parent_channel_key;
#else
		event_ref.service_id = parent_channel_key;
#endif
		/* In the current SKY implementation there is only svl id equal to 2*/
		/* The next statement should be changed if there will be more then one svl ids*/
#ifndef XTVSER_CONFIG_PROJECT_MOR
		event_ref.service_ref.svl_id = 2;
#endif
		event_ref.event_id = 0;

		stat = XMW_LOCATOR_EVENT_Make(XFALSE,event_ref,pServiceLocator);
		TYPE2STR_XlocatorEvent(pServiceLocator, event_ref_str);
		XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_EVENT_Make, status = %d, Locator = %s", stat, event_ref_str);
	}
#endif

	XDEBUG_ASSERT(stat == X_OK);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_Enable(void)
{
	XDEBUG_DEFINE_FUNC(XSEMS_Enable)

	XSTATUS  stat = X_OK;
    sortFUNC timeSort;

#ifdef  XTVSER_FEATURE_DB_OVER_SQLITE
	XDB_FILTER  Semsfilterfunc;
	XDB_FILTER	Disappfilterfunc;
#endif



    if (stat == X_OK) {
        stat = APPFUNC_GetSortByType(E_XSORT_TIME, &timeSort);
    }
#ifndef  XTVSER_FEATURE_DB_OVER_SQLITE
    /* Open XSEMS catalogs. */
    if (stat == X_OK)
        stat = CATALOG_OpenPSCCatalog (&Xsems.cat_handle,
				(XDB_FILTER) XSEMS_filterSems, timeSort, (XUCHAR *) "XSEMS");
    if (stat == X_OK)
        stat = CATALOG_OpenPSCCatalog (&Xsems.disappear_handle,
				(XDB_FILTER) XSEMS_FilterDissappered, timeSort, (XUCHAR *) "XSEMS_Disapp");
                                       /* filter only disappeared programs */

#else
	/*For Sqlite , use the below code.Done this way to maintain the interface*/
	stat = APPFUNC_GetFilterByType(E_XFILTER_SEMS,&Semsfilterfunc);

	if (stat== X_OK){
		XDEBUG_LOW_REPORT_0(0u, "stat = X_OK for APPFUNC_GetFilterByType(E_XFILTER_SEMS)");
		stat = APPFUNC_GetFilterByType(E_XFILTER_SEMS_DISAPPEARED,&Disappfilterfunc);
	}

	if (stat== X_OK){

		XDEBUG_LOW_REPORT_0(0u, "stat = X_OK for APPFUNC_GetFilterByType(E_XFILTER_SEMS_DISAPPEARED)");

		stat = CATALOG_OpenPSCCatalog (&Xsems.cat_handle, Semsfilterfunc, timeSort, (XUCHAR *) "XSEMS");

		XDEBUG_LOW_REPORT_1(0u, "CATALOG_OpenPSCCatalog status for Sems : %d", stat);
		if (stat == X_OK){
         		stat = CATALOG_OpenPSCCatalog (&Xsems.disappear_handle,Disappfilterfunc, timeSort, (XUCHAR *) "XSEMS_Disapp");
		}

		XDEBUG_LOW_REPORT_1(0u, "CATALOG_OpenPSCCatalog status for Disappear Sems %d\n",stat);


	}
#endif
    Is_xsems_running = XTRUE;
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XSEMS_Disable(void)
{
	XDEBUG_DEFINE_FUNC(XSEMS_Disable)

	XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;

	lock_stat = XCATALOG_Lock (Xsems.cat_handle);
	stat = lock_stat;
	XERR_GO(stat == XSTATUS_OK);

	stat = XSEMS_ClearAll();
	XERR_GO(stat == XSTATUS_OK);

	XCATALOG_Unlock(Xsems.cat_handle);
	lock_stat = X_ERROR;

	if ( stat == X_OK ) {
		stat = XCATALOG_Close(Xsems.disappear_handle);
		Xsems.disappear_handle = XCATHANDLE_ILLEGAL;
		if (stat == E_CATALOG_NO_SUCH_HANDLE) {
			stat = X_OK; /* ignore status in case handle already closed */
		}
	}

	if ( stat == X_OK ) {
		stat = XCATALOG_Close(Xsems.cat_handle);
		Xsems.cat_handle = XCATHANDLE_ILLEGAL;
		if (stat == E_CATALOG_NO_SUCH_HANDLE) {
			stat = X_OK; /* ignore status in case handle already closed */
		}
	}

XDEBUG_EXIT_POINT;
	if(lock_stat == X_OK)
	{
		XCATALOG_Unlock(Xsems.cat_handle);
	}

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	memset(Xsems.changed_programs, 0, MAX_PROGRAMS * sizeof (XPROGRAM_ID));
#endif
	Is_xsems_running = XFALSE;



	return stat;
}
