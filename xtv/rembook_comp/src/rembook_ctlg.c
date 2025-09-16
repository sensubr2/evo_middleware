/*****************************************************************************
*  Copyright (c) 2004  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  BgBook - Background Booking
*  File Name           :  rembook_ctlg.c
*  Author              :  Michal Kastner
*  Originated          :  22/07/04
*  Description         :  Implements the REMBOOK's Catalog Interface
******************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "xtv1_037.h"
#include "xt_t048.h"
#include "tdate.h"
#include "epg_bridge.h"
#include "series.h"
#ifdef XDEBUG_MILESTONES
#include "type2str.h"
#endif /*XDEBUG_MILESTONES*/
/* project include files */
/*#include "bgbook_p.h"*/
#include "rembook_p.h"
#include "rembook_ctlg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, REMB)

/* The faked duration must be long enough and in addition a one that 
   reduces to minimum the possibility of being a reasonable duration */
#define REMBOOK_DEFAULT_DURATION  1234 * MILI_PER_SEC /* ~20 minutes */
#define TIME_STR_SIZE 26

typedef struct _CTLG_CLIENT
{
    XCATHANDLE  catalog_handle;
    XCLIENT_ID  client_id;
    XSTATUS     xstatus;
} CTLG_CLIENT;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static CTLG_CLIENT TheCtlgClientInst = {XCATHANDLE_ILLEGAL, XCLIENT_ILLEGAL_ID, XSTATUS_NOT_AVAILABLE};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
#ifdef REMBOOK_CONFIG_DEBUG_ON
PRVFUNC void CMDCTLG_PrintEvent(_in_ REMBOOK_EVENT event);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CtlgInit(void)
{
    XDEBUG_DEFINE_FUNC(REMBOOK_CtlgInit)

    static XBOOL    initialized     = XFALSE;

    if ( !initialized )
    {
        initialized = XTRUE;

        /* Create a new client to the PSC and set its properties */
        TheCtlgClientInst.xstatus = XCLIENT_Add((XUCHAR*)"REMBOOK", &TheCtlgClientInst.client_id);
        XERR_OK_GO(TheCtlgClientInst.xstatus);
        /* This action should not be recovered upon XDEBUG_EXIT_POINT; as the client info
        * should remain on disk for other runs */

        TheCtlgClientInst.xstatus = XCLIENT_Open(TheCtlgClientInst.client_id,
                                                    E_XCLIENT_NOTIFY_TYPE_NONE,
                                                    XNULL);
        XERR_OK_GO(TheCtlgClientInst.xstatus);

        TheCtlgClientInst.xstatus = XCLIENT_SetPropNumber(TheCtlgClientInst.client_id,
                                                            E_XCLIENT_PROP_MAX_PRIORITY,
                                                            E_XPRIORITY_HIGH);
        XERR_OK_GO(TheCtlgClientInst.xstatus);

        TheCtlgClientInst.xstatus = XCLIENT_SetPropNumber(TheCtlgClientInst.client_id,
                                                            E_XCLIENT_PROP_MIN_PRIORITY,
                                                            E_XPRIORITY_LOW);
        XERR_OK_GO(TheCtlgClientInst.xstatus);

        TheCtlgClientInst.xstatus = XCLIENT_SetPropNumber(TheCtlgClientInst.client_id,
                                                            E_XCLIENT_PROP_BOOKING_PRIORITY,
                                                            E_XPRIORITY_MID);
        XERR_OK_GO(TheCtlgClientInst.xstatus);

        /* Open a PSC catalog */
        TheCtlgClientInst.xstatus = XCATALOG_Open(&TheCtlgClientInst.catalog_handle,
                                                    (XUCHAR*)"REMBOOK");
        XERR_OK_GO(TheCtlgClientInst.xstatus);

        /* Set a filter to the catalog */
        TheCtlgClientInst.xstatus = XCATALOG_FilterSortType(TheCtlgClientInst.catalog_handle,
                                                            E_XFILTER_SCHEDULE_EVENTS,
                                                            E_XSORT_NONE);
        XERR_OK_GO(TheCtlgClientInst.xstatus);

        /* Set the client to the catalog*/
        TheCtlgClientInst.xstatus = XCATALOG_SetClient(TheCtlgClientInst.catalog_handle,
                                                    TheCtlgClientInst.client_id);
        XERR_OK_GO(TheCtlgClientInst.xstatus);
    }

XDEBUG_EXIT_POINT;
    /* Dont free resources even if initialization failed */
    return TheCtlgClientInst.xstatus;
}

/*===========================================================================*/
/* [YS@NDS, 11/08/05] ShutDown Mechanism fix */
PUBFUNC XSTATUS REMBOOK_CtlgTerm(void)
{
	XDEBUG_DEFINE_FUNC(REMBOOK_CtlgTerm)
        /* Note that the returned statuses are not check
         * as we want to perform each call whatsoever.
         */
	XSTATUS xstatus = TheCtlgClientInst.xstatus;

	/* Set the TheCtlgClientInst to NOT_AVAILABLE, as from now on we stop processing commands */
	TheCtlgClientInst.xstatus = XSTATUS_NOT_AVAILABLE;

	return xstatus;
}
/*===========================================================================*/
PUBFUNC XSTATUS REMBOOK_CtlgBook( _in_ REMBOOK_EVENT rembook_event )
{
    XDEBUG_DEFINE_FUNC(REMBOOK_CtlgBook)

    XPROGHANDLE                 xproghandle = XPROGHANDLE_ILLEGAL;
    MW_EVENT_REF                mw_event_ref;
    XLOCATOR                    event_locator;
    TDATE_MODIFIED_JULIAN_DATE  mjd_event_time;
    XDURATION                   event_duration;
    XTIME                       event_time    = XTIME_ZERO;
	XTIME                       passed_time   = XTIME_ZERO;
	XTIME						xcurrent_time = XTIME_ZERO;
    XUCHAR                      event_name[MW_MAX_EVENT_NAME+1];
    XBOOL                       is_name_initialized;
    XBOOL                       is_pr_initialized;
    XBOOL                       is_series;
    XBOOL                       is_tracked;
    XULONG                      series_id;
    XULONG                      program_id;
    XBOOL                       catalog_locked  = XFALSE;
    XBOOL                       process_started = XFALSE;
    XSTATUS                     xstatus = TheCtlgClientInst.xstatus;
    XBOOKING_STRATEGY           booking_strategy;
	int							title_length = 0;
	int							xtime_cmp    = 0;
#ifdef XDEBUG_MILESTONES 
	XUCHAR						time_str [TIME_STR_SIZE];	
#endif /*XDEBUG_MILESTONES*/
	
    /* If ctlg_client's state is not OK, exit */
    XERR_OK_GO(xstatus);

#ifdef REMBOOK_CONFIG_DEBUG_ON
    CMDCTLG_PrintEvent(rembook_event);
#endif

    /******************************************************/
    /* Prepare the event information to be set to the PSC */
    /******************************************************/

	/* initialize mw_event_ref before calling XMW_LOCATOR_MakeEvent */
	memset(&mw_event_ref,0,sizeof(MW_EVENT_REF));
	mw_event_ref.service_ref.flags = XLOCATOR_FLAGS_NONE;
  
	/* convert the event ref to a locator */
    mw_event_ref.service_ref.channel_key = LOCATOR_PAYLOAD_GET_SERVICE_KEY(rembook_event);
    mw_event_ref.service_ref.svl_id = ASTRA_SVL_ID; 
    mw_event_ref.event_id = LOCATOR_PAYLOAD_GET_EVENT_ID(rembook_event);

    xstatus = XMW_LOCATOR_MakeEvent(XTRUE, mw_event_ref, &event_locator);
    XERR_OK_GO(xstatus);

    /* Convert the MJD time to XTIME */
    mjd_event_time.mjd = LOCATOR_PAYLOAD_GET_START_DATE_MJD(rembook_event);
    mjd_event_time.day_time = LOCATOR_PAYLOAD_GET_START_TIME_2(rembook_event) * 2;
    xstatus = TDATE_FromMJD(&mjd_event_time, &event_time);
    XERR_OK_GO(xstatus);

    /* convert the command's duration (XSI format) to the PSC duration (in milliseconds)
	   in case it is provided. else set it to a faked duration */
	event_duration = (LOCATOR_PAYLOAD_IS_BASIC_DATA(rembook_event)) ? 
		(XULONG)LOCATOR_PAYLOAD_GET_DURATION(rembook_event) * 2 * MILI_PER_SEC : REMBOOK_DEFAULT_DURATION;

    /* convert the command's title to a string */
    o_memcpy(event_name, LOCATOR_PAYLOAD_GET_TITLE(rembook_event), MW_MAX_EVENT_NAME);
	title_length = (LOCATOR_PAYLOAD_GET_TITLE_LENGTH(rembook_event) < MW_MAX_EVENT_NAME) ? 
					LOCATOR_PAYLOAD_GET_TITLE_LENGTH(rembook_event) : 
					MW_MAX_EVENT_NAME; 
    if (title_length >= 0)
	{
		event_name[title_length] = 0;
	}

	/* Check if the event is a past event. If so, and it does not have an identifying
	   information such as a title name - do not book it */
	
	/* Get current xtime */
	xstatus = TDATE_GetCurrent(&xcurrent_time);
	XERR_OK_GO(xstatus);
	/* Get event's passed time */
	passed_time = TDATE_Add(event_time,event_duration); 
	/* Check whether the event is a passed event */
	xtime_cmp = TDATE_Compare(passed_time,xcurrent_time);
	if ( (xtime_cmp == (-1)) && (title_length == 0) ) /* passed_time < xcurrent_time */
	{
		XDEBUG_LOW_REPORT_0(0u, "Booking a past event with no title is not supported! \n");
		XERR_RAISE(xstatus, XSTATUS_ERROR);
	}
	
    /* Get the command's booking strategy */
    booking_strategy = LOCATOR_PAYLOAD_IS_RECORDING(rembook_event) ? 
						F_XBOOKING_STRATEGY_RECORD : F_XBOOKING_STRATEGY_REMIND;

    /* If the command is for reminder don't book it (we don't want to support remote booking for reminders) */
    if ( booking_strategy == F_XBOOKING_STRATEGY_REMIND )
    {
        XDEBUG_LOW_REPORT_0(0u, "F_XBOOKING_STRATEGY_REMIND is not supported! \n");
        XERR_RAISE(xstatus, XSTATUS_PARAM_ERROR);
    }

    /****************************/
    /* Add the event to the PSC */
    /****************************/
    XDEBUG_LOW_REPORT_0(0u, "---------------   lock catalog   --------------- \n");
    xstatus = XCATALOG_Lock(TheCtlgClientInst.catalog_handle);
    XERR_OK_GO(xstatus);
    catalog_locked = XTRUE;

    xstatus = XCATALOG_FindByRef(TheCtlgClientInst.catalog_handle,
                                                      &xproghandle,
                                                      &event_locator.type.event,
                                                      &event_time);
    /* if not found create a new entry in the PSC */
    if ( xstatus == XCATALOG_WARN_DIDNT_FIND_BY_REF )
    {
        XERR_RECOVER(xstatus);
        /* Create a new entry in the PSC according to the strategy in the command (remind/record)
         * (This will create a new entry from Review Buffer and Manual Booking as well)*/
        xproghandle = XPROGHANDLE_ILLEGAL;
		
		/* subtract 2 min from received duration in order to get updates from SEMS */
		event_duration = (event_duration > 2*MILI_PER_MIN) ? (event_duration - (2*MILI_PER_MIN)) : 1;

#ifdef XDEBUG_MILESTONES 
		TYPE2STR_Xtime(event_time,(XUCHAR *)time_str);
		MIL_LOG_4(xstatus,REMBOOK_EVENT_LOCATOR__SERVICE_KEY_d_EVENT_ID_d_START_TIME_s_DURATION_d,
						  mw_event_ref.service_ref.channel_key,
						  mw_event_ref.event_id,
						  time_str,
						  event_duration);
#endif /* XDEBUG_MILESTONES */
		
		xstatus = XCATALOG_AddItem(TheCtlgClientInst.catalog_handle,
                                    &xproghandle,
                                    &event_locator.type.event,
                                    &event_time,
                                    event_duration,
                                    booking_strategy);

        XERR_OK_GO(xstatus);
		/* once duration is provided, set the event to participate in conflicts*/
		if (LOCATOR_PAYLOAD_IS_BASIC_DATA(rembook_event))	
		{
			xstatus = XCATALOG_SetPropBool(TheCtlgClientInst.catalog_handle,
											  xproghandle,
											  E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE,
											  XTRUE);
			XERR_OK_GO(xstatus);
		}

		/* RemBook component initializes the property that indicates if copying is 
		   allowed to TRUE by default */
		xstatus = XCATALOG_SetPropBool(TheCtlgClientInst.catalog_handle,
									   xproghandle,
									   E_XCATALOG_PROP_TAPING_ALLOWED,
									   XTRUE);
		XERR_OK_GO(xstatus);

    }
    else
    {
        /* Check that XCATALOG_FindByRef() didn't return an error
         * other than XCATALOG_WARN_DIDNT_FIND_BY_REF */
        XERR_OK_GO(xstatus);

        XDEBUG_LOW_REPORT_0(0u, "---------------   start process   --------------- \n");
        xstatus = XCATALOG_StartProcess(TheCtlgClientInst.catalog_handle, xproghandle);
        XERR_OK_GO(xstatus);
        process_started = XTRUE;

        /* Upgrade an existing event if needed */
        if ( LOCATOR_PAYLOAD_IS_RECORDING(rembook_event))
        {
            /* If the remote booking is for recording set the strategy to record and not remind */
            /* Note: firstly change the strategy to be NOT-REMIND as the PSC might not be able to
            *    cope with an event which is remind AND record */
            xstatus = XCATALOG_SetPropBool(TheCtlgClientInst.catalog_handle,
                                        xproghandle,
                                        E_XCATALOG_PROP_STRATEGY_REMIND,
                                        XFALSE);
            XERR_OK_GO(xstatus);
            xstatus = XCATALOG_SetPropBool(TheCtlgClientInst.catalog_handle,
                                        xproghandle,
                                        E_XCATALOG_PROP_STRATEGY_RECORD,
                                        XTRUE);
            XERR_OK_GO(xstatus);
        }
    }
    /* Finish the process ( XCATALOG_AddItem() implicitly start the process) */
    xstatus = XCATALOG_FinishProcess(TheCtlgClientInst.catalog_handle,
                                    xproghandle,
                                    XTRUE);
    XERR_OK_GO(xstatus);
    XDEBUG_LOW_REPORT_0(0u, "---------------   finish process   --------------- \n");
    process_started = XFALSE;

    /*  After changing the strategy to Record, re-search the program handle as it may
    *  change if the event was in the Review Buffer.  */
    xstatus = XCATALOG_FindByRef(TheCtlgClientInst.catalog_handle,
                                                    &xproghandle,
                                                    &event_locator.type.event,
                                                    &event_time);
    /* The event must be found as the catalog is locked and no one could delete it */
    XERR_OK_GO(xstatus);

    /* fill all other properties according to the command */
    if ( xproghandle != XPROGHANDLE_ILLEGAL)
    {
        /* Make the event shown (in case it is a hidden event) */
        xstatus = XCATALOG_SetPropNumber(TheCtlgClientInst.catalog_handle,
                                            xproghandle,
                                            E_XCATALOG_PROP_SHOW_ITEM,
                                            XTRUE);
        XERR_OK_GO(xstatus);

        /* If the event should be 'keep' set it */
        if ( LOCATOR_PAYLOAD_IS_KEEP(rembook_event))
        {
            /* Set the event to be kept upon disk conflicts */
            xstatus = XCATALOG_SetPropBool(TheCtlgClientInst.catalog_handle,
                                            xproghandle,
                                            E_XCATALOG_PROP_KEEP,
                                            XTRUE);
            XERR_OK_GO(xstatus);
            /* Set the priority to high for tuner conflicts */
            xstatus = XCATALOG_SetPropNumber(TheCtlgClientInst.catalog_handle,
                                                xproghandle,
                                                E_XCATALOG_PROP_PRIORITY,
                                                E_XPRIORITY_HIGH);
            XERR_OK_GO(xstatus);
        }

        /* if parental rating and title exist in the command and not in the found record, set it */
        if ( LOCATOR_PAYLOAD_IS_BASIC_DATA(rembook_event))
        {
            xstatus = XCATALOG_IsPropInitialized(TheCtlgClientInst.catalog_handle,
                                                    xproghandle,
                                                    E_XCATALOG_PROP_EVENT_NAME,
                                                    &is_name_initialized);
            XERR_OK_GO(xstatus);
            if ( (!is_name_initialized) && (title_length > 0) )
            {
                xstatus = XCATALOG_SetPropString(TheCtlgClientInst.catalog_handle,
                                                    xproghandle,
                                                    E_XCATALOG_PROP_EVENT_NAME,
                                                    event_name);
                XERR_OK_GO(xstatus);
            }
            xstatus = XCATALOG_IsPropInitialized(TheCtlgClientInst.catalog_handle,
                                                    xproghandle,
                                                    E_XCATALOG_PROP_RATING,
                                                    &is_pr_initialized);
            XERR_OK_GO(xstatus);
            if ( !is_pr_initialized )
            {
                xstatus = XCATALOG_SetPropNumber(TheCtlgClientInst.catalog_handle,
                                                    xproghandle,
                                                    E_XCATALOG_PROP_RATING,
                                                    (XULONG)LOCATOR_PAYLOAD_GET_PARENTAL_RATING(rembook_event));
                XERR_OK_GO(xstatus);
            }
        }

        /* Get the program ID for the series/tracking booking */
        xstatus = XCATALOG_GetPropNumber(TheCtlgClientInst.catalog_handle,
                                            xproghandle,
                                            E_XCATALOG_PROP_PROGRAM_ID,
                                            &program_id);
        XERR_OK_GO(xstatus);

        /* if the remote booking is for a series, book the series */

        if ( LOCATOR_PAYLOAD_IS_SERIES_EVENT(rembook_event))
        {
            XDEBUG_LOW_REPORT_0(0u, "Series event is not supported! \n");
            /* ---------------------------------------------------------------------------------------- */
            /* The following code is commented out as we don't want to support series in Remote Booking */
            /* ---------------------------------------------------------------------------------------- */
            /*
            xstatus = XCATALOG_SetPropNumber(TheCtlgClientInst.catalog_handle,
                                                xproghandle,
                                                E_XCATALOG_PROP_SERIES_ID,
                                                (XULONG)LOCATOR_PAYLOAD_GET_SERIES_ID(rembook_event));
            xstatus = SERIES_Add(LOCATOR_PAYLOAD_GET_SERIES_ID(rembook_event), program_id);
            */
            /* The xstatus is not checked as there is nothing to do upon failure */
        }

        /* if the remote booking is for a tracked event, book the tracking */
        if ( LOCATOR_PAYLOAD_IS_TRACKED_EVENT(rembook_event))
        {
            xstatus = XCATALOG_SetPropNumber(TheCtlgClientInst.catalog_handle,
                                                xproghandle,
                                                /* the tracking ID is actually the series ID in the catalog */
                                                E_XCATALOG_PROP_SERIES_ID,
                                                (XULONG)LOCATOR_PAYLOAD_GET_TRACKING_ID(rembook_event));
            xstatus = TRACK_Add(LOCATOR_PAYLOAD_GET_TRACKING_ID(rembook_event), program_id);
            /* The xstatus is not checked as there is nothing to do upon failure */
        }
        /* if the remote booking is for a child event, set the parent channel key */
        if ( LOCATOR_PAYLOAD_IS_CHILD_EVENT(rembook_event))
        {
            xstatus = XCATALOG_SetPropBool(TheCtlgClientInst.catalog_handle,
                                            xproghandle,
                                            E_XCATALOG_PROP_PARENT_EVENT_VALID,
                                            XTRUE);
            XERR_OK_GO(xstatus);

            xstatus = XCATALOG_SetPropNumber(TheCtlgClientInst.catalog_handle,
                                            xproghandle,
                                            E_XCATALOG_PROP_PARENT_CHANNEL_KEY,
                                            (XULONG)LOCATOR_PAYLOAD_GET_PARENT_CHANNEL_KEY(rembook_event));
            XERR_OK_GO(xstatus);
        }
        /* After setting all the properties, check if the event is part of a series
         * or a tracking and call to SERIES_Change() or TRACK_Change() accordingly */
        xstatus = XCATALOG_GetPropBool(TheCtlgClientInst.catalog_handle,
                                        xproghandle,
                                        E_XCATALOG_PROP_STRATEGY_SERIES,
                                        &is_series);
        XERR_OK_GO(xstatus);
        xstatus = XCATALOG_GetPropBool(TheCtlgClientInst.catalog_handle,
                                        xproghandle,
                                        E_XCATALOG_PROP_IS_EVENT_TRACKED,
                                        &is_tracked);
        XERR_OK_GO(xstatus);
        xstatus = XCATALOG_GetPropNumber(TheCtlgClientInst.catalog_handle,
                                            xproghandle,
                                            E_XCATALOG_PROP_SERIES_ID,
                                            &series_id);
        XERR_OK_GO(xstatus);

        if ( is_series)
        {
            xstatus = SERIES_Change(series_id, program_id);
        }
        if ( is_tracked)
        {
            xstatus = TRACK_Change(series_id, program_id);
        }
        /* The return value in the above 2 calls is not checked as the event booking succeeded
            * and there is nothing to do with the series or tracking if the change failed.
            * In this case there will be a problem with the series but this
            * is a rare case if not impossible */
    }

XDEBUG_EXIT_POINT;
    /* if something failed during the change of the event's properties
     * revert the changes. In case of a newly added event, it will be deleted from the catalog */
    if ( (xstatus != XSTATUS_OK) && process_started )
    {
        xstatus = XCATALOG_FinishProcess(TheCtlgClientInst.catalog_handle,
                                        xproghandle,
                                        XFALSE);
        XDEBUG_LOW_REPORT_0(0u, "---------------   undo start process   --------------- \n");
#ifdef XDEBUG_MILESTONES
		MIL_LOG_0(xstatus,REMBOOK_BOOKING_FAILED__);
#endif /* XDEBUG_MILESTONES */
		EXIT_XERR_OK_GO(xstatus);
        process_started = XFALSE;
    }
    if ( catalog_locked )
    {
        xstatus = XCATALOG_Unlock(TheCtlgClientInst.catalog_handle);
        XDEBUG_LOW_REPORT_0(0u, "---------------   unlock catalog   --------------- \n");
        EXIT_XERR_OK_GO(xstatus);
        catalog_locked = XFALSE;
    }
    return xstatus;
}

#ifdef REMBOOK_CONFIG_DEBUG_ON
#define MAX_DAY_LEN 3
static char day[7][MAX_DAY_LEN + 1] = {"SUN","MON","TUE","WED","THU","FRI","SAT"};
/*---------------------------------------------------------------------------*/
PRVFUNC void CMDCTLG_PrintEvent(_in_ REMBOOK_EVENT event)
/*!<
  \Description: Prints out an event received in a remote booking command
  \Parameters:
      \- event : the event to be printed
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CMDCTLG_PrintEvent)

    TDATE_MODIFIED_JULIAN_DATE  event_mjd_time;
    TDATE_GREGORIAN             event_gregorian_time;
    XTIME                       event_xtime;
	int							title_length;
    char                        title[MAX_TITLE_LENGTH+1];

    /* Print out an appropriate title */
    XDEBUG_LOW_REPORT_0(0u, "--------   REMOTE BOOKING EVENT   -------- \n");

    /* Convert the MJD to a proper format */
    event_mjd_time.mjd = LOCATOR_PAYLOAD_GET_START_DATE_MJD(event);
    event_mjd_time.day_time = LOCATOR_PAYLOAD_GET_START_TIME_2(event) * 2;
    TDATE_FromMJD(&event_mjd_time, &event_xtime);
    TDATE_ToGregorian(event_xtime, &event_gregorian_time);

    /* Print the event's details */
    XDEBUG_LOW_REPORT_1(0u, "Service Key:              %d \n", LOCATOR_PAYLOAD_GET_SERVICE_KEY(event));
    XDEBUG_LOW_REPORT_1(0u, "Event Id:                 %d \n", LOCATOR_PAYLOAD_GET_EVENT_ID(event));
    XDEBUG_LOW_REPORT_6(0u, "Start Time:               %s %02d/%02d/%04d %02d:%02d \n",
            day[event_gregorian_time.wkday],
            event_gregorian_time.day,
            event_gregorian_time.month,
            event_gregorian_time.year,
            event_gregorian_time.hours,
            event_gregorian_time.mins);

    if ( LOCATOR_PAYLOAD_IS_KEEP(event))
    {
        XDEBUG_LOW_REPORT_0(0u, "Event is KEEP");
    }
    if ( LOCATOR_PAYLOAD_IS_RECORDING(event))
    {
        XDEBUG_LOW_REPORT_0(0u, "Event is RECORD");
    }

    if ( LOCATOR_PAYLOAD_IS_BASIC_DATA(event))
    {
        o_memcpy(title, LOCATOR_PAYLOAD_GET_TITLE(event), MAX_TITLE_LENGTH);
		title_length = (LOCATOR_PAYLOAD_GET_TITLE_LENGTH(event) < MW_MAX_EVENT_NAME) ?
						LOCATOR_PAYLOAD_GET_TITLE_LENGTH(event) : 
						MW_MAX_EVENT_NAME;      
		title[title_length] = 0;
        XDEBUG_LOW_REPORT_0(0u, "Basic data exist");
        XDEBUG_LOW_REPORT_4(0u, "PR = %d, Duration = %d, Title Length = %d, Title = %s",
                        LOCATOR_PAYLOAD_GET_PARENTAL_RATING(event),
                        LOCATOR_PAYLOAD_GET_DURATION(event),
                        LOCATOR_PAYLOAD_GET_TITLE_LENGTH(event),
                        title);
    }

    if ( LOCATOR_PAYLOAD_IS_SERIES_EVENT(event))
    {
        XDEBUG_LOW_REPORT_0(0u, "Event is part of series");
        XDEBUG_LOW_REPORT_1(0u, "Series ID = %d", LOCATOR_PAYLOAD_GET_SERIES_ID(event));
    }

    if ( LOCATOR_PAYLOAD_IS_TRACKED_EVENT(event))
    {
        XDEBUG_LOW_REPORT_0(0u, "Event is tracked");
        XDEBUG_LOW_REPORT_1(0u, "Tracking ID = %d", LOCATOR_PAYLOAD_GET_TRACKING_ID(event));
    }

    if ( LOCATOR_PAYLOAD_IS_CHILD_EVENT(event))
    {
        XDEBUG_LOW_REPORT_0(0u, "Event is child");
        XDEBUG_LOW_REPORT_1(0u, "Parent channel key = %d", LOCATOR_PAYLOAD_GET_PARENT_CHANNEL_KEY(event));
    }

    /* Print out an appropriate bottom line of debug */
    XDEBUG_LOW_REPORT_0(0u, "--------   END OF REMOTE BOOKING EVENT   -------- \n");
}
#endif

